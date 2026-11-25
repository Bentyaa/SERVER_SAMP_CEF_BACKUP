# PROJECT_STATUS.md — Laporan Audit Progres Proyek

**Workspace:** `d:\SERVER_SAMP_CEF`  
**Tanggal Audit:** 2026-11-25  
**Mode Audit:** Read-Only (seluruh temuan berbasis bukti kode, konfigurasi, dan log aktual)

---

### Ringkasan Eksekutif

- **Tujuan Proyek:** Membangun ekosistem monorepo server GTA San Andreas Multiplayer **Roleplay berbahasa Indonesia** (`Nusantara Roleplay Dev`, placeholder) berbasis **`open.mp v1.6.7.3218`** (target klien **SA-MP `0.3.DL-R1`**), antarmuka modern **`omp-cef v1.4.1`** (Vanilla HTML/CSS/ES Modules, 0 paket `npm`), database **MariaDB 10.4 / MySQL** (`samp-bcrypt` + MySQL R41-4), serta **Desktop Launcher Windows Tauri v2** dengan auto-updater runtime CEF berverifikasi SHA-256.
- **Fase Saat Ini:** **Prototipe Lanjut / Pra-MVP** *(fondasi infrastruktur, CEF, launcher, database, dan kode Fase M1 sudah dibangun & terkompilasi, namun integrasi runtime M1+MySQL dan launcher GUI belum diverifikasi end-to-end; modul gameplay M2–M4 belum dimulai)*.
- **Estimasi Progres Keseluruhan:** **~56%** terhadap target ruang lingkup yang disetujui (**Tahap 1–5 + Fase M1–M4**; M5–M7 ditunda).  
  *(Catatan: terhadap **MVP Fondasi Tahap 1–5 + M1 saja**, progres berada di **~78%** karena tinggal verifikasi runtime DB/in-game, rebuild launcher, dan pembersihan aset).*

**Dasar Perhitungan Progres (Berbobot):**
| Area | Bobot | Capaian | Kontribusi | Alasan Perhitungan |
| :--- | :-: | :-: | :-: | :--- |
| 1. Fondasi Server `open.mp`, Plugin & Build | 15% | 100% | 15,0% | 11 arsip resmi terverifikasi SHA-256, `main.amx` compile 0 error, startup & join in-game `0.3.DL-R1` terbukti di `server/log.txt`. |
| 2. Integrasi CEF & UI Inti (Loading, Login, HUD, Inv, Credits) | 15% | 85% | 12,8% | Browser `1000–1004` terbukti `Successfully created` di `server/log.txt`; dikurangi karena bloat aset (`8,77 MB`), deskripsi item UI tidak sinkron M1, dan `hud:saveSettings` belum persisten ke DB. |
| 3. Launcher Tauri v2 + Manifest Auto-Updater SHA-256 | 15% | 70% | 10,5% | Seluruh command Rust + frontend + manifest-tools ada & 6 unit test lulus; belum dites manual GUI/launch Metode A, `.exe` debug usang (`0.3.7-R3-1`), belum build release, `news_url` selalu kosong. |
| 4. Database & Fase M1 (Auth, Multi-Char, Needs, Chat RP, Admin) | 20% | 75% | 15,0% | MariaDB pulih, migrasi `001` & `002` terverifikasi (6 tabel, 5 FK), seluruh modul Pawn M1 compile 0 error + UI `charselect` siap; **belum terverifikasi runtime** (menunggu user `sampuser`, isi `db.ini`, dan tes in-game M1). |
| 5. Gameplay Roadmap Disetujui (Fase M2–M4) | 25% | 0% | 0,0% | Ekonomi ATM/Bank/Payday (M2), Kendaraan/SPBU/Showroom (M3), dan 3–4 Pekerjaan Awal (M4) belum dimulai. |
| 6. Kesiapan Engineering (Git, README, CI/CD, Test, Hardening) | 10% | 25% | 2,5% | Dokumentasi teknis & `.gitignore` baik, tetapi repositori Git belum diinisialisasi, tanpa `README.md` root, tanpa CI/CD, dan hanya ada 8 unit test otomatis. |
| **Total** | **100%** | — | **55,8% (~56%)** | — |

