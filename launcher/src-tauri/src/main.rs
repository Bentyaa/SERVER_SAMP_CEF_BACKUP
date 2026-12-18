#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod base_game;
mod config;
mod gta;
mod launcher_update;
mod logs;
mod modpack_guard;
mod news;
mod query;
mod safe_open;
mod discord;
mod updater;

use base_game::{BaseGameInstallReport, BaseGamePackage};
use config::LauncherConfig;
use gta::GtaValidationResult;
use launcher_update::{LauncherUpdateCheck, LauncherUpdateInstallReport, LauncherUpdateMeta};
use logs::LogFolders;
use modpack_guard::{ModpackApplyReport, ModpackRestoreReport, ModpackScanReport};
use news::NewsFeed;
use query::{OnlinePlayersResult, ServerStatus};
use serde::Serialize;
use std::path::Path;
use tauri::Emitter;
use tauri_plugin_dialog::DialogExt;
use updater::SyncReport;

#[tauri::command]
fn load_config() -> LauncherConfig {
    config::load_config()
}

/// True bila biner ini adalah build **Developer** (feature Cargo `dev-tools`).
///
/// Build rilis pemain dibangun TANPA feature ini sehingga nilainya `false`
/// dan enam bagian konfigurasi infrastruktur disembunyikan sepenuhnya di UI.
#[tauri::command]
fn is_developer_build() -> bool {
    config::is_developer_build()
}

#[tauri::command]
fn save_config(config: LauncherConfig) -> Result<(), String> {
    config::save_config(&config)
}

/// Kembalikan mode sumber GTA aktif (`"local"` = Mode A, `"server"` = Mode B).
#[tauri::command]
fn gta_source_mode() -> String {
    let cfg = config::load_config();
    if cfg.uses_server_source() {
        config::GTA_SOURCE_MODE_SERVER.to_string()
    } else {
        config::GTA_SOURCE_MODE_LOCAL.to_string()
    }
}

/// Kembalikan konfigurasi paket GTA dasar (Mode B) dari konfigurasi tersimpan.
#[tauri::command]
fn base_game_package_config() -> BaseGamePackage {
    config::load_config().base_game_package()
}

#[tauri::command]
fn detect_gta_folder() -> Option<String> {
    gta::detect_gta_folder()
}

#[tauri::command]
fn pick_gta_folder(app: tauri::AppHandle) -> Option<String> {
    app.dialog()
        .file()
        .set_title("Pilih Folder Instalasi GTA San Andreas Anda")
        .blocking_pick_folder()
        .map(|p| p.to_string())
}

#[tauri::command]
fn validate_gta_folder(path: String) -> GtaValidationResult {
    gta::validate_gta_folder(&path)
}

/// Mode B — pilih folder tujuan instalasi (folder kosong / default `D:\Games\KotaImpianRP`).
#[tauri::command]
fn pick_install_dir(app: tauri::AppHandle) -> Option<String> {
    app.dialog()
        .file()
        .set_title("Pilih Folder Tujuan Instalasi GTA San Andreas")
        .blocking_pick_folder()
        .map(|p| p.to_string())
}

/// Mode B — pilih berkas arsip `.zip` hasil unduhan manual MediaFire.
#[tauri::command]
fn pick_base_archive(app: tauri::AppHandle) -> Option<String> {
    app.dialog()
        .file()
        .set_title("Pilih File .zip Hasil Unduhan (KotaImpian_GTA_Base.zip)")
        .add_filter("Arsip ZIP", &["zip"])
        .blocking_pick_file()
        .map(|p| p.to_string())
}

