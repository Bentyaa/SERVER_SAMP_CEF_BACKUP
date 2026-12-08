# PROJECT_CONTEXT.md — Kota Impian Roleplay (SA-MP CEF)

> **Dokumen Handoff Induk (Single Source of Truth)**  
> Dibaca otomatis di awal setiap sesi / pergantian akun Antigravity, dan **wajib diperbarui** setiap selesai tugas yang mengubah kode, build, atau konfigurasi (lihat `.agent/rules/context-sync.md` & `AGENTS.md`).

**Terakhir Diperbarui:** 2026-12-08  
**Branch Aktif Server:** `main` (`feat-phase2b-vehicles-crafting` — Fase 2B: Modshop `1025`, Kendaraan Lanjutan, & Sistem Crafting `1026` terverifikasi in-game & telah di-merge ke `main`)  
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
- **Pause Menu & 3 Mod Peta San Andreas + Mode Fullscreen GTA V (Tuff Pack — `BROWSER_ID_PAUSE = 1023`):** Override `ESC` (`CEF_ESCAPE_MENU_CUSTOM`) + `/pause`, data karakter/server real-time, **3 mod peta baru** (`Postal Dark`, `Satelit HD`, `GTA V Atlas`, 1536×1536 rasio 1:1 `[-3000..+3000]`), pratinjau peta yang langsung membuka **Mode Peta Penuh (Fullscreen Interactive Map)** bergaya GTA V saat diklik (drag/pan bebas, scroll zoom 1x–4.5x, **1x klik ikon/Legend = buka Info Card lokasi `#mapInfoCard` tanpa memasang GPS**, **2x klik ikon/Legend/titik peta = pasang GPS & rute ungu**, klik kanan / *Hapus GPS* hanya menghapus GPS biasa ungu tanpa menyentuh rute kerja kuning, `ESC` kembali ke Pause Menu tanpa menutup Pause Menu), **19 jenis ikon blip SVG vektor khas GTA V (bebas ikon ATM, termasuk Kompleks Rusun & Gudang Sewa)** + **64 lokasi publik ter-audit 1:1 dengan koordinat server** (termasuk Modshop Garage LS, Loket Impound SAPD `subCluster`, Meja Crafting Bengkel `subCluster`, Kompleks Rusun East LS, & 2 Gudang Sewa; lokasi kriminal rahasia Car Steal & meja ilegal sengaja disembunyikan) + **Legend terkategori** (7 kategori, terurut jarak terdekat), **Dual-Channel Rute GPS Native GTA:SA (`CThePaths::DoPathSearch` `0x4515D0` di `client.dll`)** yang dapat tampil **bersamaan secara independen**: kanal kuning (`#f0c850`, pin & badge `Rute Kerja`) untuk Pekerjaan/Misi (Bus, Kurir, Disnaker, Faksi, Car Steal) + kanal ungu (`#a855f7`, pin & badge `GPS`) untuk Waypoint manual pemain, Pengaturan (pintas `/hudsettings` + mode sementara **Native GTA Settings**), dan konfirmasi **Keluar Kota** (`/quit` + *3D Disconnect Marker*).
- **HUD Dual-Model (`Full Tuff HUD` + `GTA VI Style` Utuh) & CEF Minimap FiveM 60 FPS:** HUD Default lama & `/hudsettings` lama diganti 100% dengan `[tuff-hud].pack` (Editor Mode drag + grid + snap + wheel scale, 3 gaya Player Info + edit item, Kompas + Lokasi + Nearest Postal, Cinematics bar, 4 Speedometer Tuff + `Aeonik-Bold.otf` + chip kendaraan + peringatan suara, 6 gaya Status Icons + ambang batas + 10 color picker), sementara **HUD Style GTA VI (`#gta6-hud-root`) 100% utuh**. **CEF Minimap FiveM (`#tuff-minimap-wrap`)** menggantikan radar native GTA:SA (`CHud::DrawRadar` `0x58A330` dikunci mati saat HUD aktif), memakai ulang 3 peta HD `1536×1536` (sinkron 2-arah dengan Pause Menu), interpolasi `requestAnimationFrame` *frame-rate-independent* 60 FPS (`dt` exponential lerp) dari stream lokal `client.dll` (`hud:minimapTick` ~40ms, 0 beban server), *auto-zoom* jalan kaki vs ngebut, bentuk Kotak/Bulat + `Always`/`Only In Car`/`Never` + Editor Mode (terkunci rapi di slot kiri-bawah pada GTA VI HUD), **19 jenis ikon blip SVG GTA V berfilter jarak (bebas ikon ATM)**, penanda Utara (`N`), serta **Dual-Channel Rute GPS Native GTA:SA (`CThePaths::DoPathSearch` -> `gps:nativeRoute`)** — layer kuning (`#facc15`, pin/panah/jarak `Kerja`) + layer ungu (`#a855f7`, pin/panah/jarak `GPS`) tampil bersamaan tanpa saling menimpa, trimming 60 FPS di belakang kendaraan, auto-clear waypoint biasa saat tiba `<= 20m`, & proteksi anti-timpa checkpoint fisik SA-MP pekerjaan.
- **Chatlog CEF (`T`):** Input chat kustom dengan riwayat perintah/pesan (`ArrowUp`/`ArrowDown`), mematikan chat input bawaan SA-MP secara permanen (`CEF_ToggleChatInput(false)`).
- **Alert 3-Zona, ID Player & Hotbar `TAB`:** Alert GF-UI (`Hud_Notify`/`Hud_SendToast`/`Hud_SendBanner`), Help Text kiri, Kartu Identitas fisik, tampilan ID player di HUD & overhead `Left ALT` (30 m), serta Hotbar `TAB` slot `1`–`5` auto-hide 3 detik.
- **Progress Bar CEF Universal & `/quit`:** Dipakai lintas sistem + perintah `/quit` disertai *3D Disconnect Marker*.

