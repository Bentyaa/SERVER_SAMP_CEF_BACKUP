use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};

pub const CONFIG_DIR_NAME: &str = "KotaImpianRP-Launcher";
pub const LEGACY_CONFIG_DIR_NAME: &str = "NusantaraRP-Launcher";
const CONFIG_FILE_NAME: &str = "config.json";

/// Mode sumber GTA San Andreas pada Launcher.
///
/// - `local`  : Mode A — memakai GTA:SA milik pengguna sendiri (folder valid
///              berisi `gta_sa.exe`), lalu langsung sinkronisasi `manifest.json`.
/// - `server` : Mode B — mengunduh paket GTA dasar dari server (MediaFire),
///              memverifikasi SHA-256, mengekstrak, lalu sinkronisasi manifest.
pub const GTA_SOURCE_MODE_LOCAL: &str = "local";
pub const GTA_SOURCE_MODE_SERVER: &str = "server";

/// Folder tujuan default Mode B (instalasi kosong).
pub const DEFAULT_SERVER_INSTALL_DIR: &str = r"D:\Games\KotaImpianRP";

/// Server produksi EVOSTATE ROLEPLAY (Azure Indonesia Central).
/// Port SA-MP = 7022, port jaringan CEF = 8022 (Extra / helper `cef_port`).
pub const DEFAULT_SERVER_HOST: &str = "play.novastate.my.id";
pub const DEFAULT_SERVER_PORT: u16 = 7022;

// Cache lama dan metadata Worker sebelum migrasi Azure.
fn is_legacy_server(host: &str, port: u16) -> bool {
    match host.trim() {
        "31.58.143.154" => matches!(port, 7022 | 17721),
        DEFAULT_SERVER_HOST => port == 17721,
        _ => false,
    }
}

/// Endpoint bootstrap tunggal untuk seluruh konfigurasi infrastruktur.
///
/// Worker Cloudflare `launcher-update` menyajikan satu dokumen JSON
/// (`launcher-update.json`) yang memuat blok `launcher_update` (metadata
/// installer Launcher) dan blok opsional `remote_config` (konfigurasi
/// infrastruktur: paket GTA dasar, manifest, news, Discord, alamat server).
///
///_build Player_ mengambil dokumen ini secara otomatis setiap Launcher dibuka
/// dan setiap kali pemain menekan "Cek Update Launcher", sehingga pemain
/// TIDAK PERLU melihat, mengisi, atau memahami URL/alamat server.
pub const DEFAULT_UPDATE_ENDPOINT: &str =
    "https://launcher-update.bentyaa.workers.dev/launcher-update.json";

// ---------------------------------------------------------------------------
// Default Mode B (paket GTA dasar) — TERTANAM LANGSUNG DI BINER LAUNCHER
// ---------------------------------------------------------------------------
// Nilai-nilai di bawah dipakai otomatis oleh Launcher sehingga pemain baru
// TIDAK perlu membuka tab Pengaturan, menyalin tautan, atau mengetik URL
// manual. Seluruh nilai tetap dapat ditimpa lewat `config.json` (Settings) bila
// paket di-host ulang di lokasi lain.

/// Nama arsip paket GTA dasar.
pub const DEFAULT_BASE_GAME_FILENAME: &str = "KotaImpian_GTA_Base.zip";
/// Halaman unduhan paket GTA dasar (MediaFire).
pub const DEFAULT_BASE_GAME_URL: &str =
    "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file";
