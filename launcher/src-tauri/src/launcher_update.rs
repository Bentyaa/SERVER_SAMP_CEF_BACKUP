//! Self-Update Launcher Kota Impian RP ("Cek & Update Launcher").
//!
//! Modul ini menangani:
//!   1. Perbandingan versi semver antara versi aktif Launcher
//!      (`env!("CARGO_PKG_VERSION")`) dan versi remote pada blok metadata
//!      `launcher_update` (manifest JSON / endpoint JSON / metadata bawaan).
//!   2. Resolusi URL installer: mendukung URL biner langsung maupun halaman
//!      HTML MediaFire (memakai ulang resolver `id="downloadButton"` dari
//!      [`crate::base_game`]).
//!   3. Streaming unduhan installer ke `%TEMP%\KotaImpianRP-Launcher-update.exe`
//!      dengan laporan progres (`percent`, `speed_mbps`).
//!   4. Verifikasi ukuran byte + SHA-256 SEBELUM installer dieksekusi.
//!      Hash yang tidak cocok => installer dibuang (file sementara dihapus).
//!   5. Pelaksanaan installer NSIS secara terpisah (`cmd /C start "" "<path>"`)
//!      lalu keluar dari Launcher (`app_handle.exit(0)`) supaya berkas `.exe`
//!      lama tidak terkunci Windows dan bisa ditimpa.

use serde::{Deserialize, Serialize};
use std::cmp::Ordering;
use std::fs::{self, File};
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::process::Command;
use std::time::Instant;

use crate::base_game;
use crate::updater::is_valid_sha256_hex;

/// Nama event progres self-update (dikirim ke frontend).
pub const LAUNCHER_UPDATE_EVENT: &str = "launcher:update-progress";

/// Nama berkas installer sementara di `%TEMP%`.
pub const UPDATE_TEMP_FILE_NAME: &str = "KotaImpianRP-Launcher-update.exe";

/// Versi Launcher aktif (dari `Cargo.toml`).
pub const CURRENT_LAUNCHER_VERSION: &str = env!("CARGO_PKG_VERSION");

const CHUNK_SIZE: usize = 256 * 1024;

// ---------------------------------------------------------------------------
// Metadata pembaruan
// ---------------------------------------------------------------------------

/// Blok metadata `launcher_update`.
///
/// Bentuk JSON pada manifest / endpoint:
/// ```json
/// {
///   "launcher_update": {
///     "version": "0.1.0",
///     "url": "https://www.mediafire.com/file/ID_INSTALLER/Kota_Impian_RP_Launcher_setup.exe/file",
///     "size_bytes": 0,
///     "sha256": ""
///   }
/// }
/// ```
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct LauncherUpdateMeta {
    /// Versi Launcher yang tersedia (semver, boleh diawali `v`).
    #[serde(default)]
    pub version: String,
    /// URL installer (biner langsung atau halaman MediaFire).
    #[serde(default)]
    pub url: String,
    /// Ukuran byte installer (0 = abaikan verifikasi ukuran).
    #[serde(default)]
    pub size_bytes: u64,
    /// SHA-256 installer (64 hex, kosong = abaikan verifikasi hash).
    #[serde(default)]
    pub sha256: String,
}

impl LauncherUpdateMeta {
    /// Metadata bawaan yang tertanam di biner Launcher.
    ///
    /// Sengaja TIDAK bergantung pada akun GitHub `Bent009` yang sedang
    /// ditinjau: memakai halaman MediaFire sebagai sumber, dan dapat
    /// ditimpa penuh lewat `config.json` (`launcher_update_url`) atau blok
    /// `launcher_update` pada manifest.
    pub fn embedded_default() -> Self {
        Self {
            version: CURRENT_LAUNCHER_VERSION.to_string(),
            url: "https://www.mediafire.com/file/ID_INSTALLER/Kota_Impian_RP_Launcher_setup.exe/file"
                .to_string(),
            size_bytes: 0,
            sha256: String::new(),
        }
    }

    /// True bila metadata cukup lengkap untuk mencoba unduhan.
    pub fn is_usable(&self) -> bool {
        let url = self.url.trim();
        (url.starts_with("http://") || url.starts_with("https://")) && !self.version.trim().is_empty()
    }
}

