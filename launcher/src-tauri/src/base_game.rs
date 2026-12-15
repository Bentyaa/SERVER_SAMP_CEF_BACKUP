//! Paket GTA Dasar (Mode B Launcher — "Unduh GTA dari Server").
//!
//! Modul ini menangani:
//!   1. Resolusi URL unduhan langsung dari halaman HTML MediaFire
//!      (elemen tombol unduh `id="downloadButton"`).
//!   2. Streaming unduhan ke disk dengan header HTTP `Range` (resume /
//!      lanjutkan unduhan terputus) + laporan kecepatan (`speed_mbps`).
//!   3. Verifikasi SHA-256 (opsional per-part dan akhir) SEBELUM ekstraksi.
//!   4. Ekstraksi arsip `.zip` ke folder tujuan dengan proteksi path traversal.
//!   5. Pembersihan arsip & folder staging sementara setelah selesai.
//!
//! Semua pekerjaan berat dijalankan pada thread background (`spawn_blocking`),
//! sehingga thread UI Tauri tidak pernah terblokir.
//!
//! Fallback manual: bila MediaFire menampilkan captcha / tidak dapat
//! di-resolve otomatis, pemanggil dapat memberi tahu pengguna untuk mengunduh
//! arsip secara manual lewat browser lalu memilih file `.zip` hasilnya di
//! [`install_from_local_archive`].

use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::fs::{self, File, OpenOptions};
use std::io::{Read, Write};
use std::path::{Path, PathBuf};
use std::time::Instant;

/// Nama folder staging ekstraksi (di dalam folder tujuan).
pub const STAGING_DIR_NAME: &str = ".ki_base_staging";
/// Nama folder arsip sementara (di dalam folder tujuan).
pub const TMP_DIR_NAME: &str = ".ki_base_tmp";

const CHUNK_SIZE: usize = 512 * 1024;
const USER_AGENT: &str = "KotaImpianRP-Launcher/0.1 (+https://github.com/Bent009/server-samp-cef)";

// ---------------------------------------------------------------------------
// Struktur konfigurasi paket GTA dasar
// ---------------------------------------------------------------------------

/// Satu bagian (part) dari arsip yang dipecah (mis. per ~1 GB).
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct BaseGamePart {
    /// Nama file bagian (dipakai untuk penamaan file sementara).
    #[serde(default)]
    pub filename: String,
    /// URL sumber (halaman MediaFire atau URL biner langsung).
    #[serde(default)]
    pub url: String,
    /// Ukuran byte bagian (0 = abaikan verifikasi ukuran).
    #[serde(default)]
    pub size_bytes: u64,
    /// SHA-256 bagian (kosong = abaikan verifikasi hash bagian).
    #[serde(default)]
    pub sha256: String,
}

/// Paket GTA dasar yang diunduh pada Mode B.
///
/// Bentuk 1 (satu arsip penuh):
/// ```json
/// { "filename": "KotaImpian_GTA_Base.zip", "url": "https://www.mediafire.com/file/xxx/file.zip",
///   "size_bytes": 1234567890, "sha256": "abcd..." }
/// ```
///
/// Bentuk 2 (daftar part berurutan, arsip dipecah per ~1 GB):
/// ```json
/// { "filename": "KotaImpian_GTA_Base.zip", "size_bytes": 2147483648, "sha256": "abcd...",
///   "parts": [ { "filename": "part1.zip", "url": "...", "size_bytes": 1073741824, "sha256": "..." } ] }
/// ```
#[derive(Debug, Clone, Serialize, Deserialize, PartialEq, Eq, Default)]
pub struct BaseGamePackage {
    /// Nama arsip gabungan (dipakai saat ekstraksi).
    #[serde(default)]
    pub filename: String,
    /// URL arsip penuh (dipakai bila `parts` kosong).
    #[serde(default)]
    pub url: String,
    /// Ukuran byte arsip gabungan (0 = abaikan verifikasi ukuran akhir).
    #[serde(default)]
    pub size_bytes: u64,
    /// SHA-256 arsip gabungan (kosong = abaikan verifikasi hash akhir).
    #[serde(default)]
    pub sha256: String,
    /// Daftar part berurutan (bila arsip dipecah).
    #[serde(default)]
    pub parts: Vec<BaseGamePart>,
}

impl BaseGamePackage {
    /// True bila paket berupa daftar part berurutan.
    pub fn is_multi_part(&self) -> bool {
        !self.parts.is_empty()
    }

    /// Jumlah berkas yang perlu diunduh (1 untuk arsip penuh).
    pub fn part_count(&self) -> usize {
        if self.is_multi_part() {
            self.parts.len()
        } else {
            1
        }
    }