/// Ukuran arsip gabungan (1.241.969.325 byte ≈ 1,16 GiB).
pub const DEFAULT_BASE_GAME_SIZE_BYTES: u64 = 1_241_969_325;
/// SHA-256 arsip gabungan (verifikasi wajib sebelum ekstraksi).
pub const DEFAULT_BASE_GAME_SHA256: &str =
    "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61";

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq)]
pub struct LauncherConfig {
    pub gta_path: String,
    pub nickname: String,
    pub server_host: String,
    pub server_port: u16,
    pub manifest_url: String,
    pub news_url: String,
    /// URL Discord komunitas (HANYA skema `https://` yang diterima).
    /// Disinkronkan otomatis dari endpoint jarak jauh pada build Player.
    #[serde(default)]
    pub discord_url: String,
    /// Mode sumber GTA: `"local"` (Mode A) atau `"server"` (Mode B).
    #[serde(default = "default_gta_source_mode")]
    pub gta_source_mode: String,
    /// Folder tujuan instalasi Mode B (unduhan GTA dari server).
    #[serde(default = "default_server_install_dir")]
    pub gta_install_dir: String,
    /// Konfigurasi paket GTA dasar (Mode B): URL MediaFire, ukuran, SHA-256,
    /// dan opsional daftar `parts` bila arsip dipecah per ~1 GB.
    #[serde(default)]
    pub base_game: BaseGameConfig,
    /// Endpoint JSON opsional yang memuat metadata `launcher_update`
    /// (Cloudflare R2 / Pages / raw JSON / halaman MediaFire).
    /// Kosong = pakai blok `launcher_update` dari `manifest_url` atau metadata
    /// bawaan yang tertanam di biner Launcher.
    #[serde(default)]
    pub launcher_update_url: String,
}

fn default_gta_source_mode() -> String {
    GTA_SOURCE_MODE_LOCAL.to_string()
}

fn default_server_install_dir() -> String {
    DEFAULT_SERVER_INSTALL_DIR.to_string()
}

/// Konfigurasi paket GTA dasar yang diunduh pada Mode B.
///
/// `Default` memakai nilai paket GTA dasar yang TERTANAM di biner Launcher
/// (lihat konstanta `DEFAULT_BASE_GAME_*`).
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq)]
pub struct BaseGameConfig {
    /// Nama arsip gabungan (mis. `KotaImpian_GTA_Base.zip`).
    #[serde(default)]
    pub filename: String,
    /// URL arsip penuh (bisa halaman MediaFire).
    #[serde(default)]
    pub url: String,
    /// Ukuran byte arsip gabungan (0 = abaikan verifikasi ukuran).
    #[serde(default)]
    pub size_bytes: u64,
    /// SHA-256 arsip gabungan (64 hex, kosong = abaikan verifikasi hash).
    #[serde(default)]
    pub sha256: String,
    /// Daftar part berurutan bila arsip dipecah.
    #[serde(default)]
    pub parts: Vec<BaseGamePartConfig>,
}

/// Satu part arsip (dipakai bila arsip dipecah per ~1 GB).
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct BaseGamePartConfig {
    #[serde(default)]
    pub filename: String,
    #[serde(default)]
    pub url: String,
    #[serde(default)]
    pub size_bytes: u64,
    #[serde(default)]
    pub sha256: String,
}

impl Default for BaseGameConfig {
    fn default() -> Self {
        Self {
            filename: DEFAULT_BASE_GAME_FILENAME.to_string(),
            url: DEFAULT_BASE_GAME_URL.to_string(),
            size_bytes: DEFAULT_BASE_GAME_SIZE_BYTES,
            sha256: DEFAULT_BASE_GAME_SHA256.to_string(),
            parts: Vec::new(),
        }
    }
}

