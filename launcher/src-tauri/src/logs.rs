use std::fs;
use std::path::{Path, PathBuf};

/// Folder data pengguna GTA San Andreas (FOLDERID_Documents / "GTA San Andreas User Files").
///
/// Di folder ini omp-cef menulis:
///   - `cef\client.log`  -> log utama runtime CEF
///   - `cef\debug.log`   -> log debug Chromium
///   - `cef\logs\`       -> log diagnostik (mis. `oxtarget_raycast.log`)
///
/// Log SA-MP sendiri (`samp.log`, folder `crashes\`) ditulis di folder
/// instalasi GTA:SA.
fn user_files_root() -> Option<PathBuf> {
    let documents = std::env::var_os("USERPROFILE").map(PathBuf::from)?;
    Some(documents.join("Documents").join("GTA San Andreas User Files"))
}

#[derive(Debug, Clone, serde::Serialize)]
pub struct LogFolders {
    /// Log SA-MP (folder instalasi GTA:SA).
    pub samp: Option<String>,
    /// Log CEF (GTA San Andreas User Files\cef).
    pub cef: Option<String>,
}

/// Kumpulkan lokasi folder log yang relevan untuk reporting bug.
pub fn collect_log_folders(gta_path: &str) -> LogFolders {
    let mut samp = None;
    let mut cef = None;

    // Log SA-MP: folder instalasi GTA:SA (samp.log + crashes\).
    let gta = Path::new(gta_path.trim());
    if !gta_path.trim().is_empty() && gta.is_dir() {
        samp = Some(gta.to_string_lossy().to_string());
    }

    // Log CEF: pastikan folder ada supaya user bisa langsung melihat isinya.
    if let Some(root) = user_files_root() {
        let cef_dir = root.join("cef");
        let _ = fs::create_dir_all(&cef_dir);
        cef = Some(cef_dir.to_string_lossy().to_string());
    }

    LogFolders { samp, cef }
}

/// Buka folder log di Windows Explorer.
///
/// - Folder log SA-MP (instalasi GTA:SA) dibuka bila tersedia.
/// - Folder log CEF (`Documents\GTA San Andreas User Files\cef`) selalu dibuat & dibuka.
/// - Bila tidak ada satu pun yang bisa dibuka, kembalikan pesan error berbahasa Indonesia.
#[cfg(windows)]
fn open_explorer(path: &str) -> Result<(), String> {
    use std::os::windows::process::CommandExt;

    const CREATE_NO_WINDOW: u32 = 0x0800_0000;

    std::process::Command::new("explorer.exe")
        .arg(path)
        .creation_flags(CREATE_NO_WINDOW)
        .spawn()
        .map_err(|e| format!("Gagal membuka folder log '{path}' di Windows Explorer: {e}"))?;
    Ok(())
}

#[cfg(not(windows))]
fn open_explorer(_path: &str) -> Result<(), String> {
    Err("Pembukaan folder log hanya didukung di Windows.".to_string())
}

/// Buka semua folder log yang relevan dan kembalikan daftar path yang dibuka.
pub fn open_log_folders(gta_path: &str) -> Result<LogFolders, String> {
    let folders = collect_log_folders(gta_path);

    if folders.samp.is_none() && folders.cef.is_none() {
        return Err(
            "Folder log belum dapat ditemukan. Pastikan Anda sudah memilih folder instalasi GTA:SA di Pengaturan."
                .to_string(),
        );
    }

    let mut errors: Vec<String> = Vec::new();
    let mut opened = 0usize;

    if let Some(p) = folders.samp.as_deref() {
        match open_explorer(p) {
            Ok(()) => opened += 1,
            Err(e) => errors.push(e),
        }
    }
    if let Some(p) = folders.cef.as_deref() {
        match open_explorer(p) {
            Ok(()) => opened += 1,
            Err(e) => errors.push(e),
        }
    }

    if opened == 0 {
        let detail = if errors.is_empty() {
            "Tidak ada detail tambahan.".to_string()
        } else {
            errors.join(" ")
        };
        return Err(format!("Gagal membuka folder log. {detail}"));
    }

    Ok(folders)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn collect_log_folders_tidak_panik_dengan_path_kosong() {
        let folders = collect_log_folders("");
        // Folder CEF tetap harus ada (dibuat otomatis), folder SA-MP boleh kosong.
        assert!(folders.cef.is_some());
        assert!(folders.samp.is_none());
    }

    #[test]
    fn collect_log_folders_menolak_path_tidak_ada() {
        let folders = collect_log_folders(r"Z:\folder\yang\tidak\ada\sama\sekali");
        assert!(folders.samp.is_none());
    }
}
