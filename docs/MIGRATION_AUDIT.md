# Audit Migrasi Total: Server Lama (HOPE 3.0 + Bot) → Kota Impian Roleplay (SA-MP CEF)

> **Status Dokumen:** Acuan Permanen Tahap Eksekusi Migrasi (Hasil Audit Read-Only — 0 file kode produksi diubah)  
> **Tanggal Audit:** 2026-12-07  
> **Sumber (Server Lama + Bot):** `D:\barang barang server cef\GM-server lama dan bot server` (`GAMEMODE/` + `bot server/`)  
> **Target (Server CEF Saat Ini):** `D:\SERVER_SAMP_CEF` (branch `main`, pasca-merge `feat-tuff-ui-pack`, `open.mp v1.6.7.3218`, `omp-cef v1.4.1`, MariaDB `samp_cef_rp`, 28 halaman CEF, `ox_target` native 3D raycast)

---

## Legenda Klasifikasi Status

| Tag | Arti |
|---|---|
| **`[SUDAH]`** | Sudah termigrasi penuh dan berfungsi di server CEF saat ini. |
| **`[PARSIAL]`** | Sebagian sudah ada, namun fitur/sub-modul/kolom/koordinat belum lengkap dibanding GM lama. |
| **`[BELUM]`** | Belum ada sama sekali di server CEF saat ini. |
| **`[GANTI/OBSOLETE]`** | Tidak perlu dibawa mentah karena sudah digantikan arsitektur baru (Tuff HUD/Minimap, CEF UI, `ox_target`, `open.mp`, bcrypt) atau kode lama berstatus *dead/unused*. |

---

## Ringkasan Statistik Lintas 6 Domain

| # | Domain Audit | Total Komponen Diaudit | `[SUDAH]` | `[PARSIAL]` | `[BELUM]` | `[GANTI/OBSOLETE]` | Progress Efektif* |
|---|---|---:|---:|---:|---:|---:|---:|
| 1 | Struktur Direktori & Aset Sumber | 10 kelompok aset | 4 (40%) | 2 (20%) | 2 (20%) | 2 (20%) | 63% |
| 2 | Mappingan & Objek Dunia | 27 kategori dunia | 15 (56%) | 3 (11%) | 8 (30%) | 1 (4%) | 63% |
| 3 | Database & Skema SQL (92 tabel `hope3.0.sql`) | 92 tabel | 24 (26%) | 13 (14%) | 44 (48%) | 11 (12%) | 38% |
| 4 | Fitur Gameplay, Pekerjaan, Faksi & Command | 56 sistem fitur | 12 (21%) | 14 (25%) | 28 (50%) | 2 (4%) | 35% |
| 5 | UI Legacy (TextDraw & Dialog → CEF / `ox_target`) | 46 grup UI | 19 (41%) | 5 (11%) | 18 (39%) | 4 (9%) | 51% |
| 6 | Bot Server (Discord / UCP / Integrasi) | 12 komponen bot | 0 (0%) | 1 (8%) | 10 (83%) | 1 (8%) | 5% |
| **Total** | **Gabungan 6 Domain** | **243 item audit** | **74 (30%)** | **38 (16%)** | **110 (45%)** | **21 (9%)** | **42%** |

*\*Progress Efektif = (`[SUDAH]` + `0.5 × [PARSIAL]`) / (`Total` − `[GANTI/OBSOLETE]`).*

> [!WARNING]
> **3 Temuan Kritis Hasil Audit yang Wajib Ditangani Lebih Awal:**
> 1. **Bug Komentar Blok `RemoveBuildingForPlayer` di `server/filterscripts/mapping.pwn` (L95701–L95772):** Penghapusan baris duplikat sebelumnya secara tidak sengaja menghapus penutup komentar `*/` di blok `/*// Pemerintah Disnaker`, sehingga **28 panggilan unik `RemoveBuildingForPlayer`** (termasuk **13 objek bawaan di Terminal Bus Blueberry**, 8 di Terminal LV/SF, 3 di Vinewood Sign, 4 di Kargo SF) diam-diam ter-komentar (*swallowed*)!
> 2. **Batas Katalog Item `MAX_ITEM_CATALOG = 64` (`server/src/core/config.inc`):** Server CEF baru memiliki **27 item** unik di SQL, sedangkan GM lama menggunakan **101 item unik** lintas 20 pekerjaan, crafting, dan restoran/lounge. Konstanta ini wajib dinaikkan (minimal `192`–`256`) sebelum migrasi pekerjaan & crafting.
> 3. **Kebocoran Rahasia & Inkompatibilitas Auth di `bot server/`:** Token bot Discord asli tersimpan *plaintext* di `bot server/config.js` (wajib segera di-**rotate** di Discord Developer Portal!), koneksi MySQL memakai `root` tanpa password ke DB `luca`, terdapat celah SQL injection di 5 komponen button/modal, dan skema `playerucp` (`SHA256+salt`) tidak cocok langsung dengan `users` (`samp_bcrypt`).

---

## Domain 1: Struktur Direktori & Aset Sumber

### 1.1 Perbandingan Skala Codebase

| Metrik | Sumber (`GM-server lama dan bot server`) | Target (`D:\SERVER_SAMP_CEF`) |
|---|---|---|
| Engine Server | SA-MP `0.3.7` / `0.3.DL` (`samp-server.exe` + `samp03svr`) | `open.mp v1.6.7.3218` (`omp-server.exe`, win-x86, klien `0.3.DL-R1`) |
| File Gamemode (`.pwn`/`.inc`) | **251 file** (**193.166 baris**): **187 file aktif** ter-`#include` di `Main.pwn` + **64 file *unused/dormant*** | **67 file** (**46.233 baris**) modular bersih di `server/gamemodes/main.pwn` + `server/src/` |
| Ukuran Biner Gamemode | `Main.amx` (64,98 MB) | `main.amx` (6,31 MB, `-O1`, 0 error & 0 warning) |
| Filterscripts | 11 script (3 aktif di `server.cfg`: `mapping`, `FerrisWheels`, `testvoice2`; 8 ekstra/cadangan) | 2 script aktif (`filterscripts/mapping`, `filterscripts/ferris_wheels`) |
| Skema Database | 1 dump monolitik `database/hope3.0.sql` (123 KB, **92 tabel**) | 20 file migrasi terurut `server/sql/001..013` (**49 tabel**) |
| Model Custom `0.3.DL` | `models/` + `models/skins/` (34 file `.dff`/`.txd` = 16 skin unik + 1 duplikat `police`) | `server/models/` (32 file `.dff`/`.txd` = 16 aset tersimpan, 14/14 aktif) |
| Antarmuka Pengguna | 3.431 TextDraw + 1.271 Dialog SA-MP (0 CEF) | 28 halaman CEF (`ui/src/pages/`) + `ox_target` 3D raycast (0 TextDraw, 0 Dialog) |
| Bot Server | `bot server/` (Node.js `discord.js v14`, 28 file JS + `package.json`) | Belum ada folder bot di `D:\SERVER_SAMP_CEF` |

### 1.2 Inventaris Aset Sumber & Status Migrasi

| Aset Sumber (`GM-server lama dan bot server`) | Isi / Ukuran | Padanan di Target (`D:\SERVER_SAMP_CEF`) | Status | Catatan |
|---|---|---|---|---|
| `GAMEMODE/gamemodes/Main.pwn` + 186 `.inc` aktif | 187 file aktif (~155K baris), bergantung `YSI`, `easyDialog`, `nex-ac`, `EVF2`, `3DTryg`, `textdraw-streamer`, `sampvoice`, `discord-connector` | `server/gamemodes/main.pwn` + 66 `.inc` di `server/src/` (tanpa `YSI`/`easyDialog`) | **`[PARSIAL]`** | Wajib ditulis ulang bersih per modul (*vertical slice*), dilarang *lift-and-shift*. |
| 64 file `.pwn`/`.inc` *unused* di `GAMEMODE/gamemodes/` | `Dynamic_Basement`, `Dynamic_Business`, `Dynamic_FactionStuffs`, `Dynamic_Warung/warung_functionsnew`, `FractionPlayer/Gojek`, `PlayerSmartphone` (v1), `jobs/farmer/farmer_functions`, `jobs/Farmers`, `jobs/miner/miner_functions`, `events/tdm_events`, `commands/boxing_funcs`, dll. | — | **`[GANTI/OBSOLETE]`** | Tidak ter-`#include` oleh `Main.pwn` (versi lama/duplikat/dormant). Evaluasi hanya bila pemilik secara eksplisit ingin menghidupkan ulang (mis. `Dynamic_Business` atau `Dynamic_Basement`). |
| `GAMEMODE/filterscripts/mapping.pwn` | 11,30 MB, 96.057 baris, 53.815 objek | `server/filterscripts/mapping.pwn` (11,29 MB, 95.999 baris) | **`[PARSIAL]`** | Objek 100% sudah pindah & rebrand `KOTA IMPIAN`, tetapi 28 `RemoveBuildingForPlayer` ter-swallow komentar `/*` (lihat Domain 2). |
| `GAMEMODE/filterscripts/FerrisWheels.pwn` | 3,8 KB, 3 objek bianglala Santa Maria Beach | `server/filterscripts/ferris_wheels.pwn` (4,0 KB) | **`[SUDAH]`** | Sudah dimigrasi ke `open.mp` & aktif di `config.json`. |
| `GAMEMODE/filterscripts/testvoice2.pwn` (+ `voiceex.pwn`, `voiceatrp/`) | Integrasi plugin `sampvoice` (port `30022`, proximity & radio voice) | Belum ada plugin/script voice di `server/` | **`[BELUM]`** | Perlu evaluasi kompatibilitas `sampvoice` dengan `open.mp v1.6.7` + `omp-cef` client. |
| Filterscript ekstra: `object-loader`, `attachedit`, `nanimation`, `AC_Black_Diamond.amx`, `Buttons.amx`, `blinkersbutton.amx` | 6 script tidak aktif di `server.cfg` (sebagian hanya `.amx` tanpa source) | `wardrobe` CEF + `world_gates_buttons.inc` + `veh_ctrl.inc` | **`[GANTI/OBSOLETE]`** | Tidak dipakai saat runtime di server lama (`server.cfg` hanya memuat `testvoice2 mapping FerrisWheels`). |
| `GAMEMODE/models/` & `artconfig.txt` | 16 skin custom (`.dff`/`.txd`: `police`, `claude`, `gengster`, `1`–`3`, `5`–`14`) | `server/models/` + `server/models/artconfig.txt` (`20001`–`20016`) | **`[SUDAH]`** | Verifikasi SHA-256 100% identik; 14/14 aktif di Azure. ID 20002 dan 20008 dinonaktifkan karena gagal validasi DL-R1. |
| `GAMEMODE/database/hope3.0.sql` | 123 KB, 92 tabel, data seed lokasi dunia | `server/sql/001..013` (49 tabel, 100% InnoDB/utf8mb4) | **`[PARSIAL]`** | Lihat perbandingan detail 92 tabel di Domain 3. |
| `GAMEMODE/scriptfiles/` | `Anims/` (referensi animasi), `properties/` & `vehicles/` (bawaan contoh SA-MP, tidak dipakai DB), `Logs/`, `nex-ac_settings.cfg`, `projects.db` | `server/scriptfiles/db.ini` + `cef/rp_ui` | **`[SUDAH]`** | File konfigurasi/log lama tidak perlu disalin; animasi sudah lewat `lifestyle_radial.inc`. |
| `bot server/` (`althaf-bot-ucp`) | Node.js `discord.js v14`, 28 file JS (UCP, verifikasi, 10 slash cmd, live status) | Belum ada | **`[BELUM]`** | Lihat audit mendalam & rencana adaptasi di Domain 6. |

---

## Domain 2: Mappingan & Objek Dunia

### 2.1 Audit `mapping.pwn` & Filterscripts Objek

