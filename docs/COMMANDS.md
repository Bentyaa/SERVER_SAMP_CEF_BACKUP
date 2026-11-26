# Daftar Lengkap Command — Kota Impian Roleplay & Audit Server Lama (`GM-HOPE-3.0`)

> Dokumen ini dihasilkan langsung dari pemindaian kode sumber repositori baru (`main` @ `fe2e530` dan catatan branch `port-inventory`) serta pembacaan *read-only* kode gamemode lama `GM-HOPE-3.0`. **Tidak ada tebakan** dan **tidak ada nilai rahasia** di dalam dokumen ini.

> Lihat pula rancangan lengkap sistem admin dan panel CEF di [`docs/port/ADMIN.md`](port/ADMIN.md).

## 1. Ringkasan Jumlah Command

### 1.1 Ikhtisar Keseluruhan

| Sumber | Command Aktif | Alias Terdaftar | Command Tidak Aktif (Tidak Di-include) | Duplikat Nama Aktif | Total Definisi |
|---|---:|---:|---:|---:|---:|
| Server Baru — Branch `main` (terverifikasi) | 29 | 3 | 0 | 0 | 29 |
| Server Baru — Tambahan `port-inventory` *(menunggu uji in-game)* | +11 *(total 40)* | +5 *(total 8)* | 0 | 0 | +11 |
| Server Lama — `GM-HOPE-3.0` (semua command) | 481 | 35 | 56 | 4 (`e`, `eprop`, `einter`, `eilist`) | 537 |
| Server Lama — Khusus Command Admin (subset dari atas) | 309 | *(termasuk di atas)* | 37 | 0 | 346 |

### 1.2 Ringkasan per Kategori — Server Baru

| Kategori | `main` | Tambahan `port-inventory` | Total Gabungan |
|---|---:|---:|---:|
| Admin Ekonomi | 6 | 0 | 6 |
| Admin Ekonomi & Diagnostik | 0 | 1 | 1 |
| Admin Inti | 9 | 0 | 9 |
| Admin Inventory | 1 | 0 | 1 |
| Admin Inventory (Irisan 2) | 0 | 7 | 7 |
| Akun & Karakter | 1 | 0 | 1 |
| Chat & Roleplay | 5 | 0 | 5 |
| Ekonomi (Irisan 1) | 2 | 0 | 2 |
| Inventory & Storage (Irisan 2) | 0 | 1 | 1 |
| Inventory & Toko (Irisan 2) | 0 | 1 | 1 |
| Inventory (Irisan 2) | 0 | 1 | 1 |
| Inventory (M1) | 1 | 0 | 1 |
| Pemain & Kebutuhan | 1 | 0 | 1 |
| Pemain & Profil | 1 | 0 | 1 |
| UI & Informasi | 2 | 0 | 2 |
| **Total** | **29** | **11** | **40** |

### 1.3 Ringkasan per Level / Hak — Server Baru

| Level / Hak | `main` | Tambahan `port-inventory` | Total Gabungan |
|---|---:|---:|---:|
| Pemain (Lv 0) | 13 | 3 | 16 |
| Admin Lv 1+ | 5 | 0 | 5 |
| Admin Lv 2+ | 5 | 2 | 7 |
| Admin Lv 3+ | 2 | 1 | 3 |
| Admin Lv 4+ | 3 | 5 | 8 |
| Admin Lv 5 / RCON | 1 | 0 | 1 |
| **Total** | **29** | **11** | **40** |

### 1.4 Ringkasan per Kategori — Server Lama (`GM-HOPE-3.0`)

| Kategori | Aktif (`Main.pwn`) | Tidak Aktif (Tidak Di-include) | Total |
|---|---:|---:|---:|
| Admin Inti & Moderasi | 151 | 7 | 158 |
| Pemain Umum & RP | 94 | 7 | 101 |
| Admin Dunia Dinamis | 90 | 23 | 113 |
| Faksi & Family | 39 | 8 | 47 |
| Admin Pengurus & Management | 20 | 0 | 20 |
| Admin Kendaraan & Aset | 18 | 0 | 18 |
| Sosial, UI & Event | 15 | 1 | 16 |
| Kendaraan | 13 | 0 | 13 |
| Admin Event & Utilitas | 12 | 2 | 14 |
| Admin Faksi & Family | 8 | 4 | 12 |
| Admin Inventory & Item | 7 | 0 | 7 |
| Job & Sidejob | 6 | 2 | 8 |
| Properti, Bisnis & Ekonomi | 5 | 1 | 6 |
| Discord Bot | 2 | 0 | 2 |
| Admin Job & Sidejob | 1 | 1 | 2 |
| **Total** | **481** | **56** | **537** |

### 1.5 Ringkasan per Level / Hak — Server Lama (`GM-HOPE-3.0`, Aktif vs Tidak Aktif)

| Level / Hak | Aktif | Tidak Aktif | Total |
|---|---:|---:|---:|
| Pemain (Lv 0) | 124 | 10 | 134 |
| Job / Sidejob | 6 | 2 | 8 |
| Faksi / Family | 40 | 7 | 47 |
| VIP | 2 | 0 | 2 |
| Ex Start (`Char_TheStars`) | 2 | 0 | 2 |
| Tanpa Cek Admin (Bug Legacy) | 4 | 0 | 4 |
| Admin Lv 1+ | 66 | 5 | 71 |
| Admin Lv 2+ | 39 | 5 | 44 |
| Admin Lv 3+ | 50 | 3 | 53 |
| Admin Lv 4+ | 21 | 0 | 21 |
| Admin Lv 5+ | 40 | 3 | 43 |
| Admin Lv 6+ | 67 | 21 | 88 |
| Admin Lv 7+ | 20 | 0 | 20 |
| **Total** | **481** | **56** | **537** |

---

## 2. Bagian A — Daftar Command Server Baru (Kota Impian Roleplay)

### 2.1 Command Aktif di Branch `main` (29 Command, 3 Alias)

| Command | Alias | Level / Hak | Argumen | Kategori | Deskripsi Singkat | File Sumber |
|---|---|---|---|---|---|---|
| `/credits` | - | Pemain (Lv 0) | (tanpa argumen) | UI & Informasi | Membuka layar kredit & informasi server CEF. | `server/src/cef/cef_bridge.inc:309` |
| `/gantikarakter` | `/switchchar` | Pemain (Lv 0) | (tanpa argumen) | Akun & Karakter | Menyimpan karakter aktif dan kembali ke layar pilih karakter CEF. | `server/src/character/char_system.inc:470` |
| `/hudsettings` | - | Pemain (Lv 0) | (tanpa argumen) | UI & Informasi | Membuka pengaturan tata letak & tampilan HUD CEF. | `server/src/hud/hud_system.inc:160` |
| `/me` | - | Pemain (Lv 0) | `[aksi roleplay]` | Chat & Roleplay | Mengirim aksi roleplay jarak dekat (radius 20m). | `server/src/commands/rp_chat.inc:55` |
| `/do` | - | Pemain (Lv 0) | `[deskripsi situasi]` | Chat & Roleplay | Mengirim deskripsi situasi lingkungan roleplay jarak dekat (radius 20m). | `server/src/commands/rp_chat.inc:76` |
| `/b` | - | Pemain (Lv 0) | `[pesan OOC lokal]` | Chat & Roleplay | Mengirim chat Out-Of-Character lokal (radius 20m). | `server/src/commands/rp_chat.inc:97` |
| `/o` | - | Pemain (Lv 0) *(admin bebas cooldown 5d)* | `[pesan OOC global]` | Chat & Roleplay | Mengirim chat OOC global ke seluruh pemain (cooldown 5 detik untuk non-admin). | `server/src/commands/rp_chat.inc:118` |
| `/pm` | - | Pemain (Lv 0) | `[id/nama] [pesan]` | Chat & Roleplay | Mengirim pesan pribadi OOC ke pemain online lain. | `server/src/commands/rp_chat.inc:155` |
| `/stats` | - | Pemain (Lv 0) | (tanpa argumen) | Pemain & Profil | Menampilkan ringkasan profil, level, admin level, kebutuhan, dan saldo karakter. | `server/src/commands/rp_chat.inc:193` |
| `/bangun` | - | Pemain (Lv 0) | (tanpa argumen) | Pemain & Kebutuhan | Bangkit dari status pingsan (knockdown) setelah waktu pemulihan 60 detik selesai. | `server/src/player/needs_system.inc:196` |
| `/atm` | `/bank` | Pemain (Lv 0) | (tanpa argumen) | Ekonomi (Irisan 1) | Membuka antarmuka CEF ATM/Bank saat berada di dekat titik ATM aktif. | `server/src/economy/atm_system.inc:237` |
| `/payday` | - | Pemain (Lv 0) | (tanpa argumen) | Ekonomi (Irisan 1) | Mengecek sisa waktu atau mengklaim payday otomatis ke rekening bank. | `server/src/economy/payday_system.inc:222` |
| `/tas` | `/inv`, `/inventory` | Pemain (Lv 0) | (tanpa argumen) | Inventory (M1) | Membuka antarmuka CEF inventory karakter. | `server/src/inventory/inventory_system.inc:338` |
| `/ahelp` | - | Admin Lv 1+ / RCON | (tanpa argumen) | Admin Inti | Menampilkan daftar bantuan command admin berdasarkan level. | `server/src/commands/admin_cmds.inc:32` |
| `/kick` | - | Admin Lv 1+ / RCON | `[id/nama] [alasan]` | Admin Inti | Mengeluarkan pemain dari server dan mencatat ke `audit_logs`. | `server/src/commands/admin_cmds.inc:94` |
| `/goto` | - | Admin Lv 1+ / RCON | `[id/nama]` | Admin Inti | Teleport admin ke posisi, interior, dan virtual world pemain target. | `server/src/commands/admin_cmds.inc:197` |
| `/gethere` | - | Admin Lv 1+ / RCON | `[id/nama]` | Admin Inti | Menarik pemain target ke posisi, interior, dan virtual world admin. | `server/src/commands/admin_cmds.inc:230` |
| `/revive` | - | Admin Lv 1+ / RCON | `[id/nama (opsional)]` | Admin Inti | Memulihkan HP 100%, lapar 100%, haus 100%, stres 0%, dan mencabut knockdown. | `server/src/commands/admin_cmds.inc:361` |
| `/ban` | - | Admin Lv 2+ / RCON | `[id/nama] [hari (0=permanen)] [alasan]` | Admin Inti | Memblokir akun & IP ke tabel `bans`, mencatat `audit_logs`, lalu kick target. | `server/src/commands/admin_cmds.inc:128` |
| `/sethp` | - | Admin Lv 2+ / RCON | `[id/nama] [1-100]` | Admin Inti | Mengatur HP pemain, sinkron HUD, dan mencatat `audit_logs`. | `server/src/commands/admin_cmds.inc:322` |
| `/setneeds` | - | Admin Lv 2+ / RCON | `[id/nama] [lapar] [haus] [stres]` | Admin Inti | Mengatur nilai kebutuhan hidup (0-100) dan sinkron HUD CEF. | `server/src/commands/admin_cmds.inc:392` |
| `/beriitem` | - | Admin Lv 2+ / RCON | `[item_id 1-4] [jumlah]` | Admin Inventory | Memberikan item katalog M1 ke diri sendiri *(diperluas target pemain di `port-inventory`)*. | `server/src/inventory/inventory_system.inc:363` |
| `/gotoatm` | - | Admin Lv 2+ / RCON | `[id]` | Admin Ekonomi | Teleport ke titik ATM berdasarkan ID database (atau menampilkan daftar ATM). | `server/src/economy/atm_system.inc:441` |
| `/setmoney` | - | Admin Lv 3+ / RCON | `[id/nama] [jumlah]` | Admin Ekonomi | Menetapkan uang tunai target secara atomik via `Econ_AdminSetCash` + ledger. | `server/src/commands/admin_cmds.inc:264` |
| `/givemoney` | - | Admin Lv 3+ / RCON | `[id/nama] [jumlah]` | Admin Ekonomi | Menambah/mengurangi uang tunai target secara atomik via `Econ_AdminGiveCash` + ledger. | `server/src/commands/admin_cmds.inc:293` |
| `/addatm` | - | Admin Lv 4+ / RCON | (tanpa argumen) | Admin Ekonomi | Menambahkan titik ATM baru di posisi admin dan menyimpan ke tabel `atms`. | `server/src/economy/atm_system.inc:270` |
| `/delatm` | - | Admin Lv 4+ / RCON | `[id (opsional jika radius <=5m)]` | Admin Ekonomi | Menghapus titik ATM dari tabel `atms` dan dunia server. | `server/src/economy/atm_system.inc:366` |
| `/paydaynow` | - | Admin Lv 4+ / RCON | `[id/nama (opsional)]` | Admin Ekonomi | Memicu pencairan payday segera untuk target atau diri sendiri via transaksi atomik. | `server/src/economy/payday_system.inc:245` |
| `/makeadmin` | - | Admin Lv 5 / RCON | `[id/nama] [level 0-5]` | Admin Inti | Mengubah level admin (`users.role`) akun target dan mencatat `audit_logs`. | `server/src/commands/admin_cmds.inc:49` |

