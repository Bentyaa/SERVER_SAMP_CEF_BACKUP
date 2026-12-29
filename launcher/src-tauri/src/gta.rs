use serde::Serialize;
use sha2::{Digest, Sha256};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

const SAMP_03DL_R1_PE_TIMESTAMP: u32 = 0x5A6A3130;
const SAMP_037_R1_EXE_SIZE: u64 = 412_672;

#[derive(Debug, Serialize)]
pub struct GtaValidationResult {
    pub valid: bool,
    pub message: String,
    pub has_samp: bool,
    pub samp_dll_sha256: Option<String>,
}

pub fn read_pe_timestamp(path: &Path) -> Option<u32> {
    let bytes = fs::read(path).ok()?;
    if bytes.len() < 0x40 || &bytes[0..2] != b"MZ" {
        return None;
    }
    let e_lfanew = u32::from_le_bytes([bytes[0x3C], bytes[0x3D], bytes[0x3E], bytes[0x3F]]) as usize;
    if e_lfanew + 12 > bytes.len() || &bytes[e_lfanew..e_lfanew + 4] != b"PE\0\0" {
        return None;
    }
    let ts_off = e_lfanew + 8;
    Some(u32::from_le_bytes([
        bytes[ts_off],
        bytes[ts_off + 1],
        bytes[ts_off + 2],
        bytes[ts_off + 3],
    ]))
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

fn samp_dll_requires_sampar(samp_dll: &Path) -> bool {
    if let Ok(bytes) = fs::read(samp_dll) {
        bytes
            .windows(b"sampar.dll".len())
            .any(|w| w.eq_ignore_ascii_case(b"sampar.dll"))
    } else {
        false
    }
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

    if let Some(ts) = read_pe_timestamp(&samp_dll) {
        if ts != SAMP_03DL_R1_PE_TIMESTAMP {
            return GtaValidationResult {
                valid: false,
                message: format!(
                    "samp.dll bukan versi SA-MP 0.3.DL-R1 (PE timestamp 0x{ts:08X}, wajib 0x{SAMP_03DL_R1_PE_TIMESTAMP:08X}). Pasang EVOSTATEClient Patch 0.3.DL-R1 terlebih dahulu."
                ),
                has_samp: false,
                samp_dll_sha256: samp_hash,
            };
        }
    }

    if let Ok(meta) = fs::metadata(&samp_exe) {
        if meta.len() == SAMP_037_R1_EXE_SIZE {
            return GtaValidationResult {
                valid: false,
                message: "samp.exe adalah versi SA-MP 0.3.7-R1 yang tidak kompatibel dengan samp.dll 0.3.DL-R1. Pasang EVOSTATEClient Patch 0.3.DL-R1 terlebih dahulu.".to_string(),
                has_samp: false,
                samp_dll_sha256: samp_hash,
            };
        }
    }

    if samp_dll_requires_sampar(&samp_dll) && !dir.join("sampar.dll").is_file() {
        return GtaValidationResult {
            valid: false,
            message: "sampar.dll tidak ditemukan di folder GTA (wajib ada bersama samp.dll 0.3.DL-R1 agar tidak crash samp.dll_unloaded + 0x000fff7d). Pasang ulang EVOSTATEClient Patch 0.3.DL-R1.".to_string(),
            has_samp: false,
            samp_dll_sha256: samp_hash,
        };
    }

    GtaValidationResult {
        valid: true,
        message: "Folder GTA:SA + SA-MP 0.3.DL-R1 valid dan siap digunakan.".to_string(),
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
    crate::modpack_guard::ensure_clean_before_launch(dir)?;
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

    #[test]
    fn pe_timestamp_detection_distinguishes_03dl_and_037() {
        let tmp = std::env::temp_dir().join("kirp_pe_ts_test.dll");
        let mut fake_pe = vec![0u8; 0x100];
        fake_pe[0..2].copy_from_slice(b"MZ");
        fake_pe[0x3C..0x40].copy_from_slice(&0x80u32.to_le_bytes());
        fake_pe[0x80..0x84].copy_from_slice(b"PE\0\0");
        fake_pe[0x88..0x8C].copy_from_slice(&SAMP_03DL_R1_PE_TIMESTAMP.to_le_bytes());
        fs::write(&tmp, &fake_pe).unwrap();
        assert_eq!(read_pe_timestamp(&tmp), Some(SAMP_03DL_R1_PE_TIMESTAMP));

        fake_pe[0x88..0x8C].copy_from_slice(&0x554275D8u32.to_le_bytes());
        fs::write(&tmp, &fake_pe).unwrap();
        assert_eq!(read_pe_timestamp(&tmp), Some(0x554275D8));
        let _ = fs::remove_file(&tmp);
    }

    #[test]
    fn validate_gta_folder_rejects_missing_sampar_when_required() {
        let tmp = std::env::temp_dir().join("kirp_sampar_check_test");
        let _ = fs::remove_dir_all(&tmp);
        fs::create_dir_all(&tmp).unwrap();
        fs::write(tmp.join("gta_sa.exe"), b"GTA").unwrap();
        fs::write(tmp.join("samp.exe"), b"SAMP_03DL").unwrap();
        let mut fake_samp = vec![0u8; 0x120];
        fake_samp[0..2].copy_from_slice(b"MZ");
        fake_samp[0x3C..0x40].copy_from_slice(&0x80u32.to_le_bytes());
        fake_samp[0x80..0x84].copy_from_slice(b"PE\0\0");
        fake_samp[0x88..0x8C].copy_from_slice(&SAMP_03DL_R1_PE_TIMESTAMP.to_le_bytes());
        fake_samp[0x100..0x10A].copy_from_slice(b"sampar.dll");
        fs::write(tmp.join("samp.dll"), &fake_samp).unwrap();

        let res_missing = validate_gta_folder(tmp.to_str().unwrap());
        assert!(!res_missing.valid);
        assert!(res_missing.message.contains("sampar.dll"));

        fs::write(tmp.join("sampar.dll"), b"SAMPAR").unwrap();
        let res_ok = validate_gta_folder(tmp.to_str().unwrap());
        assert!(res_ok.valid);

        let _ = fs::remove_dir_all(&tmp);
    }
}
