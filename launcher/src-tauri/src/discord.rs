use serde_json::{json, Value};
use sha2::{Digest, Sha256};
use std::{path::Path, time::Duration};
use tokio::{
    io::{AsyncReadExt, AsyncWriteExt},
    net::{windows::named_pipe::ServerOptions, TcpListener},
    time::timeout,
};

const LIVE_AUTH_ORIGIN: &str = "https://auth.novastate.my.id";

fn auth_origin() -> Result<&'static str, String> {
    let origin =
        option_env!("EVO_AUTH_ORIGIN").ok_or("Endpoint OAuth belum dikonfigurasi saat build.")?;
    let host = origin
        .strip_prefix("https://")
        .filter(|host| {
            host.contains('.')
                && host.bytes().all(|b| {
                    b.is_ascii_lowercase() || b.is_ascii_digit() || b == b'.' || b == b'-'
                })
        })
        .ok_or("Endpoint OAuth harus berupa origin HTTPS tanpa path.")?;
    reqwest::Url::parse(origin).map_err(|_| format!("Hostname OAuth tidak valid: {host}"))?;
    Ok(origin)
}

pub fn validate_target(loopback: bool) -> Result<(), String> {
    validate_auth_target(loopback, auth_origin()? == LIVE_AUTH_ORIGIN, cfg!(feature = "dev-tools"))
}

fn validate_auth_target(loopback: bool, live_auth: bool, developer: bool) -> Result<(), String> {
    match (loopback, live_auth, developer) {
        (true, false, true) | (false, true, _) => Ok(()),
        (true, _, _) => Err(
            "Target lokal memerlukan Launcher Developer yang dibangun dengan OAuth staging. Launcher ini tidak bisa mengirim tiket yang dapat dibaca database lokal.".into(),
        ),
        (false, false, _) => Err(
            "Launcher OAuth staging hanya dapat masuk ke server lokal 127.0.0.1:7777.".into(),
        ),
    }
}

fn valid(s: &str) -> bool {
    s.len() == 64
        && s.bytes()
            .all(|b| b.is_ascii_digit() || (b'a'..=b'f').contains(&b))
}

fn grant(line: &str) -> Option<&str> {
    let value = line
        .strip_prefix("GET /complete?grant=")?
        .split_once(" HTTP/")?
        .0;
    valid(value).then_some(value)
}

// Only the launcher knows the verifier. The browser receives a one-use grant.
async fn callback(listener: TcpListener) -> Result<String, String> {
    loop {
        let (mut socket, _) = listener.accept().await.map_err(|_| "Callback gagal")?;
        let mut data = [0u8; 2048];
        let mut used = 0;
        while used < data.len() && !data[..used].contains(&b'\n') {
            let n = socket
                .read(&mut data[used..])
                .await
                .map_err(|_| "Callback terputus")?;
            if n == 0 {
                break;
            }
            used += n;
        }
        let result = std::str::from_utf8(&data[..used]).ok().and_then(grant);
        let _ = socket.write_all(b"HTTP/1.1 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\nKembali ke Launcher EVOSTATE untuk melihat hasil login.").await;
        if let Some(code) = result {
            return Ok(code.to_owned());
        }
    }
}

async fn post(path: &str, body: Value, field: &str) -> Result<String, String> {
    let base = auth_origin()?;
    let client = reqwest::Client::builder()
        .timeout(Duration::from_secs(12))
        .redirect(reqwest::redirect::Policy::none())
        .build()
        .map_err(|_| "TLS gagal")?;
    let data: Value = client
        .post(format!("{base}/{path}"))
        .json(&body)
        .send()
        .await
        .map_err(|_| "Login Discord gagal. Akun lama mungkin perlu verifikasi staf.")?
        .json()
        .await
        .map_err(|_| "Respons OAuth tidak valid")?;
    if let Some(code) = data["error"].as_str() {
        return Err(match code {
            "VERIFY_REQUIRED" => {
                "Klik emoji di #verify pada Discord EVOSTATE, lalu tekan Main lagi."
            }
            "NOT_MEMBER" => "Gabung Discord EVOSTATE dan klik emoji di #verify.",
            "SESSION_INVALID" => "SESSION_INVALID",
            "BANNED" => "Akses akun ditangguhkan. Hubungi staf.",
            "DISCORD_UNAVAILABLE" => "Discord belum dapat memeriksa role. Coba lagi nanti.",
            _ => "Login Discord gagal. Akun lama mungkin perlu verifikasi staf.",
        }
        .into());
    }
    if field == "ok" && data["ok"] == true {
        return Ok("ok".into());
    }
    data[field]
        .as_str()
        .filter(|v| {
            if field == "url" {
                v.starts_with("https://discord.com/oauth2/authorize?")
            } else {
                valid(v)
            }
        })
        .map(str::to_string)
        .ok_or_else(|| "Respons OAuth tidak lengkap".into())
}

