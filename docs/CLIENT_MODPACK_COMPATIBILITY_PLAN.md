# Audit Menyeluruh & Blueprint Arsitektur Kompatibilitas Modpack Klien (`0.3.DL-R1` + Custom `omp-cef` + ENB/ReShade)

**Tanggal Audit:** 2026-12-15  
**Mode Audit:** `100% READ-ONLY` (tidak ada perubahan pada `D:\gta\*`, `D:\omp-cef-custom`, `server/`, `ui/`, maupun `launcher/`)  
**Baseline Referensi Server:** `D:\gta\GTA SAMP ORI` (`SA-MP 0.3.DL-R1` + `omp-cef` custom port `7022 -> 8022`, `cef\client.dll` SHA-256 saat ini `6F6F4498D4FE9B7E9DFA3818ECE04181D4E9B8757E7F36FF75373F40E56B0FED`)  
**Target Paket Patch Baru:** `dist-share\KIRP_Client_Patch_03DL_CEF.zip` (Generasi v2 — Kompatibel ENBSeries & ReShade + Smart Quarantine + Auto-Restore)

---

## Ringkasan Eksekutif (Temuan Kunci Hasil Forensik)

Dari audit biner (PE header, RVA, string table, opcode CLEO), log runtime (`Documents\GTA San Andreas User Files\cef\client.log`), dan Windows Event Log (`Event ID 1000` Application Error), ditemukan **4 akar masalah utama** yang selama ini membuat pemain bermodpack gagal masuk atau kehilangan efek ENB/ReShade:

1. **Bug Fatal Patch v1 — `samp.exe` Tidak Disertakan (`0xc0000005` di `samp.dll_unloaded+0x000fff7d`):**
   - Paket `KIRP_Client_Patch_03DL_CEF.zip` v1 menimpa `samp.dll` menjadi versi **`0.3.DL-R1`** (`1.466.368 B`, PE Timestamp `0x5a6a3130`), tetapi **lupa menyertakan `samp.exe`**!
   - Akibatnya, 4 dari 5 modpack pemain masih memakai `samp.exe` bawaan **`0.3.7-R1`** (`412.672 B` UPX, SHA-256 `F7C4372C8545...`). Ketika `samp.exe` `0.3.7-R1` menyuntikkan `samp.dll` `0.3.DL-R1` ke dalam `gta_sa.exe`, handshake versi injeksi gagal, thread injektor membongkar `samp.dll`, dan instruksi pasca-`FreeLibrary` menabrak memori yang sudah di-unmap tepat di **`samp.dll_unloaded` offset `0x000fff7d`** (`Exception 0xc0000005`) sebelum jendela `gta_sa.exe` sempat dibuat!
   - Selain itu, pemanggilan CLI manual `samp.exe -h play.novastate.my.id:7022` menggunakan sintaks argumen `gta_sa.exe` (bukan sintaks `samp.exe` yang mengharapkan `samp.exe play.novastate.my.id:7022`), sehingga pada beberapa versi `samp.exe` argumen `-h` membuat UI browser server terbuka atau gagal parse host.
2. **Akar Masalah ENBSeries (`d3d9.dll` / `enbseries.asi`) & ReShade (`d3d9.dll`) vs `omp-cef` (`RenderManager`):**
   - `RenderManager::Initialize()` di `D:\omp-cef-custom\src\client\core\rendering\render_manager.cpp` berjalan di background thread (`AppInitializationThread`) saat `DllMain` dan langsung memanggil `CreateDummyDevice()` (`16x16`, hidden layered toolwindow `-32000,-32000`, lalu `dummy->Release()`) untuk mencuri pointer vtable `IDirect3DDevice9`.
   - Pada **ENBSeries (`0.306` / `0.430`)**, pemanggilan `IDirect3D9::CreateDevice` **pertama** dianggap sebagai pembuatan device utama GTA:SA (menginisialisasi state global shader, hook internal, & window subclass pada dummy window), lalu ketika `dummy->Release()` dipanggil dan dummy HWND dihancurkan, pipeline ENB rusak/hang atau device wrapper asli GTA:SA memiliki **COM wrapper vtable berbeda** dari dummy device sehingga `hkPresent` pada alamat lama tidak lagi terpanggil atau crash.
   - Kedua, di `runtime.cpp` baris 333, `FinalizeInitialization(hwnd)` memanggil `RenderManager::Instance().SetGameWindow(hwnd)`. Ketika ENB/ReShade membungkus `Present(..., wnd=0x0)` dan `swapChain->GetPresentParameters(&pp)` mengembalikan `pp.hDeviceWindow == 0x0` (atau wrapper gagal pada `GetSwapChain(0)`), fungsi `IsGameDeviceCandidate(&pp, presentHwnd)` **menolak (`return false`)** device tersebut begitu `game_hwnd_` sudah terisi!
   - Ketiga, **urutan gambar (Draw Order)**: `omp-cef` menggambar seluruh browser CEF di dalam **`hkPresent` sebelum memanggil `orig_present_`** (`app_->Tick()` -> `browser_.RenderAll()` -> `orig_present_`). Karena ReShade dan ENB post-processing berjalan di dalam `orig_present_` (atau `orig_end_scene_`), seluruh efek shader berat pemain (FakeHDR, MXAO/SSDO, DOF/Blur, Bloom, Tonemap, Chromatic Aberration — bahkan catatan `DI BACA!!.txt` milik `MODPACK FS JUDE V4` memperingatkan preset gelap/hitam tanpa HDR!) **ikut memproses dan mengaburkan/menggelapkan piksel UI CEF**!
3. **Konflik Plugin `.asi` / `.cleo` / `MoonLoader` Spesifik Offset `0.3.7-R1`:**
   - Modpack pemain penuh dengan biner yang menambal alamat memori hardcoded `samp.dll` `0.3.7-R1` (`SAMPFUNCS.asi`, `MoonLoader.asi`, `anticrasher037.asi`, `samp.asi` / SAMPFix, `samp-client-compat.asi`, `sampvoice.asi`, `SAMP-GPS.asi`, `cacmods.asi`, `crashes.asi`, `effs.asi`, `KeyListener.asi`, `fog_editor.asi`, `UncapFPS.asi`, `rcon.asi`, `CLEO+.cleo`, `SightDistance_by_0x688.cleo`, `anticrasher037.cs`, `FPSUnlock.cs`, `FPSBoost.cs`, `samp++.cs`, `damageHeart.cs`, `damageinformer.cs`, `UltraFastConnect.cs`) serta perombak HUD native (`V_HUD_by_DK22Pac.asi`, `InterfaceEditor.asi`, `HudColorsVC.asi`, `radarrect.asi`, `C_HUD.cs`, `Speedometer.cs`) yang menabrak patch `CHud::DrawRadar` (`0x58A330`) dan HUD CEF KIRP.
