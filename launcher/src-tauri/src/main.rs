#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod config;
mod gta;
mod news;
mod query;
mod safe_open;
mod updater;

use config::LauncherConfig;
use gta::GtaValidationResult;
use news::NewsFeed;
use query::{OnlinePlayersResult, ServerStatus};
use std::path::Path;
use tauri::Emitter;
use tauri_plugin_dialog::DialogExt;
use updater::SyncReport;

#[tauri::command]
fn load_config() -> LauncherConfig {
    config::load_config()
}

#[tauri::command]
fn save_config(config: LauncherConfig) -> Result<(), String> {
    config::save_config(&config)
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
fn launch_game(gta_path: String, host: String, port: u16, nickname: String) -> Result<String, String> {
    gta::launch_game_method_a(&gta_path, &host, port, &nickname)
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

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .invoke_handler(tauri::generate_handler![
            load_config,
            save_config,
            detect_gta_folder,
            pick_gta_folder,
            validate_gta_folder,
            query_server_status,
            query_online_players,
            fetch_news,
            sync_client_files,
            launch_game,
            open_folder,
            open_url
        ])
        .run(tauri::generate_context!())
        .expect("Gagal menjalankan Kota Impian RP Launcher");
}