    /// Validasi ringan konfigurasi paket.
    pub fn validate(&self) -> Result<(), BaseGameError> {
        if self.parts.is_empty() {
            if self.url.trim().is_empty() {
                return Err(BaseGameError::plain(
                    "Konfigurasi paket GTA dasar belum memiliki URL unduhan.",
                ));
            }
        } else {
            for (idx, part) in self.parts.iter().enumerate() {
                if part.url.trim().is_empty() {
                    return Err(BaseGameError::plain(format!(
                        "Part #{} paket GTA dasar tidak memiliki URL unduhan.",
                        idx + 1
                    )));
                }
            }
        }
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// Event progres
// ---------------------------------------------------------------------------

#[derive(Debug, Clone, Serialize)]
pub struct BaseGameProgress {
    /// Tahap: `resolving` | `downloading` | `verifying` | `extracting` |
    /// `installing` | `done` | `error`.
    pub stage: String,
    /// Persentase keseluruhan 0-100.
    pub percent: u8,
    /// Kecepatan unduhan saat ini (MB/s).
    pub speed_mbps: f64,
    /// Nama file yang sedang diproses.
    pub current_file: String,
    /// Pesan human-readable untuk UI.
    pub message: String,
    /// Bytes yang sudah diproses.
    pub bytes_done: u64,
    /// Total bytes (0 bila tidak diketahui).
    pub bytes_total: u64,
    /// True bila pengguna perlu mengunduh manual lewat browser (captcha).
    pub manual_download_required: bool,
}

impl BaseGameProgress {
    fn new(stage: &str, percent: u8, message: impl Into<String>) -> Self {
        Self {
            stage: stage.to_string(),
            percent: percent.min(100),
            speed_mbps: 0.0,
            current_file: String::new(),
            message: message.into(),
            bytes_done: 0,
            bytes_total: 0,
            manual_download_required: false,
        }
    }
}

// ---------------------------------------------------------------------------
// Error
// ---------------------------------------------------------------------------

#[derive(Debug, Clone)]
pub struct BaseGameError {
    pub message: String,
    /// True bila pengguna perlu mengunduh manual (captcha / gagal resolve).
    pub manual_download_required: bool,
}

impl BaseGameError {
    fn plain(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
            manual_download_required: false,
        }
    }

    fn manual(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
            manual_download_required: true,
        }
    }
}

impl std::fmt::Display for BaseGameError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{}", self.message)
    }
}

// ---------------------------------------------------------------------------
// Utilitas
// ---------------------------------------------------------------------------

/// Hitung SHA-256 file dengan streaming (file GTA bisa berukuran beberapa GB).
pub fn sha256_of_file(path: &Path) -> Result<String, String> {
    let mut file = File::open(path).map_err(|e| format!("Gagal membuka {:?}: {e}", path))?;
    let mut hasher = Sha256::new();
    let mut buf = vec![0u8; CHUNK_SIZE];
    loop {
        let read = file
            .read(&mut buf)
            .map_err(|e| format!("Gagal membaca {:?}: {e}", path))?;
        if read == 0 {
            break;
        }
        hasher.update(&buf[..read]);
    }
    Ok(hex::encode(hasher.finalize()))
}

fn is_valid_sha256_hex(value: &str) -> bool {
    value.len() == 64 && value.bytes().all(|b| b.is_ascii_hexdigit())
}

/// Nama file aman dari sebuah URL (fallback bila `filename` kosong).
fn filename_from_url(url: &str) -> String {
    let without_query = url.split(['?', '#']).next().unwrap_or(url);
    let last = without_query
        .rsplit('/')
        .find(|s| !s.is_empty())
        .unwrap_or("KotaImpian_GTA_Base.zip");
    let cleaned: String = last
        .chars()
        .map(|c| {
            if c.is_ascii_alphanumeric() || matches!(c, '.' | '-' | '_' | ' ') {
                c
            } else {
                '_'
            }
        })
        .collect();
    if cleaned.trim().is_empty() {
        "KotaImpian_GTA_Base.zip".to_string()
    } else {
        cleaned
    }
}

/// Cegah path traversal saat menulis file hasil ekstraksi.
fn sanitize_entry_path(dest: &Path, entry_name: &str) -> Option<PathBuf> {
    let normalized = entry_name.replace('\\', "/");
    if normalized.is_empty() {
        return None;
    }
    let mut out = dest.to_path_buf();
    for segment in normalized.split('/') {
        if segment.is_empty() || segment == "." {
            continue;
        }
        if segment == ".." {
            return None;
        }
        if segment.contains(':') {
            return None;
        }
        out.push(segment);
    }
    if out == dest {
        return None;
    }
    Some(out)
}

// ---------------------------------------------------------------------------
// Resolusi URL MediaFire
// ---------------------------------------------------------------------------

/// Cari posisi substring (case-insensitive) dalam `haystack`.
fn find_ci(haystack: &str, needle: &str) -> Option<usize> {
    if needle.is_empty() {
        return None;
    }
    let lower_hay = haystack.to_ascii_lowercase();
    let lower_needle = needle.to_ascii_lowercase();
    lower_hay.find(&lower_needle)
}

/// Ekstrak semua nilai atribut `href="..."` / `href='...'` dari HTML.
fn extract_href_values(html: &str) -> Vec<String> {
    let mut out = Vec::new();
    let lower = html.to_ascii_lowercase();
    let mut cursor = 0usize;
    while let Some(rel) = lower[cursor..].find("href") {
        let pos = cursor + rel;
        cursor = pos + 4;
        let rest = &html[pos + 4..];
        let trimmed = rest.trim_start();
        if !trimmed.starts_with('=') {
            continue;
        }
        let trimmed = trimmed[1..].trim_start();
        let mut chars = trimmed.chars();
        let quote = match chars.next() {
            Some('"') => '"',
            Some('\'') => '\'',
            _ => continue,
        };
        let value_part = &trimmed[1..];
        let end = match value_part.find(quote) {
            Some(idx) => idx,
            None => continue,
        };
        let value = value_part[..end].trim();
        if value.starts_with("http://") || value.starts_with("https://") {
            out.push(value.to_string());
        }
    }
    out
}

