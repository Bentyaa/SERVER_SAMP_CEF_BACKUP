use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::fs;
use std::path::{Path, PathBuf};
use std::time::{SystemTime, UNIX_EPOCH};

// SampVoice Plus 1.8.0, manual x86 build for DL-R1 (legacy v11).
const VOICE_HASH: &str = "9CBB01DE9B9EE72CD081100D73129AAB090061AABA922D998CB206437F1F17F1";
const SAMPVOICE_03DL_WHITELIST_SHA256: &[&str] = &[VOICE_HASH];
const VOICE_PLUGIN: &[u8] = include_bytes!("../voice/sampvoice.asi");

pub const PINS: [(&str, &str); 4] = [
    ("cef.asi", "057F9E267AD1BB492AB23E04C1869075B1EDEF482A7D2B2823AD6FF8B66359E7"),
    ("cef/client.dll", "E49C34F3198DF37422F79248FDC091B039B1BAF727F225D5E6EAAD22215592E1"),
    ("cef/renderer.exe", "A23769438413951C11B693FE07BA166F8B1FF6C14B5F11386609556A5DA2F778"),
    ("sampvoice.asi", VOICE_HASH),
];

pub fn ensure_plugins(dir: &Path) -> Result<(), String> {
    for (name, expected) in PINS {
        if name == "sampvoice.asi" { continue; }
        if sha256_uppercase_hex(&dir.join(name)).as_deref() != Some(expected) {
            return Err(format!("{name} tidak cocok dengan paket CEF EVOSTATE. Jalankan sinkronisasi klien."));
        }
    }
    if !dir.join("bass.dll").is_file() {
        return Err("bass.dll SA-MP tidak ditemukan.".into());
    }
    install_voice(dir)
}

fn install_voice(dir: &Path) -> Result<(), String> {
    use std::io::Write;
    let path = dir.join("sampvoice.asi");
    if !path.exists() {
        if hex::encode_upper(Sha256::digest(VOICE_PLUGIN)) != VOICE_HASH {
            return Err("Checksum SampVoice internal salah.".into());
        }
        let mut file = fs::OpenOptions::new().write(true).create_new(true).open(&path)
            .map_err(|e| format!("Gagal memasang SampVoice: {e}"))?;
        if let Err(e) = file.write_all(VOICE_PLUGIN).and_then(|_| file.sync_all()) {
            drop(file);
            let _ = fs::remove_file(&path);
            return Err(format!("Gagal menyimpan SampVoice: {e}"));
        }
    }
    if !is_whitelisted_sampvoice_03dl(dir, SAMPVOICE_03DL_WHITELIST_SHA256) {
        return Err("SampVoice tidak cocok. Jalankan perbaikan kompatibilitas modpack.".into());
    }
    Ok(())
}