### 2.2 Command Tambahan di Branch `port-inventory` (11 Command, 5 Alias — Menunggu Verifikasi In-Game)

> **Catatan:** Command berikut sudah diimplementasikan pada branch `port-inventory` (Irisan 2) dan **belum di-merge ke `main`** karena masih menunggu uji in-game. Command `/beriitem` juga diperluas pada `port-inventory` untuk mendukung `[id/nama]` target selain diri sendiri.

| Command | Alias | Level / Hak | Argumen | Kategori | Deskripsi Singkat | File Sumber (`port-inventory`) |
|---|---|---|---|---|---|---|
| `/ambil` | `/pickup` | Pemain (Lv 0) | (tanpa argumen) | Inventory (Irisan 2) | Mengambil item yang dijatuhkan di tanah terdekat (atomik DB). | `server/src/inventory/drop_system.inc:740` |
| `/warung` | `/toko`, `/beli` | Pemain (Lv 0) | (tanpa argumen) | Inventory & Toko (Irisan 2) | Membuka antarmuka CEF warung/toko terdekat (`BROWSER_ID_SHOP`). | `server/src/inventory/shop_system.inc:585` |
| `/loker` | `/storage`, `/stash` | Pemain (Lv 0) | (tanpa argumen) | Inventory & Storage (Irisan 2) | Membuka loker/penyimpanan pribadi atau bersama terdekat di UI inventory. | `server/src/inventory/storage_system.inc:730` |
| `/gotoshop` | - | Admin Lv 2+ / RCON | `[shop_id]` | Admin Inventory (Irisan 2) | Teleport admin ke lokasi warung/toko berdasarkan ID. | `server/src/inventory/shop_system.inc:762` |
| `/gotostorage` | - | Admin Lv 2+ / RCON | `[storage_id]` | Admin Inventory (Irisan 2) | Teleport admin ke lokasi loker/storage berdasarkan ID. | `server/src/inventory/storage_system.inc:914` |
| `/clearinv` | - | Admin Lv 3+ / RCON | `[id/nama]` | Admin Inventory (Irisan 2) | Mengosongkan seluruh slot inventory pemain target secara atomik + `audit_logs`. | `server/src/inventory/inventory_system.inc:580` |
| `/txstats` | - | Admin Lv 4+ / RCON | (tanpa argumen) | Admin Ekonomi & Diagnostik | Menampilkan statistik latensi & antrean pool transaksi ekonomi/inventory. | `server/src/economy/economy_db.inc:352` |
| `/addshop` | - | Admin Lv 4+ / RCON | `[warung/farmasi/perkakas] [nama toko]` | Admin Inventory (Irisan 2) | Menambah titik toko dinamis baru ke tabel `shops`. | `server/src/inventory/shop_system.inc:628` |
| `/delshop` | - | Admin Lv 4+ / RCON | `[shop_id]` | Admin Inventory (Irisan 2) | Menonaktifkan/menghapus titik toko dari tabel `shops`. | `server/src/inventory/shop_system.inc:706` |
| `/addstorage` | - | Admin Lv 4+ / RCON | `[shared/personal] [nama loker]` | Admin Inventory (Irisan 2) | Menambah titik loker/storage baru ke tabel `storages`. | `server/src/inventory/storage_system.inc:787` |
| `/delstorage` | - | Admin Lv 4+ / RCON | `[storage_id]` | Admin Inventory (Irisan 2) | Menghapus titik loker/storage dari tabel `storages`. | `server/src/inventory/storage_system.inc:864` |

---

## 3. Bagian B — Daftar Lengkap Command Server Lama (`GM-HOPE-3.0`)

### 3.1 Catatan Alias, Duplikat, dan Dependensi

- **4 Duplikat Nama Aktif** yang sama-sama ter-include oleh `Main.pwn`:
  - `/e` didefinisikan 2 kali: `SERVER/user-interface/ui_animations.inc:1105`, `SERVER/user-interface/ui_emotesnew.inc:1775`
  - `/eilist` didefinisikan 2 kali: `SERVER/user-interface/ui_animations.inc:1158`, `SERVER/user-interface/ui_emotesnew.inc:1829`
  - `/einter` didefinisikan 2 kali: `SERVER/user-interface/ui_animations.inc:1126`, `SERVER/user-interface/ui_emotesnew.inc:1797`
  - `/eprop` didefinisikan 2 kali: `SERVER/user-interface/ui_animations.inc:1081`, `SERVER/user-interface/ui_emotesnew.inc:1760`
- **Total Alias Terdaftar (`alias:`):** 35 deklarasi alias (ditampilkan pada kolom **Alias / Duplikat**).
- **Command Tanpa Pengecekan Admin (Bug Keamanan Legacy):** `/torture`, `/camerapos`, `/camerapos2`, `/cameraposn` berada di file admin tetapi tidak memeriksa `pAdmin`, sehingga bisa dipanggil pemain biasa di server lama — seluruhnya ditandai **Dibuang**.
- **Command Bergantung Modul Belum Ada:** Ditandai eksplisit dengan status `Ditunda — bergantung ...`.