/// Decode entity HTML basics (mis. entitas `&` menjadi `&`).
///
/// Entitas ditulis memakai escape unicode agar sumber tetap bebas dari literal
/// HTML entity yang dapat rusak saat diproses tooling/editor.
fn decode_html_entities(input: &str) -> String {
    const AMP: &str = "\u{26}amp;";
    const QUOT: &str = "\u{26}quot;";
    const APOS: &str = "\u{26}#39;";
    const LT: &str = "\u{26}lt;";
    const GT: &str = "\u{26}gt;";
    input
        .replace(AMP, "\u{26}")
        .replace(QUOT, "\"")
        .replace(APOS, "'")
        .replace(LT, "<")
        .replace(GT, ">")
}

/// Ekstrak URL unduhan langsung dari halaman HTML MediaFire.
///
/// MediaFire menyajikan halaman HTML (bukan URL biner). Tombol unduh berada di
/// elemen `<a id="downloadButton" href="https://download1.mediafire.com/...">`.
/// Fungsi ini mencari elemen tersebut dan mengambil nilai `href`-nya.
pub fn extract_mediafire_download_url(html: &str) -> Option<String> {
    // 1) Prioritas: elemen ber-id "downloadButton".
    if let Some(idx) = find_ci(html, "downloadbutton") {
        let start = idx.saturating_sub(3000);
        let end = (idx + 6000).min(html.len());
        if start < end {
            let window = &html[start..end];
            for href in extract_href_values(window) {
                let decoded = decode_html_entities(&href);
                if looks_like_direct_mediafire(&decoded) {
                    return Some(decoded);
                }
            }
        }
    }

    // 2) Fallback: cari href mediafire yang tampak seperti link unduhan langsung.
    for href in extract_href_values(html) {
        let decoded = decode_html_entities(&href);
        if looks_like_direct_mediafire(&decoded) {
            return Some(decoded);
        }
    }

    None
}

fn looks_like_direct_mediafire(url: &str) -> bool {
    let lower = url.to_ascii_lowercase();
    if !lower.contains("mediafire.com") {
        return false;
    }
    // Tautan halaman MediaFire tidak pernah menjadi target unduhan langsung.
    if lower.contains("/file/") || lower.contains("/folder/") || lower.contains("/view/") {
        return false;
    }
    lower.contains("/")
}

/// Deteksi apakah respons HTTP adalah HTML (bukan biner).
fn is_html_content_type(content_type: &str) -> bool {
    let lower = content_type.to_ascii_lowercase();
    lower.contains("text/html") || lower.contains("application/xhtml")
}

// ---------------------------------------------------------------------------
// Pengunduhan
// ---------------------------------------------------------------------------

fn build_http_client() -> Result<reqwest::blocking::Client, BaseGameError> {
    reqwest::blocking::Client::builder()
        .user_agent(USER_AGENT)
        .timeout(std::time::Duration::from_secs(60))
        .connect_timeout(std::time::Duration::from_secs(20))
        .build()
        .map_err(|e| BaseGameError::plain(format!("Gagal inisialisasi HTTP client: {e}")))
}

/// Resolusi URL biner langsung dari URL konfigurasi (bisa halaman MediaFire).
///
/// Dipakai juga oleh modul `launcher_update` untuk me-resolve halaman MediaFire
/// installer Launcher (elemen `id="downloadButton"`).
pub fn resolve_direct_url(
    client: &reqwest::blocking::Client,
    url: &str,
) -> Result<String, BaseGameError> {
    let trimmed = url.trim();
    if !(trimmed.starts_with("http://") || trimmed.starts_with("https://")) {
        return Err(BaseGameError::plain(
            "URL paket GTA dasar harus diawali http:// atau https://.",
        ));
    }

    let resp = client
        .get(trimmed)
        .send()
        .map_err(|e| BaseGameError::manual(format!("Gagal menghubungi server unduhan: {e}")))?;

    let status = resp.status();
    if !status.is_success() {
        return Err(BaseGameError::manual(format!(
            "Server unduhan mengembalikan HTTP {status} untuk '{trimmed}'."
        )));
    }

    let content_type = resp
        .headers()
        .get(reqwest::header::CONTENT_TYPE)
        .and_then(|v| v.to_str().ok())
        .unwrap_or("")
        .to_string();

    if !is_html_content_type(&content_type) {
        // Sudah berupa biner (direct link) -> pakai apa adanya.
        return Ok(trimmed.to_string());
    }

    let html = resp
        .text()
        .map_err(|e| BaseGameError::manual(format!("Gagal membaca halaman MediaFire: {e}")))?;

    match extract_mediafire_download_url(&html) {
        Some(direct) => Ok(direct),
        None => Err(BaseGameError::manual(format!(
            "Tidak dapat menemukan tombol unduh MediaFire pada halaman '{trimmed}'. \
             MediaFire mungkin menampilkan captcha. Gunakan tombol 'Buka di Browser' lalu \
             'Pilih File .zip Hasil Unduhan'."
        ))),
    }
}

