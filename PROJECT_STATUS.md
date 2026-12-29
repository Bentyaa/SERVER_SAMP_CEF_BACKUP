# PROJECT_STATUS.md — Laporan Audit Progres Proyek

2026-12-29 21:47 WIB · CHARACTER 3D ENGINE CANCELLED. Source dan staging engine dipensiunkan. Studio ped/outfit dan schema 029 dipertahankan. Backup D:/KIRP-Rollback-20261229-175425. Status terperinci di tests/CHARACTER_ENGINE_ROLLBACK_FINAL_REPORT.md.


**Workspace:** `d:\SERVER_SAMP_CEF`  
**Tanggal Audit Terakhir:** 2026-11-27 (Sistem Admin `/tx` `admin-verified` + Inventory Lanjutan, Storage & Warung `inventory-verified` + Mapping Bangunan, Kincir Ria, 11 ATM & 15 Warung/Toko/Apotek Exact GM-HOPE-3.0 `mapping-verified` **terverifikasi in-game**)  
**Aturan Status:** Hanya item yang terbukti melalui eksekusi/log nyata atau uji in-game pemilik yang dinaikkan statusnya.

---

### Ringkasan Eksekutif

- **Tujuan Proyek:** Membangun ekosistem monorepo server GTA San Andreas Multiplayer **Roleplay berbahasa Indonesia** (`EVOSTATE Roleplay`) berbasis **`open.mp v1.6.7.3218`** (target klien **SA-MP `0.3.DL-R1`**), antarmuka modern **`omp-cef v1.4.1`** (Vanilla HTML/CSS/ES Modules, 0 paket `npm`, tema 3D Glass Navy-Emas-Perak), database **MariaDB 10.4 / MySQL** (`samp-bcrypt` + MySQL R41-4), serta **Desktop Launcher Windows Tauri v2** dengan auto-updater runtime CEF berverifikasi SHA-256.
- **Fase Saat Ini:** **M1 + Tema 3D Glass (`theme-verified`) + Ekonomi M2a (`economy-verified`) + Sistem Admin `/tx` 5 Irisan (`admin-verified`) + Inventory/Storage/Warung M2b (`inventory-verified`) + Mapping Bangunan, Kincir Ria, & Koordinat ATM/Warung GM-HOPE-3.0 (`mapping-verified`) Terverifikasi In-Game.**
- **Aturan Wajib Arsitektur & Build:**
  - **Keuangan:** Semua perubahan uang (`cash` dan `bank`) di seluruh modul server **WAJIB** melalui API ekonomi atomik (`Econ_Charge`, `Econ_Credit`, `Econ_ChargeWithGrant`, `Econ_AdminSetCash`, `Econ_AdminGiveCash`, `Econ_AdminSetBank`) pada `gEconDbHandle` (`MULTI_STATEMENTS=true, POOL_SIZE=1`).
  - **Kompilasi Pawn (`open.mp`):** Selalu kompilasi `.pwn` memakai flag **`-O1`** (dilarang `-O2` karena memancarkan macro opcode tak didukung interpreter AMX `open.mp`).
  - **Keamanan SQL & Notifikasi:** 0 `%s` pada `mysql_format`, 0 `mysql_query` sinkron, 0 `gettime()` pada moderasi DB, 0 `DELETE` pada 6 tabel terlindungi, dan seluruh notifikasi memakai HUD Alert 3-zona (`Hud_Notify`/`Hud_SendToast`/`Hud_SendBanner`).
- **Estimasi Progres Keseluruhan:** **~80%** terhadap target ruang lingkup awal (**Tahap 1–5 + Fase M1–M4 + Mapping Kota**; lihat laporan kesenjangan penuh dibanding `GM-HOPE-3.0` pada audit migrasi terbaru).