---

### Arsitektur, Struktur & Riwayat Pengerjaan

- **Tech Stack:**
  - **Server (`server/`):** `open.mp v1.6.7.3218` (win-x86), `pawncc v3.10.11`, `omp-stdlib`, komponen `Cef.dll v1.4.1`, `pawncmd.dll 3.4.0-omp`, `sscanf.dll v2.13.8`, serta legacy plugins `crashdetect v4.22`, `mysql R41-4`, `samp_bcrypt 0.4.1`, `streamer v2.9.6`.
  - **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi `npm`), dibangun oleh `ui/scripts/build.mjs` ke `ui/dist/` & `server/scriptfiles/cef/rp_ui/` (dikemas AES-256 menjadi `rp_ui.pak` via UDP `7779` dan disajikan lewat `http://cef/rp_ui/...`).
  - **Launcher (`launcher/`):** Tauri v2 (Rust 2021, 9 direct crates terkunci di `Cargo.lock`) + Vanilla HTML/CSS/JS (`withGlobalTauri: true`, 0 paket `npm`), metode peluncuran **Metode A** (`HKCU\Software\SAMP` + `samp.exe <ip>:<port>`).
  - **Database:** MariaDB `10.4.32` (XAMPP lokal, `127.0.0.1:3306`, DB `samp_cef_rp`, `InnoDB`, `utf8mb4_unicode_ci`).
- **Alur Data Utama:**
  1. `Launcher (Tauri v2)` → validasi `gta_sa.exe`/`samp.exe`, sinkron runtime CEF via `manifest.json` + SHA-256 (`updater.rs`), query UDP `'i'` (`query.rs`), launch `samp.exe`.
  2. `Klien SA-MP 0.3.DL-R1 + omp-cef` ↔ `open.mp (UDP 7777 & 7779)` → `OnCefReady` membuka `Loading (1000)` → `Login (1001)` → verifikasi `samp-bcrypt` & cek `bans` → `CharSelect (1005)` → spawn karakter → `HUD (1002)`, `Inventory (1003)`, `Credits (1004)`.
  3. `Pawn Modules (server/src/*)` ↔ `MariaDB (samp_cef_rp)` melalui `mysql_tquery` asinkron (`database.inc`).
- **Riwayat Git:** **Belum terverifikasi / Tidak tersedia** — folder `.git` **belum diinisialisasi** di `d:\SERVER_SAMP_CEF`, sehingga tidak ada `git log`, branch, atau riwayat commit. Kronologi pengerjaan hanya dapat ditelusuri dari timestamp file, `PLAN.md`, `vendor/README.md`, `docs/manual-testing.md`, dan `server/log.txt` (aktivitas terbaru 2026-11-24 s.d. 2026-11-25: instalasi server → adaptasi UI CEF → implementasi M1 & hapus `tescef123` → pemulihan MariaDB & migrasi `001`/`002`).

---

### Tabel Status Fitur