const BLACKLIST_FILES: &[(&str, &str)] = &[
    ("SAMPFUNCS.asi", "Plugin khusus SA-MP 0.3.7 (crash di 0.3.DL-R1)"),
    ("anticrasher037.asi", "Patch memori SA-MP 0.3.7 (crash di 0.3.DL-R1)"),
    ("sampvoice.asi", "Plugin voice SA-MP 0.3.7 (bentrok dengan 0.3.DL-R1)"),
    ("SAMP-GPS.asi", "Plugin GPS SA-MP 0.3.7 (bentrok dengan 0.3.DL-R1)"),
    ("samp-client-compat.asi", "Hook kompatibilitas SA-MP bentrok dengan CEF 0.3.DL-R1"),
    ("SAMPGraphicRestore.asi", "Rawan bentrok hook D3D9 dengan CEF"),
    ("V_HUD_by_DK22Pac.asi", "Custom HUD bentrok dengan HUD CEF EVOSTATE"),
    ("samp.asi", "Plugin SA-MP bentrok dengan 0.3.DL-R1"),
    ("rcon.asi", "Plugin tambahan tidak kompatibel"),
    ("BulletTrace.asi", "Terikat offset memori SA-MP 0.3.7"),
    ("crashes.asi", "Crash-handler lama bentrok dengan 0.3.DL-R1 + CEF"),
    ("crashes.cfg", "Konfigurasi crashes.asi"),
    ("InterfaceEditor.asi", "Modifikasi HUD bentrok dengan UI CEF EVOSTATE"),
    ("InterfaceEditor.ini", "Konfigurasi InterfaceEditor.asi"),
    ("dinput8.dll", "ASI Loader ganda (sudah memakai vorbisFile.dll + vorbisHooked.dll)"),
    ("cleo\\anticrasher037.cs", "Skrip CLEO anticrasher khusus 0.3.7"),
    ("cleo\\C_HUD.cs", "Skrip CLEO custom HUD/SAMPFUNCS (hang/bentrok HUD CEF di 0.3.DL-R1)"),
    ("cleo\\damageinformer.cs", "Skrip CLEO damage informer khusus 0.3.7/SAMPFUNCS (crash di 0.3.DL-R1)"),
    ("cleo\\Health by SampHack.cs", "Skrip CLEO HUD HP khusus 0.3.7/SAMPFUNCS (hang loading di 0.3.DL-R1)"),
    ("cleo\\Render.cs", "Skrip CLEO render helper SAMPFUNCS (hang loading tanpa SAMPFUNCS.asi)"),
    ("cleo\\samp++.cs", "Skrip CLEO SAMPFUNCS 0AFA/0AF8 (hang loading tanpa SAMPFUNCS.asi)"),
];

const BLACKLIST_DIRS: &[(&str, &str)] = &[
    ("SAMPFUNCS", "Folder plugin SAMPFUNCS khusus 0.3.7"),
    ("sampvoice_custom", "Folder plugin sampvoice khusus 0.3.7"),
];

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct QuarantineItem {
    pub relative_path: String,
    pub kind: String,
    pub reason: String,
    #[serde(default)]
    pub timestamp: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ConfigChange {
    pub relative_path: String,
    pub change: String,
    #[serde(default)]
    pub timestamp: String,
}

#[derive(Debug, Clone, Serialize)]
pub struct ModpackScanReport {
    pub has_enb: bool,
    pub has_reshade: bool,
    pub has_local_d3d9: bool,
    pub conflicts: Vec<QuarantineItem>,
    pub reshade_needs_sanitize: bool,
    pub has_backup: bool,
}

#[derive(Debug, Clone, Serialize)]
pub struct ModpackApplyReport {
    pub quarantined: Vec<QuarantineItem>,
    pub sanitized_configs: Vec<ConfigChange>,
    pub enb_preserved: bool,
    pub reshade_preserved: bool,
}

#[derive(Debug, Clone, Serialize)]
pub struct ModpackRestoreReport {
    pub restored_count: usize,
}

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
struct BackupManifestV2 {
    #[serde(default = "default_schema_version")]
    schema_version: u32,
    #[serde(default)]
    updated_at: String,
    #[serde(default)]
    gta_dir: String,
    #[serde(default)]
    quarantined_items: Vec<QuarantineItem>,
    #[serde(default)]
    modified_configs: Vec<ConfigChange>,
}

fn default_schema_version() -> u32 {
    2
}

fn now_epoch_string() -> String {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs().to_string())
        .unwrap_or_else(|_| "0".to_string())
}

fn detect_graphics_mods(dir: &Path) -> (bool, bool, bool) {
    let has_enb = dir.join("enbseries.ini").is_file()
        || dir.join("enblocal.ini").is_file()
        || dir.join("enbseries.asi").is_file()
        || dir.join("enbseries").is_dir();
    let has_reshade = dir.join("ReShade.ini").is_file()
        || dir.join("reshade-shaders").is_dir()
        || dir.join("dxgi.dll").is_file();
    let has_local_d3d9 = dir.join("d3d9.dll").is_file();
    (has_enb, has_reshade, has_local_d3d9)
}

