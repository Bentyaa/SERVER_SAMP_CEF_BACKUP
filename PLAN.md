# PLAN.md — Proyek Server GTA SA Multiplayer (open.mp) + CEF UI + Desktop Launcher

> **Status Dokumen:** Tahap 1 **LULUS** (tes otomatis + tes manual in-game dengan SA-MP `0.3.DL-R1`); Tahap 2–5 dibangun + lolos tes otomatis, menunggu tes manual berurutan (`docs/manual-testing.md`).  
> **Aturan Status:** Tidak ada tahap yang diklaim "selesai penuh" sebelum pengujian manual in-game/runtime Anda lolos.

---

## 1. Ringkasan Proyek & Keputusan Terkunci

### Ringkasan
Monorepo ekosistem server GTA San Andreas Multiplayer terdiri dari tiga komponen utama:
1. **`server/`** — Server **`open.mp v1.6.7.3218` (win-x86)** + gamemode Pawn modular (`main.pwn` + `src/`) + komponen native (`Cef.dll v1.4.1`, `sscanf.dll v2.13.8`, `pawncmd.dll 3.4.0-omp`) + plugin (`crashdetect v4.22`, `mysql R41-4`, `samp_bcrypt 0.4.1`, `streamer v2.9.6`).
2. **`ui/`** — Antarmuka **Vanilla HTML/CSS/ES Modules** (0 dependensi `npm`, tanpa `npm install`) untuk Login/Register, HUD, dan Inventory, dibangun ke `ui/dist/` serta `server/scriptfiles/cef/rp_ui/` dan dilayani melalui **`http://cef/rp_ui/...`** (`omp-cef v1.4.1`).
3. **`launcher/`** — Aplikasi desktop Windows **Tauri v2** (Rust + Vanilla frontend, 0 dependensi `npm`, 9 direct crates minimal dengan `Cargo.lock` di-commit) untuk deteksi/validasi folder GTA:SA legal pemain, auto-update **runtime klien CEF & ASI Loader** via `manifest.json` + SHA-256, UDP server query, berita (`news.json`), dan peluncuran game **Metode A** (`HKCU\Software\SAMP` + `samp.exe <ip>:<port>`, tanpa DLL injector).

### Keputusan Terkunci
- **Nama Server:** `Nusantara Roleplay Dev` *(placeholder default — mudah diganti di `server/config.json` & `server/src/core/config.inc`)*
- **Bahasa UI:** Indonesia
- **Jenis Gamemode:** Roleplay
- **OS Pengembangan:** Windows 11 Pro 64-bit (`10.0.26200`)
- **Platform Server:** `open.mp v1.6.7.3218` (win-x86) + `openmultiplayer/compiler v3.10.11` + `openmultiplayer/omp-stdlib` (commit `17c1b0191195cb0b59a820135fbca622c84129dd`)
- **Target Klien SA-MP:** `0.3.DL-R1` *(diperbarui setelah tes Tahap 1: banner game `"SA-MP 0.3DL Started"`; termasuk daftar dukungan resmi `omp-cef v1.4.1`)*
- **Plugin CEF:** `aurora-mp/omp-cef v1.4.1` (MIT) + `ThirteenAG/Ultimate-ASI-Loader v10.0.5` (MIT)
- **Skema UI CEF (Perubahan Keputusan -> Opsi A Native `omp-cef`):**
  - Berdasarkan `aurora-mp/omp-cef` `v1.4.1` Wiki (`Resources-and-http-cef.md`, `Installation-Server-side.md`) dan source (`src/client/core/system/resource_manager.cpp`, `src/server/omp/component.cpp`), `file:///...` tidak didukung.
  - **Manifest launcher** hanya menyinkronkan file runtime klien (`dinput8.dll`, `cef.asi`, `cef/...`) — **dilarang** menyertakan `gta_sa.exe` atau aset Rockstar Games.
  - **Aset UI** dibangun ke `server/scriptfiles/cef/rp_ui/` dan dikemas + dienkripsi AES-256 otomatis menjadi `rp_ui.pak` oleh `omp-cef` menggunakan `cef.master_resource_key`, lalu dilayani via `http://cef/rp_ui/...` dan UDP **`server_port + 2` (`7779`)**.
  - **Kredensial & Kunci Rahasia:** `server/config.json`, `.env`, dan `server/scriptfiles/db.ini` di-ignore Git; hanya `server/config.example.json`, `.env.example`, dan `server/scriptfiles/db.example.ini` yang disimpan di repo.
- **Launcher:** **Tauri v2** (Metode A via `samp.exe <ip>:<port>`, tanpa DLL injector).
- **UI Frontend:** **Vanilla HTML/CSS/ES Modules**, tanpa `npm install`.
- **Prioritas Tahap 5:** Register/Login MySQL + bcrypt -> Karakter/Spawn/Save-Load -> HUD CEF (change-detection) -> Inventory server-authoritative.

---

## 2. Struktur Folder Monorepo (Terwujud)