| Fitur/Modul | Status | Bukti (file/fungsi) | Catatan |
| :--- | :-: | :--- | :--- |
| Server Dasar `open.mp` + Komponen & Plugin | ✅ Selesai | `server/gamemodes/main.pwn`, `server/scripts/build.ps1`, `server/gamemodes/main.amx`, `server/log.txt` | Terkompilasi 0 error 0 warning; startup & join `0.3.DL-R1` terverifikasi di `server/log.txt` (`2026-11-25 10:22–10:32`). |
| Bridge CEF (`omp-cef v1.4.1`) & Resource Packing | ✅ Selesai | `server/src/cef/cef_bridge.inc` (`CefBridge_Init`, `OnCefInitialize`, `OnCefReady`), `ui/src/bridge/cef-bridge.js`, `ui/tests/bridge.test.mjs` | 2/2 unit test lulus; browser `1000–1004` terbukti `Successfully created` di `server/log.txt`. `rp_ui.pak` belum di-pack ulang pasca build M1. |
| Loading Screen & Credits UI | ✅ Selesai | `ui/src/pages/loading/loading.js`, `ui/src/pages/credits/credits.js`, `cef_bridge.inc` (`CefBridge_OpenLoading`, `CMD:credits`) | Terverifikasi terbuka di `server/log.txt` (`browserid=1000`, `1004`); catatan: ada `background_asfi.png` (2,7 MB) tak terpakai. |
| Pemulihan MariaDB & Skema DB (`001` + `002`) | ✅ Selesai | `server/sql/001_init.sql`, `server/sql/002_m1_core_rp.sql`, `D:\backup\samp_cef_rp_pre_m1.sql` | 6 tabel, 31 kolom `characters`, 5 FK, dan 4 item terverifikasi via `mysql.exe`. **Belum terverifikasi:** akun `sampuser` & sandi `root` (C.2–C.3 dijalankan manual oleh pemilik). |
| Autentikasi MySQL + `samp-bcrypt` & Cek Ban | 🟡 Sebagian | `server/src/auth/auth_system.inc` (`OnCefAuthRegister`, `OnCefAuthLogin`, `OnAuthBanChecked`), `server/src/core/database.inc` (`Db_Init`, `Db_IsDevOfflineAuthEnabled`) | Kode lengkap, `tescef123` sudah dihapus (`dev_offline_auth=0` default mati), compile 0 error. **Belum terverifikasi runtime** karena `db.ini` belum diisi sandi `sampuser` & server belum dites pasca M1. |
| Multi-Karakter & UI Character Select/Create (M1) | 🟡 Sebagian | `server/src/character/char_system.inc` (`OnCefCharUiReady`, `OnCefCharCreate`, `OnCefCharSelect`, `CMD:gantikarakter`), `ui/src/pages/charselect/charselect.js` | Kode Pawn & Vanilla UI (maks 3 slot, validasi `Nama_Belakang`, Mock Mode) selesai & compile 0 error. **Belum terverifikasi in-game** (`browserid=1005` belum pernah diuji di `server/log.txt`). |
| Custom HUD (`ASYRAFI HUD`) + Needs/Stress & Knockdown | 🟡 Sebagian | `server/src/hud/hud_system.inc` (`Hud_SyncPlayer`), `server/src/player/needs_system.inc` (`Needs_ProcessPlayerMinute`, `Needs_SetKnockdown`, `CMD:bangun`), `ui/src/pages/hud/hud.js` | HUD pra-M1 (`browserid=1002`) lulus in-game; penambahan ring `stress`, decay lapar/haus, & knockdown **belum terverifikasi in-game**; `OnCefHudSaveSettings` mengabaikan `settingsJson` (hanya `localStorage`). |
| Inventory CEF Server-Authoritative | ⚠️ Bermasalah *(ringan/debt)* | `server/src/inventory/inventory_system.inc` (`Inv_AddItem`, `OnCefInvUse`, `CMD:tas`, `CMD:beriitem`), `ui/src/pages/inventory/inventory.js` | Berfungsi di pra-M1 (`browserid=1003`) & sudah ditambah efek hunger/thirst di Pawn, tetapi: (1) deskripsi item di `inventory.js:10-11` tidak sinkron dengan efek M1; (2) 194 dari 198 ikon PNG di `images/` tidak terpakai (`2,78 MB` bloat); (3) katalog item masih hardcoded di `Inv_InitCatalogDefaults()`; (4) penyimpanan DB **belum terverifikasi runtime**. |
| Chat RP & Perintah Admin + Audit Log (M1) | 🟡 Sebagian | `server/src/commands/rp_chat.inc` (`RpChat_HandlePlayerText`, `/me`, `/do`, `/b`, `/o`, `/pm`, `/stats`), `server/src/commands/admin_cmds.inc` (`/kick`, `/ban`, `/goto`, `/gethere`, `/setmoney`, `/givemoney`, `/sethp`, `/revive`, `/setneeds`, `/makeadmin`, `/ahelp`), `database.inc` (`Db_AuditLog`) | Implementasi bersih, validasi `sscanf`, compile 0 error. **Belum terverifikasi runtime/in-game**. |
| Desktop Launcher Tauri v2 (UI, Deteksi GTA, Query, Launch) | 🟡 Sebagian | `launcher/src-tauri/src/{main,config,gta,query,news}.rs`, `launcher/frontend/{index.html,main.js}`, `launcher/scripts/build.ps1` | Teks diperbarui ke `0.3.DL-R1`, 2 unit test Rust (`nickname_validation_works`, `parses_samp_info_packet`) lulus. **Belum terverifikasi manual GUI & launch Metode A**, binary `.exe` debug usang (`2026-11-24`), belum ada build release, dan `main.js:68` selalu memanggil `fetch_news` dengan `newsUrl: ""`. |
| Manifest Tools & Auto-Updater SHA-256 | 🟡 Sebagian | `launcher/manifest-tools/generate-manifest.mjs`, `launcher/manifest-tools/manifest-tools.test.mjs`, `launcher/src-tauri/src/updater.rs` | Whitelist ketat anti-Rockstar, anti path-traversal, retry 3x, 4 unit/integration test lulus. **Belum terverifikasi end-to-end** dengan HTTP server & paket klien `omp-cef v1.4.1` nyata. |
| Fase M2 — Ekonomi (ATM/Bank CEF, Payday, Drop & Storage Terpadu) | 🔴 Belum dikerjakan | — *(direncanakan di audit GM-HOPE-3.0)* | Belum ada migrasi SQL, modul Pawn, maupun halaman UI CEF. |
| Fase M3 — Kendaraan, SPBU, Showroom & Bagasi | 🔴 Belum dikerjakan | — | Belum ada tabel `vehicles`, modul Pawn, maupun UI CEF. |
| Fase M4 — 3–4 Pekerjaan Awal & Disnaker CEF | 🔴 Belum dikerjakan | — | Belum ada modul pekerjaan maupun UI Disnaker. |
| Fase M5–M7 — Properti Dinamis, Fraksi, Smartphone CEF | 🔴 Belum dikerjakan | — *(eksplisit ditunda)* | Ditunda sesuai keputusan pemilik proyek. |

