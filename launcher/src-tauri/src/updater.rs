use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::collections::HashSet;
use std::fs;
use std::io::Write;
use std::path::{Component, Path, PathBuf};
use std::time::Duration;

const ALLOWED_ROOT_FILES: &[&str] = &["dinput8.dll", "cef.asi"];
const ALLOWED_PREFIXES: &[&str] = &["cef/"];
const FORBIDDEN_BASENAMES: &[&str] = &["gta_sa.exe", "samp.exe", "samp.dll", "vorbisfile.dll", "eax.dll"];
const MAX_DOWNLOAD_RETRIES: u8 = 3;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ManifestFile {
    pub path: String,
    pub url: String,
    pub size: u64,
    pub sha256: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Manifest {
    pub schema_version: u32,
    pub version: String,
    pub client_target: String,
    pub generated_at: String,
    pub files: Vec<ManifestFile>,
}

#[derive(Debug, Clone, Serialize)]
pub struct SyncReport {
    pub version: String,
    pub total_files: usize,
    pub downloaded: usize,
    pub verified_existing: usize,
}

#[derive(Debug, Clone, Serialize)]
pub struct SyncProgressEvent {
    pub phase: String,
    pub file: String,
    pub current: usize,
    pub total: usize,
    pub percent: u8,
    pub message: String,
}

fn compute_percent(done_items: usize, total: usize) -> u8 {
    if total == 0 {
        return 100;
    }
    ((done_items.min(total) * 100) / total) as u8
}

fn is_reserved_dos_name(segment: &str) -> bool {
    let stem = segment.split('.').next().unwrap_or("").to_ascii_uppercase();
    matches!(stem.as_str(), "CON" | "PRN" | "AUX" | "NUL")
        || (stem.len() == 4
            && (stem.starts_with("COM") || stem.starts_with("LPT"))
            && stem.as_bytes()[3].is_ascii_digit()
            && stem.as_bytes()[3] != b'0')
}

/// Validasi path manifest:
/// - Anti path-traversal (`..`, absolute, drive letter, control chars, DOS reserved names)
/// - Whitelist ketat HANYA untuk file runtime CEF & ASI loader (melarang aset Rockstar/GTA:SA)
pub fn validate_manifest_rel_path(rel_path: &str) -> Result<PathBuf, String> {
    if rel_path.is_empty() || rel_path.len() > 220 {
        return Err(format!("Path manifest tidak valid: '{rel_path}'"));
    }
    if rel_path.starts_with('/') || rel_path.starts_with('\\') || rel_path.contains('\\') || rel_path.contains(':') {
        return Err(format!("Path manifest mengandung karakter/format terlarang: '{rel_path}'"));
    }

    let mut clean = PathBuf::new();
    for seg in rel_path.split('/') {
        if seg.is_empty() || seg == "." || seg == ".." || seg.ends_with('.') || seg.ends_with(' ') {
            return Err(format!("Path traversal atau segmen tidak aman terdeteksi: '{rel_path}'"));
        }
        if seg.bytes().any(|b| b < 0x20 || b == 0x7F || b"<>:\"|?*".contains(&b)) {
            return Err(format!("Karakter ilegal pada path manifest: '{rel_path}'"));
        }
        if is_reserved_dos_name(seg) {
            return Err(format!("Nama perangkat DOS terlarang pada path: '{rel_path}'"));
        }
        clean.push(seg);
    }

    for comp in clean.components() {
        if !matches!(comp, Component::Normal(_)) {
            return Err(format!("Komponen path tidak normal: '{rel_path}'"));
        }
    }

    let lower = rel_path.to_ascii_lowercase();
    let basename = lower.rsplit('/').next().unwrap_or("");
    if FORBIDDEN_BASENAMES.contains(&basename) {
        return Err(format!("File terlarang (hak cipta/klien inti) tidak boleh ada di manifest: '{rel_path}'"));
    }

    let allowed = ALLOWED_ROOT_FILES.contains(&lower.as_str())
        || ALLOWED_PREFIXES.iter().any(|prefix| lower.starts_with(prefix));
    if !allowed {
        return Err(format!("File di luar whitelist runtime klien CEF: '{rel_path}'"));
    }

    Ok(clean)
}

pub fn is_valid_sha256_hex(hex_str: &str) -> bool {
    hex_str.len() == 64 && hex_str.bytes().all(|b| b.is_ascii_hexdigit())
}

pub fn compute_sha256(path: &Path) -> Result<String, String> {
    let data = fs::read(path).map_err(|e| format!("Gagal membaca file {:?}: {e}", path))?;
    let mut hasher = Sha256::new();
    hasher.update(&data);
    Ok(hex::encode(hasher.finalize()))
}

pub fn validate_manifest(manifest: &Manifest) -> Result<(), String> {
    if manifest.schema_version != 1 {
        return Err(format!("schema_version tidak didukung: {}", manifest.schema_version));
    }
    if manifest.version.trim().is_empty() {
        return Err("Versi manifest kosong.".to_string());
    }

    let mut seen = HashSet::new();
    for entry in &manifest.files {
        validate_manifest_rel_path(&entry.path)?;
        let key = entry.path.to_ascii_lowercase();
        if !seen.insert(key) {
            return Err(format!("Duplikat path dalam manifest: '{}'", entry.path));
        }
        if !(entry.url.starts_with("http://") || entry.url.starts_with("https://")) {
            return Err(format!("URL unduh tidak valid untuk '{}': '{}'", entry.path, entry.url));
        }
        if entry.size == 0 {
            return Err(format!("Ukuran file 0 tidak valid untuk '{}'", entry.path));
        }
        if !is_valid_sha256_hex(&entry.sha256) {
            return Err(format!("Format SHA-256 tidak valid untuk '{}'", entry.path));
        }
    }
    Ok(())
}

fn download_with_retry(client: &reqwest::blocking::Client, url: &str, dest: &Path) -> Result<(), String> {
    if let Some(parent) = dest.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Gagal membuat folder staging: {e}"))?;
    }

    let mut last_err = String::new();
    for attempt in 1..=MAX_DOWNLOAD_RETRIES {
        match client.get(url).send() {
            Ok(resp) if resp.status().is_success() => match resp.bytes() {
                Ok(bytes) => {
                    let mut file = fs::File::create(dest)
                        .map_err(|e| format!("Gagal membuat file staging {:?}: {e}", dest))?;
                    file.write_all(&bytes)
                        .map_err(|e| format!("Gagal menulis file staging {:?}: {e}", dest))?;
                    return Ok(());
                }
                Err(e) => last_err = format!("Percobaan {attempt}: gagal membaca body ({e})"),
            },
            Ok(resp) => last_err = format!("Percobaan {attempt}: HTTP status {}", resp.status()),
            Err(e) => last_err = format!("Percobaan {attempt}: gagal mengunduh ({e})"),
        }
    }

    Err(format!("Gagal mengunduh '{url}' setelah {MAX_DOWNLOAD_RETRIES} percobaan: {last_err}"))
}