/// Konfigurasi infrastruktur yang ditarik dari endpoint jarak jauh
/// (blok `remote_config` pada dokumen `launcher-update.json`).
///
/// Bentuk JSON yang didukung:
/// ```json
/// {
///   "remote_config": {
///     "base_game": { "filename": "...", "url": "...", "size_bytes": 0, "sha256": "..." },
///     "manifest_url": "https://.../manifest.json",
///     "launcher_update_url": "https://.../launcher-update.json",
///     "news_feed_url": "https://.../news.json",
///     "discord_url": "https://discord.gg/...",
///     "server": { "host": "play.novastate.my.id", "port": 7022 }
///   }
/// }
/// ```
///
/// Parser bersifat kompatibel mundur: dokumen yang HANYA memuat blok
/// `launcher_update` (tanpa `remote_config`) tetap valid dan tidak
/// menghasilkan error ke pemain.
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct RemoteConfig {
    /// Konfigurasi paket GTA dasar (Mode B). `None` = blok tidak ada di
    /// dokumen remote -> konfigurasi paket lokal TIDAK disentuh.
    #[serde(default)]
    pub base_game: Option<BaseGameConfig>,
    /// Manifest runtime CEF. String kosong = lewati sinkronisasi manifest
    /// eksternal tanpa memunculkan error ke pemain.
    #[serde(default)]
    pub manifest_url: String,
    /// Endpoint metadata pembaruan Launcher (opsional, untuk migrasi domain).
    #[serde(default)]
    pub launcher_update_url: String,
    /// Endpoint feed berita server.
    #[serde(default)]
    pub news_feed_url: String,
    /// URL Discord komunitas (hanya `https://` yang diizinkan).
    #[serde(default)]
    pub discord_url: String,
    /// Alamat server SA-MP (host + port). `None` = blok tidak ada di dokumen
    /// remote -> alamat server lokal TIDAK disentuh.
    #[serde(default)]
    pub server: Option<RemoteServerConfig>,
}

/// Alamat server SA-MP dari endpoint jarak jauh.
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct RemoteServerConfig {
    #[serde(default)]
    pub host: String,
    #[serde(default)]
    pub port: u16,
}

/// True bila biner ini dibangun dengan feature Cargo `dev-tools`
/// (build Developer). Build rilis pemain mem-features ini MATI.
pub fn is_developer_build() -> bool {
    cfg!(feature = "dev-tools")
}

/// Ekstrak blok `remote_config` dari dokumen `launcher-update.json`.
///
/// Mengembalikan `None` bila dokumen tidak memuat blok tersebut (kasus
/// kompatibel mundur: dokumen hanya berisi `launcher_update`).
pub fn parse_remote_config(document: &serde_json::Value) -> Option<RemoteConfig> {
    let block = document.get("remote_config")?;
    if !block.is_object() {
        return None;
    }
    serde_json::from_value::<RemoteConfig>(block.clone()).ok()
}

/// Terapkan konfigurasi infrastruktur remote ke konfigurasi lokal.
///
/// Aturan:
///   - Field remote yang kosong TIDAK menimpa cache lokal (cache terakhir
///     yang valid tetap dipakai).
///   - `discord_url` hanya diterima bila skema `https://`.
///   - `base_game.parts` dari remote dipertahankan bila ada.
///
/// Mengembalikan `true` bila ada nilai yang berubah.
pub fn apply_remote_config(cfg: &mut LauncherConfig, remote: &RemoteConfig) -> bool {
    let mut changed = false;

    // 1. Konfigurasi paket GTA dasar (Mode B).
    if let Some(bg) = &remote.base_game {
        if !bg.filename.trim().is_empty() && bg.filename != cfg.base_game.filename {
            cfg.base_game.filename = bg.filename.clone();
            changed = true;
        }
        if !bg.url.trim().is_empty() && bg.url != cfg.base_game.url {
            cfg.base_game.url = bg.url.clone();
            changed = true;
        }
        if bg.size_bytes != 0 && bg.size_bytes != cfg.base_game.size_bytes {
            cfg.base_game.size_bytes = bg.size_bytes;
            changed = true;
        }
        if !bg.sha256.trim().is_empty() && bg.sha256 != cfg.base_game.sha256 {
            cfg.base_game.sha256 = bg.sha256.clone();
            changed = true;
        }
        if !bg.parts.is_empty() && bg.parts != cfg.base_game.parts {
            cfg.base_game.parts = bg.parts.clone();
            changed = true;
        }
    }

    // 2. Manifest URL (kosong = lewati sinkronisasi manifest eksternal).
    if !remote.manifest_url.trim().is_empty() && remote.manifest_url != cfg.manifest_url {
        cfg.manifest_url = remote.manifest_url.clone();
        changed = true;
    }

    // 3. Endpoint metadata pembaruan Launcher (opsional).
    if !remote.launcher_update_url.trim().is_empty()
        && remote.launcher_update_url != cfg.launcher_update_url
    {
        cfg.launcher_update_url = remote.launcher_update_url.clone();
        changed = true;
    }

    // 4. News Feed URL.
    if !remote.news_feed_url.trim().is_empty() && remote.news_feed_url != cfg.news_url {
        cfg.news_url = remote.news_feed_url.clone();
        changed = true;
    }

    // 5. URL Discord komunitas (hanya `https://`).
    if !remote.discord_url.trim().is_empty() {
        let candidate = remote.discord_url.trim();
        if candidate.to_ascii_lowercase().starts_with("https://") && candidate != cfg.discord_url {
            cfg.discord_url = candidate.to_string();
            changed = true;
        }
    }

    // 6. Alamat server (host & port).
    if let Some(server) = remote
        .server
        .as_ref()
        .filter(|s| !is_legacy_server(&s.host, s.port))
    {
        if !server.host.trim().is_empty() && server.host != cfg.server_host {
            cfg.server_host = server.host.clone();
            changed = true;
        }
        if server.port != 0 && server.port != cfg.server_port {
            cfg.server_port = server.port;
            changed = true;
        }
    }

    changed
}