---

### Yang Sudah Selesai
- **Infrastruktur Server `open.mp`:** 11 dependensi terkunci (server, compiler, `omp-stdlib`, `omp-cef`, `Pawn.CMD`, `sscanf2`, `CrashDetect`, `SA-MP-MySQL`, `samp-bcrypt`, `Streamer`, `Ultimate ASI Loader`) tercatat lengkap dengan SHA-256 di `vendor/README.md`; gamemode `main.pwn` terkompilasi 0 error 0 warning dan terverifikasi dapat dimasuki klien SA-MP `0.3.DL-R1`.
- **Komunikasi CEF Dasar:** Wrapper `ui/src/bridge/cef-bridge.js` + `server/src/cef/cef_bridge.inc` (dengan Mock Mode browser lokal) terverifikasi unit test (2/2) dan terverifikasi membuka browser `1000–1004` in-game pada log `server/log.txt`.
- **Pemulihan & Migrasi Skema Database:** MariaDB 10.4 XAMPP pulih bersih secara bedah tanpa kehilangan database lama, cadangan pra-migrasi dibuat di `D:\backup\samp_cef_rp_pre_m1.sql`, serta `001_init.sql` dan `002_m1_core_rp.sql` diterapkan dan diverifikasi (6 tabel, 5 foreign key).
- **Fondasi Dokumentasi & Template Keamanan:** `.gitignore`, `.env.example`, `server/config.example.json`, `server/scriptfiles/db.example.ini`, `docs/architecture.md`, `docs/manifest-spec.md`, `docs/manual-testing.md`, dan `docs/open-questions.md` tersedia lengkap.