### 3.2 Admin Inti & Moderasi — Aktif (151 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/a` | - | Admin Lv 1+ (+Ex Start) | `[pesan]` | `commands/cmds_admin.inc:1494` | Akan diport di Irisan Admin 1 |
| `/aduty` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1448` | Akan diport di Irisan Admin 1 |
| `/adveh` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:3818` | Ditunda — bergantung modul kendaraan |
| `/ainv` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | `commands/cmds_admin.inc:931` | Ditunda — menunggu inventory terverifikasi |
| `/ajail` | duplikat dgn file non-aktif | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1362` | Akan diport di Irisan Admin 3 |
| `/aka` | - | Admin Lv 1+ | `<ID/Name>` | `commands/cmds_admin.inc:2270` | Akan diport di Irisan Admin 3 (khusus Lv 5/RCON) |
| `/akaip` | - | Admin Lv 1+ | `<IP>` | `commands/cmds_admin.inc:2296` | Akan diport di Irisan Admin 3 (khusus Lv 5/RCON) |
| `/ans` | - | Admin Lv 1+ (+Ex Start) | `[#Ask ID] [Jawaban]` | `SERVER/reports/systems_ask.inc:142` | Akan diport di Irisan Admin 5 |
| `/ar` | - | Admin Lv 1+ (+Ex Start) | `[#Report ID] [Jawaban]` | `SERVER/reports/systems_reports.inc:81` | Akan diport di Irisan Admin 5 |
| `/arevive` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid] (/arevive me - diri sendiri)` | `commands/cmds_admin.inc:1967` | Sudah ada di server baru sebagai `/revive` (`admin_cmds.inc`) |
| `/asks` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `SERVER/reports/systems_ask.inc:99` | Akan diport di Irisan Admin 5 |
| `/astats` | - | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | `commands/cmds_admin.inc:2120` | Akan diport di Irisan Admin 2 |
| `/aweap` | - | Admin Lv 1+ | `[name/playerid]` | `commands/cmds_admin.inc:196` | Ditunda — bergantung modul senjata |
| `/checkdiscorducp` | alias: `/cdu` | Admin Lv 1+ (+Ex Start) | `[discord id]` | `commands/cmds_admin.inc:172` | Ditunda — bergantung modul integrasi Discord |
| `/checkmask` | - | Admin Lv 1+ | `[mask number]` | `commands/cmds_admin.inc:611` | Ditunda — bergantung modul masker |
| `/checknetwork` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1308` | Akan diport di Irisan Admin 2 (di Dashboard `/tx`) |
| `/checkucp` | - | Admin Lv 1+ (+Ex Start) | `[ucp name]` | `commands/cmds_admin.inc:4166` | Akan diport di Irisan Admin 3 (sebagai `/checkakun`) |
| `/dveh` | - | Admin Lv 1+ (+Ex Start) | `[pVehID]` | `commands/cmds_admin.inc:3742` | Akan diport di Irisan Admin 4 (khusus kendaraan dikendarai) |
| `/entercar` | - | Admin Lv 1+ | `[vehicle id]` | `commands/cmds_admin.inc:45` | Ditunda — bergantung modul kendaraan |
| `/fixes` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:4182` | Akan diport di Irisan Admin 5 |
| `/gethere` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | `commands/cmds_admin.inc:1873` | Sudah ada di server baru (`admin_cmds.inc`, diperkeras Irisan 1) |
| `/getip` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | `commands/cmds_admin.inc:2247` | Akan diport di Irisan Admin 3 (khusus Lv 5/RCON) |
| `/goto` | - | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | `commands/cmds_admin.inc:1649` | Sudah ada di server baru (`admin_cmds.inc`, integrasi `/tx` Irisan 2) |
| `/gotols` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:1597` | Akan diport di Irisan Admin 4 |
| `/gotosf` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:1579` | Akan diport di Irisan Admin 4 |
| `/jail` | duplikat dgn file non-aktif | Admin Lv 1+ (+Ex Start) | `[name/playerid] [minutes] [denda [0 jika tanpa denda]] [alasan]` | `commands/cmds_admin.inc:2517` | Akan diport di Irisan Admin 3 |
| `/jetpack` | - | Admin Lv 1+ (+Ex Start) | `[otherid]` | `commands/cmds_admin.inc:2226` | Dibuang — konflik anti-cheat, diganti `/noclip` |
| `/joblist` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:4110` | Ditunda — bergantung modul job |
| `/kick` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid] [reason]` | `commands/cmds_admin.inc:2600` | Sudah ada di server baru (`admin_cmds.inc`, diperkeras Irisan 1) |
| `/listafk` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:467` | Akan diport di Irisan Admin 2 (filter di `/tx` Tab Players) |
| `/makefire` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:1385` | Dibuang — rawan lag & penyalahgunaan |
| `/masked` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:632` | Ditunda — bergantung modul masker |
| `/near` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:807` | Akan diport di Irisan Admin 5 |
| `/onlinelist` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:452` | Akan diport di Irisan Admin 2 (terintegrasi di `/tx` Tab Players) |
| `/ostats` | - | Admin Lv 1+ (+Ex Start) | `[player name]` | `commands/cmds_admin.inc:2139` | Akan diport di Irisan Admin 3 |
| `/reports` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `SERVER/reports/systems_reports.inc:122` | Akan diport di Irisan Admin 5 |
| `/sendto` | alias: `/st` | Admin Lv 1+ (+Ex Start) | `[name/playerid] (ls, lv, sf, asuransi, carnaval, bandara, rs, balkot)` | `commands/cmds_admin.inc:1689` | Akan diport di Irisan Admin 4 |
| `/setint` | - | Admin Lv 1+ | `[name/playerid] [Int ID]` | `commands/cmds_admin.inc:3978` | Akan diport di Irisan Admin 5 |
| `/setvw` | - | Admin Lv 1+ | `[name/playerid] [VWID]` | `commands/cmds_admin.inc:3961` | Akan diport di Irisan Admin 5 |
| `/slap` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | `commands/cmds_admin.inc:2072` | Akan diport di Irisan Admin 5 |
| `/sound` | - | Admin Lv 1+ | `[sound id]` | `commands/cmds_admin.inc:1149` | Dibuang — utilitas dev lama |
| `/spec` | - | Admin Lv 1+ (+Ex Start) | `[playerid/Name] / '/spec off' untuk berhenti spectating!` | `commands/cmds_admin.inc:2004` | Akan diport di Irisan Admin 2 (command + `/tx` Tab Players) |
| `/tpm` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `commands/cmds_admin.inc:421` | Akan diport di Irisan Admin 4 |
| `/unjail` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | `commands/cmds_admin.inc:2565` | Akan diport di Irisan Admin 3 |
| `/veh` | - | Admin Lv 1+ (+Ex Start) | `[model ID/name] [pVehcolor 1] [pVehcolor 2]` | `commands/cmds_admin.inc:3694` | Ditunda — bergantung modul kendaraan |
| `/vehname` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:2327` | Ditunda — bergantung modul kendaraan |
| `/vmodels` | - | Admin Lv 1+ | `(tanpa argumen)` | `commands/cmds_admin.inc:2312` | Ditunda — bergantung modul kendaraan |
| `/warning` | - | Admin Lv 1+ | `[name/playerid] [alasan]` | `commands/cmds_admin.inc:2839` | Digabung ke `/dm` & `/warn` pada Irisan Admin 2 |
| `/ahelp` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1106` | Sudah ada di server baru (`admin_cmds.inc`, diperbarui Irisan 1) |
| `/ann` | - | Admin Lv 2+ | `<msg>` | `commands/cmds_admin.inc:3211` | Akan diport di Irisan Admin 4 |
| `/areviveall` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1933` | Akan diport di Irisan Admin 4 (sebagai `/healall` + `/tx`) |
| `/aunarrest` | - | Admin Lv 2+ | `[name/playerid]` | `commands/cmds_admin.inc:2548` | Ditunda — bergantung modul Faksi Polisi |
| `/avehall` | - | Admin Lv 2+ | `[seconds]` | `commands/cmds_admin.inc:987` | Ditunda — bergantung modul kendaraan |
| `/awarn` | - | Admin Lv 2+ | `[name/playerid]` | `commands/cmds_admin.inc:2798` | Akan diport di Irisan Admin 3 |
| `/ban` | - | Admin Lv 2+ (fitur penuh Lv 3+) | `[name/playerid] [hari] [reason]` | `commands/cmds_admin.inc:2654` | Sudah ada di server baru (`admin_cmds.inc`, diperbaiki Irisan 1 & 3) |
| `/banip` | - | Admin Lv 2+ | `<IP Address>` | `commands/cmds_admin.inc:3342` | Akan diport di Irisan Admin 3 |
| `/cd` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:3292` | Ditunda — bergantung modul event |
| `/dynhelp` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1120` | Ditunda — bergantung modul dunia dinamis |
| `/freeze` | - | Admin Lv 2+ | `[playerid/Name]` | `commands/cmds_admin.inc:1894` | Akan diport di Irisan Admin 2 |
| `/makequiz` | - | Admin Lv 2+ | `[option] / question, answer, prize, end` | `commands/cmds_admin.inc:1187` | Ditunda — bergantung modul event |
| `/mute` | - | Admin Lv 2+ | `[playerid] [reason]` | `SERVER/chat/chat_functions.inc:63` | Akan diport di Irisan Admin 3 |
| `/ojail` | duplikat dgn file non-aktif | Admin Lv 2+ | `[name] [minutes] [reason]` | `commands/cmds_admin.inc:2445` | Akan diport di Irisan Admin 3 |
| `/owarn` | duplikat dgn file non-aktif | Admin Lv 2+ | `[name player] [reason]` | `commands/cmds_admin.inc:2362` | Akan diport di Irisan Admin 3 |
| `/respawnjobvehicle` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1018` | Ditunda — bergantung modul kendaraan & job |
| `/respawnrad` | - | Admin Lv 2+ | `[radius] / respawn vehicle nearest` | `commands/cmds_admin.inc:2981` | Akan diport di Irisan Admin 4 (sebagai Clear Area kendaraan kosong) |
| `/respawnsidejob` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:2936` | Ditunda — bergantung modul kendaraan & job |
| `/sendtoplayer` | alias: `/stp` | Admin Lv 2+ | `[playerid/Name] to [playerid/name]` | `commands/cmds_admin.inc:1669` | Akan diport di Irisan Admin 4 |
| `/setbone` | - | Admin Lv 2+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3029` | Ditunda — bergantung modul medis/cedera anatomi |
| `/setjob` | - | Admin Lv 2+ | `[name/playerid] [job id] / /joblist untuk melihat id job` | `commands/cmds_admin.inc:4130` | Ditunda — bergantung modul job |
| `/togooc` | - | Admin Lv 2+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1518` | Akan diport di Irisan Admin 4 |
| `/unban` | - | Admin Lv 2+ | `[ban name]` | `commands/cmds_admin.inc:2725` | Akan diport di Irisan Admin 3 |
| `/unbanip` | - | Admin Lv 2+ | `<IP Address>` | `commands/cmds_admin.inc:3366` | Akan diport di Irisan Admin 3 |
| `/unfreeze` | - | Admin Lv 2+ | `[playerid/PartOfName]` | `commands/cmds_admin.inc:1913` | Akan diport di Irisan Admin 2 |
| `/unmute` | - | Admin Lv 2+ | `[playerid]` | `SERVER/chat/chat_functions.inc:78` | Akan diport di Irisan Admin 3 |
| `/unwarn` | duplikat dgn file non-aktif | Admin Lv 2+ | `[name/playerid]` | `commands/cmds_admin.inc:2895` | Akan diport di Irisan Admin 3 |
| `/warn` | duplikat dgn file non-aktif | Admin Lv 2+ | `[name/playerid] [reason]` | `commands/cmds_admin.inc:2855` | Akan diport di Irisan Admin 2 & persisten `003c2` Irisan 3 |
| `/acuff` | - | Admin Lv 3+ | `[playerid/PartOfName]` | `commands/cmds_admin.inc:2165` | Ditunda — bergantung modul Faksi Polisi (pakai `/freeze`) |
| `/afactduty` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:68` | Ditunda — bergantung modul faksi |
| `/afix` | - | Admin Lv 3+ | `[vehicle id]` | `commands/cmds_admin.inc:3108` | Akan diport di Irisan Admin 4 (khusus kendaraan dikendarai) |
| `/ahealth` | - | Admin Lv 3+ | `[name/playerid]` | `commands/cmds_admin.inc:125` | Ditunda — bergantung modul medis |
| `/ahide` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1285` | Akan diport di Irisan Admin 5 |
| `/annp` | - | Admin Lv 3+ | `[name/playerid] [message]` | `commands/cmds_admin.inc:3178` | Akan diport di Irisan Admin 4 |
| `/auncuff` | - | Admin Lv 3+ | `[playerid/PartOfName]` | `commands/cmds_admin.inc:2197` | Ditunda — bergantung modul Faksi Polisi |
| `/blockucp` | - | Admin Lv 3+ | `[ucp name] [waktu [hari]] [reason]` | `commands/cmds_admin.inc:2618` | Digabung ke `/ban` & `/oban` pada Irisan Admin 3 |
| `/changegender` | - | Admin Lv 3+ | `[playerid/Name] [gender] / 1.Laki-Laki, 2.Perempuan` | `commands/cmds_admin.inc:564` | Akan diport di Irisan Admin 5 |
| `/clearask` | - | Admin Lv 3+ | `(tanpa argumen)` | `SERVER/reports/systems_ask.inc:121` | Akan diport di Irisan Admin 5 |
| `/clearreports` | - | Admin Lv 3+ | `(tanpa argumen)` | `SERVER/reports/systems_reports.inc:146` | Akan diport di Irisan Admin 5 |
| `/explode` | - | Admin Lv 3+ | `[name/playerid] (/explode me - meledakkan diri sendiri)` | `commands/cmds_admin.inc:3995` | Dibuang — fitur troll & merusak sekitar |
| `/fightstyle` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:366` | Dibuang — kosmetik tidak esensial |
| `/givemoneyall` | - | Admin Lv 3+ | `[value]` | `commands/cmds_admin.inc:3914` | Dibuang — risiko inflasi & bypass ledger massal |
| `/goodmood` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:3503` | Dibuang — tidak perlu, tercakup `/aduty` & `/revive` |
| `/gotoasur` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1615` | Ditunda — bergantung modul kendaraan/asuransi |
| `/gotocarnaval` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1633` | Dibuang — lokasi preset map lama |
| `/makewarga` | - | Admin Lv 3+ | `[playerid/Name]` | `commands/cmds_admin.inc:646` | Dibuang — alur pendaftaran lama |
| `/makewargaoff` | - | Admin Lv 3+ | `[player name]` | `commands/cmds_admin.inc:292` | Dibuang — alur pendaftaran lama |
| `/oban` | - | Admin Lv 3+ | `[player name] [durasi (0 untuk permanent)] [reason]` | `commands/cmds_admin.inc:3310` | Akan diport di Irisan Admin 3 |
| `/peject` | - | Admin Lv 3+ | `<ID>` | `commands/cmds_admin.inc:2092` | Ditunda — bergantung modul kendaraan |
| `/reloadweap` | - | Admin Lv 3+ | `[playerid/PartOfName]` | `commands/cmds_admin.inc:3385` | Ditunda — bergantung modul senjata |
| `/resetweap` | - | Admin Lv 3+ | `[playerid/PartOfName]` | `commands/cmds_admin.inc:3402` | Ditunda — bergantung modul senjata |
| `/respawnallveh` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:585` | Ditunda — bergantung modul kendaraan |
| `/restart` | - | Admin Lv 3+ | `[seconds]` | `commands/cmds_admin.inc:944` | Dibuang — `gmx` berbahaya bagi state plugin CEF/DB |
| `/setam` | - | Admin Lv 3+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3068` | Akan diport di Irisan Admin 5 (sebagai `/setarmour`) |
| `/setboneall` | - | Admin Lv 3+ | `[value]` | `commands/cmds_admin.inc:3048` | Dibuang — aksi massal & modul medis belum ada |
| `/sethbe` | - | Admin Lv 3+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3520` | Sudah tercakup `/setneeds` di server baru (`admin_cmds.inc`) |
| `/sethbeall` | - | Admin Lv 3+ | `[value]` | `commands/cmds_admin.inc:3539` | Dibuang — tidak esensial |
| `/sethp` | - | Admin Lv 3+ | `[name/playerid] [health]` | `commands/cmds_admin.inc:2994` | Sudah ada di server baru (`admin_cmds.inc`, diperkeras Irisan 1) |
| `/sethpall` | - | Admin Lv 3+ | `[health]` | `commands/cmds_admin.inc:3012` | Digabung ke `/healall` pada Irisan Admin 4 |
| `/setstress` | - | Admin Lv 3+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3444` | Sudah tercakup `/setneeds` di server baru (`admin_cmds.inc`) |
| `/setstressall` | - | Admin Lv 3+ | `[value]` | `commands/cmds_admin.inc:3485` | Dibuang — tidak esensial |
| `/takemoney` | - | Admin Lv 3+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3673` | Sudah tercakup `/givemoney` negatif (Lv 5) via `Econ_AdminGiveCash` |
| `/togspy` | - | Admin Lv 3+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1950` | Dibuang — risiko privasi & tanpa audit akses |
| `/vsethealth` | - | Admin Lv 3+ | `[vehicle id] [health]` | `commands/cmds_admin.inc:3086` | Ditunda — bergantung modul kendaraan |
| `/arelease` | - | Admin Lv 4+ | `<ID/Name>` | `commands/cmds_admin.inc:1161` | Ditunda — bergantung modul Faksi Polisi |
| `/clearallchat` | alias: `/cac`, `/cca` | Admin Lv 4+ | `(tanpa argumen)` | `commands/cmds_admin.inc:4153` | Akan diport di Irisan Admin 4 |
| `/giveweap` | - | Admin Lv 4+ | `[playerid/PartOfName] [weaponid] [ammo]` | `commands/cmds_admin.inc:3640` | Ditunda — bergantung modul senjata |
| `/gotoco` | - | Admin Lv 4+ | `[x coordinate] [y coordinate] [z coordinate] [interior]` | `commands/cmds_admin.inc:3279` | Akan diport di Irisan Admin 4 |
| `/resetdelay` | - | Admin Lv 4+ | `[name/playerid] [type] / mower, delivery, sweeper, forklift` | `commands/cmds_admin.inc:313` | Ditunda — bergantung modul sidejob |
| `/setlevel` | - | Admin Lv 4+ | `[playerid id/name] <jumlah>` | `commands/cmds_admin.inc:3419` | Akan diport di Irisan Admin 5 |
| `/setskin` | - | Admin Lv 4+ | `[name/playerid] [skin]` | `commands/cmds_admin.inc:3165` | Akan diport di Irisan Admin 5 |
| `/settime` | - | Admin Lv 4+ | `[time]` | `commands/cmds_admin.inc:3245` | Akan diport di Irisan Admin 4 |
| `/setweather` | - | Admin Lv 4+ | `[weather id]` | `commands/cmds_admin.inc:3262` | Akan diport di Irisan Admin 4 |
| `/noclip` | - | Admin Lv 5+ | `(tanpa argumen)` | `commands/NoClip.inc:68` | Akan diport di Irisan Admin 5 (irisan terpisah) |
| `/oreco` | - | Admin Lv 5+ | `[player name] [reason]` | `commands/cmds_admin.inc:2412` | Dibuang — destruktif & bypass API ekonomi |
| `/playsong` | - | Admin Lv 5+ | `<link>` | `commands/cmds_admin.inc:4078` | Dibuang — risiko privasi IP klien & URL eksternal |
| `/reco` | - | Admin Lv 5+ | `[playerid/Name] / NOTE: Hati hati ini mereset economy menjadi $0` | `commands/cmds_admin.inc:3459` | Dibuang — destruktif & bypass API ekonomi |
| `/resetinv` | - | Admin Lv 5+ | `[name/playerid]` | `commands/cmds_admin.inc:4368` | Digabung ke `/clearinv` di `port-inventory` (menunggu verifikasi) |
| `/setbankmoney` | alias: `/setbmoney` | Admin Lv 5+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3937` | Akan diport di Irisan Admin 5 (Lv 5 via perluasan API ekonomi) |
| `/atoggle` | - | Admin Lv 6+ | `(tanpa argumen)` | `commands/cmds_admin.inc:152` | Akan diport di Irisan Admin 2 (toggle di `/tx`) |
| `/customnumber` | - | Admin Lv 6+ | `[playerid] [number]` | `commands/cmds_admin.inc:485` | Ditunda — bergantung modul telepon/HP |
| `/customplate` | - | Admin Lv 6+ | `[VID] [Custom Plate]` | `commands/cmds_admin.inc:3778` | Ditunda — bergantung modul kendaraan |
| `/customrek` | - | Admin Lv 6+ | `[name/playerid] [new rekening]` | `commands/cmds_admin.inc:500` | Dibuang — rekening bank dikelola otomatis oleh Ekonomi |
| `/givemoney` | - | Admin Lv 6+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3893` | Sudah ada di server baru (`admin_cmds.inc` via `Econ_AdminGiveCash`, naik ke Lv 5 di Irisan 1) |
| `/giveredmoney` | alias: `/grm` | Admin Lv 6+ | `[name/playerid] [ammount]` | `commands/cmds_admin.inc:686` | Dibuang — fitur ekonomi lama & bypass API ekonomi |
| `/kickall` | - | Admin Lv 6+ | `(tanpa argumen)` | `commands/cmds_admin.inc:4045` | Dibuang — aksi destruktif massal, ganti `/schedulemt` |
| `/osetstars` | - | Admin Lv 6+ | `[player name]` | `commands/cmds_admin.inc:248` | Dibuang — fitur khusus server lama (`Ex Start`) |
| `/panel` | - | Admin Lv 6+ (atau RCON) | `(tanpa argumen)` | `commands/cmds_admin.inc:705` | Akan diport di Irisan Admin 2 (diganti `/tx`, alias `/ap`, `/admin`) |
| `/removeexstart` | - | Admin Lv 6+ | `[name/playerid]` | `commands/cmds_admin.inc:272` | Dibuang — fitur khusus server lama (`Ex Start`) |
| `/setadmin` | alias: `/setalevel` | Admin Lv 6+ | `[name/playerid] [level]` | `commands/cmds_admin.inc:4023` | Sudah ada di server baru sebagai `/makeadmin` (`admin_cmds.inc`) |
| `/setadminname` | alias: `/setaname` | Admin Lv 6+ | `[name/playerid] [admin name]` | `commands/cmds_admin.inc:3854` | Dibuang — diganti identitas akun & rank terstruktur |
| `/setexstart` | alias: `/setstars` | Admin Lv 6+ | `[name/playerid]` | `commands/cmds_admin.inc:229` | Dibuang — fitur khusus server lama (`Ex Start`) |
| `/setmoney` | - | Admin Lv 6+ | `[name/playerid] [value]` | `commands/cmds_admin.inc:3868` | Sudah ada di server baru (`admin_cmds.inc` via `Econ_AdminSetCash`, naik ke Lv 5 di Irisan 1) |
| `/setvip` | - | Admin Lv 6+ | `[playerid/Name] [level 0 - 3] [time (hari) 0 untuk permanent]` | `commands/cmds_admin.inc:3558` | Ditunda — bergantung modul VIP |
| `/stafflist` | - | Admin Lv 6+ | `(tanpa argumen)` | `commands/cmds_admin.inc:1267` | Akan diport di Irisan Admin 5 |
| `/giveweapall` | - | Admin Lv 7+ | `[dimulai dari level] [weaponid] [ammo]` | `commands/cmds_admin.inc:3604` | Dibuang — aksi massal berbahaya |
| `/kickallplayer` | - | Admin Lv 7+ | `(tanpa argumen)` | `commands/cmds_admin.inc:4062` | Dibuang — duplikat destruktif massal |
| `/camerapos` | - | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | `commands/cmds_admin.inc:29` | Dibuang — utilitas debug dev tanpa proteksi |
| `/camerapos2` | - | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | `commands/cmds_admin.inc:3` | Dibuang — utilitas debug dev tanpa proteksi |
| `/cameraposn` | - | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | `commands/NoClip.inc:282` | Dibuang — utilitas debug dev tanpa proteksi |
| `/exduty` | - | Ex Start (pTheStars) | `(tanpa argumen)` | `commands/cmds_admin.inc:1404` | Dibuang — fitur khusus server lama (`Ex Start`) |
| `/exmenu` | - | Ex Start (pTheStars) | `(tanpa argumen)` | `commands/cmds_admin.inc:1069` | Dibuang — fitur khusus server lama (`Ex Start`) |
| `/torture` | - | TANPA CEK (Bug Legacy!) | `[name/playerid]` | `commands/cmds_admin.inc:596` | Dibuang — celah keamanan tanpa cek admin & fitur troll |

### 3.3 Admin Pengurus & Management — Aktif (20 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/vote` | - | Admin Lv 3+ | `(create, end)` | `commands/pengurus.inc:23` | Ditunda — bergantung modul event |
| `/schedulemt` | alias: `/smt` | Admin Lv 4+ | `[option] (jam, menit)` | `commands/management.inc:159` | Akan diport di Irisan Admin 5 |
| `/gmessage` | alias: `/serverann` | Admin Lv 5+ | `[pesan]` | `commands/pengurus.inc:11` | Digabung ke `/ann` pada Irisan Admin 4 |
| `/playnearsong` | - | Admin Lv 5+ | `<link>` | `commands/pengurus.inc:316` | Dibuang — risiko privasi IP klien & URL eksternal |
| `/setfaction` | alias: `/setfact` | Admin Lv 5+ | `[name/playerid], [faction id] [pangkat]` | `commands/pengurus.inc:168` | Ditunda — bergantung modul faksi |
| `/setredmoney` | alias: `/srm` | Admin Lv 5+ | `[name/playerid] [ammount]` | `commands/pengurus.inc:148` | Dibuang — fitur ekonomi lama & bypass API ekonomi |
| `/updatedb` | alias: `/backupdb`, `/saveall`, `/saveallplayer` | Admin Lv 5+ | `(tanpa argumen)` | `commands/pengurus.inc:342` | Dibuang — usang pada arsitektur transaksi async |
| `/achangename` | - | Admin Lv 6+ | `[name/playerid] [new name]` | `commands/pengurus.inc:357` | Akan diport di Irisan Admin 5 |
| `/clearwarn` | duplikat dgn file non-aktif | Admin Lv 6+ | `[name/playerid]` | `commands/pengurus.inc:125` | Akan diport di Irisan Admin 3 |
| `/resetplaytime` | - | Admin Lv 6+ | `[name/playerid]` | `commands/pengurus.inc:112` | Dibuang — merusak metrik aktivitas pemain |
| `/resetweapoff` | - | Admin Lv 6+ | `[player name]` | `commands/pengurus.inc:69` | Ditunda — bergantung modul senjata |
| `/addapoint` | - | Admin Lv 7+ | `[name/playerid] [amount (1 - 5)]` | `commands/management.inc:290` | Dibuang — diganti analitik `audit_logs` |
| `/aresetpoint` | - | Admin Lv 7+ | `[name/playerid]` | `commands/management.inc:198` | Dibuang — diganti analitik `audit_logs` |
| `/aresign` | - | Admin Lv 7+ | `[ucp name]` | `commands/management.inc:212` | Akan diport di Irisan Admin 5 (demosi akun offline) |
| `/deletechar` | - | Admin Lv 7+ | `[ucp name]` | `commands/management.inc:305` | Dibuang — hard-delete berbahaya memutus integritas FK |
| `/forceahide` | - | Admin Lv 7+ | `[name/playerid]` | `commands/management.inc:241` | Dibuang — fitur duplikat tidak esensial |
| `/jailall` | - | Admin Lv 7+ | `[menit] [denda] [alasan]` | `commands/management.inc:3` | Dibuang — aksi destruktif massal berbahaya |
| `/oresetharta` | - | Admin Lv 7+ | `[player name]` | `commands/management.inc:60` | Dibuang — destruktif & bypass API ekonomi |
| `/rall` | - | Admin Lv 7+ | `(tanpa argumen)` | `commands/management.inc:42` | Dibuang — sistem poin admin lama |
| `/resetharta` | - | Admin Lv 7+ | `[name/playerid]` | `commands/management.inc:109` | Dibuang — destruktif & bypass API ekonomi |