fn is_game(pipe: &tokio::net::windows::named_pipe::NamedPipeServer, game: &Path) -> bool {
    use std::os::windows::io::AsRawHandle;
    use windows_sys::Win32::{
        Foundation::CloseHandle,
        System::{Pipes::GetNamedPipeClientProcessId, Threading::*},
    };
    let mut pid = 0;
    let mut buf = [0u16; 1024];
    let mut len = buf.len() as u32;
    unsafe {
        if GetNamedPipeClientProcessId(pipe.as_raw_handle(), &mut pid) == 0 {
            return false;
        }
        let p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, pid);
        if p.is_null() {
            return false;
        }
        let ok = QueryFullProcessImageNameW(p, 0, buf.as_mut_ptr(), &mut len);
        CloseHandle(p);
        if ok == 0 {
            return false;
        }
    }
    let actual = std::path::PathBuf::from(String::from_utf16_lossy(&buf[..len as usize]));
    matches!((game.canonicalize(),actual.canonicalize()), (Ok(a),Ok(b)) if a.to_string_lossy().eq_ignore_ascii_case(&b.to_string_lossy()))
}

// DPAPI binds the opaque credential to the current Windows profile.
fn protect(bytes: &[u8], encrypt: bool) -> Result<Vec<u8>, String> {
    use std::ptr::{null, null_mut};
    use windows_sys::Win32::{Foundation::LocalFree, Security::Cryptography::*};
    if bytes.is_empty() || bytes.len() > 4096 {
        return Err("Data sesi rusak".into());
    }
    let input = CRYPT_INTEGER_BLOB {
        cbData: bytes.len() as u32,
        pbData: bytes.as_ptr() as *mut u8,
    };
    let mut out = CRYPT_INTEGER_BLOB::default();
    unsafe {
        let ok = if encrypt {
            CryptProtectData(
                &input,
                null(),
                null(),
                null(),
                null(),
                CRYPTPROTECT_UI_FORBIDDEN,
                &mut out,
            )
        } else {
            CryptUnprotectData(
                &input,
                null_mut(),
                null(),
                null(),
                null(),
                CRYPTPROTECT_UI_FORBIDDEN,
                &mut out,
            )
        };
        if ok == 0 || out.pbData.is_null() {
            return Err("DPAPI gagal".into());
        }
        let value = std::slice::from_raw_parts(out.pbData, out.cbData as usize).to_vec();
        LocalFree(out.pbData.cast());
        Ok(value)
    }
}

fn store() -> Result<winreg::RegKey, String> {
    let origin = auth_origin()?;
    let path = if origin == LIVE_AUTH_ORIGIN {
        r"Software\EVOSTATE\Launcher".to_owned()
    } else {
        format!(
            r"Software\EVOSTATE\Launcher\Staging\{}",
            &origin["https://".len()..]
        )
    };
    winreg::RegKey::predef(winreg::enums::HKEY_CURRENT_USER)
        .create_subkey(path)
        .map(|x| x.0)
        .map_err(|_| "Tidak dapat mengakses profil Windows".into())
}

fn cached() -> Option<String> {
    let blob = store().ok()?.get_raw_value("Session").ok()?;
    String::from_utf8(protect(&blob.bytes, false).ok()?)
        .ok()
        .filter(|s| valid(s))
}

pub async fn logout() -> Result<(), String> {
    if let Some(session) = cached() {
        post("logout", json!({"session":session}), "ok").await?;
        store()?
            .delete_value("Session")
            .map_err(|_| "Gagal menghapus sesi lokal")?;
    }
    Ok(())
}