/// Unduh satu URL ke `dest` dengan dukungan resume (`Range: bytes=N-`).
fn download_to_file(
    client: &reqwest::blocking::Client,
    url: &str,
    dest: &Path,
    expected_size: u64,
    mut on_progress: impl FnMut(u64, u64, f64),
) -> Result<(), BaseGameError> {
    if let Some(parent) = dest.parent() {
        fs::create_dir_all(parent)
            .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder sementara: {e}")))?;
    }

    let mut existing = fs::metadata(dest)
        .map(|m| m.len())
        .unwrap_or(0);
    if existing > 0 && expected_size > 0 && existing > expected_size {
        // Berkas lebih besar dari yang diharapkan -> mulai ulang.
        let _ = fs::remove_file(dest);
        existing = 0;
    }

    let mut request = client.get(url);
    if existing > 0 {
        request = request.header("Range", format!("bytes={existing}-"));
    }

    let resp = request.send().map_err(|e| {
        BaseGameError::manual(format!("Gagal mengunduh '{url}': {e}"))
    })?;

    let status = resp.status();
    let append;

    if status == reqwest::StatusCode::PARTIAL_CONTENT {
        append = true;
    } else if status.is_success() {
        // Server mengabaikan Range -> unduh ulang dari awal.
        append = false;
        existing = 0;
    } else if status == reqwest::StatusCode::RANGE_NOT_SATISFIABLE {
        // Berkas lokal mungkin sudah lengkap.
        if expected_size > 0 && existing == expected_size {
            on_progress(existing, expected_size, 0.0);
            return Ok(());
        }
        let _ = fs::remove_file(dest);
        return Err(BaseGameError::plain(format!(
            "Server menolak range unduhan untuk '{url}'. Silakan coba ulang."
        )));
    } else {
        return Err(BaseGameError::manual(format!(
            "Unduhan '{url}' gagal dengan HTTP {status}."
        )));
    }

    let total = expected_size.max(if append { existing } else { 0 });

    let mut file = if append {
        OpenOptions::new()
            .append(true)
            .create(true)
            .open(dest)
    } else {
        File::create(dest)
    }
    .map_err(|e| BaseGameError::plain(format!("Gagal membuat berkas unduhan: {e}")))?;

    let mut reader = resp;
    let mut buf = vec![0u8; CHUNK_SIZE];
    let mut written = existing;
    let mut last_tick = Instant::now();
    let mut last_bytes = written;

    loop {
        let read = match reader.read(&mut buf) {
            Ok(0) => break,
            Ok(n) => n,
            Err(e) => {
                return Err(BaseGameError::manual(format!(
                    "Koneksi terputus saat mengunduh '{url}': {e}. Unduhan dapat dilanjutkan dari titik terakhir."
                )));
            }
        };
        file.write_all(&buf[..read]).map_err(|e| {
            BaseGameError::plain(format!("Gagal menyimpan berkas unduhan: {e}"))
        })?;
        written += read as u64;

        let elapsed = last_tick.elapsed().as_secs_f64();
        if elapsed >= 0.4 {
            let speed = ((written.saturating_sub(last_bytes)) as f64 / elapsed) / (1024.0 * 1024.0);
            on_progress(written, total, speed);
            last_tick = Instant::now();
            last_bytes = written;
        }
    }

    file.flush()
        .map_err(|e| BaseGameError::plain(format!("Gagal menyimpan berkas unduhan: {e}")))?;
    on_progress(written, total, 0.0);

    Ok(())
}

/// Gabungkan beberapa part menjadi satu arsip utuh.
fn concat_parts(parts: &[PathBuf], dest: &Path) -> Result<(), BaseGameError> {
    let mut out = File::create(dest)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuat arsip gabungan: {e}")))?;
    for part in parts {
        let mut input = File::open(part)
            .map_err(|e| BaseGameError::plain(format!("Gagal membuka part {:?}: {e}", part)))?;
        let mut buf = vec![0u8; CHUNK_SIZE];
        loop {
            let read = input
                .read(&mut buf)
                .map_err(|e| BaseGameError::plain(format!("Gagal membaca part {:?}: {e}", part)))?;
            if read == 0 {
                break;
            }
            out.write_all(&buf[..read])
                .map_err(|e| BaseGameError::plain(format!("Gagal menulis arsip gabungan: {e}")))?;
        }
    }
    out.flush()
        .map_err(|e| BaseGameError::plain(format!("Gagal menyimpan arsip gabungan: {e}")))?;
    Ok(())
}