**Dasar Perhitungan Progres (Berbobot):**
| Area | Bobot | Capaian | Kontribusi | Alasan Perhitungan |
| :--- | :-: | :-: | :-: | :--- |
| 1. Fondasi Server `open.mp`, Plugin, Build & Mapping Kota | 15% | 100% | 15,0% | 11 arsip resmi terverifikasi SHA-256, `main.amx` + `mapping.amx` (43.048 objek dinamis, 802 `RemoveBuilding` unik, 175/175 papan rebrand `EVOSTATE`) + `ferris_wheels.amx` (12 objek) compile `-O1` 0 error/0 warning, startup bersih (`errors.log` & `warnings.log` = 0 B). |
| 2. Integrasi CEF & UI Inti (Tema 3D Glass + 10 Halaman CEF) | 15% | 96% | 14,4% | Browser `1000–1009` terverifikasi in-game (Loading, Login, CharSelect, HUD 3-zona, Inventory 2-kolom + Hotbar `1`–`5`, Bank, Shop, Admin `/tx`, Ticket `/tiket`, Credits), `ui/scripts/build.mjs` menyaring aset terpakai ke `rp_ui.pak` AES-256; tersisa persistensi `hud:saveSettings` ke DB. |
| 3. Launcher Tauri v2 + Manifest Auto-Updater SHA-256 | 15% | 90% | 13,5% | Tema 3D Glass Opsi A + Rust backend Fase 3 (`open_folder`, `open_url`, `query_online_players`, `sync:progress`) lulus `cargo test` & uji lokal; tersisa build release installer (`bundle.active`) & koneksi `news_url`. |
| 4. Database, Fase M1 & Sistem Admin `/tx` | 20% | 100% | 20,0% | **Terverifikasi in-game**: MariaDB `10.4.32`, `sampuser` minimal tanpa DDL, skema `001`–`003d` (dijalankan pemilik sebagai `root`), auth bcrypt, multi-karakter (batas 1 slot + `/setcharslot`), needs/knockdown, chat RP, admin 6 rank + `/tx` + `/tiket`. |
| 5. Gameplay Roadmap Disetujui (Fase M2–M4) | 25% | 42% | 10,5% | **M2a Ekonomi** (`economy-verified`), **M2b Inventory/Storage/Warung** (`inventory-verified`), & **penyelarasan 11 ATM + 15 Warung/Toko/Apotek GM-HOPE-3.0** (`mapping-verified`) lulus uji in-game. Berikutnya: Akses Dunia Mapping (`doors`/`gate`/`toll`), M3 (Kendaraan), dan M4 (Pekerjaan). |
| 6. Kesiapan Engineering (Git, Test, Hardening, Audit) | 10% | 75% | 7,5% | Tag `baseline-pre-m2`, `theme-verified`, `economy-verified`, `admin-verified`, `inventory-verified`, `mapping-verified`; 46/46 tes Node + `cargo test` lulus; audit penuh `docs/HOPE-AUDIT.md` & desain per domain lengkap. |
| **Total** | **100%** | — | **80,9% (~81%)** | — |

---

### Arsitektur, Struktur & Riwayat Pengerjaan

- **Tech Stack:**
  - **Server (`server/`):** `open.mp v1.6.7.3218` (win-x86), `pawncc v3.10.11` (`-O1`), `omp-stdlib`, komponen `Cef.dll v1.4.1`, `pawncmd.dll 3.4.0-omp`, `sscanf.dll v2.13.8`, legacy plugins `crashdetect v4.22`, `mysql R41-4`, `samp_bcrypt 0.4.1`, `streamer v2.9.6`, serta side scripts `filterscripts/mapping` & `filterscripts/ferris_wheels`.
  - **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi `npm`), dibangun oleh `ui/scripts/build.mjs` ke `ui/dist/` & `server/scriptfiles/cef/rp_ui/` (dikemas AES-256 menjadi `rp_ui.pak` via UDP `7779` dan disajikan lewat `http://cef/rp_ui/...`).
  - **Launcher (`launcher/`):** Tauri v2 (Rust 2021, 9 direct crates terkunci di `Cargo.lock`) + Vanilla HTML/CSS/JS (`withGlobalTauri: true`, 0 paket `npm`), metode peluncuran **Metode A** (`HKCU\Software\SAMP` + `samp.exe <ip>:<port>`).
  - **Database:** MariaDB `10.4.32` (XAMPP lokal, `bind_address = 127.0.0.1`, port `3306`, DB `samp_cef_rp`, `InnoDB`, `utf8mb4_unicode_ci`).
    - Akun `root` bersandi dan dikelola langsung oleh pemilik (menjalankan seluruh file migrasi SQL secara manual).
    - Server hanya menggunakan akun **`sampuser`** (`localhost` & `127.0.0.1`, sandi acak 32 karakter di `server/scriptfiles/db.ini` yang ter-ignore Git) dengan hak DML minimal (`SELECT, INSERT, UPDATE, DELETE, CREATE TEMPORARY TABLES, LOCK TABLES`; DDL ditolak `ERROR 1142`).
- **Riwayat Git (`main`):** `baseline-pre-m2` -> `theme-verified` -> `port-audit` -> `economy-verified` -> `admin-verified` -> `inventory-verified` -> `mapping-verified`.

---

### Tabel Status Fitur

