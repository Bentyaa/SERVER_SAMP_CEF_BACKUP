# PROJECT_STATUS.md — Laporan Audit Progres Proyek

**Workspace:** `d:\SERVER_SAMP_CEF`  
**Tanggal Audit Terakhir:** 2026-11-25 (diperbarui pasca verifikasi runtime M1 + setup database di branch `verify-m1`)  
**Aturan Status:** Hanya item yang terbukti melalui eksekusi/log nyata yang dinaikkan statusnya; seluruh uji in-game M1 tetap ditandai **"Menunggu verifikasi manual"**.

---

### Ringkasan Eksekutif

- **Tujuan Proyek:** Membangun ekosistem monorepo server GTA San Andreas Multiplayer **Roleplay berbahasa Indonesia** (`Nusantara Roleplay Dev`, placeholder) berbasis **`open.mp v1.6.7.3218`** (target klien **SA-MP `0.3.DL-R1`**), antarmuka modern **`omp-cef v1.4.1`** (Vanilla HTML/CSS/ES Modules, 0 paket `npm`), database **MariaDB 10.4 / MySQL** (`samp-bcrypt` + MySQL R41-4), serta **Desktop Launcher Windows Tauri v2** dengan auto-updater runtime CEF berverifikasi SHA-256.
- **Fase Saat Ini:** **Prototipe Lanjut / Pra-MVP** *(baseline Git `baseline-pre-m2` terbentuk, koneksi runtime `omp-server.exe` ↔ MariaDB `samp_cef_rp` via `sampuser` dan repacking `rp_ui.pak` sudah terbukti bersih di `server/log.txt`; uji in-game M1 menunggu verifikasi manual pemilik, dan modul gameplay M2–M4 belum dimulai)*.
- **Estimasi Progres Keseluruhan:** **~60%** terhadap target ruang lingkup yang disetujui (**Tahap 1–5 + Fase M1–M4**; M5–M7 ditunda).  
  *(Catatan: terhadap **MVP Fondasi Tahap 1–5 + M1 saja**, progres berada di **~84%**; tersisa uji in-game M1, rebuild + tes manual launcher, dan pembersihan bloat aset UI).*

**Dasar Perhitungan Progres (Berbobot):**
| Area | Bobot | Capaian | Kontribusi | Alasan Perhitungan |
| :--- | :-: | :-: | :-: | :--- |
| 1. Fondasi Server `open.mp`, Plugin & Build | 15% | 100% | 15,0% | 11 arsip resmi terverifikasi SHA-256, `main.amx` compile 0 error, startup + 25 components + 4 plugins + join `0.3.DL-R1` terbukti di `server/log.txt`. |
| 2. Integrasi CEF & UI Inti (Loading, Login, HUD, Inv, Credits) | 15% | 85% | 12,8% | Browser `1000–1004` terbukti `Successfully created` di `server/log.txt`, `rp_ui.pak` (40 file, 3,72 MB, AES-256) terkemas bersih; dikurangi karena bloat aset di `ui/src/`, deskripsi item `inventory.js` belum sinkron M1, dan `hud:saveSettings` belum persisten ke DB. |
| 3. Launcher Tauri v2 + Manifest Auto-Updater SHA-256 | 15% | 70% | 10,5% | Seluruh command Rust + frontend + manifest-tools ada & 6 unit test lulus; belum dites manual GUI/launch Metode A, `.exe` debug usang (`0.3.7-R3-1`), belum build release, `news_url` selalu kosong. |
| 4. Database & Fase M1 (Auth, Multi-Char, Needs, Chat RP, Admin) | 20% | 85% | 17,0% | MariaDB pulih, `sampuser` (sandi 32 karakter, hak minimal + `CREATE TEMPORARY TABLES, LOCK TABLES` untuk `mysqldump`) & `db.ini` terverifikasi, migrasi `001`+`002` (6 tabel, 5 FK) terverifikasi, `omp-server.exe` terbukti terhubung ke MySQL tanpa error query/plugin; **uji in-game M1 menunggu verifikasi manual** (`docs/manual-test-m1.md`). |
| 5. Gameplay Roadmap Disetujui (Fase M2–M4) | 25% | 0% | 0,0% | Ekonomi ATM/Bank/Payday (M2), Kendaraan/SPBU/Showroom (M3), dan 3–4 Pekerjaan Awal (M4) belum dimulai. |
| 6. Kesiapan Engineering (Git, README, CI/CD, Test, Hardening) | 10% | 45% | 4,5% | Repositori Git sudah diinisialisasi (`main` + tag `baseline-pre-m2` + branch `verify-m1`, `.gitignore` + `.gitattributes` aktif & terverifikasi bebas secret), dokumentasi kuat; belum ada `README.md` root, belum ada CI/CD, cakupan test masih 8 unit test. |
| **Total** | **100%** | — | **59,8% (~60%)** | — |