/// Ekstrak arsip `.zip` ke `dest_dir` dengan proteksi path traversal.
fn extract_zip(
    archive_path: &Path,
    dest_dir: &Path,
    mut on_progress: impl FnMut(usize, usize, u64, u64, String),
) -> Result<usize, BaseGameError> {
    fs::create_dir_all(dest_dir)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder staging: {e}")))?;

    let file = File::open(archive_path)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuka arsip {:?}: {e}", archive_path)))?;
    let mut archive = zip::ZipArchive::new(file)
        .map_err(|e| BaseGameError::plain(format!("Arsip ZIP rusak / tidak dapat dibaca: {e}")))?;

    let total_entries = archive.len();
    let total_bytes: u64 = (0..total_entries)
        .filter_map(|i| archive.by_index(i).ok().map(|f| f.size()))
        .sum();

    let mut done_bytes: u64 = 0;
    let mut extracted = 0usize;

    for index in 0..total_entries {
        let mut entry = match archive.by_index(index) {
            Ok(e) => e,
            Err(e) => {
                return Err(BaseGameError::plain(format!(
                    "Gagal membaca entri arsip #{index}: {e}"
                )))
            }
        };
        let entry_name = entry
            .name()
            .map_err(|e| {
                BaseGameError::plain(format!("Gagal membaca nama entri arsip #{index}: {e}"))
            })?
            .to_string();
        let is_dir = entry.is_dir();
        let entry_size = entry.size();

        let target = match sanitize_entry_path(dest_dir, &entry_name) {
            Some(p) => p,
            None => continue,
        };

        if is_dir {
            let _ = fs::create_dir_all(&target);
            continue;
        }

        if let Some(parent) = target.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder ekstraksi: {e}")))?;
        }

        let mut out = File::create(&target).map_err(|e| {
            BaseGameError::plain(format!("Gagal membuat file '{}': {e}", entry_name))
        })?;
        let mut buf = vec![0u8; CHUNK_SIZE];
        loop {
            let read = match entry.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => n,
                Err(e) => {
                    return Err(BaseGameError::plain(format!(
                        "Gagal mengekstrak '{}': {e}",
                        entry_name
                    )))
                }
            };
            out.write_all(&buf[..read]).map_err(|e| {
                BaseGameError::plain(format!("Gagal menulis '{}': {e}", entry_name))
            })?;
        }
        out.flush()
            .map_err(|e| BaseGameError::plain(format!("Gagal menyimpan '{}': {e}", entry_name)))?;

        extracted += 1;
        done_bytes += entry_size;
        on_progress(
            extracted,
            total_entries,
            done_bytes,
            total_bytes,
            entry_name,
        );
    }

    Ok(extracted)
}

/// Pindahkan isi hasil ekstraksi ke folder tujuan dan bersihkan staging.
fn install_extracted(staging: &Path, target: &Path) -> Result<usize, BaseGameError> {
    // Bila arsip仅有 satu folder akar, flatten isinya ke folder tujuan.
    let mut root = staging.to_path_buf();
    if !staging.join("gta_sa.exe").is_file() {
        if let Ok(children) = fs::read_dir(staging) {
            let all: Vec<PathBuf> = children.flatten().map(|e| e.path()).collect();
            let dirs: Vec<PathBuf> = all.iter().filter(|p| p.is_dir()).cloned().collect();
            let files: Vec<PathBuf> = all.iter().filter(|p| p.is_file()).cloned().collect();
            if dirs.len() == 1 && files.is_empty() {
                let candidate = &dirs[0];
                if candidate.join("gta_sa.exe").is_file() {
                    root = candidate.clone();
                }
            }
        }
    }

    let mut moved = 0usize;
    let entries = fs::read_dir(&root)
        .map_err(|e| BaseGameError::plain(format!("Gagal membaca hasil ekstraksi: {e}")))?;
    for entry in entries.flatten() {
        let src = entry.path();
        let dest = target.join(entry.file_name());
        if dest.exists() {
            let _ = fs::remove_dir_all(&dest);
            let _ = fs::remove_file(&dest);
        }
        if fs::rename(&src, &dest).is_err() {
            // Fallback: salin manual bila rename gagal (mis. beda volume).
            copy_recursive(&src, &dest)?;
            let _ = if src.is_dir() {
                fs::remove_dir_all(&src)
            } else {
                fs::remove_file(&src)
            };
        }
        moved += 1;
    }

    Ok(moved)
}

fn copy_recursive(src: &Path, dest: &Path) -> Result<(), BaseGameError> {
    if src.is_dir() {
        fs::create_dir_all(dest)
            .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder: {e}")))?;
        let entries = fs::read_dir(src)
            .map_err(|e| BaseGameError::plain(format!("Gagal membaca folder: {e}")))?;
        for entry in entries.flatten() {
            copy_recursive(&entry.path(), &dest.join(entry.file_name()))?;
        }
        Ok(())
    } else {
        if let Some(parent) = dest.parent() {
            fs::create_dir_all(parent)
                .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder: {e}")))?;
        }
        fs::copy(src, dest).map_err(|e| {
            BaseGameError::plain(format!(
                "Gagal menyalin '{:?}' ke '{:?}': {e}",
                src, dest
            ))
        })?;
        Ok(())
    }
}

// ---------------------------------------------------------------------------
// API publik
// ---------------------------------------------------------------------------

/// Laporan hasil instalasi paket GTA dasar.
#[derive(Debug, Clone, Serialize)]
pub struct BaseGameInstallReport {
    pub installed_path: String,
    pub archive_size: u64,
    pub archive_sha256: String,
    pub files_installed: usize,
    pub part_count: usize,
    pub multi_part: bool,
    pub gta_exe_present: bool,
}