### 3.4 Admin Dunia Dinamis — Aktif (90 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/gotodeer` | - | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_Hunting/hunting_functions.inc:185` | Ditunda — bergantung Modul Job Berburu |
| `/gotogarage` | - | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/Commands.inc:131` | Ditunda — bergantung Modul Kendaraan & Properti |
| `/gotogarkot` | duplikat dgn file non-aktif | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_GarasiKota/Commands.inc:125` | Ditunda — bergantung Modul Kendaraan & Garasi |
| `/gotoobjecttext` | - | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_ObjectText/objecttext.inc:318` | Ditunda — bergantung Modul Mapping In-Game |
| `/gotoslot` | - | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_Machine/dynamic_slot.inc:123` | Ditunda — bergantung Modul Hiburan/Vending |
| `/gotospeedcam` | - | Admin Lv 1+ | `[Speed Cam ID]` | `SERVER/Dynamic/Dynamic_SpeedCam/cmd.inc:15` | Ditunda — bergantung Modul Polisi & Kendaraan |
| `/ogoto` | - | Admin Lv 1+ | `[object id]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:117` | Ditunda — bergantung Modul Mapping In-Game |
| `/gotobutton` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Button/button_functions.inc:150` | Ditunda — bergantung Modul Pintu & Interaksi |
| `/gotodoor` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:302` | Ditunda — bergantung Modul Pintu & Interior |
| `/gotogate` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Gate/dynamic_gatev2.inc:138` | Ditunda — bergantung Modul Properti & Faksi |
| `/gotolabel` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Label/label_functions.inc:143` | Ditunda — bergantung Modul Mapping/World |
| `/gotorusun` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Rusun/rusun_functions.inc:211` | Ditunda — bergantung Modul Properti Rusun |
| `/gototrash` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Garbage/dynamic_garbage.inc:149` | Ditunda — bergantung Modul Kebersihan/Sidejob |
| `/gotouraniummixer` | - | Admin Lv 2+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Uranium/uranium_funcs.inc:116` | Ditunda — bergantung Modul Kriminal/Crafting |
| `/gotows` | - | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:79` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/createdoor` | - | Admin Lv 3+ | `[name]` | `SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:226` | Ditunda — bergantung Modul Pintu & Interior |
| `/editdoor` | - | Admin Lv 3+ | `[id] [pickup] [id pickup]` | `SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:323` | Ditunda — bergantung Modul Pintu & Interior |
| `/gotoatm` | - | Admin Lv 3+ | `[ID atm]` | `SERVER/Dynamic/Dynamic_Atm/ui_atm.inc:210` | Sudah ada di server baru (`economy/atm_system.inc`) |
| `/gotokanabis` | - | Admin Lv 3+ | `[ID]` | `SERVER/Dynamic/Dynamic_Ladang/ui_dynkanabis.inc:181` | Ditunda — bergantung Modul Pertanian/Ilegal |
| `/gotorent` | - | Admin Lv 3+ | `[id rental]` | `SERVER/Dynamic/Dynamic_Rental/dyn_rental.inc:154` | Ditunda — bergantung Modul Kendaraan & Rental |
| `/gotorobbery` | - | Admin Lv 3+ | `[id]` | `SERVER/Dynamic/Dynamic_Robbery/robbery_functions.inc:162` | Ditunda — bergantung Modul Kriminal & Polisi |
| `/addbutton` | - | Admin Lv 4+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Button/button_functions.inc:119` | Ditunda — bergantung Modul Pintu & Interaksi |
| `/addws` | - | Admin Lv 4+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:2` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/editbutton` | - | Admin Lv 4+ | `[id] [name] (doormodel, buttonpos, faction, family, close, open, speed)` | `SERVER/Dynamic/Dynamic_Button/button_functions.inc:171` | Ditunda — bergantung Modul Pintu & Interaksi |
| `/edittrash` | - | Admin Lv 4+ | `[id] [name] (model, position, delete)` | `SERVER/Dynamic/Dynamic_Garbage/dynamic_garbage.inc:171` | Ditunda — bergantung Modul Kebersihan/Sidejob |
| `/gotohouse` | - | Admin Lv 4+ | `[id]` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:744` | Ditunda — bergantung Modul Properti Rumah |
| `/gotointhouse` | - | Admin Lv 4+ | `[house id]` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:764` | Ditunda — bergantung Modul Properti Rumah |
| `/removebutton` | - | Admin Lv 4+ | `[id button]` | `SERVER/Dynamic/Dynamic_Button/button_functions.inc:286` | Ditunda — bergantung Modul Pintu & Interaksi |
| `/addatm` | - | Admin Lv 5+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Atm/ui_atm.inc:133` | Sudah ada di server baru (`economy/atm_system.inc`) |
| `/addlabel` | - | Admin Lv 5+ | `[text]` | `SERVER/Dynamic/Dynamic_Label/label_functions.inc:73` | Ditunda — bergantung Modul Mapping/World |
| `/addrental` | - | Admin Lv 5+ | `[type] ( 1.Motocycle 2.Boat )` | `SERVER/Dynamic/Dynamic_Rental/dyn_rental.inc:105` | Ditunda — bergantung Modul Kendaraan & Rental |
| `/addrusun` | - | Admin Lv 5+ | `[harga 30 hari] [nama rusun]` | `SERVER/Dynamic/Dynamic_Rusun/rusun_functions.inc:157` | Ditunda — bergantung Modul Properti Rusun |
| `/addslot` | - | Admin Lv 5+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Machine/dynamic_slot.inc:83` | Ditunda — bergantung Modul Hiburan/Vending |
| `/addtrash` | - | Admin Lv 5+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Garbage/dynamic_garbage.inc:120` | Ditunda — bergantung Modul Kebersihan/Sidejob |
| `/createobjecttext` | alias: `/cot` | Admin Lv 5+ | `[font color (0xFFFFFFFF)] [back color (0xFFFFFFFF)] [text]` | `SERVER/Dynamic/Dynamic_ObjectText/objecttext.inc:275` | Ditunda — bergantung Modul Mapping In-Game |
| `/destroyobjecttext` | alias: `/dot` | Admin Lv 5+ | `[object id]` | `SERVER/Dynamic/Dynamic_ObjectText/objecttext.inc:339` | Ditunda — bergantung Modul Mapping In-Game |
| `/editatm` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Atm/ui_atm.inc:173` | Ditunda — saat ini cukup `/delatm` & `/addatm` |
| `/editgate` | - | Admin Lv 5+ | `[id] [name] (model, faction, family, owner, close, open, speed, passw...` | `SERVER/Dynamic/Dynamic_Gate/dynamic_gatev2.inc:159` | Ditunda — bergantung Modul Properti & Faksi |
| `/editkanabis` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Ladang/ui_dynkanabis.inc:138` | Ditunda — bergantung Modul Pertanian/Ilegal |
| `/editobjecttext` | alias: `/eot` | Admin Lv 5+ | `[id] [name]` | `SERVER/Dynamic/Dynamic_ObjectText/objecttext.inc:359` | Ditunda — bergantung Modul Mapping In-Game |
| `/editrusun` | - | Admin Lv 5+ | `[id] [name] (location, price, reset, delete)` | `SERVER/Dynamic/Dynamic_Rusun/rusun_functions.inc:232` | Ditunda — bergantung Modul Properti Rusun |
| `/editslot` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Machine/dynamic_slot.inc:107` | Ditunda — bergantung Modul Hiburan/Vending |
| `/gotopasar` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Pasar/dyn_pasar.inc:192` | Ditunda — bergantung Modul Ekonomi/Toko |
| `/removeatm` | - | Admin Lv 5+ | `[id atm]` | `SERVER/Dynamic/Dynamic_Atm/ui_atm.inc:188` | Sudah ada di server baru sebagai `/delatm` (`economy/atm_system.inc`) |
| `/removedeer` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Hunting/hunting_functions.inc:158` | Ditunda — bergantung Modul Job Berburu |
| `/removekanabis` | - | Admin Lv 5+ | `[id kanabis]` | `SERVER/Dynamic/Dynamic_Ladang/ui_dynkanabis.inc:154` | Ditunda — bergantung Modul Pertanian/Ilegal |
| `/removelabel` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Label/label_functions.inc:109` | Ditunda — bergantung Modul Mapping/World |
| `/removeslot` | - | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_Machine/dynamic_slot.inc:144` | Ditunda — bergantung Modul Hiburan/Vending |
| `/resetrobbery` | - | Admin Lv 5+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Robbery/robbery_functions.inc:183` | Ditunda — bergantung Modul Kriminal & Polisi |
| `/addactor` | - | Admin Lv 6+ | `[skinid] [name]` | `SERVER/Dynamic/Dynamic_Actor/ui_dynactor.inc:161` | Ditunda — bergantung Modul NPC/Actor |
| `/adddeer` | - | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Hunting/hunting_functions.inc:102` | Ditunda — bergantung Modul Job Berburu |
| `/addgarage` | - | Admin Lv 6+ | `[owner garage]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/Commands.inc:1` | Ditunda — bergantung Modul Kendaraan & Properti |
| `/addgarkot` | duplikat dgn file non-aktif | Admin Lv 6+ | `[nama garkot]` | `SERVER/Dynamic/Dynamic_GarasiKota/Commands.inc:1` | Ditunda — bergantung Modul Kendaraan & Garasi |
| `/addgate` | - | Admin Lv 6+ | `[model id]` | `SERVER/Dynamic/Dynamic_Gate/dynamic_gatev2.inc:94` | Ditunda — bergantung Modul Properti & Faksi |
| `/addgudang` | - | Admin Lv 6+ | `[harga 30 hari] [nama gudang]` | `SERVER/Dynamic/Dynamic_Gudang/gudang_functions.inc:89` | Sebagian ada di `port-inventory` sebagai `/addstorage` (menunggu verifikasi) |
| `/addhouse` | - | Admin Lv 6+ | `[type] [1 - 3]` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:459` | Ditunda — bergantung Modul Properti Rumah |
| `/addicon` | duplikat dgn file non-aktif | Admin Lv 6+ | `[type]` | `SERVER/Dynamic/Dynamic_IconMap/Commands.inc:1` | Ditunda — bergantung Modul Peta/Navigasi |
| `/addkanabis` | - | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Ladang/ui_dynkanabis.inc:103` | Ditunda — bergantung Modul Pertanian/Ilegal |
| `/addpasar` | - | Admin Lv 6+ | `[type] [1 - 9]` | `SERVER/Dynamic/Dynamic_Pasar/dyn_pasar.inc:99` | Ditunda — bergantung Modul Ekonomi/Toko |
| `/addrobbery` | - | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Robbery/robbery_functions.inc:88` | Ditunda — bergantung Modul Kriminal & Polisi |
| `/adduranium` | - | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Uranium/uranium_funcs.inc:85` | Ditunda — bergantung Modul Kriminal/Crafting |
| `/addwarung` | duplikat dgn file non-aktif | Admin Lv 6+ | `[type] / 1. Warung 2. Elektronik 3. Pakaian 4. Bar` | `SERVER/Dynamic/Dynamic_Warung/warung_functions.inc:295` | Ada di `port-inventory` sebagai `/addshop` (menunggu verifikasi) |
| `/customint` | - | Admin Lv 6+ | `[house id] [int x] [int y] [int z] [int a], interior` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:434` | Ditunda — bergantung Modul Properti Rumah |
| `/deletews` | - | Admin Lv 6+ | `[wid]` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:34` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/destroyactor` | - | Admin Lv 6+ | `[id actor]` | `SERVER/Dynamic/Dynamic_Actor/ui_dynactor.inc:183` | Ditunda — bergantung Modul NPC/Actor |
| `/destroyicon` | - | Admin Lv 6+ | `[icon id]` | `SERVER/Dynamic/Dynamic_IconMap/Commands.inc:47` | Ditunda — bergantung Modul Peta/Navigasi |
| `/editactor` | - | Admin Lv 6+ | `[id] [name] / pos, model, name, anim, animclear` | `SERVER/Dynamic/Dynamic_Actor/ui_dynactor.inc:202` | Ditunda — bergantung Modul NPC/Actor |
| `/editdeer` | - | Admin Lv 6+ | `[id deer]` | `SERVER/Dynamic/Dynamic_Hunting/hunting_functions.inc:138` | Ditunda — bergantung Modul Job Berburu |
| `/editgarage` | - | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, owner, delete` | `SERVER/Dynamic/Dynamic_GarasiPribadi/Commands.inc:33` | Ditunda — bergantung Modul Kendaraan & Properti |
| `/editgarkot` | duplikat dgn file non-aktif | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, name, delete` | `SERVER/Dynamic/Dynamic_GarasiKota/Commands.inc:29` | Ditunda — bergantung Modul Kendaraan & Garasi |
| `/editgudang` | - | Admin Lv 6+ | `[id] [entinity] (price, location)` | `SERVER/Dynamic/Dynamic_Gudang/gudang_functions.inc:127` | Ditunda — menunggu inventory terverifikasi |
| `/edithouse` | - | Admin Lv 6+ | `[id] [entinity]` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:483` | Ditunda — bergantung Modul Properti Rumah |
| `/editrent` | - | Admin Lv 6+ | `[id] [name]: / location, delete, spawnpos, time` | `SERVER/Dynamic/Dynamic_Rental/dyn_rental.inc:175` | Ditunda — bergantung Modul Kendaraan & Rental |
| `/editrobbery` | - | Admin Lv 6+ | `[id] (position, delete)` | `SERVER/Dynamic/Dynamic_Robbery/robbery_functions.inc:121` | Ditunda — bergantung Modul Kriminal & Polisi |
| `/edituranium` | - | Admin Lv 6+ | `[id] [entinity] (delete, pos)` | `SERVER/Dynamic/Dynamic_Uranium/uranium_funcs.inc:132` | Ditunda — bergantung Modul Kriminal/Crafting |
| `/editwarung` | duplikat dgn file non-aktif | Admin Lv 6+ | `[position/owner/type]` | `SERVER/Dynamic/Dynamic_Warung/warung_functions.inc:415` | Ditunda — menunggu inventory terverifikasi |
| `/editws` | - | Admin Lv 6+ | `[id] [name]` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:97` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/gotoactor` | - | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Actor/ui_dynactor.inc:288` | Ditunda — bergantung Modul NPC/Actor |
| `/gotogudang` | - | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Gudang/gudang_functions.inc:201` | Sebagian ada di `port-inventory` sebagai `/gotostorage` (menunggu verifikasi) |
| `/gotoicon` | duplikat dgn file non-aktif | Admin Lv 6+ | `[icon id]` | `SERVER/Dynamic/Dynamic_IconMap/Commands.inc:25` | Ditunda — bergantung Modul Peta/Navigasi |
| `/gotowarung` | duplikat dgn file non-aktif | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functions.inc:394` | Ada di `port-inventory` sebagai `/gotoshop` (menunggu verifikasi) |
| `/removegudang` | - | Admin Lv 6+ | `[id gudang]` | `SERVER/Dynamic/Dynamic_Gudang/gudang_functions.inc:177` | Sebagian ada di `port-inventory` sebagai `/delstorage` (menunggu verifikasi) |
| `/removepasar` | - | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Pasar/dyn_pasar.inc:175` | Ditunda — bergantung Modul Ekonomi/Toko |
| `/removewarung` | duplikat dgn file non-aktif | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functions.inc:371` | Ada di `port-inventory` sebagai `/delshop` (menunggu verifikasi) |
| `/speedmenu` | - | Admin Lv 6+ | `[create/delete/position/speed]` | `SERVER/Dynamic/Dynamic_SpeedCam/cmd.inc:37` | Ditunda — bergantung Modul Polisi & Kendaraan |
| `/clone` | - | Admin Lv 7+ | `[id object]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:155` | Ditunda — bergantung Modul Mapping In-Game |
| `/createobject` | alias: `/co` | Admin Lv 7+ | `[model id]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:91` | Ditunda — bergantung Modul Mapping In-Game |
| `/deleteobject` | alias: `/dobject` | Admin Lv 7+ | `[object id]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:209` | Ditunda — bergantung Modul Mapping In-Game |
| `/editobject` | alias: `/eo` | Admin Lv 7+ | `[object id]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:135` | Ditunda — bergantung Modul Mapping In-Game |
| `/oswap` | - | Admin Lv 7+ | `[object id] [model id]` | `SERVER/Dynamic/Dynamic_Object/object_funcs.inc:192` | Ditunda — bergantung Modul Mapping In-Game |

### 3.5 Admin Kendaraan & Aset — Aktif (18 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/aveh` | - | Admin Lv 1+ | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:774` | Ditunda — bergantung Modul Kendaraan |
| `/avehlist` | alias: `/apv` | Admin Lv 1+ (+Ex Start) | `[playerid/Name]` | `SERVER/vehicles/vehicles_cmds.inc:668` | Ditunda — bergantung Modul Kendaraan |
| `/getveh` | alias: `/vget` | Admin Lv 1+ (+Ex Start) | `[VID] / /apv - mencari VID pemain` | `SERVER/vehicles/vehicles_cmds.inc:806` | Ditunda — bergantung Modul Kendaraan |
| `/gotoveh` | - | Admin Lv 1+ (+Ex Start) | `[vehid] / /apv - for find vehid` | `SERVER/vehicles/vehicles_cmds.inc:824` | Ditunda — bergantung Modul Kendaraan |
| `/respawnveh` | - | Admin Lv 1+ | `[vehid] / /apv - for find vehid` | `SERVER/vehicles/vehicles_cmds.inc:846` | Ditunda — bergantung Modul Kendaraan |
| `/sendveh` | - | Admin Lv 1+ (+Ex Start) | `[name/playerid] [vID] / /apv - mencari VID pemain` | `SERVER/vehicles/vehicles_cmds.inc:788` | Ditunda — bergantung Modul Kendaraan |
| `/takeoutveh` | alias: `/tov` | Admin Lv 1+ | `[VID Database]` | `SERVER/vehicles/vehicles_cmds.inc:65` | Ditunda — bergantung Modul Kendaraan |
| `/aeject` | - | Admin Lv 2+ | `[name/playerid]` | `SERVER/vehicles/vehicles_cmds.inc:440` | Ditunda — bergantung Modul Kendaraan |
| `/setfuel` | - | Admin Lv 3+ | `[VID] [amount]` | `SERVER/vehicles/vehicles_cmds.inc:177` | Ditunda — bergantung Modul Kendaraan |
| `/trunkfix` | - | Admin Lv 3+ | `[vehicle id]` | `SERVER/vehicles/vehicles_cmds.inc:23` | Ditunda — bergantung Modul Kendaraan |
| `/vinvis` | - | Admin Lv 3+ | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:190` | Ditunda — bergantung Modul Kendaraan |
| `/avcolor` | - | Admin Lv 4+ | `[pVehcolor1] [pVehcolor2]` | `SERVER/vehicles/vehicles_cmds.inc:2` | Ditunda — bergantung Modul Kendaraan |
| `/deletepv` | alias: `/destroypv`, `/dpv`, `/vdelete` | Admin Lv 4+ | `[VID Vehicles]` | `SERVER/vehicles/vehicles_cmds.inc:642` | Ditunda — bergantung Modul Kendaraan |
| `/amakepv` | - | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | `SERVER/vehicles/vehicles_cmds.inc:611` | Ditunda — bergantung Modul Kendaraan |
| `/createpv` | alias: `/cpv`, `/makepv`, `/makeveh`, `/vcreate` | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | `SERVER/vehicles/vehicles_cmds.inc:572` | Ditunda — bergantung Modul Kendaraan |
| `/importveh` | - | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | `SERVER/vehicles/vehicles_cmds.inc:506` | Ditunda — bergantung Modul Kendaraan |
| `/aimportveh` | - | Admin Lv 7+ | `[name/playerid] [model/name] [color1] [color2]` | `SERVER/vehicles/vehicles_cmds.inc:543` | Ditunda — bergantung Modul Kendaraan |
| `/setvehdonation` | alias: `/svd` | Admin Lv 7+ | `[pVehID]` | `SERVER/vehicles/vehicles_cmds.inc:159` | Ditunda — bergantung Modul Kendaraan |