| Fitur/Modul | Status | Bukti (file/fungsi/log) | Catatan |
| :--- | :-: | :--- | :--- |
| Repositori Git & Pengamanan Kredensial | ✅ Selesai | `.gitignore`, `.gitattributes`, tag `baseline-pre-m2` | `db.ini`, `config.json`, `.env`, `server/log.txt`, binary & `vendor/*` ter-ignore; pindai secret bersih. |
| Server Dasar `open.mp` + Komponen & Plugin | ✅ Selesai | `server/gamemodes/main.pwn`, `server/scripts/build.ps1` (`-O1`), `server/gamemodes/main.amx` | 25 components + 4 plugins termuat tanpa warning/error (`errors.log` & `warnings.log` = 0 B); join klien `0.3.DL-R1` terverifikasi. |
| Mapping Bangunan Kota & Kincir Ria (`mapping-verified`) | ✅ Selesai *(terverifikasi in-game)* | `server/filterscripts/mapping.pwn`, `server/filterscripts/ferris_wheels.pwn`, `server/config.example.json`, `server/sql/003d_hope_atm_shop_locations.sql` | **Terverifikasi in-game**: 43.048 objek dinamis aktif, 802 `RemoveBuildingForPlayer` unik, 175/175 papan teks direbrand ke `EVOSTATE`, 12 objek kincir ria Santa Maria Beach, plus 11 ATM & 15 Warung/Toko/Apotek exact GM-HOPE-3.0 lengkap dengan map icon & pickup. |
| Bridge CEF (`omp-cef v1.4.1`) & Resource Packing | ✅ Selesai | `server/src/cef/cef_bridge.inc`, `ui/src/bridge/cef-bridge.js`, `ui/scripts/build.mjs` | Browser `1000–1009`, ESC global (`CEF_ESCAPE_MENU_CUSTOM/GTA`), dan Hotbar `1`–`5` (`OnCefPressKey` + guard chat input) terverifikasi in-game. |
| Loading Screen & Credits UI | ✅ Selesai | `ui/src/pages/loading/loading.js`, `ui/src/pages/credits/credits.js` | Terverifikasi (`browserid=1000`, `1004`). |
| MariaDB, Akun `sampuser` & Skema (`001`–`003d`) | ✅ Selesai | `server/sql/001_init.sql` s.d. `003d_hope_atm_shop_locations.sql`, `server/src/core/database.inc` | Seluruh migrasi dijalankan 2× idempoten oleh pemilik sebagai `root`; 0 error query. |
| Autentikasi MySQL + `samp-bcrypt` & Cek Ban 3 Titik | ✅ Selesai *(terverifikasi in-game)* | `server/src/auth/auth_system.inc`, `server/src/admin/admin_moderation.inc` | Cek ban di `OnPlayerConnect`, autentikasi password, dan pemuatan karakter; `dev_offline_auth=0`. |
| Multi-Karakter & UI Character Select/Create (M1) | ✅ Selesai *(terverifikasi in-game)* | `server/src/character/char_system.inc`, `server/src/player/player_data.inc`, `ui/src/pages/charselect/` | Batas 1 karakter default pemain biasa + `/setcharslot`, persistensi posisi reconnect lulus. |
| Custom HUD + 3-Zona Alert + Needs/Stress & Knockdown | ✅ Selesai *(terverifikasi in-game)* | `server/src/hud/hud_system.inc`, `server/src/player/needs_system.inc`, `ui/src/pages/hud/` | HUD Alert 3-zona (toast tengah-kanan, banner atas-tengah + suara pengumuman / hening DM), knockdown di lokasi jatuh. |
| Chat RP & Sistem Admin `/tx` + Panel Tiket `/tiket` | ✅ Selesai *(terverifikasi in-game)* | `server/sql/003c1..003c4_*.sql`, `server/src/admin/*`, `server/src/commands/*`, `ui/src/pages/{adminpanel,ticket}/*` | **Terverifikasi in-game** (`admin-verified`): 6 rank, `/tx` drag/resize 0 `<select>`, Spectate, NoClip, Ban 3 titik, Mute/Jail DB-time, Notes/Warns anti-DELETE trigger, Tiket 2 arah `/tiket`. *Lanjutan segera: buka kunci `Give Item` / `Clear Inv` di `/tx`.* |
| Fase M2a — Ekonomi (ATM/Bank CEF, Transfer, Payday) | ✅ Selesai *(terverifikasi in-game)* | `server/sql/003a_economy.sql`, `003d_hope_atm_shop_locations.sql`, `server/src/economy/*`, `ui/src/pages/bank/*` | **Terverifikasi in-game** (`economy-verified` + `mapping-verified`): 11 ATM exact GM-HOPE-3.0 + ikon `$`, `gEconDbHandle` atomik, rekonsiliasi saldo lulus. |
| Fase M2b — Inventory, Drop/Pickup, Storage & Warung CEF | ✅ Selesai *(terverifikasi in-game)* | `server/sql/003b_inventory_storage_shop.sql`, `003d_hope_atm_shop_locations.sql`, `server/src/inventory/*`, `ui/src/pages/{inventory,shop}/*` | **Terverifikasi in-game** (`inventory-verified` + `mapping-verified`): katalog DB dinamis (8 item), Tas 2-kolom + klik kanan + pintasan (`1`–`5`, `ALT`/`SHIFT`/`CTRL`) + beri item pemain sekitar (ID), Drop 3D, Storage terpadu, 15 Warung/Perkakas/Apotek exact GM-HOPE-3.0 (78 produk). |
| Desktop Launcher Tauri v2 + Auto-Updater SHA-256 | 🟡 Sebagian | `launcher/src-tauri/src/*`, `launcher/frontend/*`, `launcher/manifest-tools/*` | Rust backend Fase 3 & unit test lulus; tersisa build release installer (`bundle.active`) & koneksi `news_url`. |
| Akses Dunia Mapping (`doors`, `gate`, `buttons`, `toll`, `actors`, `Dokterlokal`) | 🔴 Belum dikerjakan | — | Prioritas Langkah 1 (menghidupkan 21 pintu interior termasuk Interior RS `int 5/vw 5` tempat ATM #4 & Apotek #15 berada). |
| Fase M3 — Kendaraan, Showroom, SPBU, Garasi Kota (36), Rental & Bagasi | 🔴 Belum dikerjakan | — | Prioritas Langkah 2 (bagasi langsung memanfaatkan tabel `storages`). |
| Fase M4 — Pekerjaan & Disnaker CEF | 🔴 Belum dikerjakan | — | Prioritas Langkah 3 (Disnaker + 3–4 job inti awal). |
| Fase M5–M7 — Properti Dinamis, Faksi (7 Legal + Families), Kriminal, Smartphone CEF, Wardrobe/Skin `0.3.DL` | 🔴 Belum dikerjakan | — | Prioritas Langkah 4–5 (bertahap per irisan vertikal). |

---

### Masalah, Risiko, dan Technical Debt (Urut Tingkat Keparahan)

1. **[Tinggi] Pintu Interior Mapping Belum Aktif:** ATM #4 (`ATM RS Interior`) dan Apotek #15 (`Apotek Interior Rumah Sakit`) berada di `interior 5, vw 5` yang membutuhkan migrasi `Dynamic_Door` (`doors` 21 pintu) agar pemain dapat masuk ke interior bangunan mapping.
2. **[Sedang] Aksi Item di Panel `/tx` Masih Terkunci:** Tombol `Give Item` dan `Clear Inv` di `admin_panel.inc` & `adminpanel.js` masih membawa label pra-verifikasi inventory dan siap dibuka di Langkah 0 pasca-merge `port-mapping`.
3. **[Sedang] Binary Release Launcher & `news_url`:** `launcher/frontend/main.js` masih mengirim `newsUrl: ""` dan installer release (`bundle.active: true`) belum dibundel final.
4. **[Rendah] Persistensi Pengaturan HUD & Keterbatasan Knockdown M1:** `OnCefHudSaveSettings` (`hud_system.inc`) belum menyimpan ke DB; keterbatasan fisika GTA:SA untuk knockdown di air dalam / dalam kendaraan tetap berlaku.
5. **[Rendah] Dokumen `PLAN.md` & `README.md` Root:** Perlu disinkronkan setelah milestone M3 selesai.

---

### Rekomendasi Langkah Selanjutnya (Berurutan — Uji In-Game Per Langkah)

| Langkah | Paket Kerja | Status |
| :-: | :--- | :-: |
| **0** | Finalisasi merge `port-mapping` -> `main` (`mapping-verified`) + buka kunci `Give Item` / `Clear Inv` di panel `/tx` | 🟡 Sedang dikerjakan |
| **1** | Akses Dunia Mapping (`doors` 21 pintu, `gate` 5, `buttons` 21, `toll`, `actors` 7, `label_fivem` 23, `Dokterlokal`) | 🔴 Berikutnya |
| **2** | Fase M3 — Kendaraan, Showroom CEF, 36 Garasi Kota, SPBU/Bensin, Rental, Asuransi & Bagasi (`storages`) | 🔴 Berikutnya |
| **3** | Properti Inti (Rumah, 7 Rusun, 2 Gudang) & Fase M4 Pekerjaan (Disnaker CEF + 3–4 Job Inti + 8 Pasar) | 🔴 Berikutnya |
| **4** | Fase M6 — Faksi (SAPD, EMS, Mekanik, Pemerintah, dll.) & Kriminal (`robbery`, `ladang`, `uranium`, `hunting`) | 🔴 Berikutnya |
| **5** | Fase M7 — Smartphone CEF, Wardrobe/Toko Baju + 28 Custom Skin `0.3.DL`, Toys/Senjata, Radial/Emotes, & evaluasi Voice | 🔴 Berikutnya |