impl LauncherConfig {
    /// Isi ulang field yang kosong dengan nilai bawaan (tertanam di biner).
    ///
    /// Dipanggil setiap kali konfigurasi dimuat sehingga `config.json` lama
    /// (yang belum punya paket GTA dasar / host / folder tujuan) otomatis
    /// mendapat nilai Mode B tanpa perlu input manual dari pemain.
    pub fn apply_defaults(&mut self) {
        if is_legacy_server(&self.server_host, self.server_port) {
            self.server_host = DEFAULT_SERVER_HOST.to_string();
            self.server_port = DEFAULT_SERVER_PORT;
        }
        if self.server_host.trim().is_empty() {
            self.server_host = DEFAULT_SERVER_HOST.to_string();
        }
        if self.server_port == 0 {
            self.server_port = DEFAULT_SERVER_PORT;
        }
        if self.gta_source_mode.trim().is_empty() {
            self.gta_source_mode = default_gta_source_mode();
        }
        if self.gta_install_dir.trim().is_empty() {
            self.gta_install_dir = default_server_install_dir();
        }
        if self.base_game.filename.trim().is_empty() {
            self.base_game.filename = DEFAULT_BASE_GAME_FILENAME.to_string();
        }
        if self.base_game.url.trim().is_empty() {
            self.base_game.url = DEFAULT_BASE_GAME_URL.to_string();
        }
        if self.base_game.size_bytes == 0 {
            self.base_game.size_bytes = DEFAULT_BASE_GAME_SIZE_BYTES;
        }
        if self.base_game.sha256.trim().is_empty() {
            self.base_game.sha256 = DEFAULT_BASE_GAME_SHA256.to_string();
        }
    }
    /// True bila mode sumber GTA adalah Mode B (unduh dari server).
    pub fn uses_server_source(&self) -> bool {
        self.gta_source_mode.eq_ignore_ascii_case(GTA_SOURCE_MODE_SERVER)
    }

    /// Konversi konfigurasi paket GTA dasar ke format backend downloader.
    pub fn base_game_package(&self) -> crate::base_game::BaseGamePackage {
        crate::base_game::BaseGamePackage {
            filename: self.base_game.filename.clone(),
            url: self.base_game.url.clone(),
            size_bytes: self.base_game.size_bytes,
            sha256: self.base_game.sha256.clone(),
            parts: self
                .base_game
                .parts
                .iter()
                .map(|p| crate::base_game::BaseGamePart {
                    filename: p.filename.clone(),
                    url: p.url.clone(),
                    size_bytes: p.size_bytes,
                    sha256: p.sha256.clone(),
                })
                .collect(),
        }
    }
}