---

### Arsitektur, Struktur & Riwayat Pengerjaan

- **Tech Stack:**
  - **Server (`server/`):** `open.mp v1.6.7.3218` (win-x86), `pawncc v3.10.11`, `omp-stdlib`, komponen `Cef.dll v1.4.1`, `pawncmd.dll 3.4.0-omp`, `sscanf.dll v2.13.8`, serta legacy plugins `crashdetect v4.22`, `mysql R41-4`, `samp_bcrypt 0.4.1`, `streamer v2.9.6`.
  - **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi `npm`), dibangun oleh `ui/scripts/build.mjs` ke `ui/dist/` & `server/scriptfiles/cef/rp_ui/` (dikemas AES-256 menjadi `rp_ui.pak` via UDP `7779` dan disajikan lewat `http://cef/rp_ui/...`).
  - **Launcher (`launcher/`):** Tauri v2 (Rust 2021, 9 direct crates terkunci di `Cargo.lock`) + Vanilla HTML/CSS/JS (`withGlobalTauri: true`, 0 paket `npm`), metode peluncuran **Metode A** (`HKCU\Software\SAMP` + `samp.exe <ip>:<port>`).
  - **Database:** MariaDB `10.4.32` (XAMPP lokal, `bind_address = 127.0.0.1`, port `3306`, DB `samp_cef_rp`, `InnoDB`, `utf8mb4_unicode_ci`).
    - **Keamanan Akun DB (Terverifikasi 2026-11-25):**
      - Akun `root` sudah bersandi dan dikelola langsung oleh pemilik (tidak pernah disimpan/diakses oleh server atau proyek).
      - Server hanya menggunakan akun khusus **`sampuser`** (`localhost` & `127.0.0.1`, sandi acak 32 karakter yang tersimpan hanya di `server/scriptfiles/db.ini` yang ter-ignore Git).
      - **Hak akses `sampuser` pada `samp_cef_rp.*`:** `SELECT, INSERT, UPDATE, DELETE, CREATE TEMPORARY TABLES, LOCK TABLES`.
        - *Alasan hak tambahan:* `LOCK TABLES` (bersama `CREATE TEMPORARY TABLES`) dipertahankan atas persetujuan pemilik agar prosedur backup mingguan `mysqldump --single-transaction` dapat dijalankan memakai `sampuser` tanpa memakai akun `root`.
        - *Bukti penolakan DDL:* Uji `CREATE TABLE` dan `DROP TABLE` oleh `sampuser` terverifikasi **ditolak** (`ERROR 1142 (42000)`).
- **Riwayat Git:** Repositori Git aktif pada branch `verify-m1` (bercabang dari `main`, commit baseline `5f83663` dengan annotated tag `baseline-pre-m2`, 297 file ter-track, 0 file kredensial/binary ter-track).

---

### Tabel Status Fitur

