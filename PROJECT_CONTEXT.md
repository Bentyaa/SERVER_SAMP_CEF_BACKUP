# PROJECT_CONTEXT.md — Kota Impian Roleplay (SA-MP CEF)

> **Dokumen Handoff Induk (Single Source of Truth)**  
> Dibaca otomatis di awal setiap sesi / pergantian akun Antigravity, dan **wajib diperbarui** setiap selesai tugas yang mengubah kode, build, atau konfigurasi (lihat `.agent/rules/context-sync.md` & `AGENTS.md`).

**Terakhir Diperbarui:** 2026-12-03  
**Branch Aktif Server:** `main` (`feat-oxtarget-native-raycast` telah di-merge ke `main`)  
**Branch Aktif Client Overlay:** `main` (`f34e6e0`)  
**Branch Aktif Custom `omp-cef`:** `feat/kota-impian-custom` (`bb599aa`, lokal)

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
- **Chatlog CEF (`T`):** Input chat kustom dengan riwayat perintah/pesan (`ArrowUp`/`ArrowDown`), mematikan chat input bawaan SA-MP secara permanen (`CEF_ToggleChatInput(false)`).
- **Pause Menu & Map Interaktif:** Override `ESC` (`CEF_ESCAPE_MENU_CUSTOM`) dengan peta kota interaktif.
- **HUD & ID Player:** HUD 3-zona alert (`Hud_Notify`/`Hud_SendToast`/`Hud_SendBanner`), indikator needs/stress, serta tampilan ID player di HUD & di atas kepala (jarak 30 m) saat menahan `Left ALT`.
- **Hotbar `TAB`:** Slot cepat `1`–`5` lengkap dengan ikon item, toggle instan tombol `TAB`, dan auto-hide 3 detik.
- **Progress Bar CEF Universal:** Dipakai lintas sistem (pengisian BBM SPBU, aksi kerja, dsb.).
- **Command `/quit` + 3D Disconnect Marker:** Keluar aman disertai penanda 3D lokasi & alasan disconnect.

### Gameplay, Ekonomi, Kendaraan & Interaksi
- **Garasi Umum & UI Asuransi NPC:** Antarmuka klaim asuransi bergaya Garasi lengkap dengan NPC Asuransi fisik (skin `187`).
- **SPBU & Jerrycan:** Pengisian bahan bakar di pompa SPBU (termasuk pompa mapping/bawaan map via raycast) + item Jerrycan (`server/sql/012_jerrycan_item.sql`) dengan Progress Bar universal.
- **Aksi Sesama Player:** Target sesama pemain untuk *Give Cash*, *Carry Person* (gendong dengan perbaikan lepas tombol `X`), dan *Emote*.
- **Pekerjaan & Aktivitas Dunia:** Sistem kerja & cuci batu berbasis zona polygon (tombol `E`), ATM/Bank (11 ATM + loket Payday), 15 Warung/Toko/Apotek, Inventory 2-kolom + Storage, Dokter RS, Rental Kendaraan, Faksi, dan Admin `/tx` + `/tiket`.

### `ox_target` (Otot Mata — `BROWSER_ID_OXTARGET = 1022`)
- **Native 3D Collision Raycast:** Menggunakan `CWorld::ProcessLineOfSight` (`0x56BA00`) langsung di `client.dll` (jarak maks 7.0 m, throttle 80 ms, proteksi dinding belakang 3rd-person).
- **Model Registry (`OxTarget_AddModel`):** Resolusi objek fisik & NPC berdasarkan `modelId` (ATM, pompa SPBU, Brankas `2332`, Kanabis `19473`, Uranium `3632`, Keypad `2886`, NPC Payday `9`, Rental `171`, Asuransi `187`, Dokter RS `274`, pohon, batu, dll.).
- **Hitbox Kendaraan Per-Bagian:** Deteksi presisi Pintu FL/FR/RL/RR, Kap Mesin (`bonnet`), dan Bagasi (`boot`) berdasarkan titik tabrak raycast 3D.
- **Pembersihan Visual & Eliminasi Tebakan Radius:** Pickup/ring melayang pada entitas fisik & NPC (Dokter RS, Rental, Asuransi, dll.) dihapus; seluruh target area/tebakan radius lama untuk entitas fisik dihapus dan digantikan raycast 3D murni (zona ring marker hanya tersisa untuk titik non-fisik/pintu interior tanpa objek 3D).

---

## 3. Catatan Teknis Kritis & Anti-Regresi (WAJIB DIINGAT AGEN)

### Custom `omp-cef` (`D:\omp-cef-custom`)
1. **Thread & Hook Safety `CWorld::ProcessLineOfSight` (`0x56BA00`):**
   - **WAJIB** dipanggil **hanya** di *main game loop* SA-MP melalui `NetGameHook::OnProcessGameStuffTick` -> `browser_->TickOxTargetRaycast()` (`src/client/core/runtime.cpp`).
   - **DILARANG** memanggilnya dari `IDirect3DDevice9::Present()` (rawan crash saat loading/streaming/render thread).
   - Harus tetap dibungkus pure-POD SEH (`SampleNativeRaycastSEH` di `oxtarget_raycast.cpp`) dengan restorasi `CWorld::pIgnoreEntity` (`0xB7CD68`) dan `bIncludeDeadPeds` (`0xB7CD71`) di blok `__except`.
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

---

## 4. Prosedur Build, Deploy & Verifikasi