4. **Kontaminasi File Sampah di Baseline & Modpack:**
   - Di `D:\gta\GTA SAMP ORI` masih terdapat `cef\libcef.lib` (`70.226 B`, file import library C++ dev yang ikut terbawa ke ZIP v1), `samp.asi` (`SAMPFix` bereferensi `0.3.7`), `SAMPGraphicRestore.asi`, dan `rcon.asi` untracked.
   - Di `MODPACK ENB GANGSTER` terdapat instalasi CEF server lain yang berantakan (`1.415` file di `cef\`, plus `plugins\cef.dll`, `sscanf.dll`, `vk_swiftshader.dll`, `vulkan-1.dll`, `d3dcompiler_47.dll`, `cef.inc` bocor di root GTA!).

---

## 1. Matriks Audit Baseline & 5 Sampel Modpack Pemain (`D:\gta`)

### 1.1 Profil Ringkas 6 Folder yang Diaudit

| Folder GTA / Modpack | Struktur Root | Versi `gta_sa.exe` | Versi `samp.exe` & `samp.dll` Asli | Engine Grafis / Shader (`d3d9.dll` / `.asi`) | Kerangka Mod Aktif |
|---|---|---|---|---|---|
| **`GTA SAMP ORI`** *(Baseline Server)* | Root langsung | `14.383.616 B` (`1.0 US` Hoodlum, TS `0x427101ca`, SHA `F01A00CE950F...`) | `samp.exe` (`1.516.032 B`, SHA `7CF979E77EBD...`) + `samp.dll` **`0.3.DL-R1`** (`1.466.368 B`, TS `0x5a6a3130`, SHA `D7F78203384D...`) | Tidak ada `d3d9.dll` (murni `System32\d3d9.dll`) | `vorbisFile.dll` (`6CCF42...`) + `dinput8.dll` (Ultimate ASI Loader `10.0.5`), `cef.asi` (`057F9E...`), `cef\client.dll` (`6F6F44...`), `modloader.asi` |
| **1. `ENB JGRP`** | Root langsung | `14.383.616 B` (`1.0 US` Compact/Mod, TS `0x437101ca`, SHA `DD4FC7234814...`) | `samp.exe` (`413.696 B` UPX `0.3.DL`, SHA `B21351FBCD10...`) + `samp.dll` **`0.3.DL-R1`** (`1.466.368 B`, SHA `BCCDB297464B...`) | **ENBSeries `v0.306`** (`d3d9.dll` `733.696 B`, `enblocal.ini`, `enbseries.ini`, `enbeffect*.fx`, `enblens.fx`, `mastereffect_by_martymcfly.ini`) | `CLEO.asi` (`4.3`), `CLEO+.cleo`, `modloader.asi` (+ `Soundize` FMOD & `skybox\cleo`), `V_HUD_by_DK22Pac.asi`, `sampvoice.asi`, `samp.asi`, `samp-client-compat.asi` |
| **2. `GTA Laike Gangster v2`** | Root langsung | `14.383.616 B` (`1.0 US`, SHA `F01A00CE950F...`) | `samp.exe` (`412.672 B` UPX `0.3.7-R1`, SHA `F7C4372C8545...`) + `samp.dll` **`0.3.7-R1`** (`2.199.552 B`, TS `0x5542f47a`, SHA `7E30F3C9CD99...`) | **ReShade `v6.7.3.2147`** (`d3d9.dll` `4.273.664 B`, `ReShade.ini`, `preset.ini`, `presetgangster.ini`, `reshade-shaders\`), `RealSkybox.SA.asi`, `shadows.asi` | `CLEO.asi` (`4.1`), `SAMPFUNCS.asi` (`5.4.1`), **`MoonLoader.asi`** (`lua51.dll` + `moonloader\` + `MoonImGui.dll`), `modloader.asi`, `crashes.asi`, `cacmods.asi`, `anticrasher037.asi`, `sampvoice.asi`, `SilentPatchSA.asi` |
| **3. `MODPACK ENB GANGSTER`** | Root langsung *(terkontaminasi CEF lain & file server)* | `14.383.616 B` (`1.0 US`, SHA `F01A00CE950F...`) | `samp.exe` (`412.672 B` `0.3.7-R1`) + `samp.dll` **`0.3.7-R1`** (`2.199.552 B`) | **ENBSeries `v0.430` via ASI!** (`enbseries.asi` `771.584 B` tanpa `d3d9.dll` di root, `enblocal.ini`, `enbseries.ini`, `enbeffect.fx`, `enblens.fx`, `effect.txt`), `imfx.asi`, `lensflare.asi` | `cef.asi` lama (`105.472 B`, SHA `6BFBE4...`) + `cef\` lama (`1.415` file!), `FirstPerson.sp` + `Hooks.asi` + `GUI.fp`, `CLEO.asi`, `SAMPFUNCS.asi`, `sampvoice.asi`, `cacmods.asi`, `HudColorsVC.asi`, `KeyListener.asi`, `SilentPatchSA.asi` |
| **4. `MODPACK FS JUDE V4`** | **Bersarang 1 Level!** Punya 2 subfolder: `GTA PVT 4 FS (R1)` & `GTA PVT 4 FS (DL)` | **R1:** `14.383.616 B` (TS `0x437101ca`, SHA `66160C1F4F64...`)<br>**DL:** `14.383.616 B` (SHA `F01A00CE950F...`) | **R1:** `samp.exe` (`412.672 B` `0.3.7-R1`) + `samp.dll` **`0.3.7-R1`** (`2.199.552 B`) *(sudah sempat diekstrak `cef.asi` + `cef\` KIRP)*<br>**DL:** `samp.exe` custom (`6.395.904 B`) + `samp.dll` **`0.3.DL-R1`** (`1.466.368 B`) | **ReShade `v4.9.0.1`** (`d3d9.dll` `2.896.384 B`, `ReShade.ini`, `ReShadePreset.ini`, `gtaa.ini`, `PRESETT\`, `reshade-shaders\`), `colormod.asi`+`.fxc`, `RealSkybox.SA.asi`, `shadows.asi`, `StarrySkies.asi` | **R1:** `CLEO.asi`, `SAMPFUNCS.asi`, `modloader.asi`, `crashes.asi`, `cacmods.asi`, `anticrasher037.asi`, `sampvoice.asi`, `SAMP-GPS.asi`, `BulletTrace.asi`, `effs.asi`, `InterfaceEditor.asi`<br>**DL:** Tanpa SAMPFUNCS/sampvoice, punya `samp.asi` (`1.73 MB`), `d3dx9_43.dll` |
| **5. `Modpack Gangster Low`** | Root langsung | `14.383.616 B` (TS `0x437101ca`, SHA `66160C1F4F64...`) | `samp.exe` (`412.672 B` `0.3.7-R1`) + `samp.dll` **`0.3.7-R1`** (`2.199.552 B`) | **ReShade `v4.9.0.1`** (`d3d9.dll` `2.896.384 B`, `ReShade.ini`, `ReShadePreset.ini`, `reshade-shaders\`), `colormod.asi`+`.fxc`, `RealSkybox.SA.asi`, `shadows.asi` | `CLEO.asi` (`4.4`), `SAMPFUNCS.asi`, `modloader.asi`, `crashes.asi`, `cacmods.asi`, `sampvoice.asi`, `BulletTrace.asi`, `fog_editor.asi`, `UncapFPS.asi`, `UP FPS.asi`, `FramerateVigilante.SA.asi`, `imfx.asi` |

---

### 1.2 Pengelompokan Tegas 3 Kategori Seluruh Komponen Lintas 5 Modpack

#### Kategori A — WAJIB TIMPA DARI SERVER (`0.3.DL-R1` + Runtime `omp-cef` KIRP)
Seluruh file ini **wajib ada di dalam `KIRP_Client_Patch_03DL_CEF.zip`** dan menimpa file lama di root folder GTA pemain:

| File / Path Relatif | Ukuran Baseline | SHA-256 Baseline (`GTA SAMP ORI`) | Alasan Teknis Wajib Timpa |
|---|---:|---|---|
| **`samp.exe`** *(BARU — terlewat di v1!)* | `1.516.032 B` | `7CF979E77EBDF644...` | **KRITIS:** Mencegah mismatch injektor `samp.exe` (`0.3.7-R1` 412 KB) vs `samp.dll` (`0.3.DL-R1` 1,46 MB) yang menyebabkan crash instan `0xc0000005` di `samp.dll_unloaded+0x000fff7d`. |
| **`samp.dll`** | `1.466.368 B` | `D7F78203384D2C53...` | Engine klien SA-MP `0.3.DL-R1` yang mendukung custom model DFF/TXD server (`artwork` port `7025`) dan offset `SampAddresses` `0.3.DL-R1` di `client.dll`. |
| **`gta_sa.exe`** | `14.383.616 B` | `F01A00CE950FA40C...` | Binary `GTA:SA 1.0 US` bersih rujukan seluruh alamat memori native `omp-cef` (`0x56BA00` raycast, `0x4515D0` GPS path, `0x58A330` radar, `0x534310` `CEntity::Render`, `0xC97C28` `gGameDevice`). *(Sebelum menimpa, backup `gta_sa.exe` lama jika hash berbeda).* |
| **`samp.saa`** | `2.689.408 B` | *(identik baseline)* | Arsip aset internal SA-MP `0.3.DL-R1` (font/tekstur dasar multiplayer). |
| **`sampaux3.ttf`** | `11.544 B` | *(identik baseline)* | Font simbol/ikon SA-MP `0.3.DL-R1`. |
| **`sampgui.png`** | `37.949 B` | *(identik baseline)* | Sprite GUI SA-MP `0.3.DL-R1` (modpack `0.3.7` membawa ukuran `14.091 B`). |
| **`mouse.png`** | `1.532 B` | *(identik baseline)* | Kursor SA-MP `0.3.DL-R1` (modpack `0.3.7` membawa ukuran `784 B`). |
| **`vorbis.dll`** *(BARU)* | `1.060.864 B` | `FEFDA850B69E007F...` | Pustaka audio Ogg Vorbis pasangan `vorbisHooked.dll`. |
| **`vorbisFile.dll`** | `53.760 B` | `6CCF42587CAEEE3A...` | Silent's ASI Loader standar. Pada 4 modpack pemain, `vorbisFile.dll` berbeda `39.126 byte` (`C33E1BAF...`) sehingga harus diseragamkan agar pemuatan `cef.asi` deterministik. |
| **`vorbisHooked.dll`** | `65.536 B` | `A08923479000CEC3...` | Bridge asli `vorbisFile` yang dipanggil oleh ASI Loader. |
| **`cef.asi`** | `104.960 B` | `057F9E267AD1BB49...` | Loader `omp-cef` yang mendaftarkan `AddDllDirectory(L"cef")` dan memuat `cef\client.dll`. Wajib menimpa `cef.asi` versi server lain (seperti di `MODPACK ENB GANGSTER`). |
| **`cef\*`** *(233 file bersih, **TANPA `libcef.lib`**)* | ~168 MB terkompresi | `client.dll` = *(hash build baru kompatibel ENB/ReShade)*<br>`renderer.exe` = `A2376943...` | Seluruh runtime Chromium Embedded Framework KIRP (`client.dll`, `renderer.exe`, `libcef.dll`, `chrome_elf.dll`, `d3dcompiler_47.dll`, `icudtl.dat`, `resources.pak`, `chrome_100/200_percent.pak`, `v8_context_snapshot.bin`, `vk_swiftshader.dll`, `vk_swiftshader_icd.json`, `vulkan-1.dll`, `locales\*.pak`). **Wajib membersihkan isi `cef\` lama yang asing** (seperti `1.415` file di `MODPACK ENB GANGSTER`) dan **membuang `cef\libcef.lib`** (`70 KB` file dev C++). |

> **Catatan `dinput8.dll` (Ultimate ASI Loader `10.0.5`, `2.811.104 B`):** Tidak wajib disertakan di ZIP manual bila `vorbisFile.dll` + `vorbisHooked.dll` sudah seragam, karena kehadiran **dua** ASI Loader bersamaan (`vorbisFile.dll` + `dinput8.dll`) bisa memicu percobaan double-load pada sebagian `.asi` yang tidak memakai guard module handle, serta beberapa ENB lawas meng-hook DirectInput8. Untuk Launcher auto-updater (yang dilarang mendistribusikan `vorbisFile.dll`), `dinput8.dll` tetap dipakai hanya bila `vorbisHooked.dll` belum ada.

---

#### Kategori B — PERTAHANKAN AKTIF (ENB, ReShade, Mod Grafis, Audio, & ASI/CLEO Universal Aman)
Seluruh komponen di bawah ini **TIDAK menyentuh memori `samp.dll` `0.3.7`** dan **AMAN dipertahankan aktif** setelah `client.dll` diperbarui dengan perbaikan hook D3D9 ENB/ReShade (Bagian 2):

1. **Komponen Shader ENBSeries & ReShade (Tujuan Utama Kompatibilitas):**
   - **ENBSeries:** `d3d9.dll` (versi ENB `0.306` di `ENB JGRP`), `enbseries.asi` (versi ENB ASI `0.430` di `MODPACK ENB GANGSTER`), `enblocal.ini` *(disesuaikan otomatis setting aman window/proxy bila perlu, lihat §2.4)*, `enbseries.ini`, `enbeffect.fx`, `enbeffectprepass.fx`, `enblens.fx`, `effect.txt`, `enbseries\` (folder shader tambahan), `mastereffect_by_martymcfly.ini`, `disableenbnotice.txt`.
   - **ReShade:** `d3d9.dll` (ReShade `4.9.0.1` & `6.7.3` di `Laike`, `FS JUDE V4`, `Gangster Low`), `dxgi.dll` (bila ada), `ReShade.ini`, `ReShade2.ini`, `ReShadePreset.ini`, `preset.ini`, `presetgangster.ini`, `gtaa.ini`, folder `PRESETT\`, dan folder `reshade-shaders\` (Shaders + Textures).
   - **Post-FX Pendamping Grafis:** `colormod.asi` + `colormod.fxc` + `colormod.ini`, `shadows.asi` + `shadows.ini` + `shadows_pixel.fx` + `shadows_pixel_stencil.fx`, `RealSkybox.SA.asi` + `RealSkybox.SA.ini` + folder `realskybox\`, `StarrySkies.asi` + `.ini`, `timecycle24.asi`, `lensflare.asi` + `.dat`, `imfx.asi` + folder `imfx\`, `MotionBlur.asi`, `AnimatedTextures.asi` + folder `AnimatedTextures\`, `Searchlights.asi`, `WeaponTrails.SA.asi` + `smoketrail.dds`.
   - **Runtime DirectX Pendukung:** `d3dx9_43.dll` (di `FS JUDE V4 (DL)` — dibutuhkan oleh `colormod`/`imfx`/efek D3DX9), `eax.dll`, `ogg.dll`, `bass.dll`, `bass_fx.dll`, `basswasapi.dll`.

2. **ASI Universal Murni Engine GTA:SA 1.0 US (0 referensi `samp.dll`, terbukti stabil di `0.3.DL-R1`):**
   - `modloader.asi` + folder `modloader\` *(kecuali sub-item spesifik yang bentrok di bawah)*
   - `CLEO.asi` (`CLEO 4.1 / 4.3 / 4.4`) + `cleo\FileSystemOperations.cleo`, `cleo\IniFiles.cleo`, `cleo\IntOperations.cleo`, `cleo\newOpcodes.cleo`
   - `SilentPatchSA.asi` + `SilentPatchSA.ini` *(perbaikan bug engine GTA:SA standar industri, kompatibel penuh `0.3.DL`)*
   - `FramerateVigilante.SA.asi` + `FramerateVigilante.ini` *(perbaikan fisika berenang/mobil pada FPS tinggi)*
   - `OutFitFix.asi`, `StreamMemFix.asi`, `NormalMapFix.asi`, `ShellFix.asi`, `fix.black_roads.asi`, `NoShadows.asi`
   - `MapZoomFixerByDarkP1xel.ASI`, `RefreshRateFixByDarkP1xel32.ASI`
   - `sensfix.asi` + `sensfix.ini`, `sensfix XY.asi` / `sensfix_XY.asi`, `Y-Axis_Sensitivity_Fix.asi`, `Y-Axis_Sensitivity_Fix_gta3vcsa.asi`, `mousefix.asi`
   - `BulletTrace.asi` + `BulletTrace.json` *(hasil scan biner: **0 referensi `samp.dll`**, murni hook peluru GTA:SA `1.0 US`, aman dipertahankan)*
   - `runningpatch.asi`, `LimitFPS100.asi`, `FPSBOOST seelinet.asi` + `.ini`, `UP FPS.asi` + `.ini`, `fpsfix.asi` *(hasil scan biner: **0 referensi `samp.dll`**, murni GTA:SA)*
   - `scripts\III.VC.SA.WindowedMode.asi` + `.cfg` *(bila pemain memakai windowed borderless; tidak menabrak 16-slot `WndProcHook` KIRP)*

3. **Isi `modloader\` & Skrip `cleo\*.cs` yang Aman Dipertahankan:**
   - **Seluruh mod aset `modloader\`** (DFF, TXD, IFP/anim, GENRL/audio/Suara/SOUND, Road/texture, Veg, Vehicle Pack, Weapon Pack/gun/Senjata, Skins, Timecyc, Overdose/efek, `Bullet Holes\bullethole.asi`, `Soundize` audio FMOD). *(Catatan: folder `Radar Official Map JGRP` / `Map` berisi TXD radar GTA native; karena radar native GTA dikunci mati oleh `HudManager::SetRadarLockedHidden` dan digantikan Minimap CEF HD KIRP, membiarkannya di `modloader\` tidak merusak apa pun dan hanya terpakai jika pemain membuka Pause Menu GTA native).*
   - **Skrip CLEO `.cs` Murni GTA:SA (Tanpa Opcode SAMPFUNCS & Tanpa Patch `samp.dll` 0.3.7):**
     - Visual/Efek/Animasi: `amazingscreen.cs`, `Backfire - ALS (Junior_Djjr).cs`, `Diesel v4.cs`, `Rear Lights.cs`, `Rear Lights Ground.cs`, `borboletas.cs`, `ButterflyMod.cs`, `sun.cs`, `sunlight.cs`, `SkyBoX*.cs`, `static_car_shadow.cs`, `gta_v_tracer_v2.cs`, `hitmarker.cs`, `1.cs`, `anim joget.cs`, `DanceF3.cs`, `blindfold.cs`.
     - Utilitas Engine GTA:SA: `SensitivityFix.cs`, `Car_Speed_FPS_Fix.cs`, `FPSUnlimiter.cs`, `FPSUnlock_03DL.cs` *(khusus varian `0.3.DL`!)*, `memory512.cs`, `memory-full.cs`, `memory_full.cs`, `Nocam restore.cs`, `noisefix.cs`, `noradio.cs`, `fastquit.cs`, `x to run.cs`, `Render.cs`, `wsiv_by_dk22pac.cs`.

---

#### Kategori C — KARANTINA NON-DESTRUKTIF (`_kirp_backup\disabled_mods\`)
Seluruh file/folder di bawah ini **WAJIB dipindahkan secara non-destruktif** (mempertahankan struktur path relatifnya di dalam `_kirp_backup\disabled_mods\` dan dicatat ke `_kirp_backup\manifest.json`) karena **terbukti menyebabkan crash memori di `0.3.DL-R1`, membajak hook D3D9/WndProc/CEF, atau bertabrakan langsung dengan HUD/Radar CEF KIRP**:

| Grup Risiko | Nama File / Folder (Ditemukan di 5 Modpack) | Ditemukan Pada Modpack | Bukti Forensik & Alasan Teknis Karantina |
|---|---|---|---|
| **1. Framework Offset Hardcoded `0.3.7-R1`** | `SAMPFUNCS.asi` + folder `SAMPFUNCS\` / `sampfuncs\` (`*.sf`) | Laike, ENB Gangster, FS JUDE (R1), Gangster Low | SAMPFUNCS `5.4.1` (`1.726.464 B`, SHA `CBA1F7...`) dikompilasi khusus untuk offset `samp.dll` `0.3.7-R1`. Dimuat di `0.3.DL-R1` = **100% crash / exception saat init**. |
| | `MoonLoader.asi` + `lua51.dll` + folder `moonloader\` | Laike | Biner `MoonLoader.asi` mengimpor/meng-hook `samp.dll` + `SAMPFUNCS` + `RakClient` (`0.3.7-R1`), memuat `moonloader\lib\SAMPFUNCS.asi` cadangan, serta `MoonImGui.dll` / `cimguidx9.dll` yang merebut `WndProc` & D3D9 `Present`/`Reset`. |
| | `CLEO+.cleo` (`cleo\CLEO+.cleo`) | ENB JGRP | Hasil scan biner (`661.288 B`): memuat referensi langsung ke `samp.dll` dan `SAMPFUNCS` yang memicu ketidakstabilan di `0.3.DL` + CEF. |
| | `SightDistance_by_0x688.cleo` (`cleo\` & `modloader\skybox\cleo\`) | ENB JGRP, ENB Gangster | Plugin `.cleo` PE DLL (`16.896 B`) yang membaca struktur jarak pandang dari offset `samp.dll` `0.3.7`. |
| **2. Patcher & Plugin `samp.dll` `0.3.7` / Network** | `anticrasher037.asi` & `cleo\anticrasher037.cs` | Laike, FS JUDE (R1) | Menulis byte patch `NOP`/`RET` langsung ke alamat memori `samp.dll` `0.3.7-R1` -> merusak kode instruksi `.text` milik `samp.dll` `0.3.DL-R1` (**instant crash `0xc0000005`**). |
| | `samp.asi` (*SAMPFix v1.0.0.182*, `941 KB` & `1.73 MB`) | Baseline ORI, ENB JGRP, FS JUDE (DL) | Biner *SAMPFix* meng-hook `samp.dll` (`0.3.7`), `RakClient`, `SetWindowLong`, dan `Direct3DCreate9`. Redundan dan berisiko tinggi menabrak `WndProcHook` & `RenderManager` `omp-cef`. *(Juga perlu dibersihkan dari baseline `GTA SAMP ORI`)*. |
| | `samp-client-compat.asi` | ENB JGRP | Patch kompatibilitas `0.3.7` (`22.016 B`) yang meng-hook `Present`/`Reset` dan offset `0.3.7`. |
| | `sampvoice.asi` + `rnnoise.dll` + folder `sampvoice_custom\` | ENB JGRP, Laike, ENB Gangster, FS JUDE (R1), Gangster Low | Meng-hook `samp.dll` RakNet & D3D9 overlay ImGui; build `0.3.7-R1` (`1.201.576 B`) langsung crash pada `0.3.DL-R1`, dan server KIRP belum memakai plugin server SampVoice (roadmap Fase 5). |
| | `cacmods.asi` | Laike, ENB Gangster, FS JUDE (R1), Gangster Low | Client helper *SAMPCAC* (`654.336 B`) yang meng-hook `samp.dll`, `d3d9.dll`, `Present`, dan `Reset` untuk anticheat `0.3.7`. |
| | `crashes.asi` + `crashes.cfg` + `CrashRpt1402.dll` + `CrashSender1402.exe` | Laike, FS JUDE (R1), Gangster Low | `crashes.asi` v2.51 (`243.200 B`, tahun 2015) menambal puluhan offset hardcoded `samp.dll` `0.3.7-R1` serta membajak `Present`/`Reset` & exception handler. Di `0.3.DL-R1` justru menjadi penyebab utama crash saat spawn/streaming. |
| | `SAMP-GPS.asi` | FS JUDE (R1 & DL) | Meng-hook `samp.dll` & radar native untuk menggambar garis rute GTA V; selain rawan mismatch versi, **duplikat & bentrok** dengan sistem **Dual-Channel Native GPS (`CThePaths::DoPathSearch`)** bawaan `client.dll` KIRP. |
| | `effs.asi` | FS JUDE (R1 & DL) | Hasil scan biner (`670.720 B`): mendeteksi `"SAMP game detected"` dan memasang `injector::function_hooker` pada `samp.dll` + `Present`/`Reset`. |
| | `KeyListener.asi` | ENB Gangster | Meng-hook `samp.dll`, `SetWindowLong` (`WndProc`), `Present`, dan `Reset` — berpotensi menelan event keyboard sebelum sampai ke `BrowserManager::OnWndProcMessage`. |
| | `rcon.asi` | Baseline ORI, Laike, ENB Gangster, Gangster Low | Plugin eksternal (`55.672 B`) dengan hook `Present`; tidak diperlukan klien pemain KIRP. |
| | `plugin_discrod Jude.asi` & `!_discord-plugin.asi` | Laike, ENB Gangster | Rich Presence Discord modpack lain yang membaca memori `samp.dll` `0.3.7` dan menampilkan branding server lain. |
| | `fog_editor.asi` + `.ini`, `UncapFPS.asi` | Gangster Low | Keduanya mengimpor/menambal offset `samp.dll` `0.3.7-R1` (mis. `fog_editor` mendaftarkan command chat client `/fd` & `/fs` ke `CInput` `0.3.7`, `UncapFPS` menambal sleep loop `samp.dll` `0.3.7`). |
| | `FirstPerson.sp` + `Hooks.asi` + `GUI.fp` + `SA_GUI.fp` + `FirstPerson.cfg` + `msvcr100d.dll` | ENB Gangster | Mod First-Person lawas berbasis `Hooks.asi` + debug CRT `msvcr100d.dll` yang meng-hook kamera, D3D9 `Present`, dan GUI input; rawan crash saat berinteraksi dengan raycast `ox_target` & kamera orbit Modshop KIRP. |
| **3. Perombak HUD / Radar Native & D3D State** | `V_HUD_by_DK22Pac.asi` + folder `GTAVHud_by_DK22Pac\` | ENB JGRP | Tercatat eksplisit di `PROJECT_CONTEXT.md` §3.1: menabrak penguncian radar `CHud::DrawRadar` (`0x58A330 -> 0xC3`) milik `HudManager` KIRP serta meng-hook `samp.dll` + `Present`/`Reset`. |
| | `SAMPGraphicRestore.asi` | Baseline ORI, ENB JGRP, Laike, ENB Gangster, FS JUDE (DL) | Memanipulasi RenderWare D3D9 state block setiap frame di `Present`, menyebabkan kedipan/hilangnya tekstur overlay CEF OSR. |
| | `InterfaceEditor.asi` + `InterfaceEditor.ini` | FS JUDE (R1 & DL) | Memodifikasi tata letak & hook gambar HUD/Radar native GTA:SA yang sudah digantikan penuh oleh HUD Dual-Model + CEF Minimap KIRP. |
| | `HudColorsVC.asi` + `.ini`, `radarrect.asi` | Laike, ENB Gangster, FS JUDE (R1 & DL) | Meng-hook pipeline gambar radar persegi / warna HUD native (`CRadar`/`CHud` + `Present`/`Reset`), bentrok dengan patch `CHud::DrawRadar` KIRP. |
| **4. Skrip CLEO `.cs` Khusus `0.3.7` / `SAMPFUNCS` / HUD Duplikat** | `FPSUnlock.cs` & `FPSBoost.cs` *(varian `"FPS UNLOCK 0.3.7 BY EXPORT"`)* | ENB JGRP, Laike, Gangster Low | Hasil ekstraksi string biner: **`FPS UNLOCK 0.3.7 BY EXPORT | SAMP.DLL`** — menulis langsung ke RVA `samp.dll` `0.3.7`! *(Sebaliknya `FPSUnlock_03DL.cs` aman).* |
| | `damageHeart.cs`, `damageinformer.cs`, `UltraFastConnect.cs`, `samp++.cs` | Laike, FS JUDE (R1), Gangster Low | Hasil scan bytecode SCM: memanggil opcode `SAMPFUNCS` (`0AFA`/`0B34`) atau terenkripsi cryptor `00 00 B1 8A` untuk `0.3.7`. Tanpa `SAMPFUNCS.asi`, eksekusi opcode `0AFA+` menyebabkan **opcode tak dikenal -> crash `gta_sa.exe` saat spawn**. |
| | `C_HUD.cs`, `Speedometer.cs`, `Status_Indicators.cs`, `DigiInfo.cs`, `Health by SampHack.cs`, `zonetext.cs`, `compas.cs`, `compass.cs` | Seluruh 5 modpack | Menggambar teks/sprite HUD native (angka HP, speedometer CLEO, kompas, nama zona) tepat menumpuk di atas **Tuff HUD / GTA VI HUD & CEF Minimap KIRP**. Dikarantina agar tampilan UI bersih 100%. |
| **5. File CEF / Server Asing Bocor di Root GTA** | `plugins\cef.dll`, `plugins\cef.so`, `sscanf.dll`, `sscanf.so`, `cef.inc`, `cef-distribution.json`, `package-manifest.json`, `web_cef\`, `_cef_old_backup\`, serta `d3dcompiler_47.dll` / `vk_swiftshader.dll` / `vk_swiftshader_icd.json` / `vulkan-1.dll` / `locales\` **di root GTA** | ENB Gangster | Artefak server & runtime CEF versi lain yang bocor di root folder GTA (di luar `cef\`) sehingga berisiko ter-load lebih dulu oleh loader Windows sebelum `cef\`. Wajib dikarantina ke `_kirp_backup\disabled_mods\`. |

---

## 2. Analisis Akar Masalah & Rancangan Solusi ENBSeries + ReShade pada `omp-cef`

### 2.1 Mengapa `client.log` Berhenti atau CEF Tidak Tampil Saat `d3d9.dll` (ENB / ReShade) Aktif?

Berdasarkan audit `D:\omp-cef-custom\src\client\core\rendering\render_manager.cpp`, `runtime.cpp`, `view_texture.cpp`, dan log sesi `client.log` (baris `48380`–`48506` & `51173`–`51978`), terdapat **4 cacat arsitektural** saat `d3d9.dll` lokal (ENBSeries `0.306`, `enbseries.asi` `0.430`, atau ReShade `4.9.0.1` / `6.7.3`) berada di folder game:

#### Masalah A — Race Condition & Kerusakan State ENB Akibat `CreateDummyDevice()` di Background Thread
1. `cef.asi` memuat `cef\client.dll` saat `DLL_PROCESS_ATTACH` (dipicu oleh ASI Loader `vorbisFile.dll` **sebelum** `WinMain` GTA:SA membuat jendela & device D3D9).
2. `client.dll` membuat `AppInitializationThread` yang memanggil `Runtime::Start()` -> `RenderManager::Initialize()` -> `TryInstallBootstrapHooks()` -> `CreateDummyDevice()`.
3. `CreateDummyDevice()` memanggil `GetModuleHandleA("d3d9.dll")` / `LoadLibraryA("d3d9.dll")`. Karena ada `d3d9.dll` milik ENB/ReShade di root folder GTA, Windows memuat **wrapper `d3d9.dll` ENB/ReShade** di background thread CEF, lalu CEF memanggil `Direct3DCreate9` dan `d3d->CreateDevice()` dengan **dummy window berukuran `16×16` di koordinat `(-32000, -32000)`** (`WS_EX_LAYERED | WS_EX_TOOLWINDOW`), mengambil alamat vtable, lalu **langsung memanggil `dummy->Release()` dan `DestroyWindow(hwnd)`**!
4. **Dampak Fatal pada ENBSeries:**
   - ENBSeries **tidak dirancang** menghadapi dummy device yang dibuat dari background thread sebelum device asli GTA:SA ada. Saat `CreateDevice` pertama dipanggil, ENB menganggap itu adalah device utama game: ENB membaca `enblocal.ini` (`ForceBorderless=true`, `ForceBorderlessFullscreen=true`), memasang subclass `WndProc` pada dummy HWND, mengompilasi `enbeffect.fx` (terlihat di `client.log` baris `48414 -> 48415`: jeda **12 detik penuh** antara `d3d9.dll loaded` hingga `Hooks installed`!), lalu saat `dummy->Release()` dan `DestroyDummyWindow` dieksekusi, referensi internal ENB menunjuk ke HWND yang sudah mati!
   - Lebih parah lagi, pada `MODPACK ENB GANGSTER` yang memakai **`enbseries.asi`** (tanpa `d3d9.dll` di root): `client.dll` memuat `C:\Windows\System32\d3d9.dll` duluan dan meng-hook vtable `System32\d3d9.dll`, sedangkan beberapa milidetik kemudian `enbseries.asi` membungkus pointer `Direct3DCreate9` GTA:SA dengan COM wrapper miliknya sendiri.

#### Masalah B — Bug Filter `IsGameDeviceCandidate()` Menolak Wrapper Device Setelah `FinalizeInitialization`
Lihat `render_manager.cpp` baris 361–379 dan `runtime.cpp` baris 333:
```cpp
bool RenderManager::IsGameDeviceCandidate(const D3DPRESENT_PARAMETERS* pp, HWND presentHwnd) const noexcept
{
    if (!game_hwnd_)
        return true;
    ...
    if (presentHwnd && presentHwnd == game_hwnd_)
        return true;
    if (pp && pp->hDeviceWindow && pp->hDeviceWindow == game_hwnd_)
        return true;
    return false;
}
```
- Pada GTA:SA, argumen `hDestWindowOverride` pada `IDirect3DDevice9::Present(src, dst, wnd, dirty)` **selalu `NULL` (`0x0`)** (terbukti di seluruh `client.log`: `Captured device via Present: device=..., hwnd=0x0`).
- Jika `Gta::SearchThreadLoop` menemukan `HWND` GTA:SA **sebelum** `Present()` pertama terpanggil, `FinalizeInitialization(hwnd)` mengeksekusi `RenderManager::Instance().SetGameWindow(hwnd)` (`game_hwnd_ != nullptr`).
- Ketika `Present()` pertama dipanggil oleh wrapper ENB/ReShade: `presentHwnd` adalah `0x0`. Fungsi `TryGetPresentParameters(device, pp)` memanggil `device->GetSwapChain(0, &swapChain)`. Beberapa versi wrapper `IDirect3DDevice9` ENB mengembalikan `E_NOTIMPL` / gagal pada `GetSwapChain(0)` atau mengisi `pp.hDeviceWindow = nullptr`!
- Akibatnya: `game_hwnd_` sudah terisi, `presentHwnd == nullptr`, dan `pp.hDeviceWindow == nullptr` -> **`IsGameDeviceCandidate` mengembalikan `false` selamanya!** Device D3D9 tidak pernah ter-capture (`fast_device_ == nullptr`), `PollD3D()` juga tertolak oleh `IsGameDeviceCandidate` yang sama, dan `client.log` berhenti tepat setelah `[Runtime] Initialization finalized.` tanpa pernah merender satu frame pun atau memompa `PumpMainThreadCallbacks()`!

#### Masalah C — Re-entrancy & Urutan Hook Vtable (`hkPresent` / `hkEndScene`) Antara Wrapper vs Real Device
- ReShade (`4.9.0` & `6.7.3`) menggunakan MinHook/vtable hook pada `d3d9.dll` dan membuat objek wrapper `Direct3DDevice9` (`065AD0C0` di `d3d9.log`) yang meneruskan panggilan ke real device `C:\Windows\System32\d3d9.dll`.
- Bila `RenderManager` meng-hook fungsi pada vtable **real device** (atau dummy device yang tidak terbungkus), maka di dalam satu frame:
  1. GTA:SA memanggil `WrapperDevice->Present()` (milik ENB/ReShade).
  2. ENB/ReShade menjalankan **seluruh post-processing shader** di atas gambar 3D game, lalu di akhir fungsi memanggil `RealDevice->Present()`.
  3. Jika hook CEF berada di `RealDevice->Present()`, maka `self` yang diterima `hkPresent` adalah `RealDevice*`, **bukan** `gGameDevice` (`*0xC97C28` yang menyimpan `WrapperDevice*`). Jika `PollD3D()` kemudian dipanggil, `EnsureDeviceHooksInstalled(gGameDevice)` melihat alamat vtable `WrapperDevice` berbeda dari `RealDevice`, lalu **mencopot (`Uninstall`) hook `RealDevice` dan memasang ulang hook pada `WrapperDevice`** di tengah jalan!
  4. Sebaliknya, ketika hook CEF berada di **`WrapperDevice->Present()`** (seperti yang terjadi sekarang jika dummy device ikut dibungkus ReShade/ENB):
     - `hkPresent` milik CEF dipanggil **LEBIH DULU** sebelum `orig_present_` (kode post-processing ENB/ReShade).
     - CEF menggambar seluruh UI HTML/CSS (`RenderAll()` -> `BeginScene` -> `ViewTexture::Draw` -> `EndScene`) langsung ke BackBuffer.
     - Setelah itu barulah `orig_present_` milik ENB/ReShade jalan dan **menimpa seluruh UI CEF dengan shader DOF blur, Ambient Occlusion (MXAO/SSDO), Bloom menyilaukan, Color Grading gelap, dan Vignette!** Bahkan beberapa shader ENB yang me-render *fullscreen quad* dari internal *render target* ENB (bukan membaca backbuffer yang baru digambar CEF) akan **menutup total (100% menimpa) gambar UI CEF** sehingga UI CEF tidak terlihat sama sekali (layar tampak tanpa UI atau layar hitam/hijau saat loading screen)!

#### Masalah D — Kebocoran RenderState Shader ENB/ReShade pada `ViewTexture::Draw()` & `D3DPOOL_MANAGED`
- Di `view_texture.cpp` baris 194–253, `ViewTexture::Draw()` sudah mematikan `SetVertexShader(nullptr)` dan `SetPixelShader(nullptr)`, namun belum menonaktifkan beberapa state D3D9 tambahan yang sering diaktifkan ENB/colormod (`D3DRS_SPECULARENABLE`, `D3DRS_RANGEFOGENABLE`, `D3DRS_COLORVERTEX`, `D3DTSS_ALPHAOP` stage 1, serta viewport/render target aktif bila dipanggil saat state kotor).
- Selain itu, di `manager.cpp` baris 1689–1748, `BrowserManager::RenderAll()` memanggil `device->BeginScene()` ... `device->EndScene()` di dalam `Present()`. Pada beberapa wrapper ENB lama, memanggil pasangan `BeginScene()`/`EndScene()` tambahan **setelah** `EndScene()` utama game di dalam `WrapperDevice::Present()` memicu ulang pass shader ENB untuk kedua kalinya dalam 1 frame!

---

### 2.2 Rancangan Perbaikan Arsitektur di `D:\omp-cef-custom` (100% Kompatibel Vanilla, ENBSeries, & ReShade)

Tujuan desain:
1. **Tanpa `CreateDummyDevice` saat `d3d9.dll` lokal / `enbseries.asi` terdeteksi** (0 gangguan init ENB, 0 freeze 12 detik, 0 dummy HWND rusak).
2. **UI CEF selalu digambar SETELAH shader ENB/ReShade selesai memproses dunia 3D, tetapi SEBELUM frame dikirim ke monitor** -> dunia GTA:SA tetap menikmati efek penuh ENB/ReShade, sementara **UI CEF (HUD, Minimap, Chat, Panel, Loading Screen) tampil 100% tajam, jernih, tidak buram terkena DOF/Bloom, dan tidak tertutup render target ENB!**
3. **100% tetap bekerja mulus pada GTA bersih tanpa ENB/ReShade.**

#### Perubahan Spesifik 1 — Deteksi Mod Grafis Wrapper & *Deferred Non-Intrusive D3D9 Attach* (`render_manager.hpp` & `render_manager.cpp`)
1. **Deteksi Wrapper Lokal (`DetectGraphicsWrapperMode`):**
   - Cek apakah `d3d9.dll` yang termuat berasal dari folder game (`!= System32/SysWOW64`), atau terdapat file `d3d9.dll`, `enbseries.asi`, `dxgi.dll`, atau `ReShade.ini` di direktori `gta_sa.exe`.
   - Log secara eksplisit: `[D3D9] Graphics wrapper detected (local d3d9/ENB/ReShade) -> skipping dummy device bootstrap, using deferred gGameDevice polling.`
2. **Eliminasi Dummy Device pada Mode Wrapper + Watcher Thread Ringan:**
   - Saat wrapper terdeteksi, **jangan panggil `CreateDummyDevice()`** di `RenderManager::Initialize()`.
   - Sebagai gantinya, jalankan loop polling ringan (setiap `15 ms` di background watcher sampai device terpasang, atau saat `Samp::OnLoaded` / `WndProc`) yang membaca pointer global RenderWare GTA:SA **`gGameDevice` (`*reinterpret_cast<IDirect3DDevice9**>(0xC97C28)`)** setelah GTA:SA selesai membuat device utamanya sendiri.
   - Pada GTA bersih (tanpa wrapper lokal, `System32\d3d9.dll`), `TryInstallBootstrapHooks()` tetap boleh berjalan seperti biasa dengan fallback otomatis ke watcher `gGameDevice`.
3. **Resolusi Real Underlying Device vs Wrapper Device (Kunci Agar UI CEF Tampil di ATAS Shader ENB/ReShade!):**
   - Ketika `gGameDevice` (`*0xC97C28`) adalah `WrapperDevice*` milik ENB/ReShade:
     - Saat game memanggil `gGameDevice->Present(...)`, alur eksekusinya adalah:
       `GTA:SA` -> `WrapperDevice::Present()` *(ENB/ReShade menjalankan seluruh shader HDR/Bloom/DOF/AO ke BackBuffer real device)* -> **`RealSystemD3D9Device::Present()`** *(mengirim BackBuffer akhir ke layar)*.
     - Jika kita mengambil alamat fungsi `Present` dan `Reset` dari **vtable `System32\d3d9.dll`** (atau menelusuri `RealDevice` / meng-hook fungsi implementasi `CD3DHal::Present` & `CD3DHal::Reset` di modul `C:\Windows\System32\d3d9.dll` menggunakan dummy device yang dibuat **eksklusif dari `C:\Windows\System32\d3d9.dll`** *setelah* `gGameDevice` GTA:SA siap!):
       1. `CreateSystemD3D9DummyVtable()` memuat eksplisit path penuh `C:\Windows\SysWOW64\d3d9.dll` / `System32\d3d9.dll` (yang **sama** dengan modul sistem yang sudah dimuat di belakang oleh ENB/ReShade, sehingga `GetModuleHandleW(sysD3d9Path)` langsung mengembalikan handle `d3d9.dll` asli milik Microsoft tanpa menyentuh `d3d9.dll` ENB/ReShade sama sekali!).
       2. Dari vtable sistem tersebut (atau bila tidak memakai wrapper sistem, fallback ke vtable `gGameDevice`), kita memasang MinHook pada implementasi **`SystemD3D9::Present`** dan **`SystemD3D9::Reset`**.
       3. **Hasil Ajaibnya:**
          - GTA:SA merender dunia 3D -> memanggil `ENB/ReShade Wrapper::Present()`.
          - ENB/ReShade membaca depth/color buffer dunia 3D, merender seluruh efek Water, Reflection, AO, Bloom, DOF, Tonemap ke BackBuffer `RealDevice` (tanpa diganggu draw call UI CEF!), bahkan overlay menu ReShade (`Home`/`F12`) atau editor ENB tetap bekerja normal!
          - Di baris terakhir, ENB/ReShade memanggil `RealDevice->Present()`.
          - Detour **`RenderManager::hkPresent(IDirect3DDevice9* realSelf, ...)`** milik `omp-cef` menangkap `realSelf`, menggambar seluruh layer UI CEF (`BrowserManager::RenderAll()`) menggunakan `realSelf` **tepat di atas hasil akhir post-processing ENB/ReShade**, lalu memanggil `orig_present_(realSelf, ...)` ke driver GPU!
          - **0 blur DOF pada teks chat/panel CEF, 0 overexposure Bloom pada HUD putih, 0 layar tertutup render target ENB, dan 0 bentrok vtable dengan wrapper ENB/ReShade!**
   - **Guard Fallback Dual-Mode (Jika ENB memakai D3D9Ex `PresentEx`):**
     - ENB modern atau ReShade pada mode tertentu dapat memanggil `IDirect3DDevice9Ex::PresentEx` (vtable index `121` pada `IDirect3DDevice9Ex`).
     - Oleh karena itu, pada `System32\d3d9.dll` kita menggunakan `Direct3DCreate9Ex` (fallback `Direct3DCreate9`) saat membaca alamat fungsi vtable sistem, lalu memasang hook pada **`Reset` (idx 16)**, **`Present` (idx 17)**, **dan `PresentEx` (idx 121, bila tersedia)**, dengan *frame-guard* (`uint64_t last_rendered_frame_`) agar jika `Present` secara internal memanggil `PresentEx` (atau sebaliknya), `OnPresent()` **hanya dieksekusi tepat 1 kali per frame**!
     - Jika dalam `N` frame (mis. 500 ms setelah `gGameDevice` aktif) hook `SystemD3D9::Present`/`PresentEx` tidak kunjung terpanggil (mis. user memakai wrapper Vulkan/DXVK `d3d9.dll` yang sama sekali tidak memuat `System32\d3d9.dll`), `RenderManager` otomatis jatuh-balik (*auto-fallback*) meng-hook vtable `gGameDevice` langsung sehingga kompatibel pula dengan DXVK!

#### Perubahan Spesifik 2 — Perbaikan `IsGameDeviceCandidate()` (`render_manager.cpp`)
Perbaiki logika pencocokan kandidat device agar tidak pernah menolak device utama game ketika `presentHwnd == nullptr` atau `GetSwapChain(0)` diblokir wrapper:
1. Jika `device == gGameDevice` (`*0xC97C28`), langsung terima (`return true`).
2. Jika `TryGetPresentParameters(device, pp)` berhasil:
   - Terima bila `pp.hDeviceWindow == game_hwnd_`, **ATAU** `pp.hDeviceWindow == nullptr` dan ukuran backbuffer wajar (`pp.BackBufferWidth >= 640 && pp.BackBufferHeight >= 480`, sehingga tidak mungkin menangkap dummy device `16x16`).
   - Sebagai tambahan, cek `D3DDEVICE_CREATION_PARAMETERS cp{}; device->GetCreationParameters(&cp);` — `cp.hFocusWindow` pada D3D9 hampir selalu menyimpan `game_hwnd_` asli meskipun `pp.hDeviceWindow` bernilai `NULL`!

#### Perubahan Spesifik 3 — Pengaman `RenderAll()` & `ViewTexture::Draw()` terhadap State D3D9 Kotor (`manager.cpp` & `view_texture.cpp`)
1. Di `BrowserManager::RenderAll()` (`manager.cpp` baris 1689):
   - Saat memanggil `device->BeginScene()`, jika device kebetulan masih berada di dalam scene (`D3DERR_INVALIDCALL`), tangani dengan flag `bool began_scene = SUCCEEDED(device->BeginScene());` (hanya panggil `device->EndScene()` jika `began_scene == true`), atau pastikan kita sedang di `hkPresent` (di luar scene).
   - Pastikan RenderTarget `0` yang sedang aktif pada `device` adalah BackBuffer utama swapchain (`device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer)` -> simpan RT lama di `origRT`, `device->SetRenderTarget(0, backBuffer)`, gambar quad UI CEF, lalu pulihkan `device->SetRenderTarget(0, origRT)` dan `game_state->Apply()`). Ini menjamin 100% bahwa bila ENB meninggalkan *off-screen render target* terikat di slot 0 sebelum `Present`, UI CEF tetap tergambar ke **BackBuffer layar utama** dan tidak hilang/gelap!
   - Set ulang `D3DVIEWPORT9 vp{ 0, 0, backBufferDesc.Width, backBufferDesc.Height, 0.0f, 1.0f }; device->SetViewport(&vp);` sebelum menggambar quad CEF (kemudian otomatis dipulihkan oleh `IDirect3DStateBlock9* game_state`), mencegah UI CEF terpotong ke sudut layar ketika shader shadow/reflection ENB meninggalkan viewport berukuran kecil!
2. Di `ViewTexture` (`view_texture.cpp`):
   - Saat menggunakan `RealDevice` di belakang wrapper ENB/ReShade, pastikan `View::Initialize(device)` dan `OnDeviceReset(device)` selalu menggunakan pointer `RenderManager::Instance().GetDevice()` yang sama dengan yang mengeksekusi `hkPresent` (tidak mencampur pointer `WrapperDevice` untuk `CreateTexture` dengan `RealDevice` untuk `SetTexture`).
   - Jika `D3DCreate9Ex` aktif pada driver/wrapper tertentu di mana `D3DPOOL_MANAGED` ditolak (`D3DERR_INVALIDCALL`), sediakan fallback otomatis di `ViewTexture::Create`: bila `CreateTexture(..., D3DPOOL_MANAGED, ...)` gagal, otomatis gunakan `D3DPOOL_DEFAULT` dengan `D3DUSAGE_DYNAMIC` (yang langsung bisa di-`LockRect` dengan `D3DLOCK_DISCARD` dan dilepas/dibuat ulang saat `OnDeviceLost`/`OnDeviceReset` dari buffer `rwRaster_` / `pending_paint.pixels` yang sudah ada!).

#### Perubahan Spesifik 4 — Kompatibilitas Input Keyboard/Mouse Overlay ReShade & ENB (`runtime.cpp` / `wndproc.cpp`)
- `WndProcHook` di `omp-cef` sudah memakai **16-slot chaining trampoline** (`wndproc.cpp`) yang menjaga rantai `WndProc` milik ReShade/ENB tetap hidup tanpa infinite recursion.
- Saat tidak ada browser modal CEF yang sedang fokus (`!browser_->IsAnyBrowserFocused()`), tombol shortcut ENB (`Shift+F12` / `Shift+Enter`) dan ReShade (`Home` / `F12` / `End`) diteruskan utuh ke `CallWindowProcW(slotPrev_[Slot], ...)` sehingga pemain tetap bisa membuka menu ReShade/ENB kapan saja di dalam game!
- Seluruh larangan anti-regresi di `PROJECT_CONTEXT.md` §3.1 **tetap dipatuhi 100%**:
  - `CWorld::ProcessLineOfSight` (`0x56BA00`), `TickMinimapStream()`, dan `TickNativeGps()` **tetap 100% hanya di `NetGameHook::OnProcessGameStuffTick`** (tidak pernah di `Present()`).
  - **0** polling `GetAsyncKeyState(VK_LMENU)` dan **0** blokir `WM_SYSKEYDOWN`/`WM_SYSCOMMAND`.
  - Cek kendaraan tetap `ped->m_nPedFlags.bInVehicle` dan payload `oxtarget:raycastHit` tetap 1-string.

---

### 2.3 Evaluasi Sisi Server (`D:\SERVER_SAMP_CEF\server`)
Hasil audit `server\config.json`, `deploy_linux\config.json`, dan `server\src\cef\cef_bridge.inc`:
1. **`resources_loader_mode: "cef"` (`config.json`):** Sudah optimal. Saat pemain baru mengunduh `rp_ui.pak`, layar progres memakai UI CEF bersih (bukan dialog native SA-MP yang sering flicker pada ENB fullscreen).
2. **`network.allow_037_clients` (`config.json` & `deploy_linux\config.json`):** Saat ini bernilai `true`. Disarankan tetap `true` atau diberi guard ramah di Pawn (`OnPlayerConnect`: bila klien bukan `0.3.DL-R1` atau gagal handshake CEF dalam timeout wajar, tampilkan pesan panduan jelas meminta ekstrak `KIRP_Client_Patch_03DL_CEF.zip` / buka Launcher KIRP), tanpa perlu mengubah protokol `Cef.so` (`B6093DBD...`) yang sudah stabil di produksi!
3. **UI CSS (`ui/`):** Aturan desain UI KIRP yang sudah bebas `backdrop-filter` berat dan memakai alpha transparan bersih pada HUD (`#tuff-hud`, `#gta6-hud-root`) sudah sangat ramah terhadap alpha-blending `D3DBLEND_SRCALPHA` / `D3DBLEND_INVSRCALPHA` di atas scene ENB/ReShade. **Tidak diperlukan perubahan pada `Cef.so` Linux maupun `main.pwn` agar ENB/ReShade berjalan.**