/// Unduh paket GTA dasar dari server lalu pasang ke `target_dir`.
pub fn install_package(
    target_dir: &Path,
    package: &BaseGamePackage,
    mut on_progress: impl FnMut(BaseGameProgress),
) -> Result<BaseGameInstallReport, BaseGameError> {
    package.validate()?;

    let target = target_dir.to_path_buf();
    fs::create_dir_all(&target)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder tujuan: {e}")))?;

    if target.join("gta_sa.exe").is_file() {
        return Err(BaseGameError::plain(
            "GTA:SA sudah terpasang di folder tujuan. Pilih folder lain yang masih kosong.",
        ));
    }

    let tmp_dir = target.join(TMP_DIR_NAME);
    let staging_dir = target.join(STAGING_DIR_NAME);
    let _ = fs::remove_dir_all(&tmp_dir);
    let _ = fs::remove_dir_all(&staging_dir);
    fs::create_dir_all(&tmp_dir)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder sementara: {e}")))?;

    let client = build_http_client()?;
    let part_count = package.part_count();

    // ---- Tahap 1: unduh semua berkas (satu arsip penuh atau daftar part) ---
    let mut downloaded_parts: Vec<PathBuf> = Vec::new();

    for idx in 0..part_count {
        let (url, expected_size, expected_hash, label) = if package.is_multi_part() {
            let part = &package.parts[idx];
            (
                part.url.clone(),
                part.size_bytes,
                part.sha256.clone(),
                if part.filename.trim().is_empty() {
                    format!("part {}/{}", idx + 1, part_count)
                } else {
                    part.filename.clone()
                },
            )
        } else {
            (
                package.url.clone(),
                package.size_bytes,
                package.sha256.clone(),
                if package.filename.trim().is_empty() {
                    "KotaImpian_GTA_Base.zip".to_string()
                } else {
                    package.filename.clone()
                },
            )
        };

        let base = 5u64;
        let span = 65u64;
        let part_base = base + (span * idx as u64 / part_count as u64);
        let part_span = span / part_count as u64;

        on_progress(BaseGameProgress::new(
            "resolving",
            part_base as u8,
            format!("Menghubungi server unduhan ({}/{}): {}", idx + 1, part_count, label),
        ));

        let direct_url = resolve_direct_url(&client, &url)?;

        let safe_label = filename_from_url(&label);
        let part_dest = tmp_dir.join(format!("{:02}_{}.part", idx, safe_label));

        let label_clone = label.clone();
        download_to_file(
            &client,
            &direct_url,
            &part_dest,
            expected_size,
            |done, total, speed| {
                let pct = if total > 0 {
                    part_base + (part_span * done / total)
                } else {
                    part_base
                };
                on_progress(BaseGameProgress {
                    stage: "downloading".to_string(),
                    percent: pct.min(99) as u8,
                    speed_mbps: speed,
                    current_file: label_clone.clone(),
                    message: format!(
                        "Mengunduh ({}/{}): {} — {:.2} MB/s",
                        idx + 1,
                        part_count,
                        label_clone,
                        speed
                    ),
                    bytes_done: done,
                    bytes_total: total,
                    manual_download_required: false,
                });
            },
        )?;

        // Verifikasi ukuran + SHA-256 per berkas/part.
        let actual_size = fs::metadata(&part_dest)
            .map(|m| m.len())
            .map_err(|e| BaseGameError::plain(format!("Gagal membaca berkas terunduh: {e}")))?;
        if expected_size > 0 && actual_size != expected_size {
            let _ = fs::remove_file(&part_dest);
            return Err(BaseGameError::plain(format!(
                "Ukuran '{label}' tidak cocok (diharapkan {} B, diterima {} B). Unduhan dibatalkan.",
                expected_size, actual_size
            )));
        }
        if is_valid_sha256_hex(&expected_hash) {
            on_progress(BaseGameProgress::new(
                "verifying",
                (part_base + part_span) as u8,
                format!("Memverifikasi SHA-256 ({}/{}): {}", idx + 1, part_count, label),
            ));
            let hash = sha256_of_file(&part_dest)
                .map_err(|e| BaseGameError::plain(e))?;
            if !hash.eq_ignore_ascii_case(&expected_hash) {
                let _ = fs::remove_file(&part_dest);
                return Err(BaseGameError::plain(format!(
                    "Hash SHA-256 '{label}' tidak cocok (file korup). Unduhan dibatalkan."
                )));
            }
        }

        // Rename .part -> nama final part.
        let final_path = tmp_dir.join(format!("{:02}_{}", idx, safe_label));
        fs::rename(&part_dest, &final_path).map_err(|e| {
            BaseGameError::plain(format!("Gagal menfinalkan berkas terunduh: {e}"))
        })?;
        downloaded_parts.push(final_path);
    }

    // ---- Tahap 2: gabungkan part bila perlu ----
    let archive_name = if package.filename.trim().is_empty() {
        "KotaImpian_GTA_Base.zip".to_string()
    } else {
        package.filename.trim().to_string()
    };
    let archive_path = tmp_dir.join(&archive_name);

    if package.is_multi_part() {
        on_progress(BaseGameProgress::new(
            "verifying",
            72,
            format!("Menggabungkan {} part menjadi satu arsip...", part_count),
        ));
        concat_parts(&downloaded_parts, &archive_path)?;
    } else {
        fs::rename(&downloaded_parts[0], &archive_path).map_err(|e| {
            BaseGameError::plain(format!("Gagal menfinalkan arsip unduhan: {e}"))
        })?;
    }

    // ---- Tahap 3: verifikasi akhir arsip gabungan ----
    let archive_size = fs::metadata(&archive_path)
        .map(|m| m.len())
        .map_err(|e| BaseGameError::plain(format!("Gagal membaca arsip: {e}")))?;

    if package.size_bytes > 0 && archive_size != package.size_bytes {
        let _ = fs::remove_file(&archive_path);
        return Err(BaseGameError::plain(format!(
            "Ukuran arsip gabungan tidak cocok (diharapkan {} B, diterima {} B).",
            package.size_bytes, archive_size
        )));
    }

    let archive_hash = sha256_of_file(&archive_path).map_err(|e| BaseGameError::plain(e))?;
    if is_valid_sha256_hex(&package.sha256) && !archive_hash.eq_ignore_ascii_case(&package.sha256) {
        let _ = fs::remove_file(&archive_path);
        return Err(BaseGameError::plain(
            "Hash SHA-256 arsip gabungan tidak cocok. Instalasi dibatalkan.",
        ));
    }

    // ---- Tahap 4: ekstraksi ----
    on_progress(BaseGameProgress::new(
        "extracting",
        75,
        "Mengekstrak arsip GTA ke folder tujuan...",
    ));

    let mut extracted_files = 0usize;
    {
        let staging_for_extract = staging_dir.clone();
        let mut archive_label = archive_name.clone();
        extract_zip(
            &archive_path,
            &staging_for_extract,
            |done, total_entries, done_bytes, total_bytes, entry| {
                let pct = if total_bytes > 0 {
                    75 + (18 * done_bytes / total_bytes)
                } else if total_entries > 0 {
                    75 + (18 * done as u64 / total_entries as u64)
                } else {
                    75
                };
                archive_label = entry.clone();
                on_progress(BaseGameProgress {
                    stage: "extracting".to_string(),
                    percent: pct.min(93) as u8,
                    speed_mbps: 0.0,
                    current_file: entry.clone(),
                    message: format!("Mengekstrak ({done}/{total_entries}): {entry}"),
                    bytes_done: done_bytes,
                    bytes_total: total_bytes,
                    manual_download_required: false,
                });
            },
        )
        .map(|count| {
            extracted_files = count;
        })?;
    }

    // ---- Tahap 5: pasang ke folder tujuan ----
    on_progress(BaseGameProgress::new(
        "installing",
        95,
        "Memasang file GTA ke folder tujuan...",
    ));
    let moved = install_extracted(&staging_dir, &target)?;

    // ---- Tahap 6: bersihkan arsip & folder sementara ----
    let _ = fs::remove_dir_all(&tmp_dir);
    let _ = fs::remove_dir_all(&staging_dir);

    let gta_exe_present = target.join("gta_sa.exe").is_file();
    if !gta_exe_present {
        return Err(BaseGameError::plain(
            "Arsip berhasil diekstrak tetapi gta_sa.exe tidak ditemukan di folder tujuan. \
             Pastikan paket berisi instalasi GTA San Andreas yang lengkap.",
        ));
    }

    on_progress(BaseGameProgress::new(
        "done",
        100,
        format!(
            "Instalasi GTA:SA selesai: {} file, folder {}",
            moved, target.display()
        ),
    ));

    Ok(BaseGameInstallReport {
        installed_path: target.to_string_lossy().to_string(),
        archive_size,
        archive_sha256: archive_hash,
        files_installed: moved.max(extracted_files),
        part_count,
        multi_part: package.is_multi_part(),
        gta_exe_present,
    })
}

