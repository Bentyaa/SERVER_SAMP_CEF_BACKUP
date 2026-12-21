use crate::{
    modpack_guard,
    updater::{self, Manifest, SyncProgressEvent, SyncReport},
};
use base64::{engine::general_purpose::STANDARD, Engine};
use minisign_verify::{PublicKey, Signature};
use serde_json::Value;
use sha2::{Digest, Sha256};
use std::{path::Path, time::Duration};
use tauri::{AppHandle, Emitter};
use tauri_plugin_updater::UpdaterExt;

const ORIGIN: &str = "https://launcher-update.bentyaa.workers.dev";
static LOCK: tokio::sync::Mutex<()> = tokio::sync::Mutex::const_new(());

// restore_update bypasses the provider setup in Updater::check.
fn init_tls() {
    let _ = rustls::crypto::ring::default_provider().install_default();
}

fn signed_release(bytes: &[u8], sig: &str) -> Result<Value, String> {
    let cfg: Value = serde_json::from_str(include_str!("../tauri.conf.json")).unwrap();
    let decode = |s: &str| {
        STANDARD
            .decode(s.trim())
            .ok()
            .and_then(|v| String::from_utf8(v).ok())
            .ok_or("Format tanda tangan salah")
    };
    let key = PublicKey::decode(&decode(
        cfg["plugins"]["updater"]["pubkey"]
            .as_str()
            .ok_or("Public key kosong")?,
    )?)
    .map_err(|_| "Kunci publik tidak valid")?;
    let signature = Signature::decode(&decode(sig)?).map_err(|_| "Tanda tangan tidak valid")?;
    key.verify(bytes, &signature, true)
        .map_err(|_| "Tanda tangan manifest gagal. Pembaruan dihentikan.")?;
    serde_json::from_slice(bytes).map_err(|_| "Format rilis tidak valid".into())
}

fn skip_runtime(developer: bool, host: &str) -> bool {
    developer && matches!(host, "127.0.0.1" | "localhost" | "::1")
}

fn runtime(data: &Value) -> Result<Manifest, String> {
    let manifest: Manifest = serde_json::from_value(data["runtime"].clone())
        .map_err(|_| "Manifest runtime tidak lengkap")?;
    updater::validate_manifest(&manifest)?;
    if !manifest
        .files
        .iter()
        .all(|f| f.url.starts_with(&format!("{ORIGIN}/runtime/")))
    {
        return Err("Asal runtime ditolak".into());
    }
    for (path, expected) in modpack_guard::PINS {
        if !manifest
            .files
            .iter()
            .any(|f| f.path == path && f.sha256.eq_ignore_ascii_case(expected))
        {
            return Err(format!(
                "Paket {path} berbeda. Perbarui Launcher untuk kanal ini."
            ));
        }
    }
    Ok(manifest)
}

fn progress(app: &AppHandle, percent: u8, message: &str) {
    let _ = app.emit(
        "sync:progress",
        SyncProgressEvent {
            phase: "app".into(),
            file: String::new(),
            current: 0,
            total: 0,
            percent,
            message: message.into(),
        },
    );
}