| Komponen Mapping | Sumber (`GAMEMODE`) | Target (`D:\SERVER_SAMP_CEF`) | Status | Detail Teknis |
|---|---|---|---|---|
| `mapping.pwn` — `CreateDynamicObject` | 53.814 `CreateDynamicObject` + 1 `CreateObject` (L14071, model `13753`) | **53.815** `CreateDynamicObject` (0 `CreateObject`) | **`[SUDAH]`** | 100% objek bangunan & interior (Showroom, Kanpol/Polda, Bank, RS Baru, Job Sawit, Peleburan, Carstealing, Oilman, Lumberjack, Tol Flint/Penambang, Penjara Federal, Pasar, Bandara, Kantor Ayam, Rusun Suroh/Warbun, Warung Ganton, Bengkel, Lounge, dll.) sudah termigrasi. |
| `mapping.pwn` — Material & Rebranding | 38.529 `SetDynamicObjectMaterial` + 1.493 `SetDynamicObjectMaterialText` (teks `HOPE INDO` / `HOPEINDO`) | 38.529 Material + 1.493 MaterialText (167+ hunk rebrand ke `KOTA IMPIAN`) | **`[SUDAH]`** | Rebranding material teks sudah 100% ke `KOTA IMPIAN`. |
| `mapping.pwn` — `RemoveBuildingForPlayer` | 758 panggilan aktif (**669 unik**) | 682 panggilan aktif (**641 unik**) | **`[PARSIAL]`** | **BUG KRITIS:** 28 panggilan unik hilang karena penutup komentar `*/` di L95730 (`/*// Pemerintah Disnaker`) ikut terhapus saat deduplikasi, membuat blok L95701–L95772 ter-komentar! |
| `FerrisWheels.pwn` | 3 `CreateObject` (Santa Maria Beach) | `ferris_wheels.pwn` (3 `CreateObject`) | **`[SUDAH]`** | Aktif di `server/config.json`. |
| Objek statis & dinamis di dalam `Main.pwn` / `SERVER/` (di luar `mapping.pwn`) | **321** `CreateDynamicObject` + **6** `RemoveBuildingForPlayer` di 39 file | 13 panggilan dinamis di 8 file `server/src/` | **`[PARSIAL]`** | Rincian di Sub-bagian 2.2. |

#### Rincian 28 `RemoveBuildingForPlayer` yang Ter-Swallow di `server/filterscripts/mapping.pwn` (L95701–L95772)

| Area (Komentar Sumber) | Jumlah | Contoh Model & Koordinat | Dampak In-Game |
|---|---:|---|---|
| `// Terminal San Fiero` (area LV) | 8 | Model `8839`, `8931`, `718` (4×), `1344` (2×) di `(2147..2181, 1403..1443)` | Objek asli GTA menumpuk dengan mapping terminal. |
| `// Terminal Bus + Greenmart` (Blueberry) | 13 | Model `12956`, `12861`, `13195`, `1449`, `1450`, `1438`, `1440`, `1431`, `1426`, `12805`, `13191` di `(24..96, -304..-252)` | **Tinggi!** Tepat di area **Terminal Bus Kota** (`map-data.js`: `job_bus` `85.4, -298.3`) & `Warung 24/7 Terminal Bus` (`25.2, -274.1`). |
| `// HOPE INDO` (Vinewood Sign) | 3 | Model `13831`, `13759`, `13722` di `(1413.41, -804.74, 83.44)` | Tanda VINEWOOD asli bisa menimpa tanda KOTA IMPIAN. |
| `// Kargo` (Easter Basin SF) | 4 | Model `10773`, `10832`, `968`, `966` di `(-1737..-1711, 31..65)` | Palang & bangunan dermaga kargo asli tidak terhapus (diperlukan saat migrasi job Hauling/Kargo). |

### 2.2 Objek Dunia di Luar `mapping.pwn` (Kode Gamemode Lama)

| File Sumber (`GAMEMODE/gamemodes/`) | Jumlah Objek / Remove | Fungsi di GM Lama | Status | Catatan Migrasi |
|---|---:|---|---|---|
| `SERVER/vehicles/vehicles_functions.inc` | 176 `CreateDynamicObject` | 155 attach aksesoris mobil faksi (lampu rotator, sirine, livery), 19 donasi, 2 `vehicle_object` modshop | **`[BELUM]`** | Perlu saat migrasi Modshop (`vehicle_object`) & livery kendaraan faksi. |
| `SERVER/jobs/bus/bus_funcs.inc` | 48 `CreateDynamicObject` | 44 attach papan rute/livery ke kendaraan bus kerja | **`[PARSIAL]`** | Job bus sudah jalan di `job_worker.inc`, namun belum memakai livery/stiker tempel bus. |
| `SERVER/jobs/tailor/tailorv2_functions.inc` | 11 `CreateDynamicObject` | Mesin jahit / meja olah kain per pemain | **`[BELUM]`** | Ikut migrasi job Tailor. |
| `SERVER/jobs/RicycleJob/recycler_functions.inc` | 8 `CreateDynamicObject` | 4 mesin daur ulang `(29.5, 1345..1384, 15.2)` + 4 boks konveyor `(-1484..-1446, 2583.6, 29.5)` | **`[BELUM]`** | Ikut migrasi job Recycler. |
| `SERVER/jobs/delivery/deliveryside_functions.inc` | 8 `CreateDynamicObject` | Livery `ShopeeXpress` (model `19482`) ditempel ke van kurir | **`[PARSIAL]`** | Sidejob Kurir Paket sudah aktif di `job_worker.inc`, livery opsional. |
| `SERVER/FractionPlayer/Police/sapd_functions.inc` | 7 `CreateDynamicObject` | 3 prop lapangan SAPD (Cone `1238`, Roadblock `1422`, Ranjau/Spike `2899`) + 4 efek api peleburan barang haram `(2618..2619, 2830..2831, 10.6)` | **`[BELUM]`** | Perlu untuk peningkatan SAPD (`/cone`, `/roadblock`, `/spike`, `/melt`). |
| `SERVER/jobs/hauling/kargo_func.inc` | 6 `CreateDynamicObject` | Stiker/livery truk Pertamina (`19482`) | **`[BELUM]`** | Ikut migrasi job Hauling/Kargo. |
| `SERVER/jobs/mixer/function.inc` | 6 `RemoveBuildingForPlayer` | Hapus 6 kursi model `1282` di area Mixer `(-2406..-2392, 2351..2354, 4.65)` | **`[BELUM]`** | Ikut migrasi job Mixer (pindahkan ke `mapping.pwn` bila job dimigrasi). |
| `SERVER/jobs/mowingjob/mowerside_functions.inc` | 5 `CreateDynamicObject` | 1 rumput dinamis (`14402`) + 3 pagar (`970`) + 1 papan (`2662`) di `(2113..2124, -1185..-1177)` | **`[BELUM]`** | Ikut migrasi sidejob Mowing. |
| `SERVER/jobs/farmer/petani_functions.inc` | 4 `CreateDynamicObject` | Tanaman ladang (Padi/Cabe/Tebu) | **`[BELUM]`** | Ikut migrasi job Petani. |
| `SERVER/Main.pwn` (Barrier Tol) | 3 `CreateDynamicObject` | Palang tol (`966`/`968`) | **`[SUDAH]`** | Sudah digantikan `world_tolls.inc` (10 gerbang tol aktif). |
| `SERVER/PlayerStuff/player_login.inc` | 3 `CreateDynamicObject` | 3 papan latar login (model `1681`) di Bandara | **`[GANTI/OBSOLETE]`** | Digantikan Loading Screen Tuff + Login UI CEF. |
| Sistem dinamis lain (`Dynamic_Atm`, `Button`, `Ladang`, `Gate`, `Robbery`, `Uranium`, `Hunting`, `Label`, `Drop`, dll.) | 1–2 per modul (spawn dari DB) | Objek spawn berbasis baris SQL | **`[SUDAH]` / `[BELUM]`** | Lihat Tabel 2.3 di bawah. |

### 2.3 Perbandingan 1-per-1 Seluruh Titik Dunia & Pintu Teleport (`hope3.0.sql` vs `server/sql/` + `map-data.js`)

| Kategori Titik Dunia | Sumber (`hope3.0.sql`) | Target (`server/sql/` & `src/`) | Cocok `<5m` | Status | Keterangan |
|---|---:|---:|---:|---|---|
| **Pintu Teleport (`doors` → `world_doors`)** | **21** pintu | **21** pintu (`004_world_access.sql`) | **21 / 21** | **`[SUDAH]`** | 100% cocok: Bahamas East LS (`int=2,vw=55`), Pintu Penjara Federal, Recycler (`int=6`), Bandara Int., MOLUCCAS (`int=3`), Boxing (`int=7`), Bahamas LV (`int=3,vw=100`), Bahamas SF (`int=17,vw=5`), SYNDICATE (`int=12`), Gedung Bintang, Ammunation (`int=7`), Kantin Penjara, STAFF ONLY (`int=3,vw=1`), VVIP ROOM (`int=3,vw=1`), Penambang (`int=10,vw=1`), Dragon Casino (`int=10`), Helipad EMS (`int=5,vw=5`), LA BOLD (`int=1`), Gangsta Park Cips (`int=12,vw=1`), OPM STILLYOMAN (`int=9`), NetherMC (`int=4`). |
| **Gerbang Dinamis (`gate` → `world_gates`)** | 5 | 5 (`004_world_access.sql`) | **5 / 5** | **`[SUDAH]`** | Koordinat buka/tutup & akses faksi termigrasi. |
| **Tombol Keypad (`buttons` → `world_buttons`)** | 21 | 21 (`004_world_access.sql`) | **21 / 21** | **`[SUDAH]`** | Terintegrasi `OxTarget_AddModel(2886)`. |
| **NPC Aktor (`actors` → `world_actors`)** | 7 | 7 (`004_world_access.sql`) + NPC Payday/Rental/Asuransi/Dokter | **7 / 7** | **`[SUDAH]`** | Seluruh NPC layanan terintegrasi `ox_target`. |
| **Label 3D (`label_fivem` → `world_labels`)** | 23 | 23 (`004_world_access.sql`) | **23 / 23** | **`[SUDAH]`** | — |
| **Map Icons (`icons` 15 + `iconmaps` 12 → `world_map_icons` + `map-data.js`)** | 27 | 15 DB + **67 landmark** di `map-data.js` (17 tipe blip SVG GTA V) | 100% area inti | **`[SUDAH]`** | Peta CEF Pause + Minimap FiveM menggantikan radar native. |
| **ATM (`atms` → `atms`)** | 11 | 11 unik (`003a` + `003d`) | **11 / 11** | **`[SUDAH]`** | Terintegrasi `ox_target` (bebas blip ATM di peta sesuai desain). |
| **Warung & Toko Baju (`warung` → `shops` + `clothing_shops`)** | 36 | 15 `shops` + 9 `clothing_shops` (terkonsolidasi tanpa duplikat) | **36 / 36** (22 shop + 14 baju) | **`[SUDAH]`** | 0 lokasi hilang; semua 36 titik masuk radius `<5m`. |
| **Garasi Umum (`public_garage` → `public_garages`)** | 36 | 36 (`005_vehicles.sql`) | **36 / 36** | **`[SUDAH]`** | — |
| **Pasar Kota (`pasar` → `pasar_points`)** | 8 | 8 (`006_jobs_pasar.sql`) | **8 / 8** | **`[SUDAH]`** | — |
| **Rental Kendaraan (`bike_rentals` → `vehicle_rentals`)** | 1 | 1 (`005_vehicles.sql`, Bandara) | **1 / 1** | **`[SUDAH]`** | Terintegrasi NPC skin `171` (`ox_target`). |
| **Titik Perampokan (`robbery` → `robbery_points`)** | 20 | 11 deduplicated (`007_factions_crime.sql`) | **20 / 20** (`<1m`) | **`[SUDAH]`** | 9 baris duplikat koordinat di sumber dibersihkan di target; model brankas `2332` di `ox_target`. |
| **Ladang Kanabis (`ladang` → `ladang_points`)** | 24 | 24 (`007_factions_crime.sql`) | **24 / 24** | **`[SUDAH]`** | Model `19473` di `ox_target`. |
| **Titik Uranium (`uranium` → `uranium_points`)** | 31 | 31 (`007_factions_crime.sql`) | **31 / 31** | **`[SUDAH]`** | Model `3632` di `ox_target`. |
| **Titik Berburu (`hunting` → `hunting_points`)** | 22 | 22 (`007_factions_crime.sql`) | **22 / 22** | **`[SUDAH]`** | — |
| **Gerbang Tol (`world_tolls`)** | Hardcoded di `Main.pwn` | 10 (`004_world_access.sql`) | 100% | **`[SUDAH]`** | — |
| **Rusun (`dynamic_rusun`)** | 7 unit (East LS `2205..2233, -1180..-1165`) | 0 | 0 / 7 | **`[BELUM]`** | Lihat analisis bentrok VW/Interior di bawah! |
| **Gudang Sewa (`gudang`)** | 2 lokasi (Willowfield `2075.6, -2033.3` & Fort Carson `-134.6, 1116.7`) | 0 | 0 / 2 | **`[BELUM]`** | Bisa memakai sistem `storages` + pintu/akses sewa. |
| **Objek Dinamis DB (`objects`)** | 9 objek dekorasi (area Temple/Market `1005..1009, -1365..-1355`) | 0 | 0 / 9 | **`[BELUM]`** | Model `12943, 19899, 19815, 970, 19872, 1081, 1096`. |
| **Speed Camera (`speedcameras`)** | 22 kamera tilang kecepatan | 0 | 0 / 22 | **`[BELUM]`** | Tersebar di LS, Red County, East Beach. |
| **Tong Sampah / Rongsokan (`trash`)** | 79 titik | 0 | 0 / 79 | **`[BELUM]`** | Terkait job Recycler / Rongsokan. |
| **Mesin Slot Kasino (`slotmachine`)** | 66 unit | 0 | 0 / 66 | **`[BELUM]`** | Terkait mini-game kasino (`Dragon Casino`). |
| **Soket Listrik (`socket`)** | 15 titik | 0 | 0 / 15 | **`[BELUM]`** | Terkait job Teknisi Listrik (`electrican`). |
| **Tanaman Ladang (`weeds`) & Checkpoint Balap (`race_cps`)** | 10 `weeds` + 25 `race_cps` | 0 | 0 / 35 | **`[BELUM]`** | Terkait job Petani & sistem Balap (`systems_race`). |