---

### Yang Sedang Dikerjakan / Belum Lengkap
- **Verifikasi Runtime Fase M1:** Akun `sampuser` & sandi `root` (C.2–C.3), pengisian `password =` di `server/scriptfiles/db.ini`, startup `omp-server.exe` dengan DB aktif (untuk mem-pack ulang `rp_ui.pak`), serta pengujian in-game Multi-Karakter, Needs/Stress/Knockdown, Chat RP, Admin Commands, `bans`, dan `audit_logs`.
- **Verifikasi Manual & Build Release Launcher:** Rebuild binary launcher agar memuat teks `0.3.DL-R1` terbaru, aktifkan bundling release bila siap distribusi, sambungkan input/konfigurasi `news_url` di `launcher/frontend/main.js`, serta uji manual GUI + launch Metode A + auto-updater dengan HTTP server lokal.
- **Sinkronisasi & Optimasi UI CEF:** Bersihkan 194 ikon inventory tak terpakai + `background_asfi.png` (menghemat ~5,4 MB dari `rp_ui.pak`), perbarui teks efek item di `inventory.js`, dan pertimbangkan muat katalog `items` dinamis dari MySQL.
- **Konfirmasi Final Daftar File Althaf (`vendor/old_gamemode/`):** Nomor pasti yang diizinkan diadaptasi untuk fase M2+ belum dikunci di `vendor/README.md`.

---

### Yang Belum Dikerjakan
- **Fase M2:** Sistem ATM/Bank CEF, transfer antar rekening, Payday, drop/pickup item di dunia (`streamer`), dan storage terpadu (`storages`/`storage_items`).
- **Fase M3:** Kepemilikan kendaraan (`vehicles`), parkir/kunci/mesin, bensin/SPBU, Showroom CEF, dan bagasi kendaraan.
- **Fase M4:** 3–4 pekerjaan awal + UI Disnaker CEF & sistem cooldown kerja.
- **Fase M5–M7 (Ditunda):** Properti & dunia dinamis (`doors`, `houses`, `businesses`), Fraksi (Polisi, EMS, Pemerintah), Smartphone CEF, dan Geng/Families.
- **DevOps & Version Control:** Inisialisasi Git (`git init`), `README.md` root, pipeline CI/CD (compile check + `node --test` + `cargo test`), dan packaging release installer launcher.

---

### Penanda Pekerjaan Tertunda & Kesiapan Teknis

- **Penanda Kode Tertunda:**
  - `TODO` / placeholder tercatat di `docs/open-questions.md` (nama server placeholder `"Nusantara Roleplay Dev"`, alamat `"127.0.0.1:7777"`, hash `samp.dll` `0.3.DL-R1`, katalog `items` dinamis).
  - `console.log` debug tersisa di `ui/src/pages/hud/hud.js:864` (`[ASYRAFI HUD] Running in Standalone Mock Mode.`).
  - Parameter tak terpakai (`#pragma unused settingsJson`) di `server/src/hud/hud_system.inc:109`.
  - Nilai kosong hardcoded `newsUrl: ""` di `launcher/frontend/main.js:32,68` sehingga `fetch_news` tidak pernah mengambil URL eksternal.
  - Tidak ditemukan kredensial/password hardcoded di kode sumber utama (`tescef123` sudah 0 temuan; `db.ini`, `config.json`, `.env` tercantum di `.gitignore`).