/// Hasil pemeriksaan pembaruan Launcher.
#[derive(Debug, Clone, Serialize)]
pub struct LauncherUpdateCheck {
    /// Versi Launcher yang sedang berjalan.
    pub current_version: String,
    /// Versi terbaru yang ditemukan di sumber metadata.
    pub latest_version: String,
    /// True bila versi remote lebih baru (perbandingan semver).
    pub update_available: bool,
    /// URL installer remote (bisa halaman MediaFire).
    pub url: String,
    /// Ukuran byte installer remote (0 = tidak diketahui).
    pub size_bytes: u64,
    /// SHA-256 installer remote (kosong = tidak diverifikasi).
    pub sha256: String,
    /// Asal metadata: `embedded` | `manifest` | `endpoint`.
    pub source: String,
    /// Pesan human-readable untuk UI.
    pub message: String,
}

/// Laporan hasil instalasi pembaruan Launcher.
#[derive(Debug, Clone, Serialize)]
pub struct LauncherUpdateInstallReport {
    /// Versi yang diunduh.
    pub version: String,
    /// Jalur installer sementara.
    pub installer_path: String,
    /// Ukuran byte installer terverifikasi.
    pub size_bytes: u64,
    /// SHA-256 installer terverifikasi.
    pub sha256: String,
    /// True bila installer sudah dijalankan.
    pub installer_started: bool,
}

/// Event progres unduhan installer.
#[derive(Debug, Clone, Serialize)]
pub struct LauncherUpdateProgress {
    /// Tahap: `resolving` | `downloading` | `verifying` | `launching` |
    /// `done` | `error`.
    pub stage: String,
    /// Persentase 0-100.
    pub percent: u8,
    /// Kecepatan unduhan (MB/s).
    pub speed_mbps: f64,
    /// Pesan human-readable.
    pub message: String,
    /// Bytes yang sudah diproses.
    pub bytes_done: u64,
    /// Total bytes (0 bila tidak diketahui).
    pub bytes_total: u64,
}

impl LauncherUpdateProgress {
    fn new(stage: &str, percent: u8, message: impl Into<String>) -> Self {
        Self {
            stage: stage.to_string(),
            percent: percent.min(100),
            speed_mbps: 0.0,
            message: message.into(),
            bytes_done: 0,
            bytes_total: 0,
        }
    }
}

// ---------------------------------------------------------------------------
// Semver
// ---------------------------------------------------------------------------

/// Uraikan versi semver sederhana (`MAJOR.MINOR.PATCH`) menjadi tuple angka.
///
/// Prefiks `v` dan sufiks pra-rilis (`-beta.1`) / build (`+exp`) diabaikan.
pub fn parse_version(value: &str) -> Option<(u64, u64, u64)> {
    let trimmed = value.trim();
    if trimmed.is_empty() {
        return None;
    }
    let trimmed = trimmed.strip_prefix('v').unwrap_or(trimmed);
    let core = trimmed
        .split(['-', '+'])
        .next()
        .unwrap_or("")
        .trim();
    if core.is_empty() {
        return None;
    }
    let mut parts = core.split('.');
    let major = parts.next()?.trim().parse::<u64>().ok()?;
    let minor = parts
        .next()
        .unwrap_or("0")
        .trim()
        .parse::<u64>()
        .unwrap_or(0);
    let patch = parts
        .next()
        .unwrap_or("0")
        .trim()
        .parse::<u64>()
        .unwrap_or(0);
    Some((major, minor, patch))
}

/// Bandingkan dua versi semver.
///
/// Mengembalikan `Ordering::Greater` bila `a` lebih baru dari `b`.
pub fn compare_versions(a: &str, b: &str) -> Ordering {
    match (parse_version(a), parse_version(b)) {
        (Some(x), Some(y)) => x.cmp(&y),
        // Versi yang bisa diurai dianggap lebih baru daripada yang rusak.
        (Some(_), None) => Ordering::Greater,
        (None, Some(_)) => Ordering::Less,
        (None, None) => a.trim().cmp(b.trim()),
    }
}

/// True bila `remote` lebih baru daripada `current`.
pub fn is_newer_version(current: &str, remote: &str) -> bool {
    compare_versions(remote, current) == Ordering::Greater
}

// ---------------------------------------------------------------------------
// Pengunduhan & verifikasi
// ---------------------------------------------------------------------------

/// Hitung SHA-256 berkas dengan streaming (memakai helper `base_game`).
pub fn sha256_of_file(path: &Path) -> Result<String, String> {
    base_game::sha256_of_file(path)
}

/// Lokasi berkas installer sementara (`%TEMP%\KotaImpianRP-Launcher-update.exe`).
pub fn temp_installer_path() -> PathBuf {
    std::env::temp_dir().join(UPDATE_TEMP_FILE_NAME)
}