### 2.4 Analisis Potensi Bentrok Koordinat, Interior & Virtual World

| Lokasi / Entitas Sumber (`[BELUM]`) | Koordinat / Int / VW Sumber | Risiko Bentrok dengan Target (`D:\SERVER_SAMP_CEF` / `map-data.js`) | Mitigasi Wajib Saat Migrasi |
|---|---|---|---|
| **7 Unit `dynamic_rusun`** | Ext: `(2205.1..2233.2, -1180.6..-1165.9, 25.9)`<br>Int: `(2233.73, -1115.19, 1050.88)` **`Int=5, VW=0`** (semua 7 unit sama!) | **1. BENTROK VW/INTERIOR KRITIS:** Ketujuh unit rusun di dump lama memakai `VW=0` pada interior yang sama (`Int=5`), sehingga semua pemilik rusun masuk ke ruangan yang sama! Selain itu `world_doors` #5 (`Helipad EMS`) juga memakai `Int=5, VW=5`.<br>**2. Kedekatan Eksterior:** Berjarak hanya **16–20 meter** dari `Garasi Umum Timur` (`map-data.js`: `2217.08, -1164.36`). | Wajib tetapkan skema namespace VW terisolasi: mis. **`VW = 2000 + rusun_id`** (Rusun), **`VW = 3000 + house_id`** (Rumah), **`VW = 4000 + family_id`** (Markas Gang), agar 0 bentrok dengan `world_doors` (`VW 0..100`). Gunakan interaksi `ox_target` pada pintu rusun agar tidak menumpuk dengan prompt `E` Garasi Umum Timur. |
| **9 Objek tabel `objects`** | `(1005.6..1009.7, -1365.3..-1355.2, 10.6..15.4)` `Int=0, VW=0` | Berjarak ~75m utara dari `Depot Kurir Paket` (`map-data.js`: `1000.69, -1432.98`). | Cek visual in-game sebelum impor apakah sudah tercakup di `mapping.pwn` atau area bengkel/event lama. |
| **22 `speedcameras`** | `speedcam #11` di `(1283.2, -1857.7, 13.5)` | Hanya **20 meter** dari `Toko Baju Commerce` (`1293.59, -1874.64`), masih aman karena kamera berada di badan jalan raya. | Pastikan radius deteksi hanya berlaku saat pemain berstatus `PLAYER_STATE_DRIVER` dengan kecepatan > `speedLimit`. |
| **15 `socket` (Teknisi Listrik)** | `socket #3` di `(2038.2, -1408.8, 16.7)` | **32 meter** dari `Garasi Umum Kota / Jefferson` (`2006.65, -1414.15`). | Gunakan `ox_target` pada objek panel listrik khusus agar tidak bertabrakan dengan interaksi garasi. |
| **2 `gudang`** | Gudang #2 `(-134.6, 1116.7, 20.2)` | **66 meter** dari `Garasi Bengkel Kota` (`-81.57, 1077.44`) — aman. | Tambahkan ke `map-data.js` sebagai sub-ikon opsional jika fitur gudang diaktifkan. |
| **28 `RemoveBuildingForPlayer` ter-komentar di `mapping.pwn`** | Terminal Bus Blueberry (`24..96, -304..-252`), LV (`2147..2181`), Vinewood (`1413,-804`), Kargo SF (`-1737,31..65`) | **Bentrok visual langsung** di Terminal Bus Blueberry (`job_bus` & `warung_bus` di `map-data.js`) dan area Kargo SF bila job Hauling dimigrasi. | **Prioritas P0 Fase 1:** Pulihkan penutup `*/` di L95708 `server/filterscripts/mapping.pwn` agar 28 `RemoveBuildingForPlayer` kembali aktif. |

---

## Domain 3: Database & Skema SQL

### 3.1 Ringkasan Perbandingan Arsitektur Database

| Aspek | Sumber (`GAMEMODE/database/hope3.0.sql`) | Target (`D:\SERVER_SAMP_CEF/server/sql/001..013`) |
|---|---|---|
| Jumlah Tabel | **92 tabel** (+ 14 nama tabel/referensi usang di kode Pawn yang tidak ada di dump) | **49 tabel** (ter-normalisasi) |
| Storage Engine | Campuran `InnoDB` & `MyISAM` (rawan korup & tanpa transaksi) | **100% `InnoDB`** (transaksi atomik `Econ_*` aktif) |
| Charset / Collation | Mayoritas `latin1`, sebagian `utf8mb4` | **100% `utf8mb4` / `utf8mb4_unicode_ci`** |
| Foreign Key & Integritas | **0 Foreign Key** | **35+ Foreign Key** relasional (`ON DELETE CASCADE` / `SET NULL`) |
| Keamanan Query | 169 titik risiko SQL injection (`%s` di `mysql_format`), 203 `mysql_query` sinkron | 0 `%s` di `mysql_format` (wajib `%e`), 100% async `mysql_tquery`/`mysql_pquery` |
| Hash Kata Sandi | `SHA256_PassHash` + `salt` 16-char dari `random()` (lemah) | `samp_bcrypt` (cost 12, standar industri) |

### 3.2 Pemetaan 1-per-1 Seluruh 92 Tabel `hope3.0.sql` terhadap `server/sql/`

#### A. Akun, Karakter, Moderasi & Log (17 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `playerucp` | 8 | InnoDB/latin1 | `users` (`001_init.sql` + `003c1`) | **`[PARSIAL]`** | `users` punya `role`, `max_chars`, `admin_hidden`, `last_ip`, `last_serial`, `password_hash` (bcrypt); **belum punya** `discord_id`, `verify_code`, `extrac`, `reedem` (untuk Bot Discord UCP). |
| `player_characters` | **194** | InnoDB/latin1 | `characters` (50 kol) + `player_documents` + `player_warns` | **`[PARSIAL]`** | Target memecah desain 194 kolom yang membengkak menjadi normal. Kolom lama yang **belum ada**: VIP (`Vip`, `VipTime`, `VipName`, `TheStars`, `VehicleExtraSlots`), `RedMoney` (uang kotor), `Gopay`, `BankPin`, `PhoneBattery`/`AirplaneMode`/`Ringtone`, `BodyHeight`/`BodyWeight`, senjata persisten (`Gun1..13`/`Ammo1..13`), luka per organ (`Head/Stomach/Arms/Feet`), SKCK/SKS/WeaponLic/SIM A-B-C terpisah + masa berlaku, properti (`OwnedHouse`, `HasRusunID`, `HasGudangID`, `Workshop`), cooldown sidejob (`Mower/Trashmaster/Sweeper/Forklift`), `Sawit`, `ClaimSP`/`Starterpack`, `VotePilkada`. |
| `player_bans` | 9 | MyISAM/latin1 | `bans` (`002` + `003c2`, 15 kol) | **`[SUDAH]`** | Target jauh lebih lengkap (serial ban, soft revoke `revoked_at/by/reason`, FK ke `users`). |
| `warninglogs` | 5 | InnoDB/latin1 | `player_warns` (`003c2`, 12 kol) | **`[SUDAH]`** | Target mendukung active/revoked status + FK. |
| `reports` | 5 | InnoDB/latin1 | `admin_reports` + `admin_report_messages` (`003c3`/`003c4`) | **`[SUDAH]`** | Target mendukung tiket interaktif 2-arah + riwayat pesan + UI `/tiket`. |
| `adminlogs` | 5 | InnoDB/latin1 | `audit_logs` (`002_m1_core_rp.sql`) | **`[SUDAH]`** | Terkonsolidasi ke `audit_logs` dengan kategori. |
| `playerlogs` | 5 | InnoDB/latin1 | `audit_logs` | **`[SUDAH]`** | Terkonsolidasi. |
| `factionlogs` | 5 | InnoDB/latin1 | `faction_duty_logs` + `audit_logs` | **`[SUDAH]`** | — |
| `logpay` | 6 | MyISAM/latin1 | `bank_transactions` + `audit_logs` | **`[SUDAH]`** | Terintegrasi transaksi atomik `Econ_*`. |
| `transferlogs` | 5 | InnoDB/utf8mb4 | `bank_transactions` (`003a_economy.sql`) | **`[SUDAH]`** | — |
| `loglogin` | 5 | MyISAM/latin1 | `audit_logs` (`auth`/`login`) | **`[GANTI/OBSOLETE]`** | **Bahaya di GM lama:** `loglogin` menyimpan kolom `password`! Wajib jangan dimigrasi mentah; audit login sudah aman di `audit_logs`. |
| `discordlog` | 3 | InnoDB/latin1 | — | **`[BELUM]`** | Dapat diganti tabel `discord_log_queue` untuk konsumsi Bot v2. |
| `familieslogs` | 5 | InnoDB/latin1 | — (bisa pakai `audit_logs`) | **`[BELUM]`** | Terkait sistem multi-gang `families`. |
| `blacklist_players` | 21 | InnoDB/latin1 | — | **`[BELUM]`** | Blacklist per faksi (SAPD/Pemda/EMS/dll) dengan durasi; di target sebaiknya dinormalisasi (`faction_blacklists(id, char_id, faction_id, issuer_id, reason, expires_at)`). |
| `damagelogs` | 6 | InnoDB/latin1 | — | **`[BELUM]`** | Log luka tembak/pukul per bagian tubuh. |
| `voucher` | 4 | MyISAM/latin1 | — | **`[BELUM]`** | Sistem kode kompensasi / redeem voucher. |
| `capres` | 4 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Sistem Pemilu/Pilkada kota. |

#### B. Ekonomi, Inventory, Toko & Tagihan (8 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `atms` | 9 | MyISAM/latin1 | `atms` (`003a`, `003d`, 10 kol) | **`[SUDAH]`** | 11/11 koordinat sudah termigrasi. |
| `inventory` | 5 | InnoDB/latin1 | `character_inventory` (4 kol) + `items` (16 kol) | **`[SUDAH]`** | Normalisasi berbasis `item_id` FK (bukan string nama item). **Catatan:** perlu tambah ~74 item baru + naikkan `MAX_ITEM_CATALOG`. |
| `dropped` | 10 | InnoDB/latin1 | `dropped_items` (`003b`, 11 kol) | **`[SUDAH]`** | — |
| `warung` | 9 | InnoDB/latin1 | `shops` (12 kol) + `shop_items` + `clothing_shops` | **`[PARSIAL]`** | Lokasi 36/36 `[SUDAH]`, namun kepemilikan warung oleh pemain (`ShopOwner`, `ShopMoney`) `[BELUM]`. |
| `invoices` | 6 | InnoDB/latin1 | `player_bills` (`011_documents_billing.sql`, 13 kol) | **`[SUDAH]`** | Target jauh lebih lengkap (`society`, `pay_method`, `status`, `paid_at`). |
| `pasar` | 7 | InnoDB/latin1 | `pasar_points` + `pasar_prices` (`006_jobs_pasar.sql`) | **`[SUDAH]`** | 8/8 titik cocok; tinggal tambah baris harga item baru saat job lain dimigrasi. |
| `stuffs` | 16 | InnoDB/latin1 | `factions.vault_balance` (kas faksi) | **`[PARSIAL]`** | Kas 7 faksi sudah dipindah ke kolom `factions.vault_balance`; stok showroom global (`ShowroomStock`) & `globaltime_rusun` belum ada. |
| `lumbung` | 2 | MyISAM/latin1 | — | **`[BELUM]`** | Stok lumbung hasil panen job Petani. |