// ---------------------------------------------------------------------------
// Fallback unduhan manual
// ---------------------------------------------------------------------------

/// Pasang GTA dari arsip `.zip` lokal (fallback unduhan manual MediaFire).
///
/// Alur: pengguna mengunduh arsip lewat browser (karena MediaFire meminta
/// captcha), lalu memilih file `.zip` tersebut di Launcher. Arsip yang sama
/// diverifikasi SHA-256 (bila `expected_sha256` diisi), diekstrak, dipasang,
/// dan berkas arsip sementara dihapus.
pub fn install_from_local_archive(
    archive_path: &Path,
    target_dir: &Path,
    expected_sha256: &str,
    mut on_progress: impl FnMut(BaseGameProgress),
) -> Result<BaseGameInstallReport, BaseGameError> {
    if !archive_path.is_file() {
        return Err(BaseGameError::plain(
            "Berkas arsip yang dipilih tidak ditemukan.",
        ));
    }

    let target = target_dir.to_path_buf();
    fs::create_dir_all(&target)
        .map_err(|e| BaseGameError::plain(format!("Gagal membuat folder tujuan: {e}")))?;

    if target.join("gta_sa.exe").is_file() {
        return Err(BaseGameError::plain(
            "GTA:SA sudah terpasang di folder tujuan. Pilih folder lain yang masih kosong.",
        ));
    }

    let archive_size = fs::metadata(archive_path)
        .map(|m| m.len())
        .map_err(|e| BaseGameError::plain(format!("Gagal membaca arsip: {e}")))?;

    on_progress(BaseGameProgress::new(
        "verifying",
        10,
        "Memverifikasi SHA-256 arsip hasil unduhan manual...",
    ));

    let archive_hash = sha256_of_file(archive_path).map_err(|e| BaseGameError::plain(e))?;
    if is_valid_sha256_hex(expected_sha256) && !archive_hash.eq_ignore_ascii_case(expected_sha256) {
        return Err(BaseGameError::plain(
            "Hash SHA-256 arsip tidak cocok dengan paket GTA dasar yang dikonfigurasi. \
             Pastikan Anda memilih berkas yang benar.",
        ));
    }

    let staging_dir = target.join(STAGING_DIR_NAME);
    let _ = fs::remove_dir_all(&staging_dir);

    on_progress(BaseGameProgress::new(
        "extracting",
        20,
        "Mengekstrak arsip GTA ke folder tujuan...",
    ));

    let extracted_files = extract_zip(
        archive_path,
        &staging_dir,
        |done, total_entries, done_bytes, total_bytes, entry| {
            let pct = if total_bytes > 0 {
                20 + (70 * done_bytes / total_bytes)
            } else if total_entries > 0 {
                20 + (70 * done as u64 / total_entries as u64)
            } else {
                20
            };
            on_progress(BaseGameProgress {
                stage: "extracting".to_string(),
                percent: pct.min(90) as u8,
                speed_mbps: 0.0,
                current_file: entry.clone(),
                message: format!("Mengekstrak ({done}/{total_entries}): {entry}"),
                bytes_done: done_bytes,
                bytes_total: total_bytes,
                manual_download_required: false,
            });
        },
    )?;

    on_progress(BaseGameProgress::new(
        "installing",
        92,
        "Memasang file GTA ke folder tujuan...",
    ));
    let moved = install_extracted(&staging_dir, &target)?;

    // Bersihkan arsip & staging setelah pemasangan.
    let _ = fs::remove_dir_all(&staging_dir);

    let gta_exe_present = target.join("gta_sa.exe").is_file();
    if !gta_exe_present {
        return Err(BaseGameError::plain(
            "Arsip berhasil diekstrak tetapi gta_sa.exe tidak ditemukan di folder tujuan.",
        ));
    }

    on_progress(BaseGameProgress::new(
        "done",
        100,
        format!(
            "Instalasi GTA:SA selesai: {} file, folder {}",
            moved,
            target.display()
        ),
    ));

    Ok(BaseGameInstallReport {
        installed_path: target.to_string_lossy().to_string(),
        archive_size,
        archive_sha256: archive_hash,
        files_installed: moved.max(extracted_files),
        part_count: 1,
        multi_part: false,
        gta_exe_present,
    })
}

