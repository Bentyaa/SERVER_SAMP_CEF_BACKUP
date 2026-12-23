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
use logs::LogFolders;
use modpack_guard::{ModpackApplyReport, ModpackRestoreReport, ModpackScanReport};
use news::NewsFeed;
use query::{OnlinePlayersResult, ServerStatus};
use serde::Serialize;
use std::path::Path;
use tauri::Emitter;
use tauri_plugin_dialog::DialogExt;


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
    discord::validate_target(host == "127.0.0.1")?;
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
        .plugin(tauri_plugin_updater::Builder::new().build())
        .invoke_handler(tauri::generate_handler![
            load_config,
            save_config,
            is_developer_build,
            sync_remote_config,
            gta_source_mode,
            base_game_package_config,
            launcher_update::update_all,
            detect_gta_folder,
            pick_gta_folder,
            pick_install_dir,
            pick_base_archive,
            validate_gta_folder,
            query_server_status,
            query_online_players,
            fetch_news,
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