### Gameplay, Ekonomi, Kendaraan & Interaksi
- **Garasi Umum & UI Asuransi NPC:** Antarmuka klaim asuransi bergaya Garasi lengkap dengan NPC Asuransi fisik (skin `187`).
- **SPBU & Jerrycan:** Pengisian bahan bakar di pompa SPBU (termasuk pompa mapping/bawaan map via raycast) + item Jerrycan (`server/sql/012_jerrycan_item.sql`) dengan Progress Bar universal.
- **Aksi Sesama Player:** Target sesama pemain untuk *Give Cash*, *Carry Person* (gendong dengan perbaikan lepas tombol `X`), dan *Emote*.
- **Pekerjaan & Aktivitas Dunia:** Sistem kerja & cuci batu berbasis zona polygon (tombol `E`), ATM/Bank (11 ATM + loket Payday), 15 Warung/Toko/Apotek, Inventory 2-kolom + Storage, Dokter RS, Rental Kendaraan, Faksi, dan Admin `/tx` + `/tiket`.
- **Sistem Properti Terpadu & UI CEF (`BROWSER_ID_PROPERTY = 1024`, `server/src/properties/` + `ui/src/pages/property/`):** Rumah (`houses` + `house_keys`, VW `3000+id`, 6 preset interior GTA:SA & `/customint`, brankas 20–30 slot), Rusun Sewa (`rusuns`, 7 unit East LS, VW `2000+id`, brankas lemari kayu TV bawaan 20 slot / 80 kg), Gudang Sewa (`gudangs`, 2 unit Willowfield & Fort Carson, **akses langsung di gerbang/rolling door luar** tanpa interior teleport, penyimpanan 30 slot / 300 kg), dan Garasi Pribadi (`private_garages`, keypad `2886`, terintegrasi `parked_garage_id = 10000 + id` ke UI Garasi `1017` + GPS `/myv`). Rumah, Rusun, dan Gudang **tidak memakai objek tambahan (`2886`/`19918`/`2332`)** — `ox_target` membidik langsung pintu fisik, lemari kayu TV bawaan, dan gerbang gudang via native 3D raycast `Prop_MatchSurfaceHit` dengan aturan akses ketat. Seluruh transaksi uang atomik via `Econ_Charge`/`Econ_Credit` (dilengkapi `Prop_OnEconDbErrorRecovery` & toast `Hud_Notify` wajib), `/properti` khusus **Properti Saya**, plus perintah pemain & admin Lv 4+.
- **Modshop & Aksesoris Kendaraan (`BROWSER_ID_MODSHOP = 1025`, `server/src/vehicles/veh_modshop.inc` + `ui/src/pages/modshop/`):** Persistensi penuh `mod_json` (17 slot komponen kompatibel per model GTA:SA), warna 1/2, Paintjob (preview 2-klik), Neon 6 warna (2 tabung simetris), Upgrade Mesin (1500 HP) & Bodi Armor (menyerap benturan visual), serta Stiker Teks & 8 preset Aksesoris/Spotlight 3D (`vehicle_objects`, maks 6/kendaraan). Tab **Aksesoris** terbagi menjadi **3 sub-tab** (`Terpasang & Edit` dengan auto-select pasca-pasang, `Stiker Teks` dengan warna/6 font SA-MP/5 ukuran/Bold, dan `Preset 3D`), **kontrol transform 6-axis penuh (`X/Y/Z` + `RX/RY/RZ`)** dengan **3 tingkat presisi step** (`Halus 0.01m/1°`, `Sedang 0.05m/5°`, `Cepat 0.15m/15°`), tombol `Reset Posisi` & `Simpan`, serta **edit gaya stiker langsung tanpa hapus/beli ulang**. Refresh visual 3D **instan 0-delay pada mobil diam** memakai `CreatePlayerObject` + `AttachPlayerObjectToVehicle` selama sesi edit (dan spawn dynamic object di koordinat kendaraan + `Streamer_Update` saat selesai/spawn), default stiker `18661` menghadap luar pintu kanan (`+X`), serta **kamera orbit spring-arm anti-tembok garasi** (ray-to-AABB clamping ruang Modshop LS Bay 1 & Bay 2). Pembayaran atomik `Econ_Charge` (Tunai/Bank, diskon 30% Mekanik on-duty), akses via `ox_target` di Bengkel Kota & Modshop Garage LS atau `/modif`, plus `/tow`, `/untow`, `/gotomodshop`.
- **Kendaraan Lanjutan (`speedcam.inc`, `veh_advanced.inc`, `carsteal.inc`):**
  - **22 Speed Camera (`speedcameras`):** Deteksi otomatis di `OnHudTick` (terkecuali SAPD/EMS/Pemerintah on-duty), flash HUD kuning (`hud:speedcam_flash`), tilang otomatis masuk `billing_system` (`Billing_CreateSystemBill`), serta `/speedmenu` (`/spm`), `/gotospeedcam`, `/togspeedtrap`.
  - **Jual Kendaraan P2P (`/sellveh`), Impound SAPD & Plat Resmi:** Penawaran P2P dengan modal konfirmasi CEF `vehicle` (`1010`, mode `sell_offer`) dan transfer dana+kepemilikan atomik; penyitaan SAPD (`/impound` & `ox_target` kendaraan -> `parked_garage_id = -2`) + NPC Loket Impound SAPD (`668.71, -1548.46`, skin `280`, `/tebusimpound` via UI Garasi `1017` mode `impound`); registrasi plat SAPD 30 hari (`/giveplate`, `plate_expires_at`); serta utilitas `/eject`, `/windows`, `/createpv`, `/deletepv`, `/setfuel`, `/gotoimpound`.
  - **Car Steal (`carsteal.inc`):** NPC Broker Pasar Gelap di mapping Chop-Shop LV (`931.33, 2066.61`, tersembunyi dari peta publik), kontrak 4 kendaraan sport/tuner acak, bobol kunci memakai item `Kunci T` (`#94`) via `ox_target` + Progress Bar universal, Dual-Channel GPS kuning otomatis, dispatch 911 ke SAPD, imbalan atomik `Econ_Credit`, cooldown 15 menit, `/carsteal`, `/csinfo`, `/gotocarsteal`.