impl Default for LauncherConfig {
    fn default() -> Self {
        Self {
            gta_path: String::new(),
            nickname: "Warga_Baru".to_string(),
            server_host: DEFAULT_SERVER_HOST.to_string(),
            server_port: DEFAULT_SERVER_PORT,
            manifest_url: String::new(),
            news_url: String::new(),
            discord_url: String::new(),
            gta_source_mode: default_gta_source_mode(),
            gta_install_dir: default_server_install_dir(),
            base_game: BaseGameConfig::default(),
            launcher_update_url: String::new(),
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
    let mut cfg = match fs::read_to_string(&path) {
        Ok(content) => serde_json::from_str(&content).unwrap_or_default(),
        Err(_) => LauncherConfig::default(),
    };
    // `config.json` lama (atau file rusak) otomatis dilengkapi nilai default
    // Mode B yang tertanam di biner Launcher.
    cfg.apply_defaults();
    cfg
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
    fn legacy_endpoints_migrate_without_reverting_from_worker() {
        for (host, port) in [("31.58.143.154", 7022), (DEFAULT_SERVER_HOST, 17721)] {
            let mut cfg = LauncherConfig {
                server_host: host.into(),
                server_port: port,
                ..Default::default()
            };
            cfg.apply_defaults();
            let remote = RemoteConfig {
                server: Some(RemoteServerConfig { host: host.into(), port }),
                ..Default::default()
            };
            apply_remote_config(&mut cfg, &remote);
            assert_eq!(cfg.server_host, "play.novastate.my.id");
            assert_eq!(cfg.server_port, 7022);
        }
        assert!(!is_legacy_server("localhost", 17721));
    }

    #[test]
    fn default_config_embeds_mode_b_defaults() {
        let cfg = LauncherConfig::default();

        // Server produksi tertanam.
        assert_eq!(cfg.server_host, "play.novastate.my.id");
        assert_eq!(cfg.server_port, 7022);

        // Mode B tertanam (folder tujuan + paket GTA dasar).
        assert_eq!(cfg.gta_install_dir, r"D:\Games\KotaImpianRP");
        assert_eq!(cfg.base_game.filename, "KotaImpian_GTA_Base.zip");
        assert_eq!(
            cfg.base_game.url,
            "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file"
        );
        assert_eq!(cfg.base_game.size_bytes, 1_241_969_325);
        assert_eq!(
            cfg.base_game.sha256,
            "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
        );
        assert!(cfg.base_game.parts.is_empty());
    }

    #[test]
    fn apply_defaults_fills_empty_fields_from_legacy_config() {
        let mut cfg = LauncherConfig {
            server_host: String::new(),
            server_port: 0,
            gta_install_dir: String::new(),
            base_game: BaseGameConfig {
                filename: String::new(),
                url: String::new(),
                size_bytes: 0,
                sha256: String::new(),
                parts: Vec::new(),
            },
            ..LauncherConfig::default()
        };

        cfg.apply_defaults();

        assert_eq!(cfg.server_host, DEFAULT_SERVER_HOST);
        assert_eq!(cfg.server_port, DEFAULT_SERVER_PORT);
        assert_eq!(cfg.gta_install_dir, DEFAULT_SERVER_INSTALL_DIR);
        assert_eq!(cfg.base_game.filename, DEFAULT_BASE_GAME_FILENAME);
        assert_eq!(cfg.base_game.url, DEFAULT_BASE_GAME_URL);
        assert_eq!(cfg.base_game.size_bytes, DEFAULT_BASE_GAME_SIZE_BYTES);
        assert_eq!(cfg.base_game.sha256, DEFAULT_BASE_GAME_SHA256);
    }

    #[test]
    fn apply_defaults_keeps_user_overrides() {
        let mut cfg = LauncherConfig {
            server_host: "127.0.0.1".to_string(),
            server_port: 7777,
            gta_install_dir: r"D:\Games\Custom".to_string(),
            base_game: BaseGameConfig {
                filename: "Custom.zip".to_string(),
                url: "https://example.invalid/Custom.zip".to_string(),
                size_bytes: 42,
                sha256: "a".repeat(64),
                parts: Vec::new(),
            },
            ..LauncherConfig::default()
        };

        cfg.apply_defaults();

        assert_eq!(cfg.server_host, "127.0.0.1");
        assert_eq!(cfg.server_port, 7777);
        assert_eq!(cfg.gta_install_dir, r"D:\Games\Custom");
        assert_eq!(cfg.base_game.filename, "Custom.zip");
        assert_eq!(cfg.base_game.url, "https://example.invalid/Custom.zip");
        assert_eq!(cfg.base_game.size_bytes, 42);
    }

    #[test]
    fn load_config_in_base_fills_defaults_for_old_config_file() {
        let base = make_temp_base("legacy_defaults");
        let dir = config_dir_path_in_base(&base);
        fs::create_dir_all(&dir).unwrap();

        // config.json lama: tanpa base_game, host kosong, port 0.
        fs::write(
            dir.join(CONFIG_FILE_NAME),
            r#"{
              "gta_path": "",
              "nickname": "Warga_Baru",
              "server_host": "",
              "server_port": 0,
              "manifest_url": "",
              "news_url": ""
            }"#,
        )
        .unwrap();

        let loaded = load_config_in_base(&base);
        assert_eq!(loaded.server_host, DEFAULT_SERVER_HOST);
        assert_eq!(loaded.server_port, DEFAULT_SERVER_PORT);
        assert_eq!(loaded.base_game.filename, DEFAULT_BASE_GAME_FILENAME);
        assert_eq!(loaded.base_game.size_bytes, DEFAULT_BASE_GAME_SIZE_BYTES);
        assert_eq!(loaded.base_game.sha256, DEFAULT_BASE_GAME_SHA256);

        let _ = fs::remove_dir_all(&base);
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
            discord_url: String::new(),
            gta_source_mode: GTA_SOURCE_MODE_LOCAL.to_string(),
            gta_install_dir: DEFAULT_SERVER_INSTALL_DIR.to_string(),
            base_game: BaseGameConfig::default(),
            launcher_update_url: String::new(),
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

    // -----------------------------------------------------------------------
    // Konfigurasi Infrastruktur Jarak Jauh (`remote_config`)
    // -----------------------------------------------------------------------

    #[test]
    fn default_update_endpoint_is_embedded_and_reachable_by_scheme() {
        assert_eq!(
            DEFAULT_UPDATE_ENDPOINT,
            "https://launcher-update.bentyaa.workers.dev/launcher-update.json"
        );
        assert!(DEFAULT_UPDATE_ENDPOINT.starts_with("https://"));
        assert!(DEFAULT_UPDATE_ENDPOINT.ends_with("launcher-update.json"));
    }

    #[test]
    fn parse_remote_config_reads_full_block() {
        let doc: serde_json::Value = serde_json::from_str(
            r#"{
              "launcher_update": {
                "version": "0.1.1",
                "url": "https://example.invalid/setup.exe",
                "size_bytes": 123,
                "sha256": "abc"
              },
              "remote_config": {
                "base_game": {
                  "filename": "KotaImpian_GTA_Base.zip",
                  "url": "https://example.invalid/base.zip",
                  "size_bytes": 1241969325,
                  "sha256": "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
                },
                "manifest_url": "https://example.invalid/manifest.json",
                "launcher_update_url": "https://example.invalid/launcher-update.json",
                "news_feed_url": "https://example.invalid/news.json",
                "discord_url": "https://discord.gg/kotaimpian",
                "server": { "host": "play.novastate.my.id", "port": 7022 }
              }
            }"#,
        )
        .unwrap();

        let remote = parse_remote_config(&doc).expect("remote_config harus terbaca");
        let bg = remote.base_game.expect("blok base_game harus terbaca");
        assert_eq!(bg.filename, "KotaImpian_GTA_Base.zip");
        assert_eq!(bg.url, "https://example.invalid/base.zip");
        assert_eq!(bg.size_bytes, 1_241_969_325);
        assert_eq!(
            bg.sha256,
            "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
        );
        assert_eq!(remote.manifest_url, "https://example.invalid/manifest.json");
        assert_eq!(
            remote.launcher_update_url,
            "https://example.invalid/launcher-update.json"
        );
        assert_eq!(remote.news_feed_url, "https://example.invalid/news.json");
        assert_eq!(remote.discord_url, "https://discord.gg/kotaimpian");
        let server = remote.server.expect("blok server harus terbaca");
        assert_eq!(server.host, "play.novastate.my.id");
        assert_eq!(server.port, 7022);
    }

    #[test]
    fn parse_remote_config_is_backward_compatible_without_remote_block() {
        // Dokumen lama: hanya blok `launcher_update` -> TIDAK boleh error.
        let doc: serde_json::Value = serde_json::from_str(
            r#"{
              "launcher_update": {
                "version": "0.1.0",
                "url": "https://example.invalid/setup.exe",
                "size_bytes": 0,
                "sha256": ""
              }
            }"#,
        )
        .unwrap();

        assert!(parse_remote_config(&doc).is_none());
    }