pub fn sync_from_manifest(target_dir: &Path, manifest: &Manifest) -> Result<SyncReport, String> {
    sync_from_manifest_with_progress(target_dir, manifest, |_| {})
}

pub fn sync_from_manifest_with_progress<F>(
    target_dir: &Path,
    manifest: &Manifest,
    mut on_progress: F,
) -> Result<SyncReport, String>
where
    F: FnMut(SyncProgressEvent),
{
    validate_manifest(manifest)?;
    if !target_dir.exists() || !target_dir.is_dir() {
        return Err("Direktori target GTA:SA tidak ditemukan.".to_string());
    }

    let client = reqwest::blocking::Client::builder()
        .timeout(Duration::from_secs(30))
        .build()
        .map_err(|e| format!("Gagal inisialisasi HTTP client: {e}"))?;

    let staging_root = target_dir.join(".launcher_staging");
    if staging_root.exists() {
        let _ = fs::remove_dir_all(&staging_root);
    }

    let total_files = manifest.files.len();
    let mut downloaded = 0usize;
    let mut verified_existing = 0usize;
    let mut staged_moves: Vec<(PathBuf, PathBuf)> = Vec::new();

    for (idx, entry) in manifest.files.iter().enumerate() {
        let current = idx + 1;
        on_progress(SyncProgressEvent {
            phase: "checking".to_string(),
            file: entry.path.clone(),
            current,
            total: total_files,
            percent: compute_percent(idx, total_files),
            message: format!("Memeriksa ({current}/{total_files}): {}", entry.path),
        });

        let rel = validate_manifest_rel_path(&entry.path)?;
        let dest_path = target_dir.join(&rel);
        let expected_hash = entry.sha256.to_ascii_lowercase();

        // Hindari ASI loader ganda: lewati dinput8.dll bila vorbisFile.dll + vorbisHooked.dll sudah aktif
        if entry.path.eq_ignore_ascii_case("dinput8.dll")
            && target_dir.join("vorbisFile.dll").is_file()
            && target_dir.join("vorbisHooked.dll").is_file()
        {
            verified_existing += 1;
            on_progress(SyncProgressEvent {
                phase: "verified".to_string(),
                file: entry.path.clone(),
                current,
                total: total_files,
                percent: compute_percent(current, total_files),
                message: format!(
                    "Melewati dinput8.dll ({current}/{total_files}): ASI Loader vorbisFile.dll sudah aktif"
                ),
            });
            continue;
        }

        // Cek file lokal terlebih dahulu
        if dest_path.is_file() {
            if let Ok(local_hash) = compute_sha256(&dest_path) {
                if local_hash == expected_hash {
                    verified_existing += 1;
                    on_progress(SyncProgressEvent {
                        phase: "verified".to_string(),
                        file: entry.path.clone(),
                        current,
                        total: total_files,
                        percent: compute_percent(current, total_files),
                        message: format!("Cocok SHA-256 ({current}/{total_files}): {}", entry.path),
                    });
                    continue;
                }
            }
        }

        // Unduh ke staging terlebih dahulu
        on_progress(SyncProgressEvent {
            phase: "downloading".to_string(),
            file: entry.path.clone(),
            current,
            total: total_files,
            percent: compute_percent(idx, total_files),
            message: format!("Mengunduh ({current}/{total_files}): {}", entry.path),
        });
        let staged_path = staging_root.join(&rel);
        download_with_retry(&client, &entry.url, &staged_path)?;

        // Verifikasi ukuran dan SHA-256 SEBELUM menimpa file tujuan
        let meta = fs::metadata(&staged_path)
            .map_err(|e| format!("Gagal membaca metadata staging untuk '{}': {e}", entry.path))?;
        if meta.len() != entry.size {
            let _ = fs::remove_dir_all(&staging_root);
            return Err(format!(
                "Ukuran file tidak cocok untuk '{}' (diharapkan {} B, diterima {} B). Update dibatalkan.",
                entry.path, entry.size, meta.len()
            ));
        }

        let actual_hash = compute_sha256(&staged_path)?;
        if actual_hash != expected_hash {
            let _ = fs::remove_dir_all(&staging_root);
            return Err(format!(
                "Hash SHA-256 tidak cocok untuk '{}' (file korup/dimodifikasi). Update dibatalkan, file lama tetap aman.",
                entry.path
            ));
        }

        staged_moves.push((staged_path, dest_path));
        downloaded += 1;
        on_progress(SyncProgressEvent {
            phase: "verified".to_string(),
            file: entry.path.clone(),
            current,
            total: total_files,
            percent: compute_percent(current, total_files),
            message: format!("Terverifikasi ({current}/{total_files}): {}", entry.path),
        });
    }

    // Semua file terverifikasi 100% -> pindahkan dari staging ke target
    if !staged_moves.is_empty() {
        on_progress(SyncProgressEvent {
            phase: "applying".to_string(),
            file: String::new(),
            current: total_files,
            total: total_files,
            percent: 98,
            message: "Menerapkan file runtime terverifikasi...".to_string(),
        });
    }
    for (staged_path, dest_path) in staged_moves {
        if let Some(parent) = dest_path.parent() {
            fs::create_dir_all(parent).map_err(|e| format!("Gagal membuat folder tujuan: {e}"))?;
        }
        if dest_path.exists() {
            fs::remove_file(&dest_path).map_err(|e| format!("Gagal mengganti file lama {:?}: {e}", dest_path))?;
        }
        fs::rename(&staged_path, &dest_path)
            .map_err(|e| format!("Gagal memindahkan file terverifikasi ke {:?}: {e}", dest_path))?;
    }

    if staging_root.exists() {
        let _ = fs::remove_dir_all(&staging_root);
    }

    on_progress(SyncProgressEvent {
        phase: "done".to_string(),
        file: String::new(),
        current: total_files,
        total: total_files,
        percent: 100,
        message: format!(
            "Sinkronisasi selesai (v{}): {} diunduh, {} sudah cocok.",
            manifest.version, downloaded, verified_existing
        ),
    });

    Ok(SyncReport {
        version: manifest.version.clone(),
        total_files,
        downloaded,
        verified_existing,
    })
}