### 3.6 Admin Inventory & Item — Aktif (7 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/itemlist` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `SERVER/inventory/inventory_functions.inc:1645` | Ditunda — menunggu inventory terverifikasi |
| `/giveitemall` | alias: `/gim` | Admin Lv 5+ | `[amounts] [item name]` | `SERVER/inventory/inventory_functions.inc:1573` | Dibuang — risiko penyalahgunaan & beban DB massal |
| `/aremoveinv` | - | Admin Lv 6+ | `[name/playerid] [item name]` | `SERVER/inventory/inventory_functions.inc:1536` | Ditunda — menunggu inventory terverifikasi |
| `/asetitem` | - | Admin Lv 6+ | `[jumlah] [nama item]` | `SERVER/inventory/inventory_functions.inc:1516` | Ditunda — menunggu inventory terverifikasi |
| `/clearitems` | - | Admin Lv 6+ | `[name/playerid]` | `SERVER/inventory/inventory_functions.inc:1628` | Ada di `port-inventory` sebagai `/clearinv` (menunggu verifikasi) |
| `/giveitem` | - | Admin Lv 6+ | `[name/playerid] [amount] [item name]` | `SERVER/inventory/inventory_functions.inc:1551` | Sudah ada di `main` & diperluas di `port-inventory` (`/beriitem`) |
| `/setitem` | - | Admin Lv 6+ | `[playerid/Name] [jumlah] [nama item]` | `SERVER/inventory/inventory_functions.inc:1600` | Ditunda — menunggu inventory terverifikasi |