```text
SERVER_SAMP_CEF/
├── PLAN.md
├── .gitignore
├── .env.example
├── server/
│   ├── config.example.json         # Template aman (tanpa secret/key asli)
│   ├── config.json                 # Lokal (di-ignore git)
│   ├── gamemodes/main.pwn          # Entry point gamemode (+ main.amx hasil compile, di-ignore git)
│   ├── src/
│   │   ├── core/                   # config.inc, database.inc
│   │   ├── cef/                    # cef_bridge.inc (native omp-cef v1.4.1)
│   │   ├── auth/                   # auth_system.inc (MySQL + samp-bcrypt + mode tes CEF)
│   │   ├── player/                 # player_data.inc (spawn, save/load)
│   │   ├── hud/                    # hud_system.inc (change-detection)
│   │   └── inventory/              # inventory_system.inc (server-authoritative + /tas, /beriitem)
│   ├── sql/001_init.sql            # Skema MySQL/MariaDB (users, characters, items, character_inventory)
│   ├── scriptfiles/
│   │   ├── db.example.ini          # Template koneksi MySQL (db.ini di-ignore git)
│   │   └── cef/rp_ui/              # Output build UI untuk CEF_AddResource("rp_ui")
│   ├── components/                 # Komponen open.mp + Cef.dll, sscanf.dll, pawncmd.dll (di-ignore git)
│   ├── plugins/                    # crashdetect.dll, mysql.dll, samp_bcrypt.dll, streamer.dll (di-ignore git)
│   ├── compiler/                   # pawncc.exe v3.10.11 (di-ignore git)
│   ├── include/                    # omp-stdlib + header plugin (di-ignore git)
│   └── scripts/build.ps1           # Script kompilasi Pawn
├── ui/                             # Vanilla HTML/CSS/ES Modules (0 dependensi npm)
│   ├── package.json                # Hanya scripts build & test (tanpa dependencies)
│   ├── scripts/build.mjs           # Salin ke ui/dist/ & server/scriptfiles/cef/rp_ui/
│   ├── tests/bridge.test.mjs       # Unit test node:test untuk cef-bridge.js
│   └── src/
│       ├── bridge/cef-bridge.js    # Wrapper window.cef + Mock Mode
│       ├── shared/theme.css
│       └── pages/{login,hud,inventory}/
├── launcher/                       # Tauri v2 Desktop Launcher Windows
│   ├── frontend/                   # Vanilla HTML/CSS/JS (0 paket npm, via withGlobalTauri)
│   ├── src-tauri/
│   │   ├── Cargo.toml & Cargo.lock # 9 direct crates minimal (Cargo.lock di-commit)
│   │   ├── tauri.conf.json
│   │   ├── capabilities/default.json
│   │   └── src/{main,config,gta,query,news,updater}.rs
│   ├── manifest-tools/             # generate-manifest.mjs + manifest-tools.test.mjs (0 paket npm)
│   ├── sample-cdn/news.json
│   └── scripts/{build.ps1,gen-icons.mjs}
├── vendor/
│   ├── README.md                   # Katalog lengkap versi, URL, lisensi, dan SHA-256
│   └── downloads/                  # Arsip terunduh (di-ignore git)
└── docs/
    ├── architecture.md             # Arsitektur & kutipan dokumentasi omp-cef v1.4.1
    ├── manifest-spec.md            # Spesifikasi manifest.json, whitelist & anti path-traversal
    ├── manual-testing.md           # Checklist tes manual berurutan Tahap 1–5
    └── open-questions.md           # TODO & asumsi belum terverifikasi
```

---

## 3. Status Roadmap & Verifikasi Per Tahap

> Format status: **`[dibangun + lolos tes otomatis]`** atau **`[dibangun, perlu tes manual]`** (belum ada yang diklaim selesai penuh sebelum tes manual Anda lolos).

### - [x] Tahap 1: Server Dasar — `[LULUS tes otomatis & tes manual in-game]`
- **Sudah diverifikasi otomatis:**
  - Semua 11 arsip terkunci diunduh hanya dari URL GitHub resmi & SHA-256 dicatat di `vendor/README.md`.
  - `server/scripts/build.ps1` mengompilasi `main.pwn -> main.amx` dengan **0 errors, 0 warnings** (`Pawn compiler 3.10.11`).
  - Tes startup `omp-server.exe v1.6.7.3218` lolos bersih (**25 components + 4 legacy plugins loaded**): `Cef.dll v1.4.1`, `pawncmd.dll 3.4.0-omp`, `sscanf.dll 2.13.8`, `crashdetect.dll 4.22`, `mysql.dll R41-4`, `samp_bcrypt.dll 0.4.1`, `streamer.dll v2.9.6`.
  - *Catatan keputusan teknis:* `pawncmd.dll` (`3.4.0-omp`) adalah komponen open.mp sehingga dipasang di `server/components/` (bukan `server/plugins/`).
- **Sudah diverifikasi manual Anda (2026-11-24):** Koneksi berhasil dengan klien **SA-MP `0.3.DL-R1`** (banner `"SA-MP 0.3DL Started"`). Target klien seluruh proyek disesuaikan ke `0.3.DL-R1`.