| Fitur/Modul | Status | Bukti (file/fungsi/log) | Catatan |
| :--- | :-: | :--- | :--- |
| Repositori Git & Pengamanan Kredensial | ✅ Selesai | `.gitignore`, `.gitattributes`, commit `5f83663`, tag `baseline-pre-m2`, branch `verify-m1` | `db.ini`, `config.json`, `.env`, `server/log.txt`, binary & `vendor/*` terverifikasi ter-ignore (`git check-ignore`); pindai secret bersih. |
| Server Dasar `open.mp` + Komponen & Plugin | ✅ Selesai | `server/gamemodes/main.pwn`, `server/scripts/build.ps1`, `server/gamemodes/main.amx`, `server/log.txt` (`2026-11-25 22:30:36`) | 25 components + 4 plugins termuat tanpa warning/error (`errors.log` & `warnings.log` = 0 B); join klien `0.3.DL-R1` terverifikasi. |
| Bridge CEF (`omp-cef v1.4.1`) & Resource Packing | ✅ Selesai | `server/src/cef/cef_bridge.inc`, `ui/src/bridge/cef-bridge.js`, `ui/tests/bridge.test.mjs`, `server/log.txt` (`22:30:36`) | 2/2 unit test lulus; `rp_ui.pak` terkemas ulang (40 file, 3,72 MB, AES-256, 0 error); browser `1000–1004` terbukti `Successfully created`. |
| Loading Screen & Credits UI | ✅ Selesai | `ui/src/pages/loading/loading.js`, `ui/src/pages/credits/credits.js`, `cef_bridge.inc` (`CefBridge_OpenLoading`, `CMD:credits`) | Terverifikasi terbuka di `server/log.txt` (`browserid=1000`, `1004`); catatan: ada `background_asfi.png` (2,7 MB) tak terpakai di `ui/src/`. |
| MariaDB, Akun `sampuser`, Skema DB (`001`+`002`) & Koneksi Server | ✅ Selesai | `server/sql/001_init.sql`, `server/sql/002_m1_core_rp.sql`, `server/src/core/database.inc` (`Db_Init`), `server/log.txt` (`22:30:36`) | 6 tabel + 5 FK terverifikasi via `sampuser`; `CREATE`/`DROP` ditolak (`ERROR 1142`); `server/log.txt` membuktikan `[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).` dengan 0 query error. |
| Autentikasi MySQL + `samp-bcrypt` & Cek Ban | 🟡 Sebagian | `server/src/auth/auth_system.inc` (`OnCefAuthRegister`, `OnCefAuthLogin`, `OnAuthBanChecked`), `server/src/core/database.inc` | Koneksi DB runtime dari server terbukti sukses, `tescef123` dihapus (`dev_offline_auth=0`). **Uji in-game (daftar, login salah/benar, cek ban): menunggu verifikasi manual** (`docs/manual-test-m1.md`). |
| Multi-Karakter & UI Character Select/Create (M1) | 🟡 Sebagian | `server/src/character/char_system.inc` (`OnCefCharUiReady`, `OnCefCharCreate`, `OnCefCharSelect`, `CMD:gantikarakter`), `ui/src/pages/charselect/charselect.js` | Event `char:*` terdaftar & gamemode M1 termuat bersih di `omp-server.exe`. **Uji in-game (`browserid=1005`): menunggu verifikasi manual** (`docs/manual-test-m1.md`). |
| Custom HUD (`ASYRAFI HUD`) + Needs/Stress & Knockdown | 🟡 Sebagian | `server/src/hud/hud_system.inc`, `server/src/player/needs_system.inc` (`Needs_ProcessPlayerMinute`, `Needs_SetKnockdown`, `CMD:bangun`), `ui/src/pages/hud/hud.js` | Timer `OnNeedsTick` & modul termuat di `main.amx`; HUD pra-M1 (`1002`) lulus in-game. **Uji in-game decay needs, ring stress, knockdown & `/bangun`: menunggu verifikasi manual** (`docs/manual-test-m1.md`). |
| Inventory CEF Server-Authoritative | ⚠️ Bermasalah *(ringan/debt)* | `server/src/inventory/inventory_system.inc` (`Inv_AddItem`, `OnCefInvUse`, `CMD:tas`, `CMD:beriitem`), `ui/src/pages/inventory/inventory.js` | Berfungsi di pra-M1 (`1003`) & efek hunger/thirst aktif di Pawn, namun: (1) deskripsi item di `inventory.js:10-11` tidak sinkron dengan efek M1; (2) 194 dari 198 ikon PNG di `ui/src/pages/inventory/images/` tidak terpakai; (3) katalog item masih hardcoded di `Inv_InitCatalogDefaults()`; (4) **persistensi DB in-game menunggu verifikasi manual**. |
| Chat RP & Perintah Admin + Audit Log (M1) | 🟡 Sebagian | `server/src/commands/rp_chat.inc`, `server/src/commands/admin_cmds.inc`, `database.inc` (`Db_AuditLog`) | Termuat bersih di `main.amx` tanpa warning plugin `Pawn.CMD`/`sscanf`. **Uji in-game chat RP, perintah admin & penolakan non-admin: menunggu verifikasi manual** (`docs/manual-test-m1.md`). |
| Desktop Launcher Tauri v2 (UI, Deteksi GTA, Query, Launch) | 🟡 Sebagian | `launcher/src-tauri/src/{main,config,gta,query,news}.rs`, `launcher/frontend/{index.html,main.js}`, `launcher/scripts/build.ps1` | Teks diperbarui ke `0.3.DL-R1`, unit test Rust lulus. **Menunggu verifikasi manual** GUI & launch Metode A; binary `.exe` debug usang (`2026-11-24`), belum build release, `news_url` di `main.js:68` selalu `""`. |
| Manifest Tools & Auto-Updater SHA-256 | 🟡 Sebagian | `launcher/manifest-tools/generate-manifest.mjs`, `launcher/src-tauri/src/updater.rs` | 4 unit/integration test lulus. **Menunggu verifikasi manual** end-to-end dengan HTTP server & paket klien `omp-cef v1.4.1` nyata. |
| Fase M2 — Ekonomi (ATM/Bank CEF, Payday, Drop & Storage Terpadu) | 🔴 Belum dikerjakan | — | Belum dimulai (menunggu uji manual M1 lulus). |
| Fase M3 — Kendaraan, SPBU, Showroom & Bagasi | 🔴 Belum dikerjakan | — | Belum dimulai. |
| Fase M4 — 3–4 Pekerjaan Awal & Disnaker CEF | 🔴 Belum dikerjakan | — | Belum dimulai. |
| Fase M5–M7 — Properti Dinamis, Fraksi, Smartphone CEF | 🔴 Belum dikerjakan | — *(eksplisit ditunda)* | Ditunda sesuai keputusan pemilik proyek. |