- **Cakupan Test:** Total **8 tes otomatis** yang ada dan lulus pada verifikasi sebelumnya (`ui/tests/bridge.test.mjs`: 2; `launcher/manifest-tools/manifest-tools.test.mjs`: 2; `launcher/src-tauri` `cargo test`: 4). Belum ada automated test untuk logika Pawn, query SQL, maupun halaman UI (`login.js`, `charselect.js`, `inventory.js`).
- **Validasi Input & Error Handling:** Baik pada layer Pawn (`Auth_IsValidUsername`, `Char_IsValidRpName`, `Char_IsValidBirthdate`, `Char_IsValidOrigin`, `Char_IsAllowedStarterSkin`, `mysql_format` dengan `%e`, server-authoritative inventory, `OnQueryError`) dan Rust (`updater.rs` whitelist + anti path-traversal + verifikasi SHA-256 staging).
- **Kesiapan Deploy:** Build script lokal ada (`server/scripts/build.ps1`, `ui/scripts/build.mjs`, `launcher/scripts/build.ps1`), tetapi belum ada CI/CD, belum ada `Dockerfile`/skrip deploy Linux/Windows produksi, dan `tauri.conf.json` masih `bundle.active: false`.

---

### Masalah, Risiko, dan Technical Debt (Urut Tingkat Keparahan)

1. **[Kritis] Belum ada Version Control (`.git` tidak ada):** Seluruh kode dan konfigurasi belum berada di bawah Git; satu kesalahan edit/hapus tidak memiliki titik rollback otomatis, dan perlindungan `.gitignore` belum aktif saat pertama kali mempublikasikan repo.
2. **[Kritis] Integrasi Runtime M1 + MariaDB Belum Terverifikasi:** Akun `sampuser`, sandi `root` MariaDB, pengisian `server/scriptfiles/db.ini`, koneksi `mysql.dll R41-4` ke MariaDB 10.4, serta seluruh alur M1 (`charselect`, `needs_system`, `rp_chat`, `admin_cmds`, `bans`, `audit_logs`) belum pernah dibuktikan berjalan di runtime nyata.
3. **[Tinggi] Bloat Aset UI di `ui/src/` (`8,77 MB`, 236 file):** `ui/src/pages/inventory/images/` memuat 194 file PNG tak terpakai (`~2,7 MB`) dan `ui/src/pages/loading/img/background_asfi.png` (`2,70 MB`) tak terpakai. Semuanya tersalin oleh `ui/scripts/build.mjs` ke `rp_ui.pak`, memperlambat download aset CEF klien secara tidak perlu.
4. **[Tinggi] Binary Launcher Usang & Belum Diuji Manual:** `launcher/src-tauri/target/debug/nusantara-rp-launcher.exe` (269 MB, `2026-11-24`) masih memakai teks lama `0.3.7-R3-1`, belum di-build ulang, belum ada build `release`, serta GUI/launch Metode A & auto-updater belum pernah diuji pada instalasi GTA:SA nyata.
5. **[Sedang] Ketidaksinkronan Deskripsi Item UI vs Backend M1:** `ui/src/pages/inventory/inventory.js:10-11` masih menampilkan `+10 HP` / `+25 HP`, sedangkan `inventory_system.inc:37-38` dan `002_m1_core_rp.sql:34-35` memakai efek baru (`+5 HP/+35 Haus` dan `+10 HP/+40 Lapar`).
6. **[Sedang] Fitur `news_url` Launcher Tidak Terhubung ke UI:** `launcher/frontend/main.js:32,68` meng-hardcode `news_url: ""`, sehingga berita dari server/CDN tidak dapat digunakan lewat UI launcher.
7. **[Sedang] Katalog Item Duplikat & Hardcoded:** Katalog item didefinisikan ganda di SQL (`items`) dan Pawn (`Inv_InitCatalogDefaults`), rentan tidak sinkron saat item bertambah di Fase M2+.
8. **[Sedang] Dokumen `PLAN.md` Tertinggal & Tidak Ada `README.md` Root:** `PLAN.md` belum diperbarui pasca adaptasi UI teman, penghapusan `tescef123`, dan implementasi M1; proyek belum memiliki `README.md` ringkas di root.
9. **[Rendah] Peringatan CrashDetect `Long callback execution` di Log Pra-M1:** Tercatat sekali di `server/log.txt` (`2026-11-25 10:23:37`) pada `OnCefAuthLogin` → `Inv_ResetPlayer`; perlu dipantau saat tes M1 dengan DB aktif.
10. **[Rendah] Pengaturan HUD Tidak Persisten di Server & Identitas Placeholder:** `OnCefHudSaveSettings` belum menyimpan ke DB; nama server masih `"Nusantara Roleplay Dev"`; `hud.js:864` masih memiliki `console.log` debug; daftar izin file Althaf belum dikunci final.