    #[test]
    fn parse_remote_config_rejects_non_object_block() {
        let doc: serde_json::Value =
            serde_json::from_str(r#"{ "remote_config": "bukan-object" }"#).unwrap();
        assert!(parse_remote_config(&doc).is_none());
    }

    #[test]
    fn apply_remote_config_overrides_manual_player_edits() {
        // Pemain triedit manual keenam field -> remote WAJIB menang.
        let mut cfg = LauncherConfig {
            server_host: "127.0.0.1".to_string(),
            server_port: 7777,
            manifest_url: "https://manual.invalid/manifest.json".to_string(),
            news_url: "https://manual.invalid/news.json".to_string(),
            discord_url: "https://manual.invalid/discord".to_string(),
            base_game: BaseGameConfig {
                filename: "Manual.zip".to_string(),
                url: "https://manual.invalid/base.zip".to_string(),
                size_bytes: 42,
                sha256: "a".repeat(64),
                parts: Vec::new(),
            },
            launcher_update_url: "https://manual.invalid/launcher-update.json".to_string(),
            ..LauncherConfig::default()
        };

        let doc: serde_json::Value = serde_json::from_str(
            r#"{
              "remote_config": {
                "base_game": {
                  "filename": "KotaImpian_GTA_Base.zip",
                  "url": "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file",
                  "size_bytes": 1241969325,
                  "sha256": "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
                },
                "manifest_url": "https://cdn.invalid/manifest.json",
                "launcher_update_url": "https://cdn.invalid/launcher-update.json",
                "news_feed_url": "https://cdn.invalid/news.json",
                "discord_url": "https://discord.gg/kotaimpian",
                "server": { "host": "play.novastate.my.id", "port": 7022 }
              }
            }"#,
        )
        .unwrap();

        let remote = parse_remote_config(&doc).unwrap();
        assert!(apply_remote_config(&mut cfg, &remote), "Perubahan harus terdeteksi");

        assert_eq!(cfg.server_host, "play.novastate.my.id");
        assert_eq!(cfg.server_port, 7022);
        assert_eq!(cfg.manifest_url, "https://cdn.invalid/manifest.json");
        assert_eq!(cfg.news_url, "https://cdn.invalid/news.json");
        assert_eq!(cfg.discord_url, "https://discord.gg/kotaimpian");
        assert_eq!(cfg.launcher_update_url, "https://cdn.invalid/launcher-update.json");
        assert_eq!(cfg.base_game.filename, "KotaImpian_GTA_Base.zip");
        assert_eq!(cfg.base_game.size_bytes, 1_241_969_325);
        assert_eq!(
            cfg.base_game.sha256,
            "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
        );
    }