async fn login() -> Result<String, String> {
    if let Some(session) = cached() {
        match post("resume", json!({"session":session}), "ok").await {
            Ok(_) => return Ok(session),
            Err(e) if e == "SESSION_INVALID" => {}
            Err(e) => return Err(e),
        }
    }
    let listener = TcpListener::bind(("127.0.0.1", 0))
        .await
        .map_err(|_| "Loopback tidak tersedia")?;
    let port = listener
        .local_addr()
        .map_err(|_| "Port tidak tersedia")?
        .port();
    let mut bytes = [0; 32];
    getrandom::fill(&mut bytes).map_err(|_| "Generator acak gagal")?;
    let verifier = hex::encode(bytes);
    let proof = hex::encode(Sha256::digest(verifier.as_bytes()));
    let url = post("begin", json!({"port":port,"proof":proof}), "url").await?;
    crate::safe_open::open_url(&url)?;
    let code = timeout(Duration::from_secs(180), callback(listener))
        .await
        .map_err(|_| "Waktu login habis")??;
    let session = post(
        "session",
        json!({"grant":code,"verifier":verifier}),
        "session",
    )
    .await?;
    store()?
        .set_raw_value(
            "Session",
            &winreg::RegValue {
                bytes: protect(session.as_bytes(), true)?,
                vtype: winreg::enums::REG_BINARY,
            },
        )
        .map_err(|_| "Gagal menyimpan sesi")?;
    Ok(session)
}

pub async fn authorize(dir: &Path) -> Result<(), String> {
    let session = login().await?;
    let mut pipe = ServerOptions::new()
        .first_pipe_instance(true)
        .reject_remote_clients(true)
        .create(r"\\.\pipe\EVOSTATE-join-v1")
        .map_err(|_| "Sesi lain aktif. Tutup Launcher lalu coba lagi.")?;
    let game = dir.join("gta_sa.exe");
    tauri::async_runtime::spawn(async move {
        let _ = timeout(Duration::from_secs(600), async {
            pipe.connect().await.ok()?;
            if !is_game(&pipe, &game) {
                return None;
            }
            let mut nonce = [0; 64];
            pipe.read_exact(&mut nonce).await.ok()?;
            let challenge = std::str::from_utf8(&nonce).ok().filter(|v| valid(v))?;
            let ticket = post(
                "ticket",
                json!({"session":session,"challenge":challenge}),
                "ticket",
            )
            .await
            .ok()?;
            pipe.write_all(ticket.as_bytes()).await.ok()?;
            // Keep the handle alive until the client acknowledges receipt.
            pipe.read_u8().await.ok()
        })
        .await;
    });
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn oauth_origin_must_match_target_environment() {
        assert!(validate_auth_target(false, true, false).is_ok());
        assert!(validate_auth_target(false, true, true).is_ok());
        assert!(validate_auth_target(true, false, true).is_ok());
        assert!(validate_auth_target(true, true, true).is_err());
        assert!(validate_auth_target(true, false, false).is_err());
        assert!(validate_auth_target(false, false, true).is_err());
    }
    #[test]
    fn windows_session_roundtrip() {
        let input = b"opaque fixture";
        let blob = protect(input, true).unwrap();
        assert_ne!(blob, input);
        assert_eq!(protect(&blob, false).unwrap(), input);
    }

    #[test]
    fn strict_callback() {
        let key = "a".repeat(64);
        assert_eq!(
            grant(&format!("GET /complete?grant={key} HTTP/1.1")),
            Some(key.as_str())
        );
        assert_eq!(grant("GET /complete?grant=short HTTP/1.1"), None);
        assert!(!valid(&"G".repeat(64)));
        assert!(grant(&format!("GET /complete?grant={key}&id=7 HTTP/1.1")).is_none());
    }

    #[test]
    fn local_pipe_accepts_only_expected_game_path() {
        use tokio::net::windows::named_pipe::ClientOptions;
        tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()
            .unwrap()
            .block_on(async {
                let path = format!(r"\\.\pipe\EVOSTATE-test-{}", std::process::id());
                let mut server = ServerOptions::new()
                    .first_pipe_instance(true)
                    .reject_remote_clients(true)
                    .create(&path)
                    .unwrap();
                let mut client = ClientOptions::new().open(&path).unwrap();
                server.connect().await.unwrap();
                assert!(is_game(&server, &std::env::current_exe().unwrap()));
                assert!(!is_game(&server, Path::new("missing-game.exe")));
                client.write_all(&[b'b'; 64]).await.unwrap();
                let mut nonce = [0; 64];
                server.read_exact(&mut nonce).await.unwrap();
                assert!(valid(std::str::from_utf8(&nonce).unwrap()));
            });
    }
}