### - [~] Tahap 2: Integrasi Plugin CEF + UI Login & Komunikasi Dua Arah — `[dibangun + lolos tes otomatis, perlu tes manual in-game]`
- **Sudah diverifikasi otomatis:**
  - `docs/architecture.md` mengutip langsung `src/server/cef.inc`, `src/server/omp/component.cpp`, `resource_manager.cpp`, dan Wiki `omp-cef v1.4.1`.
  - `node ui/scripts/build.mjs` membangun Vanilla ES Modules ke `ui/dist/` dan `server/scriptfiles/cef/rp_ui/` (0 paket `npm`).
  - `node --test ui/tests/bridge.test.mjs` **PASS 2/2** (Mock Mode & CEF runtime mode).
  - Saat startup `omp-server.exe`, `CEF_AddResource("rp_ui")` berhasil mengemas & mengenkripsi AES-256 **11 file** ke `server/scriptfiles/cef/rp_ui.pak` (UDP port `7779` aktif).
- **Perlu tes manual Anda:** Memasang file klien `omp-cef v1.4.1` + `dinput8.dll` di GTA:SA, menguji tampilan Login CEF, fokus kursor/input, dan komunikasi 2 arah in-game.

### - [~] Tahap 3: Launcher Desktop Windows (Tauri v2) — `[dibangun + lolos tes otomatis, perlu tes manual]`
- **Sudah diverifikasi otomatis:**
  - Backend Rust Tauri v2 (`config.rs`, `gta.rs`, `query.rs`, `news.rs`, `main.rs`) + frontend Vanilla HTML/CSS/JS (0 paket `npm`, 9 direct crates di `Cargo.toml`, `Cargo.lock` tersimpan).
  - `cargo test` lolos pada validasi nickname dan parser protokol SA-MP UDP Query (`'i'`).
  - `cargo build` menghasilkan executable Windows `launcher/src-tauri/target/debug/nusantara-rp-launcher.exe`.
  - *Catatan teknis build:* `launcher/scripts/build.ps1` otomatis memprioritaskan MinGW-w64 WinLibs di `PATH` agar tidak bentrok dengan LLVM-MinGW UCRT pada target default `x86_64-pc-windows-gnu`.
- **Perlu tes manual Anda:** Membuka GUI launcher, uji pilih/deteksi folder GTA:SA, query status server lokal saat on/off, dan tombol **MAIN SEKARANG** (Metode A via `samp.exe`).

### - [~] Tahap 4: Sistem Manifest + Auto-Update SHA-256 — `[dibangun + lolos tes otomatis, perlu tes manual]`
- **Sudah diverifikasi otomatis:**
  - `docs/manifest-spec.md`, `launcher/manifest-tools/generate-manifest.mjs`, dan `launcher/src-tauri/src/updater.rs` lengkap dengan whitelist ketat (anti aset Rockstar), anti path-traversal, staging sementara, retry 3x, dan verifikasi SHA-256 sebelum menimpa.
  - `node --test launcher/manifest-tools/manifest-tools.test.mjs` **PASS 2/2** (whitelist + penolakan `gta_sa.exe` + SHA-256).
  - `cargo test` (`updater::tests::*`) **PASS 2/2** termasuk integration test HTTP server lokal (`TcpListener`) untuk fresh download, skip matching, perbaikan file lokal korup, dan **penolakan file server korup/tampered tanpa merusak file lama**.
- **Perlu tes manual Anda:** Tes end-to-end dengan HTTP static server lokal & file runtime klien nyata pada GUI launcher.

### - [~] Tahap 5: Sistem Gameplay (MySQL + bcrypt, Spawn/Save-Load, HUD CEF, Inventory) — `[dibangun + lolos tes otomatis (compile), perlu tes manual MySQL & in-game]`
- **Sudah diverifikasi otomatis:**
  - Skema SQL `server/sql/001_init.sql` (`users`, `characters`, `items`, `character_inventory`).
  - Modul Pawn `database.inc`, `auth_system.inc` (`samp-bcrypt`), `player_data.inc`, `hud_system.inc` (change-detection), dan `inventory_system.inc` (server-authoritative + `/tas`, `/beriitem`) terkompilasi **0 errors, 0 warnings** dan termuat bersih di `omp-server.exe`.
  - UI CEF `hud` dan `inventory` sudah masuk ke `rp_ui.pak`.
- **Perlu tes manual Anda:** Menjalankan MySQL/MariaDB lokal + `001_init.sql` + `server/scriptfiles/db.ini`, lalu menguji Register/Login, persistensi posisi setelah relog, HUD/speedometer, serta `/tas` & `/beriitem` in-game.

---

## 4. Sumber Klaim & Katalog Dependensi
- Seluruh versi, URL resmi, lisensi, dan hash **SHA-256** (dihitung lokal setelah unduh) tercatat di `vendor/README.md`.
- Kutipan primer dokumentasi `aurora-mp/omp-cef v1.4.1` tercatat di `docs/architecture.md`.
- Seluruh TODO, placeholder, dan hal yang belum terverifikasi in-game tercatat di `docs/open-questions.md`.
