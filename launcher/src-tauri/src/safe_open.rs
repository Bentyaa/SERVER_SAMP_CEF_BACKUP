use std::fs;
use std::path::{Path, PathBuf};

const MAX_URL_LEN: usize = 1024;

fn contains_traversal_segment(raw: &str) -> bool {
    raw.split(['/', '\\']).any(|seg| seg == "..")
}

fn is_unc_or_device_raw(raw: &str) -> bool {
    raw.starts_with(r"\\") || raw.starts_with("//")
}

/// Menghapus prefix verbatim Windows (`\\?\`) setelah memastikan bukan UNC atau device path.
fn clean_canonical_local_dir(canonical: &Path) -> Result<PathBuf, String> {
    let s = canonical
        .to_str()
        .ok_or_else(|| "Path folder mengandung karakter non-UTF-8.".to_string())?;

    let upper = s.to_ascii_uppercase();
    if upper.starts_with(r"\\?\UNC\")
        || upper.starts_with(r"\\?\GLOBALROOT")
        || upper.starts_with(r"\\.\")
    {
        return Err("UNC atau device path tidak diizinkan.".to_string());
    }

    if let Some(stripped) = s.strip_prefix(r"\\?\") {
        let bytes = stripped.as_bytes();
        if bytes.len() >= 3
            && bytes[0].is_ascii_alphabetic()
            && bytes[1] == b':'
            && bytes[2] == b'\\'
        {
            return Ok(PathBuf::from(stripped));
        }
        return Err("Format path lokal tidak valid.".to_string());
    }

    if s.starts_with(r"\\") || s.starts_with("//") {
        return Err("UNC path tidak diizinkan.".to_string());
    }

    Ok(canonical.to_path_buf())
}

fn canonicalize_allowed_dir(dir: &Path) -> Option<PathBuf> {
    let canonical = fs::canonicalize(dir).ok()?;
    if !canonical.is_dir() {
        return None;
    }
    clean_canonical_local_dir(&canonical).ok()?;
    Some(canonical)
}

/// Validasi ketat untuk `open_folder`:
/// - Menolak kosong, karakter kontrol, UNC/device path, dan segmen traversal `..`.
/// - Mengkanonisasi path dan memastikan berupa direktori yang ada.
/// - HANYA mengizinkan folder GTA:SA yang tersimpan di konfigurasi atau folder data aplikasi.
pub fn validate_open_folder_path(
    raw_path: &str,
    allowed_gta_path: Option<&str>,
    allowed_app_data_dir: &Path,
) -> Result<PathBuf, String> {
    let trimmed = raw_path.trim();
    if trimmed.is_empty() {
        return Err("Path folder tidak boleh kosong.".to_string());
    }
    if trimmed.chars().any(|c| c.is_control()) {
        return Err("Path folder mengandung karakter kontrol yang tidak valid.".to_string());
    }
    if is_unc_or_device_raw(trimmed) {
        return Err("UNC path tidak diizinkan.".to_string());
    }
    if contains_traversal_segment(trimmed) {
        return Err("Path traversal ('..') tidak diizinkan.".to_string());
    }

    let canonical = fs::canonicalize(Path::new(trimmed))
        .map_err(|_| "Folder tidak ditemukan atau tidak dapat diakses.".to_string())?;
    if !canonical.is_dir() {
        return Err("Target bukan berupa direktori.".to_string());
    }
    let clean_target = clean_canonical_local_dir(&canonical)?;

    let mut allowlist: Vec<PathBuf> = Vec::new();
    if let Some(gta) = allowed_gta_path {
        let gta_trimmed = gta.trim();
        if !gta_trimmed.is_empty()
            && !is_unc_or_device_raw(gta_trimmed)
            && !contains_traversal_segment(gta_trimmed)
        {
            if let Some(c) = canonicalize_allowed_dir(Path::new(gta_trimmed)) {
                allowlist.push(c);
            }
        }
    }
    if let Some(c) = canonicalize_allowed_dir(allowed_app_data_dir) {
        allowlist.push(c);
    }

    if !allowlist.iter().any(|allowed| allowed == &canonical) {
        return Err(
            "Hanya folder GTA:SA yang tersimpan di konfigurasi atau folder data launcher yang boleh dibuka."
                .to_string(),
        );
    }

    Ok(clean_target)
}

fn is_valid_host(host: &str) -> bool {
    if host.is_empty() || host.len() > 253 {
        return false;
    }
    if host.starts_with('.') || host.ends_with('.') || host.contains("..") {
        return false;
    }
    for label in host.split('.') {
        if label.is_empty() || label.len() > 63 {
            return false;
        }
        if label.starts_with('-') || label.ends_with('-') {
            return false;
        }
        if !label.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'-') {
            return false;
        }
    }
    true
}

/// Validasi ketat untuk `open_url`:
/// - HANYA skema `https://` (menolak `http:`, `file:`, `javascript:`, `data:`, dll.).
/// - Host non-kosong dan valid.
/// - Tanpa whitespace, tanpa karakter kontrol, tanpa userinfo (`@`), tanpa `\` atau kutip/sudut.
/// - Panjang maksimum `MAX_URL_LEN` byte.
pub fn validate_open_url(raw_url: &str) -> Result<String, String> {
    if raw_url.is_empty() {
        return Err("URL tidak boleh kosong.".to_string());
    }
    if raw_url.len() > MAX_URL_LEN {
        return Err(format!("URL melebihi batas panjang maksimum ({MAX_URL_LEN} karakter)."));
    }
    if raw_url
        .chars()
        .any(|c| c.is_whitespace() || c.is_control() || matches!(c, '\\' | '"' | '\'' | '<' | '>' | '`'))
    {
        return Err("URL mengandung spasi, karakter kontrol, atau karakter terlarang.".to_string());
    }
    if raw_url.len() < 8 || !raw_url[..8].eq_ignore_ascii_case("https://") {
        return Err("Hanya URL dengan skema https:// yang diizinkan.".to_string());
    }

    let rest = &raw_url[8..];
    let authority_end = rest.find(['/', '?', '#']).unwrap_or(rest.len());
    let authority = &rest[..authority_end];
    if authority.is_empty() {
        return Err("Host URL tidak boleh kosong.".to_string());
    }
    if authority.contains('@') {
        return Err("URL tidak boleh mengandung userinfo (@).".to_string());
    }

    let host = match authority.split_once(':') {
        Some((h, port_str)) => {
            if port_str.is_empty() || !port_str.bytes().all(|b| b.is_ascii_digit()) {
                return Err("Port pada URL tidak valid.".to_string());
            }
            let port: u16 = port_str
                .parse()
                .map_err(|_| "Nomor port pada URL di luar rentang valid.".to_string())?;
            if port == 0 {
                return Err("Nomor port 0 pada URL tidak valid.".to_string());
            }
            h
        }
        None => authority,
    };

    if !is_valid_host(host) {
        return Err("Host URL tidak valid.".to_string());
    }

    Ok(format!("https://{rest}"))
}

#[cfg(windows)]
fn shell_execute_wide(verb: &str, target: &str) -> Result<(), String> {
    use std::ffi::OsStr;
    use std::os::windows::ffi::OsStrExt;
    use std::ptr;

    #[link(name = "shell32")]
    extern "system" {
        fn ShellExecuteW(
            hwnd: isize,
            lp_operation: *const u16,
            lp_file: *const u16,
            lp_parameters: *const u16,
            lp_directory: *const u16,
            n_show_cmd: i32,
        ) -> isize;
    }

    const SW_SHOWNORMAL: i32 = 1;

    let verb_w: Vec<u16> = OsStr::new(verb)
        .encode_wide()
        .chain(std::iter::once(0))
        .collect();
    let target_w: Vec<u16> = OsStr::new(target)
        .encode_wide()
        .chain(std::iter::once(0))
        .collect();

    // SAFETY: verb_w dan target_w adalah pointer UTF-16 null-terminated valid selama panggilan.
    let rc = unsafe {
        ShellExecuteW(
            0,
            verb_w.as_ptr(),
            target_w.as_ptr(),
            ptr::null(),
            ptr::null(),
            SW_SHOWNORMAL,
        )
    };
    if rc <= 32 {
        return Err(format!(
            "Gagal membuka target melalui Windows Shell API (kode {rc})."
        ));
    }
    Ok(())
}

pub fn open_folder(
    raw_path: &str,
    allowed_gta_path: Option<&str>,
    allowed_app_data_dir: &Path,
) -> Result<(), String> {
    let valid_dir = validate_open_folder_path(raw_path, allowed_gta_path, allowed_app_data_dir)?;
    let dir_str = valid_dir
        .to_str()
        .ok_or_else(|| "Path folder tidak valid untuk dibuka.".to_string())?;

    #[cfg(windows)]
    {
        shell_execute_wide("explore", dir_str)
    }

    #[cfg(not(windows))]
    {
        let _ = dir_str;
        Err("open_folder hanya didukung di Windows.".to_string())
    }
}

pub fn open_url(raw_url: &str) -> Result<(), String> {
    let valid_url = validate_open_url(raw_url)?;

    #[cfg(windows)]
    {
        shell_execute_wide("open", &valid_url)
    }

    #[cfg(not(windows))]
    {
        let _ = valid_url;
        Err("open_url hanya didukung di Windows.".to_string())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn make_temp_test_root(tag: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!(
            "ki_safe_open_{tag}_{}",
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn open_folder_allows_only_configured_gta_or_app_data_and_rejects_others() {
        let root = make_temp_test_root("folder");
        let gta_dir = root.join("gta_sa");
        let app_dir = root.join("app_data");
        let other_dir = root.join("other");
        let sub_dir = gta_dir.join("cef");
        let file_in_gta = gta_dir.join("gta_sa.exe");
        fs::create_dir_all(&sub_dir).unwrap();
        fs::create_dir_all(&app_dir).unwrap();
        fs::create_dir_all(&other_dir).unwrap();
        fs::write(&file_in_gta, b"dummy").unwrap();

        let gta_str = gta_dir.to_string_lossy().to_string();
        let app_str = app_dir.to_string_lossy().to_string();

        // Diizinkan: folder GTA:SA konfigurasi dan folder data aplikasi
        assert!(validate_open_folder_path(&gta_str, Some(&gta_str), &app_dir).is_ok());
        assert!(validate_open_folder_path(&app_str, Some(&gta_str), &app_dir).is_ok());

        // Ditolak: folder lain, subfolder, parent, file, kosong, UNC, traversal, control char
        assert!(validate_open_folder_path(&other_dir.to_string_lossy(), Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(&sub_dir.to_string_lossy(), Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(&root.to_string_lossy(), Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(&file_in_gta.to_string_lossy(), Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path("", Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(r"\\127.0.0.1\c$\Windows", Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(r"\\?\UNC\server\share", Some(&gta_str), &app_dir).is_err());
        assert!(validate_open_folder_path(
            &format!(r"{}\..\other", gta_str),
            Some(&gta_str),
            &app_dir
        )
        .is_err());
        assert!(validate_open_folder_path(
            &format!(r"{}\cef\..", gta_str),
            Some(&gta_str),
            &app_dir
        )
        .is_err());
        assert!(validate_open_folder_path(&format!("{gta_str}\0"), Some(&gta_str), &app_dir).is_err());

        let _ = fs::remove_dir_all(&root);
    }

    #[test]
    fn open_url_allows_strict_https_and_rejects_unsafe_inputs() {
        // Valid https URLs
        assert_eq!(
            validate_open_url("https://discord.gg/EFUMv5xtbk").unwrap(),
            "https://discord.gg/EFUMv5xtbk"
        );
        assert_eq!(
            validate_open_url("HTTPS://community.evostate.my.id:8443/rules?tab=1#top").unwrap(),
            "https://community.evostate.my.id:8443/rules?tab=1#top"
        );

        // Skema non-https harus ditolak
        assert!(validate_open_url("http://discord.gg/EFUMv5xtbk").is_err());
        assert!(validate_open_url("file:///C:/Windows/System32/calc.exe").is_err());
        assert!(validate_open_url("file://server/share/a.exe").is_err());
        assert!(validate_open_url("javascript:alert(1)").is_err());
        assert!(validate_open_url("data:text/html,<script>alert(1)</script>").is_err());
        assert!(validate_open_url("mailto:test@example.com").is_err());

        // Host kosong / invalid
        assert!(validate_open_url("").is_err());
        assert!(validate_open_url("https://").is_err());
        assert!(validate_open_url("https:///path").is_err());
        assert!(validate_open_url("https://.example.com").is_err());
        assert!(validate_open_url("https://example..com").is_err());
        assert!(validate_open_url("https://-bad.example.com").is_err());
        assert!(validate_open_url("https://example.com:0/x").is_err());
        assert!(validate_open_url("https://example.com:99999/x").is_err());

        // Userinfo, whitespace, kontrol karakter, backslash, terlalu panjang
        assert!(validate_open_url("https://user:pass@discord.gg/a").is_err());
        assert!(validate_open_url("https://discord.gg@evil.example/a").is_err());
        assert!(validate_open_url("https://discord.gg/a b").is_err());
        assert!(validate_open_url("https://discord.gg/a\r\n").is_err());
        assert!(validate_open_url("https://discord.gg/a\t").is_err());
        assert!(validate_open_url("https://discord.gg/a\0").is_err());
        assert!(validate_open_url(r"https://discord.gg\evil").is_err());
        assert!(validate_open_url("https://discord.gg/\"&calc").is_err());

        let too_long = format!("https://discord.gg/{}", "a".repeat(MAX_URL_LEN));
        assert!(validate_open_url(&too_long).is_err());
    }
}