fn reshade_needs_cache_fix(dir: &Path) -> Option<String> {
    let ini_path = dir.join("ReShade.ini");
    let content = fs::read_to_string(&ini_path).ok()?;
    for line in content.lines() {
        if let Some(val) = line.strip_prefix("IntermediateCachePath=") {
            let trimmed = val.trim();
            let lower = trimmed.to_ascii_lowercase();
            if lower.len() > 9 && lower.as_bytes()[1] == b':' && lower[2..].starts_with("\\users\\") {
                if !Path::new(trimmed).is_dir() {
                    return Some(trimmed.to_string());
                }
            }
        }
    }
    None
}

fn sha256_uppercase_hex(path: &Path) -> Option<String> {
    let bytes = fs::read(path).ok()?;
    let mut hasher = Sha256::new();
    hasher.update(bytes);
    Some(hex::encode(hasher.finalize()).to_ascii_uppercase())
}

pub fn is_whitelisted_sampvoice_03dl(dir: &Path, whitelist: &[&str]) -> bool {
    if whitelist.is_empty() {
        return false;
    }
    let sv_asi = dir.join("sampvoice.asi");
    if !sv_asi.is_file() {
        return false;
    }
    if let Some(hash) = sha256_uppercase_hex(&sv_asi) {
        whitelist.iter().any(|w| w.trim().eq_ignore_ascii_case(&hash))
    } else {
        false
    }
}

fn find_conflicts(dir: &Path) -> Vec<QuarantineItem> {
    find_conflicts_with_whitelist(dir, SAMPVOICE_03DL_WHITELIST_SHA256)
}

fn find_conflicts_with_whitelist(dir: &Path, sv_whitelist: &[&str]) -> Vec<QuarantineItem> {
    let mut items = Vec::new();
    let ts = now_epoch_string();
    let allow_sampvoice_03dl = is_whitelisted_sampvoice_03dl(dir, sv_whitelist);

    for &(rel, reason) in BLACKLIST_FILES {
        if rel.eq_ignore_ascii_case("sampvoice.asi") && allow_sampvoice_03dl {
            continue;
        }
        // dinput8.dll hanya dikarantina bila vorbisFile.dll + vorbisHooked.dll sudah ada
        if rel.eq_ignore_ascii_case("dinput8.dll") {
            if !(dir.join("vorbisFile.dll").is_file() && dir.join("vorbisHooked.dll").is_file()) {
                continue;
            }
        }
        let full = dir.join(rel.replace('\\', std::path::MAIN_SEPARATOR_STR));
        if full.is_file() {
            items.push(QuarantineItem {
                relative_path: rel.to_string(),
                kind: "file".to_string(),
                reason: reason.to_string(),
                timestamp: ts.clone(),
            });
        }
    }

    for &(rel, reason) in BLACKLIST_DIRS {
        let full = dir.join(rel);
        if full.is_dir() {
            items.push(QuarantineItem {
                relative_path: rel.to_string(),
                kind: "directory".to_string(),
                reason: reason.to_string(),
                timestamp: ts.clone(),
            });
        }
    }

    items
}

fn move_entry(src: &Path, dst: &Path) -> Result<(), String> {
    if let Some(parent) = dst.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Gagal membuat folder backup {:?}: {e}", parent))?;
    }
    if dst.exists() {
        if dst.is_dir() {
            let _ = fs::remove_dir_all(dst);
        } else {
            let _ = fs::remove_file(dst);
        }
    }
    fs::rename(src, dst).map_err(|e| format!("Gagal memindahkan {:?} ke {:?}: {e}", src, dst))
}

pub fn scan_modpack(dir: &Path) -> ModpackScanReport {
    let (has_enb, has_reshade, has_local_d3d9) = detect_graphics_mods(dir);
    let conflicts = find_conflicts(dir);
    let reshade_needs_sanitize = reshade_needs_cache_fix(dir).is_some();
    let has_backup = dir.join("_kirp_backup").join("manifest.json").is_file();

    ModpackScanReport {
        has_enb,
        has_reshade,
        has_local_d3d9,
        conflicts,
        reshade_needs_sanitize,
        has_backup,
    }
}

