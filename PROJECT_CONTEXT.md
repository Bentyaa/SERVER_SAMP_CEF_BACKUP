# PROJECT_CONTEXT.md — Kota Impian Roleplay (SA-MP CEF)

> **Dokumen Handoff Induk (Single Source of Truth)**  
> Dibaca otomatis di awal setiap sesi / pergantian akun Antigravity, dan **wajib diperbarui** setiap selesai tugas yang mengubah kode, build, atau konfigurasi (lihat `.agent/rules/context-sync.md` & `AGENTS.md`).

**Terakhir Diperbarui:** 2026-12-08  
**Branch Aktif Server:** `main` (`feat-phase2a-properties` — Fase 2A: Sistem Properti Terpadu terverifikasi in-game & telah di-merge ke `main`)  
**Branch Aktif Client Overlay:** `main` (`6c1e6e6`)  
**Branch Aktif Custom `omp-cef`:** `feat/kota-impian-custom` (`e6b1695`, lokal)

---

## 1. Ringkasan & Arsitektur Proyek

**Kota Impian Roleplay** adalah ekosistem server GTA San Andreas Multiplayer bergaya FiveM berbahasa Indonesia dengan arsitektur berikut:

- **Server (`open.mp v1.6.7.3218`, win-x86):** Pawn (`pawncc v3.10.11`, wajib `-O1`), `omp-cef v1.4.1` (`Cef.dll`), `pawncmd`, `sscanf`, `streamer v2.9.6`, `mysql R41-4`, `samp_bcrypt`, `crashdetect`. Target klien **SA-MP `0.3.DL-R1`**.
- **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi npm), tema 3D Glass Navy–Emas–Perak, dikemas menjadi `rp_ui.pak` via `ui/scripts/build.mjs` dan disajikan di `http://cef/rp_ui/...`.
- **Database:** MariaDB 10.4 (`samp_cef_rp`, `InnoDB`, `utf8mb4_unicode_ci`), akun runtime minimal `sampuser` (`server/scriptfiles/db.ini`, ter-ignore Git).
- **Custom CEF Client:** Fork lokal `omp-cef` dengan native 3D collision raycast, pemblokiran hotkey bawaan SA-MP, perbaikan kursor/WndProc, dan software compositing.
- **Launcher (`launcher/`):** Desktop Launcher Windows Tauri v2 (Rust + Vanilla JS) dengan auto-updater runtime CEF berverifikasi SHA-256.

### Peta Direktori & Repositori GitHub

| Direktori Lokal | Peran | Remote GitHub / Branch |
|---|---|---|
| `D:\SERVER_SAMP_CEF` | Monorepo server Pawn, SQL, UI CEF, test, & launcher | `https://github.com/Bent009/server-samp-cef.git` (`main`) |
| `D:\omp-cef-custom` | Source C++ custom `omp-cef` (`client.dll` & `renderer.exe`) | Upstream `https://github.com/aurora-mp/omp-cef.git` (branch lokal `feat/kota-impian-custom`) |
| `D:\gta\GTA SAMP ORI` | Client overlay SA-MP + CEF + ASI siap main (base GTA SA & file > 100 MB di-ignore) | `https://github.com/Bent009/gta-clean-cef.git` (`main`) |