#### C. Properti & Penyimpanan (11 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `house` | 46 | InnoDB/latin1 | — | **`[BELUM]`** | Rumah pribadi, kunci tamu, garasi/helipad rumah, interior kustom. |
| `player_housestorage` | 5 | InnoDB/latin1 | — (bisa pakai `storages` `owner_type='house'`) | **`[BELUM]`** | Arsitektur `storages` + `storage_items` di target sudah siap menampung storage rumah tanpa tabel terpisah! |
| `house_garkot` | 11 | InnoDB/latin1 | — | **`[BELUM]`** | Garasi menempel pada rumah. |
| `dynamic_rusun` | 16 | InnoDB/latin1 | — | **`[BELUM]`** | 7 unit rusun sewa berkala. |
| `player_rusunstorage` | 5 | InnoDB/latin1 | — (bisa pakai `storages` `owner_type='rusun'`) | **`[BELUM]`** | Pakai sistem `storages` terpadu. |
| `gudang` | 8 | InnoDB/latin1 | — | **`[BELUM]`** | 2 lokasi gudang sewa. |
| `player_gudang` | 5 | InnoDB/latin1 | — (bisa pakai `storages` `owner_type='gudang'`) | **`[BELUM]`** | Pakai sistem `storages` terpadu. |
| `business` | 22 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Bisnis pemain (non-aktif di `Main.pwn` lama, namun skemanya ada). |
| `workshop` | 12 | MyISAM/latin1 | — | **`[BELUM]`** | Bengkel bisnis milik pemain + karyawan + komponen. |
| `private_garage` | 11 | InnoDB/latin1 | — | **`[BELUM]`** | Garasi pribadi berpemilik. |
| *(Target Baru)* | — | — | `storages` + `storage_items` (`003b`, `013`) | *(Baru di CEF)* | Sistem loker & brankas universal (2 loker bersama model `19918` + 8 brankas faksi + bagasi kendaraan). |

#### D. Kendaraan & Lalu Lintas (7 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `player_vehicles` | **69** | MyISAM/latin1 | `vehicles` (`005_vehicles.sql`, 26 kol) + `vehicle_catalog` (62 model) | **`[PARSIAL]`** | Core kepemilikan, parkir, asuransi, bahan bakar, kunci, harga `[SUDAH]`. Kolom **belum ada**: `Mod0..16`, `Paintjob`, `Neon`, `Damage0..3`, `LockTire`, `EngineUpgrade`, `BodyUpgrade`, `Weapon1..3/Ammo1..3`, `Impounded*`, `PlateTime/PlateOwned`, `Rental`, `Housed`, `Helipad`, `Families`, `Donation`. |
| `vehicle_bagasi` | 5 | InnoDB/latin1 | `storages` (`owner_type='vehicle'`) + `storage_items` | **`[SUDAH]`** | Sudah terpadu di sistem inventory 2-kolom + hitbox `ox_target` bagasi (`boot`). |
| `public_garage` | 11 | InnoDB/latin1 | `public_garages` (`005_vehicles.sql`, 12 kol) | **`[SUDAH]`** | 36/36 titik cocok. |
| `bike_rentals` | 12 | InnoDB/latin1 | `vehicle_rentals` (`005_vehicles.sql`, 14 kol) | **`[SUDAH]`** | 1/1 titik cocok. |
| `vehicle_object` | 16 | InnoDB/latin1 | — | **`[BELUM]`** | Stiker/aksesoris objek tempel modshop (6 contoh baris di dump). |
| `player_factionvehicle` | 19 | InnoDB/latin1 | — (saat ini faksi spawn kendaraan dinamis di memori) | **`[BELUM]`** | Kendaraan faksi persisten per garasi faksi. |
| `speedcameras` | 7 | InnoDB/latin1 | — | **`[BELUM]`** | 22 kamera kecepatan tilang otomatis. |

#### E. Faksi, Kepolisian, Gang & Brankas Faksi (21 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `brankas_police`, `polisi_brankas`, `brankas_ems`, `ems_brankas`, `brankas_bengkel`, `bengkel_brankas`, `brankas_gojek`, `trans_brankas`, `pemerintah_brankas` (9 tabel) | 2–5 | InnoDB/latin1 | `factions.vault_balance` + `storages` (`owner_type='faction'`) | **`[SUDAH]`** | 9 tabel terpecah di GM lama **berhasil disatukan** ke `factions` + `storages` (jauh lebih bersih!). |
| `brankas_lounges` | 18 | InnoDB/latin1 | `storages` (`faction=5`) | **`[PARSIAL]`** | Brankas faksi Pedagang sudah ada, namun 18 item bahan/makanan restoran khusus belum ada di katalog `items`. |
| `criminallogs` | 4 | InnoDB/latin1 | `criminal_records` (`007_factions_crime.sql`, 9 kol) | **`[SUDAH]`** | — |
| `families` | 41 | InnoDB/latin1 | `factions` (`id=8` tunggal) | **`[PARSIAL]`** | Target baru punya 1 slot faksi badside statis; butuh tabel `families` + `family_members` bila ingin multi-gang dinamis (`/famcreate`). |
| `badside_brankas` | 5 | InnoDB/latin1 | `storages` (`owner_type='family'`) | **`[PARSIAL]`** | Siap dipakai begitu multi-gang `families` ditambahkan. |
| `families_garage` | 13 | InnoDB/latin1 | — | **`[BELUM]`** | Garasi khusus per gang/family. |
| `factiongarage` | 12 | InnoDB/latin1 | `factions.garage_*` / `spawn_*` | **`[PARSIAL]`** | Saat ini 1 garasi per faksi di kolom `factions`; tabel terpisah hanya perlu bila 1 faksi butuh multi-garasi. |
| `arrestrecord` | 4 | InnoDB/utf8mb4 | `criminal_records` | **`[GANTI/OBSOLETE]`** | Tercakup oleh `criminal_records` (tinggal tambah kolom `record_type`). |
| `charges` | 6 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Dakwaan aktif SAPD (MDC lanjutan). |
| `warrants` | 5 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Surat DPO / penangkapan aktif SAPD. |
| `bulletin` | 5 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Papan pengumuman internal MDC SAPD. |
| `crimebroadcast` | 4 | InnoDB/utf8mb4 | — | **`[BELUM]`** | Riwayat siaran kriminal SAPD. |
| `emergencylog` | 7 | InnoDB/utf8mb4 | — (saat ini memori `FACTION_DISPATCH_MAX=8`) | **`[BELUM]`** | Riwayat panggilan 911/EMS persisten di DB. |

#### F. Dunia Dinamis, Kriminal, Pekerjaan, Gaya Hidup & Smartphone (28 Tabel)

| Tabel Lama (`hope3.0.sql`) | Kolom | Engine/Charset | Tabel Target (`server/sql/`) | Status | Perbedaan Kunci & Catatan |
|---|---:|---|---|---|---|
| `doors`, `gate`, `buttons`, `actors`, `label_fivem` (5 tabel) | 10–27 | Campuran | `world_doors`, `world_gates`, `world_buttons`, `world_actors`, `world_labels` (`004`) | **`[SUDAH]`** | 100% koordinat cocok. |
| `icons` (15) + `iconmaps` (12) | 7 | InnoDB | `world_map_icons` (15) + `map-data.js` (67) | **`[SUDAH]`** | — |
| `robbery`, `ladang`, `uranium`, `hunting` (4 tabel) | 9–10 | Campuran | `robbery_points`, `ladang_points`, `uranium_points`, `hunting_points` (`007`) | **`[SUDAH]`** | 100% koordinat cocok. |
| `contacts` | 7 | InnoDB/latin1 | `phone_contacts` (`008_lifestyle.sql`, 5 kol) | **`[PARSIAL]`** | Belum ada kolom `unread_count` & `is_blocked`. |
| `whatsapp_chats` | 5 | InnoDB/latin1 | `phone_messages` (`008_lifestyle.sql`, 6 kol) | **`[SUDAH]`** | Target lebih baik (eksplisit `sender_number` & `receiver_number`). |
| `tweets` + `yellowpages` (2 tabel) | 5–6 | InnoDB/latin1 | `phone_posts` (`008_lifestyle.sql`, 7 kol, `post_type`) | **`[SUDAH]`** | Disatukan rapi lewat `post_type`. |
| `tweetlogs` | 4 | InnoDB/latin1 | `audit_logs` / `phone_posts` | **`[GANTI/OBSOLETE]`** | Duplikat log tweet. |
| `toys` | 50 | MyISAM/latin1 | `character_toys` (`008_lifestyle.sql`, 15 kol) | **`[SUDAH]`** | Normalisasi per baris slot (bukan 50 kolom flat `Slot0..3`). |
| `clothes_wardrobe` | 47 | InnoDB/latin1 | `character_wardrobe` (`008_lifestyle.sql`, 5 kol) | **`[PARSIAL]`** | Target baru menyimpan `skin_id` + `label`, belum menyimpan preset 4 aksesoris (`acc0..3`) per outfit. |
| `objects` | 10 | InnoDB/latin1 | — | **`[BELUM]`** | 9 objek dekorasi dinamis admin. |
| `objecttext` | 15 | InnoDB/latin1 | — | **`[BELUM]`** | Teks 3D pada objek dinamis admin. |
| `tags` | 15 | InnoDB/latin1 | — | **`[BELUM]`** | Grafiti / spray tag dinding 3D pemain. |
| `slotmachine` | 9 | InnoDB/latin1 | — | **`[BELUM]`** | 66 mesin slot kasino. |
| `trash` | 11 | MyISAM/latin1 | — | **`[BELUM]`** | 79 tong sampah/rongsokan dinamis. |
| `socket` | 7 | InnoDB/utf8mb4 | — | **`[BELUM]`** | 15 panel listrik job Teknisi Listrik. |
| `weeds` | 6 | InnoDB/latin1 | — | **`[BELUM]`** | 10 tanaman ladang petani. |
| `race_list` + `race_cps` (2 tabel) | 4–7 | InnoDB/latin1 | — | **`[BELUM]`** | Sistem trek balapan buatan pemain (25 CP di dump). |
| `weaponsettings` | 10 | MyISAM/latin1 | — | **`[BELUM]`** | Posisi offset senjata menempel di tubuh (25 contoh baris). |
| `weapon_factions` | 4 | InnoDB/latin1 | — | **`[GANTI/OBSOLETE]`** | Tidak ter-`#include` di `Main.pwn` lama; senjata faksi sebaiknya pakai `storages` / `character_inventory`. |

*Catatan Referensi Kode Tanpa Tabel di Dump:* Di kode Pawn lama ditemukan referensi query ke `underground` (`Dynamic_Basement`), `WORKSHOPS` (`Dynamic_Workshop` case-sensitive di Linux!), `bisnis`, `plants`, `rusuns`, `gojek_brankas`, `brankas_pemerintah`, `damages` — semuanya berasal dari file *unused* atau inkonsistensi kapitalisasi nama tabel.

### 3.3 Catatan Kompatibilitas Jika Data Pemain Lama Ingin Diimpor

1. **Rekomendasi Utama (Tetap DB Bersih):** Sejalan dengan keputusan arsitektur sebelumnya, mulai dengan database bersih (`samp_cef_rp`) dan **hanya migrasi data lokasi dunia/konfigurasi non-pemain** (mis. 7 `dynamic_rusun`, 2 `gudang`, 22 `speedcameras`, 15 `socket`, 79 `trash`, 66 `slotmachine`).
2. **Bila Suatu Saat Data Akun/Karakter Lama Wajib Diimpor (ETL Script):**
   - **Password Tidak Bisa Dikonversi:** `playerucp` memakai `SHA256(pass + salt)`, sedangkan `users` memakai `bcrypt`. Solusi aman: impor `users` dengan flag `must_reset_password = 1` + kolom `discord_id` dari `playerucp.DiscordID`, lalu wajibkan pemain reset sandi via Bot Discord / verifikasi ulang, ATAU tambahkan *dual-verify fallback* sementara di `auth_system.inc` yang otomatis meng-upgrade hash ke bcrypt saat login pertama.
   - **Pemetaan ID:** `player_characters.Char_UCP` (string) harus di-join ke `users.id` (INT FK); `inventory.invItem` (string) harus dipetakan ke `items.id` (INT FK) setelah katalog 101 item lengkap; `toys` (50 kolom) di-*unpivot* menjadi maks 4 baris di `character_toys`; `player_vehicles` dipetakan ke `vehicles` + `vehicle_catalog`.

---

## Domain 4: Fitur Gameplay, Pekerjaan, Faksi & Command

### 4.1 Pekerjaan Legal & Sidejob (`SERVER/jobs/` vs `server/src/jobs/`)