- **Sistem Crafting Meja Kerja Terpisah Sesuai Lokasi (`BROWSER_ID_CRAFTING = 1026`, `server/src/inventory/crafting_system.inc` + `ui/src/pages/crafting/`):** 17 resep tersinkron 100% terhadap katalog SQL `#1..#109` dan **terpisah ketat server-side anti-bypass (`CRAFT_BENCH_MECHANIC` vs `CRAFT_BENCH_ILLEGAL`)**:
  - **Meja Kerja Bengkel Kota (`#0`, publik di peta, memakai meja `2637` eksisting `mapping.pwn`):** **HANYA** 9 resep legal mekanik/otomotif & utilitas (`Kotak Perkakas #8`, `Tools Kit Mekanik #92`, `Komponen Bengkel #21 x5`, `Jerigen Kosong #26`, `Cat Semprot Pilox #96`, `Radio HT #101`, `Senter Taktis #103`, `Alat Pancing #68`, `Tas Ransel Ekstra #105`); dilarang keras menampilkan/memproses armor, amunisi, senjata, atau alat kriminal.
  - **Meja Rakitan Ilegal (`#1` Doherty SF & `#2` Tierra Robada, rahasia/tidak di peta publik):** **HANYA** 8 resep ilegal/armor/amunisi (`Rompi Anti Peluru #4`, `Masker Wajah #104`, `Hacking Card #93`, `Kunci T #94`, `Linggis Besi #95`, `Magasin Pistol #97`, `Magasin Shotgun #98`, `Magasin Rifle #99`).
  - Tab kategori & judul/badge UI CEF dibangun dinamis sesuai tipe meja aktif, validasi bahan+berat 20 kg + Progress Bar CEF universal + 1 transaksi SQL multi-statement atomik pada `gEconDbHandle`.

