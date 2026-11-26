use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};

pub const CONFIG_DIR_NAME: &str = "KotaImpianRP-Launcher";
pub const LEGACY_CONFIG_DIR_NAME: &str = "NusantaraRP-Launcher";
const CONFIG_FILE_NAME: &str = "config.json";

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq)]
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

fn local_app_data_base() -> PathBuf {
    std::env::var("LOCALAPPDATA")
        .map(PathBuf::from)
        .unwrap_or_else(|_| std::env::temp_dir())
}

pub fn config_dir_path_in_base(base: &Path) -> PathBuf {
    base.join(CONFIG_DIR_NAME)
}

pub fn legacy_config_dir_path_in_base(base: &Path) -> PathBuf {
    base.join(LEGACY_CONFIG_DIR_NAME)
}

pub fn config_dir_path() -> PathBuf {
    config_dir_path_in_base(&local_app_data_base())
}

/// Migrasi satu arah dari `%LOCALAPPDATA%\NusantaraRP-Launcher\config.json`
/// ke `%LOCALAPPDATA%\KotaImpianRP-Launcher\config.json`.
/// Hanya berjalan bila folder baru belum ada dan folder lama (berisi `config.json`) ada.
/// File & folder lama TIDAK dihapus.
pub fn migrate_legacy_config_in_base(base: &Path) -> Result<bool, String> {
    let new_dir = config_dir_path_in_base(base);
    if new_dir.exists() {
        return Ok(false);
    }

    let old_dir = legacy_config_dir_path_in_base(base);
    if !old_dir.is_dir() {
        return Ok(false);
    }

    let old_file = old_dir.join(CONFIG_FILE_NAME);
    if !old_file.is_file() {
        return Ok(false);
    }

    fs::create_dir_all(&new_dir)
        .map_err(|e| format!("Gagal membuat folder konfigurasi baru saat migrasi: {e}"))?;
    let new_file = new_dir.join(CONFIG_FILE_NAME);
    fs::copy(&old_file, &new_file)
        .map_err(|e| format!("Gagal menyalin konfigurasi lama saat migrasi: {e}"))?;
    Ok(true)
}

pub fn load_config_in_base(base: &Path) -> LauncherConfig {
    let _ = migrate_legacy_config_in_base(base);
    let path = config_dir_path_in_base(base).join(CONFIG_FILE_NAME);
    match fs::read_to_string(&path) {
        Ok(content) => serde_json::from_str(&content).unwrap_or_default(),
        Err(_) => LauncherConfig::default(),
    }
}

pub fn save_config_in_base(base: &Path, cfg: &LauncherConfig) -> Result<(), String> {
    let _ = migrate_legacy_config_in_base(base);
    let path = config_dir_path_in_base(base).join(CONFIG_FILE_NAME);
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)
            .map_err(|e| format!("Gagal membuat folder konfigurasi: {e}"))?;
    }
    let json = serde_json::to_string_pretty(cfg)
        .map_err(|e| format!("Gagal serialisasi konfigurasi: {e}"))?;
    fs::write(&path, json).map_err(|e| format!("Gagal menulis konfigurasi: {e}"))
}

pub fn load_config() -> LauncherConfig {
    load_config_in_base(&local_app_data_base())
}

pub fn save_config(cfg: &LauncherConfig) -> Result<(), String> {
    save_config_in_base(&local_app_data_base(), cfg)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn make_temp_base(tag: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!(
            "ki_config_test_{tag}_{}",
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn migrates_legacy_config_when_new_dir_missing_and_preserves_old_file() {
        let base = make_temp_base("migrate_ok");
        let old_dir = legacy_config_dir_path_in_base(&base);
        fs::create_dir_all(&old_dir).unwrap();

        let legacy_cfg = LauncherConfig {
            gta_path: r"D:\Games\GTA San Andreas".to_string(),
            nickname: "Budi_Santoso".to_string(),
            server_host: "127.0.0.1".to_string(),
            server_port: 7777,
            manifest_url: "https://cdn.example.com/manifest.json".to_string(),
            news_url: "https://cdn.example.com/news.json".to_string(),
        };
        let legacy_json = serde_json::to_string_pretty(&legacy_cfg).unwrap();
        let old_file = old_dir.join(CONFIG_FILE_NAME);
        fs::write(&old_file, &legacy_json).unwrap();

        let migrated = migrate_legacy_config_in_base(&base).unwrap();
        assert!(migrated, "Migrasi harus menyalin config lama saat folder baru belum ada");

        let new_file = config_dir_path_in_base(&base).join(CONFIG_FILE_NAME);
        assert!(new_file.is_file(), "config.json baru harus terbuat");
        assert!(old_file.is_file(), "config.json lama tidak boleh dihapus");
        assert_eq!(fs::read_to_string(&old_file).unwrap(), legacy_json);

        let loaded = load_config_in_base(&base);
        assert_eq!(loaded, legacy_cfg);

        // Panggilan ulang tidak melakukan migrasi lagi karena folder baru sudah ada
        assert!(!migrate_legacy_config_in_base(&base).unwrap());

        let _ = fs::remove_dir_all(&base);
    }

    #[test]
    fn skips_migration_when_new_dir_already_exists() {
        let base = make_temp_base("skip_existing");
        let old_dir = legacy_config_dir_path_in_base(&base);
        let new_dir = config_dir_path_in_base(&base);
        fs::create_dir_all(&old_dir).unwrap();
        fs::create_dir_all(&new_dir).unwrap();

        let legacy_cfg = LauncherConfig {
            nickname: "Nama_Lama".to_string(),
            ..LauncherConfig::default()
        };
        let new_cfg = LauncherConfig {
            nickname: "Nama_Baru".to_string(),
            ..LauncherConfig::default()
        };
        fs::write(
            old_dir.join(CONFIG_FILE_NAME),
            serde_json::to_string_pretty(&legacy_cfg).unwrap(),
        )
        .unwrap();
        fs::write(
            new_dir.join(CONFIG_FILE_NAME),
            serde_json::to_string_pretty(&new_cfg).unwrap(),
        )
        .unwrap();

        let migrated = migrate_legacy_config_in_base(&base).unwrap();
        assert!(!migrated, "Migrasi harus dilewati jika folder baru sudah ada");

        let loaded = load_config_in_base(&base);
        assert_eq!(loaded.nickname, "Nama_Baru");

        let _ = fs::remove_dir_all(&base);
    }

    #[test]
    fn skips_migration_when_legacy_dir_or_file_missing() {
        let base = make_temp_base("no_legacy");
        assert!(!migrate_legacy_config_in_base(&base).unwrap());
        assert!(!config_dir_path_in_base(&base).exists());

        // Folder lama ada tapi tanpa config.json -> tidak membuat folder baru
        fs::create_dir_all(legacy_config_dir_path_in_base(&base)).unwrap();
        assert!(!migrate_legacy_config_in_base(&base).unwrap());
        assert!(!config_dir_path_in_base(&base).exists());

        let loaded = load_config_in_base(&base);
        assert_eq!(loaded, LauncherConfig::default());

        let _ = fs::remove_dir_all(&base);
    }
}