| Sistem Pekerjaan | Sumber (`GAMEMODE/gamemodes/SERVER/jobs/`) | Target (`server/src/jobs/`) | Status | Catatan Gap |
|---|---|---|---|---|
| **Disnaker (Pusat Kerja)** | `Disnaker/disnaker_functions.inc` | `job_disnaker_pasar.inc` + CEF `job` | **`[SUDAH]`** | Terintegrasi `ox_target` & Dual-Channel GPS kuning. |
| **Pasar Kota** | `Dynamic_Pasar/dyn_pasar.inc` (8 titik) | `job_disnaker_pasar.inc` (`pasar_points` 8, `pasar_prices` 8) | **`[SUDAH]`** | Tinggal tambah entri harga komoditas baru saat 16 job lain dimigrasi. |
| **Penambang (Miner)** | `miner/minerv2_functions.inc` | `job_worker.inc` (`JOB_MINER`, 23 batu, sungai cuci polygon `E`, 3 tungku lebur) | **`[SUDAH]`** | Alur lengkap tambang → cuci batu → lebur → jual pasar. |
| **Tukang Kayu (Lumberjack)** | `lumberjack/lumber_functions.inc` | `job_worker.inc` (`JOB_LUMBERJACK`, 12 pohon, 3 meja kemas) | **`[SUDAH]`** | — |
| **Supir Bus** | `bus/bus_funcs.inc` | `job_worker.inc` (`JOB_BUS`, 3 rute: Bandara/Kanpol/RS) | **`[PARSIAL]`** | Rute & pembayaran jalan + GPS kuning; belum ada livery tempel bus (44 objek) & beberapa rute ekstra bila diinginkan. |
| **Sidejob Kurir Paket (Delivery)** | `delivery/deliveryside_functions.inc` | `job_worker.inc` (5 paket, $1.000, cooldown 180s) | **`[SUDAH]`** | — |
| **Petani (Farmer)** | `farmer/petani_functions.inc` (33 KB) + `lumbung` + `weeds` | — | **`[BELUM]`** | Beli bibit (Padi/Cabe/Tebu), tanam, panen, olah, setor lumbung. |
| **Teknisi Listrik (Electrician)** | `electrican/electric_funcs.inc` (135 KB, 2.835L) + 15 `socket` | — | **`[BELUM]`** | Job terbesar kedua; mendukung sistem grup (`/group`, `/takekit`) & mini-game panel listrik. |
| **Daur Ulang (Recycler / Rongsokan)** | `RicycleJob/recycler_functions.inc` + `Dynamic_Garbage` (79 `trash`) | — | **`[BELUM]`** | Cari rongsokan di 79 tong sampah → proses di 4 mesin daur ulang → jual pasar. |
| **Pencampur Beton (Mixer)** | `jobs/mixer/` (3 file) | — | **`[BELUM]`** | Memiliki mini-game TextDraw (harus dibuat versi CEF). |
| **Penjahit (Tailor)** | `tailor/tailorv2_functions.inc` + `tailor_forward.inc` | — | **`[BELUM]`** | Ambil kain → jahit pakaian → jual. |
| **Pabrik Ayam (Butcher)** | `chicken factory/butcher_functions.inc` | — | **`[BELUM]`** | Tangkap → potong → kemas ayam (mapping Kantor Ayam sudah ada di `mapping.pwn`!). |
| **Peternak Susu (Milker)** | `milker/milker_functions.inc` | — | **`[BELUM]`** | Perah susu → olah susu murni/olahan. |
| **Pekerja Minyak (Oilman)** | `oilman/oilman_function.inc` | — | **`[BELUM]`** | Mapping Oilman sudah ada di `mapping.pwn`! |
| **Nelayan (Fisherman)** | `fisherman/nelayan_funcs.inc` + `player_fishingactivity.inc` | — | **`[BELUM]`** | Sewa/spawn kapal + mini-game pancing + item Umpan/Ikan/Hiu/Penyu. |
| **Truk Kargo (Hauling)** | `hauling/kargo_func.inc` | — | **`[BELUM]`** | Pengiriman trailer kargo/Pertamina antar kota. |
| **Perkebunan Sawit** | `sawit/functions_sawit.inc` | — | **`[BELUM]`** | Mapping Job Sawit sudah ada di `mapping.pwn`! |
| **Sidejob Forklift** | `forklift/forkliftside_functions.inc` | — | **`[BELUM]`** | Sidejob pelabuhan + cooldown. |
| **Sidejob Pemotong Rumput (Mowing)** | `mowingjob/mowerside_functions.inc` | — | **`[BELUM]`** | Potong objek rumput dinamis `14402` + cooldown. |
| **Sidejob Penyapu Jalan (Sweeper)** | `sweeper/sweeper_functions.inc` | — | **`[BELUM]`** | Rute penyapu jalan + cooldown. |
| **Sidejob Truk Sampah (Trashmaster)** | `trashmaster/trashmaster_functions.inc` | — | **`[BELUM]`** | Rute angkut sampah + cooldown. |

### 4.2 Faksi, Organisasi & Aktivitas Kriminal (`FractionPlayer/` vs `server/src/factions/`)

| Sistem Faksi / Kriminal | Sumber (`GAMEMODE`) | Target (`server/src/factions/`) | Status | Catatan Gap |
|---|---|---|---|---|
| **Core 8 Faksi (Duty, Roster, Rank, Kas, Brankas, Garasi Dasar)** | 8 sub-folder `FractionPlayer/` | `faction_core.inc` + `faction_cef.inc` + `factions` (ID 1–8) + `storages` | **`[SUDAH]`** | UI CEF `faction` sudah rapi untuk semua 8 faksi. |
| **SAPD (Polisi)** | `Police/sapd_functions.inc` (180 KB) + `cmds_faction.inc` | `faction_services.inc` (`/borgol`, `/geledah`, `/tilang`, `/penjara`, `/bebaskan`, `/mdc`, `/buatsim`, `/911`, `/r`) | **`[PARSIAL]`** | **Belum:** `/taser`, `/togsiren`, `/flare`/`/destroyflare`, prop Cone/Roadblock/Ranjau, `/trace` (lacak HP/plat/Twitter), `/callsign`, `/makeskck`/`/takeskck`, `/makegunlic`/`/takegunlic`, `/giveplate`, `/melt` (peleburan barang haram), `/impound`, MDC `warrants`/`charges`/`bulletin`/`crimebroadcast`. |
| **EMS (Medis) & Dokter Lokal** | `EMS/ems.inc` (95 KB) + `[Althaf]/Dokterlokal` | `faction_services.inc` (`/obati`, `/tolong`, `/buatbpjs`) + `world_dokter.inc` (NPC skin `274`) | **`[PARSIAL]`** | **Belum:** `/tandu` (stretcher), `/makesks` (Surat Keterangan Sehat), sistem luka per bagian tubuh (`damagelogs`), log panggilan darurat DB (`emergencylog`). |
| **Pemerintah (Pemda)** | `Pemerintah/pemerintah_functions.inc` + `[Althaf]/Akses_Gov` | `faction_services.inc` (`/buatktp`, `/buatizinburu`) + `doc_system.inc` (`/docs`) | **`[PARSIAL]`** | **Belum:** `/ubahnamaktp`, `/makekta`, `/takektp`, sistem Pemilu/Pilkada (`capres`, `/vote`), panel akses pajak/ekonomi `Akses_Gov`. |
| **Bengkel (Mekanik)** | `Bengkel/bengkel_functions.inc` (259 KB!) | `faction_services.inc` (`/repair`, `/repaint`, `/belikomponen`) | **`[PARSIAL]`** | **Belum:** `/modif` (komponen modshop, paintjob, velg, neon, upgrade mesin/bodi), derek fisik `/tow`/`/untow`, bengkel dinamis `workshop`. |
| **Pedagang / Lounge** | `Pedagang/lounges_*.inc` | `faction_services.inc` + `FACTION_PEDAGANG_KITCHEN_*` | **`[PARSIAL]`** | Masak dasar sudah ada, namun 18 resep/stok bahan spesifik `brankas_lounges` (sambal, beras, ayam fillet, bakso, bubur pedas, choco matcha, dll.) belum ada di katalog `items`. |
| **Gojek & Trans (Taksi)** | `Gojek/` *(unused di Main.pwn)* + `Trans/trans_*.inc` | `faction_services.inc` (`/gojek`, `/taksi`, argo, antrean order) | **`[PARSIAL]`** | Order & argo dasar sudah ada; belum ada saldo `GoPay` (`/cgopay`) & aplikasi ojek/taksi penuh di HP. |
| **Families / Multi-Gang Badside** | `FAMILIES/families_functions.inc` (119 KB) + `families` (41 kol) | 1 faksi statis `FACTION_FAMILIES = 8` | **`[PARSIAL]`** | **Belum:** Pembuatan/pengelolaan banyak gang dinamis (`/famcreate`, `/famedit`, `/famdelete`, `/families`, `/myfam`), markas interior per gang, `families_garage`, rak senjata gang, `RedMoney` (uang kotor). |
| **Kriminal: Perampokan, Kanabis, Uranium, Berburu, Pasar Gelap** | `Dynamic_Robbery`, `Dynamic_Ladang`, `Dynamic_Uranium`, `Dynamic_Hunting` | `faction_crime.inc` (`/rampok`, `/panen`, `/olahkanabis`, `/ambiluranium`, `/olahuranium`, `/buru`, `/jualgelap`) | **`[SUDAH]`** | Seluruh koordinat & objek `ox_target` sudah aktif. *(Catatan: perampokan bank dengan mini-game TD `RobberyBankTD` & item `Hacking Card` belum).* |
| **Pencurian Kendaraan (Car Steal)** | `carsteal/carsteal_functions.inc` (44 KB) | — | **`[BELUM]`** | `/carsteal`, `/csinfo`, toko pasar gelap carsteal (mapping sudah ada di `mapping.pwn`). |
| **Blacklist Faksi** | `blacklist/blacklist_functions.inc` | — | **`[BELUM]`** | `/blacklist`, `/unblacklist` lintas faksi. |

### 4.3 Properti, Kendaraan, Karakter, Gaya Hidup & Admin

| Domain Fitur | Sumber (`GAMEMODE`) | Target (`server/src/`) | Status | Catatan Gap |
|---|---|---|---|---|
| **Rumah Pribadi (`Dynamic_House`)** | `dyn_house.inc` (130 KB), `house`, `player_housestorage`, `house_garkot` | — | **`[BELUM]`** | Beli/klaim rumah, kunci teman, brankas rumah, garasi/helipad rumah, custom interior. |
| **Rusun / Flat (`Dynamic_Rusun`)** | `rusun_functions.inc` (63 KB), 7 unit | — | **`[BELUM]`** | Sewa rusun berkala + storage (wajib perbaiki VW unik per unit!). |
| **Gudang Sewa (`Dynamic_Gudang`)** | `gudang_functions.inc` (51 KB), 2 unit | — | **`[BELUM]`** | Sewa gudang + penyimpanan kapasitas besar. |
| **Bisnis & Warung Milik Pemain + Workshop** | `Dynamic_Business`, `Dynamic_Warung` (owner/money), `Dynamic_Workshop` | `shop_system.inc` (warung NPC milik server saja) | **`[PARSIAL]`** | Warung belanja 24/7 `[SUDAH]`; kepemilikan bisnis/warung/workshop oleh pemain `[BELUM]`. |
| **Garasi Pribadi (`Dynamic_GarasiPribadi`)** | `Dynamic_GarasiPribadi/*.inc` | `public_garages` (36 garasi umum saja) | **`[BELUM]`** | Garasi pribadi berpemilik belum ada. |
| **Kendaraan Inti (Showroom, Garasi Umum, SPBU+Jerrycan, Rental, Asuransi, Bagasi, Kontrol)** | `vehicles/`, `fuel_system/`, `showroom/`, `player_asuransi`, `Dynamic_Rental`, `Dynamic_GarasiKota` | `veh_core.inc`, `veh_cef.inc`, `veh_ctrl.inc`, `veh_world_points.inc`, `veh_system.inc` | **`[SUDAH]`** | Sangat matang (62 katalog, 36 garasi, 17 SPBU + Jerrycan, hitbox 3D per bagian, UI Garasi/Asuransi/VehCtrl). |
| **Kendaraan Lanjutan (Modshop, Impound, P2P Sell, SpeedCam, Plat SAPD)** | `vehiclemod/` (6 file), `Dynamic_SpeedCam/`, `vehicles_cmds.inc` (`/sellveh`, `/impound`, `/giveplate`) | — | **`[BELUM]`** | Belum ada `vehicle_object`, modifikasi komponen/paintjob/neon, jual kendaraan antar pemain (`/sellveh`), impound SAPD, & 22 speedcam. |
| **Inventory 2-Kolom, Drop, Loker & Shop** | `inventory/*.inc` | `inventory_system.inc`, `drop_system.inc`, `storage_system.inc`, `shop_system.inc` | **`[PARSIAL]`** | Arsitektur CEF 2-kolom + loker `19918` sudah unggul; **gap:** baru 27/101 item & `MAX_ITEM_CATALOG = 64` harus dinaikkan. |
| **Crafting (Meja Rakitan Item & Senjata)** | `PlayerCrafting/crafting_functions.inc` (71 KB) | — | **`[BELUM]`** | Craft Kevlar, Hacking Card, Magazine (Handgun/Shotgun/Rifle), komponen/item lain. |
| **Wardrobe, Custom Skin 0.3.DL & Aksesoris/Toys** | `clothes/`, `toys/`, `ui_clothes_selector` | `lifestyle_wardrobe.inc` (`/baju`, `/helm`, `/senjata`, 14 skin aktif 0.3.DL, `character_toys`) | **`[PARSIAL]`** | Skin + edit offset attached object sudah ada; belum ada simpan preset 4 toys per outfit (`clothes_wardrobe`) & editor posisi senjata tubuh (`weaponsettings`). |
| **Smartphone (HP)** | `PlayerSmartphoneNew/phone_funcs.pwn` (825 KB!) | `lifestyle_phone.inc` + 3 tema CEF (`phone_default`, `phone_sky`, `phone_y`) | **`[PARSIAL]`** | Kontak, SMS/WA, Post (Twitter/Ads), Telpon, Panggilan Layanan, GPS `[SUDAH]`. **Belum:** M-Banking di backend HP, Spotify/Boombox, Garasi di HP, Airdrop, Gojek/GoPay app, Mini-game XO/Poker, blokir/unread kontak. |
| **Banking, ATM, Payday, Billing & Dokumen** | `Dynamic_Atm`, `systems_bank`, `Payheck_System`, `invoices`, KTP/SIM/BPJS | `atm_system`, `bank_system`, `payday_system`, `billing_system`, `doc_system`, `economy_api` | **`[SUDAH]`** | Jauh lebih aman (transaksi atomik `Econ_*`, 0 bug duplikasi uang seperti `systems_bank.inc` lama!). |
| **Kebutuhan (Lapar/Haus/Stress), Knockdown & Aksi Player** | `timer_ptask_update`, `cmds_player` (`/carry`) | `needs_system.inc`, `oxtarget_system.inc` (Give Cash, Carry + fix `X`, Emote) | **`[SUDAH]`** | — |
| **Radial Menu, Emotes & RP Chat/Bubble** | `RadialMenu`, `ui_emotesnew`, `player_actions` | `lifestyle_radial.inc`, `rp_chat.inc`, `chat_ui.inc`, `rpbubble` | **`[SUDAH]`** | — |
| **Voice Chat (`sampvoice`) & Radio Frekuensi** | `filterscripts/testvoice2.pwn` + `voice/radiosystem.inc` | Hanya chat teks `/r` faksi | **`[BELUM]`** | Membutuhkan plugin voice kompatibel `open.mp` + UI CEF radio HT. |
| **Gacha, Coin Shop, Voucher & Starterpack** | `[Althaf]/Gacha_System/`, `voucher/`, `player_sataterpack` | — | **`[BELUM]`** | Monetisasi/reward & kompensasi pemain. |
| **Drone Kamera/Thermal, Spray Tag, Gym, Race, Slot Machine, Area Santai, Event TDM, Earthquake** | `[AlthafDrone]`, `tags/`, `Gym/`, `systems_race`, `Dynamic_Machine`, `Area_Santai`, `events/`, `earthquake` | — | **`[BELUM]`** | Fitur hiburan/sekunder (prioritas Fase 4–5). |
| **Sistem Admin, Moderasi, NoClip, Spectate, Laporan/Tiket** | `cmds_admin`, `management`, `pengurus`, `NoClip`, `reports/` | `admin_*.inc` (9 file), `admin_cmds.inc`, CEF `adminpanel` (`/tx`) + `ticket` (`/tiket`) | **`[SUDAH]`** | Bahkan melampaui GM lama (panel `/tx` ala txAdmin + tiket live + audit trail + soft-revoke). Gap kecil: `/resetharta`/`/oresetharta`, `/deletechar`, `/event`, `/giveitemall`, `/createpv`/`/deletepv` admin kendaraan penuh. |
| **Anti-Cheat Khusus** | `nex-ac` + `systems_anticheatv2.inc` | Validasi dasar `open.mp` + server-side `Econ_*` | **`[BELUM]`** | Disarankan tulis modul anti-cheat ringan khusus `open.mp` (anti-weapon/health/teleport/money hack) daripada membawa `nex-ac` monolitik. |