---

### Yang Sudah Selesai
- **Version Control & Keamanan Repo:** `git init` (`main`), commit baseline `5f83663` + tag `baseline-pre-m2`, branch `verify-m1`, `.gitignore` + `.gitattributes`, dan pindai secret 0 kebocoran.
- **Database MariaDB + `sampuser` + Koneksi Server Runtime:** MariaDB `10.4.32` pulih bersih (`bind_address = 127.0.0.1`), akun `root` bersandi, akun `sampuser` (32 karakter, hak minimal DML + `CREATE TEMPORARY TABLES, LOCK TABLES` pada `samp_cef_rp.*`, DDL `CREATE`/`DROP` terbukti ditolak), `001_init.sql` + `002_m1_core_rp.sql` terverifikasi (6 tabel, 5 FK), dan startup `omp-server.exe` terbukti menghasilkan `[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).`, `[CORE] OnGameModeInit selesai (Fase M1 aktif).`, serta `rp_ui.pak` terkemas ulang (40 file, 3,72 MB) dengan **0 error query & 0 warning plugin**.
- **Infrastruktur Server & Bridge CEF:** 11 dependensi terkunci tercatat di `vendor/README.md`, `main.amx` compile 0 error 0 warning, dan checklist uji manual M1 tersedia di `docs/manual-test-m1.md`.

---