/// Unduh installer sesuai metadata, verifikasi ukuran + SHA-256, lalu kembalikan
/// jalur berkas sementara yang siap dieksekusi.
pub fn download_update(
    meta: &LauncherUpdateMeta,
    mut on_progress: impl FnMut(LauncherUpdateProgress),
) -> Result<PathBuf, String> {
    if !meta.is_usable() {
        return Err(
            "Metadata pembaruan Launcher belum lengkap (versi / URL installer kosong).".to_string(),
        );
    }

    let dest = temp_installer_path();
    let _ = fs::remove_file(&dest);

    on_progress(LauncherUpdateProgress::new(
        "resolving",
        2,
        "Menghubungi sumber installer Launcher...",
    ));

    let client = reqwest::blocking::Client::builder()
        .user_agent("KotaImpianRP-Launcher/0.1 (+https://kotaimpianrp.id)")
        .timeout(std::time::Duration::from_secs(120))
        .connect_timeout(std::time::Duration::from_secs(20))
        .build()
        .map_err(|e| format!("Gagal inisialisasi HTTP client: {e}"))?;

    // Resolusi URL: biner langsung ATAU halaman HTML MediaFire
    // (resolver `id="downloadButton"` milik `base_game`).
    let direct_url = base_game::resolve_direct_url(&client, meta.url.trim())
        .map_err(|e| e.message)?;

    let resp = client
        .get(&direct_url)
        .send()
        .map_err(|e| format!("Gagal mengunduh installer Launcher: {e}"))?;

    let status = resp.status();
    if !status.is_success() {
        return Err(format!(
            "Server installer mengembalikan HTTP {status} untuk '{}'.",
            direct_url
        ));
    }

    let content_length = resp.content_length().unwrap_or(0);
    let total = if meta.size_bytes > 0 {
        meta.size_bytes
    } else {
        content_length
    };

    let mut file = File::create(&dest)
        .map_err(|e| format!("Gagal membuat berkas installer sementara: {e}"))?;

    let mut reader = resp;
    let mut buf = vec![0u8; CHUNK_SIZE];
    let mut written: u64 = 0;
    let mut last_tick = Instant::now();
    let mut last_bytes: u64 = 0;

    loop {
        let read = match reader.read(&mut buf) {
            Ok(0) => break,
            Ok(n) => n,
            Err(e) => {
                let _ = fs::remove_file(&dest);
                return Err(format!("Koneksi terputus saat mengunduh installer: {e}"));
            }
        };
        file.write_all(&buf[..read])
            .map_err(|e| format!("Gagal menyimpan installer sementara: {e}"))?;
        written += read as u64;

        let elapsed = last_tick.elapsed().as_secs_f64();
        if elapsed >= 0.35 {
            let speed = ((written.saturating_sub(last_bytes)) as f64 / elapsed) / (1024.0 * 1024.0);
            let pct = if total > 0 {
                5 + (85 * written / total)
            } else {
                5
            };
            on_progress(LauncherUpdateProgress {
                stage: "downloading".to_string(),
                percent: pct.min(90) as u8,
                speed_mbps: speed,
                message: format!("Mengunduh installer Launcher... {:.2} MB/s", speed),
                bytes_done: written,
                bytes_total: total,
            });
            last_tick = Instant::now();
            last_bytes = written;
        }
    }

    file.flush()
        .map_err(|e| format!("Gagal menyimpan installer sementara: {e}"))?;
    drop(file);

    // ---- Verifikasi ukuran byte ----
    let actual_size = fs::metadata(&dest)
        .map(|m| m.len())
        .map_err(|e| format!("Gagal membaca installer sementara: {e}"))?;

    if meta.size_bytes > 0 && actual_size != meta.size_bytes {
        let _ = fs::remove_file(&dest);
        return Err(format!(
            "Ukuran installer tidak cocok (diharapkan {} B, diterima {} B). Pembaruan dibatalkan.",
            meta.size_bytes, actual_size
        ));
    }

    // ---- Verifikasi SHA-256 ----
    on_progress(LauncherUpdateProgress::new(
        "verifying",
        92,
        "Memverifikasi SHA-256 installer Launcher...",
    ));

    let hash = sha256_of_file(&dest)?;
    if is_valid_sha256_hex(&meta.sha256) && !hash.eq_ignore_ascii_case(meta.sha256.trim()) {
        // Gagal keras: hapus berkas installer, JANGAN eksekusi.
        let _ = fs::remove_file(&dest);
        return Err(
            "Hash SHA-256 installer tidak cocok dengan metadata pembaruan. \
             Installer dibuang dan tidak dijalankan."
                .to_string(),
        );
    }

    on_progress(LauncherUpdateProgress::new(
        "verifying",
        98,
        "Installer terverifikasi. Menyiapkan pemasangan...",
    ));

    Ok(dest)
}