### 4.4 Ringkasan Audit Command (`/cmd`)

- **Sumber (Aktif):** **469 perintah** (`cmds_admin`: 148, `cmds_player`: 55, `vehicles_cmds`: 30, `cmds_faction`: 15, `pengurus`: 10, `management`: 10, modul lainnya: 201).
- **Target (CEF):** **227 perintah** (95 cocok nama persis; 132 nama baru/dilokalisasi ke Bahasa Indonesia, mis. `/tas`, `/baju`, `/masuk`, `/ambil`, `/tol`, `/berobat`, `/buatktp`, `/pekerjaan`, `/faksi`, `/tx`, `/tiket`, `/vehmenu`, `/pause`, `/hudsettings`).
- **Kelompok Perintah Penting GM Lama yang `[BELUM]`:**
  - *Properti:* `/addhouse`, `/edithouse`, `/klaimrumah`, `/customint`, `/addrusun`, `/editrusun`, `/addgudang`, `/addws`, `/klaimws`, `/wsstorage`, `/addgarage`, `/editgarage`.
  - *Kendaraan & Modshop:* `/buymod`, `/modif`, `/sellveh` (P2P), `/tow`, `/untow`, `/eject`, `/windows`, `/createpv`, `/deletepv`, `/setfuel`, `/giveplate`, `/carsteal`, `/csinfo`, `/speedmenu`.
  - *Faksi & Gang:* `/famcreate`, `/famdelete`, `/famedit`, `/families`, `/myfam`, `/setfamilies`, `/taser`, `/togsiren`, `/flare`, `/trace`, `/callsign`, `/makeskck`, `/makegunlic`, `/melt`, `/tandu`, `/makesks`, `/makekta`, `/ubahnamaktp`, `/blacklist`, `/unblacklist`, `/vote`.
  - *Aktivitas & Utilitas:* `/group` & `/takekit` (Listrik), `/joinjob`/`/angkatsawit` (Sawit), `/gacha`, `/klaimkompensasi`/`/addkompensasi`, `/drone`, `/tag`, `/race`, `/spin`/`/changebet`, `/xo`, `/dlog`/`/adlog`, `/weapon` (offset), `/sv`/`/vkeys` (voice), `/event`, `/earthquake`, `/giveitemall`, `/resetharta`.

---

## Domain 5: UI Legacy (TextDraw & Dialog → Kebutuhan CEF / `ox_target`)

### 5.1 Statistik Migrasi UI

| Metrik UI | Sumber (`GAMEMODE` Aktif) | Target (`D:\SERVER_SAMP_CEF`) |
|---|---|---|
| Global TextDraws (`TextDrawCreate`) | **240** (17 grup variabel) | **0** |
| Player TextDraws (`CreatePlayerTextDraw`) | **3.191** (106 grup variabel) | **0** |
| `ShowPlayerDialog` | **850** panggilan | **0** |
| `Dialog_Show` (`easyDialog`) | **421** panggilan (`218` handler) | **0** |
| Total Unik Dialog ID/Nama | **550** di 84 file | **0** |
| Halaman CEF Aktif (`ui/src/pages/`) | 0 | **28 halaman** (`BROWSER_ID 1000..1023` + `5000+` RPBubble) |
| Interaksi Dunia 3D | `ox_target` TD 8-elemen + pickup/ring | `ox_target` native raycast (`CWorld::ProcessLineOfSight`) + `OxTarget_AddModel` (0 ring merah) |

### 5.2 UI Legacy yang Sudah `[SUDAH]` / `[GANTI/OBSOLETE]`

Seluruh 23 grup TextDraw/Dialog berikut **TIDAK perlu dimigrasi** karena sudah digantikan penuh oleh arsitektur CEF Kota Impian:
- **HUD, Speedo, Kompas, FPS, Notifikasi, Info Badai:** `Althaf_HbeNew`, `Hope_HbeNew`, `HbeStuffs`, `GradientSpeedo`, `HopeCompass`, `FPSDISPLAY`, `TextDrawsNotification`, `infinite_notif`, `TextDrawBox`, `Althf_BadaiInfo` → **`[GANTI/OBSOLETE]`** (digantikan **Tuff HUD + GTA VI HUD + CEF Minimap FiveM 60 FPS + Alert 3-Zona + HelpText**).
- **Login, Register, Multi-Char, Spawn, Ban Screen:** `Althaf_LoginHopeUI`, `Althaf_RegisterTD`, `Althaf_MultiCharTD`, `Althaf_HopeCharSpawn`, `HopeSpawn`, `VR_BANNEDTD` → **`[SUDAH]`** (`loading`, `login`, `charselect`).
- **Inventory, Warung, ATM/Bank, Payday, Billing:** `Inv_Textdraw` (161 TD), `MenuUI_*` (49 TD), `AtmTD` (76 TD) + `Bank_*`, `ALTHAF_PayCheck*` (40 TD), `DIALOG_INVOICE_*` → **`[SUDAH]`** (`inventory`, `shop`, `bank`, `payday`, `billing`).
- **Kendaraan Inti:** `Garage_TD` (30 TD), `ATRP_ShowroomTD` (15 TD), `Textdraw_Asuransi` (11 TD), `DialogRents`, `DIALOG_BAGASI*` → **`[SUDAH]`** (`garage`, `vehicle`, `vehctrl`, `inventory` 2-kolom).
- **Emote, Radial, Wardrobe, Toys, Dokumen, Tol, Faksi, Admin, `ox_target`:** `emoteList`/`EpropList*`/`EmoteMenu` (158 TD), `Radial_New` (57 TD), `cloth_Txd`/`ClothesSelect` (209 TD), `P_TOYS` (28 TD), `ktpTextdraws`/`KTAtextdraws`/`Althf_Bpjs`, `Althaf_TollTD`, `FlistDuty`, `DIALOG_ADMIN_HELP`/`ServerPanel`, `DIALOG_REPORTS*`/`ASKS*`, `oxtarget` (8 TD) → **`[SUDAH]`** (`radial`, `wardrobe`, `documents`, `faction`, `adminpanel`, `ticket`, `oxtarget`).
- **Changelog/Update & Info Player Statis:** `Althaf_UpdateTD` (56 TD), `Althf_InfoPlayer` (60 TD), `Althf_UiNames` (10 TD), `UI_Char`/`UI_Stats` → **`[GANTI/OBSOLETE]`** (digantikan tab Berita di `loading`, Pause Menu `pause`, dan `/stats`).

### 5.3 Kebutuhan Halaman / Modal CEF Baru (Untuk Fitur `[BELUM]` & `[PARSIAL]`)

> [!IMPORTANT]
> **Standar Wajib Semua Halaman/Modal CEF Baru (Anti-Regresi `npm test`):**
> - **Vanilla HTML/CSS/ES Modules** (0 dependensi npm, 100% aset lokal).
> - **0 `innerHTML` / `insertAdjacentHTML`** (wajib `createElement` + `textContent` anti-XSS).
> - **0 `backdrop-filter`** (performa software compositing `--disable-gpu`).
> - **0 animasi CSS `infinite`** pada UI statis (hindari lonjakan CPU renderer CEF).
> - Tema konsisten 3D Glass Navy–Emas–Perak (`ui/src/shared/theme.css` & `components.css`).