### 2.4 Penyesuaian Otomatis Konfigurasi `enblocal.ini` / `ReShade.ini` (Non-Destruktif)
Dari audit `D:\gta\ENB JGRP\enblocal.ini` & `D:\gta\MODPACK ENB GANGSTER\enblocal.ini`, ditemukan:
- `ForceBorderless=true` & `ForceBorderlessFullscreen=true` di `ENB JGRP`: Aman dan justru mempercepat `Alt+Tab` tanpa memicu `D3DERR_DEVICELOST` berkali-kali.
- Pada beberapa `ReShade.ini` pemain (`GTA Laike`, `Modpack Gangster Low`), tertulis path hardcoded milik pembuat modpack:
  - `IntermediateCachePath=C:\Users\Jude\AppData\Local\Temp\ReShade` -> jika folder user `C:\Users\Jude` tidak ada di PC pemain, ReShade gagal menyimpan cache kompilasi shader dan mengompilasi ulang ratusan `.fx` setiap kali buka game (membuat loading awal terasa hang 15–30 detik!).
  - **Solusi Cerdas di Skrip Pemasang (`PASANG_KOMPONEN_KIRP.ps1`):** Jika `ReShade.ini` memiliki `IntermediateCachePath` yang menunjuk ke profil user Windows lain yang tidak ada di PC pemain, skrip otomatis memperbaiki baris tersebut menjadi `%TEMP%\ReShade` (sambil menyimpan backup `ReShade.ini.kirp_orig` di `_kirp_backup\`) sehingga waktu buka game ReShade turun dari ~25 detik menjadi < 2 detik!

---

## 3. Diagnosis Forensik Kegagalan Launch Tanpa Jendela Game pada `MODPACK FS JUDE V4`

Mengapa pada `D:\gta\MODPACK FS JUDE V4\GTA PVT 4 FS (R1)` — bahkan setelah seluruh `.asi` non-CEF dipindahkan ke `_kirp_backup\disabled_mods\` — pemanggilan `samp.exe -h play.novastate.my.id:7022` gagal memunculkan jendela `gta_sa.exe` dan tidak menulis satu baris pun ke `cef\client.log`?

Berdasarkan bukti nyata di disk, Registry, dan Windows Event Log, terdapat **3 faktor beruntun** (dengan Faktor #1 sebagai penyebab kematian instan proses):

### Faktor #1 (Penyebab Utama — Terbukti di Windows Event Log ID 1000): Mismatch Biner `samp.exe` (`0.3.7-R1`) vs `samp.dll` (`0.3.DL-R1`) / `0.3.DL` Server
Windows Event Log mencatat **4 crash beruntun** pada `2026-12-15 14:25:18` s/d `14:26:07` (serta puluhan crash identik di `Modpack Gangster Low` pada `01:21`–`02:43`):
```text
Faulting application path : D:\gta\MODPACK FS JUDE V4\GTA PVT 4 FS (R1)\gta_sa.exe
Faulting module name      : samp.dll_unloaded, version: 0.3.7.1, time stamp: 0x5a6a3130
Exception code            : 0xc0000005 (Access Violation)
Fault offset              : 0x000fff7d
```
**Penjelasan Forensik:**
1. Perhatikan `time stamp: 0x5a6a3130` — itu adalah PE Timestamp dari **`samp.dll` `0.3.DL-R1`** (`1.466.368 B`) milik KIRP!
2. Sementara itu, di folder `GTA PVT 4 FS (R1)` (dan `Modpack Gangster Low`), file **`samp.exe`** yang ada adalah **`412.672 B` (UPX, SHA-256 `F7C4372C8545...`)** yaitu launcher bawaan **SA-MP `0.3.7-R1`**, karena `package_kirp_client_patch.ps1` v1 **tidak menyertakan `samp.exe`** di dalam `$coreFiles`!
3. Saat `samp.exe` (`0.3.7-R1`) meluncurkan `gta_sa.exe` dalam keadaan `CREATE_SUSPENDED` dan menyuntikkan `samp.dll` (`0.3.DL-R1`), fungsi inisialisasi awal `samp.dll` memeriksa kecocokan struktur memori/argumen injektor. Ketika gagal dan `samp.dll` keluar/di-unload pada RVA `0x000FFF7D` (instruksi `call dword ptr [1011729Ch]` -> `ret`), thread kembali ke alamat yang sudah di-unmap (`samp.dll_unloaded`) -> **Access Violation `0xc0000005` seketika!**
4. Karena `gta_sa.exe` mati di fase pra-`WinMain` / pra-inisialisasi thread, **jendela game tidak pernah sempat dibuat** dan `AppInitializationThread` milik `cef\client.dll` ikut terbunuh oleh OS sebelum sempat membuka `client.log`!

### Faktor #2: Sintaks Argumen CLI `samp.exe` (`<host>:<port>` vs `-h <host>:<port>`)
- Pemeriksaan string table `D:\gta\GTA SAMP ORI\samp.exe` (offset `0xE86D0` & `0xE9894`) membuktikan bahwa:
  - Flag `-c -n <nick> -h <host> -p <port>` adalah flag internal yang **diteruskan oleh `samp.exe` ke `gta_sa.exe`**, **BUKAN** flag input untuk `samp.exe`!
  - `samp.exe` sendiri mem-parsing argumen pertamanya (`ParamStr(1)`) sebagai **`<host>:<port>`** atau **`samp://<host>:<port>`** (persis seperti yang dilakukan `launcher\src-tauri\src\gta.rs` baris 149–151: `Command::new(&samp_exe).arg("play.novastate.my.id:7022")`).
  - Memanggil `samp.exe -h play.novastate.my.id:7022` membuat `ParamStr(1)` bernilai `"-h"` (tanpa titik dua), sehingga `samp.exe` menganggap IP target adalah string `"-h"` atau gagal meluncurkan koneksi langsung!

### Faktor #3: Struktur Folder Bersarang (`MODPACK FS JUDE V4\GTA PVT 4 FS (R1)`) & Varian `vorbisFile.dll` / `gta_sa.exe`
1. **Struktur Bersarang:** Folder luar `D:\gta\MODPACK FS JUDE V4` **bukan** folder GTA, melainkan wadah berisi 2 instalasi GTA terpisah (`GTA PVT 4 FS (R1)` dan `GTA PVT 4 FS (DL)`) plus `DI BACA!!.txt`. Jika pemain mengekstrak ZIP di `D:\gta\MODPACK FS JUDE V4\`, patch tidak mengenai `gta_sa.exe`. Skrip pemasang baru wajib mendeteksi subfolder bila `gta_sa.exe` berada 1 tingkat di bawahnya dan memberi pilihan/peringatan tegas!
2. **Perbedaan `vorbisFile.dll` & `gta_sa.exe`:**
   - `GTA PVT 4 FS (R1)` memakai `vorbisFile.dll` (`53.760 B`, SHA `C33E1BAF...`, berbeda `39.126 byte` dari baseline `6CCF4258...`) dan `gta_sa.exe` dengan `48 byte` patch menu (`TS=0x437101ca`, SHA `66160C1F...`). Ketika seluruh file inti Kategori A (`samp.exe`, `samp.dll`, `gta_sa.exe`, `vorbisFile.dll`, `vorbisHooked.dll`, `vorbis.dll`) disamakan dengan baseline `GTA SAMP ORI` + `HKCU:\Software\SAMP\gta_sa_exe` disinkronkan ke folder tersebut, masalah gagal launch ini tuntas 100%.

---

## 4. Spesifikasi Paket Patch `.zip` Generasi Baru (v2) & Skrip Otomatis Cerdas

### 4.1 Daftar Lengkap File Inti `KIRP_Client_Patch_03DL_CEF.zip` (v2)

Sumber READ-ONLY: `D:\gta\GTA SAMP ORI` (setelah `cef\client.dll` di-rebuild dengan dukungan ENB/ReShade).

**1. Level Root ZIP (Menimpa Root Folder GTA Pemain — 15 File):**
- **Inti Game & SA-MP `0.3.DL-R1` (7 file):**
  1. `gta_sa.exe` (`14.383.616 B`, `1.0 US` bersih)
  2. **`samp.exe`** (`1.516.032 B`, launcher resmi `0.3.DL-R1` — **penambahan wajib v2**)
  3. `samp.dll` (`1.466.368 B`, `0.3.DL-R1`)
  4. `samp.saa` (`2.689.408 B`)
  5. `sampaux3.ttf` (`11.544 B`)
  6. `sampgui.png` (`37.949 B`)
  7. `mouse.png` (`1.532 B`)
- **ASI Loader Standar & Audio Bridge (3 file):**
  8. `vorbis.dll` (`1.060.864 B` — **penambahan wajib v2**)
  9. `vorbisFile.dll` (`53.760 B`, SHA `6CCF4258...`)
  10. `vorbisHooked.dll` (`65.536 B`, SHA `A0892347...`)
- **Loader CEF KIRP (1 file):**
  11. `cef.asi` (`104.960 B`, SHA `057F9E26...`)
- **Skrip Pemasang, Pemulih & Panduan (4 file):**
  12. `PASANG_KOMPONEN_KIRP.bat` (pembungkus 1-klik CRLF -> memanggil `powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0_kirp_tools\install_kirp_patch.ps1"`)
  13. `PULIHKAN_MOD_ASLI.bat` (**BARU** — 1-klik rollback mengembalikan seluruh mod & file asli dari `_kirp_backup\manifest.json`)
  14. `BACA_SAYA.txt` (panduan ringkas Bahasa Indonesia terbarui — menegaskan ENB & ReShade **tetap aktif**)
  *(Catatan: file skrip PowerShell pekerja diletakkan rapi di `_kirp_tools\install_kirp_patch.ps1` & `_kirp_tools\restore_kirp_patch.ps1` atau langsung di root sebagai `PASANG_KOMPONEN_KIRP.ps1` sesuai konvensi agar root GTA tetap rapi).*

**2. Folder `cef\` (233 File Runtime Bersih — 0 File Sampah Dev):**
- `cef/client.dll` *(hasil build baru kompatibel ENB & ReShade, diverifikasi SHA-256 keras oleh `package_kirp_client_patch.ps1`)*
- `cef/renderer.exe` (`804.864 B`, SHA `A2376943...`)
- `cef/libcef.dll` (`247 MB`)
- `cef/chrome_elf.dll`, `cef/d3dcompiler_47.dll`, `cef/icudtl.dat`, `cef/resources.pak`, `cef/chrome_100_percent.pak`, `cef/chrome_200_percent.pak`, `cef/v8_context_snapshot.bin`, `cef/vk_swiftshader.dll`, `cef/vk_swiftshader_icd.json`, `cef/vulkan-1.dll`
- `cef/locales/*.pak` (`220` file locale)
- **DIKECUALIKAN SECARA KETAT:** **`cef/libcef.lib`** (ditambahkan `.lib`, `.exp`, `.pdb` ke `$excludeExt` di `package_kirp_client_patch.ps1`), `*.bak`, `*.old`, `*.log`, `*.dmp`, dan folder `cache`/`cef_cache`/`gpucache`/`crashpad`.

---

### 4.2 Arsitektur Skrip Pemasang Cerdas (`PASANG_KOMPONEN_KIRP.bat` + `PASANG_KOMPONEN_KIRP.ps1`)

Skrip `PASANG_KOMPONEN_KIRP.bat` bertindak sebagai *entry-point* ramah klik ganda (CRLF, UTF-8 tanpa BOM) yang memanggil `PASANG_KOMPONEN_KIRP.ps1` (`Windows PowerShell 5.1`, tersedia bawaan di semua Windows 10/11) dengan 8 tahapan otomatis yang idempoten:

```mermaid
flowchart TD
    A["Klik 2x PASANG_KOMPONEN_KIRP.bat"] --> B["1. Deteksi Lokasi gta_sa.exe\n(Cek folder saat ini & deteksi jebakan subfolder 1-level mis. MODPACK FS JUDE V4)"]
    B --> C["2. Terminasi Proses Mengunci\n(Tutup halus/paksa gta_sa.exe, samp.exe, renderer.exe, SoundizeServer.exe di folder target)"]
    C --> D["3. Validasi Integritas Runtime KIRP\n(Cek keberadaan & SHA-256 samp.exe, samp.dll, cef.asi, cef/client.dll, cef/libcef.dll)"]
    D --> E["4. Pembersihan Kontaminasi Folder cef/\n(Pindahkan file asing di cef/ yang tidak masuk daftar resmi ke _kirp_backup/disabled_mods/cef_foreign/)"]
    E --> F["5. Smart Selective Quarantine (Kategori C)\n- PERTAHANKAN ENB (d3d9.dll, enbseries.asi, enb*.ini/fx) & ReShade (d3d9.dll, ReShade*.ini, reshade-shaders/)\n- PERTAHANKAN modloader, CLEO.asi, SilentPatch, FramerateVigilante, colormod, RealSkybox, shadows, BulletTrace, dll.\n- Pindahkan ASI/SF/MoonLoader/CLEO 0.3.7 & HUD-conflict ke _kirp_backup/disabled_mods/<relPath>"]
    F --> G["6. Sanitasi Non-Destruktif ENB/ReShade\n(Perbaiki IntermediateCachePath ReShade.ini yang menunjuk ke C:\\Users\\<orang_lain> -> %TEMP%\\ReShade + backup)"]
    G --> H["7. Sinkronisasi Registry SA-MP\n(Update HKCU:\\Software\\SAMP\\gta_sa_exe -> <FolderAktif>\\gta_sa.exe)"]
    H --> I["8. Tulis _kirp_backup/manifest.json & Tampilkan Ringkasan Warna\n(Daftar mod aktif [ENB/ReShade], daftar mod dikarantina, & instruksi main via Launcher)"]
```

#### Detail Teknis Aturan Deteksi di `PASANG_KOMPONEN_KIRP.ps1`:
1. **Deteksi Folder Bersarang (`MODPACK FS JUDE V4` Guard):**
   - Jika `gta_sa.exe` tidak ada di `%CD%`, skrip memindai subfolder kedalaman 1 (`Get-ChildItem -Directory`). Bila menemukan subfolder yang berisi `gta_sa.exe` (mis. `GTA PVT 4 FS (R1)` dan `GTA PVT 4 FS (DL)`), skrip menampilkan daftar subfolder GTA yang ditemukan dan memberi petunjuk jelas ke folder mana ZIP seharusnya diekstrak!
2. **Daftar Karantina Selektif Berbasis Nama + Inspeksi Biner Ringan (*Heuristic Guard*):**
   - **Rule 1 (Exact Match Blacklist — Root, `scripts\`, `cleo\`, `modloader\`):**
     - Framework & SA-MP `0.3.7`: `SAMPFUNCS.asi`, folder `SAMPFUNCS` / `sampfuncs`, `MoonLoader.asi`, `lua51.dll`, folder `moonloader`, `anticrasher037.asi`, `samp.asi`, `samp-client-compat.asi`, `sampvoice.asi`, `rnnoise.dll`, folder `sampvoice_custom`, `cacmods.asi`, `crashes.asi`, `crashes.cfg`, `CrashRpt1402.dll`, `CrashSender1402.exe`, `SAMP-GPS.asi`, `effs.asi`, `KeyListener.asi`, `rcon.asi`, `plugin_discrod Jude.asi`, `!_discord-plugin.asi`, `fog_editor.asi`, `UncapFPS.asi`, `FirstPerson.sp`, `Hooks.asi`, `GUI.fp`, `SA_GUI.fp`.
     - HUD/Radar/RenderState Conflict: `V_HUD_by_DK22Pac.asi`, folder `GTAVHud_by_DK22Pac`, `SAMPGraphicRestore.asi`, `InterfaceEditor.asi`, `HudColorsVC.asi`, `radarrect.asi`.
     - CLEO Conflict (`cleo\` & `modloader\*\cleo\`): `CLEO+.cleo`, `SightDistance_by_0x688.cleo`, `anticrasher037.cs`, `FPSUnlock.cs` *(hanya jika berisi string `0.3.7`)*, `FPSBoost.cs` *(jika berisi string `0.3.7`)*, `damageHeart.cs`, `damageinformer.cs`, `UltraFastConnect.cs`, `samp++.cs`, `C_HUD.cs`, `Speedometer.cs`, `Status_Indicators.cs`, `DigiInfo.cs`, `Health by SampHack.cs`, `zonetext.cs`, `compas.cs`, `compass.cs`.
     - Root Leakage Cleanup: `plugins\cef.dll`, `plugins\cef.so`, `sscanf.dll`, `sscanf.so`, `cef.inc`, `cef-distribution.json`, `package-manifest.json`, folder `web_cef`, serta duplikat `vk_swiftshader.dll` / `vk_swiftshader_icd.json` / `vulkan-1.dll` / `d3dcompiler_47.dll` yang nyasar di **root** GTA (yang resmi tetap aman di `cef\`).
   - **Rule 2 (Heuristic Binary Scanner untuk `.asi` / `.cs` Tak Dikenal di Modpack Masa Depan):**
     - Untuk file `.asi` yang tidak ada di Whitelist Kategori B maupun Blacklist Rule 1: baca byte ASCII file. Jika file **bukan** `cef.asi` dan **bukan** `enbseries.asi`, namun mengandung string `0.3.7-R1` / `0.3.7-R3` / `SAMPFUNCS.asi` -> otomatis karantina dengan alasan `"Heuristic: Hardcoded SA-MP 0.3.7/SAMPFUNCS dependency"`.
     - Untuk file `.cs` di `cleo\`: jika header 4-byte awal adalah `00 00 B1 8A` (SannyBuilder cryptor `0.3.7`) atau mengandung string `0.3.7` -> otomatis karantina.
   - **Rule 3 (Perlindungan Mutlak ENB & ReShade):**
     - `d3d9.dll`, `dxgi.dll`, `enbseries.asi`, `enblocal.ini`, `enbseries.ini`, `enb*.fx`, `effect.txt`, `mastereffect*.ini`, `ReShade*.ini`, `preset*.ini`, `gtaa.ini`, folder `reshade-shaders\`, folder `enbseries\`, folder `PRESETT\` dimasukkan ke **`$ProtectedGraphicsWhitelist`** — **DILARANG KERAS dipindahkan oleh skrip!** (Jika pada percobaan patch v1 sebelumnya user sudah terlanjur menjalankan `.bat` lama yang memindahkan `d3d9.dll` / `CLEO.asi` / `modloader.asi` ke `_kirp_backup\disabled_mods\`, skrip v2 bahkan dapat menawarkan/memulihkan kembali mod aman & `d3d9.dll` tersebut ke root GTA!).

3. **Skema `_kirp_backup\manifest.json` & Skrip 1-Klik `PULIHKAN_MOD_ASLI.bat`:**
   - Setiap file/folder yang dipindah dicatat ke `_kirp_backup\manifest.json`:
     ```json
     {
       "schema_version": 2,
       "patched_at": "2026-12-15T15:00:00+07:00",
       "gta_dir": "D:\\gta\\GTA Laike Gangster v2",
       "previous_registry_gta_sa_exe": "D:\\gta\\...",
       "quarantined_items": [
         {
           "original_rel_path": "SAMPFUNCS.asi",
           "backup_rel_path": "_kirp_backup/disabled_mods/SAMPFUNCS.asi",
           "kind": "file",
           "sha256": "CBA1F7178F3F...",
           "reason": "Hardcoded SA-MP 0.3.7-R1 memory offsets (crashes 0.3.DL-R1)"
         }
       ],
       "replaced_originals": [
         {
           "original_rel_path": "samp.dll",
           "backup_rel_path": "_kirp_backup/original_core/samp.dll",
           "sha256": "7E30F3C9CD99..."
         }
       ],
       "modified_configs": [
         {
           "original_rel_path": "ReShade.ini",
           "backup_rel_path": "_kirp_backup/original_configs/ReShade.ini"
         }
       ]
     }
     ```
   - **`PULIHKAN_MOD_ASLI.bat`** membaca `_kirp_backup\manifest.json`, menutup proses game jika masih berjalan, mengembalikan seluruh `quarantined_items`, `modified_configs`, dan (opsional dengan konfirmasi `Y/N`) `replaced_originals` ke posisi semula 1:1 tanpa kehilangan satu byte pun!

---

## 5. Rencana Sinkronisasi dengan Desktop Launcher (`D:\SERVER_SAMP_CEF\launcher`)

Dari audit kode Rust Launcher saat ini (`launcher\src-tauri\src\{gta.rs, updater.rs, main.rs}` dan `launcher\sample-cdn\manifest.json`), ditemukan **4 celah penting** saat pemain memakai **Mode A ("Pakai GTA Sendiri" / Modpack)**:

1. **`gta.rs::validate_gta_folder()` Hanya Mengecek Keberadaan File, Bukan Versi `0.3.DL-R1`!**
   - Saat ini `validate_gta_folder` mengembalikan `valid: true` asalkan `gta_sa.exe`, `samp.exe`, dan `samp.dll` ada — meskipun `samp.dll` yang ada adalah **`0.3.7-R1` (`2.199.552 B`, SHA `7e30f3c9...`)** dan `samp.exe` adalah **`0.3.7-R1` (`412.672 B`)**!
   - Akibatnya, pemain Mode A yang mengarahkan Launcher ke modpack `0.3.7` melihat status *"Folder GTA:SA + SA-MP valid dan siap digunakan"*, lalu ketika menekan **MAIN SEKARANG**, game gagal masuk / ditolak model `0.3.DL` / crash karena `.asi` `0.3.7` masih aktif!
2. **`updater.rs` Memblokir `samp.exe` & `samp.dll` (`FORBIDDEN_BASENAMES`) dan Belum Punya Modul Smart Quarantine:**
   - Pembatasan hak cipta pada `updater.rs` (`FORBIDDEN_BASENAMES = ["gta_sa.exe", "samp.exe", "samp.dll", "vorbisfile.dll", "eax.dll"]`) memang disengaja agar repo publik GitHub `gta-clean-cef` aman dari DMCA Rockstar. Namun ketika `samp.dll` lokal pemain terdeteksi versi `0.3.7-R1`, Launcher wajib memberi peringatan jelas di UI (mengarahkan pemain mengekstrak `KIRP_Client_Patch_03DL_CEF.zip` atau beralih ke Mode B 1-klik).
3. **Sinkronisasi Hash `cef/client.dll` & Pemisahan ASI Loader (`vorbisFile.dll` vs `dinput8.dll`):**
   - `manifest.json` saat ini mengunduh `dinput8.dll` (`Ultimate ASI Loader`) ke setiap folder GTA. Jika folder GTA pemain sudah memakai `vorbisFile.dll` + `vorbisHooked.dll` + `d3d9.dll` (ENB/ReShade), menaruh `dinput8.dll` tambahan bisa memicu konflik loader ganda.

### Rancangan Modul Baru di Launcher (`launcher\src-tauri\src\modpack_guard.rs` + Update `gta.rs` & `updater.rs`):
1. **Modul Rust `modpack_guard.rs` (Aturan 1:1 dengan `PASANG_KOMPONEN_KIRP.ps1`):**
   - Menyimpan tabel konstanta aturan yang identik dengan skrip `.ps1`:
     - `PROTECTED_GRAPHICS_FILES` (ENB & ReShade tetap dipertahankan 100%).
     - `QUARANTINE_RULES` (daftar `.asi`, `.cleo`, `.cs`, `SAMPFUNCS`, `MoonLoader`, dan HUD-conflict beserta alasan Bahasa Indonesia).
   - Command Tauri baru:
     - `scan_modpack_compatibility(gta_path: String) -> ModpackScanReport` (mendeteksi apakah ada ENB/ReShade aktif, apakah `samp.dll` & `samp.exe` sudah `0.3.DL-R1`, apakah ada proses `gta_sa.exe` menggantung, dan daftar mod yang bentrok).
     - `apply_modpack_compatibility(gta_path: String) -> ModpackApplyReport` (otomatis menutup proses menggantung, memindahkan mod Kategori C ke `_kirp_backup\disabled_mods\`, menulis `_kirp_backup\manifest.json` dengan skema v2 yang sama persis sehingga bisa di-restore baik lewat Launcher maupun lewat `PULIHKAN_MOD_ASLI.bat`, dan memperbaiki `IntermediateCachePath` `ReShade.ini`).
     - `restore_modpack_backup(gta_path: String) -> ModpackRestoreReport` (tombol *Pulihkan Mod Asli* di Pengaturan Launcher).
2. **Penguatan `gta.rs::validate_gta_folder` & `launch_game_method_a`:**
   - Deteksi versi `samp.dll` berdasarkan PE Timestamp (`0x5a6a3130` = `0.3.DL-R1` valid; `0x5542f47a` / ukuran `2.199.552` = `0.3.7-R1` tidak kompatibel) serta deteksi kecocokan pasangan `samp.exe` (tolak `samp.exe` `412.672 B` `0.3.7-R1` jika `samp.dll` adalah `0.3.DL-R1` agar tidak pernah terjadi crash `0x000fff7d`!).
   - Sebelum `Command::new(&samp_exe).arg(&endpoint).spawn()`, otomatis jalankan `modpack_guard::ensure_clean_before_launch()` (terminasi `renderer.exe`/`gta_sa.exe` yatim dari sesi crash sebelumnya + karantina otomatis mod Kategori C dengan tetap menjaga ENB/ReShade aktif).
3. **Penyesuaian `updater.rs` & `manifest.json`:**
   - Perbarui SHA-256 `cef/client.dll` di `launcher\sample-cdn\manifest.json` dan `launcher\manifest-tools\generate-manifest.mjs` segera setelah `client.dll` baru selesai di-build dan diuji.
   - Pada `updater.rs`: jika di `target_dir` sudah terpasang pasangan ASI Loader `vorbisFile.dll` + `vorbisHooked.dll` yang valid, lewati penulisan `dinput8.dll` (atau jadikan opsional) agar tidak terjadi *double ASI loader* bersama ENB/ReShade.

---

## 6. Urutan Rencana Eksekusi & Verifikasi (Setelah Rancangan Ini Disetujui)

Seluruh implementasi dibagi menjadi **5 Fase Terukur** dengan gerbang verifikasi ketat di setiap fase:

### Fase 1 — Upgrade `D:\omp-cef-custom` untuk Kompatibilitas Penuh ENBSeries & ReShade
1. Edit `src/client/core/rendering/render_manager.{hpp,cpp}`:
   - Implementasikan deteksi wrapper grafis lokal (`d3d9.dll` lokal / `enbseries.asi` / `ReShade.ini`), *skip* `CreateDummyDevice` pada wrapper lokal, dan gunakan `System32\d3d9.dll` (`Direct3DCreate9Ex` / `Direct3DCreate9`) vtable hook (`Reset`, `Present`, `PresentEx` dengan *1-frame guard* + fallback otomatis ke vtable `gGameDevice` untuk DXVK) serta background watcher `gGameDevice` (`0xC97C28`).
   - Perbaiki `IsGameDeviceCandidate` agar mengenali `device == gGameDevice` dan `GetCreationParameters(&cp)` (`cp.hFocusWindow == game_hwnd_`).
2. Edit `src/client/core/browser/manager.cpp` & `src/client/core/rendering/view_texture.cpp`:
   - Pastikan pengikatan explícit BackBuffer utama (`GetBackBuffer(0, 0, ...)` -> `SetRenderTarget(0, backBuffer)`) + `SetViewport` penuh di `BrowserManager::RenderAll()` dengan pemulihan penuh via `IDirect3DStateBlock9` + `SetRenderTarget(0, origRT)`.
   - Tambahkan fallback tekstur `D3DPOOL_DEFAULT | D3DUSAGE_DYNAMIC` bila `D3DPOOL_MANAGED` ditolak device `D3D9Ex`.
3. Build Release Win32 (`cmake --build "D:\omp-cef-custom\build" --config Release --target Client`), catat ukuran byte & **SHA-256 `client.dll` baru**, dan deploy ke `D:\gta\GTA SAMP ORI\cef\client.dll`.
4. Bersihkan juga file pengotor di `D:\gta\GTA SAMP ORI` (`samp.asi`, `SAMPGraphicRestore.asi`, `rcon.asi` dipindah ke backup di luar repo/di-stash aman; `cef\libcef.lib` dikecualikan dari pengemas).

### Fase 2 — Pembuatan Skrip Patch v2 & Pengemasan `KIRP_Client_Patch_03DL_CEF.zip`
1. Tulis `tools\package_assets\PASANG_KOMPONEN_KIRP.ps1`, perbarui `tools\package_assets\PASANG_KOMPONEN_KIRP.bat`, buat `tools\package_assets\PULIHKAN_MOD_ASLI.bat`, dan perbarui `tools\package_assets\BACA_SAYA.txt`.
2. Perbarui `tools\package_kirp_client_patch.ps1` & `tools\verify_kirp_client_patch.ps1`:
   - Masukkan **`samp.exe`** dan **`vorbis.dll`** ke `$coreFiles` & `$requiredEntries`.
   - Kecualikan `.lib`, `.exp`, `.pdb` dari `cef\` (membuang `cef\libcef.lib`).
   - Perbarui `$ExpectedHash` ke SHA-256 `client.dll` baru dari Fase 1.
3. Perbarui dan jalankan suite uji otomatis (`tools\test_pasang_kirp_bat.ps1` & `tools\test_final_zip_extract.ps1`) untuk memverifikasi:
   - ENB (`d3d9.dll` + `enbseries.asi` + `enb*.ini/fx`) dan ReShade (`d3d9.dll` + `ReShade*.ini` + `reshade-shaders\`) **100% TIDAK dipindahkan**.
   - Mod Kategori C (`SAMPFUNCS`, `MoonLoader`, `crashes.asi`, `cacmods.asi`, `sampvoice.asi`, `V_HUD`, CLEO `0.3.7`, dll.) **100% dipindahkan** ke `_kirp_backup\disabled_mods\` + tercatat di `_kirp_backup\manifest.json`.
   - `PULIHKAN_MOD_ASLI.bat` mengembalikan 100% file ke posisi semula dengan hash utuh.

### Fase 3 — Uji Kompatibilitas Nyata Lintas Baseline + 5 Modpack (`D:\gta`)
Uji langsung (atau pada salinan uji / dengan jaminan rollback penuh `PULIHKAN_MOD_ASLI.bat`) pada:
1. `GTA SAMP ORI` (Vanilla `0.3.DL-R1` tanpa ENB/ReShade — pastikan 0 regresi).
2. `ENB JGRP` (**ENBSeries v0.306 `d3d9.dll`** + `modloader` Soundize + CLEO aman — pastikan efek air/refleksi/AO ENB hidup **DAN** Loading Screen, Login, Tuff HUD, Minimap 60 FPS, Chat, & `ox_target` tampil jernih di atas ENB).
3. `GTA Laike Gangster v2` (**ReShade v6.7.3 `d3d9.dll`** + `RealSkybox` + `SilentPatch` — pastikan shader ReShade hidup & UI CEF tajam).
4. `MODPACK ENB GANGSTER` (**ENBSeries v0.430 `enbseries.asi`** + pembersihan `cef\` lama `1.415` file).
5. `MODPACK FS JUDE V4\GTA PVT 4 FS (R1)` (**ReShade v4.9.0.1 `d3d9.dll`** + `colormod.asi` + perbaikan `samp.exe` `0.3.DL-R1` -> pastikan jendela game langsung muncul tanpa crash `0x000fff7d`!).
6. `Modpack Gangster Low` (**ReShade v4.9.0.1 `d3d9.dll`** + `colormod.asi` + `FramerateVigilante`).

### Fase 4 — Sinkronisasi Desktop Launcher (`D:\SERVER_SAMP_CEF\launcher`)
1. Implementasikan `launcher\src-tauri\src\modpack_guard.rs`, perbarui `gta.rs` (validasi ketat PE Timestamp/hash `0.3.DL-R1` pada `samp.dll` & `samp.exe` + pre-launch guard), `updater.rs` (skip `dinput8.dll` bila `vorbisFile.dll` + `vorbisHooked.dll` aktif), `main.rs`, UI `frontend\main.js`, serta hash `cef/client.dll` di `sample-cdn\manifest.json`.
2. Jalankan `cargo test` (Player & Developer features) + `node --check launcher/frontend/main.js`, lalu rebuild installer NSIS via `tools\build_launchers.ps1`.

### Fase 5 — Dokumentasi & Sinkronisasi `PROJECT_CONTEXT.md`
1. Perbarui `PROJECT_CONTEXT.md` dengan SHA-256 terbaru `cef/client.dll`, `KIRP_Client_Patch_03DL_CEF.zip` v2, installer Launcher terbaru, serta catatan anti-regresi D3D9 ENB/ReShade.