### 3.7 Admin Faksi & Family — Aktif (8 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/acomponent` | - | Admin Lv 2+ | `[option] [nextopt]` | `SERVER/FractionPlayer/stuff_goodside.inc:44` | Ditunda — bergantung Modul Faksi |
| `/famcreate` | - | Admin Lv 5+ | `Families Type: 1 = Gangster / 2 = Mafia / 3 = MC / 4 = Cartel` | `SERVER/FractionPlayer/families/families_functions.inc:371` | Ditunda — bergantung Modul Family/Gang |
| `/famdelete` | - | Admin Lv 5+ | `[families id]` | `SERVER/FractionPlayer/families/families_functions.inc:672` | Ditunda — bergantung Modul Family/Gang |
| `/famedit` | - | Admin Lv 5+ | `[id] [name] / location, interior, name, leader, brankas, money` | `SERVER/FractionPlayer/families/families_functions.inc:452` | Ditunda — bergantung Modul Family/Gang |
| `/gotofamdoor` | - | Admin Lv 5+ | `[id]` | `SERVER/FractionPlayer/families/families_functions.inc:638` | Ditunda — bergantung Modul Family/Gang |
| `/setfamilies` | - | Admin Lv 5+ | `[playerid/Name] [Families ID] [Rank 1 - 6]` | `SERVER/FractionPlayer/families/families_functions.inc:340` | Ditunda — bergantung Modul Family/Gang |
| `/setblounge` | - | Admin Lv 6+ | `[jumlah]` | `SERVER/FractionPlayer/Pedagang/lounges_brankas.inc:50` | Ditunda — bergantung Modul Faksi |
| `/setbrankasbengkel` | - | Admin Lv 6+ | `[jumlah]` | `SERVER/FractionPlayer/Bengkel/bengkel_brankas.inc:21` | Ditunda — bergantung Modul Faksi |

### 3.8 Admin Job & Sidejob — Aktif (1 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/toggleelectric` | - | Admin Lv 4+ | `[alasan (kenapa ditutup/dibuka)]` | `SERVER/jobs/electrican/electric_funcs.inc:62` | Ditunda — bergantung Modul Job & Sidejob |

### 3.9 Admin Event & Utilitas — Aktif (12 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/adlog` | - | Admin Lv 1+ (+Ex Start) | `[playerid/Name]` | `SERVER/damages/damagelog_functions.inc:234` | Ditunda — bergantung modul damage log |
| `/dlogoff` | - | Admin Lv 1+ | `[player name]` | `SERVER/damages/damagelog_functions.inc:209` | Ditunda — bergantung modul damage log |
| `/ntag` | - | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | `SERVER/PlayerStuff/NameTag.inc:122` | Akan diport di Irisan Admin 4 (Tab Main `/tx`) |
| `/apm` | - | Admin Lv 2+ | `[playerid/Name] [pesan]` | `commands/cmds_player.inc:1681` | Akan diport di Irisan Admin 1 & Panel Irisan 2 |
| `/atakeradio` | - | Admin Lv 3+ | `[name/playerid]` | `SERVER/voice/radiosystem.inc:512` | Ditunda — bergantung Modul Telepon/Radio |
| `/earthquake` | - | Admin Lv 3+ | `[interval]` | `commands/earthquake.inc:39` | Dibuang — gimmick lama |
| `/update` | - | Admin Lv 3+ | `(tanpa argumen)` | `SERVER/systems/systems_update.inc:750` | Ditunda — bergantung modul `systems` |
| `/updateall` | - | Admin Lv 3+ | `(tanpa argumen)` | `SERVER/systems/systems_update.inc:762` | Ditunda — bergantung modul `systems` |
| `/event` | duplikat dgn file non-aktif | Admin Lv 4+ | `message [text]` | `SERVER/events/command.inc:3` | Ditunda — bergantung modul event |
| `/addkompensasi` | - | Admin Lv 5+ | `[kompensasi] [expired time [hari]]` | `SERVER/voucher/voucher_functions.inc:33` | Ditunda — bergantung modul `voucher` |
| `/removekompensasi` | - | Admin Lv 5+ | `(tanpa argumen)` | `SERVER/voucher/voucher_functions.inc:59` | Ditunda — bergantung modul `voucher` |
| `/cvc` | - | Admin Lv 6+ | `[name/playerid] [ammount (jumlah yang ingin diconvert)]` | `SERVER/PlayerStuff/player_slot.inc:386` | Ditunda — bergantung modul `PlayerStuff` |

### 3.10 Discord Bot — Aktif (2 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `DCMD:offline` | - | Admin Lv 7+ | `(tanpa argumen)` | `commands/DISCORD.inc:272` | Ditunda — bergantung modul integrasi Discord |
| `DCMD:online` | - | Admin Lv 7+ | `(tanpa argumen)` | `commands/DISCORD.inc:263` | Ditunda — bergantung modul integrasi Discord |