---

### Rekomendasi Langkah Selanjutnya (Berurutan Prioritas)

| No | Tugas | Prioritas | Estimasi Usaha |
| :-: | :--- | :-: | :-: |
| 1 | Jalankan C.2 & C.3 di terminal lokal (buat `sampuser` + set sandi `root` MariaDB), isi `password =` di `server/scriptfiles/db.ini`, lalu lakukan tes runtime penuh **Fase M1** sesuai `docs/manual-testing.md`. | 1 (Tertinggi) | Kecil |
| 2 | Inisialisasi Git (`git init`) dengan memverifikasi `git status` agar `db.ini`, `config.json`, `.env`, `vendor/downloads/`, `vendor/old_gamemode/`, dan binary tidak ikut ter-track, lalu buat commit baseline pertama. | 2 | Kecil |
| 3 | Bersihkan aset UI tak terpakai (194 ikon PNG berlebih di `ui/src/pages/inventory/images/` dan `background_asfi.png` 2,7 MB di `ui/src/pages/loading/img/`), perbaiki deskripsi item di `inventory.js`, lalu build ulang `ui/scripts/build.mjs`. | 3 | Kecil |
| 4 | Rebuild launcher (`launcher/scripts/build.ps1`), hubungkan `news_url` di `launcher/frontend/main.js`, lalu jalankan tes manual GUI launcher (deteksi GTA:SA, UDP query, auto-update manifest lokal, dan launch Metode A `0.3.DL-R1`). | 4 | Sedang |
| 5 | Muat katalog tabel `items` secara dinamis dari MariaDB saat `OnGameModeInit` agar tidak lagi duplikat antara SQL dan `Inv_InitCatalogDefaults()`. | 5 | Kecil |
| 6 | Tambah `README.md` di root proyek dan sinkronkan `PLAN.md` agar mencerminkan status aktual (M1–M4, migrasi `002`, penghapusan `tescef123`), serta kunci daftar nomor file Althaf di `vendor/README.md`. | 6 | Kecil |
| 7 | Perluas cakupan automated test (unit test JS untuk parser `charselect.js` & `inventory.js`, serta smoke test skema SQL) dan siapkan workflow CI sederhana (Node test + Rust `cargo test`). | 7 | Sedang |
| 8 | Mulai **Fase M2 (Ekonomi & Storage Terpadu):** migrasi `003`, sistem ATM/Bank CEF, transfer, Payday, drop/pickup item (`streamer`), dan tabel `storages`/`storage_items`. | 8 | Sedang |
| 9 | Mulai **Fase M3 (Kendaraan & Mobilitas):** tabel `vehicles`, spawn/parkir/kunci/mesin, bensin/SPBU, Showroom CEF, dan bagasi terhubung ke `storage_items`. | 9 | Besar |
| 10 | Mulai **Fase M4 (Pekerjaan Awal):** 3–4 job inti + Disnaker CEF, diikuti persiapan build release launcher (`bundle.active: true`) dan penggantian placeholder nama/alamat server sebelum beta publik. | 10 | Besar |