/// Buka halaman unduhan paket GTA dasar di browser pengguna (fallback captcha).
pub fn open_package_in_browser(url: &str) -> Result<(), BaseGameError> {
    let trimmed = url.trim();
    if !(trimmed.starts_with("http://") || trimmed.starts_with("https://")) {
        return Err(BaseGameError::plain(
            "URL paket GTA dasar harus diawali http:// atau https://.",
        ));
    }
    crate::safe_open::open_url(trimmed).map_err(BaseGameError::plain)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn extracts_mediafire_download_button_url() {
        let html = r#"
        <html><body>
          <div class="download_link">
            <a id="downloadButton" class="download_link" href="https://download1.mediafire.com/xyz/abc/KotaImpian_GTA_Base.zip?dkey=abc&dl=1">Download (2.1 GB)</a>
          </div>
        </body></html>"#;
        let url = extract_mediafire_download_url(html).expect("harus menemukan URL");
        assert_eq!(
            url,
            "https://download1.mediafire.com/xyz/abc/KotaImpian_GTA_Base.zip?dkey=abc&dl=1"
        );
    }

    #[test]
    fn ignores_mediafire_page_links() {
        let html = r#"
        <a href="https://www.mediafire.com/file/abc123/KotaImpian_GTA_Base.zip">Buka</a>
        <a href="https://www.mediafire.com/folder/xyz">Folder</a>"#;
        assert!(extract_mediafire_download_url(html).is_none());
    }

    #[test]
    fn detects_captcha_page_as_unresolvable() {
        let html = "<html><body><div class=\"captcha\">Verify you are human</div></body></html>";
        assert!(extract_mediafire_download_url(html).is_none());
    }

    #[test]
    fn rejects_path_traversal_entries() {
        let dest = Path::new("C:/tmp/out");
        assert!(sanitize_entry_path(dest, "../evil.txt").is_none());
        assert!(sanitize_entry_path(dest, "a/../../evil.txt").is_none());
        assert!(sanitize_entry_path(dest, "C:/evil.txt").is_none());
        assert!(sanitize_entry_path(dest, "ok/file.txt").is_some());
    }

    #[test]
    fn package_validation_rejects_empty_url() {
        let pkg = BaseGamePackage {
            filename: "KotaImpian_GTA_Base.zip".to_string(),
            ..Default::default()
        };
        assert!(pkg.validate().is_err());
    }

    #[test]
    fn package_supports_multi_part() {
        let pkg = BaseGamePackage {
            filename: "KotaImpian_GTA_Base.zip".to_string(),
            url: "https://example.invalid/full.zip".to_string(),
            size_bytes: 100,
            sha256: "a".repeat(64),
            parts: vec![
                BaseGamePart {
                    filename: "p1.zip".to_string(),
                    url: "https://example.invalid/p1.zip".to_string(),
                    size_bytes: 50,
                    sha256: "b".repeat(64),
                },
                BaseGamePart {
                    filename: "p2.zip".to_string(),
                    url: "https://example.invalid/p2.zip".to_string(),
                    size_bytes: 50,
                    sha256: "c".repeat(64),
                },
            ],
        };
        assert!(pkg.validate().is_ok());
        assert!(pkg.is_multi_part());
        assert_eq!(pkg.part_count(), 2);
    }

    #[test]
    fn sha256_helper_matches_known_value() {
        let dir = std::env::temp_dir().join(format!("ki_base_test_{}", std::process::id()));
        let _ = fs::create_dir_all(&dir);
        let file = dir.join("a.txt");
        fs::write(&file, b"abc").unwrap();
        let hash = sha256_of_file(&file).unwrap();
        assert_eq!(
            hash,
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
        );
        let _ = fs::remove_dir_all(&dir);
    }
}