/// Jalankan installer NSIS secara terpisah (detached) supaya berkas `.exe`
/// Launcher yang sedang berjalan tidak terkunci Windows.
pub fn launch_installer(installer_path: &Path, silent: bool) -> Result<(), String> {
    if !installer_path.is_file() {
        return Err(format!(
            "Berkas installer tidak ditemukan: {:?}",
            installer_path
        ));
    }

    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt;

        let mut args = format!("start \"\" \"{}\"", installer_path.display());
        if silent {
            args.push_str(" /S");
        }

        let mut cmd = Command::new("cmd");
        cmd.current_dir(installer_path.parent().unwrap_or(Path::new(".")));
        // `raw_arg` dipakai agar argumen `cmd /C start "" "<path>"` tidak
        // di-escape ulang oleh quoting bawaan Rust (memakai `raw_arg` stabil
        // sejak Rust 1.62).
        cmd.raw_arg("/C").raw_arg(args);
        cmd.spawn()
            .map_err(|e| format!("Gagal menjalankan installer Launcher: {e}"))?;
        Ok(())
    }

    #[cfg(not(windows))]
    {
        let _ = silent;
        Command::new(installer_path)
            .spawn()
            .map_err(|e| format!("Gagal menjalankan installer Launcher: {e}"))?;
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// Test
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn temp_dir(tag: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!(
            "ki_launcher_update_test_{tag}_{}",
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn parses_semver_components() {
        assert_eq!(parse_version("0.1.0"), Some((0, 1, 0)));
        assert_eq!(parse_version("v1.2.3"), Some((1, 2, 3)));
        assert_eq!(parse_version("2.0"), Some((2, 0, 0)));
        assert_eq!(parse_version("1.2.3-beta.4"), Some((1, 2, 3)));
        assert_eq!(parse_version(""), None);
        assert_eq!(parse_version("abc"), None);
    }

    #[test]
    fn compares_versions_semantically() {
        assert_eq!(compare_versions("0.2.0", "0.1.9"), Ordering::Greater);
        assert_eq!(compare_versions("0.1.0", "0.1.0"), Ordering::Equal);
        assert_eq!(compare_versions("0.1.0", "0.1.1"), Ordering::Less);
        assert_eq!(compare_versions("0.10.0", "0.9.0"), Ordering::Greater);
        assert_eq!(compare_versions("1.0.0", "0.99.99"), Ordering::Greater);
    }

    #[test]
    fn detects_newer_remote_version() {
        assert!(is_newer_version("0.1.0", "0.1.1"));
        assert!(!is_newer_version("0.1.0", "0.1.0"));
        assert!(!is_newer_version("0.2.0", "0.1.9"));
    }

    #[test]
    fn rejects_download_when_metadata_incomplete() {
        let meta = LauncherUpdateMeta {
            version: "0.2.0".to_string(),
            url: String::new(),
            size_bytes: 0,
            sha256: String::new(),
        };
        assert!(!meta.is_usable());
        let err = download_update(&meta, |_| {}).unwrap_err();
        assert!(err.contains("belum lengkap"));
    }

    #[test]
    fn verifies_sha256_of_downloaded_file() {
        let dir = temp_dir("sha");
        let file = dir.join("installer.exe");
        fs::write(&file, b"abc").unwrap();
        let hash = sha256_of_file(&file).unwrap();
        assert_eq!(
            hash,
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
        );
        assert!(is_valid_sha256_hex(&hash));
        assert!(!is_valid_sha256_hex("bukan-hash"));
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn embedded_default_metadata_is_safe_and_versioned() {
        let meta = LauncherUpdateMeta::embedded_default();
        assert_eq!(meta.version, CURRENT_LAUNCHER_VERSION);
        assert!(meta.url.starts_with("https://"));
        assert!(!is_newer_version(CURRENT_LAUNCHER_VERSION, &meta.version));
    }

    #[test]
    fn parses_launcher_update_block_from_json() {
        let json = r#"{
          "launcher_update": {
            "version": "0.2.0",
            "url": "https://www.mediafire.com/file/ID_INSTALLER/Kota_Impian_RP_Launcher_setup.exe/file",
            "size_bytes": 0,
            "sha256": ""
          }
        }"#;
        let parsed: serde_json::Value = serde_json::from_str(json).unwrap();
        let meta: LauncherUpdateMeta =
            serde_json::from_value(parsed.get("launcher_update").cloned().unwrap()).unwrap();
        assert_eq!(meta.version, "0.2.0");
        assert!(meta.is_usable());
        assert!(is_newer_version("0.1.0", &meta.version));
    }
}