### Yang Sedang Dikerjakan / Belum Lengkap
- **Uji In-Game Manual Fase M1 (`docs/manual-test-m1.md`):** Menunggu verifikasi manual pemilik pada SA-MP `0.3.DL-R1` untuk registrasi/login bcrypt, `charselect`, decay `needs` & knockdown, perintah admin & penolakan non-admin, serta persistensi reconnect.
- **Verifikasi Manual & Build Release Launcher:** Rebuild binary launcher (`0.3.DL-R1`), sambungkan `news_url` di `launcher/frontend/main.js`, serta uji manual GUI + launch Metode A + auto-updater lokal.
- **Pembersihan & Sinkronisasi UI CEF:** Hapus 194 ikon inventory tak terpakai + `background_asfi.png`, sinkronkan teks efek item di `inventory.js`, lalu build ulang `ui/scripts/build.mjs`.
- **Konfirmasi Final Daftar File Althaf (`vendor/old_gamemode/`):** Nomor pasti yang diizinkan diadaptasi untuk Fase M2+ belum dikunci di `vendor/README.md`.

---

### Yang Belum Dikerjakan
- **Fase M2:** ATM/Bank CEF, transfer, Payday, drop/pickup item (`streamer`), dan storage terpadu (`storages`/`storage_items`).
- **Fase M3:** Kepemilikan kendaraan (`vehicles`), parkir/kunci/mesin, bensin/SPBU, Showroom CEF, dan bagasi.
- **Fase M4:** 3–4 pekerjaan awal + Disnaker CEF & cooldown kerja.
- **Fase M5–M7 (Ditunda):** Properti dinamis, Fraksi, Smartphone CEF, Geng/Families.
- **Engineering & Deploy:** `README.md` root, CI/CD, perluasan automated test, dan bundling release launcher.

---

### Penanda Pekerjaan Tertunda & Kesiapan Teknis

- **Bukti Log Startup M1 (`server/log.txt`, `2026-11-25 22:30:36`):**
  - `Loaded 25 component(s)` (`Cef Component 1.4.1.0`, `Pawn.CMD 0.3.4.0`, `sscanf 2.13.8.0`) + 4 plugins (`CrashDetect 4.22`, `mysql R41-4`, `SampBcrypt 0.4.1`, `Streamer 2.9.6`).
  - `[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).`
  - `[CEF] [ResourceManager] Resource 'rp_ui' successfully packed to 'scriptfiles/cef/rp_ui.pak' (40 files, 3.71 MB source, 3.72 MB pak, ... total=55 ms).`
  - `[CEF] Resource 'rp_ui' dan event bridge terdaftar.`
  - `[CORE] OnGameModeInit selesai (Fase M1 aktif).`
  - `server/logs/errors.log` (0 B), `server/logs/warnings.log` (0 B).
- **Penanda Kode Tertunda:** Placeholder `"Nusantara Roleplay Dev"` / `"127.0.0.1:7777"`, `console.log` mock di `ui/src/pages/hud/hud.js:864`, `#pragma unused settingsJson` di `hud_system.inc:109`, `newsUrl: ""` di `launcher/frontend/main.js:32,68`.
- **Cakupan Test:** 8 tes otomatis (`ui/tests/bridge.test.mjs`: 2; `launcher/manifest-tools/manifest-tools.test.mjs`: 2; `launcher/src-tauri` `cargo test`: 4).

---

### Masalah, Risiko, dan Technical Debt (Urut Tingkat Keparahan)

