# Spesifikasi Manifest & Keamanan Auto-Update (`manifest.json`)

## 1. Prinsip Keamanan & Hak Cipta
1. **Dilarang Mendistribusikan Aset Rockstar Games:** Manifest **tidak boleh** menyertakan `gta_sa.exe`, `models/`, `audio/`, `data/`, `anim/`, `movies/`, `text/`, atau file bawaan GTA:SA lainnya. Pemain wajib memiliki instalasi GTA:SA PC 1.0 US legal sendiri.
2. **Whitelist Ketat (Runtime Klien Saja):** Karena kita memilih **Opsi A (native `omp-cef v1.4.1`)**, manifest launcher **hanya** mendistribusikan file runtime klien milik proyek:
   - `dinput8.dll` (Ultimate ASI Loader x86)
   - `cef.asi` (`omp-cef v1.4.1`)
   - File di dalam direktori `cef/` (`cef/client.dll`, `cef/renderer.exe`, `cef/libcef.dll`, `cef/locales/...`, `cef/resources/...`, dll.)
   - File konfigurasi klien non-rahasia di `cef/` (jika ada)
   - *Aset UI HTML/CSS/JS tidak masuk manifest launcher; aset UI dibangun ke `server/scriptfiles/cef/rp_ui/` dan disinkronkan/dienkripsi otomatis oleh komponen `omp-cef` melalui `http://cef/rp_ui/...`.*
3. **Anti Path-Traversal:** Setiap `path` dalam manifest wajib:
   - Berupa path relatif menggunakan separator `/` (tanpa awalan `/` atau `\`)
   - Tidak mengandung segmen `..`, `.`, karakter `:`, `*`, `?`, `"`, `<`, `>`, `|`, atau kontrol ASCII
   - Tidak menggunakan nama perangkat DOS terlarang (`CON`, `PRN`, `AUX`, `NUL`, `COM1..9`, `LPT1..9`)
   - Berakhir di dalam direktori GTA:SA target yang tervalidasi.
4. **Verifikasi SHA-256 Sebelum Timpa (Staging):**
   - Setiap file diunduh ke folder sementara `.launcher_staging/` terlebih dahulu.
   - Hash SHA-256 (lowercase hex, 64 karakter) dihitung ulang atas file di staging.
   - Jika hash tidak persis sama dengan nilai `sha256` di manifest, file staging dihapus, error ditampilkan, file lama tidak ditimpa, dan tombol **Play** diblokir.

## 2. Format `manifest.json`

```json
{
  "schema_version": 1,
  "version": "1.0.0",
  "client_target": "0.3.DL-R1",
  "generated_at": "2026-11-24T15:00:00Z",
  "files": [
    {
      "path": "dinput8.dll",
      "url": "http://127.0.0.1:8080/files/dinput8.dll",
      "size": 1100721,
      "sha256": "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    },
    {
      "path": "cef.asi",
      "url": "http://127.0.0.1:8080/files/cef.asi",
      "size": 104960,
      "sha256": "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789"
    }
  ]
}
```

### Validasi Field
- `schema_version`: wajib `1`.
- `version`: string semver tidak kosong.
- `client_target`: versi klien SA-MP target (default: `"0.3.DL-R1"`).
- `files`: array objek unik per `path` (case-insensitive pada Windows), tiap objek wajib memiliki `path`, `url` (`http://` atau `https://`), `size` (> 0), dan `sha256` (64 karakter hex).