| # | Fitur Target | UI Legacy yang Digantikan | Rekomendasi Implementasi CEF | Usulan `BROWSER_ID` / Integrasi | Prioritas |
|---|---|---|---|---|---|
| 1 | **Sistem Properti (Rumah, Rusun, Gudang, Garasi Pribadi)** | `DIALOG_HOUSE*` (39 SPD), `DIALOG_RUSUN*` (21 SPD), `DIALOG_GUDANG*` (17 SPD) | Halaman CEF terpadu **`property`** (Tab: Info & Beli/Sewa, Kunci & Tamu, Garasi/Helipad, Bayar Sewa; storage pakai `inventory` 2-kolom eksisting!) | `BROWSER_ID_PROPERTY = 1024` | **P1** |
| 2 | **Modshop & Aksesoris Kendaraan** | `DIALOG_MODSHOP` (43 ED + 8 ED `vehiclemod`) + `DIALOG_BENGKEL_*` | Halaman CEF **`modshop`** (panel samping kanan agar mobil 3D tetap terlihat: Kategori Komponen, Warna/Paintjob, Neon, Upgrade Mesin/Bodi, Editor Stiker/Objek + tombol kamera orbit) | `BROWSER_ID_MODSHOP = 1025` | **P1** |
| 3 | **Crafting (Meja Rakitan)** | `DIALOG_CRAFTING*` / `Craft_VM` / `Crafting_Magazine` (18 dialog) | Halaman CEF **`crafting`** (Daftar Resep per kategori, bahan dimiliki vs dibutuhkan, estimasi waktu + Progress Bar CEF universal) | `BROWSER_ID_CRAFTING = 1026` | **P1** |
| 4 | **Panel Bisnis / Warung & Workshop Pemain** | `MyWarung*` (18 dialog), `WORKSHOP_*` (37 dialog) | Halaman CEF **`business`** (Kelola Stok, Harga, Brankas Kas, Karyawan & Rank) | `BROWSER_ID_BUSINESS = 1027` | **P2** |
| 5 | **Multi-Gang / Families & MDC SAPD Lanjutan** | `Bosdesk_Family`/`DIALOG_FAM*` (57 dialog), `DIALOG_ADD_HKRIMINAL`/`Track*` (77 dialog) | **Perluas halaman `faction` (`1012`)** yang sudah ada: tambah tab Manajemen Gang/Markas, tab MDC (Warrants, Charges, Bulletin, Trace), tab Surat SKCK/SKS/Lisensi | Perluas `BROWSER_ID_FACTION (1012)` | **P1** |
| 6 | **Perluasan Smartphone (M-Banking, GoPay/Gojek, Garasi, Airdrop, Musik)** | `HandphoneMbanking` (52 TD), `HandphoneMenuVehicle` (64 TD), `HandphoneTrans` (35 TD), `HandphoneSpotify` (40 TD), `HandphoneAirdrop` (35 TD), `HandphoneKalkulator` (72 TD) | **Perluas `phone_default` / `phone_sky` / `phone_y` (`1013`)** + tambah backend event di `lifestyle_phone.inc` (hubungkan ke `Econ_*` & `Veh_*`) | Perluas `BROWSER_ID_PHONE (1013)` | **P2** |
| 7 | **Mini-Game Pekerjaan & Kriminal (Listrik, Mixer, Mancing, Hacking Bank)** | `FixElectric1..35` (77 ED), `Gmixer`/`Pmixer` (30 TD), `FishingTD` (12 TD), `RobberyBankTD`/`PreparingHocksTD` (51 TD) | Halaman CEF modular **`minigame`** (mode: `electric_wire`, `mixer_bar`, `fishing_tension`, `bank_hack` — 1 browser ID ringan untuk semua mini-game!) | `BROWSER_ID_MINIGAME = 1028` | **P2** |
| 8 | **Radio HT / Voice Settings** | `ATRP_RadioTD` (13 TD) + `DIALOG_RADIO_FREQ`/`VOICEMODE` | Modal CEF **`radio`** (tampilan walkie-talkie ringkas di kanan-bawah: input frekuensi, volume, tombol mute/daya) | `BROWSER_ID_RADIO = 1029` | **P2** |
| 9 | **Gacha & Coin Shop** | `Althf_GachaTD` (65 TD) + `COINS_SHOP_DIALOG` | Halaman CEF **`gacha`** (animasi spin berbasis JS `requestAnimationFrame` — 0 CSS `infinite`, daftar hadiah & tukar koin) | `BROWSER_ID_GACHA = 1030` | **P3** |
| 10 | **Pemilu / Akses Pemerintah & Damage Log Medis** | `Althaf_GovTD` (95 TD), `ALTHAF_AksesGovTD` (12 TD), `Hope_Injured` (55 TD) + `damagelog` | Modal **`gov`** (Pilkada/Kebijakan) + tab/overlay **Inspeksi Luka Medis** di `faction` (EMS) | Perluas `faction (1012)` / `gov (1031)` | **P3** |
| 11 | **Race Tablet, Kasino Slot/XO/Poker, Drone HUD, Spray Tag, Event TDM** | `Race_Tablet` (43 TD), `HandphoneGameXo`/`Poker` (204 TD), `player_slot` (5 TD), `Althaf_DroneTD` (56 TD), `TagsMenu` (11 ED), `Tdm*` (69 ED) | Halaman/modal khusus saat fitur hiburan tersebut masuk sprint (mis. `casino`, `drone`, `race`, `tageditor`, `eventadmin`) | `BROWSER_ID 1032+` | **P3/P4** |
| 12 | **Trade / Jual Kendaraan P2P & Verifikasi UCP Discord** | `SellVehMenu`/`Buyveh*` (7 dialog), `DIALOG_VERIFYCODE` | Modal konfirmasi di `vehicle (1010)` + tab/modal "Verifikasi Kode UCP Discord" di `login (1001)` | Perluas `login (1001)` & `vehicle (1010)` | **P1** |

### 5.4 Interaksi Legacy yang Cukup Memakai `ox_target` (Otot Mata 3D — 0 Ring Merah, 0 Halaman CEF Baru)

Sesuai standar **Kota Impian Roleplay** (bebas marker cincin/kerucut merah `19605`/`19606`), interaksi titik-titik berikut cukup didaftarkan via `OxTarget_AddModel` atau aksi entitas/NPC/kendaraan yang memicu Progress Bar CEF universal atau membuka CEF eksisting:

| Fitur / Aktivitas | Objek Fisik / Entitas Target | Aksi `ox_target` (Otot Mata 3D) | UI Lanjutan (Bila Ada) |
|---|---|---|---|
| **Pintu Rumah / Rusun / Gudang / Markas Gang** | Model pintu bangunan / keypad `2886` / papan alamat fisik | `Masuk Properti`, `Kunci / Buka Kunci`, `Info & Sewa Properti` | Buka `property` CEF / `inventory` 2-kolom untuk brankas |
| **Tong Sampah / Rongsokan (`trash`, 79 titik)** | Model tong sampah fisik (`OxTarget_AddModel`) | `Cari Barang Rongsokan` | Progress Bar CEF universal → tambah item ke tas |
| **Soket Panel Listrik (`socket`, 15 titik)** | Model panel listrik fisik (`OxTarget_AddModel`) | `Perbaiki Panel Listrik` | Buka `minigame` mode `electric_wire` |
| **Tanaman Petani (`weeds`) & Pohon Sawit** | Model tanaman / pohon sawit fisik | `Siram / Panen Tanaman`, `Angkat Tandan Sawit` | Progress Bar CEF universal |
| **Mesin Pabrik Ayam, Sapi Perah, Kilang Minyak, Mesin Jahit, Mesin Daur Ulang** | Objek mesin / aktor sapi / meja kerja fisik | `Proses Bahan` / `Perah Susu` / `Jahit Kain` / `Olah Rongsokan` | Progress Bar CEF universal (atau `job` CEF untuk daftar kerja) |
| **Meja Crafting** | Objek meja kerja / workbench fisik (`OxTarget_AddModel`) | `Buka Meja Crafting` | Buka `crafting` CEF |
| **NPC Job & Layanan Baru (Pabrik Ayam, Nelayan, Kargo, Car Steal, Gacha, Impound SAPD)** | Ped/Actor fisik berkostum (`OXMODEL_KIND_PED`) | `Mulai Pekerjaan` / `Sewa Kapal` / `Ambil Kendaraan Sitaan` / `Buka Gacha` | Membuka `job` / `garage` / `gacha` CEF sesuai konteks |
| **Prop Lapangan SAPD (Cone `1238`, Roadblock `1422`, Ranjau `2899`)** | Objek prop fisik (`OxTarget_AddModel`) | `Angkat / Hapus Barikade` (khusus SAPD on-duty) | Langsung eksekusi tanpa modal |
| **Aksi Sesama Pemain Lanjutan (SAPD/EMS/Badside)** | Target Ped Pemain (memperluas menu player `ox_target` eksisting) | `Borgol`, `Geledah`, `Tandu/Angkat Pasien`, `Periksa Luka`, `Beri Tagihan`, `Tawarkan Jual Kendaraan` | Langsung eksekusi / buka `billing` / `inventory` |
| **Hitbox Kendaraan Lanjutan (Bengkel/SAPD/Carsteal)** | Hitbox 3D `bonnet` / `boot` / pintu (`oxtarget_system.inc` eksisting) | `Servis Mesin` (kap), `Modifikasi` (Bengkel), `Derek/Impound` (SAPD), `Bobol Kunci` (Carsteal) | Progress Bar universal / `modshop` CEF |
| **Mesin Slot Kasino (66 unit) & Alat Gym** | Model mesin slot / alat angkat beban (`OxTarget_AddModel`) | `Main Mesin Slot`, `Latihan Stamina / Otot` | Buka `casino` CEF / Progress Bar + animasi |
| **Peleburan Barang Haram SAPD** | Objek tungku api `18691` di lokasi peleburan | `Musnahkan Barang Bukti` (SAPD on-duty) | Progress Bar CEF universal |

---

## Domain 6: Bot Server (Discord / UCP / Integrasi)

### 6.1 Inventaris Lengkap `bot server/` (`althaf-bot-ucp`) & In-Game `DISCORD.inc`

- **Stack Teknis Bot:** Node.js (CommonJS), `discord.js ^14.14.1`, `mysql ^2.18.1` (callback-based, `mysql2 ^3.10.3` terpasang tapi tidak dipakai), `samp-query ^0.1.5`, `chalk ^2.4.2`, `dotenv ^16.3.1` (terpasang tapi tidak dipakai!), serta dependensi tidak terpakai (`mongoose`, `mysqldump`, `cron`, `node-cron`, `find-remove`).
- **Fitur Live Status (`index.js`):** Polling `samp-query` tiap 30 detik ke `localhost:7777` → update Presence Discord (`offline` DND, `passworded` maintenance Idle, `0 players` Idle, `N Players!` Playing). *Catatan: `server/config.json` Kota Impian sudah mengaktifkan `"enable_query": true` di port `7777`, sehingga `samp-query` kompatibel!*

| Komponen Bot Lama | File Sumber | Tabel / Kolom Dipakai | Status vs CEF | Masalah & Kebutuhan Adaptasi |
|---|---|---|---|---|
| **Live Status Server (`samp-query`)** | `index.js` | UDP Query `7777` (tanpa SQL) | **`[PARSIAL]`** | Rebrand teks `HOPE INDO` → `Kota Impian Roleplay`, ambil IP/port dari `.env`. |
| **Panel Register UCP (`/handleregister`)** | `slash/Utility/handleregister.js` | Role staff `s1..s3`, embed + 4 tombol | **`[BELUM]`** | Rebrand embed & baca role ID dari `.env`. |
| **Modal Register UCP (`modal-register`)** | `components/modals/modal-register.js` | `playerucp` (`ucp`, `DiscordID`, `verifycode`) | **`[BELUM]`** | **Kritis:** SQL injection string interpolation; hanya mengizinkan huruf murni `/^[a-z]+$/i` (bertentangan dengan `auth_system.inc` yg izinkan huruf/angka/`_`); menarget `playerucp` bukan `users`. |
| **Tombol Register / Check UCP / Reset Password / Reff Role** | `components/buttons/button-{register,resendcode,reset,reffrole}.js` | `playerucp` (`DiscordID`, `password`, `verifycode`, `ucp`) | **`[BELUM]`** | **Kritis:** Semuanya memakai string interpolation SQL! `button-reset.js` mengosongkan `password = ''` — di `auth_system.inc` CEF, `bcrypt_verify` akan gagal atau butuh alur *reset code* eksplisit di CEF Login UI. |
| **Verifikasi Role Warga (`/verifikasiwarga` + `button-verif`)** | `slash/Utility/verifikasiwarga.js`, `buttons/button-verif.js` | Discord Role only (`verifrole.warga`) | **`[BELUM]`** | Port langsung dengan config `.env` (tanpa DB). |
| **Admin Slash: `/removeic`, `/removeucp`, `/renameucp`** | `slash/Utility/remove{ic,ucp}.js`, `renameucp.js` | `player_characters`, `playerucp`, **`ucp` (BUG!)** | **`[BELUM]`** | `renameucp.js` query ke tabel `ucp` yg tidak ada! `removeucp`/`removeic` raw `DELETE` berbahaya untuk FK `samp_cef_rp` → wajib ubah ke soft-delete / cek online / audit log. |
| **Admin Slash: `/setmoney`, `/setbanknumber`, `/setnumber`, `/setskin`, `/setvip`** | `slash/Utility/set*.js` | `player_characters` (`Char_Name`, `Char_Money`, `Char_BankRek`, `Char_PhoneNum`, `Char_Skin`, `Char_Vip*`) | **`[BELUM]`** | **Bahaya Data Race:** `/setmoney` memodifikasi uang langsung di SQL tanpa lewat `Econ_*` & tanpa cek apakah pemain sedang online (nilai bisa tertimpa `Player_Save`!). Harus blokir jika pemain online (atau kirim via antrean perintah server) + tulis ke `audit_logs` & `bank_transactions` + petakan ke tabel `characters`. `/setvip` menunggu kolom VIP. |
| **Prefix Commands (`!help`, `!ping`)** | `prefix/Info/help.js`, `prefix/Utility/ping.js` | — | **`[BELUM]`** | Opsional, bisa dipertahankan/dipindah ke slash command. |
| **In-Game Discord Logger (`commands/DISCORD.inc`)** | `GAMEMODE/gamemodes/commands/DISCORD.inc` (389L) | Plugin `discord-connector` + 12 Channel ID (Logs: Ads, Ban, Jail, Cheat, Join, Leave, Death, Koma; DCMD `!online`/`!offline`) | **`[GANTI/OBSOLETE]`** | `discord-connector` **tidak dipasang** di `open.mp` CEF dan rawan crash/block. **Ganti arsitektur:** Pawn cukup menulis ke `audit_logs` / tabel `discord_log_queue`, lalu **Bot Node.js** yang mem-polling tiap 3–5 detik dan mengirim Embed rapi ke channel Discord masing-masing! |