pub fn apply_modpack_compatibility(dir: &Path) -> Result<ModpackApplyReport, String> {
    if !dir.is_dir() {
        return Err("Folder GTA tidak ditemukan.".to_string());
    }

    let (has_enb, has_reshade, _) = detect_graphics_mods(dir);
    let conflicts = find_conflicts(dir);
    let broken_cache = reshade_needs_cache_fix(dir);

    if conflicts.is_empty() && broken_cache.is_none() {
        return Ok(ModpackApplyReport {
            quarantined: Vec::new(),
            sanitized_configs: Vec::new(),
            enb_preserved: has_enb,
            reshade_preserved: has_reshade,
        });
    }

    let backup_root = dir.join("_kirp_backup");
    let backup_mods = backup_root.join("disabled_mods");
    let backup_configs = backup_root.join("original_configs");
    let manifest_path = backup_root.join("manifest.json");

    let mut manifest: BackupManifestV2 = if manifest_path.is_file() {
        fs::read_to_string(&manifest_path)
            .ok()
            .and_then(|s| serde_json::from_str(&s).ok())
            .unwrap_or_default()
    } else {
        BackupManifestV2::default()
    };

    manifest.schema_version = 2;
    manifest.updated_at = now_epoch_string();
    manifest.gta_dir = dir.to_string_lossy().to_string();

    let mut newly_quarantined = Vec::new();
    for item in conflicts {
        let rel_path = PathBuf::from(item.relative_path.replace('\\', std::path::MAIN_SEPARATOR_STR));
        let src = dir.join(&rel_path);
        let dst = backup_mods.join(&rel_path);
        if src.exists() {
            move_entry(&src, &dst)?;
            if !manifest
                .quarantined_items
                .iter()
                .any(|q| q.relative_path.eq_ignore_ascii_case(&item.relative_path))
            {
                manifest.quarantined_items.push(item.clone());
            }
            newly_quarantined.push(item);
        }
    }

    let mut newly_sanitized = Vec::new();
    if let Some(old_val) = broken_cache {
        let ini_path = dir.join("ReShade.ini");
        let bak_ini = backup_configs.join("ReShade.ini");
        if !bak_ini.is_file() {
            fs::create_dir_all(&backup_configs)
                .map_err(|e| format!("Gagal membuat folder backup konfigurasi: {e}"))?;
            fs::copy(&ini_path, &bak_ini)
                .map_err(|e| format!("Gagal mem-backup ReShade.ini: {e}"))?;
        }
        let raw = fs::read_to_string(&ini_path)
            .map_err(|e| format!("Gagal membaca ReShade.ini: {e}"))?;
        let replaced: Vec<String> = raw
            .lines()
            .map(|line| {
                if line.starts_with("IntermediateCachePath=") {
                    "IntermediateCachePath=%TEMP%\\ReShade".to_string()
                } else {
                    line.to_string()
                }
            })
            .collect();
        fs::write(&ini_path, replaced.join("\r\n"))
            .map_err(|e| format!("Gagal menulis ReShade.ini: {e}"))?;

        let cfg_change = ConfigChange {
            relative_path: "ReShade.ini".to_string(),
            change: format!("IntermediateCachePath: {} -> %TEMP%\\ReShade", old_val),
            timestamp: now_epoch_string(),
        };
        if !manifest
            .modified_configs
            .iter()
            .any(|c| c.relative_path.eq_ignore_ascii_case("ReShade.ini"))
        {
            manifest.modified_configs.push(cfg_change.clone());
        }
        newly_sanitized.push(cfg_change);
    }

    fs::create_dir_all(&backup_root)
        .map_err(|e| format!("Gagal membuat folder _kirp_backup: {e}"))?;
    let json = serde_json::to_string_pretty(&manifest)
        .map_err(|e| format!("Gagal serialisasi manifest backup: {e}"))?;
    fs::write(&manifest_path, json)
        .map_err(|e| format!("Gagal menulis _kirp_backup/manifest.json: {e}"))?;

    Ok(ModpackApplyReport {
        quarantined: newly_quarantined,
        sanitized_configs: newly_sanitized,
        enb_preserved: has_enb,
        reshade_preserved: has_reshade,
    })
}