#[tauri::command]
pub async fn update_all(
    app: AppHandle,
    gta_path: String,
    host: String,
) -> Result<Option<SyncReport>, String> {
    init_tls();
    let _guard = LOCK.try_lock().map_err(|_| "Pembaruan masih berjalan")?;
    let developer = cfg!(feature = "dev-tools");
    if skip_runtime(developer, &host) {
        return Ok(None);
    }
    progress(&app, 1, "Memeriksa rilis bertanda tangan…");
    let http = reqwest::Client::builder()
        .redirect(reqwest::redirect::Policy::none())
        .timeout(Duration::from_secs(25))
        .build()
        .map_err(|e| e.to_string())?;
    let fetch = |name: &str| {
        http.get(format!("{ORIGIN}/{name}"))
            .header("Cache-Control", "no-cache")
            .send()
    };
    let body = fetch("release.json")
        .await
        .and_then(|r| r.error_for_status())
        .map_err(|_| "Manifest tidak tersedia")?
        .bytes()
        .await
        .map_err(|_| "Unduhan manifest gagal")?;
    let sig = fetch("release.json.sig")
        .await
        .and_then(|r| r.error_for_status())
        .map_err(|_| "Tanda tangan tidak tersedia")?
        .text()
        .await
        .map_err(|_| "Gagal membaca tanda tangan")?;
    let data = signed_release(&body, &sig)?;
    if !developer {
        let native = app
            .updater_builder()
            .timeout(Duration::from_secs(120))
            .restart_after_install(true)
            .build()
            .map_err(|e| e.to_string())?;
        if let Some(update) = native
            .restore_update(data.clone())
            .map_err(|e| e.to_string())?
        {
            if !update
                .download_url
                .as_str()
                .starts_with(&format!("{ORIGIN}/download/"))
            {
                return Err("URL installer ditolak".into());
            }
            let size = data["size_bytes"]
                .as_u64()
                .filter(|s| *s > 0)
                .ok_or("Ukuran installer tidak valid")?;
            let mut done = 0;
            let bytes = update
                .download(
                    |n, _| {
                        done += n as u64;
                        progress(
                            &app,
                            (4 + done * 80 / size).min(84) as u8,
                            &format!(
                                "Mengunduh Launcher {} • {}%",
                                update.version,
                                done * 100 / size
                            ),
                        );
                    },
                    || progress(&app, 86, "Memeriksa tanda tangan installer…"),
                )
                .await
                .map_err(|e| format!("Unduhan atau tanda tangan installer gagal: {e}"))?;
            if bytes.len() as u64 != size || hex::encode(Sha256::digest(&bytes)) != data["sha256"] {
                return Err("SHA-256 installer tidak cocok".into());
            }
            update
                .verify(&bytes)
                .map_err(|_| "Tanda tangan installer ditolak")?;
            progress(
                &app,
                94,
                "Memasang Launcher… Aplikasi akan terbuka kembali.",
            );
            tokio::time::sleep(Duration::from_millis(600)).await;
            update.install(bytes).map_err(|e| e.to_string())?;
            return Err("Menunggu restart Launcher".into());
        }
    }
    if gta_path.is_empty() {
        return Ok(None);
    }
    let manifest = runtime(&data)?;
    tauri::async_runtime::spawn_blocking(move || {
        let dir = Path::new(&gta_path);
        if !dir.join("gta_sa.exe").is_file() {
            return Err("Pilih folder GTA yang benar".into());
        }
        let result = updater::sync_from_manifest_with_progress(dir, &manifest, |mut event| {
            event.percent = 8 + (event.percent as u16 * 91 / 100) as u8;
            let _ = app.emit("sync:progress", event);
        })?;
        modpack_guard::ensure_plugins(dir)?;
        Ok(Some(result))
    })
    .await
    .map_err(|_| "Sinkronisasi runtime gagal".to_string())?
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn developer_only_loopback() {
        assert!(skip_runtime(true, "127.0.0.1"));
        assert!(skip_runtime(true, "localhost"));
        assert!(!skip_runtime(false, "127.0.0.1"));
        assert!(!skip_runtime(true, "play.novastate.my.id"));
    }
    #[test]
    fn invalid_signature_stops_update() {
        assert!(signed_release(b"{}", "broken").is_err());
    }

    #[test]
    #[ignore = "requires staged Worker assets"]
    fn staged_release_round_trip() {
        let dir = Path::new(env!("CARGO_MANIFEST_DIR")).join("../worker/public");
        let bytes = std::fs::read(dir.join("release.json")).unwrap();
        let sig = std::fs::read_to_string(dir.join("release.json.sig")).unwrap();
        let data = signed_release(&bytes, &sig).unwrap();
        assert!(signed_release(&bytes[1..], &sig).is_err());
        assert_eq!(data["version"], env!("CARGO_PKG_VERSION"));
        // Run the actual plugin version comparison and verification without installing
        // an executable on the test runner.
        let config: Value = serde_json::from_str(include_str!("../tauri.conf.json")).unwrap();
        let native = |version: &str| {
            let mut ctx = tauri::test::mock_context(tauri::test::noop_assets());
            ctx.package_info_mut().version = version.parse().unwrap();
            ctx.config_mut().plugins = serde_json::from_value(config["plugins"].clone()).unwrap();
            let app = tauri::test::mock_builder()
                .plugin(tauri_plugin_updater::Builder::new().build())
                .build(ctx)
                .unwrap();
            app.updater_builder().build().unwrap()
        };
        let old = native("0.1.2");
        let update = old.restore_update(data.clone()).unwrap().unwrap();
        let mut bytes = std::fs::read(dir.join(&update.download_url.path()[1..])).unwrap();
        update.verify(&bytes).unwrap();
        let origin =
            updater::tests::spawn_test_http_server(vec![("/setup.exe".into(), bytes.clone())]);
        let mut local = data.clone();
        local["url"] = Value::String(format!("{origin}/setup.exe"));
        init_tls();
        let download = old.restore_update(local).unwrap().unwrap();
        let downloaded = tauri::async_runtime::block_on(async {
            download.download(|_, _| {}, || {}).await.unwrap()
        });
        assert_eq!(downloaded.len(), bytes.len());
        assert_eq!(hex::encode(Sha256::digest(&downloaded)), data["sha256"]);
        bytes[0] ^= 1;
        assert!(update.verify(&bytes).is_err());
        assert!(native(env!("CARGO_PKG_VERSION"))
            .restore_update(data.clone())
            .unwrap()
            .is_none());
        let mut manifest = runtime(&data).unwrap();
        let routes = manifest
            .files
            .iter()
            .map(|f| {
                let path = f.url.strip_prefix(ORIGIN).unwrap();
                (
                    path.to_owned(),
                    std::fs::read(dir.join(&path[1..])).unwrap(),
                )
            })
            .collect();
        let origin = updater::tests::spawn_test_http_server(routes);
        for f in &mut manifest.files {
            f.url = f.url.replace(ORIGIN, &origin);
        }
        let game = tempfile::tempdir().unwrap();
        std::fs::write(game.path().join("bass.dll"), []).unwrap();
        let sync = || updater::sync_from_manifest(game.path(), &manifest).unwrap();
        assert_eq!(sync().downloaded, 15);
        modpack_guard::ensure_plugins(game.path()).unwrap();
        assert_eq!(sync().downloaded, 0);
        std::fs::write(game.path().join("cef/client.dll"), b"corrupt").unwrap();
        assert_eq!(sync().downloaded, 1);
        modpack_guard::ensure_plugins(game.path()).unwrap();
    }
}
