use serde::{Deserialize, Serialize};
use std::fs;
use std::path::PathBuf;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LauncherConfig {
    pub gta_path: String,
    pub nickname: String,
    pub server_host: String,
    pub server_port: u16,
    pub manifest_url: String,
    pub news_url: String,
}

impl Default for LauncherConfig {
    fn default() -> Self {
        Self {
            gta_path: String::new(),
            nickname: "Warga_Baru".to_string(),
            server_host: "127.0.0.1".to_string(),
            server_port: 7777,
            manifest_url: String::new(),
            news_url: String::new(),
        }
    }
}

pub fn config_dir_path() -> PathBuf {
    let base = std::env::var("LOCALAPPDATA")
        .map(PathBuf::from)
        .unwrap_or_else(|_| std::env::temp_dir());
    base.join("NusantaraRP-Launcher")
}

fn config_file_path() -> PathBuf {
    config_dir_path().join("config.json")
}

pub fn load_config() -> LauncherConfig {
    let path = config_file_path();
    match fs::read_to_string(&path) {
        Ok(content) => serde_json::from_str(&content).unwrap_or_default(),
        Err(_) => LauncherConfig::default(),
    }
}

pub fn save_config(cfg: &LauncherConfig) -> Result<(), String> {
    let path = config_file_path();
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Gagal membuat folder konfigurasi: {e}"))?;
    }
    let json = serde_json::to_string_pretty(cfg)
        .map_err(|e| format!("Gagal serialisasi konfigurasi: {e}"))?;
    fs::write(&path, json).map_err(|e| format!("Gagal menulis konfigurasi: {e}"))
}