### 6.2 Temuan Keamanan Kritis pada `bot server/` (Wajib Ditindaklanjuti)

1. **Token Bot Discord Bocor (`config.js`):** Token asli tercatat *plaintext* di `D:\barang barang server cef\GM-server lama dan bot server\bot server\config.js`. **Segera lakukan Reset Token di Discord Developer Portal** sebelum memakai bot ini lagi. Jangan pernah commit token ke Git (gunakan `.env` ter-ignore).
2. **Akses DB `root` Tanpa Sandi (`config.js`):** Bot lama terhubung sebagai `root` ke database `luca`. Bot baru wajib menggunakan akun MySQL terdedikasi dengan hak akses terukur ke `samp_cef_rp` via `.env`.
3. **5 Celah SQL Injection di Komponen Interaksi:** `modal-register.js`, `button-register.js`, `button-resendcode.js`, `button-reset.js`, `button-reffrole.js` menempelkan variabel langsung ke string SQL (`'${inputName}'`). Wajib migrasi penuh ke **`mysql2/promise`** dengan *prepared statements* (`?`).

### 6.3 Analisis Kecocokan Alur Auth/UCP (`playerucp` vs `users` + CEF Login)

| Tahap Alur | Server Lama (`hope3.0` + Bot) | Server CEF Saat Ini (`auth_system.inc`) | Adaptasi yang Diperlukan |
|---|---|---|---|
| **Registrasi Akun** | Wajib lewat Discord (`modal-register`) → baris `playerucp(ucp, DiscordID, verifycode, password='')` → DM 6-digit PIN | Langsung di dalam game lewat CEF Login (`OnCefAuthRegister`) → `users(username, password_hash)` (bcrypt) | Tambah migrasi `014_discord_ucp.sql` pada `users`: `discord_id VARCHAR(32) UNIQUE`, `verify_code VARCHAR(12)`, `discord_verified TINYINT(1) DEFAULT 0`, `reset_code VARCHAR(12)`, `reset_expires_at DATETIME`. |
| **Verifikasi & Set Password Pertama** | Masuk SA-MP → `DIALOG_VERIFYCODE` cek PIN → buat password `SHA256+salt` | Tidak ada tahap verifikasi Discord | **Pilih 1 dari 2 mode di `auth_system.inc` + CEF `login`:**<br>• **Mode A (Wajib UCP Discord — seperti server lama):** Tab "Daftar Baru" di CEF Login diganti "Aktivasi UCP" (input Username + 6-digit Kode Verifikasi + Buat Sandi Baru → server verifikasi `verify_code`, simpan `bcrypt` hash, set `discord_verified=1`).<br>• **Mode B (Hybrid — lebih ramah pemain baru):** Daftar di Discord langsung menghasilkan `bcrypt` hash sementara / kode aktivasi, atau pemain yang sudah daftar in-game dapat menautkan akun via kode link di Discord. |
| **Reset Password** | Klik tombol Reset di Discord → `password=''` + kirim PIN baru via DM | Belum ada fitur lupa sandi | Bot tulis `reset_code` + `reset_expires_at = NOW() + INTERVAL 15 MINUTE` (tanpa mengosongkan `password_hash` aktif sampai kode dipakai!), lalu tab "Reset Sandi" di CEF `login` memverifikasi `reset_code` dan menulis `password_hash` bcrypt baru. |
| **Sinkronisasi Status Online** | Bot tidak mengecek apakah karakter sedang online sebelum `UPDATE` | `characters` belum punya kolom `is_online` | Tambah kolom `is_online TINYINT(1) DEFAULT 0` (di-reset `0` saat `OnGameModeInit`, `1` saat login, `0` saat disconnect) agar slash command admin bot (`/setskin`, `/setmoney`, `/removeic`) **menolak mutasi langsung** saat pemain online dan mencegah *data race*! |

---

## Roadmap Migrasi Bertahap (Rekomendasi Eksekusi)

Urutan fase disusun berdasarkan **ketergantungan teknis (dependency graph)** dan **risiko regresi** agar setiap fase dapat di-compile (`-O1`, 0 error/warning), diuji (`npm test` 100% pass + uji in-game), dan di-commit per branch fitur tanpa merusak sistem Kota Impian yang sudah stabil.

### Fase 0 — Hotfix Fondasi & Persiapan Infrastruktur *(Estimasi: Cepat, Risiko Rendah)*
1. **Perbaiki bug komentar `/*` di `server/filterscripts/mapping.pwn` (L95701–L95772)** agar 28 `RemoveBuildingForPlayer` (terutama 13 objek Terminal Bus Blueberry & 4 Kargo SF) kembali aktif.
2. **Naikkan `MAX_ITEM_CATALOG` di `server/src/core/config.inc`** dari `64` → `256` (serta verifikasi buffer payload CEF inventory/shop).
3. **Rotate Token Bot Discord** yang terpapar di folder lama & siapkan kerangka migrasi SQL berurutan mulai `014_*`.

### Fase 1 — Database Inti Lanjutan, Katalog 101 Item & Skema Properti/Gang *(Ketergantungan semua fase berikutnya)*
1. **`014_discord_ucp.sql`:** Kolom Discord UCP & reset sandi pada `users` + `is_online` pada `characters` + tabel `discord_log_queue`.
2. **`015_items_catalog_expansion.sql`:** Tambahkan ~74 item baru dari GM lama (bahan makanan/lounge, hasil tani, ayam, susu, minyak, sawit, kain, ikan, rongsokan, bahan crafting, hacking card, magazine, dll.).
3. **`016_properties_core.sql`:** Skema `houses`, `rusuns` (dengan **VW terisolasi `2000 + id`** + seed 7 rusun), `gudangs` (seed 2 gudang), `private_garages`, `businesses`/`workshops` — seluruh penyimpanan barang terhubung langsung ke tabel **`storages`** eksisting.
4. **`017_vehicles_mod_factions_ext.sql`:** Perluasan kolom `vehicles` (mod0..16, paintjob, neon, upgrade, impound, plate_expires), tabel `vehicle_objects`, `speedcameras` (22 seed), `families` (multi-gang) + `family_garages`, `faction_blacklists`, MDC (`warrants`, `charges`, `bulletin`), `damagelogs`.

### Fase 2 — Sistem Properti, Crafting, Modshop & Penyempurnaan Faksi/Kendaraan *(Core Gameplay + CEF Baru)*
1. **Properti (`server/src/properties/` + CEF `property` `1024` + `ox_target` pintu):** Rumah, Rusun (7 titik), Gudang (2 titik), Garasi Pribadi.
2. **Modshop & Kendaraan Lanjutan (`veh_modshop.inc` + CEF `modshop` `1025` + `speedcam.inc`):** Modifikasi komponen/paintjob/neon/stiker, `/sellveh` P2P, Impound SAPD, Plat SAPD, 22 Speed Camera, Car Steal (`carsteal.inc`).
3. **Crafting (`crafting_system.inc` + CEF `crafting` `1026` + `ox_target` meja kerja).**
4. **Upgrade 8 Faksi & Multi-Gang (perluas CEF `faction` `1012`):** Multi-gang `/famcreate` & markas/garasi/red money, SAPD (`/taser`, `/flare`, prop cone/roadblock/ranjau, `/trace`, `/melt`, MDC warrants/charges, SKCK, GunLic), EMS (`/tandu`, SKS, `damagelogs`), Pemda (`/ubahnamaktp`, KTA), Pedagang (18 resep lounge), Blacklist Faksi.
5. **Perluasan Smartphone (perluas `phone_*` `1013`):** M-Banking via `Econ_*`, Garasi tracker, GoPay/Gojek, Airdrop, blokir/unread kontak.

### Fase 3 — Migrasi 16 Pekerjaan & Sidejob + Mini-Game CEF *(Konten Ekonomi Harian)*
- Bangun **1 halaman CEF `minigame` (`1028`)** yang dapat dipakai ulang lintas pekerjaan, lalu migrasi pekerjaan secara bertahap (rekomendasi batch):
  - **Batch 3A (Sidejobs cepat + mapping sudah siap):** Forklift, Mowing, Sweeper, Trashmaster (ikut pola `job_worker.inc` + Dual-Channel GPS kuning).
  - **Batch 3B (Pekerjaan Utama yang mapping-nya sudah ada di `mapping.pwn`):** Pabrik Ayam (`butcher`), Sawit, Oilman, Hauling/Kargo, Tailor, Milker.
  - **Batch 3C (Pekerjaan dengan DB/Mini-Game khusus):** Petani (`weeds` + `lumbung`), Nelayan (mancing), Recycler (`79 trash`), Mixer (`minigame`), Teknisi Listrik (`15 socket` + sistem grup + `minigame`).
- Daftarkan titik-titik pekerjaan baru ke `ui/src/shared/map-data.js` agar tampil di Pause Map & CEF Minimap!

### Fase 4 — Bot Server Discord v2 (`bot/`) & Integrasi Log/UCP *(Standar Keamanan Produksi)*
1. Tulis ulang `bot server/` ke dalam folder bersih **`D:\SERVER_SAMP_CEF\bot\`** (Node.js ESM/CJS, `discord.js v14`, `mysql2/promise` parameterized 100%, `.env`, `samp-query`, hapus dependensi usang `mongoose`/`mysql`/`mysqldump`).
2. Hubungkan alur Register UCP & Reset Password ke tabel `users` + CEF `login` (`auth_system.inc`).
3. Migrasi perintah admin bot (`/setskin`, `/setnumber`, `/setbanknumber`, `/removeic`, `/removeucp`, `/renameucp`, `/setmoney`) dengan proteksi cek `is_online = 0` dan pencatatan ke `audit_logs` / `bank_transactions`.
4. Implementasikan **worker `discord_log_queue` → Discord Embed** untuk menggantikan `commands/DISCORD.inc` (`discord-connector`) tanpa plugin tambahan di `open.mp`.

### Fase 5 — Fitur Sekunder, Hiburan & Voice Chat *(Opsional / Ekspansi Lanjutan)*
1. **Voice Chat & Radio HT:** Uji kompatibilitas plugin `sampvoice` di `open.mp v1.6.7` + `omp-cef` client, lalu bangun CEF `radio` (`1029`).
2. **Monetisasi & Reward:** VIP/TheStars, Gacha & Coin Shop (CEF `gacha` `1030`), Voucher/Kompensasi, Starterpack.
3. **Hiburan & Sistem Tambahan:** Spray Tag 3D, Gym, Race System (`25 race_cps`), Kasino (66 `slotmachine` + XO/Poker), Drone Kamera, Event TDM/Admin, Pemilu (`capres`), Weapon Offset Editor (`weaponsettings`), dan Anti-Cheat ringan khusus `open.mp`.

---

## Ringkasan Matriks Risiko & Ketergantungan

| Risiko Utama | Dampak | Mitigasi |
|---|---|---|
| **Impor kode `YSI`/`easyDialog`/`mysql_query` sinkron dari GM lama** | Crash/freeze `open.mp` & celah SQL injection | Tulis ulang bersih per modul di `server/src/`, selalu compile `-O1` (0 err/warn), 100% async `mysql_tquery` + `%e`. |
| **Bypass `Econ_*` oleh job baru atau Bot Discord `/setmoney`** | Duplikasi uang / *race condition* dengan auto-save | Semua mutasi uang in-game wajib lewat `Econ_*`; Bot Discord wajib menolak ubah uang saat `is_online = 1` dan log ke `bank_transactions`. |
| **Bentrok Virtual World pada properti (`dynamic_rusun` semua `VW=0`)** | Penghuni berbeda bertemu di 1 interior yang sama | Terapkan alokasi namespace VW permanen: `0..999` (World Doors/Faksi), `2000+` (Rusun), `3000+` (Rumah), `4000+` (Markas Gang), `5000+` (Gudang/Garasi Pribadi). |
| **Kelebihan `MAX_ITEM_CATALOG` (64) saat tambah 101 item** | Item ID > 64 gagal termuat atau *out-of-bounds* | Naikkan `MAX_ITEM_CATALOG` ke `256` di Fase 0 sebelum migrasi SQL item. |
| **Kompatibilitas `sampvoice` di `open.mp` + custom `omp-cef`** | Potensi konflik hook audio/network pada klien `0.3.DL` | Isolasi pengujian voice di Fase 5 pada branch terpisah setelah core gameplay & bot stabil. |
| **Regresi CEF & Custom `client.dll`** | Freeze input atau performa drop di software compositing | Patuhi ketat `AGENTS.md`: 0 `innerHTML`, 0 `backdrop-filter`, 0 CSS `infinite`, verifikasi `npm run build` + `npm test` (83+ pass) di setiap fase. |