    #[test]
    fn apply_remote_config_keeps_cache_when_remote_fields_empty() {
        // Offline / remote tidak menyertakan field -> cache lokal TIDAK ditimpa.
        let mut cfg = LauncherConfig {
            server_host: "10.0.0.5".to_string(),
            server_port: 7777,
            manifest_url: "https://cache.invalid/manifest.json".to_string(),
            news_url: "https://cache.invalid/news.json".to_string(),
            ..LauncherConfig::default()
        };
        let before = cfg.clone();

        let remote = RemoteConfig::default();
        assert!(!apply_remote_config(&mut cfg, &remote));
        assert_eq!(cfg, before);
    }

    #[test]
    fn apply_remote_config_rejects_non_https_discord_url() {
        let mut cfg = LauncherConfig {
            discord_url: "https://discord.gg/kotaimpian".to_string(),
            ..LauncherConfig::default()
        };
        let before = cfg.clone();

        let doc: serde_json::Value = serde_json::from_str(
            r#"{ "remote_config": { "discord_url": "http://discord.gg/tidak-aman" } }"#,
        )
        .unwrap();
        let remote = parse_remote_config(&doc).unwrap();
        assert!(!apply_remote_config(&mut cfg, &remote));
        assert_eq!(cfg, before, "URL Discord non-HTTPS harus ditolak");
    }