pub fn restore_modpack_backup(dir: &Path) -> Result<ModpackRestoreReport, String> {
    let backup_root = dir.join("_kirp_backup");
    let manifest_path = backup_root.join("manifest.json");
    if !manifest_path.is_file() {
        return Err("Tidak ada backup modpack (_kirp_backup/manifest.json) yang ditemukan.".to_string());
    }

    let raw = fs::read_to_string(&manifest_path)
        .map_err(|e| format!("Gagal membaca manifest backup: {e}"))?;
    let manifest: BackupManifestV2 =
        serde_json::from_str(&raw).map_err(|e| format!("Format manifest backup tidak valid: {e}"))?;

    let backup_mods = backup_root.join("disabled_mods");
    let backup_configs = backup_root.join("original_configs");
    let mut restored_count = 0usize;

    for cfg in &manifest.modified_configs {
        let rel = PathBuf::from(cfg.relative_path.replace('\\', std::path::MAIN_SEPARATOR_STR));
        let src = backup_configs.join(&rel);
        let dst = dir.join(&rel);
        if src.exists() {
            move_entry(&src, &dst)?;
            restored_count += 1;
        }
    }

    for item in &manifest.quarantined_items {
        let rel = PathBuf::from(item.relative_path.replace('\\', std::path::MAIN_SEPARATOR_STR));
        let src = backup_mods.join(&rel);
        let dst = dir.join(&rel);
        if src.exists() {
            move_entry(&src, &dst)?;
            restored_count += 1;
        }
    }

    let _ = fs::remove_dir_all(&backup_root);

    Ok(ModpackRestoreReport { restored_count })
}