### `ox_target` (Otot Mata — `BROWSER_ID_OXTARGET = 1022`)
- **Native 3D Collision Raycast:** Menggunakan `CWorld::ProcessLineOfSight` (`0x56BA00`) langsung di `client.dll` (jarak maks 7.0 m, throttle 80 ms, proteksi dinding belakang 3rd-person).
- **Model Registry (`OxTarget_AddModel`):** Resolusi objek fisik & NPC berdasarkan `modelId` (ATM, pompa SPBU, Brankas `2332`, Kanabis `19473`, Uranium `3632`, Keypad `2886`, Meja Kerja Crafting `2637`, NPC Payday `9`, Rental `171`, Asuransi `187`, Dokter RS `274`, Impound SAPD `280`, Broker Car Steal `115`, pohon, batu, dll.).
- **Hitbox Kendaraan Per-Bagian:** Deteksi presisi Pintu FL/FR/RL/RR, Kap Mesin (`bonnet`), dan Bagasi (`boot`) berdasarkan titik tabrak raycast 3D (termasuk opsi kontekstual Modshop, Impound SAPD, Bobol Kunci Car Steal, & Info Jual).
- **Pembersihan Visual, Loker Fisik & Eliminasi Tebakan Radius:** Seluruh pickup/ring melayang pada entitas fisik & NPC serta **seluruh marker kerucut/cincin merah `19605`/`19606` (`OxTarget_AddRingMarker`)** telah dihapus total; seluruh titik **Loker Bersama** memakai objek fisik lemari logam (`model 19918` menapak lantai `z - 0.98`, terdaftar di `OxTarget_AddModel`).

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
- **CEF OSR Click-Drop & Help Text Anti-Spam:** Hindari CSS 3D `transform: perspective(...)` (dari `.glass-card`) pada panel modal yang membungkus container `overflow-y: auto` (override `transform: none;` seperti `.prop-panel`, `.ms-panel`, `.cr-panel`) dan hindari geser vertikal `translateY` pada `:active` tombol (pakai `scale(0.985)`) agar klik mouse tidak terlewat di CEF OSR. Gunakan `Hud_HideHelpText` (bukan `Hud_ForceHideHelpText`) di loop timer 500ms `hud_helptext.inc` agar tidak spam paket `hud:helpText` saat modal/`ox_target` terbuka.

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
npm run build   # Bangun bundle ke ui/dist & server/scriptfiles/cef/rp_ui (292 aset terverifikasi)
npm test        # Wajib 100% pass (baseline saat ini: 97/97 pass)
```

---

## 5. Status Terakhir & Changelog Ringkas

### Status Repositori Terkini (Sinkron & Bersih)
- **`D:\SERVER_SAMP_CEF` (`Bent009/server-samp-cef`, branch aktif `main`):**
  - Branch **`feat-phase2b-vehicles-crafting`** (**Fase 2B — Modshop `1025`, Kendaraan Lanjutan, & Sistem Crafting `1026`**) telah **terverifikasi mulus in-game**, di-commit, di-push ke `origin`, dan di-merge ke `main`:
    - 5 modul Pawn baru: `server/src/vehicles/{veh_modshop,speedcam,veh_advanced,carsteal}.inc` dan `server/src/inventory/crafting_system.inc`.
    - Wiring lintas modul: `server/src/core/config.inc` (`BROWSER_ID_MODSHOP = 1025`, `BROWSER_ID_CRAFTING = 1026`), `player/player_data.inc` (`pModshopOpen`, `pCraftingOpen`, `pSpeedTrapNotify`), `cef/cef_bridge.inc` (event `modshop:*`, `craft:*`, `veh:sell_offer_resp`, `garage:impound_release`, + ESC `pLastModalCloseTick`), `economy/{billing_system,economy_db}.inc` (`Billing_CreateSystemBill` & recovery DB), `vehicles/{veh_config,veh_core,veh_world_points,veh_cef}.inc` (kolom mod/neon/upgrade/impound/plate_expires + UI `sell_offer` & `impound`), `lifestyle/{lifestyle_config,oxtarget_system}.inc` (NPC Impound `280`, Broker Car Steal `115`, Meja Crafting `2637`, opsi hitbox kendaraan `Modifikasi`/`Impound`/`Bobol Kunci`/`Info Jual`), `hud/{hud_system,hud_helptext}.inc`, `admin/admin_moderation.inc` (`CarSteal_OnSecondTick`), & `gamemodes/main.pwn`.
    - UI CEF & Tes baru: `ui/src/pages/modshop/{index.html,modshop.css,modshop.js}`, `ui/src/pages/crafting/{index.html,crafting.css,crafting.js}`, pembaruan `ui/src/pages/garage/garage.js` (mode `impound`), `ui/src/pages/vehicle/vehicle.js` (mode `sell_offer` & proteksi kendaraan impounded), `ui/src/shared/map-data.js` (+3 landmark publik: `modshop_ls`, `impound_sapd`, `crafting_bengkel`), `ui/tests/{modshop,crafting}.test.mjs`, & `ui/package.json`.
    - Verifikasi: `main.amx` (`-O1`) **0 error, 0 warning**, `npm run build` **292 file, 0 path hilang, 0 peringatan dinamis**, `npm test` **97/97 pass**, **terverifikasi in-game**.
  - Sebelumnya di `main`: merge `feat-phase2a-properties` (`0d88ab6` -> `ab75eac`, Fase 2A Sistem Properti Terpadu, 88/88 pass), `feat-migration-foundation` (`085a5be` -> `2adc31c`, Fase 0 + Fase 1 SQL `014`–`017`), & `feat-tuff-ui-pack` (`02ce77a` -> `ae8d6c1`), seluruhnya terverifikasi in-game.
- **`D:\omp-cef-custom` (branch lokal `feat/kota-impian-custom` — `e6b1695`):**
  - 11 file source C++ (`minimap_stream.{hpp,cpp}`, `native_gps.{hpp,cpp}`, `hud_manager.{hpp,cpp}`, `manager.{hpp,cpp}`, `client.cpp`, `runtime.cpp`, `app.cpp`) telah di-commit (working tree clean).
- **`D:\gta\GTA SAMP ORI` (`Bent009/gta-clean-cef`, branch `main` — `6c1e6e6`):**
  - `cef/client.dll` (`3,037,696` bytes, SHA-256 `EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5`) telah di-commit & di-push ke `origin/main` (working tree clean).

### Changelog Ringkas
- **2026-12-08:** Selesai uji ulang in-game, commit, push, dan merge **Fase 2B: Modshop (`1025`), Kendaraan Lanjutan, & Sistem Crafting (`1026`) (`feat-phase2b-vehicles-crafting`)** ke `main` (`server-samp-cef`): 5 modul Pawn baru (`veh_modshop`, `speedcam`, `veh_advanced`, `carsteal`, `crafting_system`), 2 halaman UI CEF baru (`modshop`, `crafting`) + pembaruan `garage.js`/`vehicle.js`/`map-data.js` (64 landmark publik), **pemisahan ketat Meja Crafting** (`CRAFT_BENCH_MECHANIC` 9 resep legal vs `CRAFT_BENCH_ILLEGAL` 8 resep armor/kriminal/amunisi anti-bypass server-side), **editor aksesoris Modshop 6-axis 0-delay** (`CreatePlayerObject` + `AttachPlayerObjectToVehicle`, 3 step presisi `Halus/Sedang/Cepat`, 3 sub-tab Aksesoris + edit gaya stiker langsung, kamera orbit spring-arm ray-to-AABB anti-tembok garasi Modshop LS), 22 SpeedCam + tilang otomatis, `/sellveh` P2P, Impound & Plat SAPD, Car Steal Chop-Shop LV, serta suite tes `modshop.test.mjs` & `crafting.test.mjs` (`main.amx` `-O1` 0 err/warn, `npm run build` 292 file, `npm test` **97/97 pass**).
- **2026-12-08:** Selesai uji ulang in-game, commit, push, dan merge **Fase 2A: Sistem Properti Terpadu (`feat-phase2a-properties`, `0d88ab6` -> `ab75eac`)** ke `main` (`server-samp-cef`): 9 modul Pawn `server/src/properties/*`, Rusun/Rumah 0 objek tambahan via native 3D raycast `Prop_MatchSurfaceHit`, Gudang akses langsung gerbang luar, `/properti` khusus Properti Saya, UI CEF `property` (`1024`), & `property.test.mjs` (`npm test` 88/88 pass).
- **2026-12-07:** Selesai penerapan SQL `014`–`017`, uji in-game, commit, push, dan merge **`feat-migration-foundation`** (`085a5be` -> `2adc31c`, Fase 0 + Fase 1 + `docs/MIGRATION_AUDIT.md`) ke `main` (`server-samp-cef`).
- **2026-12-07:** Selesai uji in-game, commit, push, dan merge **`feat-tuff-ui-pack`** (`02ce77a` -> `ae8d6c1`) ke `main` (`server-samp-cef`), commit lokal `omp-cef-custom` (`e6b1695`), serta deploy & push `cef/client.dll` (SHA-256 `EEBEEC4D...`) ke `gta-clean-cef` (`6c1e6e6`).
- **2026-12-03:** Implementasi Native 3D Collision Raycast `ox_target` (`CWorld::ProcessLineOfSight` + `OxTarget_AddModel`) pada `client.dll` & server Pawn, sistem handoff `PROJECT_CONTEXT.md`, dan merge `feat-oxtarget-native-raycast` ke `main`.
- **2026-12-02:** Merge PR #2 (`feat-fivem-ui-pack`, `927f975` -> `75b6889`): upgrade `ox_target`, hitbox kendaraan per-bagian, aksi sesama player, SPBU + Jerrycan, Hotbar `TAB`, ID player HUD & overhead `ALT`, chatlog history, `/quit`.

### Next Steps / Pending Tasks
1. **Lanjut Roadmap `docs/MIGRATION_AUDIT.md` (Fase 2C & 3):** Bisnis & Workshop Pemain (`businesses`, `workshops`, `workshop_employees`), Upgrade Faksi/Family/MDC/Lelang/Kasino, serta Discord Bot UCP (buat branch fitur baru dari `main`).
2. Pastikan file arsip GitHub Releases (`D:\gta\GTA SAMP ORI\_releases\cef-libcef.zip` & `modloader-skinns.zip`) & manifest auto-updater Launcher Tauri v2 tersinkron dengan SHA-256 `cef/client.dll` (`EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5`) dan siapkan build release installer (`bundle.active`).