### 3.11 Pemain Umum & RP — Aktif (94 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/accept` | alias: `/acc` | Pemain (Lv 0) | `[entinity] (taxi, carry, seat)` | `commands/cmds_player.inc:896` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/admins` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_admin.inc:1322` | Akan diport di Irisan Admin 1 |
| `/ado` | - | Pemain (Lv 0) | `[text] 'off' untuk menghapus text` | `commands/cmds_player.inc:1641` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/asdsadaskdaskdpm` | - | Pemain (Lv 0) | `[playerid/Name] [pesan]` | `commands/cmds_player.inc:1701` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/ask` | - | Pemain (Lv 0) | `[message]` | `SERVER/reports/systems_ask.inc:79` | Akan diport di Irisan Admin 5 |
| `/attachedit` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:149` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/b` | - | Pemain (Lv 0) | `[local OOC]` | `commands/cmds_player.inc:1809` | Sudah ada di server baru (`commands/rp_chat.inc`) |
| `/buymod` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehiclemod/cmd.inc:1` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/buyobat` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:2` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/carry` | - | Pemain (Lv 0) | `[name/playerid]` | `commands/cmds_player.inc:851` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/carsteal` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/carsteal/carsteal_functions.inc:154` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/changebet` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/player_slot.inc:375` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/checkmypoint` | alias: `/cmp` | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_admin.inc:165` | Dibuang — diganti analitik `audit_logs` |
| `/cl` | - | Pemain (Lv 0) | `[angka1] [option] [angka2]` | `commands/cmds_player.inc:309` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/clearchat` | alias: `/cc` | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1865` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/cmusik` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:559` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/csinfo` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/carsteal/carsteal_functions.inc:118` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/cursor` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1531` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/delay` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:386` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/dgun` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:142` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/dice` | - | Pemain (Lv 0) | `[type dice] (1. Satu Dadu / 2. Dua Dadu)` | `commands/cmds_player.inc:52` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/dlog` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/damages/damagelog_functions.inc:245` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/do` | - | Pemain (Lv 0) | `[actions]` | `SERVER/PlayerStuff/player_actions.inc:41` | Sudah ada di server baru (`commands/rp_chat.inc`) |
| `/dokterloc` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/[Althaf]/Dokterlokal/dokterlokal_functions.inc:568` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/dokterlokal` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:171` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/drone` | - | Pemain (Lv 0) | `WHITE` | `SERVER/[AlthafDrone]/Commands.inc:1` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/elist` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1131` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/ems` | - | Pemain (Lv 0) | `[message]` | `commands/cmds_player.inc:757` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/eprop1` | - | Pemain (Lv 0) | `[nama animasi]` | `SERVER/systems/systems_emote.inc:521` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/evipname` | - | VIP | `(tanpa argumen)` | `commands/cmds_player.inc:499` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/exittrunk` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:259` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/fakeafk` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:126` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/fashion` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/toys/toys.inc:210` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/fcrash` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:155` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/fixme` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1238` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/flist` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1139` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/fspawn` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:102` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/gum` | - | Pemain (Lv 0) | `[name/playerid] [jumlah]` | `commands/cmds_player.inc:1607` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/health` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1511` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/helm` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/toys/toys_helmet.inc:332` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/help` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1360` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/helpbb` | - | Pemain (Lv 0) | `[name] /  play, ambil` | `commands/cmds_player.inc:1065` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/hidebpjs` | alias: `/hbpjs` | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1558` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/hidekta` | alias: `/hkta` | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1548` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/hktp` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1537` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/hunt` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Hunting/hunting_functions.inc:216` | Ditunda — bergantung Modul Job Berburu |
| `/id` | - | Pemain (Lv 0) | `[playerid/Name]` | `commands/cmds_admin.inc:1568` | Akan diport di Irisan Admin 5 (pemain umum) |
| `/invis` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:134` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/klaimkompensasi` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/voucher/voucher_functions.inc:74` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/livemode` | - | Pemain (Lv 0) | `[judul]` | `commands/cmds_player.inc:80` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/livemodeoff` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:92` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/livestream` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:68` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/lockdoor` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:197` | Ditunda — bergantung Modul Pintu & Interior |
| `/mapstealer` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:110` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/mask` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:467` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/me` | - | Pemain (Lv 0) | `[actions]` | `SERVER/PlayerStuff/player_actions.inc:1` | Sudah ada di server baru (`commands/rp_chat.inc`) |
| `/mek` | - | Pemain (Lv 0) | `[message]` | `commands/cmds_player.inc:804` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/mprice` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:517` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/mypos` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1497` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/mytime` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/timers/timer_ptask_update.inc:813` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/mywarn` | duplikat dgn file non-aktif | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:349` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/netstats` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:162` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/o` | - | VIP | `[global chat]` | `commands/cmds_admin.inc:1538` | Sudah ada di server baru (`commands/rp_chat.inc`) |
| `/pay` | - | Pemain (Lv 0) | `[name/playerid] [jumlah]` | `commands/cmds_player.inc:1567` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/pclose` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/[Althaf]/Payheck_System/Paycheck_Functions.inc:633` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/place` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/gamexo.pwn:78` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/qa` | - | Pemain (Lv 0) | `[jawaban]` | `commands/cmds_admin.inc:1243` | Ditunda — bergantung Modul Event |
| `/race` | - | Pemain (Lv 0) | `[scp/finish/invite/kick/start/removefinish/leave/tablet]` | `SERVER/systems/systems_race.inc:811` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/rem` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:118` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/report` | - | Pemain (Lv 0) | `[message]` | `SERVER/reports/systems_reports.inc:102` | Akan diport di Irisan Admin 5 |
| `/rst` | - | Pemain (Lv 0) | `[message]` | `commands/cmds_player.inc:781` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/saving` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1484` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/sb` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/toys/toys_helmet.inc:373` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/sc` | - | Pemain (Lv 0) | `[nama pakaian]` | `SERVER/clothes/clothes_functions.inc:39` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/servertick` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_admin.inc:1302` | Dibuang — diagnostik internal cukup di Admin Panel |
| `/setrender` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/streamer/streamer.inc:51` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/settings` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:283` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/sid` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/NameTag.inc:114` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/skydive` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:452` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/sm` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:407` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/spin` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/player_slot.inc:336` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/spm` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_SpeedCam/cmd.inc:10` | Ditunda — bergantung Modul Polisi & Kendaraan |
| `/stats` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1635` | Sudah ada di server baru (`commands/rp_chat.inc`) |
| `/stopsmoke` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1459` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/stopsong` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_admin.inc:4103` | Dibuang — fitur audio stream URL eksternal tidak dipakai |
| `/stopvape` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1470` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/tag` | - | Pemain (Lv 0) | `[create/track/clean/info]` | `SERVER/tags/cmd.inc:1` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/takebb` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:1077` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/testscreen` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/player_login.inc:107` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/tinfo` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:230` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/uncarry` | - | Pemain (Lv 0) | `(tanpa argumen)` | `commands/cmds_player.inc:874` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/w` | - | Pemain (Lv 0) | `(hisper) [playerid/Name] [pesan]` | `commands/cmds_player.inc:1757` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/weapon` | alias: `/gun` | Pemain (Lv 0) | `[name] /  give, drop, pickup, pos, bone, hide` | `SERVER/weapons/weapons_functions.inc:168` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/xo` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/PlayerStuff/gamexo.pwn:32` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |

### 3.12 Kendaraan — Aktif (13 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/120811` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:433` | Ditunda — bergantung Modul Kendaraan |
| `/agiveplate` | - | Pemain (Lv 0) | `[VID]` | `SERVER/vehicles/vehicles_cmds.inc:131` | Ditunda — bergantung Modul Kendaraan |
| `/aseat` | - | Pemain (Lv 0) | `[driver id]` | `SERVER/vehicles/vehicles_cmds.inc:46` | Ditunda — bergantung Modul Kendaraan |
| `/eject` | - | Pemain (Lv 0) | `[playerid/Name]` | `SERVER/vehicles/vehicles_cmds.inc:479` | Ditunda — bergantung Modul Kendaraan |
| `/en` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:920` | Ditunda — bergantung Modul Kendaraan |
| `/myv` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:865` | Ditunda — bergantung Modul Kendaraan |
| `/peler` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:767` | Ditunda — bergantung Modul Kendaraan |
| `/seatbelt` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/toys/toys_helmet.inc:374` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/sellveh` | - | Pemain (Lv 0) | `[name/playerid] [VID] [harga]` | `SERVER/vehicles/vehicles_cmds.inc:200` | Ditunda — bergantung Modul Kendaraan |
| `/sl` | - | Pemain (Lv 0) | `[speed] / /sl 0 untuk disable` | `SERVER/vehicles/vehicles_cmds.inc:454` | Ditunda — bergantung Modul Kendaraan |
| `/tow` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:985` | Ditunda — bergantung Modul Kendaraan |
| `/untow` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:1015` | Ditunda — bergantung Modul Kendaraan |
| `/windows` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/vehicles/vehicles_cmds.inc:947` | Ditunda — bergantung Modul Kendaraan |

### 3.13 Properti, Bisnis & Ekonomi — Aktif (5 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/klaimrumah` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_House/dyn_house.inc:1867` | Ditunda — bergantung Modul Properti Rumah |
| `/klaimws` | - | Faksi/Bengkel | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:257` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/lockws` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:227` | Ditunda — bergantung Modul Kendaraan & Bengkel |
| `/mywarung` | duplikat dgn file non-aktif | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Warung/warung_functions.inc:193` | Ditunda — bergantung Modul Toko (`port-inventory`) |
| `/wsstorage` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Workshop/workshop_cmds.inc:196` | Ditunda — bergantung Modul Kendaraan & Bengkel |

### 3.14 Faksi & Family — Aktif (39 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/110` | - | Faksi News | `[pesan]` | `commands/cmds_faction.inc:645` | Ditunda — bergantung Modul Faksi |
| `/111` | - | Faksi EMS | `[pesan]` | `commands/cmds_faction.inc:633` | Ditunda — bergantung Modul Faksi |
| `/blacklist` | - | Faksi Polisi | `[playerid/Name] [reason]` | `SERVER/blacklist/blacklist_functions.inc:125` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/destroyflare` | alias: `/unflare` | Faksi News | `(tanpa argumen)` | `commands/cmds_faction.inc:138` | Ditunda — bergantung Modul Faksi |
| `/fa` | - | Faksi Polisi | `[pesan]` | `commands/cmds_faction.inc:659` | Ditunda — bergantung Modul Faksi |
| `/families` | alias: `/famlist` | Family | `(tanpa argumen)` | `SERVER/FractionPlayer/families/families_functions.inc:797` | Ditunda — bergantung Modul Family/Gang |
| `/fhelp` | - | Faksi EMS | `(tanpa argumen)` | `commands/cmds_faction.inc:2` | Ditunda — bergantung Modul Faksi |
| `/flare` | - | Faksi News | `(tanpa argumen)` | `commands/cmds_faction.inc:100` | Ditunda — bergantung Modul Faksi |
| `/gate` | - | Faksi | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Gate/dynamic_gatev2.inc:267` | Ditunda — bergantung Modul Properti & Faksi |
| `/giveplate` | - | Faksi Polisi | `[VID]` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2989` | Ditunda — bergantung Modul Faksi |
| `/givesim` | - | Faksi Polisi | `[playerid/Name] [type sim] / 1.SIM A 2.SIM B 3.SIM C` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2932` | Ditunda — bergantung Modul Faksi |
| `/gps` | - | Faksi EMS | `(tanpa argumen)` | `commands/cmds_player.inc:1872` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/invoice` | - | Faksi | `[targetid]` | `SERVER/invoices/invoices.inc:3` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |
| `/jobduty` | - | Faksi News | `(tanpa argumen)` | `SERVER/FractionPlayer/Trans/trans_stuffs.inc:299` | Ditunda — bergantung Modul Faksi |
| `/makebpjs` | - | Faksi EMS | `[name/playerid] [faskes]` | `commands/cmds_faction.inc:473` | Ditunda — bergantung Modul Faksi |
| `/makegunlic` | - | Faksi Polisi | `[name/playerid]` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2911` | Ditunda — bergantung Modul Faksi |
| `/makehuntlic` | - | Faksi Pemerintah | `[name/playerid]` | `SERVER/FractionPlayer/Pemerintah/pemerintah_functions.inc:1178` | Ditunda — bergantung Modul Faksi |
| `/makekta` | - | Faksi EMS | `[name/playerid]` | `commands/cmds_faction.inc:184` | Ditunda — bergantung Modul Faksi |
| `/makektp` | - | Faksi Pemerintah | `[name/playerid]` | `SERVER/FractionPlayer/Pemerintah/pemerintah_functions.inc:1195` | Ditunda — bergantung Modul Faksi |
| `/makeskck` | - | Faksi | `[playerid/Name] [Keterangan]` | `commands/cmds_faction.inc:492` | Ditunda — bergantung Modul Faksi |
| `/makesks` | - | Faksi EMS | `[playerid/Name] [Keterangan]` | `commands/cmds_faction.inc:452` | Ditunda — bergantung Modul Faksi |
| `/melt` | - | Faksi Polisi | `(tanpa argumen)` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2786` | Ditunda — bergantung Modul Faksi |
| `/modif` | - | Faksi News | `(tanpa argumen)` | `SERVER/FractionPlayer/Bengkel/bengkel_functions.inc:31` | Ditunda — bergantung Modul Faksi |
| `/myfam` | - | Family | `(tanpa argumen)` | `SERVER/FractionPlayer/families/families_functions.inc:759` | Ditunda — bergantung Modul Family/Gang |
| `/pdm` | - | Faksi Polisi | `(tanpa argumen)` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2800` | Ditunda — bergantung Modul Faksi |
| `/ro` | - | Faksi News | `[message]` | `commands/cmds_faction.inc:77` | Ditunda — bergantung Modul Faksi |
| `/setargo` | - | Faksi | `[argo]` | `SERVER/FractionPlayer/Trans/trans_stuffs.inc:129` | Ditunda — bergantung Modul Faksi |
| `/setbems` | - | Faksi EMS | `[amount]` | `SERVER/FractionPlayer/EMS/ems_brankas.inc:25` | Ditunda — bergantung Modul Faksi |
| `/takegunlic` | - | Faksi Polisi | `[name/playerid]` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2814` | Ditunda — bergantung Modul Faksi |
| `/takektp` | - | Faksi Pemerintah | `[playerid/Name]` | `commands/cmds_faction.inc:213` | Ditunda — bergantung Modul Faksi |
| `/takesim` | - | Faksi Polisi | `[playerid/Name] [sim] / 1. SIM A 2.SIM B 3.SIM C` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2853` | Ditunda — bergantung Modul Faksi |
| `/takeskck` | - | Faksi Polisi | `[name/playerid]` | `SERVER/FractionPlayer/Police/sapd_functions.inc:2835` | Ditunda — bergantung Modul Faksi |
| `/taser` | - | Faksi | `(tanpa argumen)` | `commands/cmds_faction.inc:160` | Ditunda — bergantung Modul Faksi |
| `/taxiduty` | - | Faksi | `(tanpa argumen)` | `SERVER/FractionPlayer/Trans/trans_stuffs.inc:104` | Ditunda — bergantung Modul Faksi |
| `/togsiren` | - | Faksi Polisi | `[entity] / roof, dashboard, mid, off` | `commands/cmds_faction.inc:536` | Ditunda — bergantung Modul Faksi |
| `/togspeedtrap` | - | Faksi | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_SpeedCam/cmd.inc:109` | Ditunda — bergantung Modul Polisi & Kendaraan |
| `/trace` | - | Faksi | `[1. NO HP / 2. Plat Kendaraan] [Nomor HP/Plat Kendaraan]` | `commands/cmds_faction.inc:233` | Ditunda — bergantung Modul Faksi |
| `/ubahnamaktp` | - | Faksi Pemerintah | `[name/playerid] [nama baru]` | `SERVER/FractionPlayer/Pemerintah/pemerintah_functions.inc:1105` | Ditunda — bergantung Modul Faksi |
| `/unblacklist` | - | Faksi Polisi | `[playerid]` | `SERVER/blacklist/blacklist_functions.inc:32` | Ditunda — evaluasi di irisan RP/fitur pemain berikutnya |

### 3.15 Job & Sidejob — Aktif (6 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/angkatsawit` | - | Job/Sidejob | `(tanpa argumen)` | `SERVER/jobs/sawit/functions_sawit.inc:310` | Ditunda — bergantung Modul Job & Sidejob |
| `/endjob` | - | Job/Sidejob | `(tanpa argumen)` | `SERVER/jobs/sawit/functions_sawit.inc:119` | Ditunda — bergantung Modul Job & Sidejob |
| `/group` | - | Job/Sidejob | `(accept / decline)` | `SERVER/jobs/electrican/electric_funcs.inc:726` | Ditunda — bergantung Modul Job & Sidejob |
| `/joinjob` | - | Job/Sidejob | `(tanpa argumen)` | `SERVER/jobs/sawit/functions_sawit.inc:96` | Ditunda — bergantung Modul Job & Sidejob |
| `/jualSawit` | - | Job/Sidejob | `(tanpa argumen)` | `SERVER/jobs/sawit/functions_sawit.inc:329` | Ditunda — bergantung Modul Job & Sidejob |
| `/takekit` | - | Job/Sidejob | `(tanpa argumen)` | `SERVER/jobs/electrican/electric_funcs.inc:713` | Ditunda — bergantung Modul Job & Sidejob |