*(Catatan: `cef/libcef.dll` [247 MB] dan `modloader/skinns/` [230 MB] di-ignore Git dan didistribusikan via GitHub Releases dari `D:\gta\GTA SAMP ORI\_releases\`.)*

---

## 2. Daftar Fitur & Sistem yang Sudah Jadi

### UI CEF, HUD, Chat & Utilitas
- **Loading Screen (Tuff Pack — `BROWSER_ID_LOADING = 1000`):** Desain `[tuff-loading].pack` berbranding Kota Impian Roleplay (100% aset lokal + lagu `astaga_bercanda.mp3` via `AUDIO_MODE_UI`, durasi mengikuti lagu penuh lewat event `ended` -> `loadingscreen:finished` dengan fallback aman 7 menit + tombol **Masuk Sekarang / Skip**, progress bar sinkron `currentTime/duration`, tab Berita/Acara/Galeri+Lightbox/Tombol, info pemain online & ping, tombol Sembunyikan UI, audio berhenti bersih sebelum transisi ke Login).
- **Pause Menu & 3 Mod Peta San Andreas + Mode Fullscreen GTA V (Tuff Pack — `BROWSER_ID_PAUSE = 1023`):** Override `ESC` (`CEF_ESCAPE_MENU_CUSTOM`) + `/pause`, data karakter/server real-time, **3 mod peta baru** (`Postal Dark`, `Satelit HD`, `GTA V Atlas`, 1536×1536 rasio 1:1 `[-3000..+3000]`), pratinjau peta yang langsung membuka **Mode Peta Penuh (Fullscreen Interactive Map)** bergaya GTA V saat diklik (drag/pan bebas, scroll zoom 1x–4.5x, **1x klik ikon/Legend = buka Info Card lokasi `#mapInfoCard` tanpa memasang GPS**, **2x klik ikon/Legend/titik peta = pasang GPS & rute ungu**, klik kanan / *Hapus GPS* hanya menghapus GPS biasa ungu tanpa menyentuh rute kerja kuning, `ESC` kembali ke Pause Menu tanpa menutup Pause Menu), **19 jenis ikon blip SVG vektor khas GTA V (bebas ikon ATM, termasuk Kompleks Rusun & Gudang Sewa)** + **61 lokasi ter-audit 1:1 dengan koordinat server** (skala adaptif GTA V & `subCluster` `< 2.0x` termasuk pemisahan `Garasi Umum Timur` vs `Kompleks Rusun East LS`) + **Legend terkategori** (7 kategori, terurut jarak terdekat), **Dual-Channel Rute GPS Native GTA:SA (`CThePaths::DoPathSearch` `0x4515D0` di `client.dll`)** yang dapat tampil **bersamaan secara independen**: kanal kuning (`#f0c850`, pin & badge `Rute Kerja`) untuk Pekerjaan/Misi (Bus, Kurir, Disnaker, Faksi) + kanal ungu (`#a855f7`, pin & badge `GPS`) untuk Waypoint manual pemain, Pengaturan (pintas `/hudsettings` + mode sementara **Native GTA Settings**), dan konfirmasi **Keluar Kota** (`/quit` + *3D Disconnect Marker*).
- **HUD Dual-Model (`Full Tuff HUD` + `GTA VI Style` Utuh) & CEF Minimap FiveM 60 FPS:** HUD Default lama & `/hudsettings` lama diganti 100% dengan `[tuff-hud].pack` (Editor Mode drag + grid + snap + wheel scale, 3 gaya Player Info + edit item, Kompas + Lokasi + Nearest Postal, Cinematics bar, 4 Speedometer Tuff + `Aeonik-Bold.otf` + chip kendaraan + peringatan suara, 6 gaya Status Icons + ambang batas + 10 color picker), sementara **HUD Style GTA VI (`#gta6-hud-root`) 100% utuh**. **CEF Minimap FiveM (`#tuff-minimap-wrap`)** menggantikan radar native GTA:SA (`CHud::DrawRadar` `0x58A330` dikunci mati saat HUD aktif), memakai ulang 3 peta HD `1536×1536` (sinkron 2-arah dengan Pause Menu), interpolasi `requestAnimationFrame` *frame-rate-independent* 60 FPS (`dt` exponential lerp) dari stream lokal `client.dll` (`hud:minimapTick` ~40ms, 0 beban server), *auto-zoom* jalan kaki vs ngebut, bentuk Kotak/Bulat + `Always`/`Only In Car`/`Never` + Editor Mode (terkunci rapi di slot kiri-bawah pada GTA VI HUD), **17 jenis ikon blip SVG GTA V berfilter jarak (bebas ikon ATM)**, penanda Utara (`N`), serta **Dual-Channel Rute GPS Native GTA:SA (`CThePaths::DoPathSearch` -> `gps:nativeRoute`)** — layer kuning (`#facc15`, pin/panah/jarak `Kerja`) + layer ungu (`#a855f7`, pin/panah/jarak `GPS`) tampil bersamaan tanpa saling menimpa, trimming 60 FPS di belakang kendaraan, auto-clear waypoint biasa saat tiba `<= 20m`, & proteksi anti-timpa checkpoint fisik SA-MP pekerjaan.
- **Chatlog CEF (`T`):** Input chat kustom dengan riwayat perintah/pesan (`ArrowUp`/`ArrowDown`), mematikan chat input bawaan SA-MP secara permanen (`CEF_ToggleChatInput(false)`).
- **Alert 3-Zona, ID Player & Hotbar `TAB`:** Alert GF-UI (`Hud_Notify`/`Hud_SendToast`/`Hud_SendBanner`), Help Text kiri, Kartu Identitas fisik, tampilan ID player di HUD & overhead `Left ALT` (30 m), serta Hotbar `TAB` slot `1`–`5` auto-hide 3 detik.
- **Progress Bar CEF Universal & `/quit`:** Dipakai lintas sistem + perintah `/quit` disertai *3D Disconnect Marker*.

### Gameplay, Ekonomi, Kendaraan & Interaksi
- **Garasi Umum & UI Asuransi NPC:** Antarmuka klaim asuransi bergaya Garasi lengkap dengan NPC Asuransi fisik (skin `187`).
- **SPBU & Jerrycan:** Pengisian bahan bakar di pompa SPBU (termasuk pompa mapping/bawaan map via raycast) + item Jerrycan (`server/sql/012_jerrycan_item.sql`) dengan Progress Bar universal.
- **Aksi Sesama Player:** Target sesama pemain untuk *Give Cash*, *Carry Person* (gendong dengan perbaikan lepas tombol `X`), dan *Emote*.
- **Pekerjaan & Aktivitas Dunia:** Sistem kerja & cuci batu berbasis zona polygon (tombol `E`), ATM/Bank (11 ATM + loket Payday), 15 Warung/Toko/Apotek, Inventory 2-kolom + Storage, Dokter RS, Rental Kendaraan, Faksi, dan Admin `/tx` + `/tiket`.
- **Sistem Properti Terpadu & UI CEF (`BROWSER_ID_PROPERTY = 1024`, `server/src/properties/` + `ui/src/pages/property/`):** Rumah (`houses` + `house_keys`, VW `3000+id`, 6 preset interior GTA:SA & `/customint`, brankas 20–30 slot), Rusun Sewa (`rusuns`, 7 unit East LS, VW `2000+id`, brankas lemari kayu TV bawaan 20 slot / 80 kg), Gudang Sewa (`gudangs`, 2 unit Willowfield & Fort Carson, **akses langsung di gerbang/rolling door luar** tanpa interior teleport, penyimpanan 30 slot / 300 kg), dan Garasi Pribadi (`private_garages`, keypad `2886`, terintegrasi `parked_garage_id = 10000 + id` ke UI Garasi `1017` + GPS `/myv`). Rumah, Rusun, dan Gudang **tidak memakai objek tambahan (`2886`/`19918`/`2332`)** — `ox_target` membidik langsung pintu fisik, lemari kayu TV bawaan, dan gerbang gudang via native 3D raycast `Prop_MatchSurfaceHit` dengan aturan akses ketat (belum dimiliki/disewa -> hanya `Info Properti`/`Sewa Gudang`; milik orang lain terkunci -> hanya `Info Properti`; milik orang lain terbuka -> `Info Properti` + `Masuk Properti`; pemilik/penyewa/pemegang kunci -> opsi penuh & brankas). Seluruh transaksi uang atomik via `Econ_Charge`/`Econ_Credit` (dilengkapi `Prop_OnEconDbErrorRecovery` & toast `Hud_Notify` wajib), `/properti` selalu membuka khusus **Properti Saya**, perintah lain (`/kunciprop`, `/customint`, `/masuk`/`/keluar`) & admin Lv 4+ (`/addhouse`, `/edithouse`, `/deletehouse`, `/addrusun`, `/editrusun`, `/addgudang`, `/editgudang`, `/addgarage`, `/editgarage`, `/gotohouse`, `/gotorusun`, `/gotogudang`, `/gotopgarage`).

### `ox_target` (Otot Mata — `BROWSER_ID_OXTARGET = 1022`)
- **Native 3D Collision Raycast:** Menggunakan `CWorld::ProcessLineOfSight` (`0x56BA00`) langsung di `client.dll` (jarak maks 7.0 m, throttle 80 ms, proteksi dinding belakang 3rd-person).
- **Model Registry (`OxTarget_AddModel`):** Resolusi objek fisik & NPC berdasarkan `modelId` (ATM, pompa SPBU, Brankas `2332`, Kanabis `19473`, Uranium `3632`, Keypad `2886`, NPC Payday `9`, Rental `171`, Asuransi `187`, Dokter RS `274`, pohon, batu, dll.).
- **Hitbox Kendaraan Per-Bagian:** Deteksi presisi Pintu FL/FR/RL/RR, Kap Mesin (`bonnet`), dan Bagasi (`boot`) berdasarkan titik tabrak raycast 3D.
- **Pembersihan Visual, Loker Fisik & Eliminasi Tebakan Radius:** Seluruh pickup/ring melayang pada entitas fisik & NPC serta **seluruh marker kerucut/cincin merah `19605`/`19606` (`OxTarget_AddRingMarker`)** telah dihapus total; seluruh titik **Loker Bersama** kini memiliki objek fisik lemari logam (`model 19918` menapak lantai `z - 0.98`, terdaftar di `OxTarget_AddModel`) dan direlokasi rapi ke dinding bangunan (`Loker Bersama Balai Kota` di lobi dalam `1471.15, -1798.50, 13.6628` & `Loker Bersama Unity Station` di dinding kanopi `1754.20, -1899.60, 13.5665`, bebas `#0`).

---

## 3. Catatan Teknis Kritis & Anti-Regresi (WAJIB DIINGAT AGEN)

### Custom `omp-cef` (`D:\omp-cef-custom`)
1. **Thread & Hook Safety `CWorld::ProcessLineOfSight` (`0x56BA00`), `MinimapStream`, & `NativeGps` (`CPathFind::DoPathSearch` `0x4515D0`):**
   - **WAJIB** dipanggil **hanya** di *main game loop* SA-MP melalui `NetGameHook::OnProcessGameStuffTick` -> `browser_->TickOxTargetRaycast()`, `browser_->TickMinimapStream()`, dan `browser_->TickNativeGps()` (`src/client/core/runtime.cpp`).
   - **DILARANG** memanggilnya dari `IDirect3DDevice9::Present()` (rawan crash saat loading/streaming/render thread).
   - Harus tetap dibungkus pure-POD SEH (`SampleNativeRaycastSEH` di `oxtarget_raycast.cpp`, `SampleMinimapSEH` di `minimap_stream.cpp`, dan `ComputeNativePathSEH` / `ReadPlayerPosSEH` di `native_gps.cpp`) dengan restorasi `CWorld::pIgnoreEntity` (`0xB7CD68`) dan `bIncludeDeadPeds` (`0xB7CD71`) di blok `__except`.
   - Penonaktifan radar bawaan GTA:SA dikunci melalui `HudManager::SetRadarLockedHidden` (`CHud::DrawRadar` `0x58A330` -> `0xC3`) saat browser HUD aktif dan dilepas bersih saat disconnect/`ResetSession()` tanpa menyentuh Pause Menu native GTA. **Jangan** pasang `V_HUD_by_DK22Pac.asi` di folder game agar tidak bentrok dengan patch radar ini.
2. **Larangan Input Polling & Intercept ALT di `runtime.cpp`:**
   - **JANGAN** tambahkan polling `GetAsyncKeyState(VK_LMENU)` dan **JANGAN** memblokir `WM_SYSKEYDOWN` / `WM_SYSCOMMAND` di `runtime.cpp` — terbukti menyebabkan **freeze input GTA:SA**.
   - Aktivasi `OxTargetRaycast` harus tetap 100% digerakkan oleh sinyal server (`target:visible` / `oxtarget:setActive`).
3. **Deteksi Ped di Dalam Kendaraan:**
   - **WAJIB** gunakan `ped->m_nPedFlags.bInVehicle` (bit 8 di `CPed + 0x46C`).
   - **JANGAN** cek `ped->m_pVehicle != nullptr` — GTA:SA tidak pernah mengosongkan `m_pVehicle` saat ped keluar kendaraan (menyimpan kendaraan terakhir).
4. **Format Payload `oxtarget:raycastHit`:**
   - Dikirim sebagai **1 argumen string tunggal**: `"entityType|modelId|hx|hy|hz|dist|ex|ey|ez"` (terdaftar di `cef_bridge.inc` sebagai `Argument_String`).
   - Jangan dipecah menjadi banyak argumen float/int agar kebal terhadap ketidaksesuaian tipe dispatch `omp-cef` <-> Pawn `sscanf`.
5. **Pemblokiran Tombol Native SA-MP & Hardening `client.dll`:**
   - `F1`, `F4`, `TAB` diblokir di `BrowserManager::OnWndProcMessage` (`src/client/core/browser/manager.cpp`) setelah diteruskan ke `OnCefPressKey`.
   - `T` (`0x54`) & `F6` (`VK_F6`) diblokir saat `!focus_->IsChatInputEnabled()` (`manager.cpp`) bersama `ChatHook` (`src/client/core/samp/hooks/chat.cpp`).
   - Scoreboard `TAB` bawaan SA-MP diblokir tanpa syarat di `ScoreboardHook::Hook_Enable` & `Hook_Draw` (`src/client/core/samp/hooks/scoreboard.cpp`).
   - Pertahankan: 16 trampoline slot di `WndProcHook` (`wndproc.cpp`), perbaikan kursor (`cursor_hook.cpp`), isolasi event per-browser, software compositing `--disable-gpu` & `--disable-gpu-compositing` (`browser/app.hpp`), serta penonaktifan context menu klik kanan Chromium (`BrowserClient::OnBeforeContextMenu` di `browser/client.cpp`).

### Server Pawn & Database (`D:\SERVER_SAMP_CEF`)
- **Kompilasi Pawn (`open.mp`):** Selalu gunakan flag **`-O1`** (via `server/scripts/build.ps1`). **Dilarang `-O2`** karena memancarkan macro opcode yang tidak didukung interpreter AMX `open.mp`.
- **Ekonomi Atomik:** Semua perubahan `cash`/`bank` wajib lewat API `Econ_*` pada `gEconDbHandle`.
- **SQL Safety:** Dilarang `%s` pada `mysql_format`, dilarang `mysql_query` sinkron, dilarang `DELETE` pada tabel moderasi terlindungi.
- **CEF OSR Click-Drop & Help Text Anti-Spam:** Hindari CSS 3D `transform: perspective(...)` (dari `.glass-card`) pada panel modal yang membungkus container `overflow-y: auto` (override `transform: none;` seperti `.prop-panel`) dan hindari geser vertikal `translateY` pada `:active` tombol agar klik mouse tidak terlewat di CEF OSR. Gunakan `Hud_HideHelpText` (bukan `Hud_ForceHideHelpText`) di loop timer 500ms `hud_helptext.inc` agar tidak spam paket `hud:helpText` saat modal/`ox_target` terbuka.

---

## 4. Prosedur Build, Deploy & Verifikasi

### A. Build & Deploy Custom `omp-cef` (`client.dll` — Release Win32/x86)
- Konfigurasi aktif di `D:\omp-cef-custom\build`: Visual Studio 17 2022, platform `Win32`, vcpkg triplet `x86-windows-static`, `BUILD_CLIENT=ON`.
```powershell
# Build Release Win32/x86
cmake --build "D:\omp-cef-custom\build" --config Release --target Client

# Deploy ke folder Client GTA SA-MP
Copy-Item "D:\omp-cef-custom\build\src\client\core\Release\client.dll" "D:\gta\GTA SAMP ORI\cef\client.dll" -Force

# Verifikasi SHA-256
Get-FileHash "D:\gta\GTA SAMP ORI\cef\client.dll" -Algorithm SHA256
```
- **Hash Biner Terverifikasi Saat Ini:**
  - `cef/client.dll` (`3,037,696` bytes, build `2026-12-07 21:15:11`): `EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5`
  - `cef/renderer.exe` (`804,864` bytes, build `2026-12-02 05:19:11`): `A23769438413951C11B693FE07BA166F8B1FF6C14B5F11386609556A5DA2F778`

### B. Compile Server Pawn (`main.amx` — Wajib 0 Error, 0 Warning)
```powershell
powershell -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\server\scripts\build.ps1"
```
*(Menjalankan `pawncc.exe` dengan `-O1 -;+ -(+ -d3` -> `server\gamemodes\main.amx`.)*

### C. Build UI & Automated Test (`ui/`)
```powershell
Set-Location "D:\SERVER_SAMP_CEF\ui"
npm run build   # Bangun bundle ke ui/dist & server/scriptfiles/cef/rp_ui (dukungan aset audio .mp3/.ogg/.wav)
npm test        # Wajib 100% pass (baseline saat ini: 88/88 pass)
```

---

## 5. Status Terakhir & Changelog Ringkas

### Status Repositori Terkini (Sinkron & Bersih)
- **`D:\SERVER_SAMP_CEF` (`Bent009/server-samp-cef`, branch aktif `main`):**
  - Branch **`feat-phase2a-properties`** (**Fase 2A — Sistem Properti Terpadu + 4 revisi pasca-uji in-game**) telah **terverifikasi mulus in-game**, di-commit, di-push ke `origin`, dan di-merge ke `main`:
    - 9 modul Pawn `server/src/properties/{prop_config,prop_house,prop_rusun,prop_gudang,prop_garage,prop_core,prop_cef,prop_cmds,prop_system}.inc`: Rumah (`3000+id`, 6 preset interior, kunci tamu maks 5, fix `tempVw` unik pada `/addhouse`) & Rusun (`2000+id`, 7 unit East LS, sewa 30 hari + perpanjang + auto-expire) tanpa objek tambahan (`2886`/`19918`/`2332`) dengan akses ketat pintu & lemari kayu TV bawaan; Gudang (2 unit Willowfield & Fort Carson) akses langsung di gerbang luar (tanpa keypad & tanpa interior teleport, 30 slot / 300 kg langsung ke `storages`); Garasi Pribadi (`parked_garage_id = 10000 + id` ke UI Garasi `1017`, auto-migrasi kendaraan ke Garasi #1 saat dijual); `/properti` khusus **Properti Saya**; seluruh mutasi dana atomik via `Econ_*` + `Prop_OnEconDbErrorRecovery`, 0 `%s` SQL, 0 `gettime()`, 0 `SendClientMessage`, 0 kerucut merah `19605`/`19606`.
    - Wiring lintas modul: `server/src/core/config.inc` (`BROWSER_ID_PROPERTY = 1024`), `player/player_data.inc` (`pPropertyOpen`), `cef/cef_bridge.inc` (7 event `prop:*` + ESC `pLastModalCloseTick`), `economy/economy_db.inc` (`Prop_OnEconDbErrorRecovery`), `inventory/{inv_config,storage_system}.inc` (`Storage_OpenPropertyVault` + toast error + normalisasi prefix `"Gudang Gudang "` + `Prop_IsNearOpenVault` gerbang luar), `admin/admin_moderation.inc` (`Prop_OnSecondTick`), `vehicles/{veh_config,veh_core,veh_world_points,veh_cef}.inc` (`VehCef_OpenPrivateGarage`, store/take garasi pribadi, & GPS `/myv`), `world/world_doors.inc` (`Prop_TryDoorInteract` pada `/masuk`/`/keluar`), `lifestyle/{lifestyle_config,oxtarget_system}.inc` (native 3D surface raycast `Prop_MatchSurfaceHit` pintu/lemari/gerbang + keypad khusus garasi + zona `32..36` + signature real-time `Z:zone:sub:owned:auth:locked`), `hud/hud_helptext.inc` (fix spam 500ms `Hud_HideHelpText` & teks prompt pintu/lemari/gerbang), dan `gamemodes/main.pwn`.
    - UI CEF `ui/src/pages/property/{index.html,property.css,property.js}` (override `transform: none` anti CEF OSR click-drop, `emitPropAction` ber-tipe pasti + busy feedback, tombol langsung `Buka Gudang (30 Slot / 300 kg)`, penyembunyian tombol `Masuk`/`Kunci` sesuai status akses & jenis Gudang, 0 `backdrop-filter`, 0 `innerHTML`, 0 `infinite`, 0 `<select>`, 0 `window.confirm`), `ui/src/shared/map-data.js`, dan `ui/tests/property.test.mjs`.
    - Verifikasi: `main.amx` (`-O1`) **0 error, 0 warning**, `npm run build` **286 file, 0 path hilang, 0 peringatan dinamis**, `npm test` **88/88 pass**, **terverifikasi in-game**.
  - Sebelumnya di `main` (`2adc31c`): merge `feat-migration-foundation` (`085a5be` -> `2adc31c`, Fase 0 + Fase 1 SQL `014`–`017` + `docs/MIGRATION_AUDIT.md`) dan `feat-tuff-ui-pack` (`02ce77a` -> `ae8d6c1`), keduanya terverifikasi in-game.
- **`D:\omp-cef-custom` (branch lokal `feat/kota-impian-custom` — `e6b1695`):**
  - 11 file source C++ (`minimap_stream.{hpp,cpp}`, `native_gps.{hpp,cpp}`, `hud_manager.{hpp,cpp}`, `manager.{hpp,cpp}`, `client.cpp`, `runtime.cpp`, `app.cpp`) telah di-commit (working tree clean): radar native lock-hide (`CHud::DrawRadar` `0x58A330`), `MinimapStream` (`hud:minimapTick` ~40ms), & Dual-Channel Native GPS (`CPathFind::DoPathSearch` `0x4515D0`, kanal `Job` & `Waypoint`).
- **`D:\gta\GTA SAMP ORI` (`Bent009/gta-clean-cef`, branch `main` — `6c1e6e6`):**
  - `cef/client.dll` (`3,037,696` bytes, SHA-256 `EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5`) telah di-commit & di-push ke `origin/main` (working tree clean).

### Changelog Ringkas
- **2026-12-08:** Selesai uji ulang in-game, commit, push, dan merge **Fase 2A: Sistem Properti Terpadu (`feat-phase2a-properties`)** ke `main` (`server-samp-cef`): 9 modul Pawn `server/src/properties/*` (Rumah VW `3000+id` + 6 preset interior + kunci tamu + fix `tempVw` `/addhouse`, Rusun VW `2000+id` 7 unit East LS, Gudang 2 unit Willowfield & Fort Carson akses langsung gerbang luar tanpa teleport interior 30 slot / 300 kg, Garasi Pribadi `parked_garage_id = 10000 + id` ke UI Garasi `1017`), Rusun/Rumah 0 objek tambahan (`2886`/`19918`/`2332`) dengan native 3D surface raycast `Prop_MatchSurfaceHit` langsung ke pintu & lemari kayu TV bawaan + aturan akses ketat, `/properti` khusus **Properti Saya**, UI CEF baru `ui/src/pages/property/` (`BROWSER_ID_PROPERTY = 1024`, override `transform: none` anti CEF OSR click-drop, toast `Hud_Notify` wajib + `Prop_OnEconDbErrorRecovery`, fix spam 500ms `Hud_HideHelpText`, normalisasi nama `"Gudang Gudang "` di `storage_system.inc`), pembaruan `map-data.js` (Kompleks Rusun East LS + 2 Gudang Sewa + `subCluster` Garasi Timur), dan test `ui/tests/property.test.mjs` (`main.amx` `-O1` 0 err/warn, `npm run build` 286 file, `npm test` **88/88 pass**).
- **2026-12-07:** Selesai penerapan SQL `014`–`017`, uji in-game, commit, push, dan merge **`feat-migration-foundation`** (`085a5be` -> `2adc31c`, Fase 0 + Fase 1 + `docs/MIGRATION_AUDIT.md`) ke `main` (`server-samp-cef`): perbaikan `*/` di `mapping.pwn` (28/28 `RemoveBuildingForPlayer` pulih termasuk Terminal Bus Blueberry, `mapping.amx` 0 err/warn), `MAX_ITEM_CATALOG` 64→256 + chunked catalog (`inv:catalog_chunk` & `admin:item_catalog_chunk`, 109 item di `/tas` & `/tx`) + buffer bounds guard, lifecycle `characters.is_online`, serta 4 migrasi SQL idempoten `014_discord_ucp.sql`..`017_vehicles_mod_factions_ext.sql` (`main.amx` & `mapping.amx` 0 err/warn, `npm run build` 283 file, `npm test` 83/83 pass).
- **2026-12-07:** Selesai uji in-game, commit, push, dan merge **`feat-tuff-ui-pack`** (`02ce77a` -> `ae8d6c1`) ke `main` (`server-samp-cef`), commit lokal `omp-cef-custom` (`e6b1695`), serta deploy & push `cef/client.dll` (SHA-256 `EEBEEC4D...`) ke `gta-clean-cef` (`6c1e6e6`): Tuff Loading Screen (`Astaga Bercanda.mp3` durasi penuh + Skip), Full Tuff HUD + `/hudsettings` + GTA VI HUD utuh, Pause Menu + 3 Mod Peta HD + Fullscreen Interactive Map (17 blip SVG GTA V tanpa ATM, 58 lokasi ter-audit, 1x klik Info Card, 2x klik Waypoint, Legend terkategori), CEF Minimap FiveM 60 FPS sinkron + radar native lock-hide (`CHud::DrawRadar`), perapian loker fisik (`model 19918` + `013_fix_locker_positions.sql`) & hapus total marker kerucut `19605`/`19606`, serta Dual-Channel Native GPS (`CPathFind::DoPathSearch` `0x4515D0`) independen rute pekerjaan kuning + waypoint manual ungu (`main.amx` 0 err/warn, `npm test` 83/83 pass).
- **2026-12-03:** Implementasi Native 3D Collision Raycast `ox_target` (`CWorld::ProcessLineOfSight` + `OxTarget_AddModel`) pada `client.dll` & server Pawn, pembersihan pickup/ring objek fisik & NPC, sistem handoff `PROJECT_CONTEXT.md`, commit lokal `omp-cef-custom` (`bb599aa`), push `cef/client.dll` ke `gta-clean-cef` (`f34e6e0`), serta merge `feat-oxtarget-native-raycast` (`0c4dd4d` -> `e2cf944`) ke `main`.
- **2026-12-02:** Merge PR #2 (`feat-fivem-ui-pack`, `927f975` -> `75b6889`): upgrade `ox_target`, hitbox kendaraan per-bagian, aksi sesama player + fix gendong `X`, cuci batu polygon `E`, UI Asuransi + NPC, SPBU + Jerrycan, Hotbar `TAB`, ID player HUD & overhead `ALT`, chatlog history, `/quit`; push custom `omp-cef` (`cc03653`) ke `Bent009/gta-clean-cef`.

### Next Steps / Pending Tasks
1. **Lanjut Fase 2B (`docs/MIGRATION_AUDIT.md`):** Bisnis & Workshop Pemain (`businesses`, `workshops`, `workshop_employees`), Modshop/Vehicle Objects (`vehicle_objects`, `speedcameras`), Crafting/Resep, serta Upgrade Faksi/Family/MDC/Discord Bot UCP (buat branch fitur baru dari `main`).
2. Pastikan file arsip GitHub Releases (`D:\gta\GTA SAMP ORI\_releases\cef-libcef.zip` & `modloader-skinns.zip`) & manifest auto-updater Launcher Tauri v2 tersinkron dengan SHA-256 `cef/client.dll` (`EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5`) dan siapkan build release installer (`bundle.active`).