pub fn sync_from_url(target_dir: &Path, manifest_url: &str) -> Result<SyncReport, String> {
    sync_from_url_with_progress(target_dir, manifest_url, |_| {})
}

pub fn sync_from_url_with_progress<F>(
    target_dir: &Path,
    manifest_url: &str,
    mut on_progress: F,
) -> Result<SyncReport, String>
where
    F: FnMut(SyncProgressEvent),
{
    if !(manifest_url.starts_with("http://") || manifest_url.starts_with("https://")) {
        return Err("Manifest URL harus diawali http:// atau https://".to_string());
    }
    on_progress(SyncProgressEvent {
        phase: "manifest".to_string(),
        file: String::new(),
        current: 0,
        total: 0,
        percent: 5,
        message: "Mengunduh dan memvalidasi manifest...".to_string(),
    });
    let client = reqwest::blocking::Client::builder()
        .timeout(Duration::from_secs(15))
        .build()
        .map_err(|e| format!("Gagal inisialisasi HTTP client: {e}"))?;

    let resp = client
        .get(manifest_url)
        .send()
        .map_err(|e| format!("Gagal mengunduh manifest dari '{manifest_url}': {e}"))?;
    if !resp.status().is_success() {
        return Err(format!("Server manifest mengembalikan HTTP {}", resp.status()));
    }
    let manifest: Manifest = resp
        .json()
        .map_err(|e| format!("Format JSON manifest tidak valid: {e}"))?;

    sync_from_manifest_with_progress(target_dir, &manifest, on_progress)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{Read, Write};
    use std::net::TcpListener;
    use std::sync::Arc;
    use std::thread;

    fn sha256_bytes(data: &[u8]) -> String {
        let mut h = Sha256::new();
        h.update(data);
        hex::encode(h.finalize())
    }

    fn spawn_test_http_server(routes: Vec<(String, Vec<u8>)>) -> String {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind local test http");
        let addr = listener.local_addr().unwrap();
        let routes = Arc::new(routes);
        let routes_clone = Arc::clone(&routes);
        thread::spawn(move || {
            for stream in listener.incoming().flatten() {
                let mut stream = stream;
                let mut buf = [0u8; 2048];
                if let Ok(n) = stream.read(&mut buf) {
                    let req = String::from_utf8_lossy(&buf[..n]);
                    let req_path = req
                        .lines()
                        .next()
                        .and_then(|l| l.split_whitespace().nth(1))
                        .unwrap_or("/");
                    if let Some((_, body)) = routes_clone.iter().find(|(p, _)| p == req_path) {
                        let header = format!(
                            "HTTP/1.1 200 OK\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                            body.len()
                        );
                        let _ = stream.write_all(header.as_bytes());
                        let _ = stream.write_all(body);
                    } else {
                        let _ = stream.write_all(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                    }
                }
            }
        });
        format!("http://{}", addr)
    }

    #[test]
    fn rejects_traversal_and_rockstar_files() {
        assert!(validate_manifest_rel_path("cef.asi").is_ok());
        assert!(validate_manifest_rel_path("dinput8.dll").is_ok());
        assert!(validate_manifest_rel_path("cef/client.dll").is_ok());
        assert!(validate_manifest_rel_path("cef/locales/en-US.pak").is_ok());

        assert!(validate_manifest_rel_path("../evil.dll").is_err());
        assert!(validate_manifest_rel_path("cef/../gta_sa.exe").is_err());
        assert!(validate_manifest_rel_path("C:/cef.asi").is_err());
        assert!(validate_manifest_rel_path("gta_sa.exe").is_err());
        assert!(validate_manifest_rel_path("samp.exe").is_err());
        assert!(validate_manifest_rel_path("models/gta3.img").is_err());
        assert!(validate_manifest_rel_path("cef/CON.dll").is_err());
    }

    #[test]
    fn sync_downloads_skips_matching_repairs_corrupt_and_blocks_tampered_server_file() {
        let base_tmp = std::env::temp_dir().join(format!(
            "nrp_updater_test_{}",
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&base_tmp).unwrap();

        let asi_bytes = b"VALID_CEF_ASI_PAYLOAD_V141".to_vec();
        let dll_bytes = b"VALID_CLIENT_DLL_PAYLOAD_V141".to_vec();
        let tampered_bytes = b"TAMPERED_MALICIOUS_PAYLOAD!!!".to_vec();

        let base_url = spawn_test_http_server(vec![
            ("/files/cef.asi".to_string(), asi_bytes.clone()),
            ("/files/cef/client.dll".to_string(), dll_bytes.clone()),
            ("/files/cef/tampered.dll".to_string(), tampered_bytes.clone()),
        ]);

        let manifest = Manifest {
            schema_version: 1,
            version: "1.4.1".to_string(),
            client_target: "0.3.DL-R1".to_string(),
            generated_at: "2026-11-24T15:00:00Z".to_string(),
            files: vec![
                ManifestFile {
                    path: "cef.asi".to_string(),
                    url: format!("{base_url}/files/cef.asi"),
                    size: asi_bytes.len() as u64,
                    sha256: sha256_bytes(&asi_bytes),
                },
                ManifestFile {
                    path: "cef/client.dll".to_string(),
                    url: format!("{base_url}/files/cef/client.dll"),
                    size: dll_bytes.len() as u64,
                    sha256: sha256_bytes(&dll_bytes),
                },
            ],
        };

        // 1. Fresh download: 2 file diunduh
        let r1 = sync_from_manifest(&base_tmp, &manifest).expect("fresh sync ok");
        assert_eq!(r1.downloaded, 2);
        assert_eq!(r1.verified_existing, 0);
        assert_eq!(fs::read(base_tmp.join("cef.asi")).unwrap(), asi_bytes);

        // 2. Re-sync saat cocok: 0 diunduh, 2 terverifikasi
        let r2 = sync_from_manifest(&base_tmp, &manifest).expect("already up to date");
        assert_eq!(r2.downloaded, 0);
        assert_eq!(r2.verified_existing, 2);

        // 3. Simulasi file lokal korup -> hanya 1 file yang diunduh ulang
        fs::write(base_tmp.join("cef/client.dll"), b"CORRUPTED_LOCAL").unwrap();
        let r3 = sync_from_manifest(&base_tmp, &manifest).expect("repair single file");
        assert_eq!(r3.downloaded, 1);
        assert_eq!(r3.verified_existing, 1);
        assert_eq!(fs::read(base_tmp.join("cef/client.dll")).unwrap(), dll_bytes);

        // 4. Simulasi file server korup/tampered saat ada update versi baru (ukuran sama tapi hash tidak cocok)
        let expected_v2_bytes = b"EXPECTED_NEW_VERSION_V2_BYTES";
        assert_eq!(expected_v2_bytes.len(), tampered_bytes.len());
        let mut tampered_manifest = manifest.clone();
        tampered_manifest.version = "1.4.2".to_string();
        tampered_manifest.files[1] = ManifestFile {
            path: "cef/client.dll".to_string(),
            url: format!("{base_url}/files/cef/tampered.dll"),
            size: expected_v2_bytes.len() as u64,
            sha256: sha256_bytes(expected_v2_bytes), // berbeda dari lokal & berbeda dari tampered_bytes
        };
        let r4 = sync_from_manifest(&base_tmp, &tampered_manifest);
        assert!(r4.is_err(), "harus menolak file server dengan SHA-256 tidak cocok");
        // Pastikan file lama yang valid TIDAK tertimpa
        assert_eq!(fs::read(base_tmp.join("cef/client.dll")).unwrap(), dll_bytes);

        let _ = fs::remove_dir_all(&base_tmp);
    }

    #[test]
    fn emits_per_file_progress_events() {
        let base_tmp = std::env::temp_dir().join(format!(
            "nrp_updater_prog_{}",
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&base_tmp).unwrap();

        let asi_bytes = b"PROGRESS_CEF_ASI_V141".to_vec();
        let dll_bytes = b"PROGRESS_CLIENT_DLL_V141".to_vec();
        let base_url = spawn_test_http_server(vec![
            ("/files/cef.asi".to_string(), asi_bytes.clone()),
            ("/files/cef/client.dll".to_string(), dll_bytes.clone()),
        ]);

        let manifest = Manifest {
            schema_version: 1,
            version: "1.4.1".to_string(),
            client_target: "0.3.DL-R1".to_string(),
            generated_at: "2026-11-26T04:00:00Z".to_string(),
            files: vec![
                ManifestFile {
                    path: "cef.asi".to_string(),
                    url: format!("{base_url}/files/cef.asi"),
                    size: asi_bytes.len() as u64,
                    sha256: sha256_bytes(&asi_bytes),
                },
                ManifestFile {
                    path: "cef/client.dll".to_string(),
                    url: format!("{base_url}/files/cef/client.dll"),
                    size: dll_bytes.len() as u64,
                    sha256: sha256_bytes(&dll_bytes),
                },
            ],
        };

        let mut events: Vec<SyncProgressEvent> = Vec::new();
        let report = sync_from_manifest_with_progress(&base_tmp, &manifest, |ev| events.push(ev))
            .expect("sync with progress ok");
        assert_eq!(report.total_files, 2);
        assert_eq!(report.downloaded, 2);
        assert!(events.iter().any(|e| e.phase == "downloading" && e.file == "cef.asi"));
        assert!(events.iter().any(|e| e.phase == "verified" && e.file == "cef/client.dll"));
        let last = events.last().expect("must emit final done event");
        assert_eq!(last.phase, "done");
        assert_eq!(last.percent, 100);
        assert_eq!(last.current, 2);
        assert_eq!(last.total, 2);

        let _ = fs::remove_dir_all(&base_tmp);
    }

    #[test]
    fn skips_dinput8_when_vorbis_asi_loader_present() {
        let base_tmp = std::env::temp_dir().join(format!(
            "nrp_updater_vorbis_skip_{}",
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&base_tmp).unwrap();
        fs::write(base_tmp.join("vorbisFile.dll"), b"VORBIS_LOADER").unwrap();
        fs::write(base_tmp.join("vorbisHooked.dll"), b"VORBIS_HOOKED").unwrap();

        let asi_bytes = b"VALID_CEF_ASI".to_vec();
        let base_url = spawn_test_http_server(vec![
            ("/files/cef.asi".to_string(), asi_bytes.clone()),
        ]);

        let manifest = Manifest {
            schema_version: 1,
            version: "1.4.2".to_string(),
            client_target: "0.3.DL-R1".to_string(),
            generated_at: "2026-12-15T00:00:00Z".to_string(),
            files: vec![
                ManifestFile {
                    path: "dinput8.dll".to_string(),
                    url: format!("{base_url}/files/dinput8.dll"),
                    size: 123,
                    sha256: "a".repeat(64),
                },
                ManifestFile {
                    path: "cef.asi".to_string(),
                    url: format!("{base_url}/files/cef.asi"),
                    size: asi_bytes.len() as u64,
                    sha256: sha256_bytes(&asi_bytes),
                },
            ],
        };

        let report = sync_from_manifest(&base_tmp, &manifest).expect("sync ok");
        assert_eq!(report.downloaded, 1);
        assert_eq!(report.verified_existing, 1);
        assert!(!base_tmp.join("dinput8.dll").exists());
        assert!(base_tmp.join("cef.asi").is_file());

        let _ = fs::remove_dir_all(&base_tmp);
    }
}