pub fn ensure_clean_before_launch(dir: &Path) -> Result<ModpackApplyReport, String> {
    apply_modpack_compatibility(dir)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn preserves_enb_reshade_quarantines_037_sanitizes_ini_and_restores() {
        let tmp = std::env::temp_dir().join(format!(
            "kirp_modpack_guard_test_{}",
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(tmp.join("SAMPFUNCS")).unwrap();
        fs::create_dir_all(tmp.join("cleo")).unwrap();

        // ENB + ReShade (must be preserved 100%)
        fs::write(tmp.join("d3d9.dll"), b"ENB_D3D9").unwrap();
        fs::write(tmp.join("enblocal.ini"), b"[GLOBAL]").unwrap();
        fs::write(
            tmp.join("ReShade.ini"),
            "[GENERAL]\r\nIntermediateCachePath=C:\\Users\\NonExistentAuthorXYZ\\AppData\\Local\\Temp\r\n",
        )
        .unwrap();

        // Category C conflicts (must be quarantined)
        fs::write(tmp.join("SAMPFUNCS.asi"), b"SF037").unwrap();
        fs::write(tmp.join("SAMPFUNCS").join("test.sf"), b"SFPLUGIN").unwrap();
        fs::write(tmp.join("anticrasher037.asi"), b"AC037").unwrap();
        fs::write(tmp.join("cleo").join("anticrasher037.cs"), b"CS037").unwrap();
        fs::write(tmp.join("cleo").join("C_HUD.cs"), b"CHUD").unwrap();
        fs::write(tmp.join("cleo").join("damageinformer.cs"), b"DMG").unwrap();
        fs::write(tmp.join("cleo").join("Health by SampHack.cs"), b"HP").unwrap();
        fs::write(tmp.join("cleo").join("Render.cs"), b"RND").unwrap();
        fs::write(tmp.join("cleo").join("samp++.cs"), b"SPP").unwrap();

        let scan = scan_modpack(&tmp);
        assert!(scan.has_enb);
        assert!(scan.has_reshade);
        assert!(scan.has_local_d3d9);
        assert!(scan.reshade_needs_sanitize);
        assert_eq!(scan.conflicts.len(), 9);

        let applied = apply_modpack_compatibility(&tmp).expect("apply ok");
        assert!(applied.enb_preserved);
        assert!(applied.reshade_preserved);
        assert_eq!(applied.quarantined.len(), 9);
        assert_eq!(applied.sanitized_configs.len(), 1);

        // ENB & ReShade intact
        assert!(tmp.join("d3d9.dll").is_file());
        assert!(tmp.join("enblocal.ini").is_file());
        let fixed_ini = fs::read_to_string(tmp.join("ReShade.ini")).unwrap();
        assert!(fixed_ini.contains("IntermediateCachePath=%TEMP%\\ReShade"));

        // Conflicts moved out
        assert!(!tmp.join("SAMPFUNCS.asi").exists());
        assert!(!tmp.join("SAMPFUNCS").exists());
        assert!(!tmp.join("cleo").join("C_HUD.cs").exists());
        assert!(!tmp.join("cleo").join("samp++.cs").exists());
        assert!(tmp.join("_kirp_backup").join("disabled_mods").join("SAMPFUNCS.asi").is_file());
        assert!(tmp.join("_kirp_backup").join("disabled_mods").join("cleo").join("samp++.cs").is_file());

        // Restore brings everything back
        let restored = restore_modpack_backup(&tmp).expect("restore ok");
        assert_eq!(restored.restored_count, 10);
        assert!(tmp.join("SAMPFUNCS.asi").is_file());
        assert!(tmp.join("SAMPFUNCS").join("test.sf").is_file());
        assert!(tmp.join("cleo").join("C_HUD.cs").is_file());
        assert!(tmp.join("cleo").join("samp++.cs").is_file());
        let restored_ini = fs::read_to_string(tmp.join("ReShade.ini")).unwrap();
        assert!(restored_ini.contains("NonExistentAuthorXYZ"));
        assert!(!tmp.join("_kirp_backup").exists());

        let _ = fs::remove_dir_all(&tmp);
    }

    #[test]
    fn sampvoice_03dl_whitelist_preserves_verified_and_quarantines_037() {
        let tmp = std::env::temp_dir().join(format!(
            "kirp_sv03dl_whitelist_test_{}",
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap()
                .as_nanos()
        ));
        fs::create_dir_all(&tmp).unwrap();

        let sv_bytes = b"SAMPVOICE_03DL_VERIFIED_MOCK";
        fs::write(tmp.join("sampvoice.asi"), sv_bytes).unwrap();
        let sv_hash = sha256_uppercase_hex(&tmp.join("sampvoice.asi")).unwrap();

        assert!(install_voice(&tmp).is_err());
        assert_eq!(fs::read(tmp.join("sampvoice.asi")).unwrap(), sv_bytes);
        fs::remove_file(tmp.join("sampvoice.asi")).unwrap();
        install_voice(&tmp).unwrap();
        install_voice(&tmp).unwrap();
        assert!(!find_conflicts(&tmp).iter().any(|i| i.relative_path == "sampvoice.asi"));
        fs::write(tmp.join("sampvoice.asi"), sv_bytes).unwrap();
        assert!(is_whitelisted_sampvoice_03dl(&tmp, &[sv_hash.as_str()]));
        let c2 = find_conflicts_with_whitelist(&tmp, &[sv_hash.as_str()]);
        assert!(!c2.iter().any(|i| i.relative_path.eq_ignore_ascii_case("sampvoice.asi")));

        // 3. Hash 0.3.7-R1 / tidak cocok -> tetap dikarantina
        let c3 = find_conflicts_with_whitelist(&tmp, &["AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"]);
        assert!(c3.iter().any(|i| i.relative_path.eq_ignore_ascii_case("sampvoice.asi")));

        let _ = fs::remove_dir_all(&tmp);
    }
}