/// Mode B — unduh paket GTA dasar dari server (MediaFire), verifikasi SHA-256,
/// ekstrak ke folder tujuan, hapus arsip sementara, lalu dipanggil sinkronisasi
/// `manifest.json` oleh frontend agar `cef/client.dll` & `cef/renderer.exe`
/// selalu versi terbaru.
#[tauri::command]
async fn install_base_game(
    app: tauri::AppHandle,
    target_dir: String,
    package: BaseGamePackage,
) -> Result<BaseGameInstallReport, String> {
    let app_task = app.clone();
    let result = tauri::async_runtime::spawn_blocking(move || {
        base_game::install_package(Path::new(&target_dir), &package, |ev| {
            let _ = app_task.emit("basegame:progress", &ev);
        })
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task unduhan GTA dasar: {e}"))?;

    match result {
        Ok(report) => Ok(report),
        Err(err) => {
            let _ = app.emit(
                "basegame:progress",
                &base_game::BaseGameProgress {
                    stage: "error".to_string(),
                    percent: 0,
                    speed_mbps: 0.0,
                    current_file: String::new(),
                    message: err.message.clone(),
                    bytes_done: 0,
                    bytes_total: 0,
                    manual_download_required: err.manual_download_required,
                },
            );
            Err(err.message)
        }
    }
}

/// Mode B — fallback: pasang GTA dari arsip `.zip` lokal yang diunduh manual
/// (dipakai bila MediaFire menampilkan captcha / gagal di-resolve otomatis).
#[tauri::command]
async fn install_base_game_from_file(
    app: tauri::AppHandle,
    archive_path: String,
    target_dir: String,
    expected_sha256: String,
) -> Result<BaseGameInstallReport, String> {
    let app_task = app.clone();
    let result = tauri::async_runtime::spawn_blocking(move || {
        base_game::install_from_local_archive(
            Path::new(&archive_path),
            Path::new(&target_dir),
            &expected_sha256,
            |ev| {
                let _ = app_task.emit("basegame:progress", &ev);
            },
        )
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task ekstraksi arsip lokal: {e}"))?;

    match result {
        Ok(report) => Ok(report),
        Err(err) => {
            let _ = app.emit(
                "basegame:progress",
                &base_game::BaseGameProgress {
                    stage: "error".to_string(),
                    percent: 0,
                    speed_mbps: 0.0,
                    current_file: String::new(),
                    message: err.message.clone(),
                    bytes_done: 0,
                    bytes_total: 0,
                    manual_download_required: err.manual_download_required,
                },
            );
            Err(err.message)
        }
    }
}

/// Mode B — buka halaman unduhan paket GTA dasar di browser pengguna.
#[tauri::command]
fn open_base_game_in_browser(url: String) -> Result<(), String> {
    base_game::open_package_in_browser(&url)
        .map_err(|e| e.message)
}

// ---------------------------------------------------------------------------
// Sinkronisasi Konfigurasi Infrastruktur dari Endpoint Jarak Jauh
// ---------------------------------------------------------------------------

/// Hasil sinkronisasi konfigurasi infrastruktur dari endpoint jarak jauh.
#[derive(Debug, Clone, Serialize)]
pub struct RemoteConfigSyncResult {
    /// True bila ada nilai infrastruktur yang berubah & tersimpan.
    pub updated: bool,
    /// Asal konfigurasi: `remote` (endpoint_OK) | `cache` (offline, pakai cache
    /// lokal) | `fallback` (offline, pakai konstanta bawaan tertanam).
    pub source: String,
    /// Pesan human-readable untuk UI.
    pub message: String,
    /// Konfigurasi lokal terbaru (setelah sinkronisasi).
    pub config: LauncherConfig,
}

/// Ambil dokumen `launcher-update.json` dari endpoint bootstrap tunggal.
///
/// Endpoint default: [`config::DEFAULT_UPDATE_ENDPOINT`].
async fn fetch_update_document(url: &str) -> Result<serde_json::Value, String> {
    let trimmed = url.trim().to_string();
    if !(trimmed.starts_with("http://") || trimmed.starts_with("https://")) {
        return Err("URL sumber metadata harus diawali http:// atau https://.".to_string());
    }

    tauri::async_runtime::spawn_blocking(move || {
        let client = reqwest::blocking::Client::builder()
            .user_agent("KotaImpianRP-Launcher/0.1 (+https://kotaimpianrp.id)")
            .timeout(std::time::Duration::from_secs(30))
            .connect_timeout(std::time::Duration::from_secs(15))
            .build()
            .map_err(|e| format!("Gagal inisialisasi HTTP client: {e}"))?;

        let resp = client
            .get(trimmed)
            .send()
            .map_err(|e| format!("Gagal menghubungi sumber metadata: {e}"))?;

        let status = resp.status();
        if !status.is_success() {
            return Err(format!("Sumber metadata mengembalikan HTTP {status}."));
        }

        let body = resp
            .text()
            .map_err(|e| format!("Gagal membaca sumber metadata: {e}"))?;

        serde_json::from_str(&body).map_err(|e| format!("Metadata bukan JSON valid: {e}"))
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task metadata pembaruan: {e}"))?
}

/// Sinkronkan keenam nilai konfigurasi infrastruktur dari endpoint jarak jauh.
///
/// Alur:
///   1. Ambil `launcher-update.json` dari [`config::DEFAULT_UPDATE_ENDPOINT`].
///   2. Bila dokumen memuat blok `remote_config`, terapkan ke konfigurasi
///      lokal (nilai manual pemain pada keenam field ini DIABAIKAN agar
///      perubahan Developer langsung berlaku) lalu simpan ke `config.json`.
///   3. Bila koneksi gagal, pakai cache lokal terakhir yang valid; bila cache
///      tidak ada nilai valid, pakai konstanta bawaan tertanam di biner.
#[tauri::command]
async fn sync_remote_config() -> Result<RemoteConfigSyncResult, String> {
    let mut cfg = config::load_config();

    let doc = match fetch_update_document(config::DEFAULT_UPDATE_ENDPOINT).await {
        Ok(doc) => doc,
        Err(err) => {
            // Offline: pakai cache lokal terakhir (sudah termuat dari disk).
            // `apply_defaults()` pada `load_config` menjamin host/port/base_game
            // selalu punya nilai valid (bawaan tertanam bila cache kosong).
            cfg.apply_defaults();
            return Ok(RemoteConfigSyncResult {
                updated: false,
                source: "cache".to_string(),
                message: format!(
                    "Konfigurasi jarak jauh tidak dapat diambil ({err}). Memakai konfigurasi tersimpan di perangkat ini."
                ),
                config: cfg,
            });
        }
    };

    match config::parse_remote_config(&doc) {
        Some(remote) => {
            let changed = config::apply_remote_config(&mut cfg, &remote);
            if changed {
                config::save_config(&cfg)?;
            }
            cfg.apply_defaults();
            Ok(RemoteConfigSyncResult {
                updated: changed,
                source: "remote".to_string(),
                message: if changed {
                    "Konfigurasi infrastruktur disinkronkan dari server.".to_string()
                } else {
                    "Konfigurasi infrastruktur sudah sama dengan server.".to_string()
                },
                config: cfg,
            })
        }
        None => {
            // Dokumen valid namun tanpa blok `remote_config` (kompatibel mundur):
            // cache lokal tetap dipakai, tanpa error ke pemain.
            cfg.apply_defaults();
            Ok(RemoteConfigSyncResult {
                updated: false,
                source: "cache".to_string(),
                message: "Endpoint tidak memuat blok remote_config. Memakai konfigurasi tersimpan di perangkat ini."
                    .to_string(),
                config: cfg,
            })
        }
    }
}

// ---------------------------------------------------------------------------
// Self-Update Launcher ("Cek & Update Launcher")
// ---------------------------------------------------------------------------

/// Ambil metadata `launcher_update` dari sumber remote (endpoint JSON /
/// blok manifest), lalu bandingkan versinya dengan versi Launcher aktif.
///
/// Prioritas sumber:
///   1. `launcher_update_url` pada `config.json` (endpoint JSON bebas).
///   2. Blok `launcher_update` pada `manifest_url` (manifest runtime CEF).
///   3. Endpoint bootstrap tunggal [`config::DEFAULT_UPDATE_ENDPOINT`].
///   4. Metadata bawaan yang tertanam di biner Launcher.
#[tauri::command]
async fn check_launcher_update(
    manifest_url: Option<String>,
    update_url: Option<String>,
) -> Result<LauncherUpdateCheck, String> {
    let cfg = config::load_config();

    let endpoint = update_url
        .map(|u| u.trim().to_string())
        .filter(|u| !u.is_empty())
        .or_else(|| {
            let u = cfg.launcher_update_url.trim().to_string();
            if u.is_empty() {
                None
            } else {
                Some(u)
            }
        })
        .or_else(|| {
            manifest_url
                .map(|u| u.trim().to_string())
                .filter(|u| !u.is_empty())
        })
        .or_else(|| {
            let u = cfg.manifest_url.trim().to_string();
            if u.is_empty() {
                None
            } else {
                Some(u)
            }
        })
        .or_else(|| Some(config::DEFAULT_UPDATE_ENDPOINT.to_string()));

    let mut meta = LauncherUpdateMeta::embedded_default();
    let mut source = "embedded".to_string();

    if let Some(url) = endpoint {
        match fetch_launcher_update_meta(&url).await {
            Ok(Some(remote)) => {
                meta = remote;
                source = "remote".to_string();
            }
            Ok(None) => {
                source = "embedded".to_string();
            }
            Err(_) => {
                source = "embedded".to_string();
            }
        }
    }

    let current = launcher_update::CURRENT_LAUNCHER_VERSION.to_string();
    let latest = if meta.version.trim().is_empty() {
        current.clone()
    } else {
        meta.version.trim().to_string()
    };
    let update_available = launcher_update::is_newer_version(&current, &latest);

    let message = if update_available {
        format!(
            "Pembaruan Launcher tersedia: v{} (versi aktif v{}).",
            latest, current
        )
    } else {
        format!("Launcher sudah versi terbaru (v{}).", current)
    };

    Ok(LauncherUpdateCheck {
        current_version: current,
        latest_version: latest,
        update_available,
        url: meta.url.clone(),
        size_bytes: meta.size_bytes,
        sha256: meta.sha256.clone(),
        source,
        message,
    })
}

/// Unduh metadata `launcher_update` dari endpoint/manifest remote.
///
/// Mengembalikan `None` bila sumber tidak memuat blok `launcher_update`.
async fn fetch_launcher_update_meta(url: &str) -> Result<Option<LauncherUpdateMeta>, String> {
    let trimmed = url.trim().to_string();
    if !(trimmed.starts_with("http://") || trimmed.starts_with("https://")) {
        return Err("URL sumber metadata pembaruan harus diawali http:// atau https://.".to_string());
    }

    let result = tauri::async_runtime::spawn_blocking(move || {
        let client = reqwest::blocking::Client::builder()
            .user_agent("KotaImpianRP-Launcher/0.1 (+https://kotaimpianrp.id)")
            .timeout(std::time::Duration::from_secs(30))
            .connect_timeout(std::time::Duration::from_secs(15))
            .build()
            .map_err(|e| format!("Gagal inisialisasi HTTP client: {e}"))?;

        let resp = client
            .get(trimmed)
            .send()
            .map_err(|e| format!("Gagal menghubungi sumber metadata: {e}"))?;

        let status = resp.status();
        if !status.is_success() {
            return Err(format!("Sumber metadata mengembalikan HTTP {status}."));
        }

        let body = resp
            .text()
            .map_err(|e| format!("Gagal membaca sumber metadata: {e}"))?;

        let value: serde_json::Value =
            serde_json::from_str(&body).map_err(|e| format!("Metadata bukan JSON valid: {e}"))?;

        // Blok `launcher_update` di level atas.
        if let Some(block) = value.get("launcher_update") {
            let meta: LauncherUpdateMeta =
                serde_json::from_value(block.clone()).map_err(|e| format!("Blok launcher_update tidak valid: {e}"))?;
            return Ok(Some(meta));
        }

        // Endpoint JSON bisa langsung berisi blok metadata.
        if value.get("url").is_some() && value.get("version").is_some() {
            let meta: LauncherUpdateMeta =
                serde_json::from_value(value).map_err(|e| format!("Metadata launcher_update tidak valid: {e}"))?;
            return Ok(Some(meta));
        }

        Ok(None)
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task metadata pembaruan: {e}"))?;

    result
}

/// Unduh installer Launcher baru, verifikasi ukuran + SHA-256, jalankan
/// installer NSIS secara terpisah, lalu tutup Launcher yang sedang berjalan
/// agar berkas `.exe` lama tidak terkunci Windows.
#[tauri::command]
async fn install_launcher_update(
    app: tauri::AppHandle,
    meta: LauncherUpdateMeta,
    silent: Option<bool>,
) -> Result<LauncherUpdateInstallReport, String> {
    let app_task = app.clone();
    let meta_clone = meta.clone();

    let result = tauri::async_runtime::spawn_blocking(move || {
        launcher_update::download_update(&meta_clone, |ev| {
            let _ = app_task.emit(launcher_update::LAUNCHER_UPDATE_EVENT, &ev);
        })
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task unduhan installer: {e}"))?;

    let installer_path = match result {
        Ok(path) => path,
        Err(err) => {
            let _ = app.emit(
                launcher_update::LAUNCHER_UPDATE_EVENT,
                &launcher_update::LauncherUpdateProgress {
                    stage: "error".to_string(),
                    percent: 0,
                    speed_mbps: 0.0,
                    message: err.clone(),
                    bytes_done: 0,
                    bytes_total: 0,
                },
            );
            return Err(err);
        }
    };

    let size_bytes = std::fs::metadata(&installer_path)
        .map(|m| m.len())
        .unwrap_or(0);
    let sha256 = launcher_update::sha256_of_file(&installer_path).unwrap_or_default();

    let _ = app.emit(
        launcher_update::LAUNCHER_UPDATE_EVENT,
        &launcher_update::LauncherUpdateProgress {
            stage: "launching".to_string(),
            percent: 99,
            speed_mbps: 0.0,
            message: "Menjalankan installer Launcher baru...".to_string(),
            bytes_done: size_bytes,
            bytes_total: size_bytes,
        },
    );

    launcher_update::launch_installer(&installer_path, silent.unwrap_or(false))?;

    // Beri jeda kecil agar installer sempat naik sebelum Launcher ditutup.
    std::thread::sleep(std::time::Duration::from_millis(600));

    let _ = app.emit(
        launcher_update::LAUNCHER_UPDATE_EVENT,
        &launcher_update::LauncherUpdateProgress {
            stage: "done".to_string(),
            percent: 100,
            speed_mbps: 0.0,
            message: "Installer dijalankan. Menutup Launcher...".to_string(),
            bytes_done: size_bytes,
            bytes_total: size_bytes,
        },
    );

    let report = LauncherUpdateInstallReport {
        version: meta.version.clone(),
        installer_path: installer_path.to_string_lossy().to_string(),
        size_bytes,
        sha256,
        installer_started: true,
    };

    // Tutup Launcher sekarang agar installer dapat menimpa berkas `.exe` lama.
    app.exit(0);

    Ok(report)
}

#[tauri::command]
fn query_server_status(host: String, port: u16) -> ServerStatus {
    query::query_server(&host, port)
}

#[tauri::command]
async fn query_online_players(host: String, port: u16) -> OnlinePlayersResult {
    tauri::async_runtime::spawn_blocking(move || query::query_online_players(&host, port))
        .await
        .unwrap_or_else(|_| OnlinePlayersResult {
            status: "error".to_string(),
            message: "Gagal menjalankan task query pemain.".to_string(),
            total_online: None,
            players: Vec::new(),
        })
}

#[tauri::command]
fn fetch_news(news_url: String) -> NewsFeed {
    news::fetch_news(&news_url)
}

#[tauri::command]
async fn sync_client_files(
    app: tauri::AppHandle,
    gta_path: String,
    manifest_url: String,
) -> Result<SyncReport, String> {
    tauri::async_runtime::spawn_blocking(move || {
        updater::sync_from_url_with_progress(Path::new(&gta_path), &manifest_url, |ev| {
            let _ = app.emit("sync:progress", &ev);
        })
    })
    .await
    .map_err(|e| format!("Gagal menjalankan task sinkronisasi: {e}"))?
}

#[tauri::command]
async fn logout_discord() -> Result<(),String> { discord::logout().await }

#[tauri::command]
async fn launch_game(gta_path: String, host: String, port: u16, nickname: String) -> Result<String, String> {
    let validation = gta::validate_gta_folder(&gta_path);
    if !validation.valid {
        return Err(validation.message);
    }
    modpack_guard::ensure_plugins(Path::new(&gta_path))?;
    if !((host == config::DEFAULT_SERVER_HOST && port == config::DEFAULT_SERVER_PORT)
        || (host == "127.0.0.1" && port == 7777))
    {
        return Err("Server di luar daftar EVOSTATE".into());
    }
    discord::authorize(Path::new(&gta_path)).await?;
    gta::launch_game_method_a(&gta_path, &host, port, &nickname)
}

#[tauri::command]
fn scan_modpack_compatibility(gta_path: String) -> ModpackScanReport {
    modpack_guard::scan_modpack(Path::new(&gta_path))
}

#[tauri::command]
fn apply_modpack_compatibility(gta_path: String) -> Result<ModpackApplyReport, String> {
    modpack_guard::apply_modpack_compatibility(Path::new(&gta_path))
}

#[tauri::command]
fn restore_modpack_backup(gta_path: String) -> Result<ModpackRestoreReport, String> {
    modpack_guard::restore_modpack_backup(Path::new(&gta_path))
}

#[tauri::command]
fn open_folder(path: String) -> Result<(), String> {
    let cfg = config::load_config();
    safe_open::open_folder(&path, Some(&cfg.gta_path), &config::config_dir_path())
}

#[tauri::command]
fn open_url(url: String) -> Result<(), String> {
    safe_open::open_url(&url)
}

/// Buka folder log SA-MP (instalasi GTA:SA) dan folder log CEF
/// (`Documents\GTA San Andreas User Files\cef`) di Windows Explorer.
/// Fitur bantu QA: log dikirim ke developer untuk analisis bug.
#[tauri::command]
fn open_log_folders() -> Result<LogFolders, String> {
    let cfg = config::load_config();
    logs::open_log_folders(&cfg.gta_path)
}

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .invoke_handler(tauri::generate_handler![
            load_config,
            save_config,
            is_developer_build,
            sync_remote_config,
            gta_source_mode,
            base_game_package_config,
            check_launcher_update,
            install_launcher_update,
            detect_gta_folder,
            pick_gta_folder,
            pick_install_dir,
            pick_base_archive,
            validate_gta_folder,
            query_server_status,
            query_online_players,
            fetch_news,
            sync_client_files,
            install_base_game,
            install_base_game_from_file,
            open_base_game_in_browser,
            logout_discord,
            launch_game,
            scan_modpack_compatibility,
            apply_modpack_compatibility,
            restore_modpack_backup,
            open_folder,
            open_url,
            open_log_folders
        ])
        .run(tauri::generate_context!())
        .expect("Gagal menjalankan Kota Impian RP Launcher");
}