1. **[Tinggi] Uji In-Game Fase M1 Belum Diverifikasi Manual:** Koneksi DB & loading modul di server sudah terbukti, tetapi interaksi nyata di klien SA-MP `0.3.DL-R1` (bcrypt register/login, `charselect` `browserid=1005`, decay needs, knockdown, perintah admin, penolakan non-admin, dan persistensi reconnect) **masih menunggu verifikasi manual** (`docs/manual-test-m1.md`).
2. **[Tinggi] Bloat Aset UI di `ui/src/` (`8,77 MB`, 236 file):** `ui/src/pages/inventory/images/` memiliki 194 file PNG tak terpakai (`~2,7 MB`) dan `ui/src/pages/loading/img/background_asfi.png` (`2,70 MB`) tak terpakai. Jika `ui/scripts/build.mjs` dijalankan lagi sebelum dibersihkan, ukuran `rp_ui.pak` akan membengkak dari `3,72 MB` menjadi `~8,8 MB`.
3. **[Tinggi] Binary Launcher Usang & Belum Diuji Manual:** `launcher/src-tauri/target/debug/nusantara-rp-launcher.exe` (`2026-11-24`) masih memuat teks `0.3.7-R3-1`, belum build release (`bundle.active: false`), serta GUI/launch Metode A & auto-updater belum dites manual.
4. **[Sedang] Ketidaksinkronan Deskripsi Item UI vs Backend M1:** `ui/src/pages/inventory/inventory.js:10-11` masih menampilkan `+10 HP` / `+25 HP` alih-alih efek M1 (`+5 HP/+35 Haus` dan `+10 HP/+40 Lapar`).
5. **[Sedang] Fitur `news_url` Launcher Tidak Terhubung ke UI:** `launcher/frontend/main.js:32,68` selalu mengirim `newsUrl: ""`.
6. **[Sedang] Katalog Item Duplikat & Hardcoded:** Katalog item didefinisikan ganda di SQL (`items`) dan Pawn (`Inv_InitCatalogDefaults`).
7. **[Sedang] Dokumen `PLAN.md` Tertinggal & Tidak Ada `README.md` Root:** `PLAN.md` belum mencerminkan Fase M1–M4 dan `002_m1_core_rp.sql`.
8. **[Rendah] Peringatan CrashDetect `Long callback execution` (log pra-M1) & Pengaturan HUD Lokal:** Perlu dipantau saat uji in-game M1; `OnCefHudSaveSettings` belum menyimpan ke DB; `hud.js:864` masih memiliki `console.log` mock; daftar nomor izin Althaf belum dikunci final.

---

### Rekomendasi Langkah Selanjutnya (Berurutan Prioritas)

| No | Tugas | Prioritas | Estimasi Usaha |
| :-: | :--- | :-: | :-: |
| 1 | Jalankan uji in-game manual Fase M1 memakai checklist `docs/manual-test-m1.md` di SA-MP `0.3.DL-R1`, verifikasi query SQL sebagai `sampuser`, lalu merge `verify-m1` ke `main` setelah lulus. | 1 (Tertinggi) | Kecil |
| 2 | Bersihkan aset UI tak terpakai (194 ikon PNG berlebih di `ui/src/pages/inventory/images/` dan `background_asfi.png` 2,7 MB di `ui/src/pages/loading/img/`), perbaiki deskripsi item di `inventory.js`, lalu build ulang `ui/scripts/build.mjs`. | 2 | Kecil |
| 3 | Rebuild launcher (`launcher/scripts/build.ps1`), hubungkan `news_url` di `launcher/frontend/main.js`, lalu jalankan tes manual GUI launcher (deteksi GTA:SA, UDP query, auto-update manifest lokal, dan launch Metode A `0.3.DL-R1`). | 3 | Sedang |
| 4 | Muat katalog tabel `items` secara dinamis dari MariaDB saat `OnGameModeInit` agar tidak duplikat antara SQL dan `Inv_InitCatalogDefaults()`. | 4 | Kecil |
| 5 | Tambah `README.md` di root proyek, sinkronkan `PLAN.md` dengan status M1–M4, dan kunci daftar nomor izin file Althaf di `vendor/README.md`. | 5 | Kecil |
| 6 | Perluas cakupan automated test (unit test JS untuk parser `charselect.js` & `inventory.js`, smoke test SQL) dan tambahkan workflow CI sederhana. | 6 | Sedang |
| 7 | Mulai **Fase M2 (Ekonomi & Storage Terpadu):** migrasi `003`, ATM/Bank CEF, transfer, Payday, drop/pickup item (`streamer`), dan `storages`/`storage_items`. | 7 | Sedang |
| 8 | Mulai **Fase M3 (Kendaraan & Mobilitas):** tabel `vehicles`, spawn/parkir/kunci/mesin, bensin/SPBU, Showroom CEF, dan bagasi terhubung ke `storage_items`. | 8 | Besar |
| 9 | Mulai **Fase M4 (Pekerjaan Awal):** 3–4 job inti + Disnaker CEF dan sistem cooldown kerja. | 9 | Besar |
| 10 | Siapkan build release launcher (`bundle.active: true`), ganti placeholder identitas server, dan audit keamanan/firewall sebelum beta publik. | 10 | Sedang |
