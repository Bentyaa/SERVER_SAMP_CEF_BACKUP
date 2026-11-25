use serde::Serialize;
use sha2::{Digest, Sha256};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Debug, Serialize)]
pub struct GtaValidationResult {
    pub valid: bool,
    pub message: String,
    pub has_samp: bool,
    pub samp_dll_sha256: Option<String>,
}

pub fn is_valid_nickname(nick: &str) -> bool {
    let len = nick.len();
    if !(3..=24).contains(&len) {
        return false;
    }
    nick.chars()
        .all(|c| c.is_ascii_alphanumeric() || matches!(c, '_' | '[' | ']' | '(' | ')' | '$' | '@' | '.' | '='))
}

fn sha256_file(path: &Path) -> Option<String> {
    let bytes = fs::read(path).ok()?;
    let mut hasher = Sha256::new();
    hasher.update(bytes);
    Some(hex::encode(hasher.finalize()))
}

pub fn validate_gta_folder(path_str: &str) -> GtaValidationResult {
    let dir = Path::new(path_str);
    if !dir.exists() || !dir.is_dir() {
        return GtaValidationResult {
            valid: false,
            message: "Folder tidak ditemukan.".to_string(),
            has_samp: false,
            samp_dll_sha256: None,
        };
    }

    let gta_exe = dir.join("gta_sa.exe");
    if !gta_exe.is_file() {
        return GtaValidationResult {
            valid: false,
            message: "gta_sa.exe tidak ditemukan. Pilih folder instalasi GTA:SA legal milik Anda.".to_string(),
            has_samp: false,
            samp_dll_sha256: None,
        };
    }

    let samp_exe = dir.join("samp.exe");
    let samp_dll = dir.join("samp.dll");
    let has_samp = samp_exe.is_file() && samp_dll.is_file();
    let samp_hash = if samp_dll.is_file() {
        sha256_file(&samp_dll)
    } else {
        None
    };

    if !has_samp {
        return GtaValidationResult {
            valid: false,
            message: "gta_sa.exe ditemukan, tetapi samp.exe / samp.dll (SA-MP 0.3.DL-R1) belum terpasang di folder ini.".to_string(),
            has_samp: false,
            samp_dll_sha256: samp_hash,
        };
    }

    GtaValidationResult {
        valid: true,
        message: "Folder GTA:SA + SA-MP valid dan siap digunakan.".to_string(),
        has_samp: true,
        samp_dll_sha256: samp_hash,
    }
}

pub fn detect_gta_folder() -> Option<String> {
    #[cfg(windows)]
    {
        use winreg::enums::HKEY_CURRENT_USER;
        use winreg::RegKey;

        let hkcu = RegKey::predef(HKEY_CURRENT_USER);
        if let Ok(samp_key) = hkcu.open_subkey("Software\\SAMP") {
            if let Ok(exe_path) = samp_key.get_value::<String, _>("gta_sa_exe") {
                if let Some(parent) = Path::new(&exe_path).parent() {
                    if parent.join("gta_sa.exe").is_file() {
                        return Some(parent.to_string_lossy().to_string());
                    }
                }
            }
        }
    }

    let candidates = [
        r"C:\Program Files (x86)\Rockstar Games\GTA San Andreas",
        r"C:\Program Files\Rockstar Games\GTA San Andreas",
        r"D:\Games\GTA San Andreas",
        r"D:\GTA San Andreas",
    ];
    for c in candidates {
        let p = PathBuf::from(c);
        if p.join("gta_sa.exe").is_file() {
            return Some(c.to_string());
        }
    }
    None
}

/// Metode A (aman dari false-positive antivirus, TANPA DLL injector):
/// 1. Validasi folder GTA:SA + samp.exe dan nickname.
/// 2. Tulis `PlayerName` dan `gta_sa_exe` ke `HKCU\Software\SAMP`.
/// 3. Jalankan `samp.exe <host>:<port>`.
pub fn launch_game_method_a(gta_path: &str, host: &str, port: u16, nickname: &str) -> Result<String, String> {
    let validation = validate_gta_folder(gta_path);
    if !validation.valid {
        return Err(validation.message);
    }
    if !is_valid_nickname(nickname) {
        return Err("Nickname harus 3-24 karakter (huruf, angka, atau _).".to_string());
    }
    if host.trim().is_empty() || host.contains(char::is_whitespace) {
        return Err("Alamat host server tidak valid.".to_string());
    }

    let dir = Path::new(gta_path);
    let gta_exe = dir.join("gta_sa.exe");
    let samp_exe = dir.join("samp.exe");

    #[cfg(windows)]
    {
        use winreg::enums::HKEY_CURRENT_USER;
        use winreg::RegKey;

        let hkcu = RegKey::predef(HKEY_CURRENT_USER);
        let (samp_key, _) = hkcu
            .create_subkey("Software\\SAMP")
            .map_err(|e| format!("Gagal membuka Registry HKCU\\Software\\SAMP: {e}"))?;
        samp_key
            .set_value("PlayerName", &nickname)
            .map_err(|e| format!("Gagal menulis PlayerName ke Registry: {e}"))?;
        let gta_exe_str = gta_exe.to_string_lossy().to_string();
        samp_key
            .set_value("gta_sa_exe", &gta_exe_str)
            .map_err(|e| format!("Gagal menulis gta_sa_exe ke Registry: {e}"))?;
    }

    let endpoint = format!("{}:{}", host.trim(), port);
    Command::new(&samp_exe)
        .arg(&endpoint)
        .current_dir(dir)
        .spawn()
        .map_err(|e| format!("Gagal menjalankan samp.exe: {e}"))?;

    Ok(format!("Menjalankan samp.exe -> {} sebagai {}", endpoint, nickname))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn nickname_validation_works() {
        assert!(is_valid_nickname("Budi_Santoso"));
        assert!(is_valid_nickname("[ID]Warga_01"));
        assert!(!is_valid_nickname("ab"));
        assert!(!is_valid_nickname("nama dengan spasi"));
        assert!(!is_valid_nickname(""));
    }
}