### A. Build & Deploy Custom `omp-cef` (`client.dll` — Release Win32/x86)
- Konfigurasi aktif di `D:\omp-cef-custom\build`: Visual Studio 17 2022, platform `Win32`, vcpkg triplet `x86-windows-static`, `BUILD_CLIENT=ON`.
```powershell
# Build Release Win32/x86
cmake --build "D:\omp-cef-custom\build" --config Release --target client

# Deploy ke folder Client GTA SA-MP
Copy-Item "D:\omp-cef-custom\build\src\client\core\Release\client.dll" "D:\gta\GTA SAMP ORI\cef\client.dll" -Force

# Verifikasi SHA-256
Get-FileHash "D:\gta\GTA SAMP ORI\cef\client.dll" -Algorithm SHA256
```
- **Hash Biner Terverifikasi Saat Ini:**
  - `cef/client.dll` (`3,009,024` bytes, build `2026-12-03 03:55:03`): `BC47D87C77F04DD5C4C5753A573847CF43955495BE9A9ED88011CA25A51A9449`
  - `cef/renderer.exe` (`804,864` bytes, build `2026-12-02 05:19:11`): `A23769438413951C11B693FE07BA166F8B1FF6C14B5F11386609556A5DA2F778`

### B. Compile Server Pawn (`main.amx` — Wajib 0 Error, 0 Warning)
```powershell
powershell -ExecutionPolicy Bypass -File "D:\SERVER_SAMP_CEF\server\scripts\build.ps1"
```
*(Menjalankan `pawncc.exe` dengan `-O1 -;+ -(+ -d3` -> `server\gamemodes\main.amx`.)*

### C. Build UI & Automated Test (`ui/`)
```powershell
Set-Location "D:\SERVER_SAMP_CEF\ui"
npm run build   # Bangun bundle ke ui/dist & server/scriptfiles/cef/rp_ui
npm test        # Wajib 100% pass (baseline saat ini: 73/73 pass)
```

---

## 5. Status Terakhir & Changelog Ringkas

### Status Repositori Terkini (Sinkron & Bersih)
- **`D:\SERVER_SAMP_CEF` (`Bent009/server-samp-cef`, branch `main`):**
  - Branch `feat-oxtarget-native-raycast` telah di-commit, di-push ke `origin`, dan di-merge ke `main`.
  - File kunci pada merge `feat-oxtarget-native-raycast`:
    - `server/src/cef/cef_bridge.inc` — registrasi event `oxtarget:raycastHit` (`Argument_String`).
    - `server/src/lifestyle/oxtarget_system.inc` — migrasi penuh ke Native 3D Collision Raycast + Model Registry (`OxTarget_AddModel`), penghapusan target area/tebakan radius fisik.
    - `server/src/economy/atm_system.inc` — dukungan ATM terverifikasi raycast (`OxTarget_IsNearVerifiedAtm`) & pembersihan label Payday.
    - `server/src/vehicles/veh_world_points.inc` — dukungan pompa SPBU terverifikasi raycast (`OxTarget_IsNearVerifiedSpbu`), hapus pickup melayang NPC Rental & Asuransi.
    - `server/src/world/world_dokter.inc` — hapus pickup melayang meja/NPC Dokter RS (interaksi via `ox_target` skin `274`).
    - Sistem handoff otomatis: `PROJECT_CONTEXT.md`, `.agent/rules/context-sync.md`, `AGENTS.md`.
- **`D:\gta\GTA SAMP ORI` (`Bent009/gta-clean-cef`, branch `main` — `f34e6e0`):**
  - `cef/client.dll` (`3,009,024` bytes, SHA-256 `BC47D87C...`) telah di-commit & di-push ke `origin/main` (working tree clean).
- **`D:\omp-cef-custom` (branch lokal `feat/kota-impian-custom` — `bb599aa`):**
  - Seluruh 17 file source C++ custom (`oxtarget_raycast.{cpp,hpp}`, `runtime.cpp`, `manager.*`, `app.cpp`, `wndproc.*`, `cursor_hook.*`, `scoreboard.cpp`, `renderer/main.cpp`, dll.) telah di-commit pada branch lokal (working tree clean).

### Changelog Ringkas
- **2026-12-03:** Implementasi Native 3D Collision Raycast `ox_target` (`CWorld::ProcessLineOfSight` + `OxTarget_AddModel`) pada `client.dll` & server Pawn, pembersihan pickup/ring objek fisik & NPC, pembuatan sistem handoff otomatis (`PROJECT_CONTEXT.md`, `.agent/rules/context-sync.md`, `AGENTS.md`), commit lokal `omp-cef-custom` (`bb599aa`), push `cef/client.dll` ke `gta-clean-cef` (`f34e6e0`), serta push & merge `feat-oxtarget-native-raycast` ke `main` di `server-samp-cef`.
- **2026-12-02:** Merge PR #2 (`feat-fivem-ui-pack`, `927f975` -> `75b6889`): upgrade `ox_target`, hitbox kendaraan per-bagian, aksi sesama player + fix gendong `X`, cuci batu polygon `E`, UI Asuransi bergaya Garasi + NPC, SPBU + Jerrycan + Progress Bar universal, Hotbar `TAB` auto-hide 3 detik, ID player HUD & overhead `ALT`, chatlog history, `/quit`; push custom `omp-cef` (`cc03653`) ke `Bent009/gta-clean-cef`.

### Next Steps / Pending Tasks
1. Pastikan file arsip GitHub Releases (`D:\gta\GTA SAMP ORI\_releases\cef-libcef.zip` & `modloader-skinns.zip`) sudah terunggah di Releases `Bent009/gta-clean-cef` bila dibutuhkan auto-updater launcher.
2. Sinkronkan manifest auto-updater Launcher Tauri v2 dengan SHA-256 `cef/client.dll` terbaru (`BC47D87C77F04DD5C4C5753A573847CF43955495BE9A9ED88011CA25A51A9449`) dan siapkan build release installer (`bundle.active`).
3. Lanjutkan pengembangan fitur gameplay tahap berikutnya sesuai roadmap (buat branch fitur baru dari `main`).