### 3.16 Sosial, UI & Event — Aktif (15 Command)

| Command | Alias / Duplikat | Level / Hak | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|
| `/aindex` | - | Pemain (Lv 0) | `[animlib] [animname]` | `SERVER/user-interface/ui_animations.inc:1096` | Ditunda — bergantung Modul Animasi/Emote |
| `/e` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[nama animasi]` | `SERVER/user-interface/ui_animations.inc:1105` | Ditunda — bergantung Modul Animasi/Emote |
| `/e` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[nama animasi]` | `SERVER/user-interface/ui_emotesnew.inc:1775` | Ditunda — bergantung Modul Animasi/Emote |
| `/eilist` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/user-interface/ui_animations.inc:1158` | Ditunda — bergantung Modul Animasi/Emote |
| `/eilist` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/user-interface/ui_emotesnew.inc:1829` | Ditunda — bergantung Modul Animasi/Emote |
| `/einter` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[name/playerid] [animasi]` | `SERVER/user-interface/ui_animations.inc:1126` | Ditunda — bergantung Modul Animasi/Emote |
| `/einter` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[name/playerid] [animasi]` | `SERVER/user-interface/ui_emotesnew.inc:1797` | Ditunda — bergantung Modul Animasi/Emote |
| `/emotemenu` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/user-interface/ui_emotesnew.inc:1681` | Ditunda — bergantung Modul Animasi/Emote |
| `/eprop` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[nama animasi property]` | `SERVER/user-interface/ui_animations.inc:1081` | Ditunda — bergantung Modul Animasi/Emote |
| `/eprop` | **DUPLIKAT AKTIF** | Pemain (Lv 0) | `[nama animasi property]` | `SERVER/user-interface/ui_emotesnew.inc:1760` | Ditunda — bergantung Modul Animasi/Emote |
| `/epropmenu` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/user-interface/ui_emotesnew.inc:1750` | Ditunda — bergantung Modul Animasi/Emote |
| `/gacha` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/[Althaf]/Gacha_System/gacha_functions.inc:1001` | Ditunda — bergantung Modul Event & Sosial |
| `/r` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/voice/radiosystem.inc:434` | Ditunda — bergantung Modul Telepon/Radio |
| `/sv` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/voice/radiosystem.inc:468` | Ditunda — bergantung Modul Telepon/Radio |
| `/vkeys` | - | Pemain (Lv 0) | `(tanpa argumen)` | `SERVER/voice/radiosystem.inc:479` | Ditunda — bergantung Modul Telepon/Radio |

### 3.17 Command pada File Tidak Aktif / Tidak Di-include `Main.pwn` (56 Command)

> File-file berikut berada di folder `gamemodes/` proyek lama tetapi **tidak pernah di-`#include`** oleh `Main.pwn` (kode cadangan/duplikat/arsip lama). Dicatat lengkap untuk audit menyeluruh dan seluruhnya ditandai **Dibuang**.

| Command | Duplikat dgn Aktif? | Level / Hak | Kategori | Argumen | File Sumber | Status Porting |
|---|---|---|---|---|---|---|
| `/basement` | - | Admin Lv 6+ | Admin Dunia Dinamis | `(create, delete, enter, exit)` | `SERVER/Dynamic/Dynamic_Basement/cmd.inc:10` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/createbisnis` | - | Admin Lv 6+ | Admin Dunia Dinamis | `[type]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:897` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotobisnis` | - | Admin Lv 2+ | Admin Dunia Dinamis | `[bid]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:982` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editbisnis` | - | Admin Lv 6+ | Admin Dunia Dinamis | `[bid] [type] [string]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:1001` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/lockbisnis` | - | Pemain (Lv 0) | Pemain Umum & RP | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:1195` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/bm` | - | Pemain (Lv 0) | Pemain Umum & RP | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:1225` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/bwithdraw` | - | Pemain (Lv 0) | Pemain Umum & RP | `[amount]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:1233` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/bisnis` | - | Admin Lv 6+ | Admin Dunia Dinamis | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Business/business_functions.inc:86` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addfgarage` | - | Admin Lv 5+ | Admin Dunia Dinamis | `[faction id] [name] (1.Kepolisian 2.Pemerintah 3.EMS 4.Trans 5.Bengke...` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:165` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/removefgarage` | - | Admin Lv 5+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:198` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editfgarage` | - | Admin Lv 5+ | Admin Dunia Dinamis | `[id] [name] (position, spawnveh, name, faction)` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:223` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/fgarage` | - | Faksi News | Faksi & Family | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:285` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addgarkot` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[nama garkot]` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:110` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editgarkot` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[id] [enitity] / location, spawnpos, name, delete` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:138` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotogarkot` | Ya (ada versi aktif) | Admin Lv 1+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:266` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addgarkot` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[nama garkot]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:110` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editgarkot` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[id] [enitity] / location, spawnpos, name, delete` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:138` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotogarkot` | Ya (ada versi aktif) | Admin Lv 1+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:266` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addicon` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[map icon]` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:69` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editicon` | - | Admin Lv 6+ | Admin Dunia Dinamis | `[id] [entinity] / delete, iconid, location` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:99` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotoicon` | Ya (ada versi aktif) | Admin Lv 2+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:158` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addrusuns` | - | Admin Lv 6+ | Admin Dunia Dinamis | `[harga 30 hari] [nama rusun]` | `SERVER/Dynamic/Dynamic_Rusun/Commands.inc:3` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/removerusun` | - | Admin Lv 6+ | Admin Dunia Dinamis | `[id rusun]` | `SERVER/Dynamic/Dynamic_Rusun/Commands.inc:20` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/mywarung` | Ya (ada versi aktif) | Pemain (Lv 0) | Properti, Bisnis & Ekonomi | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:328` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addwarung` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[type] / 1. Warung 2. Elektronik 3. Pakaian 4. Bar` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:430` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/removewarung` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:506` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotowarung` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:529` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editwarung` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Dunia Dinamis | `[position/owner/type]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:550` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/tandu` | - | Faksi EMS | Faksi & Family | `[entinity] (equip, drop, pickup, destroy, load, unload, ambulance)` | `SERVER/FractionPlayer/EMS/medic_funcs.inc:48` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/setbgojek` | - | Pemain (Lv 0) | Faksi & Family | `[jumlah]` | `SERVER/FractionPlayer/Gojek/brankas_gojek.inc:20` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/ag` | - | Faksi News | Faksi & Family | `[id pesanan]` | `SERVER/FractionPlayer/Gojek/cmds_gojek.inc:73` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/cg` | - | Faksi News | Faksi & Family | `[id pesanan]` | `SERVER/FractionPlayer/Gojek/cmds_gojek.inc:154` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/eg` | - | Faksi News | Faksi & Family | `[id pesanan]` | `SERVER/FractionPlayer/Gojek/cmds_gojek.inc:170` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/cgopay` | - | Faksi | Faksi & Family | `[playerd/Name] [jumlah]` | `SERVER/FractionPlayer/Gojek/cmds_gojek.inc:207` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/callsign` | - | Faksi Polisi | Faksi & Family | `[text] 'off' untuk menghapus` | `SERVER/FractionPlayer/Police/callsign.inc:45` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/setbpolice` | - | Admin Lv 6+ | Admin Faksi & Family | `[jumlah]` | `SERVER/FractionPlayer/Police/sapd_brankas.inc:21` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/addfamgarkot` | - | Admin Lv 6+ | Admin Faksi & Family | `(tanpa argumen)` | `SERVER/FractionPlayer/families/families_garage.inc:135` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/gotofamgarage` | - | Admin Lv 3+ | Admin Faksi & Family | `[id]` | `SERVER/FractionPlayer/families/families_garage.inc:161` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/editfamgarkot` | - | Admin Lv 6+ | Admin Faksi & Family | `[id] [name] / famid, delete, position, spawnpos` | `SERVER/FractionPlayer/families/families_garage.inc:184` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/flashlight` | - | Pemain (Lv 0) | Pemain Umum & RP | `(tanpa argumen)` | `SERVER/PlayerStuff/Flashlight.inc:13` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/alscreen` | - | Pemain (Lv 0) | Pemain Umum & RP | `(tanpa argumen)` | `SERVER/PlayerStuff/althaf_login.inc:209` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/event` | Ya (ada versi aktif) | Admin Lv 3+ | Admin Event & Utilitas | `[option] [extendstring]` | `SERVER/events/tdm_events.inc:509` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/xmas` | - | Pemain (Lv 0) | Sosial, UI & Event | `(tanpa argumen)` | `SERVER/events/xmas.inc:27` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/buyplant` | - | Job/Sidejob | Job & Sidejob | `[jumlah] [nama tanaman]` | `SERVER/jobs/farmer/farmer_vars.inc:2179` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/setlumbung` | - | Admin Lv 6+ | Admin Job & Sidejob | `[jumlah]` | `SERVER/jobs/farmer/farmer_vars.inc:2267` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/sellplant` | - | Job/Sidejob | Job & Sidejob | `[nama tanaman]` | `SERVER/jobs/farmer/farmer_vars.inc:2286` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/mywarn` | Ya (ada versi aktif) | Pemain (Lv 0) | Pemain Umum & RP | `(tanpa argumen)` | `SERVER/reports/warning.inc:111` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/owarn` | Ya (ada versi aktif) | Admin Lv 1+ | Admin Inti & Moderasi | `[player name]` | `SERVER/reports/warning.inc:117` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/warn` | Ya (ada versi aktif) | Admin Lv 1+ | Admin Inti & Moderasi | `[name/playerid]` | `SERVER/reports/warning.inc:137` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/unwarn` | Ya (ada versi aktif) | Admin Lv 2+ | Admin Inti & Moderasi | `[name/playerid]` | `SERVER/reports/warning.inc:157` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/clearwarn` | Ya (ada versi aktif) | Admin Lv 6+ | Admin Inti & Moderasi | `[name/playerid]` | `SERVER/reports/warning.inc:175` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/ajail` | Ya (ada versi aktif) | Admin Lv 2+ | Admin Inti & Moderasi | `(tanpa argumen)` | `SERVER/reports/warning.inc:197` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/jail` | Ya (ada versi aktif) | Admin Lv 1+ (+Ex Start) | Admin Inti & Moderasi | `[name/playerid] [menit] [denda] [alasan]` | `SERVER/reports/warning.inc:221` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/ojail` | Ya (ada versi aktif) | Admin Lv 2+ | Admin Inti & Moderasi | `[player name] [menit] [denda] [alasan]` | `SERVER/reports/warning.inc:278` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/relationcheck` | - | Admin Lv 3+ | Admin Event & Utilitas | `[playerid/PartOfName]` | `SERVER/systems/Relation.inc:211` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
| `/inviteboxing` | - | Pemain (Lv 0) | Pemain Umum & RP | `[name/playerid] [jumlah taruhan]` | `commands/boxing_funcs.inc:52` | Dibuang — file tidak aktif (tidak di-include `Main.pwn`) |