    #[test]
    fn apply_remote_config_accepts_empty_manifest_without_error() {
        // `manifest_url` kosong = lewati sinkronisasi manifest eksternal.
        let mut cfg = LauncherConfig {
            manifest_url: "https://cache.invalid/manifest.json".to_string(),
            ..LauncherConfig::default()
        };
        let before = cfg.clone();

        let doc: serde_json::Value =
            serde_json::from_str(r#"{ "remote_config": { "manifest_url": "" } }"#).unwrap();
        let remote = parse_remote_config(&doc).unwrap();
        assert!(!apply_remote_config(&mut cfg, &remote));
        assert_eq!(cfg, before);
    }

    #[test]
    fn apply_defaults_falls_back_to_embedded_constants_when_offline() {
        // Cache kosong total -> fallback ke konstanta bawaan tertanam di biner.
        let mut cfg = LauncherConfig {
            server_host: String::new(),
            server_port: 0,
            base_game: BaseGameConfig {
                filename: String::new(),
                url: String::new(),
                size_bytes: 0,
                sha256: String::new(),
                parts: Vec::new(),
            },
            ..LauncherConfig::default()
        };

        cfg.apply_defaults();

        assert_eq!(cfg.server_host, "play.novastate.my.id");
        assert_eq!(cfg.server_port, 7022);
        assert_eq!(cfg.base_game.filename, "KotaImpian_GTA_Base.zip");
        assert_eq!(
            cfg.base_game.url,
            "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file"
        );
        assert_eq!(cfg.base_game.size_bytes, 1_241_969_325);
        assert_eq!(
            cfg.base_game.sha256,
            "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61"
        );
    }

    #[test]
    fn is_developer_build_guard_matches_compiled_feature() {
        // Guard: nilai HARUS mengikuti feature Cargo `dev-tools` saat kompilasi.
        // Build default (Player) -> false; `--features dev-tools` -> true.
        #[cfg(feature = "dev-tools")]
        assert!(is_developer_build(), "Build dengan feature dev-tools harus true");

        #[cfg(not(feature = "dev-tools"))]
        assert!(
            !is_developer_build(),
            "Build Player (tanpa feature dev-tools) harus false"
        );
    }
}
