# Audit & Desain Sistem Admin + Admin Panel CEF — Kota Impian Roleplay

> **Status Dokumen:** Tahap Audit & Desain Saja (Branch `port-admin` dari `main` @ `fe2e530`).
> **Batasan Fase Ini:** Belum ada kode Pawn, UI, maupun file SQL migrasi yang diubah. Seluruh data server lama (`C:\Users\Pongo\Downloads\GM-HOPE-3.0`) dibaca secara *read-only* tanpa membaca baris `INSERT` dari `hope3.0.sql`, tanpa menyalin kode/file konfigurasi lama, dan tanpa menampilkan nilai rahasia.
> **Daftar Command Lengkap (Server Baru & Server Lama):** Lihat [`docs/COMMANDS.md`](../COMMANDS.md).

---

## 1. Audit Sistem Admin Lama (`GM-HOPE-3.0`)

### 1.1 Sistem Rank, Jumlah Level, dan Penyimpanan Data

Pada gamemode lama `GM-HOPE-3.0`, sistem rank admin memiliki ketidakkonsistenan antara fungsi pemetaan nama rank dan pengecekan level aktual di perintah:

- **Jumlah Level:**
  - Fungsi `AdminName(level)` (`gamemodes/SERVER/systems/systems_native.inc:845-871`) memetakan **7 tingkat** (`0` s.d. `6`, dengan `case 6..10` seluruhnya dilabeli `"Management"`).
  - Pada kode command aktual, terdapat **20 command aktif** yang mensyaratkan **`pAdmin >= 7`** (`CheckAdmin(playerid, 7)` / `pAdmin < 7`) — terutama di `commands/management.inc`, `SERVER/Dynamic/Dynamic_Object/object_funcs.inc`, `SERVER/vehicles/vehicles_cmds.inc`, `commands/DISCORD.inc`, dan `commands/cmds_admin.inc`. Anehnya, `/setadmin` (`cmds_admin.inc:4030`) hanya mengizinkan input `0..6`, sehingga level `7` hanya bisa ditetapkan langsung melalui database.
  - Selain hierarki numerik `0..7`, terdapat peran non-hierarki **`Ex Start`** (`Char_TheStars`), serta **3 nama UCP yang di-hardcode** langsung di dalam `GetStaffRank(playerid)` (`systems_native.inc:883-894`) untuk menimpa tampilan nama rank menjadi `"Developer"`, `"Owner Keren"`, dan `"Arsitek"`.

| Level (`Char_Admin`) | Nama di `AdminName()` | Peran / Hak Utama di GM Lama | Jumlah Command Aktif (Min Level) |
|---:|---|---|---:|
| `0` | `Bukan Admin` | Pemain biasa (termasuk akses `/admins` versi ringkas) | — |
| `1` | `Helper` | Duty (`/aduty`), chat `/a`, report/ask (`/reports`, `/ar`, `/asks`, `/ans`), teleport (`/goto`, `/gethere`, `/sendto`, `/tpm`), `/spec`, `/kick`, `/jail`, `/unjail`, `/arevive`, `/slap`, `/astats`, `/ostats`, `/aka`, `/akaip`, `/getip`, `/veh`, `/dveh`, `/adveh`, `/setint`, `/setvw` | 66 |
| `2` | `Admin I` | Temp-ban 1–10 hari (`/ban`), `/unban`, `/banip`, `/unbanip`, `/warn`, `/unwarn`, `/owarn`, `/awarn`, `/ojail`, `/mute`, `/unmute`, `/freeze`, `/unfreeze`, `/ann`, `/apm`, `/togooc`, `/setjob`, `/areviveall`, respawn kendaraan | 39 |
| `3` | `Admin II` | Ban permanen (`0` hari) & `/oban`, `/blockucp`, `/ahide`, `/sethp`, `/sethpall`, `/setam`, `/sethbe`, `/setstress`, `/takemoney`, `/givemoneyall`, `/annp`, `/vote`, `/clearreports`, `/clearask`, `/afix`, `/vsethealth`, `/resetweap`, `/restart` (`gmx`), `/explode`, `/togspy` | 50 |
| `4` | `Admin III` | `/setskin`, `/settime`, `/setweather`, `/gotoco`, `/setlevel`, `/giveweap`, `/clearallchat`, `/schedulemt`, `/resetdelay`, `/event`, kelola sebagian entitas dinamis | 21 |
| `5` | `Pengurus` | `/noclip`, `/gmessage`, `/setbankmoney`, `/setfaction`, `/setfamilies`, `/setredmoney`, `/reco`, `/oreco`, `/resetinv`, `/playsong`, `/playnearsong`, `/updatedb`, kelola ATM/label/slot/rental/rusun/family | 40 |
| `6` | `Management` | `/setadmin` (0–6), `/setadminname`, `/panel` (atau RCON), `/setmoney`, `/givemoney`, `/giveredmoney`, `/setvip`, `/clearwarn`, `/achangename`, `/kickall`, `/stafflist`, `/atoggle`, `/customrek`, `/customnumber`, `/customplate`, `/giveitem`, `/clearitems`, kelola mayoritas properti/warung/gudang/house | 67 |
| `7` | *(tetap tampil `Management`)* | `/jailall`, `/kickallplayer`, `/giveweapall`, `/resetharta`, `/oresetharta`, `/deletechar`, `/aresign`, `/rall`, `/addapoint`, `/aresetpoint`, `/forceahide`, objek dinamis (`/createobject`, `/editobject`, `/deleteobject`), `DCMD:online`/`offline` | 20 |
| `Ex Start` | `Ex Start` (`Char_TheStars=1`) | Bukan level numerik; memiliki `/exduty`, `/exmenu`, dan diizinkan mengakses ~38 command Lv 1+ (termasuk `/kick`, `/jail`, `/spec`, `/goto`, `/gethere`, `/veh`, `OnPlayerClickMap` teleport) | 2 khusus (+38 bersama Lv 1+) |

- **Cara Penyimpanan (DDL `hope3.0.sql` — hanya struktur `CREATE TABLE`, tanpa `INSERT`):**
  1. **Melekat per karakter (BUKAN per akun UCP!):** Disimpan di tabel `player_characters` (`InnoDB`, `latin1_swedish_ci`) pada kolom:
     - `Char_Admin TINYINT(3) UNSIGNED NOT NULL DEFAULT 0`
     - `Char_AdminName VARCHAR(24) DEFAULT 'None'`
     - `Char_AdminRankName VARCHAR(64) DEFAULT 'NULL'` *(didefinisikan di DB tetapi tidak digunakan secara konsisten; tampilan rank memakai `GetStaffRank`)*
     - `Char_AdminPoint INT(11) UNSIGNED DEFAULT 0`
     - `Char_AdminToggle TINYINT(3) UNSIGNED DEFAULT 1`
     - `Char_AdminHide INT(11) DEFAULT 0`
     - `Char_Spy INT(11) UNSIGNED DEFAULT 0`
     - `Char_TheStars TINYINT(3) UNSIGNED DEFAULT 0` & `Char_TheStarsTime BIGINT(20) UNSIGNED DEFAULT 0`
     - Kolom moderasi pada `player_characters`: `Char_Jail`, `Char_JailTime`, `Char_JailReason`, `Char_JailBy`, `Char_Warn`, `Char_AskTime`.
     - **Kelemahan desain lama:** Karena hak admin menempel pada `player_characters` bukan `playerucp`, satu akun bisa memiliki karakter admin dan karakter non-admin secara inkonsisten, serta demosi/ban harus mengejar nama karakter.
  2. **Tabel moderasi & log lama:**
     - `player_bans`: **`ENGINE=MyISAM`**, `latin1`, tanpa FK, tanpa soft-revoke (`unban` menghapus baris), `ban_expire` & `ban_date` disimpan sebagai `BIGINT` Unix timestamp.
     - `warninglogs`: `InnoDB`, `latin1`, **tanpa PRIMARY KEY dan tanpa FK** (`pID`, `WarnType`, `WarnTime`, `WarnSender`, `WarnReason`).
     - `reports`: `InnoDB`, `latin1`, tanpa FK (`ID`, `Reporter`, `Reason`, `Date`, `Accepted`).
     - `adminlogs`: `InnoDB`, `latin1`, **tanpa PRIMARY KEY dan tanpa FK** (`Name`, `UCP`, `Rank`, `Activity`, `Time` bertipe `VARCHAR(320)`!).
     - `discordlog`: `InnoDB`, `latin1`, tanpa PK/FK (`Admin`, `Action`, `Tujuan`).

### 1.2 Cara Login / Aktivasi Admin

- **Tidak memakai sandi admin terpisah:** Hak admin langsung aktif berdasarkan flag database `player_characters.Char_Admin` yang dimuat ketika karakter dipilih (`SERVER/systems/systems_functions.inc`). File `gamemodes/password.txt` **tidak direferensikan** oleh satu pun file `.pwn`/`.inc` di dalam `gamemodes/`.
- **Aktivasi Mode Tugas (`/aduty`):** Memerlukan `Char_Admin >= 1` dan `Char_AdminName != "None"`. Sebagian besar command moderasi **tidak mewajibkan** status `pAdminDuty == true` — hanya perilaku pasif seperti `OnPlayerClickMap` teleport, tag chat OOC, dan bypass kendaraan kerja yang mengecek `pAdminDuty`.
- **Akses RCON (`IsPlayerAdmin`):** Hanya dipakai sebagai alternatif Lv 6 pada `/panel` (`cmds_admin.inc:707`).

### 1.3 Helper Pengecekan dan Fungsi Utilitas Lama

| Helper / Makro | Lokasi | Perilaku Aktual |
|---|---|---|
| `GetAdminLevel(p)` | `SERVER/utils/utils_defines.inc:27` | Mengembalikan `AccountData[p][pAdmin]`. |
| `CheckAdmin(p, lvl)` | `SERVER/utils/utils_defines.inc:28` | Mengembalikan `true` jika `AccountData[p][pAdmin] < lvl` (semantik terbalik — sering membingungkan pembaca kode). |
| `AdminLevel(p, lvl)` | `SERVER/utils/utils_defines.inc:29` | Mengembalikan `AccountData[p][pAdmin] == lvl`. |
| `GetAdminName(p)` | `SERVER/utils/utils_defines.inc:30` | Mengembalikan `AccountData[p][pAdminname]`. |
| `AdminName(level)` | `SERVER/systems/systems_native.inc:845` | Memetakan `0..6` (`6..10` -> `"Management"`). |
| `GetStaffRank(playerid)` | `SERVER/systems/systems_native.inc:873` | Mengembalikan nama rank berwarna + override `Ex Start` + **hardcode 3 nama UCP**. |
| `SendStaffMessage(color, fmt, ...)` | `SERVER/systems/systems_native.inc:898` | Mengirim pesan berawalan `"AdmCmd: "` ke semua pemain dengan `pTogAC == 1 && (pAdmin >= 1 \|\| pTheStars >= 1)`. |
| `SendAdminMessage(color, fmt, ...)` | `SERVER/systems/systems_native.inc:952` | Sama seperti `SendStaffMessage`, tanpa awalan `"AdmCmd: "`. |
| `AddAdminLog(name, ucp, rank, action)` | `SERVER/systems/systems_native.inc:1056` | `INSERT INTO adminlogs ... VALUE ('%s', '%s', '%s', '%s', CURRENT_TIMESTAMP())` — **rentan SQL Injection** karena memakai `%s`, bukan `%e`. |

### 1.4 Perilaku Khusus Admin Lama

1. **Duty Admin (`/aduty`, `cmds_admin.inc:1448-1492`):**
   - Menyetel `pAdminDuty = true`, memasang 3D Text Label `"Sedang Bertugas\n<AdminName>\n<StaffRank>"` (`offset Z +0.30`), mengubah nama SA-MP dengan `SetPlayerName(playerid, GetAdminName(playerid))`, warna radar/nama `X11_DARKRED`, dan godmode `SetPlayerHealth(playerid, 999999.0)`.
   - Timer per detik (`SERVER/timers/timer_ptask_update.inc:306-309`) menambah `aDutyTimer++`.
   - `OnPlayerText` (`Main.pwn:1802`) menimpa chat IC menjadi OOC jarak 15m `"Admin <AdminName>: (( ... ))"`.
   - `OnPlayerClickMap` (`Main.pwn:3509`) mengizinkan teleport langsung ke titik klik peta saat `pAdminDuty == 1` (termasuk membawa kendaraan bila mengemudi).
   - Membypass beberapa pembatasan gameplay (kendaraan kerja delivery/trashmaster, masker, animasi lompat).
2. **Nama Berwarna, Tag, dan Daftar Admin:**
   - `/admins` (`cmds_admin.inc:1322`) bisa dipanggil semua pemain (Lv 0) untuk melihat admin yang tidak berstatus `pAdminHide == 1`; admin Lv 6+ melihat kolom tambahan `Report Point` dan durasi `aDutyTimer`.
   - `/ahide` (Lv 3+) menyembunyikan dari `/admins`; `/stafflist` (Lv 6+) menampilkan semua staff beserta status `Hide`/`Show`.
3. **Spectate (`/spec` & `/spec off`, `cmds_admin.inc:2004-2075`):**
   - Memanggil `TogglePlayerSpectating(playerid, true)`, melacak jumlah penonton (`playerSpectated`), dan menampilkan TextDraw `SpectatorInfoTD`. Saat `/spec off`, posisi dipulihkan lewat `SetSpawnInfo` + `TogglePlayerSpectating(playerid, false)` — terdapat bug kecil: `TogglePlayerControllable(playerid, false)` terpanggil saat berhenti spectate (`cmds_admin.inc:2019`).
4. **Jail (`/jail`, `/ojail`, `/unjail`, `/ajail`):**
   - `/jail` (Lv 1+ / Ex Start) menyetel `pJail = true`, `pJailTime = minutes * 60`, `pJailReason`, `pJailBy`, **memotong uang tunai langsung lewat `TakeMoney(otherid, denda)`** (tanpa ledger), dan memasukkan catatan ke `warninglogs`.
   - Countdown dijalankan tiap detik oleh `SERVER/timers/timer_ptask_jail.inc:32` (`pJailTime--`).
5. **Freeze (`/freeze`, `/unfreeze`, `cmds_admin.inc:1894-1931`):**
   - Lv 2+, menyetel `pFreeze` dan `TogglePlayerControllable(userid, 0/1)`. **Tanpa cek hierarki dan tanpa pencatatan `AddAdminLog`.**
6. **Ban / Warn / Kick:**
   - `/kick` (Lv 1+ / Ex Start): cek `targetAdmin > actorAdmin` (masih mengizinkan kick sesama level `==`!), **tidak memanggil `AddAdminLog`**.
   - `/ban` (Lv 2+ temp 1–10 hari; Lv 3+ permanen `0` hari): cek `targetAdmin > actorAdmin` (mengizinkan ban sesama level `==`), menulis ke `player_bans` dan `warninglogs` **memakai `%s` (rentan SQLi)**, lalu `KickEx`.
   - `/warn` (Lv 2+): cek `targetAdmin > actorAdmin`, menambah `pWarn++`, menulis ke `warninglogs` **memakai `%s`**, tidak ada auto-ban di kode aktif. `/clearwarn` (Lv 6+, `pengurus.inc:143`) memakai **`mysql_query` sinkron (blocking)**!
7. **Mute (`/mute`, `/unmute`, `SERVER/chat/chat_functions.inc:63-91`):**
   - Lv 2+, hanya menyetel flag boolean in-memory `pMuted = true/false` **tanpa durasi, tanpa simpan DB (hilang saat relog), tanpa cek hierarki, dan tanpa log DB**.
8. **Report & Ask (`SERVER/reports/systems_reports.inc`, `systems_ask.inc`):**
   - Pemain mengirim `/report [pesan]` atau `/ask [pesan]` (maks 1 aktif per pemain + cooldown).
   - Antrean disimpan di memori (`ReportData`, `AskData`, tidak persisten ke tabel `reports` saat runtime penuh). Staff Lv 1+ / Ex Start membuka daftar via `/reports`/`/asks` dan menjawab via `/ar`/`/ans`, yang menambah poin report staff.
9. **NoClip (`commands/NoClip.inc`):**
   - `/noclip` (Lv 5+) menggunakan `EditAttachedObject`/kamera bebas (`FlyMode`). Di file yang sama terdapat `/cameraposn` **tanpa pengecekan admin**.

### 1.5 Temuan Keamanan & Pindai Rahasia (Lokasi dan Jenis Saja — Tanpa Nilai)

**Temuan Keamanan Kode Admin Lama (Wajib Diperbaiki pada Penulisan Ulang):**
1. **Command admin tanpa pemeriksaan hak:** `/torture` (`cmds_admin.inc:596`), `/camerapos` (`cmds_admin.inc:29`), `/camerapos2` (`cmds_admin.inc:3`), dan `/cameraposn` (`commands/NoClip.inc`) tidak memiliki pengecekan level admin sama sekali.
2. **Hierarki tidak ketat & tidak merata:** Hanya `/kick`, `/ban`, dan `/warn` yang mengecek `targetAdmin > actorAdmin` (bukan `>=`, sehingga level setara masih bisa saling menindak); `/setadmin`, `/jail`, `/freeze`, `/mute`, `/setmoney`, `/givemoney` tidak memiliki cek hierarki.
3. **SQL Injection (`%s` di `mysql_format`):** Ditemukan di `AddAdminLog`, `/ban`, `/warn`, `/setadminname`, `/resetweapoff`, `/oban`, `/ojail`, `/oresetharta`, `/deletechar`, dll.
4. **Query sinkron (`mysql_query`):** Ditemukan pada `/clearwarn` (`pengurus.inc:143`) dan beberapa perintah lama lainnya — dapat membekukan *main thread* server.
5. **Kebocoran sandi RCON/Lock:** Dialog `/panel` (`cmds_admin.inc:764`) menyiarkan password penguncian server secara *plaintext* ke `SendStaffMessage`.
6. **Hardcode nama UCP di `GetStaffRank`:** Tiga akun UCP di-hardcode di kode sumber untuk label rank khusus.

**Hasil Pindai Rahasia Folder Lama (Hanya Lokasi & Jenis — Zero Nilai Rahasia):**

| Lokasi (`GM-HOPE-3.0`) | Jenis Rahasia / Kredensial | Tindakan |
|---|---|---|
| `gamemodes/Main.pwn:1451` | Kredensial / Password MySQL | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `gamemodes/password.txt` | File Password *(tidak dibaca isinya)* | Jangan disalin; tidak dipakai kode; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `gamemodes/SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:46` | Kredensial / Password MySQL | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `gamemodes/SERVER/utils/utils_defines.inc:10` & `:17` | Kredensial / Password MySQL | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `plugins/server.cfg:8` | Password RCON | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `plugins/server.cfg:23` | Token Bot / Webhook Discord | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `server.cfg:8` | Password RCON | Jangan disalin; **WAJIB dirotasi** *(belum dikonfirmasi)* |
| `gamemodes/commands/DISCORD.inc` (12 baris `DCC_FindChannelById` / `DCC_FindGuildById`) | ID Channel / Guild Discord lama | Jangan disalin; ganti dengan konfigurasi baru bila modul Discord dibuat |

---

## 2. Daftar Lengkap Command Admin Lama (`GM-HOPE-3.0`)

Total teraudit: **309 command admin aktif** (termasuk 4 bug command tanpa cek level di file admin dan 2 `DCMD:` Discord) serta **37 command admin pada file tidak aktif** (tidak di-include `Main.pwn`). Daftar berikut sinkron 1-ke-1 dengan [`docs/COMMANDS.md`](../COMMANDS.md).

| Status Usulan (Command Admin Aktif) | Jumlah |
|---|---:|
| Port apa adanya | 8 |
| Port dengan perubahan | 92 |
| Ditunda (bergantung modul lain) | 162 |
| Dibuang (fitur lama / berbahaya) | 47 |
| **Total Admin Aktif** | **309** |

#### 2.1 Admin Inti & Moderasi (151 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/a` | Admin Lv 1+ (+Ex Start) | `[pesan]` | Chat internal khusus sesama staff/admin online | Modul admin inti | Port apa adanya (tampilkan nama rank dari `admin_ranks`) |
| `/aduty` | Admin Lv 1+ | `(tanpa argumen)` | Toggle mode tugas admin (label, warna, godmode) | Modul admin inti | Port dengan perubahan (tanpa ubah `SetPlayerName` permanen, label/warna aman, wajib log) |
| `/adveh` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Menghancurkan semua kendaraan sementara admin | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/ainv` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Menginspeksi isi inventory pemain target | Modul Inventory (`port-inventory`) | Ditunda (menunggu inventory terverifikasi; direncanakan integrasi di Admin Panel) |
| `/ajail` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar pemain yang sedang di admin jail | Tabel `characters` / memori | Port dengan perubahan (tampil juga via filter `Jailed` di `/tx` Tab Players) |
| `/aka` | Admin Lv 1+ | `<ID/Name>` | Melihat akun/karakter lain milik IP/user yang sama | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (korelasi sinyal IP/serial -> khusus akun `users.role=5` + re-check DB + wajib log `view_identifiers`; hanya sinyal tambahan ban evasion) |
| `/akaip` | Admin Lv 1+ | `<IP>` | Mencari akun berdasarkan alamat IP | Tabel `users`, `bans` (tabel legacy: `player_characters`) | Port dengan perubahan (pencarian sinyal IP -> khusus akun `users.role=5` + re-check DB + wajib log `view_identifiers`) |
| `/ans` | Admin Lv 1+ (+Ex Start) | `[#Ask ID] [Jawaban]` | Menjawab pertanyaan pemain dari antrean `/ask` | Tabel `admin_reports` (003c) | Port dengan perubahan (catat jawaban di `admin_reports`) |
| `/ar` | Admin Lv 1+ (+Ex Start) | `[#Report ID] [Jawaban]` | Menerima & menjawab laporan pemain | Tabel `admin_reports` (003c) | Port dengan perubahan (tabel `admin_reports`, catat admin penangan & resolusi) |
| `/arevive` | Admin Lv 1+ (+Ex Start) | `[name/playerid] (/arevive me - diri sendiri)` | Memulihkan pemain yang pingsan/mati & kebutuhan dasar | Modul `needs_system` + `hud_system` | Port dengan perubahan (nama `/revive`, sinkron HUD + log; tombol Heal di `/tx` Ir. 2) |
| `/asks` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean pertanyaan pemain (`/ask`) | Tabel `admin_reports` (003c) | Port dengan perubahan (gabung antrean `admin_reports` kind=`ask`) |
| `/astats` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Melihat statistik lengkap pemain online | Modul player + ekonomi | Port dengan perubahan (tanpa IP/serial; tersedia di `/tx` Tab Players -> Info) |
| `/aweap` | Admin Lv 1+ | `[name/playerid]` | Melihat daftar senjata yang dibawa pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/checkdiscorducp` *(alias: /cdu)* | Admin Lv 1+ (+Ex Start) | `[discord id]` | Mencari akun UCP berdasarkan Discord ID | Kolom `users.discord_id` (tabel legacy: `playerucp`) | Ditunda (integrasi Discord bot belum dibuat) |
| `/checkmask` | Admin Lv 1+ | `[mask number]` | Mencari pemilik nomor masker pemain | Sistem masker (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul masker/identitas belum dibuat) |
| `/checknetwork` | Admin Lv 1+ | `(tanpa argumen)` | Melihat statistik jaringan server | Core open.mp | Port dengan perubahan (metrik tickrate, uptime, DB, dan `/txstats` di Tab Dashboard `/tx`) |
| `/checkucp` | Admin Lv 1+ (+Ex Start) | `[ucp name]` | Melihat daftar karakter milik satu akun UCP | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (adaptasi ke `users` + `characters`, 0 `%s`) |
| `/dveh` | Admin Lv 1+ (+Ex Start) | `[pVehID]` | Menghancurkan kendaraan sementara admin berdasarkan VID | Modul Kendaraan | Port dengan perubahan (tahap awal khusus kendaraan yang sedang dikendarai; hapus kendaraan permanen menunggu modul kendaraan) |
| `/entercar` | Admin Lv 1+ | `[vehicle id]` | Memasukkan admin ke dalam kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/fixes` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memperbaiki kamera/virtual world/bug visual diri sendiri | Core SA-MP | Port dengan perubahan (reset kamera/animasi/VW aman, tidak merusak `pAdminSpectating`) |
| `/gethere` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Menarik pemain target ke lokasi admin | Modul admin inti | Port dengan perubahan (cek hierarki ketat & cegah tarik pemain jailed; tombol Bring di `/tx` Ir. 2) |
| `/getip` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Melihat alamat IP pemain online | Modul admin inti | Port dengan perubahan (hanya akun `users.role=5` + re-check DB async, WAJIB log `view_identifiers` ke `audit_logs`, privasi ketat) |
| `/goto` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Teleport admin ke lokasi pemain target | Modul admin inti | Port apa adanya (+integrasi tombol Go To di `/tx` Tab Players Ir. 2) |
| `/gotols` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke pusat Los Santos | Modul admin inti | Port apa adanya (+simpan posisi `Teleport Back`) |
| `/gotosf` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke San Fierro | Modul admin inti | Port apa adanya (+simpan posisi `Teleport Back`) |
| `/jail` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [minutes] [denda [0 jika tanpa denda]] [alasan]` | Memasukkan pemain ke admin jail dengan durasi & alasan | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (hapus denda `TakeMoney`, wajib durasi + alasan >=10 kar, `jail_expires_at DATETIME` waktu DB, hierarki ketat) |
| `/jetpack` | Admin Lv 1+ (+Ex Start) | `[otherid]` | Memberikan jetpack ke admin/pemain | Core SA-MP | Dibuang (berbenturan dengan anti-cheat standar & diganti `/noclip`) |
| `/joblist` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar ID pekerjaan | Modul Job | Ditunda (modul job belum dibuat) |
| `/kick` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [reason]` | Mengeluarkan pemain online dari server dengan alasan | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat `>` & alasan wajib min 10 karakter) |
| `/listafk` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain yang sedang AFK | Sistem deteksi AFK | Port dengan perubahan (badge & filter status pada Tab Players `/tx`) |
| `/makefire` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memunculkan objek api untuk event/damkar | Efek map lama | Dibuang (rawan penyalahgunaan / lag klien) |
| `/masked` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar pemain yang sedang memakai masker | Sistem masker (belum ada) | Ditunda (modul masker/identitas belum dibuat) |
| `/near` | Admin Lv 1+ | `(tanpa argumen)` | Melihat ID entitas dinamis terdekat (ATM/Shop/Storage) | Modul dunia dinamis | Port dengan perubahan (adaptasi ke ATM/Shop/Storage server baru) |
| `/onlinelist` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain online | Admin Panel CEF | Port dengan perubahan (Tab Players `/tx` dengan Search, Sort ID/Nama/Jarak/Playtime & filter) |
| `/ostats` | Admin Lv 1+ (+Ex Start) | `[player name]` | Melihat data karakter pemain offline | Tabel `characters`, `users` (tabel legacy: `player_characters`) | Port dengan perubahan (query async 0 `%s`, tanpa IP/serial kecuali Lv 5) |
| `/reports` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean laporan pemain (`/report`) | Tabel `admin_reports` (003c) | Port dengan perubahan (tabel `admin_reports` persisten + trigger tolak DELETE + tab Tiket) |
| `/sendto` *(alias: /st)* | Admin Lv 1+ (+Ex Start) | `[name/playerid] (ls, lv, sf, asuransi, carnaval, bandara, rs, balkot)` | Memindahkan pemain ke lokasi preset kota | Modul admin inti | Port dengan perubahan (preset lokasi Kota Impian, cek hierarki) |
| `/setint` | Admin Lv 1+ | `[name/playerid] [Int ID]` | Mengubah interior ID pemain target | Modul admin inti | Port dengan perubahan (cek hierarki & log) |
| `/setvw` | Admin Lv 1+ | `[name/playerid] [VWID]` | Mengubah virtual world ID pemain target | Modul admin inti | Port dengan perubahan (cek hierarki & log) |
| `/slap` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Mengangkat posisi pemain sedikit ke atas (unstuck/peringatan) | Modul admin inti | Port dengan perubahan (cek hierarki & log `audit_logs`) |
| `/sound` | Admin Lv 1+ | `[sound id]` | Memainkan efek suara SA-MP untuk pengujian | Core SA-MP | Dibuang (utilitas dev lama; tidak diperlukan di produksi) |
| `/spec` | Admin Lv 1+ (+Ex Start) | `[playerid/Name] / '/spec off' untuk berhenti spectating!` | Memantau pemain secara tersembunyi (spectate / spec off) | Modul admin + HUD spectate | Port dengan perubahan (flag `pAdminSpectating` terisolasi dari charselect, pulihkan Pos/Int/VW, tangani target DC/switchchar) |
| `/tpm` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport ke penanda waypoint peta | Modul admin inti | Port dengan perubahan (memakai `OnPlayerClickMap`, wajib mode aktif/on-duty, simpan posisi `Teleport Back`) |
| `/unjail` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Membebaskan pemain dari admin jail | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (reset `jail_expires_at = NULL`, spawn aman & log) |
| `/veh` | Admin Lv 1+ (+Ex Start) | `[model ID/name] [pVehcolor 1] [pVehcolor 2]` | Memunculkan kendaraan sementara admin | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vehname` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar nama kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vmodels` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar model kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/warning` | Admin Lv 1+ | `[name/playerid] [alasan]` | Mengirim peringatan teks cepat tanpa menambah poin warn | Modul chat | Port dengan perubahan (digabung ke `/dm` untuk teguran halus atau `/warn` untuk peringatan tercatat) |
| `/ahelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan daftar bantuan command admin per level | Modul admin inti | Port dengan perubahan (daftar dari matriks terpusat `admin_config.inc`, turun dari Lv 2 lama ke Lv 1+) |
| `/ann` | Admin Lv 2+ | `<msg>` | Mengirim pengumuman global ke seluruh pemain | Modul chat / HUD CEF + `audit_logs` | Port dengan perubahan (sanitasi teks, rate limit 10d, konfirmasi 2 tahap, Tab Main -> Send Announcement) |
| `/areviveall` | Admin Lv 2+ | `(tanpa argumen)` | Memulihkan seluruh pemain online yang knockdown | Modul `needs_system` | Port dengan perubahan (aksi destruktif massal: alasan wajib >=10 kar, konfirmasi 2 tahap, cooldown 60d, log `audit_logs`) |
| `/aunarrest` | Admin Lv 2+ | `[name/playerid]` | Membebaskan pemain dari arrest polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/avehall` | Admin Lv 2+ | `[seconds]` | Merespawn kendaraan tak terpakai dengan hitung mundur | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/awarn` | Admin Lv 2+ | `[name/playerid]` | Melihat riwayat peringatan pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (membaca `player_warns`; tampil juga di `/tx` sub-tab History) |
| `/ban` | Admin Lv 2+ (fitur penuh Lv 3+) | `[name/playerid] [hari] [reason]` | Memblokir akun/IP pemain (temp/permanen) & kick | Tabel `bans`, `audit_logs` (tabel legacy: `player_bans, warninglogs`) | Port dengan perubahan (hapus `%s`, hierarki ketat, alasan min 10 kar, Lv 2 maks 24 jam, Lv 3 maks 14 hari, Lv 4+ permanen + re-check DB, konfirmasi 2 langkah >24 jam) |
| `/banip` | Admin Lv 2+ | `<IP Address>` | Memblokir alamat IP secara langsung | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (simpan di tabel `bans` bukan `SendRconCommand`, alasan >=10 kar, hanya sinyal pendukung ban evasion) |
| `/cd` | Admin Lv 2+ | `(tanpa argumen)` | Menjalankan hitung mundur global 3-2-1 | Modul event | Ditunda (modul event belum dibuat) |
| `/dynhelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan bantuan command objek/properti dinamis | Modul dunia dinamis | Ditunda (digabung ke `/ahelp` / dokumentasi seiring modul dinamis hadir) |
| `/freeze` | Admin Lv 2+ | `[playerid/Name]` | Membekukan pergerakan pemain target | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat, log `audit_logs`, tombol Freeze di `/tx` Tab Players) |
| `/makequiz` | Admin Lv 2+ | `[option] / question, answer, prize, end` | Membuat kuis interaktif berhadiah di chat | Modul event + ekonomi | Ditunda (modul event belum dibuat; hadiah wajib via API ekonomi) |
| `/mute` | Admin Lv 2+ | `[playerid] [reason]` | Membungkam chat pemain dengan durasi & alasan | Kolom `characters.mute_until` (003c) | Port dengan perubahan (wajib durasi + alasan >=10 kar, `mute_expires_at DATETIME` waktu DB, persisten lintas relog; Lv 1 maks 60m) |
| `/ojail` | Admin Lv 2+ | `[name] [minutes] [reason]` | Memasukkan pemain offline ke admin jail | Tabel `characters` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki DB, `jail_expires_at DATETIME`, alasan >=10 kar, 0 `%s`) |
| `/owarn` | Admin Lv 2+ | `[name player] [reason]` | Memberikan peringatan ke pemain offline | Tabel `player_warns` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki `users.role` DB, alasan >=10 kar, 0 `%s`) |
| `/respawnjobvehicle` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan kerja/job | Modul Kendaraan & Job | Ditunda (modul kendaraan & job belum dibuat) |
| `/respawnrad` | Admin Lv 2+ | `[radius] / respawn vehicle nearest` | Merespawn kendaraan dalam radius tertentu | Modul Kendaraan | Port dengan perubahan (HANYA kendaraan kosong dalam radius <=100m, alasan >=10 kar, konfirmasi 2 tahap, cooldown 30d, log) |
| `/respawnsidejob` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan sidejob | Modul Kendaraan & Job | Ditunda (modul kendaraan & sidejob belum dibuat) |
| `/sendtoplayer` *(alias: /stp)* | Admin Lv 2+ | `[playerid/Name] to [playerid/name]` | Memindahkan pemain A ke lokasi pemain B | Modul admin inti | Port dengan perubahan (cek hierarki ketat & log) |
| `/setbone` | Admin Lv 2+ | `[name/playerid] [value]` | Mengatur kondisi tulang karakter (sistem cedera bagian tubuh) | Kolom `Char_Head`..`Foot` | Ditunda (sistem cedera anatomi belum dibuat) |
| `/setjob` | Admin Lv 2+ | `[name/playerid] [job id] / /joblist untuk melihat id job` | Mengatur pekerjaan pemain | Modul Job (`characters.job_id`) | Ditunda (modul job belum dibuat) |
| `/togooc` | Admin Lv 2+ | `(tanpa argumen)` | Membuka/menutup akses chat OOC global `/o` | Modul `rp_chat.inc` | Port apa adanya (log `audit_logs`) |
| `/unban` | Admin Lv 2+ | `[ban name]` | Mencabut ban akun/username/ID ban aktif | Tabel `bans` (003c), `audit_logs` (tabel legacy: `player_bans`) | Port dengan perubahan (`UPDATE bans SET active=0, revoked_at=NOW(), revoked_by_user_id=..., revoke_reason=...`; alasan >=10 kar; trigger tolak DELETE) |
| `/unbanip` | Admin Lv 2+ | `<IP Address>` | Mencabut blokir berdasarkan alamat IP | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (`UPDATE` soft-revoke pada `bans` + alasan >=10 kar) |
| `/unfreeze` | Admin Lv 2+ | `[playerid/PartOfName]` | Melepas status beku pemain target | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat & log `audit_logs`) |
| `/unmute` | Admin Lv 2+ | `[playerid]` | Melepas status mute pemain | Kolom `characters.mute_until` (003c) | Port dengan perubahan (reset `mute_expires_at = NULL` di DB & log) |
| `/unwarn` | Admin Lv 2+ | `[name/playerid]` | Mencabut/menonaktifkan 1 peringatan aktif pemain | Tabel `player_warns` (003c), `audit_logs` | Port dengan perubahan (`UPDATE player_warns SET active=0, revoked_at=NOW(), revoked_by_user_id=..., revoke_reason=...`; alasan >=10 kar) |
| `/warn` | Admin Lv 2+ | `[name/playerid] [reason]` | Memberikan peringatan tercatat ke pemain online | Tabel `player_warns` (003c), `audit_logs` (tabel legacy: `warninglogs`) | Port dengan perubahan (alasan wajib >=10 kar, hierarki ketat, Ir. 2 ke layar target+`audit_logs`, Ir. 3 persisten di `player_warns`) |
| `/acuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Memborgol pemain secara paksa oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat; gunakan `/freeze`) |
| `/afactduty` | Admin Lv 3+ | `(tanpa argumen)` | Toggle status duty faksi oleh admin | Modul Faksi | Ditunda (modul faksi belum dibuat) |
| `/afix` | Admin Lv 3+ | `[vehicle id]` | Memperbaiki kondisi kendaraan berdasarkan VID | Modul Kendaraan | Port dengan perubahan (tahap awal khusus kendaraan yang sedang dikendarai admin; full VID menunggu modul kendaraan) |
| `/ahealth` | Admin Lv 3+ | `[name/playerid]` | Melihat status kesehatan/bagian tubuh pemain | Modul medis/cedera | Ditunda (modul medis/cedera belum dibuat) |
| `/ahide` | Admin Lv 3+ | `(tanpa argumen)` | Menyembunyikan diri dari daftar `/admins` publik | Kolom `users`/memori admin | Port dengan perubahan (persisten di `users.admin_hidden`; tidak sembunyi dari level >= sendiri) |
| `/annp` | Admin Lv 3+ | `[name/playerid] [message]` | Mengirim notifikasi layar khusus ke 1 pemain | HUD CEF | Port dengan perubahan (notifikasi banner 1 pemain, sanitasi teks & log) |
| `/auncuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Melepas borgol pemain oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/blockucp` | Admin Lv 3+ | `[ucp name] [waktu [hari]] [reason]` | Memblokir akun UCP langsung di `player_bans` | Tabel `bans` (tabel legacy: `player_bans`) | Port dengan perubahan (digabung ke `/ban` & `/oban` berbasis `users.id`) |
| `/changegender` | Admin Lv 3+ | `[playerid/Name] [gender] / 1.Laki-Laki, 2.Perempuan` | Mengubah jenis kelamin karakter | Tabel `characters.gender` (tabel legacy: `player_characters`) | Port dengan perubahan (update `characters.gender` & log) |
| `/clearask` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean pertanyaan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (`UPDATE` soft-dismiss `status='dismissed'` + log) |
| `/clearreports` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean laporan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (`UPDATE` soft-dismiss `status='dismissed'` + log) |
| `/explode` | Admin Lv 3+ | `[name/playerid] (/explode me - meledakkan diri sendiri)` | Meledakkan pemain di tempat | Tidak ada (troll command) | Dibuang (berbahaya, merusak RP sekitar & fitur troll) |
| `/fightstyle` | Admin Lv 3+ | `(tanpa argumen)` | Mengubah gaya bertarung pemain | Core SA-MP | Dibuang (fitur kosmetik tidak esensial untuk admin) |
| `/givemoneyall` | Admin Lv 3+ | `[value]` | Memberikan uang ke semua pemain online | API Ekonomi | Dibuang (berisiko merusak ekonomi & tidak atomik untuk massal; gunakan event/payday terkontrol) |
| `/goodmood` | Admin Lv 3+ | `(tanpa argumen)` | Toggle mode suasana hati admin tanpa batas | Status karakter lama | Dibuang (duplikat `/revive` & `/aduty`) |
| `/gotoasur` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi asuransi kendaraan | Modul Kendaraan/Asuransi | Ditunda (modul asuransi kendaraan belum dibuat) |
| `/gotocarnaval` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi karnaval/event | Modul Event | Dibuang (lokasi khusus map lama) |
| `/makewarga` | Admin Lv 3+ | `[playerid/Name]` | Menyetujui status warga / whitelist karakter | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (server baru memakai alur auth + buat karakter CEF) |
| `/makewargaoff` | Admin Lv 3+ | `[player name]` | Menyetujui status warga offline | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (alur pendaftaran lama) |
| `/oban` | Admin Lv 3+ | `[player name] [durasi (0 untuk permanent)] [reason]` | Memblokir akun pemain yang sedang offline | Tabel `users`, `bans` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki `users.role` DB, `DATETIME` DB, alasan >=10 kar, konfirmasi 2 langkah >24 jam, re-check DB Lv 4+, 0 `%s`) |
| `/peject` | Admin Lv 3+ | `<ID>` | Mengeluarkan paksa pemain dari kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/reloadweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Memuat ulang data senjata pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/resetweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Menghapus semua senjata pemain online | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/respawnallveh` | Admin Lv 3+ | `(tanpa argumen)` | Merespawn seluruh kendaraan pemain/dunia | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/restart` | Admin Lv 3+ | `[seconds]` | Memicu `SendRconCommand("gmx")` dari in-game | RCON `gmx` | Dibuang (`gmx` tidak aman untuk state plugin CEF/MySQL; lakukan restart proses via host) |
| `/setam` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur nilai armour pemain target | Modul admin + `hud_system` | Port dengan perubahan (nama `/setarmour`, sinkron HUD & log) |
| `/setboneall` | Admin Lv 3+ | `[value]` | Mengatur kondisi tulang seluruh pemain | Kolom `Char_Head`..`Foot` | Dibuang (aksi massal & modul medis belum ada) |
| `/sethbe` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur lapar/haus/energi pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada di M1) |
| `/sethbeall` | Admin Lv 3+ | `[value]` | Mengatur lapar/haus seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/sethp` | Admin Lv 3+ | `[name/playerid] [health]` | Mengatur nilai HP pemain target | Modul admin + `hud_system` + `audit_logs` | Port dengan perubahan (sudah ada di Lv 2+; tambah cek hierarki ketat) |
| `/sethpall` | Admin Lv 3+ | `[health]` | Mengatur HP seluruh pemain online | Modul player + `hud_system` | Port dengan perubahan (digabung ke `/healall` di Tab Main `/tx`) |
| `/setstress` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur tingkat stres pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada di M1) |
| `/setstressall` | Admin Lv 3+ | `[value]` | Mengatur stres seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/takemoney` | Admin Lv 3+ | `[name/playerid] [value]` | Mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash` negatif) | Port dengan perubahan (digabung ke `/givemoney` delta negatif Lv 5 via `Econ_AdminGiveCash`) |
| `/togspy` | Admin Lv 3+ | `(tanpa argumen)` | Mengaktifkan mode intip chat lokal/PM pemain | Modul chat | Dibuang (berisiko melanggar privasi chat; investigasi cukup via log moderasi teraudit) |
| `/vsethealth` | Admin Lv 3+ | `[vehicle id] [health]` | Mengatur HP kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/arelease` | Admin Lv 4+ | `<ID/Name>` | Membebaskan pemain dari penahanan/jail polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/clearallchat` *(alias: /cac, /cca)* | Admin Lv 4+ | `(tanpa argumen)` | Membersihkan layar chat semua pemain online | Modul chat | Port dengan perubahan (notif pembersih & log `audit_logs`) |
| `/giveweap` | Admin Lv 4+ | `[playerid/PartOfName] [weaponid] [ammo]` | Memberikan senjata ke pemain target | Sistem senjata (belum ada) | Ditunda (modul senjata & anti-cheat senjata belum dibuat) |
| `/gotoco` | Admin Lv 4+ | `[x coordinate] [y coordinate] [z coordinate] [interior]` | Teleport admin ke koordinat X Y Z [Int] [VW] | Modul admin inti | Port apa adanya (+Tab Main -> Teleport to Coords & `Teleport Back`) |
| `/resetdelay` | Admin Lv 4+ | `[name/playerid] [type] / mower, delivery, sweeper, forklift` | Mereset cooldown kerja sampingan pemain | Modul sidejob (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul sidejob belum dibuat) |
| `/setlevel` | Admin Lv 4+ | `[playerid id/name] <jumlah>` | Mengatur level karakter pemain | Tabel `characters` | Port dengan perubahan (validasi rentang level & log `audit_logs`) |
| `/setskin` | Admin Lv 4+ | `[name/playerid] [skin]` | Mengubah skin model karakter pemain | Tabel `characters` | Port dengan perubahan (validasi ID skin 0–311, simpan DB, log) |
| `/settime` | Admin Lv 4+ | `[time]` | Mengubah jam dunia server | Core server | Port dengan perubahan (validasi 0–23 & log `audit_logs`) |
| `/setweather` | Admin Lv 4+ | `[weather id]` | Mengubah cuaca dunia server | Core server | Port dengan perubahan (validasi ID cuaca & log `audit_logs`) |
| `/noclip` | Admin Lv 5+ | `(tanpa argumen)` | Mode kamera terbang bebas untuk inspeksi map/RP | Modul admin inti | Port dengan perubahan (mode kamera terbang kustom terpisah di irisan akhir, wajib on-duty, log) |
| `/oreco` | Admin Lv 5+ | `[player name] [reason]` | Reset ekonomi pemain offline secara langsung | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger) |
| `/playsong` | Admin Lv 5+ | `<link>` | Memutar audio stream URL ke seluruh pemain | Audio stream eksternal | Dibuang (berisiko URL tidak aman/hak cipta/kebocoran IP klien ke host pihak ketiga) |
| `/reco` | Admin Lv 5+ | `[playerid/Name] / NOTE: Hati hati ini mereset economy menjadi $0` | Reset ekonomi pemain online secara langsung | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger) |
| `/resetinv` | Admin Lv 5+ | `[name/playerid]` | Mereset seluruh isi inventory pemain (online/offline) | Modul Inventory (`port-inventory`) (tabel legacy: `player_characters`) | Port dengan perubahan (digabung ke `/clearinv`; menunggu inventory terverifikasi) |
| `/setbankmoney` *(alias: /setbmoney)* | Admin Lv 5+ | `[name/playerid] [value]` | Menetapkan saldo rekening bank pemain | API Ekonomi (perlu endpoint baru jika diperlukan) (tabel legacy: `player_characters`) | Port dengan perubahan (wajib akun `users.role=5` + re-check DB async, alasan >=10 kar, konfirmasi 2 langkah, hanya lewat API ekonomi bank atomik + ledger) |
| `/atoggle` | Admin Lv 6+ | `(tanpa argumen)` | Toggle notifikasi chat/alert admin | Modul admin inti | Port dengan perubahan (toggle notifikasi staff di panel `/tx`) |
| `/customnumber` | Admin Lv 6+ | `[playerid] [number]` | Mengubah nomor telepon karakter secara manual | Modul HP (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul telepon/HP belum dibuat) |
| `/customplate` | Admin Lv 6+ | `[VID] [Custom Plate]` | Mengatur plat nomor kustom kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/customrek` | Admin Lv 6+ | `[name/playerid] [new rekening]` | Mengubah nomor rekening bank karakter secara manual | Kolom `characters.bank_account` (tabel legacy: `player_characters`) | Dibuang (nomor rekening otomatis unik `10000000+id` di modul Ekonomi) |
| `/givemoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menambah/mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash`) | Port dengan perubahan (wajib akun `users.role=5` + re-check DB async, tidak cukup RCON polos; batas delta/aksi, alasan >=10 kar, konfirmasi 2 langkah, WAJIB via `Econ_AdminGiveCash`) |
| `/giveredmoney` *(alias: /grm)* | Admin Lv 6+ | `[name/playerid] [ammount]` | Memberikan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/kickall` | Admin Lv 6+ | `(tanpa argumen)` | Mengeluarkan seluruh pemain online sekaligus | Modul kick | Dibuang (rawan abuse; maintenance cukup lewat `/schedulemt` + restart terkelola) |
| `/osetstars` | Admin Lv 6+ | `[player name]` | Memberikan status `Ex Start` offline | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/panel` | Admin Lv 6+ (atau RCON) | `(tanpa argumen)` | Membuka panel kontrol server (legacy dialog RCON) | Admin Panel CEF (`adminpanel`) | Port dengan perubahan (ganti total dialog RCON lama -> Admin Panel CEF `/tx` ala txAdmin; buang `SendRconCommand` password lock) |
| `/removeexstart` | Admin Lv 6+ | `[name/playerid]` | Mencabut status `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setadmin` *(alias: /setalevel)* | Admin Lv 6+ | `[name/playerid] [level]` | Mengatur level admin pemain online | Tabel `users.role`, `audit_logs` (tabel legacy: `player_characters`) | Port dengan perubahan (nama `/makeadmin`, wajib akun `users.role=5` + re-check DB async, tidak cukup RCON polos; hierarki ketat, alasan >=10 kar, auto-close `/tx`) |
| `/setadminname` *(alias: /setaname)* | Admin Lv 6+ | `[name/playerid] [admin name]` | Mengatur nama alias/samaran admin | Tabel `users` (opsional) (tabel legacy: `player_characters`) | Dibuang (server baru memakai nama akun/display konsisten dari `users` + rank `admin_ranks`) |
| `/setexstart` *(alias: /setstars)* | Admin Lv 6+ | `[name/playerid]` | Memberikan status khusus legacy `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setmoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menetapkan jumlah uang tunai pemain | API Ekonomi (`Econ_AdminSetCash`) (tabel legacy: `player_characters`) | Port dengan perubahan (wajib akun `users.role=5` + re-check DB async, tidak cukup RCON polos; batas nominal/aksi, alasan >=10 kar, konfirmasi 2 langkah, WAJIB via `Econ_AdminSetCash`) |
| `/setvip` | Admin Lv 6+ | `[playerid/Name] [level 0 - 3] [time (hari) 0 untuk permanent]` | Menetapkan tier & durasi VIP pemain | Sistem VIP (belum ada) | Ditunda (modul VIP/donasi belum dibuat) |
| `/stafflist` | Admin Lv 6+ | `(tanpa argumen)` | Menampilkan daftar staff lengkap termasuk status hide | Modul admin inti | Port dengan perubahan (lihat seluruh staff termasuk `admin_hidden`) |
| `/giveweapall` | Admin Lv 7+ | `[dimulai dari level] [weaponid] [ammo]` | Memberikan senjata ke seluruh pemain online | Sistem senjata | Dibuang (sangat berbahaya & merusak keseimbangan RP) |
| `/kickallplayer` | Admin Lv 7+ | `(tanpa argumen)` | Duplikat `/kickall` khusus Lv 7 | Modul kick | Dibuang (duplikat destruktif massal) |
| `/camerapos` | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | Mencetak posisi kamera ke log konsol (TANPA CEK ADMIN) | Debug dev lama | Dibuang (debug dev tanpa proteksi; bukan fitur produksi) |
| `/camerapos2` | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | Mencetak vektor kamera ke log konsol (TANPA CEK ADMIN) | Debug dev lama | Dibuang (debug dev tanpa proteksi; bukan fitur produksi) |
| `/cameraposn` | TANPA CEK (Bug Legacy!) | `(tanpa argumen)` | Mencetak posisi kamera saat noclip (TANPA CEK ADMIN) | Debug dev lama | Dibuang (debug dev tanpa proteksi) |
| `/exduty` | Ex Start (pTheStars) | `(tanpa argumen)` | Duty khusus peran `Ex Start` | Kolom `Char_TheStars` | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/exmenu` | Ex Start (pTheStars) | `(tanpa argumen)` | Menu bantuan khusus `Ex Start` | Kolom `Char_TheStars` | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/torture` | TANPA CEK (Bug Legacy!) | `[name/playerid]` | Menyiksa/merusak karakter target (TANPA CEK ADMIN di legacy!) | Tidak ada (troll command) | Dibuang (berbahaya, celah keamanan tanpa cek level, fitur troll) |

#### 2.2 Admin Pengurus & Management (20 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/vote` | Admin Lv 3+ | `(create, end)` | Membuat/mengakhiri pemungutan suara global | Modul event/polling | Ditunda (modul event/polling belum dibuat) |
| `/schedulemt` *(alias: /smt)* | Admin Lv 4+ | `[option] (jam, menit)` | Menjadwalkan countdown maintenance server | Core server | Port dengan perubahan (countdown terkelola & notif CEF, alasan >=10 kar, konfirmasi 2 tahap, tanpa `gmx`) |
| `/gmessage` *(alias: /serverann)* | Admin Lv 5+ | `[pesan]` | Mengirim pesan pengumuman banner global server | HUD CEF + `audit_logs` | Port dengan perubahan (digabung ke Send Announcement `/ann` + `/tx`) |
| `/playnearsong` | Admin Lv 5+ | `<link>` | Memutar audio stream URL ke pemain sekitar | Audio stream eksternal | Dibuang (risiko privasi IP klien & URL eksternal) |
| `/setfaction` *(alias: /setfact)* | Admin Lv 5+ | `[name/playerid], [faction id] [pangkat]` | Mengatur faksi dan pangkat pemain | Modul Faksi (`characters.faction_id`) (tabel legacy: `player_characters`) | Ditunda (modul faksi belum dibuat) |
| `/setredmoney` *(alias: /srm)* | Admin Lv 5+ | `[name/playerid] [ammount]` | Menetapkan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/updatedb` *(alias: /backupdb, /saveall, /saveallplayer)* | Admin Lv 5+ | `(tanpa argumen)` | Memaksa simpan massal seluruh data ke DB secara sinkron/berat | DB lama (`player_characters`) | Dibuang (arsitektur baru menulis transaksi atomik async; tidak butuh flush massal) |
| `/achangename` | Admin Lv 6+ | `[name/playerid] [new name]` | Mengubah nama RP karakter pemain | Tabel `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (validasi format & unik `uq_characters_name`, 0 `%s`, log) |
| `/clearwarn` | Admin Lv 6+ | `[name/playerid]` | Menghapus/menonaktifkan semua warn aktif pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (WAJIB async `mysql_tquery`, `UPDATE` soft-revoke + alasan >=10 kar, bukan `DELETE` / `mysql_query` sinkron) |
| `/resetplaytime` | Admin Lv 6+ | `[name/playerid]` | Mereset counter playtime pemain | Tabel `characters.playtime_sec` | Dibuang (tidak perlu; merusak catatan aktivitas) |
| `/resetweapoff` | Admin Lv 6+ | `[player name]` | Menghapus senjata pemain offline di DB | Sistem senjata (tabel legacy: `player_characters`) | Ditunda (modul senjata belum dibuat) |
| `/addapoint` | Admin Lv 7+ | `[name/playerid] [amount (1 - 5)]` | Menambah poin report admin secara manual | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresetpoint` | Admin Lv 7+ | `[name/playerid]` | Mereset poin report admin (`Char_AdminPoint`) | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresign` | Admin Lv 7+ | `[ucp name]` | Menurunkan status admin offline via UCP | Tabel `player_characters` | Port dengan perubahan (demosi akun offline via `users.role = 0` + wajib akun `users.role=5` + re-check DB + alasan >=10 kar + log) |
| `/deletechar` | Admin Lv 7+ | `[ucp name]` | Menghapus permanen data karakter dari DB | Tabel `player_characters` | Dibuang (hard-delete permanen berbahaya & rawan memutus FK ledger; gunakan soft-archive jika kelak perlu) |
| `/forceahide` | Admin Lv 7+ | `[name/playerid]` | Memaksa toggle sembunyi admin lain | Kolom `Char_AdminHide` | Dibuang (tidak perlu; cukup `/ahide` milik sendiri) |
| `/jailall` | Admin Lv 7+ | `[menit] [denda] [alasan]` | Memenjara seluruh pemain online sekaligus | Modul jail lama | Dibuang (sangat berbahaya & rawan penyalahgunaan massal) |
| `/oresetharta` | Admin Lv 7+ | `[player name]` | Menghapus seluruh uang/aset pemain offline langsung ke DB | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger; SQL `%s`) |
| `/rall` | Admin Lv 7+ | `(tanpa argumen)` | Mereset seluruh poin admin di database | Tabel `player_characters` | Dibuang (tidak ada sistem poin manual; pakai `audit_logs`) |
| `/resetharta` | Admin Lv 7+ | `[name/playerid]` | Menghapus seluruh uang/aset pemain online langsung ke DB | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger; rawan kehilangan data tanpa jejak) |

#### 2.3 Admin Dunia Dinamis (90 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/gotodeer` | Admin Lv 1+ | `[id]` | Teleport ke Area/spawn buruan hewan | Modul Job Berburu | Ditunda (Modul Job Berburu belum dibangun) |
| `/gotogarage` | Admin Lv 1+ | `[id]` | Teleport ke Garasi pribadi | Modul Kendaraan & Properti | Ditunda (Modul Kendaraan & Properti belum dibangun) |
| `/gotogarkot` | Admin Lv 1+ | `[id]` | Teleport ke Garasi kota/publik | Modul Kendaraan & Garasi | Ditunda (Modul Kendaraan & Garasi belum dibangun) |
| `/gotoobjecttext` | Admin Lv 1+ | `[id]` | Teleport ke Objek papan teks dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/gotoslot` | Admin Lv 1+ | `[id]` | Teleport ke Mesin slot/vending dinamis | Modul Hiburan/Vending | Ditunda (Modul Hiburan/Vending belum dibangun) |
| `/gotospeedcam` | Admin Lv 1+ | `[Speed Cam ID]` | Teleport ke Kamera tilang kecepatan | Modul Polisi & Kendaraan | Ditunda (Modul Polisi & Kendaraan belum dibangun) |
| `/ogoto` | Admin Lv 1+ | `[object id]` | Teleport ke Objek mapping dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/gotobutton` | Admin Lv 2+ | `[id]` | Teleport ke Tombol pintu/interaksi dinamis | Modul Pintu & Interaksi | Ditunda (Modul Pintu & Interaksi belum dibangun) |
| `/gotodoor` | Admin Lv 2+ | `[id]` | Teleport ke Pintu/interior dinamis | Modul Pintu & Interior | Ditunda (Modul Pintu & Interior belum dibangun) |
| `/gotogate` | Admin Lv 2+ | `[id]` | Teleport ke Gerbang bergerak dinamis | Modul Properti & Faksi | Ditunda (Modul Properti & Faksi belum dibangun) |
| `/gotolabel` | Admin Lv 2+ | `[id]` | Teleport ke Label teks 3D dinamis | Modul Mapping/World | Ditunda (Modul Mapping/World belum dibangun) |
| `/gotorusun` | Admin Lv 2+ | `[id]` | Teleport ke Rumah susun/apartemen sewa | Modul Properti Rusun | Ditunda (Modul Properti Rusun belum dibangun) |
| `/gototrash` | Admin Lv 2+ | `[id]` | Teleport ke Titik tempat sampah dinamis | Modul Kebersihan/Sidejob | Ditunda (Modul Kebersihan/Sidejob belum dibangun) |
| `/gotouraniummixer` | Admin Lv 2+ | `(tanpa argumen)` | Teleport ke Titik tambang/olahan uranium | Modul Kriminal/Crafting | Ditunda (Modul Kriminal/Crafting belum dibangun) |
| `/gotows` | Admin Lv 2+ | `[id]` | Teleport ke Bengkel modifikasi dinamis | Modul Kendaraan & Bengkel | Ditunda (Modul Kendaraan & Bengkel belum dibangun) |
| `/createdoor` | Admin Lv 3+ | `[name]` | Membuat Pintu/interior dinamis | Modul Pintu & Interior (tabel legacy: `doors`) | Ditunda (Modul Pintu & Interior belum dibangun) |
| `/editdoor` | Admin Lv 3+ | `[id] [pickup] [id pickup]` | Mengedit Pintu/interior dinamis | Modul Pintu & Interior (tabel legacy: `doors`) | Ditunda (Modul Pintu & Interior belum dibangun) |
| `/gotoatm` | Admin Lv 3+ | `[ID atm]` | Teleport ke titik ATM berdasarkan ID | Tabel `atms` (Irisan 1 Ekonomi) | Port apa adanya (sudah terverifikasi di Ekonomi Irisan 1) |
| `/gotokanabis` | Admin Lv 3+ | `[ID]` | Teleport ke Ladang tanaman/kanabis | Modul Pertanian/Ilegal | Ditunda (Modul Pertanian/Ilegal belum dibangun) |
| `/gotorent` | Admin Lv 3+ | `[id rental]` | Teleport ke Titik rental kendaraan | Modul Kendaraan & Rental | Ditunda (Modul Kendaraan & Rental belum dibangun) |
| `/gotorobbery` | Admin Lv 3+ | `[id]` | Teleport ke Titik perampokan dinamis | Modul Kriminal & Polisi | Ditunda (Modul Kriminal & Polisi belum dibangun) |
| `/addbutton` | Admin Lv 4+ | `(tanpa argumen)` | Membuat Tombol pintu/interaksi dinamis | Modul Pintu & Interaksi (tabel legacy: `buttons`) | Ditunda (Modul Pintu & Interaksi belum dibangun) |
| `/addws` | Admin Lv 4+ | `(tanpa argumen)` | Membuat Bengkel modifikasi dinamis | Modul Kendaraan & Bengkel (tabel legacy: `workshop`) | Ditunda (Modul Kendaraan & Bengkel belum dibangun) |
| `/editbutton` | Admin Lv 4+ | `[id] [name] (doormodel, buttonpos, faction, family, close, open, speed)` | Mengedit Tombol pintu/interaksi dinamis | Modul Pintu & Interaksi | Ditunda (Modul Pintu & Interaksi belum dibangun) |
| `/edittrash` | Admin Lv 4+ | `[id] [name] (model, position, delete)` | Mengedit Titik tempat sampah dinamis | Modul Kebersihan/Sidejob (tabel legacy: `trash`) | Ditunda (Modul Kebersihan/Sidejob belum dibangun) |
| `/gotohouse` | Admin Lv 4+ | `[id]` | Teleport ke Rumah/properti dinamis | Modul Properti Rumah | Ditunda (Modul Properti Rumah belum dibangun) |
| `/gotointhouse` | Admin Lv 4+ | `[house id]` | Teleport ke Rumah/properti dinamis | Modul Properti Rumah | Ditunda (Modul Properti Rumah belum dibangun) |
| `/removebutton` | Admin Lv 4+ | `[id button]` | Menghapus Tombol pintu/interaksi dinamis | Modul Pintu & Interaksi (tabel legacy: `buttons`) | Ditunda (Modul Pintu & Interaksi belum dibangun) |
| `/addatm` | Admin Lv 5+ | `(tanpa argumen)` | Membuat titik ATM baru di lokasi admin | Tabel `atms` (Irisan 1 Ekonomi) | Port apa adanya (sudah terverifikasi di Ekonomi Irisan 1; tetap aktif selama transisi) |
| `/addlabel` | Admin Lv 5+ | `[text]` | Membuat Label teks 3D dinamis | Modul Mapping/World (tabel legacy: `label_fivem`) | Ditunda (Modul Mapping/World belum dibangun) |
| `/addrental` | Admin Lv 5+ | `[type] ( 1.Motocycle 2.Boat )` | Membuat Titik rental kendaraan | Modul Kendaraan & Rental (tabel legacy: `bike_rentals`) | Ditunda (Modul Kendaraan & Rental belum dibangun) |
| `/addrusun` | Admin Lv 5+ | `[harga 30 hari] [nama rusun]` | Membuat Rumah susun/apartemen sewa | Modul Properti Rusun (tabel legacy: `dynamic_rusun`) | Ditunda (Modul Properti Rusun belum dibangun) |
| `/addslot` | Admin Lv 5+ | `(tanpa argumen)` | Membuat Mesin slot/vending dinamis | Modul Hiburan/Vending (tabel legacy: `slotmachine`) | Ditunda (Modul Hiburan/Vending belum dibangun) |
| `/addtrash` | Admin Lv 5+ | `(tanpa argumen)` | Membuat Titik tempat sampah dinamis | Modul Kebersihan/Sidejob (tabel legacy: `trash`) | Ditunda (Modul Kebersihan/Sidejob belum dibangun) |
| `/createobjecttext` *(alias: /cot)* | Admin Lv 5+ | `[font color (0xFFFFFFFF)] [back color (0xFFFFFFFF)] [text]` | Membuat Objek papan teks dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/destroyobjecttext` *(alias: /dot)* | Admin Lv 5+ | `[object id]` | Menghapus Objek papan teks dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/editatm` | Admin Lv 5+ | `[id]` | Mengubah posisi/properti ATM dinamis | Tabel `atms` | Ditunda (cukup `/delatm` + `/addatm` saat ini; opsional nanti) |
| `/editgate` | Admin Lv 5+ | `[id] [name] (model, faction, family, owner, close, open, speed, passw...` | Mengedit Gerbang bergerak dinamis | Modul Properti & Faksi (tabel legacy: `gate`) | Ditunda (Modul Properti & Faksi belum dibangun) |
| `/editkanabis` | Admin Lv 5+ | `[id]` | Mengedit Ladang tanaman/kanabis | Modul Pertanian/Ilegal | Ditunda (Modul Pertanian/Ilegal belum dibangun) |
| `/editobjecttext` *(alias: /eot)* | Admin Lv 5+ | `[id] [name]` | Mengedit Objek papan teks dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/editrusun` | Admin Lv 5+ | `[id] [name] (location, price, reset, delete)` | Mengedit Rumah susun/apartemen sewa | Modul Properti Rusun (tabel legacy: `dynamic_rusun, player_characters`) | Ditunda (Modul Properti Rusun belum dibangun) |
| `/editslot` | Admin Lv 5+ | `[id]` | Mengedit Mesin slot/vending dinamis | Modul Hiburan/Vending | Ditunda (Modul Hiburan/Vending belum dibangun) |
| `/gotopasar` | Admin Lv 5+ | `[id]` | Teleport ke Pasar dinamis | Modul Ekonomi/Toko | Ditunda (Modul Ekonomi/Toko belum dibangun) |
| `/removeatm` | Admin Lv 5+ | `[id atm]` | Menghapus titik ATM dari DB & dunia | Tabel `atms` (Irisan 1 Ekonomi) | Port dengan perubahan (nama `/delatm`, sudah terverifikasi di Ekonomi Irisan 1) |
| `/removedeer` | Admin Lv 5+ | `[id]` | Menghapus Area/spawn buruan hewan | Modul Job Berburu (tabel legacy: `hunting`) | Ditunda (Modul Job Berburu belum dibangun) |
| `/removekanabis` | Admin Lv 5+ | `[id kanabis]` | Menghapus Ladang tanaman/kanabis | Modul Pertanian/Ilegal (tabel legacy: `ladang`) | Ditunda (Modul Pertanian/Ilegal belum dibangun) |
| `/removelabel` | Admin Lv 5+ | `[id]` | Menghapus Label teks 3D dinamis | Modul Mapping/World (tabel legacy: `label_fivem`) | Ditunda (Modul Mapping/World belum dibangun) |
| `/removeslot` | Admin Lv 5+ | `[id]` | Menghapus Mesin slot/vending dinamis | Modul Hiburan/Vending (tabel legacy: `slotmachine`) | Ditunda (Modul Hiburan/Vending belum dibangun) |
| `/resetrobbery` | Admin Lv 5+ | `(tanpa argumen)` | Mereset Titik perampokan dinamis | Modul Kriminal & Polisi | Ditunda (Modul Kriminal & Polisi belum dibangun) |
| `/addactor` | Admin Lv 6+ | `[skinid] [name]` | Membuat NPC Actor dinamis | Modul NPC/Actor | Ditunda (Modul NPC/Actor belum dibangun) |
| `/adddeer` | Admin Lv 6+ | `(tanpa argumen)` | Membuat Area/spawn buruan hewan | Modul Job Berburu (tabel legacy: `hunting`) | Ditunda (Modul Job Berburu belum dibangun) |
| `/addgarage` | Admin Lv 6+ | `[owner garage]` | Membuat Garasi pribadi | Modul Kendaraan & Properti (tabel legacy: `private_garage`) | Ditunda (Modul Kendaraan & Properti belum dibangun) |
| `/addgarkot` | Admin Lv 6+ | `[nama garkot]` | Membuat Garasi kota/publik | Modul Kendaraan & Garasi (tabel legacy: `public_garage`) | Ditunda (Modul Kendaraan & Garasi belum dibangun) |
| `/addgate` | Admin Lv 6+ | `[model id]` | Membuat Gerbang bergerak dinamis | Modul Properti & Faksi (tabel legacy: `gate`) | Ditunda (Modul Properti & Faksi belum dibangun) |
| `/addgudang` | Admin Lv 6+ | `[harga 30 hari] [nama gudang]` | Menambah lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) (tabel legacy: `gudang`) | Port dengan perubahan (nama `/addstorage`; menunggu inventory terverifikasi) |
| `/addhouse` | Admin Lv 6+ | `[type] [1 - 3]` | Membuat Rumah/properti dinamis | Modul Properti Rumah (tabel legacy: `house`) | Ditunda (Modul Properti Rumah belum dibangun) |
| `/addicon` | Admin Lv 6+ | `[type]` | Membuat Ikon peta dinamis | Modul Peta/Navigasi | Ditunda (Modul Peta/Navigasi belum dibangun) |
| `/addkanabis` | Admin Lv 6+ | `(tanpa argumen)` | Membuat Ladang tanaman/kanabis | Modul Pertanian/Ilegal (tabel legacy: `ladang`) | Ditunda (Modul Pertanian/Ilegal belum dibangun) |
| `/addpasar` | Admin Lv 6+ | `[type] [1 - 9]` | Membuat Pasar dinamis | Modul Ekonomi/Toko (tabel legacy: `pasar`) | Ditunda (Modul Ekonomi/Toko belum dibangun) |
| `/addrobbery` | Admin Lv 6+ | `(tanpa argumen)` | Membuat Titik perampokan dinamis | Modul Kriminal & Polisi (tabel legacy: `robbery`) | Ditunda (Modul Kriminal & Polisi belum dibangun) |
| `/adduranium` | Admin Lv 6+ | `(tanpa argumen)` | Membuat Titik tambang/olahan uranium | Modul Kriminal/Crafting (tabel legacy: `uranium`) | Ditunda (Modul Kriminal/Crafting belum dibangun) |
| `/addwarung` | Admin Lv 6+ | `[type] / 1. Warung 2. Elektronik 3. Pakaian 4. Bar` | Menambah titik warung/toko dinamis | Tabel `shops` (`port-inventory`) (tabel legacy: `warung`) | Port dengan perubahan (nama `/addshop`; menunggu inventory terverifikasi) |
| `/customint` | Admin Lv 6+ | `[house id] [int x] [int y] [int z] [int a], interior` | Mengelola Rumah/properti dinamis | Modul Properti Rumah (tabel legacy: `house`) | Ditunda (Modul Properti Rumah belum dibangun) |
| `/deletews` | Admin Lv 6+ | `[wid]` | Menghapus Bengkel modifikasi dinamis | Modul Kendaraan & Bengkel (tabel legacy: `player_characters, workshop`) | Ditunda (Modul Kendaraan & Bengkel belum dibangun) |
| `/destroyactor` | Admin Lv 6+ | `[id actor]` | Menghapus NPC Actor dinamis | Modul NPC/Actor | Ditunda (Modul NPC/Actor belum dibangun) |
| `/destroyicon` | Admin Lv 6+ | `[icon id]` | Menghapus Ikon peta dinamis | Modul Peta/Navigasi | Ditunda (Modul Peta/Navigasi belum dibangun) |
| `/editactor` | Admin Lv 6+ | `[id] [name] / pos, model, name, anim, animclear` | Mengedit NPC Actor dinamis | Modul NPC/Actor | Ditunda (Modul NPC/Actor belum dibangun) |
| `/editdeer` | Admin Lv 6+ | `[id deer]` | Mengedit Area/spawn buruan hewan | Modul Job Berburu | Ditunda (Modul Job Berburu belum dibangun) |
| `/editgarage` | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, owner, delete` | Mengedit Garasi pribadi | Modul Kendaraan & Properti (tabel legacy: `private_garage`) | Ditunda (Modul Kendaraan & Properti belum dibangun) |
| `/editgarkot` | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, name, delete` | Mengedit Garasi kota/publik | Modul Kendaraan & Garasi (tabel legacy: `public_garage`) | Ditunda (Modul Kendaraan & Garasi belum dibangun) |
| `/editgudang` | Admin Lv 6+ | `[id] [entinity] (price, location)` | Mengubah konfigurasi gudang/loker | Tabel `storages` (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |
| `/edithouse` | Admin Lv 6+ | `[id] [entinity]` | Mengedit Rumah/properti dinamis | Modul Properti Rumah (tabel legacy: `house, player_characters`) | Ditunda (Modul Properti Rumah belum dibangun) |
| `/editrent` | Admin Lv 6+ | `[id] [name]: / location, delete, spawnpos, time` | Mengedit Titik rental kendaraan | Modul Kendaraan & Rental (tabel legacy: `bike_rentals`) | Ditunda (Modul Kendaraan & Rental belum dibangun) |
| `/editrobbery` | Admin Lv 6+ | `[id] (position, delete)` | Mengedit Titik perampokan dinamis | Modul Kriminal & Polisi (tabel legacy: `robbery`) | Ditunda (Modul Kriminal & Polisi belum dibangun) |
| `/edituranium` | Admin Lv 6+ | `[id] [entinity] (delete, pos)` | Mengedit Titik tambang/olahan uranium | Modul Kriminal/Crafting (tabel legacy: `uranium`) | Ditunda (Modul Kriminal/Crafting belum dibangun) |
| `/editwarung` | Admin Lv 6+ | `[position/owner/type]` | Mengubah konfigurasi warung/toko | Tabel `shops` (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |
| `/editws` | Admin Lv 6+ | `[id] [name]` | Mengedit Bengkel modifikasi dinamis | Modul Kendaraan & Bengkel | Ditunda (Modul Kendaraan & Bengkel belum dibangun) |
| `/gotoactor` | Admin Lv 6+ | `[id]` | Teleport ke NPC Actor dinamis | Modul NPC/Actor | Ditunda (Modul NPC/Actor belum dibangun) |
| `/gotogudang` | Admin Lv 6+ | `[id]` | Teleport ke lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) | Port dengan perubahan (nama `/gotostorage`; menunggu inventory terverifikasi) |
| `/gotoicon` | Admin Lv 6+ | `[icon id]` | Teleport ke Ikon peta dinamis | Modul Peta/Navigasi | Ditunda (Modul Peta/Navigasi belum dibangun) |
| `/gotowarung` | Admin Lv 6+ | `[id]` | Teleport ke titik warung/toko berdasarkan ID | Tabel `shops` (`port-inventory`) | Port dengan perubahan (nama `/gotoshop`; menunggu inventory terverifikasi) |
| `/removegudang` | Admin Lv 6+ | `[id gudang]` | Menghapus lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) (tabel legacy: `gudang`) | Port dengan perubahan (nama `/delstorage`; menunggu inventory terverifikasi) |
| `/removepasar` | Admin Lv 6+ | `[id]` | Menghapus Pasar dinamis | Modul Ekonomi/Toko (tabel legacy: `pasar`) | Ditunda (Modul Ekonomi/Toko belum dibangun) |
| `/removewarung` | Admin Lv 6+ | `[id]` | Menghapus titik warung/toko dinamis | Tabel `shops` (`port-inventory`) (tabel legacy: `warung`) | Port dengan perubahan (nama `/delshop`; menunggu inventory terverifikasi) |
| `/speedmenu` | Admin Lv 6+ | `[create/delete/position/speed]` | Mengelola Kamera tilang kecepatan | Modul Polisi & Kendaraan | Ditunda (Modul Polisi & Kendaraan belum dibangun) |
| `/clone` | Admin Lv 7+ | `[id object]` | Menduplikasi Objek mapping dinamis | Modul Mapping In-Game (tabel legacy: `objects`) | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/createobject` *(alias: /co)* | Admin Lv 7+ | `[model id]` | Membuat Objek mapping dinamis | Modul Mapping In-Game (tabel legacy: `objects`) | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/deleteobject` *(alias: /dobject)* | Admin Lv 7+ | `[object id]` | Menghapus Objek mapping dinamis | Modul Mapping In-Game (tabel legacy: `objects`) | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/editobject` *(alias: /eo)* | Admin Lv 7+ | `[object id]` | Mengedit Objek mapping dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |
| `/oswap` | Admin Lv 7+ | `[object id] [model id]` | Mengelola Objek mapping dinamis | Modul Mapping In-Game | Ditunda (Modul Mapping In-Game belum dibangun) |

#### 2.4 Admin Kendaraan & Aset (18 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/aveh` | Admin Lv 1+ | `(tanpa argumen)` | Pengelolaan kendaraan (`/aveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/avehlist` *(alias: /apv)* | Admin Lv 1+ (+Ex Start) | `[playerid/Name]` | Pengelolaan kendaraan (`/avehlist`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/getveh` *(alias: /vget)* | Admin Lv 1+ (+Ex Start) | `[VID] / /apv - mencari VID pemain` | Pengelolaan kendaraan (`/getveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/gotoveh` | Admin Lv 1+ (+Ex Start) | `[vehid] / /apv - for find vehid` | Pengelolaan kendaraan (`/gotoveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/respawnveh` | Admin Lv 1+ | `[vehid] / /apv - for find vehid` | Pengelolaan kendaraan (`/respawnveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/sendveh` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [vID] / /apv - mencari VID pemain` | Pengelolaan kendaraan (`/sendveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/takeoutveh` *(alias: /tov)* | Admin Lv 1+ | `[VID Database]` | Pengelolaan kendaraan (`/takeoutveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/aeject` | Admin Lv 2+ | `[name/playerid]` | Pengelolaan kendaraan (`/aeject`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/setfuel` | Admin Lv 3+ | `[VID] [amount]` | Pengelolaan kendaraan (`/setfuel`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/trunkfix` | Admin Lv 3+ | `[vehicle id]` | Pengelolaan kendaraan (`/trunkfix`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/vinvis` | Admin Lv 3+ | `(tanpa argumen)` | Pengelolaan kendaraan (`/vinvis`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/avcolor` | Admin Lv 4+ | `[pVehcolor1] [pVehcolor2]` | Pengelolaan kendaraan (`/avcolor`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/deletepv` *(alias: /destroypv, /dpv, /vdelete)* | Admin Lv 4+ | `[VID Vehicles]` | Pengelolaan kendaraan (`/deletepv`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/amakepv` | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | Pengelolaan kendaraan (`/amakepv`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/createpv` *(alias: /cpv, /makepv, /makeveh, /vcreate)* | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | Pengelolaan kendaraan (`/createpv`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/importveh` | Admin Lv 6+ | `[name/playerid] [model/name] [color1] [color2]` | Pengelolaan kendaraan (`/importveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/aimportveh` | Admin Lv 7+ | `[name/playerid] [model/name] [color1] [color2]` | Pengelolaan kendaraan (`/aimportveh`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |
| `/setvehdonation` *(alias: /svd)* | Admin Lv 7+ | `[pVehID]` | Pengelolaan kendaraan (`/setvehdonation`) | Modul Kendaraan | Ditunda (modul kendaraan belum dibangun) |

#### 2.5 Admin Inventory & Item (7 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/itemlist` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar katalog item server | Tabel `items` (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |
| `/giveitemall` *(alias: /gim)* | Admin Lv 5+ | `[amounts] [item name]` | Memberikan item ke semua pemain online | Modul Inventory | Dibuang (berbahaya bagi keseimbangan ekonomi & beban transaksi massal) |
| `/aremoveinv` | Admin Lv 6+ | `[name/playerid] [item name]` | Menghapus item tertentu dari inventory pemain | Modul Inventory (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |
| `/asetitem` | Admin Lv 6+ | `[jumlah] [nama item]` | Mengatur jumlah item pada pemain | Modul Inventory (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |
| `/clearitems` | Admin Lv 6+ | `[name/playerid]` | Mengosongkan seluruh inventory pemain | Modul Inventory (`port-inventory`) | Port dengan perubahan (nama `/clearinv`; saat aktif wajib 4 kontrol destruktif: rate limit, alasan >=10, konfirmasi 2 tahap, audit) |
| `/giveitem` | Admin Lv 6+ | `[name/playerid] [amount] [item name]` | Memberikan item ke inventory pemain target | Modul Inventory (`port-inventory`) | Port dengan perubahan (nama `/beriitem`; aksi panel menunggu inventory terverifikasi) |
| `/setitem` | Admin Lv 6+ | `[playerid/Name] [jumlah] [nama item]` | Menetapkan stok item tertentu di inventory pemain | Modul Inventory (`port-inventory`) | Ditunda (menunggu inventory terverifikasi) |

#### 2.6 Admin Faksi & Family (8 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/acomponent` | Admin Lv 2+ | `[option] [nextopt]` | Perintah operasional faksi (`/acomponent`) | Modul Faksi (tabel legacy: `stuffs`) | Ditunda (modul faksi belum dibangun) |
| `/famcreate` | Admin Lv 5+ | `Families Type: 1 = Gangster / 2 = Mafia / 3 = MC / 4 = Cartel` | Pengelolaan family/gang (`/famcreate`) | Modul Family/Gang (tabel legacy: `families, player_characters`) | Ditunda (modul family belum dibangun) |
| `/famdelete` | Admin Lv 5+ | `[families id]` | Pengelolaan family/gang (`/famdelete`) | Modul Family/Gang (tabel legacy: `families, player_characters`) | Ditunda (modul family belum dibangun) |
| `/famedit` | Admin Lv 5+ | `[id] [name] / location, interior, name, leader, brankas, money` | Pengelolaan family/gang (`/famedit`) | Modul Family/Gang | Ditunda (modul family belum dibangun) |
| `/gotofamdoor` | Admin Lv 5+ | `[id]` | Pengelolaan family/gang (`/gotofamdoor`) | Modul Family/Gang | Ditunda (modul family belum dibangun) |
| `/setfamilies` | Admin Lv 5+ | `[playerid/Name] [Families ID] [Rank 1 - 6]` | Pengelolaan family/gang (`/setfamilies`) | Modul Family/Gang | Ditunda (modul family belum dibangun) |
| `/setblounge` | Admin Lv 6+ | `[jumlah]` | Perintah operasional faksi (`/setblounge`) | Modul Faksi | Ditunda (modul faksi belum dibangun) |
| `/setbrankasbengkel` | Admin Lv 6+ | `[jumlah]` | Perintah operasional faksi (`/setbrankasbengkel`) | Modul Faksi | Ditunda (modul faksi belum dibangun) |

#### 2.7 Admin Job & Sidejob (1 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/toggleelectric` | Admin Lv 4+ | `[alasan (kenapa ditutup/dibuka)]` | Perintah pekerjaan/sidejob (`/toggleelectric`) | Modul Job & Sidejob | Ditunda (modul job belum dibangun) |

#### 2.8 Admin Event & Utilitas (12 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/adlog` | Admin Lv 1+ (+Ex Start) | `[playerid/Name]` | Melihat log damage pemain online | Modul Damage Log | Ditunda (modul damage log belum dibuat) |
| `/dlogoff` | Admin Lv 1+ | `[player name]` | Melihat log damage pemain offline | Modul Damage Log (tabel legacy: `player_characters`) | Ditunda (modul damage log belum dibuat) |
| `/ntag` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Toggle tampilan nametag/wallhack admin | Modul Nametag | Port dengan perubahan (label ID/nama/status melayang khusus admin on-duty; Tab Main -> Toggle Player IDs) |
| `/apm` | Admin Lv 2+ | `[playerid/Name] [pesan]` | Mengirim pesan pribadi admin (bypass toggle PM) | Modul chat & admin | Port dengan perubahan (pesan pribadi resmi admin satu arah ke target; diputuskan Lv 1, rate limit 3 detik, `targetCharId`, wajib `audit_logs`) |
| `/atakeradio` | Admin Lv 3+ | `[name/playerid]` | Fitur komunikasi/media (`/atakeradio`) | Modul Telepon/Radio/Media (tabel legacy: `player_characters`) | Ditunda (modul telepon/radio belum dibangun) |
| `/earthquake` | Admin Lv 3+ | `[interval]` | Memicu efek gempa kamera massal | Efek visual lama | Dibuang (gimmick event lama, berpotensi mengganggu RP) |
| `/update` | Admin Lv 3+ | `(tanpa argumen)` | Utilitas admin di `SERVER/systems/systems_update.inc` (`/update`) | Modul terkait (`SERVER/systems/systems_update.inc`) (tabel legacy: `ditampilkan`) | Ditunda (bergantung modul terkait yang belum dibangun) |
| `/updateall` | Admin Lv 3+ | `(tanpa argumen)` | Utilitas admin di `SERVER/systems/systems_update.inc` (`/updateall`) | Modul terkait (`SERVER/systems/systems_update.inc`) (tabel legacy: `ditampilkan`) | Ditunda (bergantung modul terkait yang belum dibangun) |
| `/event` | Admin Lv 4+ | `message [text]` | Mengelola event admin (buat/buka/tutup/pesan) | Modul Event | Ditunda (modul event belum dibuat) |
| `/addkompensasi` | Admin Lv 5+ | `[kompensasi] [expired time [hari]]` | Utilitas admin di `SERVER/voucher/voucher_functions.inc` (`/addkompensasi`) | Modul terkait (`SERVER/voucher/voucher_functions.inc`) (tabel legacy: `player_characters`) | Ditunda (bergantung modul terkait yang belum dibangun) |
| `/removekompensasi` | Admin Lv 5+ | `(tanpa argumen)` | Utilitas admin di `SERVER/voucher/voucher_functions.inc` (`/removekompensasi`) | Modul terkait (`SERVER/voucher/voucher_functions.inc`) | Ditunda (bergantung modul terkait yang belum dibangun) |
| `/cvc` | Admin Lv 6+ | `[name/playerid] [ammount (jumlah yang ingin diconvert)]` | Utilitas admin di `SERVER/PlayerStuff/player_slot.inc` (`/cvc`) | Modul terkait (`SERVER/PlayerStuff/player_slot.inc`) | Ditunda (bergantung modul terkait yang belum dibangun) |

#### 2.9 Discord Bot (2 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `DCMD:offline` | Admin Lv 7+ | `(tanpa argumen)` | Mengirim pengumuman status server OFFLINE ke Discord | Plugin Discord (`DCC_*`) | Ditunda (integrasi Discord bot belum dibuat) |
| `DCMD:online` | Admin Lv 7+ | `(tanpa argumen)` | Mengirim pengumuman status server ONLINE ke Discord | Plugin Discord (`DCC_*`) | Ditunda (integrasi Discord bot belum dibuat) |

#### 2.10 Command Admin pada File Tidak Aktif / Tidak Di-include (37 Command)

> File-file ini (`SERVER/reports/warning.inc`, `SERVER/Dynamic/Dynamic_Atm/atm_functions.inc`, dll.) tidak di-include oleh `Main.pwn`. Seluruhnya diusulkan **Dibuang**.

| Command | Min Level / Hak | Argumen | File Sumber | Status Usulan |
|---|---|---|---|---|
| `/basement` | Admin Lv 6+ | `(create, delete, enter, exit)` | `SERVER/Dynamic/Dynamic_Basement/cmd.inc:10` | Dibuang — file tidak di-include `Main.pwn` |
| `/createbisnis` | Admin Lv 6+ | `[type]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:897` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotobisnis` | Admin Lv 2+ | `[bid]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:982` | Dibuang — file tidak di-include `Main.pwn` |
| `/editbisnis` | Admin Lv 6+ | `[bid] [type] [string]` | `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:1001` | Dibuang — file tidak di-include `Main.pwn` |
| `/bisnis` | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/Dynamic/Dynamic_Business/business_functions.inc:86` | Dibuang — file tidak di-include `Main.pwn` |
| `/addfgarage` | Admin Lv 5+ | `[faction id] [name] (1.Kepolisian 2.Pemerintah 3.EMS 4.Trans 5.Bengke...` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:165` | Dibuang — file tidak di-include `Main.pwn` |
| `/removefgarage` | Admin Lv 5+ | `[id]` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:198` | Dibuang — file tidak di-include `Main.pwn` |
| `/editfgarage` | Admin Lv 5+ | `[id] [name] (position, spawnveh, name, faction)` | `SERVER/Dynamic/Dynamic_FactionStuffs/dynamic_factiongarage.inc:223` | Dibuang — file tidak di-include `Main.pwn` |
| `/addgarkot` | Admin Lv 6+ | `[nama garkot]` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:110` | Dibuang — file tidak di-include `Main.pwn` |
| `/editgarkot` | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, name, delete` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:138` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotogarkot` | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_GarasiKota/publicgarage_functions.inc:266` | Dibuang — file tidak di-include `Main.pwn` |
| `/addgarkot` | Admin Lv 6+ | `[nama garkot]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:110` | Dibuang — file tidak di-include `Main.pwn` |
| `/editgarkot` | Admin Lv 6+ | `[id] [enitity] / location, spawnpos, name, delete` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:138` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotogarkot` | Admin Lv 1+ | `[id]` | `SERVER/Dynamic/Dynamic_GarasiPribadi/publicgarage_functions.inc:266` | Dibuang — file tidak di-include `Main.pwn` |
| `/addicon` | Admin Lv 6+ | `[map icon]` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:69` | Dibuang — file tidak di-include `Main.pwn` |
| `/editicon` | Admin Lv 6+ | `[id] [entinity] / delete, iconid, location` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:99` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotoicon` | Admin Lv 2+ | `[id]` | `SERVER/Dynamic/Dynamic_IconMap/iconmap_functions.inc:158` | Dibuang — file tidak di-include `Main.pwn` |
| `/addrusuns` | Admin Lv 6+ | `[harga 30 hari] [nama rusun]` | `SERVER/Dynamic/Dynamic_Rusun/Commands.inc:3` | Dibuang — file tidak di-include `Main.pwn` |
| `/removerusun` | Admin Lv 6+ | `[id rusun]` | `SERVER/Dynamic/Dynamic_Rusun/Commands.inc:20` | Dibuang — file tidak di-include `Main.pwn` |
| `/addwarung` | Admin Lv 6+ | `[type] / 1. Warung 2. Elektronik 3. Pakaian 4. Bar` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:430` | Dibuang — file tidak di-include `Main.pwn` |
| `/removewarung` | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:506` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotowarung` | Admin Lv 6+ | `[id]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:529` | Dibuang — file tidak di-include `Main.pwn` |
| `/editwarung` | Admin Lv 6+ | `[position/owner/type]` | `SERVER/Dynamic/Dynamic_Warung/warung_functionsnew.inc:550` | Dibuang — file tidak di-include `Main.pwn` |
| `/setbpolice` | Admin Lv 6+ | `[jumlah]` | `SERVER/FractionPlayer/Police/sapd_brankas.inc:21` | Dibuang — file tidak di-include `Main.pwn` |
| `/addfamgarkot` | Admin Lv 6+ | `(tanpa argumen)` | `SERVER/FractionPlayer/families/families_garage.inc:135` | Dibuang — file tidak di-include `Main.pwn` |
| `/gotofamgarage` | Admin Lv 3+ | `[id]` | `SERVER/FractionPlayer/families/families_garage.inc:161` | Dibuang — file tidak di-include `Main.pwn` |
| `/editfamgarkot` | Admin Lv 6+ | `[id] [name] / famid, delete, position, spawnpos` | `SERVER/FractionPlayer/families/families_garage.inc:184` | Dibuang — file tidak di-include `Main.pwn` |
| `/event` | Admin Lv 3+ | `[option] [extendstring]` | `SERVER/events/tdm_events.inc:509` | Dibuang — file tidak di-include `Main.pwn` |
| `/setlumbung` | Admin Lv 6+ | `[jumlah]` | `SERVER/jobs/farmer/farmer_vars.inc:2267` | Dibuang — file tidak di-include `Main.pwn` |
| `/owarn` | Admin Lv 1+ | `[player name]` | `SERVER/reports/warning.inc:117` | Dibuang — file tidak di-include `Main.pwn` |
| `/warn` | Admin Lv 1+ | `[name/playerid]` | `SERVER/reports/warning.inc:137` | Dibuang — file tidak di-include `Main.pwn` |
| `/unwarn` | Admin Lv 2+ | `[name/playerid]` | `SERVER/reports/warning.inc:157` | Dibuang — file tidak di-include `Main.pwn` |
| `/clearwarn` | Admin Lv 6+ | `[name/playerid]` | `SERVER/reports/warning.inc:175` | Dibuang — file tidak di-include `Main.pwn` |
| `/ajail` | Admin Lv 2+ | `(tanpa argumen)` | `SERVER/reports/warning.inc:197` | Dibuang — file tidak di-include `Main.pwn` |
| `/jail` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [menit] [denda] [alasan]` | `SERVER/reports/warning.inc:221` | Dibuang — file tidak di-include `Main.pwn` |
| `/ojail` | Admin Lv 2+ | `[player name] [menit] [denda] [alasan]` | `SERVER/reports/warning.inc:278` | Dibuang — file tidak di-include `Main.pwn` |
| `/relationcheck` | Admin Lv 3+ | `[playerid/PartOfName]` | `SERVER/systems/Relation.inc:211` | Dibuang — file tidak di-include `Main.pwn` |

---

## 3. Perbandingan Saat Ini, Audit FK, Pecahan Migrasi `003c1`–`003c3`, dan Pemetaan Level

### 3.1 Kondisi Saat Ini pada Repositori (`main` @ `fe2e530`)

| Aspek | Server Lama (`GM-HOPE-3.0`) | Server Baru Saat Ini (`main`) | Kesenjangan yang Ditutup di `port-admin` |
|---|---|---|---|
| **Penyimpanan Level** | Per karakter (`player_characters.Char_Admin`, 0–7) | Per akun (`users.role TINYINT UNSIGNED`, 0–5; `002_m1_core_rp.sql:8`) | Pertahankan **per akun (`users.role`)**; tambah tabel referensi `admin_ranks` (0–5) di **`003c1`**. |
| **Daftar Level** | 0..7 + `Ex Start` + hardcode 3 UCP | 0..5 tanpa nama resmi di DB | Standarkan 6 tingkat bersih (`0=Pemain`, `1=Helper`, `2=Moderator`, `3=Senior Admin`, `4=Head Admin`, `5=Owner`), tanpa `Ex Start` & tanpa hardcode UCP. |
| **Jalur Owner vs RCON** | `/panel` menerima RCON | `Admin_HasLevel` (`admin_cmds.inc:10`) membypass level lewat `IsPlayerAdmin` | **RCON hanya jalur darurat host** (`rcon_password` dikirim tidak terenkripsi). Jalur utama Owner adalah akun DB **`users.role = 5`**; `/makeadmin`, `/setmoney`, `/givemoney`, & `IDs` **tidak boleh hanya mengandalkan RCON**. |
| **Matriks Hak Aksi** | Tersebar hardcode (`CheckAdmin`/`pAdmin < N`) | Tersebar hardcode (`Admin_HasLevel(playerid, N)`) | Satukan ke **matriks terpusat** di `server/src/admin/admin_config.inc` (`E_ADMIN_ACTION` -> level minimal), dipakai oleh `Admin_HasActionPerm` di server sekaligus pembangkit `capabilities` UI. |
| **Cek Hierarki & Re-Check DB** | Parsial (`>` pada kick/ban/warn) | **Belum ada cek hierarki** (Lv 1 bisa `/kick` Lv 5; Lv 2 bisa `/ban` Lv 5!) | Wajibkan cek ketat `actorLevel > targetLevel` pada semua aksi moderasi/promosi + **baca ulang `users.role` dari DB (async)** sebelum eksekusi aksi destruktif Lv 4+. |
| **Keamanan SQL & Ban** | `%s` di banyak query + MyISAM | `admin_cmds.inc:174` masih memakai `%s`; cek ban (`auth_system.inc:310`) baru saat login password | Hapus semua `%s` (hanya `%d` & `%e` + `NULLIF(%d,0)` / cabang terpisah), `expires_at DATETIME`, batas durasi bertingkat (Lv 2 <= 24 jam, Lv 3 <= 14 hari, Lv 4+ permanen), cek ban saat connect, autentikasi, & char load. |
| **Spectate vs Charselect** | `TogglePlayerSpectating` campur | Charselect memakai `TogglePlayerSpectating` (`main.pwn:131,145`, `char_system.inc:502`) & `Player_SpawnCharacter` (`player_data.inc:235`) | Wajib pisahkan jalur Spectate Admin memakai flag **`pAdminSpectating`** + snapshot posisi/Int/VW agar `pLoggedIn`/`pSpawned` & `/gantikarakter` tidak pernah rusak. |
| **Waktu Jail & Mute** | `pJailTime--`, mute hilang saat relog | `characters.jail_until INT UNSIGNED DEFAULT 0` (`002_m1_core_rp.sql:31`) | Satu sumber waktu DB (`DATETIME` / `UNIX_TIMESTAMP()` di SQL, **tanpa `gettime()` Pawn**); tambah `player_warns` & `player_notes` di **`003c2`**. |
| **Audit Log, FK & Trigger** | `adminlogs` tanpa PK/FK + SQLi `%s` | `audit_logs` aktif; `bans` punya FK `ON DELETE SET NULL` (`002_m1_core_rp.sql:61-62`) | Pasang trigger append-only pada `audit_logs` (`003c1`) + `BEFORE DELETE` pada `bans`/`player_warns`/`player_notes`/`admin_reports`, dan ubah seluruh FK tabel terlindungi ke **`ON DELETE RESTRICT ON UPDATE RESTRICT`** lewat migrasi. |
| **Integrasi Ekonomi** | `GiveMoney` / `UPDATE` langsung | `/setmoney` & `/givemoney` sudah lewat `Econ_*` (Lv 3) | Naikkan `/setmoney` & `/givemoney` ke **Lv 5 (`users.role = 5`)** dengan re-check DB async, batas nominal/aksi, alasan wajib >= 10 karakter, konfirmasi 2 langkah, dan 100% lewat `Econ_*` API. |

### 3.2 Audit Aksi `ON DELETE` / `ON UPDATE` Foreign Key (`001`, `002`, `003a`, & Rancangan `003c*`)

> **Fakta Kritis MariaDB / InnoDB:** Pada MariaDB, aksi berantai Foreign Key (`ON DELETE CASCADE`, `ON DELETE SET NULL`, `ON UPDATE CASCADE`, `ON UPDATE SET NULL`) **TIDAK mengaktifkan trigger `BEFORE DELETE` maupun `BEFORE UPDATE`** pada tabel anak! Oleh karena itu, apabila suatu tabel yang dilindungi trigger (`bans`, `player_warns`, `player_notes`, `admin_reports`, `audit_logs`) memiliki FK dengan `CASCADE` atau `SET NULL` menuju `users` atau `characters` (yang sendiri memiliki `fk_characters_user ON DELETE CASCADE` di `001_init.sql:35`), penghapusan baris induk dapat memodifikasi/menghapus baris anak tanpa terhalang trigger. **Solusi wajib:** seluruh FK dari tabel terlindungi menuju `users`/`characters` menggunakan **`ON DELETE RESTRICT ON UPDATE RESTRICT`**, diterapkan melalui migrasi (`003c1`/`003c2`/`003c3`) **tanpa mengedit file migrasi lama (`001`, `002`, `003a`)**.

| Sumber (`file:baris`) | Tabel & Nama FK | Kolom -> Target | Aksi Saat Ini / Awal | Dilindungi Trigger? | Risiko Bypass Trigger & Tindakan |
|---|---|---|---|---|---|
| `server/sql/001_init.sql:35` | `characters.fk_characters_user` | `user_id -> users(id)` | `ON DELETE CASCADE` (`ON UPDATE RESTRICT`) | Tidak | Konteks rantai kaskade: `DELETE FROM users` mengkaskade ke `characters`, sehingga setiap tabel terlindungi yang merujuk `characters(id)` WAJIB memakai `ON DELETE RESTRICT` agar rantai terhenti di InnoDB. File `001` tidak diubah. |
| `server/sql/001_init.sql:55-56` | `character_inventory.fk_inv_char`, `fk_inv_item` | `character_id -> characters(id)`, `item_id -> items(id)` | `CASCADE` / `RESTRICT` | Tidak | Bukan tabel moderasi/audit admin; file `001` tidak diubah. |
| **`server/sql/002_m1_core_rp.sql:61`** | **`bans.fk_bans_user`** | `user_id -> users(id)` | **`ON DELETE SET NULL`** (`ON UPDATE RESTRICT`) | **Ya** (`trg_bans_no_delete`) | **RISIKO BYPASS!** `SET NULL` memutasi `bans` tanpa memicu trigger -> **Diubah di `003c1_admin_core.sql` menjadi `ON DELETE RESTRICT ON UPDATE RESTRICT`** (tanpa mengedit `002`). |
| **`server/sql/002_m1_core_rp.sql:62`** | **`bans.fk_bans_admin`** | `admin_user_id -> users(id)` | **`ON DELETE SET NULL`** (`ON UPDATE RESTRICT`) | **Ya** (`trg_bans_no_delete`) | **RISIKO BYPASS!** -> **Diubah di `003c1_admin_core.sql` menjadi `ON DELETE RESTRICT ON UPDATE RESTRICT`** (tanpa mengedit `002`). |
| `server/sql/002_m1_core_rp.sql:66-80` | `audit_logs` *(tanpa FK)* | `actor_*`, `target_*` *(integer tanpa FK)* | Tidak ada FK | **Ya** (`BEFORE UPDATE` & `BEFORE DELETE`) | Aman dari kaskade FK; dilindungi penuh oleh `trg_audit_logs_no_update` & `trg_audit_logs_no_delete` di **`003c1`**. |
| `server/sql/003a_economy.sql:40` | `atms.fk_atms_creator` | `created_by_user_id -> users(id)` | `ON DELETE SET NULL` | Tidak | Bukan tabel terlindungi trigger admin; file `003a` tidak diubah. |
| `server/sql/003a_economy.sql:63-65` | `bank_transactions.fk_btx_{owner,from,to}_char` | `{owner,from,to}_char_id -> characters(id)` | `ON DELETE RESTRICT` (`ON UPDATE RESTRICT`) | Tidak *(ledger append-only)* | Sudah `RESTRICT`; file `003a` tidak diubah. |
| Rancangan **`003c2`** (`bans`) | `bans.fk_bans_revoked_by` | `revoked_by_user_id -> users(id)` | Direvisi dari `SET NULL` -> **`RESTRICT`** | **Ya** | Didefinisikan langsung **`ON DELETE RESTRICT ON UPDATE RESTRICT`** saat `003c2` ditulis. |
| Rancangan **`003c2`** (`player_warns`) | `fk_warns_user`, `fk_warns_char`, `fk_warns_admin`, `fk_warns_revoked_by` | `user_id/admin/revoked_by -> users(id)`, `char_id -> characters(id)` | Direvisi semua -> **`RESTRICT`** | **Ya** (`trg_player_warns_no_delete`) | Seluruh 4 FK didefinisikan **`ON DELETE RESTRICT ON UPDATE RESTRICT`** di `003c2`. |
| Rancangan **`003c2`** (`player_notes`) | `fk_notes_user`, `fk_notes_author`, `fk_notes_revoked_by` | `user_id/author/revoked_by -> users(id)` | Direvisi semua -> **`RESTRICT`** | **Ya** (`trg_player_notes_no_delete`) | Seluruh 3 FK didefinisikan **`ON DELETE RESTRICT ON UPDATE RESTRICT`** di `003c2`. |
| Rancangan **`003c2`** (`characters`) | `fk_char_jail_by`, `fk_char_mute_by` | `jail_by_user_id`, `mute_by_user_id -> users(id)` | Direvisi -> **`RESTRICT`** | Tidak *(tabel `characters`)* | Didefinisikan **`ON DELETE RESTRICT ON UPDATE RESTRICT`** agar akun admin yang pernah menjail/mute tidak dapat di-hard-delete. |
| Rancangan **`003c3`** (`admin_reports`) | `fk_reports_reporter_user`, `fk_reports_reporter_char`, `fk_reports_target_char`, `fk_reports_handled_by` | `-> users(id)` & `-> characters(id)` | Direvisi semua -> **`RESTRICT`** | **Ya** (`trg_admin_reports_no_delete`) | Seluruh 4 FK didefinisikan **`ON DELETE RESTRICT ON UPDATE RESTRICT`** di `003c3`. |

### 3.3 Usulan Skema Migrasi Terpecah per Irisan (`003c1`, `003c2`, `003c3`) & Urutan Deploy Wajib

> **Urutan Deploy Wajib pada Setiap Irisan Bermigrasi (`003c1`, `003c2`, `003c3`):**
> **`1. Backup (mysqldump ke luar repositori, mis. D:\DB_BACKUPS)` -> `2. Migrasi (SOURCE 2x idempoten sebagai root di client mysql)` -> `3. Verifikasi (cek tabel, indeks, FK RESTRICT, trigger, & role Owner)` -> `4. Baru build & jalankan kode baru`**.
> Tidak boleh mengompilasi/menjalankan kode yang membaca tabel baru sebelum langkah 1–3 terverifikasi!

Seluruh migrasi memakai **`ENGINE=InnoDB`**, **`DEFAULT CHARSET=utf8mb4`**, **`COLLATE=utf8mb4_unicode_ci`**, seluruh FK tabel terlindungi memakai **`ON DELETE RESTRICT ON UPDATE RESTRICT`**, dan **satu sumber waktu DB (`NOW()` / `CURRENT_TIMESTAMP` / `UNIX_TIMESTAMP()`)**.

| File Migrasi | Irisan Target | Status File | Isi Ringkas | Trigger DB (dibuat `root`) |
|---|---|---|---|---|
| **[`server/sql/003c1_admin_core.sql`](../../server/sql/003c1_admin_core.sql)** | **Irisan 1** (Rank + Matriks + 15 Command Inti) | **Siap dijalankan pemilik (Tahap 0)** | `admin_ranks` (seed `0..5`), perluasan `users` (`admin_hidden` + `idx_users_role`), indeks `audit_logs`, ubah `bans.fk_bans_user` & `fk_bans_admin` ke `ON DELETE RESTRICT ON UPDATE RESTRICT`, inspeksi `users.role`, blok manual Bootstrap Owner (`WHERE id = <ID>`). | `trg_audit_logs_no_update` (`BEFORE UPDATE`), `trg_audit_logs_no_delete` (`BEFORE DELETE`) |
| *(Tanpa migrasi DB)* | **Irisan 2** (Panel `/tx` Tab `Players` + `Actions` + Spectate + Dashboard) | — | Memakai tabel dari `002` + `003c1`. Aksi `Warn` di Ir. 2 mencatat ke `audit_logs` & layar target lebih dulu sebelum tabel persisten `player_warns` masuk di `003c2`. | — |
| `server/sql/003c2_admin_moderation.sql` | **Irisan 3** (Ban, `History`, `Info`/Notes, `IDs`, Daftar Ban, Jail/Mute) | *Ditulis di awal Irisan 3* | Perluasan `users` (`last_ip`, `last_serial`), perluasan `bans` (`expires_at DATETIME`, `serial`, `revoked_at`, `revoked_by_user_id`, `revoked_by_name`, `revoke_reason`), `player_warns`, `player_notes`, perluasan `characters` (`jail_expires_at`, `jail_reason`, `jail_by_user_id`, `mute_expires_at`, `mute_reason`, `mute_by_user_id`). Semua FK `ON DELETE RESTRICT ON UPDATE RESTRICT`. | `trg_bans_no_delete`, `trg_player_warns_no_delete`, `trg_player_notes_no_delete` (semua `BEFORE DELETE`) |
| *(Tanpa migrasi DB)* | **Irisan 4** (Tab `Main`) | — | Memakai tabel yang sudah ada (`audit_logs`, `admin_ranks`). | — |
| `server/sql/003c3_admin_reports.sql` | **Irisan 5** (NoClip & Tiket Report/Ask) | *Ditulis di awal Irisan 5* | Tabel `admin_reports` dengan semua FK `ON DELETE RESTRICT ON UPDATE RESTRICT`. | `trg_admin_reports_no_delete` (`BEFORE DELETE`) |

#### A. Rincian `003c1` (Irisan 1 — Fondasi Rank, Audit Append-Only, FK RESTRICT & Bootstrap Owner)
1. **Tabel `admin_ranks`:** `level TINYINT UNSIGNED PK` (`0..5`), `code VARCHAR(24) UNIQUE`, `display_name VARCHAR(32)`, `color_hex CHAR(7)`, `max_ban_minutes INT UNSIGNED` (**Lv 0/1 = `0`**, **Lv 2 = `1440` [24 jam]**, **Lv 3 = `20160` [14 hari]**, **Lv 4/5 = `4294967295`**), `can_perm_ban TINYINT UNSIGNED` (`1` untuk Lv 4–5), `can_open_panel TINYINT UNSIGNED` (`1` untuk Lv 1–5), `updated_at DATETIME`. Seed memakai `INSERT ... ON DUPLICATE KEY UPDATE`.
2. **Perluasan `users`:** `ADD COLUMN IF NOT EXISTS admin_hidden TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER role`, `ADD INDEX IF NOT EXISTS idx_users_role (role)`.
3. **Indeks & Trigger Append-Only `audit_logs`:** `idx_audit_cat_id (category, id)`, `idx_audit_action_id (action, id)`, plus `trg_audit_logs_no_update` (`BEFORE UPDATE`) dan `trg_audit_logs_no_delete` (`BEFORE DELETE`) -> `SIGNAL SQLSTATE '45000'`.
4. **Perubahan FK `bans` dari `002` ke `RESTRICT`:** `DROP FOREIGN KEY IF EXISTS fk_bans_user, fk_bans_admin` lalu `ADD CONSTRAINT ... ON DELETE RESTRICT ON UPDATE RESTRICT` (disertai `ADD INDEX IF NOT EXISTS idx_bans_admin_user (admin_user_id)`).
5. **Bootstrap Owner (`role = 5`) — Manual oleh Pemilik sebagai `root` (TIDAK dieksekusi otomatis di file SQL):**
   - Inspeksi pra-migrasi: `SELECT id, username, role FROM users ORDER BY role DESC, id ASC;` & `SELECT COUNT(*) FROM users WHERE role > 5;`
   - Bootstrap manual (ID diisi pemilik): `UPDATE users SET role = 5 WHERE id = <ID> LIMIT 1;`
   - Verifikasi wajib: `SELECT id, username, role FROM users WHERE role = 5;`
   - **Jalur Owner vs RCON:** Jalur utama Owner adalah akun terautentikasi **`users.role = 5`**. RCON **hanya jalur darurat host** karena protokol RCON SA-MP/open.mp mengirim `rcon_password` secara tidak terenkripsi. `rcon_password` server baru wajib kuat (>= 24 karakter acak), unik, dan berada di luar repositori Git.

#### B. Rincian `003c2` (Irisan 3 — Ban, Warn, Notes, Jail/Mute, Identifiers)
1. **Perluasan `users`:** `last_ip VARCHAR(45) NULL`, `last_serial VARCHAR(64) NULL`.
2. **Perluasan `bans`:** `expires_at DATETIME NULL` (dihitung via `DATE_ADD(NOW(), INTERVAL %d MINUTE)` atau `NULL`), `serial VARCHAR(64) NULL`, `revoked_at DATETIME NULL`, `revoked_by_user_id INT UNSIGNED NULL`, `revoked_by_name VARCHAR(24) NULL`, `revoke_reason VARCHAR(160) NULL`, FK `fk_bans_revoked_by` (`ON DELETE RESTRICT ON UPDATE RESTRICT`), indeks `idx_bans_active_created`, `idx_bans_serial_active`, dan trigger **`trg_bans_no_delete`** (`BEFORE DELETE`). Cek ban di 3 titik: `OnPlayerConnect`, autentikasi akun (`OnAuthPasswordChecked`), dan saat karakter dimuat (`OnCharSelectedLoaded`).
3. **Tabel `player_warns`:** `id`, `user_id`, `char_id`, `admin_user_id`, `admin_name`, `reason`, `active`, `revoked_at`, `revoked_by_user_id`, `revoke_reason`, `created_at DATETIME`; semua FK `ON DELETE RESTRICT ON UPDATE RESTRICT`; trigger **`trg_player_warns_no_delete`** (`BEFORE DELETE`).
4. **Tabel `player_notes`:** `id`, `user_id`, `author_user_id`, `author_name`, `note`, `active`, `revoked_at`, `revoked_by_user_id`, `revoke_reason`, `created_at DATETIME`, `updated_at DATETIME`; semua FK `ON DELETE RESTRICT ON UPDATE RESTRICT`; trigger **`trg_player_notes_no_delete`** (`BEFORE DELETE`).
5. **Perluasan `characters` (Satu Sumber Waktu DB):** `jail_expires_at DATETIME NULL`, `jail_reason`, `jail_by_user_id`, `mute_expires_at DATETIME NULL`, `mute_reason`, `mute_by_user_id`; FK `ON DELETE RESTRICT ON UPDATE RESTRICT`. **DILARANG memakai `gettime()` Pawn**; penulisan pakai `DATE_ADD(NOW(), INTERVAL %d MINUTE)` (kolom lama `jail_until` disinkronkan dari `UNIX_TIMESTAMP(jail_expires_at)` di SQL) dan pembacaan sisa detik saat `OnCharSelectedLoaded` memakai `GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), jail_expires_at))` & `mute_expires_at`.

#### C. Rincian `003c3` (Irisan 5 — Tiket Report & Ask)
- Tabel `admin_reports` (`id`, `kind`, `reporter_user_id`, `reporter_char_id`, `target_char_id`, `message`, `status`, `handled_by_user_id`, `resolution_note`, `created_at DATETIME`, `closed_at DATETIME`), semua FK `ON DELETE RESTRICT ON UPDATE RESTRICT`, dan trigger **`trg_admin_reports_no_delete`** (`BEFORE DELETE`).

#### D. Hak `sampuser`, Penegakan Tanpa `DELETE` / `UPDATE audit_logs`, & Prosedur Retensi `root`
- **Fakta MariaDB:** `GRANT` tingkat tabel **tidak dapat mempersempit** `GRANT` tingkat database (`samp_cef_rp.*`) karena izin bersifat *additive*.
- **Penegakan Nyata 3 Lapis:**
  1. `sampuser` tetap tanpa hak DDL (`CREATE`, `ALTER`, `DROP`, `TRIGGER`, `GRANT`).
  2. **Kebijakan Kode + Uji Statis (`A-20` & `A-23`):** `git grep` di seluruh `server/src/` wajib **0 baris** untuk `DELETE FROM (bans|player_warns|player_notes|admin_reports|audit_logs)` **dan** **0 baris** untuk `UPDATE audit_logs`. Unban/cabut warn/arsip note selalu memakai `UPDATE ... SET active=0, revoked_at=NOW(), revoked_by_user_id=..., revoke_reason=...`.
  3. **Trigger Mesin DB (`BEFORE DELETE` pada 5 tabel + `BEFORE UPDATE` pada `audit_logs`) + FK `RESTRICT`:** Setiap percobaan `DELETE` pada 5 tabel tersebut atau `UPDATE` pada `audit_logs` ditolak MariaDB (`SQLSTATE 45000`), dan penghapusan induk `users`/`characters` ditolak InnoDB (`RESTRICT`) sehingga tidak dapat mem-bypass trigger.
- **Prosedur Pembersihan / Retensi Data Lama oleh `root`:**
  1. Backup database terlebih dahulu ke `D:\DB_BACKUPS` (di luar repositori).
  2. Ekspor/arsip baris lama yang akan dipangkas (`SELECT ... WHERE created_at < '<TANGGAL_BATAS>'`).
  3. Login MariaDB sebagai **`root`** saat maintenance window -> `DROP TRIGGER IF EXISTS trg_<tabel>_no_delete;` secara sadar *(untuk `audit_logs`, trigger `no_update` tetap terpasang)*.
  4. Jalankan `DELETE` bertahap berbatas tanggal retensi & `LIMIT`.
  5. Segera buat ulang trigger (`CREATE TRIGGER trg_<tabel>_no_delete ...`), verifikasi lewat `SHOW TRIGGERS LIKE '<tabel>';`, dan uji 1 `DELETE` dummy yang wajib gagal `SQLSTATE 45000`.

### 3.4 Tabel Pemetaan Level Lama (`0..7`) -> Level Baru (`0..5`) untuk Semua Command yang Diport

Tabel berikut memetakan seluruh **101 command admin lama** yang diport (termasuk command M1/Ekonomi yang dipertahankan selama transisi, command `port-inventory`, serta command Irisan 1–5) dari skala lama **`0..7`** ke skala baru **`0..5`**, ditambah **3 command pemain** (`/id`, `/report`, `/ask`).

| Command Lama | Level Lama (`0..7`) | Command / Fitur Baru | Level Baru (`0..5`) | Irisan | Perubahan Level & Alasan |
|---|---|---|---|---|---|
| `/admins` | Pemain (Lv 0) | /admins | Lv 0 (publik) | Irisan 1 | Sama (Lv 0 -> Lv 0, detail tambahan Lv 3+) |
| `/a` | Admin Lv 1+ (+Ex Start) | /a | Lv 1+ | Irisan 1 | Sama (Lv 1+ -> Lv 1+) |
| `/aduty` | Admin Lv 1+ | /aduty | Lv 1+ | Irisan 1 | Sama (Lv 1+ -> Lv 1+) |
| `/arevive` | Admin Lv 1+ (+Ex Start) | /revive | Lv 1+ | Irisan 1 (M1; +Heal Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/gethere` | Admin Lv 1+ (+Ex Start) | /gethere | Lv 1+ | Irisan 1 (M1 diperkeras; +Bring Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/goto` | Admin Lv 1+ (+Ex Start) | /goto | Lv 1+ | Irisan 1 (M1; +`/tx` Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/kick` | Admin Lv 1+ (+Ex Start) | /kick | Lv 1+ | Irisan 1 (M1 diperkeras) | Sama (Lv 1+ -> Lv 1+) |
| `/ahelp` | Admin Lv 2+ | /ahelp | Lv 1+ | Irisan 1 (M1 diperbarui) | Turun (Lv 2 -> Lv 1+): Helper wajib melihat daftar perintahnya sendiri |
| `/apm` | Admin Lv 2+ | /dm (alias `/apm`) | Lv 1+ | Irisan 1 (+`/tx` Ir. 2) | Turun (Lv 2 -> Lv 1+, disetujui pemilik): lihat §5.2 |
| `/ban` | Admin Lv 2+ (fitur penuh Lv 3+) | /ban | Lv 2+ (<=24 jam) / Lv 3+ (<=14 hari) / Lv 4+ (Permanen) | Irisan 1 (M1 diperbaiki; +`003c2` Ir. 3) | Diperketat (Lv 2 maks 10 hari -> maks 24 jam; permanen Lv 3 -> Lv 4+) |
| `/sethbe` | Admin Lv 3+ | /setneeds | Lv 2+ | Irisan 1 (M1 dipertahankan) | Turun (Lv 3 -> Lv 2+): digabung ke `/setneeds` |
| `/sethp` | Admin Lv 3+ | /sethp | Lv 2+ | Irisan 1 (M1 diperkeras) | Turun (Lv 3 -> Lv 2+): selaras wewenang Moderator saat ini |
| `/setstress` | Admin Lv 3+ | /setneeds | Lv 2+ | Irisan 1 (M1 dipertahankan) | Turun (Lv 3 -> Lv 2+): digabung ke `/setneeds` |
| `/takemoney` | Admin Lv 3+ | /givemoney (-) | Lv 5 (`users.role=5`) | Irisan 1 (digabung `/givemoney`) | Naik (Lv 3 -> Lv 5 `users.role=5`): digabung ke `/givemoney` |
| `/givemoney` | Admin Lv 6+ | /givemoney | Lv 5 (`users.role=5`) | Irisan 1 (M1 naik Lv 3 -> Lv 5) | Diperketat (Lv 6 lama / Lv 3 M1 -> Lv 5 `users.role=5`): kontrol inflasi & anti-RCON plaintext |
| `/setadmin` | Admin Lv 6+ | /makeadmin | Lv 5 (`users.role=5`) | Irisan 1 (M1 diperkeras) | Turun skala (Lv 6 -> Lv 5 `users.role=5`): puncak skala baru 0..5 |
| `/setmoney` | Admin Lv 6+ | /setmoney | Lv 5 (`users.role=5`) | Irisan 1 (M1 naik Lv 3 -> Lv 5) | Diperketat (Lv 6 lama / Lv 3 M1 -> Lv 5 `users.role=5`): kontrol inflasi & anti-RCON plaintext |
| `/gotoatm` | Admin Lv 3+ | /gotoatm | Lv 2+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 3 -> Lv 2+): navigasi inspeksi ATM |
| `/addatm` | Admin Lv 5+ | /addatm | Lv 4+ | Sudah ada (Ekonomi Ir. 1) | Turun skala (Lv 5 -> Lv 4+): Head Admin |
| `/removeatm` | Admin Lv 5+ | /delatm | Lv 4+ | Sudah ada (Ekonomi Ir. 1) | Turun skala (Lv 5 -> Lv 4+): Head Admin |
| `/resetinv` | Admin Lv 5+ | /clearinv | Lv 3+ | Menunggu `port-inventory` | Turun (Lv 5 -> Lv 3+): digabung ke `/clearinv` |
| `/addgudang` | Admin Lv 6+ | /addstorage | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/addwarung` | Admin Lv 6+ | /addshop | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/clearitems` | Admin Lv 6+ | /clearinv | Lv 3+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 3+): sesuai `port-inventory` |
| `/giveitem` | Admin Lv 6+ | /beriitem | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): sesuai M1/Irisan 2, menunggu verifikasi |
| `/gotogudang` | Admin Lv 6+ | /gotostorage | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): navigasi inspeksi loker |
| `/gotowarung` | Admin Lv 6+ | /gotoshop | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): navigasi inspeksi toko |
| `/removegudang` | Admin Lv 6+ | /delstorage | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/removewarung` | Admin Lv 6+ | /delshop | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/astats` | Admin Lv 1+ (+Ex Start) | /astats (dan `/tx` Info) | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/checknetwork` | Admin Lv 1+ | `/tx` Tab Dashboard | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/listafk` | Admin Lv 1+ (+Ex Start) | `/tx` Tab Players (filter) | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/onlinelist` | Admin Lv 1+ (+Ex Start) | `/tx` Tab Players | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/spec` | Admin Lv 1+ (+Ex Start) | /spec (dan `/tx` Spectate) | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/warning` | Admin Lv 1+ | /warn / `/dm` | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/freeze` | Admin Lv 2+ | /freeze (dan `/tx` Freeze) | Lv 1+ | Irisan 2 | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: menahan pelaku sementara menunggu Moderator |
| `/unfreeze` | Admin Lv 2+ | /unfreeze (dan `/tx` Unfreeze) | Lv 1+ | Irisan 2 | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: pasangan `/freeze` |
| `/warn` | Admin Lv 2+ | /warn (dan `/tx` Warn) | Lv 1+ | Irisan 2 (+`003c2` Ir. 3) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: selaras alur txAdmin |
| `/atoggle` | Admin Lv 6+ | `/tx` Pengaturan Notif | Lv 1+ | Irisan 2 | Turun (Lv 6 -> Lv 1+): preferensi pribadi tiap staff |
| `/panel` | Admin Lv 6+ (atau RCON) | /tx (alias `/ap`, `/admin`) | Lv 1+ | Irisan 2 | Turun (Lv 6 -> Lv 1+): panel berbasis matriks hak aksi, tiap tab/tombol disaring server |
| `/ajail` | Admin Lv 1+ | /ajail | Lv 1+ | Irisan 3 (`003c2`) | Sama (Lv 1+ -> Lv 1+) |
| `/aka` | Admin Lv 1+ | /aka | Lv 5 (`users.role=5`) | Irisan 3 (`003c2`) | Naik signifikan (Lv 1 -> Lv 5): privasi data korelasi akun |
| `/akaip` | Admin Lv 1+ | /akaip | Lv 5 (`users.role=5`) | Irisan 3 (`003c2`) | Naik signifikan (Lv 1 -> Lv 5): privasi data IP |
| `/checkucp` | Admin Lv 1+ (+Ex Start) | /checkakun | Lv 2+ | Irisan 3 (`003c2`) | Naik (Lv 1 -> Lv 2+) |
| `/getip` | Admin Lv 1+ (+Ex Start) | /getip (dan `/tx` IDs) | Lv 5 (`users.role=5`) | Irisan 3 (`003c2`) | Naik signifikan (Lv 1 -> Lv 5): privasi IP & serial GPCI |
| `/jail` | Admin Lv 1+ (+Ex Start) | /jail | Lv 2+ | Irisan 3 (`003c2`) | Naik (Lv 1 -> Lv 2+) [KEPUTUSAN]: pemenjaraan karakter mengganggu RP penuh |
| `/ostats` | Admin Lv 1+ (+Ex Start) | /ostats | Lv 2+ | Irisan 3 (`003c2`) | Naik (Lv 1 -> Lv 2+) |
| `/unjail` | Admin Lv 1+ (+Ex Start) | /unjail | Lv 2+ | Irisan 3 (`003c2`) | Naik (Lv 1 -> Lv 2+): pasangan `/jail` |
| `/awarn` | Admin Lv 2+ | /awarn (dan `/tx` History) | Lv 1+ | Irisan 3 (`003c2`) | Turun (Lv 2 -> Lv 1+): Helper perlu melihat riwayat warn |
| `/banip` | Admin Lv 2+ | /banip | Lv 4+ | Irisan 3 (`003c2`) | Naik (Lv 2 -> Lv 4+): ban IP berisiko CGNAT/warnet |
| `/mute` | Admin Lv 2+ | /mute | Lv 1+ | Irisan 3 (`003c2`) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: spam chat ringan (Lv 1 maks 60m) |
| `/ojail` | Admin Lv 2+ | /ojail | Lv 2+ | Irisan 3 (`003c2`) | Sama (Lv 2+ -> Lv 2+) |
| `/owarn` | Admin Lv 2+ | /owarn | Lv 2+ | Irisan 3 (`003c2`) | Sama (Lv 2+ -> Lv 2+) |
| `/unban` | Admin Lv 2+ | /unban (dan `/tx` Daftar Ban) | Lv 2+ (ban sendiri) / Lv 3+ (semua) | Irisan 3 (`003c2`) | Sama/diperketat (Lv 2+ ban sendiri / Lv 3+ semua ban) |
| `/unbanip` | Admin Lv 2+ | /unbanip | Lv 4+ | Irisan 3 (`003c2`) | Naik (Lv 2 -> Lv 4+): pasangan `/banip` |
| `/unmute` | Admin Lv 2+ | /unmute | Lv 1+ | Irisan 3 (`003c2`) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: pasangan `/mute` |
| `/unwarn` | Admin Lv 2+ | /unwarn | Lv 2+ | Irisan 3 (`003c2`) | Sama (Lv 2+ -> Lv 2+) |
| `/blockucp` | Admin Lv 3+ | /ban / `/oban` | Lv 2+..Lv 4+ | Irisan 3 (`003c2`) | Selaras batas durasi `/ban` baru |
| `/oban` | Admin Lv 3+ | /oban | Lv 3+ (<=14 hari) / Lv 4+ (Permanen) | Irisan 3 (`003c2`) | Diperketat (Lv 3 maks 14 hari; permanen naik ke Lv 4+) |
| `/clearwarn` | Admin Lv 6+ | /clearwarn | Lv 4+ | Irisan 3 (`003c2`) | Turun skala (Lv 6 -> Lv 4+): Head Admin |
| `/dveh` | Admin Lv 1+ (+Ex Start) | `/tx` Delete Vehicle (dikendarai) | Lv 2+ | Irisan 4 | Naik (Lv 1 -> Lv 2+): cegah penghapusan tak sengaja oleh Helper |
| `/gotols` | Admin Lv 1+ (+Ex Start) | /gotols | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/gotosf` | Admin Lv 1+ (+Ex Start) | /gotosf | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/ntag` | Admin Lv 1+ (+Ex Start) | `/tx` Toggle Player IDs | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/sendto` | Admin Lv 1+ (+Ex Start) | /sendto | Lv 2+ | Irisan 4 | Naik (Lv 1 -> Lv 2+) |
| `/tpm` | Admin Lv 1+ (+Ex Start) | OnPlayerClickMap (`/tx` Waypoint) | Lv 1+ (wajib duty) | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/ann` | Admin Lv 2+ | /ann (dan `/tx` Tab Main) | Lv 2+ | Irisan 4 | Sama (Lv 2+ -> Lv 2+) |
| `/areviveall` | Admin Lv 2+ | /healall (dan `/tx` Heal All) | Lv 4+ | Irisan 4 | Naik (Lv 2 -> Lv 4+): aksi massal ke seluruh server |
| `/respawnrad` | Admin Lv 2+ | `/tx` Clear Area (kendaraan kosong) | Lv 3+ | Irisan 4 | Naik (Lv 2 -> Lv 3+): aksi area berdampak banyak kendaraan |
| `/sendtoplayer` | Admin Lv 2+ | /sendtoplayer | Lv 2+ | Irisan 4 | Sama (Lv 2+ -> Lv 2+) |
| `/togooc` | Admin Lv 2+ | /togooc | Lv 2+ | Irisan 4 | Sama (Lv 2+ -> Lv 2+) |
| `/afix` | Admin Lv 3+ | `/tx` Fix Vehicle (dikendarai) | Lv 2+ | Irisan 4 | Turun (Lv 3 -> Lv 2+): kendaraan yang sedang dikendarai |
| `/annp` | Admin Lv 3+ | /annp | Lv 2+ | Irisan 4 | Turun (Lv 3 -> Lv 2+): selaras `/ann` |
| `/sethpall` | Admin Lv 3+ | /healall | Lv 4+ | Irisan 4 | Naik (Lv 3 -> Lv 4+): aksi massal |
| `/clearallchat` | Admin Lv 4+ | /clearallchat | Lv 3+ | Irisan 4 | Turun skala (Lv 4 -> Lv 3+) |
| `/gotoco` | Admin Lv 4+ | /gotoco (dan `/tx` Coords) | Lv 2+ | Irisan 4 | Turun (Lv 4 -> Lv 2+): koordinat teleport Moderator+ |
| `/settime` | Admin Lv 4+ | /settime | Lv 3+ | Irisan 4 | Turun skala (Lv 4 -> Lv 3+) |
| `/setweather` | Admin Lv 4+ | /setweather | Lv 3+ | Irisan 4 | Turun skala (Lv 4 -> Lv 3+) |
| `/gmessage` | Admin Lv 5+ | /ann (banner global) | Lv 2+ | Irisan 4 | Turun (Lv 5 -> Lv 2+): disatukan dengan `/ann` |
| `/ans` | Admin Lv 1+ (+Ex Start) | /ans | Lv 1+ | Irisan 5 (`003c3`) | Sama (Lv 1+ -> Lv 1+) |
| `/ar` | Admin Lv 1+ (+Ex Start) | /ar | Lv 1+ | Irisan 5 (`003c3`) | Sama (Lv 1+ -> Lv 1+) |
| `/asks` | Admin Lv 1+ (+Ex Start) | /asks (dan `/tx` Tiket) | Lv 1+ | Irisan 5 (`003c3`) | Sama (Lv 1+ -> Lv 1+) |
| `/fixes` | Admin Lv 1+ (+Ex Start) | /fixes | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/near` | Admin Lv 1+ | /near | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/reports` | Admin Lv 1+ (+Ex Start) | /reports (dan `/tx` Tiket) | Lv 1+ | Irisan 5 (`003c3`) | Sama (Lv 1+ -> Lv 1+) |
| `/setint` | Admin Lv 1+ | /setint | Lv 2+ | Irisan 5 | Naik (Lv 1 -> Lv 2+) |
| `/setvw` | Admin Lv 1+ | /setvw | Lv 2+ | Irisan 5 | Naik (Lv 1 -> Lv 2+) |
| `/slap` | Admin Lv 1+ (+Ex Start) | /slap | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/ahide` | Admin Lv 3+ | /ahide | Lv 3+ | Irisan 5 | Sama (Lv 3+ -> Lv 3+) |
| `/changegender` | Admin Lv 3+ | /changegender | Lv 3+ | Irisan 5 | Sama (Lv 3+ -> Lv 3+) |
| `/clearask` | Admin Lv 3+ | /clearask | Lv 3+ | Irisan 5 (`003c3`) | Sama (Lv 3+ -> Lv 3+) |
| `/clearreports` | Admin Lv 3+ | /clearreports | Lv 3+ | Irisan 5 (`003c3`) | Sama (Lv 3+ -> Lv 3+) |
| `/setam` | Admin Lv 3+ | /setarmour | Lv 2+ | Irisan 5 | Turun (Lv 3 -> Lv 2+) |
| `/schedulemt` | Admin Lv 4+ | /schedulemt | Lv 4+ | Irisan 5 | Sama (Lv 4+ -> Lv 4+) |
| `/setlevel` | Admin Lv 4+ | /setlevel | Lv 4+ | Irisan 5 | Sama (Lv 4+ -> Lv 4+) |
| `/setskin` | Admin Lv 4+ | /setskin | Lv 2+ | Irisan 5 | Turun (Lv 4 -> Lv 2+) |
| `/noclip` | Admin Lv 5+ | /noclip (dan `/tx` Mode NoClip) | Lv 3+ (wajib duty) | Irisan 5 | Turun skala (Lv 5 -> Lv 3+): Senior Admin on-duty |
| `/setbankmoney` | Admin Lv 5+ | /setbankmoney | Lv 5 (`users.role=5`) | Irisan 5 | Sama skala puncak (Lv 5 lama -> Lv 5 `users.role=5`) |
| `/achangename` | Admin Lv 6+ | /achangename | Lv 4+ | Irisan 5 | Turun skala (Lv 6 -> Lv 4+) |
| `/stafflist` | Admin Lv 6+ | /stafflist | Lv 3+ | Irisan 5 | Turun skala (Lv 6 -> Lv 3+) |
| `/aresign` | Admin Lv 7+ | /makeadmin 0 (offline) | Lv 5 (`users.role=5`) | Irisan 5 | Turun skala (Lv 7 -> Lv 5 `users.role=5`) |
| `/ask` | Pemain (Lv 0) | /ask | Lv 0 (Pemain) | Irisan 5 (`003c3`) | Sama (Lv 0 -> Lv 0): perintah pemain umum |
| `/id` | Pemain (Lv 0) | /id | Lv 0 (Pemain) | Irisan 5 | Sama (Lv 0 -> Lv 0): perintah pemain umum |
| `/report` | Pemain (Lv 0) | /report | Lv 0 (Pemain) | Irisan 5 (`003c3`) | Sama (Lv 0 -> Lv 0): perintah pemain umum |

---

## 4. Pemetaan Fitur txAdmin (`docs/reference/txadmin-menu.md`) -> open.mp / SA-MP

> **Audit File Referensi:** [`docs/reference/txadmin-menu.md`](../reference/txadmin-menu.md) terverifikasi hanya berisi daftar ringkas fitur menu in-game txAdmin dalam bahasa Indonesia (`96` baris; **0 baris kode dan 0 salinan teks berhak cipta**).

### 4.1 Tabel Pemetaan Lengkap Setiap Fitur Referensi txAdmin

| No | Tab / Bagian txAdmin | Fitur Referensi txAdmin | Padanan Teknis open.mp / SA-MP | Bisa / Tidak | Risiko Utama | Irisan Pengerjaan |
|---:|---|---|---|---|---|---|
| 1 | Pembukaan Menu | Perintah `/tx` & keybind FiveM | Perintah **`/tx`** (alias **`/ap`**, **`/admin`**) membuka `BROWSER_ID_ADMIN` (CEF). Keybind global bebas ala FiveM tidak native di SA-MP. | **Bisa (`/tx`, `/ap`, `/admin`)**; keybind bebas **Tidak native** | Konflik tombol aksi GTA bila memaksa keybind `OnPlayerKeyStateChange` | **Irisan 2** |
| 2 | Tab Main — Player Mode | **Normal** (matikan NoClip, God Mode, Super Jump) | Reset `pAdminGodMode = false`, hentikan NoClip bila aktif, pulihkan `SetPlayerHealth(playerid, 100.0)` normal. | **Bisa** | Lupa pulihkan HP dari godmode saat kembali normal/off-duty | **Irisan 4** *(reset NoClip di Ir. 5)* |
| 3 | Tab Main — Player Mode | **NoClip** (terbang menembus dinding & invisible) | Kamera terbang kustom (`AttachCameraToPlayerObject` + baca arah WASD/mouse) + flag `pAdminNoClip` terpisah dari spectate. | **Bisa (implementasi kustom)** | Desync posisi, false-positive anti-cheat, konflik dengan spectate/charselect | **Irisan 5** *(irisan terpisah di akhir)* |
| 4 | Tab Main — Player Mode | **God Mode** (kebal segala damage) | Flag `pAdminGodMode` + guard `OnPlayerTakeDamage` / HP terjaga (hanya saat on-duty; otomatis mati saat off-duty atau level turun). | **Bisa** | Penyalahgunaan saat RP -> wajib on-duty + badge `[GOD]` + log | **Irisan 4** |
| 5 | Tab Main — Player Mode | **Super Jump** (tinggi lompatan & kecepatan lari drastis) | Tidak ada modifier lompat/lari native di SA-MP; hack `SetPlayerVelocity` konflik dengan anti-cheat. | **Tidak (native) -> Ditunda / Dibuang** | Desync & false-positive anti-cheat airbreak/speedhack | **Dibuang / Ditunda** |
| 6 | Tab Main — Teleport | **Teleport to Waypoint** | Callback **`OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)`** (khusus admin on-duty / toggle waypoint aktif) -> simpan posisi `Teleport Back` -> `SetPlayerPosFindZ`. | **Bisa** | `fZ` dari peta bisa `0.0` di area belum ter-stream -> pakai `SetPlayerPosFindZ` + guard Z | **Irisan 4** |
| 7 | Tab Main — Teleport | **Teleport to Coords** (`X, Y, Z`) | Input `X, Y, Z` (+ `Int`, `VW`) di Tab `Main` & `/gotoco`; validasi batas koordinat map, simpan posisi `Teleport Back`, `SetPlayerPos`. | **Bisa** | Koordinat ekstrem jatuh ke void -> validasi rentang di server | **Irisan 4** |
| 8 | Tab Main — Teleport | **Teleport Back** | Simpan snapshot posisi terakhir (`pLastTpX/Y/Z/A/Int/VW`) setiap teleport admin -> kembalikan ke lokasi sebelumnya. | **Bisa** | Belum ada riwayat teleport -> tampilkan pesan informatif | **Irisan 4** |
| 9 | Tab Main — Vehicle | **Spawn Vehicle** | Membutuhkan manajemen slot, ownership, cleanup, dan bahan bakar dari modul kendaraan resmi. | **Ditunda** *(sampai modul kendaraan)* | Kebocoran slot kendaraan & tabrakan dengan modul kendaraan kelak | **Ditunda** *(menunggu modul kendaraan)* |
| 10 | Tab Main — Vehicle | **Fix Vehicle** | `RepairVehicle(vid)` + `SetVehicleHealth(vid, 1000.0)` **khusus kendaraan yang sedang dikendarai admin**. | **Bisa (kendaraan dikendarai)** | Penyalahgunaan saat RP -> catat ke `audit_logs` | **Irisan 4** |
| 11 | Tab Main — Vehicle | **Delete Vehicle** | `DestroyVehicle(vid)` **khusus kendaraan yang sedang dikendarai admin** (pastikan tidak ada penumpang lain). | **Bisa (terbatas kendaraan dikendarai)** | Menghapus kendaraan yang ditumpangi pemain lain -> cek penumpang & log | **Irisan 4** |
| 12 | Tab Main — Vehicle | **Boost Vehicle** | `SetVehicleVelocity` multiplier pada kendaraan. | **Ditunda / Dibuang** | Memicu anti-cheat speedhack & tidak esensial untuk moderasi | **Dibuang / Ditunda** |
| 13 | Tab Main — Heal | **Heal Self** | Menjalankan alur `/revive` ke diri sendiri (HP 100, needs pulih, cabut knockdown, sinkron HUD + log). | **Bisa** | Abuse saat konflik RP -> catat `audit_logs` | **Irisan 1** (`/revive`) + **Irisan 4** (Tab Main) |
| 14 | Tab Main — Heal | **Heal All Players** | Pulihkan seluruh pemain `pLoggedIn` + sinkron HUD; **aksi destruktif Lv 4+**: re-check `users.role` DB async, alasan wajib >= 10 karakter, konfirmasi 2 langkah, cooldown 60 detik, log. | **Bisa** | Mengganggu skenario RP seluruh server -> wajib 4 kontrol destruktif + re-check DB | **Irisan 4** |
| 15 | Tab Main — Server & World | **Send Announcement** | Broadcast global (chat + banner toast CEF) via `/ann` & Tab `Main`/`Pengumuman`, sanitasi teks, konfirmasi 2 langkah, cooldown 10 detik, log. | **Bisa** | Spam / injeksi kode tilde `~x~` -> sanitasi ketat & rate limit | **Irisan 4** |
| 16 | Tab Main — Server & World | **Clear Area** | **Hanya menghapus kendaraan kosong** (0 driver & 0 penumpang) dalam radius <= 100m; di SA-MP tidak ada NPC traffic bebas & mapping permanen tidak disentuh. | **Bisa (hanya kendaraan kosong)** | Salah hapus kendaraan aktif -> cek penumpang, radius <= 100m, alasan >= 10 karakter, konfirmasi 2 langkah, cooldown 30 detik | **Irisan 4** |
| 17 | Tab Main — Server & World | **Toggle Player IDs** | Label melayang 3D (ID, nama, status) khusus untuk admin on-duty (`pAdminSeeIds`, jarak dibatasi <= 40m). | **Bisa** | Potensi metagaming tembus dinding -> wajib on-duty, jarak terbatas, log | **Irisan 4** |
| 18 | Tab Main — Server & World | **Copy Coords** | Tampilkan teks koordinat terformat (`X, Y, Z, A, Int, VW`) di panel CEF; tombol salin clipboard **hanya diaktifkan jika terbukti jalan di CEF in-game**. | **Bisa (tampil teks pasti; tombol salin bersyarat uji CEF)** | Clipboard API WebView CEF sering dibatasi -> teks selectable sebagai standar | **Irisan 4** |
| 19 | Tab Players — Daftar | **Daftar Pemain + Search + Sort** (ID, Nama, Jarak, Playtime) | Snapshot online dari server (termasuk `distance` & `playtimeSec`, tanpa IP/serial); Search (ID/Nama/Akun), Sort (`ID`, `Nama`, `Jarak`, `Playtime`), Filter chip. | **Bisa** | Payload besar jika > 100 pemain -> ringkas JSON & rate limit 1/detik | **Irisan 2** |
| 20 | Tab Players — Actions | **Go To** & **Bring** | Alur `/goto` & `/gethere` (Int + VW + posisi + simpan `Teleport Back`); `Bring` cek hierarki ketat & cegah tarik pemain jailed. | **Bisa** | Tarik pemain keluar penjara -> cek status jail & hierarki | **Irisan 2** |
| 21 | Tab Players — Actions | **Spectate** | Flag terpisah **`pAdminSpectating`** (terisolasi penuh dari jalur charselect!), simpan/pulihkan Pos/Int/VW/HP/Armour, tangani target DC/switchchar. | **Bisa (wajib isolasi ketat)** | Merusak `pLoggedIn`/`pSpawned` atau alur `/gantikarakter` bila bercampur charselect | **Irisan 2** |
| 22 | Tab Players — Actions | **Freeze / Unfreeze** | `TogglePlayerControllable(targetid, 0/1)` + flag `pAdminFrozen`; cek hierarki ketat & log. | **Bisa** | Target tetap beku jika admin DC -> tampilkan badge `[FREEZE]` agar admin lain bisa unfreeze | **Irisan 2** |
| 23 | Tab Players — Actions | **Heal** | Alur `/revive` ke target + sinkron HUD + `audit_logs`. | **Bisa** | Abuse saat konflik RP -> log `audit_logs` | **Irisan 2** |
| 24 | Tab Players — Actions | **DM (Direct Message)** | Pesan pribadi resmi satu arah admin -> target (`/dm` / `/apm`, menembus toggle PM, tag `[ADMIN DM]`, **Lv 1**, rate limit 3 detik, `targetCharId`, wajib `audit_logs`). | **Bisa** | Spam / bocoran IC / salah target -> rate limit 3 detik, `targetCharId`, wajib `audit_logs` | **Irisan 1** (cmd) + **Irisan 2** (UI) |
| 25 | Tab Players — Actions | **Warn** | Alasan wajib >= 10 karakter + hierarki ketat -> Ir. 2 layar target & `audit_logs`; Ir. 3 (`003c2`) persisten di `player_warns` + `History`. | **Bisa** | Spam / alasan kosong -> validasi server >= 10 karakter | **Irisan 2** (aksi) + **Irisan 3** (`003c2`) |
| 26 | Tab Players — Actions | **Kick** | Alasan wajib >= 10 karakter + hierarki ketat + `audit_logs` + `Admin_ScheduleKick`. | **Bisa** | Slot reuse -> validasi `targetCharId` | **Irisan 1** (cmd) + **Irisan 2** (UI) |
| 27 | Tab Players — Actions *(tambahan server)* | **Mute / Jail / Give-Set Money / Set Admin / Item** | Mute & Jail (`DATETIME` waktu DB, Ir. 3); Give/Set Money **Lv 5 (`users.role = 5`)** + re-check DB async via `Econ_*` + batas nominal + alasan >= 10 karakter + konfirmasi 2 langkah (Ir. 2 UI); Set Admin **Lv 5 (`users.role = 5`)** + re-check DB (Ir. 2); Item terkunci **"Menunggu inventory terverifikasi"**. | **Bisa** *(Item menunggu inventory)* | Inflasi ekonomi -> kunci di `users.role = 5` + re-check DB + batas nominal + `Econ_*` API | **Irisan 2** (Money/Rank) & **Irisan 3** (Mute/Jail) |
| 28 | Tab Players — Info | **Playtime, Durasi Sesi, Join Date, Player Notes** | `characters.playtime_sec`, durasi sesi, `users.created_at`, serta **Player Notes** dari `player_notes` (`003c2`, soft-revoke tanpa `DELETE`). | **Bisa** | XSS pada isi note -> sanitasi & render `textContent` | **Irisan 2** (Info dasar) + **Irisan 3** (`003c2`) |
| 29 | Tab Players — IDs | **Identifiers** (padanan SA-MP) | `user_id`, `char_id`, `username`, `discord_id`, serta **IP & Serial `GPCI` HANYA untuk Lv 5 (`users.role = 5`) + re-check DB**, wajib log `view_identifiers` ke `audit_logs` tiap dilihat. | **Bisa (padanan SA-MP)** | Kebocoran data privasi IP/serial -> Lv 5 saja, audit wajib, larang di log umum/UI lain | **Irisan 3** (`003c2`) |
| 30 | Tab Players — History | **Riwayat Warn & Ban** | Gabungan kronologis `player_warns` + `bans` (`003c2`) milik `user_id` target. | **Bisa** | Query lambat -> gunakan indeks `(user_id, active, id)` | **Irisan 3** (`003c2`) |
| 31 | Tab Players — Ban | **Ban (Reason + Preset Durasi & Kustom)** | Alasan wajib >= 10 karakter + pilihan durasi utuh: **`2 jam`**, **`8 jam`**, **`1 hari`** (Lv 2 maks **24 jam**), **`2 hari`**, **`1 minggu`**, **`2 minggu`** (Lv 3 maks **14 hari**), **`Permanen`** & kustom > 14 hari (**Lv 4+** + re-check DB); ban **> 24 jam** wajib konfirmasi 2 langkah; `DATETIME` DB; cek connect, autentikasi, & char load. | **Bisa** | Salah ban / false-positive ban evasion -> hierarki, batas durasi per level, IP/serial hanya sinyal tambahan | **Irisan 3** (`003c2`) |
| 32 | Navigasi & Keybind | Panah, Enter, Tab, Backspace/Esc | Mouse penuh + shortcut keyboard di dalam jendela CEF (`Esc` tutup, `Tab` pindah tab, `Enter` kirim, panah di daftar). | **Bisa di dalam CEF** | Konflik input chat SA-MP -> `CEF_FocusBrowser(..., true)` | **Irisan 2** |

### 4.2 Sub-bagian Khusus "Yang Bisa dan Tidak Bisa" (Pegangan Teknis Kritis)

1. **Super Jump — Ditunda / Dibuang:** Tidak ada native SA-MP untuk tinggi lompatan/kecepatan lari; manipulasi velocity berbenturan dengan anti-cheat.
2. **NoClip — Irisan Terpisah di Akhir (Irisan 5):** Memerlukan kamera terbang kustom (`AttachCameraToPlayerObject` / pembacaan tombol gerakan), wajib on-duty, terpisah dari spectate, tanpa command debug terbuka (`/cameraposn`).
3. **Teleport Waypoint — `OnPlayerClickMap`:** Memakai `OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)` saat admin on-duty / toggle aktif, menyimpan posisi asal (`Teleport Back`), dan memakai `SetPlayerPosFindZ` + validasi Z aman.
4. **Clear Area — Hanya Kendaraan Kosong:** Hanya menghapus kendaraan kosong (0 penumpang/pengemudi) dalam radius <= 100m setelah konfirmasi 2 langkah & alasan >= 10 karakter; tidak menghapus NPC maupun objek mapping permanen.
5. **Copy Coords — Tampilkan Teks Dulu:** Menampilkan koordinat terformat siap-pilih di panel CEF; tombol salin otomatis hanya diaktifkan jika terbukti jalan pada `omp-cef` in-game saat uji Irisan 4.
6. **Spawn / Fix / Delete Vehicle:** **Spawn Vehicle ditunda** sampai modul kendaraan resmi dibangun. **Fix Vehicle** dan **Delete Vehicle** untuk **kendaraan yang sedang dikendarai** boleh masuk di **Irisan 4** (keduanya tercatat di `audit_logs`).
7. **Spectate Terisolasi Penuh dari Charselect (`pAdminSpectating`):**
   - Charselect saat ini memakai `TogglePlayerSpectating(playerid, true)` di `main.pwn:131,145` dan `char_system.inc:502`, lalu keluar via `Player_SpawnCharacter` (`player_data.inc:235`).
   - **Kontrak Wajib Spectate Admin:**
     - Gunakan flag terpisah `bool:pAdminSpectating`, `pAdminSpecTarget`, `bool:pAdminSpecRestoring`, dan snapshot `pAdminSpecOrigX/Y/Z/A`, `pAdminSpecOrigInt`, `pAdminSpecOrigVw`, `pAdminSpecOrigHp`, `pAdminSpecOrigArmour`.
     - **DILARANG** menyentuh `pCharSelectOpen`, memanggil `Player_ResetCharacterState`, atau mengubah `pLoggedIn` / `pSpawned` (keduanya **wajib tetap `true`**).
     - Saat berhenti spectate: `pAdminSpectating = false`, `pAdminSpecRestoring = true` -> `SetSpawnInfo` ke snapshot -> `TogglePlayerSpectating(adminid, false)` -> `OnPlayerSpawn` mendeteksi `pAdminSpecRestoring == true` untuk memulihkan persis Pos/Angle/Int/VW/HP/Armour/Kamera tanpa menyentuh HUD/inventory/needs.
     - `Player_Save(adminid)` menyimpan koordinat snapshot bila admin disconnect saat spectate; `CMD:gantikarakter` menolak saat `pAdminSpectating == true`; target `OnPlayerDisconnect` & target `/gantikarakter` memanggil `Admin_StopSpectatorsOf(targetid)`.
   - Diverifikasi khusus oleh **Kasus Uji Regresi Charselect (`A-21`)**.
8. **Identifiers (`IP` & Serial `GPCI`) — Hanya Level Tertinggi + Audit Wajib:** Hanya tersedia di sub-tab `IDs` (dan `/getip`, `/aka`, `/akaip`) bagi **Lv 5 (`users.role = 5`)** dengan re-check DB async, wajib menulis `audit_logs` (`admin_sec`, `view_identifiers`) setiap kali dibuka, dan dilarang tampil di log umum maupun UI lain.

---

## 5. Desain Panel `/tx`, Matriks Hak Aksi Terpusat, Keamanan & Privasi

### 5.1 Identitas Teknis, Pola Bridge, dan Struktur Tab `/tx`

- **Perintah Pembuka:** **`/tx`** (alias **`/ap`**, **`/admin`** -> `alias:tx("ap", "admin")`), syarat: `pLoggedIn && !pKnockedDown && Admin_HasActionPerm(playerid, ACT_OPEN_PANEL)`.
- **Konstanta `server/src/core/config.inc`:** `CEF_URL_ADMIN = "http://cef/rp_ui/pages/adminpanel/index.html"`, **`BROWSER_ID_ADMIN = 1008`** *(bebas konflik terhadap `BROWSER_ID_BANK = 1006` & `BROWSER_ID_SHOP = 1007`)*, layer `75`.
- **Tema 3D Glass Opsi A (`ui/src/pages/adminpanel/`):** `html, body` transparan, **maksimal 1 `backdrop-filter`** pada shell utama `.tx-shell`, **0 `innerHTML`** untuk data dinamis, pola event bridge identik dengan Bank/Inventory (server otoritatif penuh).
- **Struktur Tab Panel `/tx`:**
  1. **Tab `Main`** *(Ir. 4; NoClip di Ir. 5)*: Player Mode (`Normal`, `God Mode`, `NoClip`), Teleport (`Waypoint`, `Coords`, `Back`), Vehicle (`Fix`/`Delete` kendaraan dikendarai; `Spawn` terkunci *Menunggu modul kendaraan*), Heal (`Self`, `All`), World Tools (`Send Announcement`, `Clear Area` kendaraan kosong, `Toggle Player IDs`, `Copy Coords`).
  2. **Tab `Players`** *(Ir. 2; sub-tab penuh di Ir. 3)*: Daftar online + Search (ID/Nama/Akun) + Sort (`ID`, `Nama`, `Jarak`, `Playtime`) + Filter chip + **5 sub-tab ala txAdmin**: **`Actions`** (Go To, Bring, Freeze, Heal, DM, Kick, Warn, Spectate, Mute/Jail [Ir. 3], Money via `Econ_*` [Lv 5], Set Admin [Lv 5], Item terkunci *"Menunggu inventory terverifikasi"*), **`Info`** (Playtime, Sesi, Join Date, **Player Notes**), **`IDs`** (IP & Serial `GPCI` khusus Lv 5), **`History`** (Warn & Ban), **`Ban`** (preset **`2 jam`**, **`8 jam`**, **`1 hari`**, **`2 hari`**, **`1 minggu`**, **`2 minggu`**, **`Permanen`**, **`Kustom`**).
  3. **Tab `Dashboard`** *(Ir. 2)*: Online/max, admin duty, uptime/tickrate, status DB & `/txstats` *(fallback aman jika `port-inventory` belum merge)*, ringkasan 24 jam, 10 log terbaru.
  4. **Tab `Daftar Ban`** *(Ir. 3)*: Pencarian ban aktif/riwayat, unban soft-revoke (`UPDATE`).
  5. **Tab `Log Aksi`** *(Ir. 3)*: Viewer `audit_logs` + filter & paginasi *(tanpa IP/serial)*.
  6. **Tab `Pengumuman`** *(Ir. 4)*: Kirim & riwayat pengumuman global, terhubung cepat dari Tab `Main`.

### 5.2 Arti, Risiko, dan Keputusan Level Aksi `dm` (Direct Message Admin)

- **Arti:** Aksi `dm` (`/dm [id/nama] [pesan]`, alias `/apm`, serta tombol **DM** pada sub-tab `Actions`) mengirim pesan pribadi resmi **satu arah** dari admin ke layar/chat satu pemain target (menembus toggle PM pemain, berlabel jelas `[ADMIN DM]`). Dipakai untuk teguran halus OOC, arahan perbaikan RP, atau tindak lanjut laporan tanpa mengganggu pemain sekitar.
- **Risiko:**
  1. Penyalahgunaan untuk memberi bocoran informasi IC (*metagaming*) atau spam/intimidasi pesan ke pemain oleh staf baru.
  2. Salah sasaran akibat *slot reuse* jika target logout tepat sebelum pengiriman.
  3. Sulit diaudit bila terjadi keluhan penyalahgunaan wewenang oleh staf.
- **Mitigasi Wajib:** Validasi `targetCharId`, panjang pesan `5..160` karakter (sanitasi kontrol/newline), rate limit maks **1 DM / 3 detik** per admin, dan **100% DM dicatat ke `audit_logs`** (`category='admin'`, `action='admin_dm'`, menyimpan pelaku, target, dan ringkasan isi).
- **Keputusan Level:** **Lv 1 (Helper)** *(disetujui pemilik)*.

### 5.3 Matriks Hak Aksi Terpusat (`Aksi -> Level Minimal`) — Single Source of Truth

**Lokasi Konfigurasi:** Satu tabel terpusat pada **`server/src/admin/admin_config.inc`** (`enum E_ADMIN_ACTION` + array konstan `gAdminActionMinLevel[E_ADMIN_ACTION]`).
- **Otorisasi Server:** **SETIAP** command admin dan **SETIAP** callback event `admin:*` WAJIB memanggil pengecekan level dan **`Admin_HasActionPerm(playerid, action)`** yang membaca `gAdminActionMinLevel`.
- **UI Only (`capabilities`):** Fungsi `Admin_BuildCapabilitiesJson(playerid, ...)` membaca tabel yang sama untuk menentukan tab/tombol di CEF. `capabilities` **hanya untuk tampilan UI** dan **tidak pernah dipercaya server**.
- **Aturan Owner vs RCON & Re-Check DB Lv 4+:**
  - Jalur utama Owner adalah **`users.role = 5`** (akun terautentikasi DB). RCON **hanya jalur darurat host** (`rcon_password` tidak terenkripsi). Perintah sensitif **`/makeadmin`, `/setmoney`, `/givemoney`, dan `IDs`** **TIDAK BOLEH hanya mengandalkan RCON (`IsPlayerAdmin`)** — wajib `pAccountAuthed && pUserId > 0 && users.role == 5`!
  - Seluruh aksi destruktif **Lv 4+** (bertanda **`[RE-CHECK DB]`** di bawah) **WAJIB membaca ulang `SELECT role FROM users WHERE id = %d LIMIT 1` secara async** sebelum mengeksekusi mutasi.

| Kode Aksi (`E_ADMIN_ACTION`) | Aksi di `/tx` / Command | Level Min Baru (`0..5`) | Level Lama (`0..7`) | Beda? | Alasan & Batasan Khusus |
|---|---|---:|---:|---|---|
| `ACT_OPEN_PANEL` | Buka panel `/tx` (`/ap`, `/admin`) | **1** | 6 (`/panel`) | **`[BERBEDA]`** | Panel baru berbasis matriks; setiap aksi divalidasi server per level. |
| `ACT_ADUTY` | Toggle On/Off Duty (`/aduty`) | **1** | 1 | Sama | Syarat wajib untuk God Mode, Waypoint, Player IDs, NoClip. |
| `ACT_ADMIN_CHAT` | Chat staff internal (`/a`) | **1** | 1 | Sama | — |
| `ACT_VIEW_DASHBOARD` | Lihat Tab `Dashboard` | **1** | 1 (`/checknetwork`) | Sama | Baca-saja. |
| `ACT_VIEW_PLAYERS` | Lihat Tab `Players`, Search, Sort, Info dasar | **1** | 1 (`/onlinelist`, `/astats`) | Sama | Tanpa IP/serial. |
| `ACT_GOTO` | `Go To` (`/goto`, `/gotols`, `/gotosf`) | **1** | 1 | Sama | — |
| `ACT_BRING` | `Bring` (`/gethere`) | **1** | 1 | Sama | Hierarki ketat `>` & cegah tarik pemain jailed. |
| `ACT_SPECTATE` | `Spectate` (`/spec`, `pAdminSpectating`) | **1** | 1 | Sama | Terisolasi dari charselect; catat log. |
| `ACT_HEAL_PLAYER` | `Heal` / `Revive` target (`/revive`) | **1** | 1 (`/arevive`) | Sama | Catat `audit_logs`. |
| `ACT_HEAL_SELF` | `Heal Self` (Tab `Main`) | **1** | 1 (`/arevive me`) | Sama | Catat `audit_logs`. |
| `ACT_DM_PLAYER` | `DM` target (`/dm`, alias `/apm`) | **1** | 2 (`/apm`) | **`[BERBEDA]`** | Disetujui Lv 1 (§5.2): rate limit 3 detik, `targetCharId`, wajib `audit_logs`. |
| `ACT_FREEZE` | `Freeze / Unfreeze` (`/freeze`, `/unfreeze`) | **1** | 2 | **`[BERBEDA]`** | Helper menahan pelaku sementara menunggu Moderator; hierarki ketat. |
| `ACT_WARN` | `Warn` target (`/warn`) | **1** | 2 | **`[BERBEDA]`** | Alasan wajib >= 10 karakter + hierarki ketat; selaras alur txAdmin. |
| `ACT_MUTE` | `Mute / Unmute` (`/mute`, `/unmute`) | **1** | 2 | **`[BERBEDA]`** | Alasan wajib >= 10 karakter, waktu DB; Lv 1 maks **60 menit**, Lv 2+ maks **24 jam** (1440 menit). |
| `ACT_KICK` | `Kick` target (`/kick`) | **1** | 1 | Sama | Alasan wajib >= 10 karakter + hierarki ketat. |
| `ACT_VIEW_HISTORY` | Sub-tab `History` (Warn & Ban) | **1** | 2 (`/awarn`) | **`[BERBEDA]`** | Helper melihat rekam jejak sebelum warn/kick. |
| `ACT_NOTES_VIEW_ADD` | Lihat & tambah `Player Notes` (Sub-tab `Info`) | **1** | *(baru)* | Baru | Arsip note butuh Lv 3+ (`UPDATE` soft-revoke). |
| `ACT_TOGGLE_IDS` | `Toggle Player IDs` (Tab `Main`) | **1** | 1 (`/ntag`) | Sama | Wajib on-duty, jarak <= 40m, log. |
| `ACT_TP_WAYPOINT` | `Teleport to Waypoint` (`OnPlayerClickMap`) | **1** | 1 (`/tpm`) | Sama | Wajib on-duty + simpan posisi `Teleport Back`. |
| `ACT_COPY_COORDS` | `Copy Coords` (tampil koordinat di Tab `Main`) | **1** | *(baru)* | Baru | Read-only koordinat sendiri. |
| `ACT_REPORTS_HANDLE` | Tangani `/reports`, `/ar`, `/asks`, `/ans` (Ir. 5) | **1** | 1 | Sama | — |
| `ACT_JAIL` | `Jail / Unjail` (`/jail`, `/unjail`, `/ojail`) | **2** | 1 (`/jail`), 2 (`/ojail`) | **`[BERBEDA]`** | Alasan wajib >= 10 karakter, waktu DB, hierarki ketat; mulai Moderator. |
| `ACT_UNWARN` | Cabut 1 warn aktif (`/unwarn`) | **2** | 2 | Sama | `UPDATE` soft-revoke + alasan >= 10 karakter. |
| `ACT_BAN_24H` | `Ban` sementara **maks 24 jam** (`2 jam`, `8 jam`, `1 hari`) | **2** | 2 (maks 10 hari) | **`[BERBEDA]`** | Moderator maks **24 jam**; alasan wajib >= 10 karakter + hierarki ketat. |
| `ACT_UNBAN_OWN` | `Unban` atas ban sendiri / level di bawahnya | **2** | 2 | Sama | `UPDATE` soft-revoke + alasan >= 10 karakter. |
| `ACT_VIEW_BANS` | Lihat Tab `Daftar Ban` | **2** | 2 | Sama | Tanpa IP/serial bagi Lv < 5. |
| `ACT_VIEW_LOGS` | Lihat Tab `Log Aksi` (`admin` & `economy`) | **2** | *(baru)* | Baru | `admin_sec` dikunci untuk Lv 4+. |
| `ACT_ANNOUNCE` | `Send Announcement` (`/ann`, Tab `Main`/`Pengumuman`) | **2** | 2 (`/ann`), 5 (`/gmessage`) | Sama | Rate limit 10 detik + konfirmasi 2 langkah + log. |
| `ACT_TP_COORDS` | `Teleport to Coords` (`/gotoco`) & `Teleport Back` | **2** | 4 (`/gotoco`) | **`[BERBEDA]`** | Koordinat teleport Moderator+. |
| `ACT_SET_HP_NEEDS` | `/sethp`, `/setneeds`, `/setarmour`, `/setskin`, `/setint`, `/setvw` | **2** | 1–4 | **`[BERBEDA]`** | Diseragamkan di Moderator (selaras `admin_cmds.inc`). |
| `ACT_GOD_MODE` | `God Mode` (Tab `Main`) | **2** | 1 (`/aduty` auto-god) | **`[BERBEDA]`** | Dipisah dari `/aduty` biasa; wajib on-duty + badge `[GOD]`. |
| `ACT_VEH_FIX_DEL` | `Fix Vehicle` & `Delete Vehicle` (kendaraan dikendarai) | **2** | 3 (`/afix`), 1 (`/dveh`) | **`[BERBEDA]`** | Khusus kendaraan yang sedang dikendarai admin (Ir. 4). |
| `ACT_BAN_14D` | `Ban` sementara **maks 14 hari** (`2 hari`, `1 minggu`, `2 minggu`, `/oban` <= 14 hari) | **3** | 3 (permanen) | **`[BERBEDA]`** | Senior Admin maks **14 hari**; ban **> 24 jam WAJIB konfirmasi 2 langkah** + alasan >= 10 karakter. |
| `ACT_UNBAN_ANY` | `Unban` seluruh ban aktif | **3** | 2 | **`[BERBEDA]`** | Mencabut ban buatan admin lain mulai Senior Admin; `UPDATE` soft-revoke + alasan >= 10 karakter. |
| `ACT_CLEAR_AREA` | `Clear Area` (kendaraan kosong <= 100m) | **3** | 2 (`/respawnrad`) | **`[BERBEDA]`** | Aksi destruktif area: alasan >= 10 karakter, konfirmasi 2 langkah, cooldown 30 detik, log. |
| `ACT_AHIDE_STAFF` | `/ahide`, `/stafflist`, arsip `Player Notes`, `/clearallchat`, `/settime`, `/setweather` | **3** | 3–6 | **`[BERBEDA]`** | Disesuaikan skala 0..5. |
| `ACT_NOCLIP` | `NoClip` (`/noclip`, Ir. 5) | **3** | 5 | **`[BERBEDA]`** | Skala 0..5 (Senior Admin on-duty); irisan terakhir. |
| `ACT_BAN_PERM` | **Ban permanen**, ban > 14 hari, `/oban` permanen, `/banip`, `/unbanip` **`[RE-CHECK DB]`** | **4** | 3 (`/ban`), 2 (`/banip`) | **`[BERBEDA]`** | Head Admin (Lv 4+): **wajib baca ulang `users.role` dari DB (async)**, konfirmasi 2 langkah, alasan >= 10 karakter. |
| `ACT_HEAL_ALL` | `Heal All Players` (`/healall`, Tab `Main`) **`[RE-CHECK DB]`** | **4** | 2 (`/areviveall`), 3 (`/sethpall`) | **`[BERBEDA]`** | **Aksi destruktif massal:** Head Admin+, **re-check DB async**, alasan >= 10 karakter, konfirmasi 2 langkah, cooldown 60 detik, log. |
| `ACT_VIEW_SEC_LOGS` | Lihat log keamanan (`category='admin_sec'`) | **4** | *(baru)* | Baru | Audit bypass, hierarki, `db_role_mismatch`, & akses identifiers. |
| `ACT_CLEAR_WARN_TOOLS` | `/clearwarn`, `/achangename`, `/setlevel`, `/schedulemt` **`[RE-CHECK DB]`** | **4** | 4–6 | **`[BERBEDA]`** | Aksi berdampak tinggi di Head Admin+ + **re-check DB async**. |
| `ACT_MONEY_ADJUST` | **`/setmoney` & `/givemoney`** (WAJIB via `Econ_*` API) **`[RE-CHECK DB]`** | **5** *(`users.role = 5`)* | 6 (lama) / 3 (M1) | **`[BERBEDA]`** | **Wajib akun `users.role = 5` + re-check DB async (bukan RCON polos!)**: batas nominal (`givemoney` `±$10.000.000`, `setmoney` `$0..$50.000.000`), alasan >= 10 karakter, konfirmasi 2 langkah, cooldown 5 detik, 100% lewat `Econ_AdminSetCash`/`Econ_AdminGiveCash`. |
| `ACT_VIEW_IDENTIFIERS` | Sub-tab **`IDs`** (IP & Serial `GPCI`) + `/getip`, `/aka`, `/akaip` **`[RE-CHECK DB]`** | **5** *(`users.role = 5`)* | 1 | **`[BERBEDA]`** | Wajib akun `users.role = 5` + **re-check DB async** + WAJIB catat `view_identifiers` ke `audit_logs` tiap dilihat. |
| `ACT_SET_ADMIN` | `/makeadmin` & Set Level Admin di `/tx` **`[RE-CHECK DB]`** | **5** *(`users.role = 5`)* | 6 (`/setadmin`) | **`[BERBEDA]`** | **Wajib akun `users.role = 5` + re-check DB async (bukan RCON polos!)**: Owner Lv 5 mengatur `0..4`, alasan >= 10 karakter + konfirmasi 2 langkah + `Admin_OnLevelChanged`. *(Pembuatan Owner baru hanya via `root` SQL bootstrap!)* |
| `ACT_ITEM_PANEL` | Aksi Item (`Give Item` / `Clear Inv`) di `/tx` | **Terkunci** | 6 | — | **Menunggu inventory terverifikasi** (`clearinv` kelak wajib 4 kontrol aksi destruktif). |

### 5.4 Kontrol Wajib Aksi Destruktif, Re-Check DB Lv 4+, & Penutupan Otomatis

#### A. Standar 4 Kontrol Wajib pada Seluruh Aksi Destruktif
Setiap aksi destruktif WAJIB memenuhi keempat pagar berikut (+ re-check DB async untuk Lv 4+):

| Aksi Destruktif | Level Min & Re-Check DB | Batas Laju (Rate Limit) | Alasan Wajib | Konfirmasi 2 Langkah | Baris `audit_logs` Wajib |
|---|---|---|---|---|---|
| **Ban (`<= 24 jam` / `<= 14 hari` / Permanen)** | Lv 2 / 3 / 4+ *(Lv 4+ re-check DB)* | 1 aksi / 3 detik | **Min 10 karakter** (maks 120) | **Wajib untuk ban > 24 jam & permanen** | `actor`, `target`, durasi (menit/permanen), alasan |
| **Kick Massal (`/kickall`)** | **Dibuang** | — | — | — | Tidak disediakan; maintenance memakai `/schedulemt` (Lv 4+ re-check DB, alasan >= 10 karakter, konfirmasi 2 langkah, log) |
| **`Clear Inventory` (`/clearinv`)** | Lv 3+ *(saat aktif pasca-inventory)* | 1 aksi / 5 detik | **Min 10 karakter** | **Wajib** | `actor`, `target`, jumlah slot dikosongkan, alasan |
| **`Heal All Players` (`/healall`)** | Lv 4+ *(re-check DB async)* | 1 aksi / **60 detik** | **Min 10 karakter** | **Wajib** | `actor`, jumlah pemain terdampak, alasan |
| **`Set Money` / `Give Money`** | **Lv 5 (`users.role = 5`, re-check DB async)** | 1 aksi / **5 detik** | **Min 10 karakter** | **Wajib** | `actor`, `target`, nominal/delta + cap, alasan (+ ledger `bank_transactions` via `Econ_*`) |
| **`Clear Area` (kendaraan kosong)** | Lv 3+ | 1 aksi / **30 detik** | **Min 10 karakter** | **Wajib** | `actor`, radius, jumlah kendaraan kosong dihapus, alasan |
| **Set Admin Level (`/makeadmin`)** | **Lv 5 (`users.role = 5`, re-check DB async)** | 1 aksi / 5 detik | **Min 10 karakter** | **Wajib** | `actor`, `target`, level lama -> baru, alasan |

#### B. Hierarki Ketat, Re-Verifikasi DB Lv 4+, & Penutupan Otomatis
1. **Hierarki (`Admin_CanActOn`):** `actorLevel = gPlayer[actorid][pAdminLevel]` (khusus RCON darurat non-sensitif tidak boleh melampaui syarat `users.role = 5` pada `/makeadmin`, `/setmoney`, `/givemoney`, `IDs`); aksi moderasi & kontrol wajib **`actorLevel > targetLevel`** dan `actor != target` (aksi offline mengecek `users.role` di DB lebih dulu). Pelanggaran masuk `audit_logs` (`admin_sec`, `hierarchy_denied`).
2. **Alur Re-Verifikasi DB Async (Lv 4+ Destruktif):**
   - Sebelum menjalankan aksi bertanda `[RE-CHECK DB]`, server memanggil `Admin_VerifyDbRoleThenExec(playerid, requiredLevel, ...)` yang mengirim `SELECT role FROM users WHERE id = %d LIMIT 1` via `mysql_tquery`.
   - Di callback async: cek `IsPlayerConnected(playerid)` & sesi masih sama -> bandingkan `dbRole` dengan `requiredLevel`. Jika `dbRole < requiredLevel`: perbarui `gPlayer[playerid][pAdminLevel] = dbRole`, panggil `Admin_OnLevelChanged(playerid, oldRole, dbRole)` (menutup paksa `/tx` dan mencabut mode admin bila turun), tolak aksi, dan catat ke `audit_logs` (`category='admin_sec'`, `action='db_role_mismatch'`).
3. **Validasi Setiap Event `admin:*`:** Cek `browserid == BROWSER_ID_ADMIN`, `pLoggedIn`, `!pKnockedDown`, `pAdminPanelOpen`, level & **`Admin_HasActionPerm(playerid, action)`**, kecocokan `targetCharId`, hierarki, alasan min 10 karakter (bila wajib), batas nominal/durasi, rate limit. **0 `%s` di SQL, 0 `mysql_query` sinkron.**
4. **Penutupan Otomatis (`AdminPanel_ForceClose`):** Panel otomatis ditutup + fokus dilepas saat: (a) **level admin turun/berubah** (baik via `/makeadmin` maupun saat terdeteksi oleh re-check DB), (b) **admin knockdown (`pKnockedDown`)**, (c) **disconnect / `/gantikarakter`**.

### 5.5 Kebijakan Ban Evasion & Privasi IP / GPCI

- **Ban Evasion (Sinyal Tambahan, Bukan Dasar Tunggal):**
  - Alamat IP (berubah pada ISP dinamis/CGNAT/hotspot dan dipakai bersama di warnet/kos) dan serial `GPCI` (hash klien SA-MP yang dapat berbenturan pada instalasi tertentu atau dipalsukan klien modifikasi) **HANYA menjadi sinyal investigasi tambahan (*supporting signal*), BUKAN dasar tunggal penjatuhan ban otomatis atau permanen**.
  - Penindakan atas dugaan *ban evasion* wajib melalui peninjauan admin (menggabungkan kecocokan IP/serial, riwayat akun, pola waktu, dan perilaku in-game) serta menyertakan alasan tertulis minimal 10 karakter. Jika suatu blokir IP/serial berdampak ke pengguna lain di jaringan bersama (*false positive*), admin Lv 4+ dapat mencabut blokir tersebut via soft-revoke (`UPDATE`) dengan alasan terdokumentasi.
- **Privasi IP & Serial `GPCI`:**
  - IP dan serial `GPCI` diperlakukan sebagai data sensitif:
    1. Hanya dapat dilihat oleh akun terautentikasi **Lv 5 (`users.role = 5`)** (dengan re-check DB async) pada sub-tab `IDs` atau `/getip`, `/aka`, `/akaip`.
    2. **Setiap kali dilihat/diminta**, server WAJIB mencatat baris audit ke `audit_logs` (`category='admin_sec'`, `action='view_identifiers'`, mencatat `actor_user_id` & `target_user_id`, **tanpa menuliskan nilai IP/serial mentah di kolom `summary`**).
    3. **Dilarang muncul** di log umum (`Tab Log Aksi`), chat publik/staff, payload `admin:players`, payload `admin:bans` bagi Lv `< 5`, maupun UI lain.

---

## 6. Wireframe, Event Bridge, Kasus Uji, 5 Irisan & Hubungan Branch

### 6.1 Wireframe Antarmuka `/tx` (1280x720, 3D Glass Opsi A)

#### A. Tab `Main` (Irisan 4; NoClip di Irisan 5)
```text
+---------------------------------------------------------------------------------------------------+
|  [KOTA IMPIAN] /tx ADMIN PANEL         Rank: [Head Admin Lv 4]  [ON DUTY ●]  [Refresh]      [ X ] |
+--------------------+------------------------------------------------------------------------------+
|  NAVIGASI          |  MAIN — KONTROL UTAMA                                                        |
|  > Main            |  PLAYER MODE                                                                 |
|    Players (42)    |  [ (●) Normal ]   [ ( ) God Mode (Lv2+) ]   [ ( ) NoClip (Ir.5, Lv3+) ]      |
|    Dashboard       |  --------------------------------------------------------------------------  |
|    Daftar Ban      |  TELEPORT                                                                    |
|    Log Aksi        |  [ Waypoint (OnPlayerClickMap) ]  [ Teleport Back ]                          |
|    Pengumuman      |  Coords: X [ 1715.2 ] Y [ -1912.2 ] Z [ 13.5 ] Int [0] VW [0] [ Teleport ]   |
|                    |  --------------------------------------------------------------------------  |
|                    |  VEHICLE (Kendaraan Dikendarai)                                              |
|                    |  [ Fix Vehicle ]  [ Delete Vehicle ]  [ Spawn Vehicle (Menunggu Modul Veh) ] |
|                    |  --------------------------------------------------------------------------  |
|                    |  HEAL & SERVER / WORLD TOOLS                                                 |
|                    |  [ Heal Self ]  [ Heal All (Lv4+, Alasan>=10 + Konfirm) ] [ Player IDs:OFF ] |
|                    |  [ Send Announcement ]  Clear Area [30m v] [ Hapus Kendaraan Kosong (Lv3+) ] |
|                    |  Koordinat Anda: 1715.27, -1912.23, 13.57, A:0.0 | Int:0 VW:0  [Teks Siap]   |
+--------------------+------------------------------------------------------------------------------+
```

#### B. Tab `Players` + Search + Sort + 5 Sub-tab (`Actions | Info | IDs | History | Ban`)
```text
+--------------------+---------------------------------------------+--------------------------------+
|  NAVIGASI          |  PLAYERS ONLINE (42)                        |  Budi_Santoso (ID: 12)         |
|    Main            |  [Cari ID / Nama RP / Akun...    ]          |  [Actions][Info][IDs][Hist][Ban]|
|  > Players (42)    |  Sort: [ID v] (ID|Nama|Jarak|Playtime)      |  ----------------------------  |
|    Dashboard       |  [Semua][Admin][Jail][Mute][Freeze][KO]     |  (Sub-tab: Actions)            |
|    Daftar Ban      |  +----+---------------+-------+-----------+ |  [ Go To ]  [ Bring ]          |
|    Log Aksi        |  | ID | Nama Karakter | Jarak | Status    | |  [ Spectate ]  [ Freeze ]      |
|    Pengumuman      |  +----+---------------+-------+-----------+ |  [ Heal ]  [ DM ]              |
|                    |  |  3 | Sari_Wijaya   |  12m  | [DUTY]    | |  Alasan (min 10 karakter):     |
|                    |  | 12 | Budi_Santoso* |  45m  | [WARN:1]  | |  [________________________]  |
|                    |  | 19 | Riko_Saputra  | 210m  | [JAIL]    | |  [ Warn ]  [ Kick ]            |
|                    |  | 27 | Andi_Pratama  | 340m  | [MUTE]    | |  Durasi(menit):[30][Mute][Jail]|
|                    |  +----+---------------+-------+-----------+ |  ----------------------------  |
|                    |                                             |  EKONOMI (Lv 5, Econ_* API)    |
|                    |                                             |  [ Give Money ]  [ Set Money ] |
|                    |                                             |  ITEM (Terkunci)               |
|                    |                                             |  *Menunggu inventory           |
|                    |                                             |   terverifikasi*               |
|                    |                                             |  RANK (Lv 5, users.role=5)     |
|                    |                                             |  [ Set Level Admin (0-4) ]     |
+--------------------+---------------------------------------------+--------------------------------+
```
*(Sub-tab `Info`: Playtime, Sesi, Join Date, Statistik, **Player Notes**; `IDs` [Lv 5]: `user_id`, `char_id`, `username`, `discord_id`, `IP`, `Serial GPCI` + catatan audit; `History`: riwayat Warn & Ban; `Ban`: Reason wajib min 10 karakter + pilihan durasi kata utuh **`2 jam` | `8 jam` | `1 hari`** [Lv 2 maks 24 jam] / **`2 hari` | `1 minggu` | `2 minggu`** [Lv 3 maks 14 hari] / **`Permanen` | `Kustom`** [Lv 4+ + re-check DB] + konfirmasi 2 langkah untuk ban > 24 jam.)*

### 6.2 Daftar Lengkap Event Bridge (`admin:*`)

**Aturan Universal:** Setiap handler event `admin:*` di bawah ini **wajib** memverifikasi level dan **`Admin_HasActionPerm(playerid, action)`** di server (serta re-check DB async untuk aksi destruktif Lv 4+); `capabilities` pada `admin:init` hanya untuk tampilan UI.

| Event | Arah | Izin Server (`E_ADMIN_ACTION`) | Payload | Validasi Server |
|---|---|---|---|---|
| `admin:ready` | CEF -> Server | `ACT_OPEN_PANEL` | *(kosong)* | Cek `browserid == BROWSER_ID_ADMIN`, `pAdminPanelOpen`, `!pKnockedDown`, `Admin_HasActionPerm`; kirim `admin:init`, `admin:players`, `admin:dashboard`. |
| `admin:close` | CEF -> Server | `ACT_OPEN_PANEL` | *(kosong)* | Tutup `BROWSER_ID_ADMIN`, lepas fokus kursor. |
| `admin:init` | Server -> CEF | — | JSON `{self: {...}, capabilities: {...dari gAdminActionMinLevel..., maxBanMinutes, canPermBan, itemActionsReady: false}}` | UI-only; diperbarui/ditutup paksa saat level berubah. |
| `admin:req_dashboard` | CEF -> Server | `ACT_VIEW_DASHBOARD` | *(kosong)* | Rate limit 1/detik; balas `admin:dashboard` (termasuk `/txstats` fallback aman). |
| `admin:dashboard` | Server -> CEF | — | JSON `{online, maxPlayers, dutyAdmins, uptimeSec, tickRate, dbOk, econDbOk, txStats, mod24h, recentLogs}` | Async dari memori + `audit_logs`. |
| `admin:req_players` | CEF -> Server | `ACT_VIEW_PLAYERS` | *(kosong)* | Rate limit 1/detik; balas `admin:players` (tanpa IP/serial). |
| `admin:players` | Server -> CEF | — | JSON `{players: [{id, charId, userId, name, account, ping, distance, playtimeSec, adminLevel, rankName, duty, jailed, muted, frozen, ko}]}` | Search & Sort di UI atas snapshot server. |
| `admin:req_player_info` | CEF -> Server | `ACT_VIEW_PLAYERS` | `int targetId, int targetCharId` | Cocokkan `targetCharId`; balas `admin:player_info` (Playtime, Sesi, Join Date, profil, `Player Notes`). |
| `admin:req_player_ids` | CEF -> Server | `ACT_VIEW_IDENTIFIERS` *(Lv 5 + re-check DB)* | `int targetId, int targetCharId` | Wajib akun `users.role = 5` + re-check DB async + `targetCharId`, **WAJIB catat `audit_logs` (`admin_sec`, `view_identifiers`)**, balas `admin:player_ids`. |
| `admin:req_player_history` | CEF -> Server | `ACT_VIEW_HISTORY` | `int targetId, int targetCharId` | Query async `player_warns` + `bans` untuk `user_id` target; balas `admin:player_history`. |
| `admin:note_action` | CEF -> Server | `ACT_NOTES_VIEW_ADD` / `ACT_AHIDE_STAFF` | `string mode, int targetUserId, int noteId, string text` | `mode='add'` (Lv 1+, teks 5–250, `%e`) atau `mode='revoke'` (Lv 3+, `UPDATE` soft-revoke + alasan >= 10 karakter); catat `audit_logs`. |
| `admin:player_action` | CEF -> Server | Sesuai `E_ADMIN_ACTION` | `string action, int targetId, int targetCharId, int numParam, string reason` | Whitelist `goto`, `bring`, `spectate`, `spectate_stop`, `freeze`, `unfreeze`, `heal`, `dm`, `warn`, `kick`, `mute`, `unmute`, `jail`, `unjail`, `ban`, `givemoney`, `setmoney`, `setadmin`. Cek `Admin_HasActionPerm`, re-check DB async untuk Lv 4+ destruktif, `targetCharId`, hierarki ketat, alasan >= 10 karakter, batas durasi ban (Lv 2 <= 24 jam, Lv 3 <= 14 hari, Lv 4+ permanen) & batas nominal uang (Lv 5), rate limit; uang HANYA via `Econ_*`; item ditolak (*"Menunggu inventory terverifikasi"*). |
| `admin:main_action` | CEF -> Server | Sesuai `E_ADMIN_ACTION` | `string action, string paramJson` | Whitelist `mode_normal`, `mode_god`, `mode_noclip`, `tp_waypoint_toggle`, `tp_coords`, `tp_back`, `veh_fix`, `veh_delete`, `heal_self`, `heal_all`, `clear_area`, `toggle_ids`, `req_coords`, `toggle_duty`, `toggle_hide`. Cek `Admin_HasActionPerm`, re-check DB async untuk `heal_all`, rate limit, alasan >= 10 karakter untuk `heal_all`/`clear_area`, log `audit_logs`. |
| `admin:req_bans` | CEF -> Server | `ACT_VIEW_BANS` | `string filterMode, string search, int page` | `%e`, paginasi 20/hal; `ip`/`serial` bernilai `null` jika `actorLevel < 5`. |
| `admin:unban` | CEF -> Server | `ACT_UNBAN_OWN` / `ACT_UNBAN_ANY` | `int banId, string reason` | Alasan wajib >= 10 karakter, rate limit 3 detik, `UPDATE bans SET active=0, revoked_at=NOW(), revoked_by_user_id=..., revoke_reason=...`, log `audit_logs`. |
| `admin:req_logs` | CEF -> Server | `ACT_VIEW_LOGS` / `ACT_VIEW_SEC_LOGS` | `string category, string actionFilter, string search, int page` | Whitelist kategori (`admin_sec` Lv 4+), paginasi 25/hal, `ORDER BY id DESC`. |
| `admin:announce` | CEF -> Server | `ACT_ANNOUNCE` | `string kind, string message` | Whitelist `info`/`warning`/`maintenance`, panjang 5–180, sanitasi, rate limit 10 detik, `audit_logs`. |
| `admin:feedback` | Server -> CEF | — | `bool ok, string message` | Toast feedback via `textContent`. |
| `admin:force_close` | Server -> CEF | — | `string reason` | Dikirim sebelum menghancurkan browser saat level turun/berubah, knockdown, atau disconnect. |

### 6.3 Daftar Kasus Uji Wajib (`A-01` s.d. `A-23`)

| ID | Skenario Uji | Prasyarat | Hasil yang Diharapkan |
|---|---|---|---|
| **A-01** | Non-admin mencoba `/tx`, `/ap`, atau `/admin` | Pemain Lv 0 login | Ditolak; browser `BROWSER_ID_ADMIN` tidak dibuat. |
| **A-02a** | **Bypass event `admin:*` oleh pemain non-admin** | Pemain Lv 0 menembakkan langsung event `admin:player_action`, `admin:main_action`, `admin:unban`, `admin:req_player_ids`, `admin:announce` | Server menolak semua event via cek level + `Admin_HasActionPerm`, 0 perubahan state/DB, tercatat `audit_logs` (`admin_sec`, `auth_denied`). |
| **A-02b** | **Bypass event `admin:*` oleh admin yang baru diturunkan in-game** | Admin Lv 4 diturunkan ke Lv 1 (atau Lv 0) oleh Owner, lalu klien yang belum ditutup/dimodifikasi menembakkan event `ban` (permanen), `heal_all`, atau `setmoney` | Panel tertutup otomatis (`admin:force_close`), seluruh event susulan/in-flight ditolak `Admin_HasActionPerm` di server, 0 perubahan state/DB, tercatat `audit_logs` (`admin_sec`, `auth_denied`). |
| **A-02c** | **Demosi lewat DB langsung + Re-Check DB Async Lv 4+** | Admin Lv 5 sedang online & membuka `/tx`; pemilik menjalankan `UPDATE users SET role = 0 WHERE id = ...` langsung di MariaDB -> admin mencoba `/setmoney`, `/givemoney`, `/makeadmin`, `/healall`, atau ban permanen | Query re-check async `SELECT role FROM users WHERE id = ...` mendeteksi `role = 0`, menolak aksi, menyinkronkan `gPlayer[pid][pAdminLevel] = 0`, memanggil `Admin_OnLevelChanged` (menutup paksa `/tx` & mencabut duty), dan mencatat `db_role_mismatch` di `audit_logs`. |
| **A-03** | **Admin level rendah menindak level lebih tinggi** | Helper (Lv 1) menindak Moderator (Lv 2) / Owner (Lv 5) | Ditolak `Admin_CanActOn`; tercatat `hierarchy_denied`. |
| **A-04** | **Admin level setara menindak sesama level** | Moderator (Lv 2) mencoba ban/freeze/jail/warn/mute Moderator (Lv 2) lain | Ditolak ketat (`actorLevel > targetLevel` gagal); tercatat `hierarchy_denied`. |
| **A-05** | Eskalasi fitur di dalam panel & RCON polos pada aksi Lv 5 | (a) Helper (Lv 1) mengirim event `ban`/`jail`/`setmoney`/`heal_all`/`req_player_ids`; (b) Pemain `users.role = 0` login RCON mencoba `/makeadmin`, `/setmoney`, `/givemoney` | (a) Ditolak matriks `gAdminActionMinLevel`; (b) Ditolak karena `/makeadmin`/`/setmoney`/`/givemoney` mewajibkan akun `users.role = 5`, bukan RCON polos! |
| **A-06** | **Penutupan otomatis saat level turun ke 0** | Admin Lv 2 membuka `/tx` & On-Duty/GodMode, lalu Owner menurunkan ke `0` | Panel langsung tertutup (`admin:force_close` + destroy browser), duty/god/spectate dicabut. |
| **A-07** | Demosi parsial saat panel terbuka | Head Admin (Lv 4) diturunkan ke Moderator (Lv 2) saat panel terbuka | Panel ditutup paksa atau `admin:init` menyegarkan `capabilities` baru; event Lv 3+ langsung ditolak server. |
| **A-08** | Alasan kosong / terlalu pendek (`< 10` karakter) | Kick/Warn/Mute/Jail/Ban/Unban/SetMoney/HealAll dengan alasan `""`, `"   "`, atau `"spam"` (4 karakter) | Ditolak `Admin_ValidateReason` (wajib minimal **10 karakter**); 0 perubahan DB. |
| **A-09** | Batas durasi Ban bertingkat & cek 3 titik | Lv 2 coba ban 48 jam & 24 jam; Lv 3 coba ban Permanen & 14 hari; Lv 4 ban Permanen | Lv 2 tolak > 24 jam & terima <= 24 jam; Lv 3 tolak > 14 hari / Permanen & terima <= 14 hari (konfirmasi 2 langkah > 24 jam); Lv 4 terima Permanen (`expires_at IS NULL`) setelah re-check DB; target diblokir saat `OnPlayerConnect`, autentikasi, & `OnCharSelectedLoaded`. |
| **A-10** | Soft-revoke Unban (`UPDATE`) & Tab `History` | Unban dengan alasan >= 10 karakter -> cek DB, Tab `History`, & login ulang | Baris `bans` tetap ada (`active=0`, `revoked_at`, `revoked_by_user_id`, `revoke_reason` terisi); riwayat tampil di `History`; akun bisa login lagi. |
| **A-11** | Satu sumber waktu DB untuk Jail & Mute lintas relog | Jail & Mute 5 menit -> target relog setelah 1 menit | DB memakai `DATE_ADD(NOW(), INTERVAL 5 MINUTE)` (tanpa `gettime()`); relog mengambil `TIMESTAMPDIFF(SECOND, NOW(), ...)` ~240 detik; mute blokir chat sampai habis. |
| **A-12** | Warn, Unwarn, & `Player Notes` soft-revoke | Beri 2 warn, cabut 1 warn, tambah & arsip 1 note | `player_warns` & `player_notes` memakai `UPDATE` (`active=0`, `revoked_at`, `revoked_by_user_id`, `revoke_reason`) tanpa `DELETE`. |
| **A-13** | `/setmoney` & `/givemoney` Lv 5 + batas nominal + `Econ_*` | Lv 3 & Lv 4 coba `givemoney` -> ditolak; Lv 5 coba nominal di atas cap -> ditolak; Lv 5 nominal sah + alasan >= 10 karakter + konfirmasi | Hanya `users.role = 5` (lolos re-check DB) dalam batas nominal; memanggil `Econ_AdminGiveCash`/`Econ_AdminSetCash`; ledger masuk `bank_transactions`; saldo DB = HUD GTA = HUD CEF; `audit_logs` memuat actor, target, nominal, alasan. |
| **A-14** | Aksi item terkunci | Admin membuka sub-tab `Actions` / kirim event item palsu | UI menampilkan badge *"Menunggu inventory terverifikasi"* (disabled); server menolak event item palsu. |
| **A-15** | Proteksi *slot reuse* (`targetCharId`) | Target ID 5 logout & pemain baru masuk slot ID 5 sebelum aksi dieksekusi | Mismatch `pCharId` terdeteksi server; aksi ditolak. |
| **A-16** | Uji SQL Injection & XSS | Alasan/Notes/Pengumuman berisi `' OR 1=1; --` & `<img src=x onerror=...>` | Hanya `%d`/`%e` (tersimpan literal aman); UI render `textContent`. |
| **A-17** | Rate limiting aksi & destruktif | Spam aksi/pengumuman/`heal_all`/`clear_area` melewati batas laju | Request berlebih ditolak; pelanggaran berulang masuk `audit_logs`. |
| **A-18** | Offline moderation hierarchy | Admin Lv 2 coba `/ojail` / `/owarn` terhadap akun offline `users.role = 4` | Callback DB cek `users.role`, menolak & mencatat `hierarchy_denied`. |
| **A-19** | Unit test Node UI (`ui/tests/adminpanel.test.mjs`) | `node --test` | Verifikasi 0 `innerHTML`, maks 1 `backdrop-filter`, `html/body` transparan, Tab `Main`/`Players` + 5 sub-tab, Search/Sort, label durasi kata utuh (`jam`/`hari`/`minggu`), konfirmasi 2 langkah, alasan >= 10 karakter, badge item terkunci, `admin:force_close`. |
| **A-20** | Hak `sampuser` tanpa DDL & FK `RESTRICT` | Runtime sebagai `sampuser` + cek `INFORMATION_SCHEMA.REFERENTIAL_CONSTRAINTS` | Seluruh fitur runtime berjalan mulus sebagai `sampuser` tanpa DDL; seluruh FK dari `bans`/`player_warns`/`player_notes`/`admin_reports` menuju `users`/`characters` berstatus `DELETE_RULE = RESTRICT` & `UPDATE_RULE = RESTRICT`. |
| **A-21** | **Regresi Charselect Setelah Spectate (`pAdminSpectating`)** | Admin spectate target -> target pindah kendaraan & Int/VW -> stop spectate -> cek posisi/HUD -> `/gantikarakter` -> pilih karakter sama & lain; + target DC saat di-spectate | (1) `pLoggedIn` & `pSpawned` tetap `true`, `Player_Save` tidak menimpa posisi dengan koordinat target; (2) Setelah stop spectate / target DC, admin kembali persis ke snapshot Pos/Angle/Int/VW/HP/Armour; (3) `/gantikarakter` ditolak saat spectate, dan sesudah stop spectate charselect bekerja normal tanpa nyangkut spectate atau duplikasi HUD. |
| **A-22** | **Audit Identifiers (`IDs`), Privasi & Auto-Close Saat Knockdown** | (a) Lv 4 vs Lv 5 buka `IDs`; (b) Admin buka `/tx` lalu knockdown | (a) Lv 4 ditolak; Lv 5 menerima IP & serial `GPCI` (lolos re-check DB) + baris `audit_logs` (`view_identifiers`, tanpa nilai IP/serial di `summary`) tercipta; IP/serial tidak muncul di Tab `Log Aksi` atau UI lain; (b) Saat knockdown, `/tx` langsung ditutup & tidak bisa dibuka sampai pulih. |
| **A-23** | **Uji Trigger Tolak `DELETE`/`UPDATE` sebagai `sampuser` & Audit Statis Kode** | Login MariaDB sebagai **`sampuser`** + jalankan `git grep` pada `server/src/` | (1) Sebagai `sampuser`, percobaan `DELETE` pada **setiap** tabel terlindungi (`audit_logs`, `bans`, `player_warns`, `player_notes`, `admin_reports`) dan `UPDATE` pada `audit_logs` semuanya **ditolak MariaDB dengan `SQLSTATE 45000`**; (2) `git grep -E "DELETE\s+FROM\s+(bans\|player_warns\|player_notes\|admin_reports\|audit_logs)" server/src/` mengembalikan **0 hasil**; (3) `git grep -E "UPDATE\s+audit_logs" server/src/` mengembalikan **0 hasil**. |

### 6.4 Rencana 5 Irisan Bertahap (Irisan 1 Dibatasi 15 Command Inti)

#### Daftar Tepat 15 Command Inti Irisan 1 (Plus Jaminan Transisi Command M1)

| No | Command | Level Minimal (Irisan 1) | Status di Irisan 1 |
|---:|---|---|---|
| 1 | `/ahelp` | **Lv 1+** | M1 dipertahankan & diperbarui membaca matriks `admin_config.inc` |
| 2 | `/aduty` | **Lv 1+** | **Baru** — toggle mode tugas (label/warna aman, log `audit_logs`) |
| 3 | `/a` | **Lv 1+** | **Baru** — chat internal staff dengan nama rank `admin_ranks` |
| 4 | `/admins` | **Lv 0 (publik)** | **Baru** — daftar admin online (menghormati `admin_hidden`) |
| 5 | `/dm` *(alias `/apm`)* | **Lv 1+** | **Baru** — pesan pribadi resmi admin (disetujui Lv 1; rate limit 3 detik, wajib `audit_logs`) |
| 6 | `/kick` | **Lv 1+** | M1 diperkeras (hierarki ketat `>`, alasan wajib >= 10 karakter) |
| 7 | `/goto` | **Lv 1+** | M1 dipertahankan (Int/VW + log) |
| 8 | `/gethere` | **Lv 1+** | M1 diperkeras (hierarki ketat `>`) |
| 9 | `/revive` | **Lv 1+** | M1 dipertahankan (+ log `audit_logs`) |
| 10 | `/sethp` | **Lv 2+** | M1 diperkeras (hierarki ketat) |
| 11 | `/setneeds` | **Lv 2+** | M1 dipertahankan (hierarki ketat) |
| 12 | `/ban` | **Lv 2+ (<= 24 jam) / Lv 3+ (<= 14 hari) / Lv 4+ (Permanen)** | M1 diperbaiki (hapus `%s`, batas durasi bertingkat, alasan >= 10 karakter, konfirmasi 2 langkah > 24 jam, re-check DB Lv 4+, hierarki ketat) |
| 13 | `/setmoney` | **Lv 5 (`users.role = 5`)** | M1 diperkeras (naik dari Lv 3 -> Lv 5, wajib re-check DB, bukan RCON polos, cap `$50.000.000`, alasan >= 10 karakter, konfirmasi 2 langkah, tetap via `Econ_AdminSetCash`) |
| 14 | `/givemoney` | **Lv 5 (`users.role = 5`)** | M1 diperkeras (naik dari Lv 3 -> Lv 5, wajib re-check DB, bukan RCON polos, cap `±$10.000.000`, alasan >= 10 karakter, konfirmasi 2 langkah, tetap via `Econ_AdminGiveCash`) |
| 15 | `/makeadmin` | **Lv 5 (`users.role = 5`)** | M1 diperkeras (wajib re-check DB, bukan RCON polos, hierarki ketat, alasan >= 10 karakter, konfirmasi 2 langkah, `Admin_OnLevelChanged`) |

> **Jaminan Transisi M1 & Ekonomi:** Seluruh command admin modul lain yang sudah ada di `main` (`/gotoatm` Lv 2, `/addatm` Lv 4, `/delatm` Lv 4, `/paydaynow` Lv 4, `/beriitem` Lv 2) **tetap berfungsi normal tanpa regresi** selama transisi Irisan 1–5.

#### Ringkasan Tahap B per Irisan (Urutan Deploy Wajib: `Backup -> Migrasi 2x -> Verifikasi -> Build Kode`)

| Irisan | Migrasi DB (Urutan Deploy) | Ruang Lingkup Tahap B | Modul Target | Kriteria Selesai |
|---|---|---|---|---|
| **Irisan 1 — Fondasi Rank, Matriks Hak & 15 Command Inti** | **`003c1`** (`backup -> SOURCE 2x -> bootstrap Owner -> verifikasi -> build`) | Matriks terpusat `admin_config.inc`, `admin_core.inc` (`Admin_HasActionPerm`, `Admin_CanActOn`, `Admin_ValidateReason` min 10 karakter, re-check DB async Lv 4+, rate limit, `audit_logs`), 15 command inti di atas, hapus semua `%s` di `admin_cmds.inc`, jaminan transisi M1/Ekonomi, checklist `docs/manual-test-admin.md` bagian Irisan 1. | `server/sql/003c1_admin_core.sql`, `server/src/admin/admin_config.inc`, `server/src/admin/admin_core.inc`, `server/src/commands/admin_cmds.inc`, `docs/manual-test-admin.md` | Compile 0 err/warn; `003c1` 2x idempoten; trigger `audit_logs` & FK `bans` `RESTRICT` terverifikasi; 15 + 5 command berfungsi; uji A-01, A-02a/b/c, A-03..A-05, A-08, A-13, A-15, A-16, A-23 lulus. |
| **Irisan 2 — Panel `/tx` Tab `Players` + `Actions` + Spectate + Dashboard** | *(Tanpa migrasi DB)* | UI CEF `ui/src/pages/adminpanel/` (`BROWSER_ID_ADMIN = 1008`, 3D Glass Opsi A, maks 1 `backdrop-filter`, 0 `innerHTML`), `/tx` (`/ap`, `/admin`), Tab `Players` (Search, Sort ID/Nama/Jarak/Playtime, Filter), sub-tab `Actions` (**Go To, Bring, Freeze/Unfreeze, Heal, DM, Kick, Warn, Spectate** dengan `pAdminSpectating` terisolasi), Tab `Dashboard` (`/txstats` fallback aman), Money/Rank Lv 5 (`users.role=5`), tombol item terkunci *"Menunggu inventory terverifikasi"*, auto-close, tes Node `adminpanel.test.mjs`. | `server/src/admin/admin_panel.inc`, `server/src/admin/admin_spectate.inc`, `ui/src/pages/adminpanel/*`, `ui/tests/adminpanel.test.mjs` | Compile 0 err/warn; build UI & `node --test` lulus; uji A-01..A-08, A-13..A-17, A-19, **A-21 (regresi charselect)**, A-22b lulus. |
| **Irisan 3 — Ban, `History`, `Info` (Notes), `IDs`, Daftar Ban, Log & Jail/Mute** | **`003c2`** (`backup -> SOURCE 2x -> verifikasi -> build`) | Tulis `003c2_admin_moderation.sql` & berhenti dulu untuk migrasi pemilik. Setelah konfirmasi: ban bertingkat (Lv 2 <= 24 jam, Lv 3 <= 14 hari, Lv 4+ permanen + re-check DB; > 24 jam konfirmasi 2 langkah; alasan >= 10 karakter), cek ban 3 titik (`OnPlayerConnect`, autentikasi, `OnCharSelectedLoaded`), soft-revoke `UPDATE`, jail/mute persisten waktu DB, sub-tab `Info`/`IDs`/`History`/`Ban`, Tab `Daftar Ban` & `Log Aksi`, command moderasi, IP/serial khusus Lv 5 + audit `view_identifiers`. | `server/sql/003c2_admin_moderation.sql`, `server/src/admin/admin_moderation.inc`, `auth_system.inc`, `char_system.inc`, `main.pwn`, perluasan `admin_panel.inc` & UI | `003c2` 2x idempoten; uji A-09..A-12, A-18, A-20, A-22a, **A-23** lulus. |
| **Irisan 4 — Tab `Main` (God Mode, Teleport, Heal All, Pengumuman, Player IDs, Kendaraan Dikendarai)** | *(Tanpa migrasi DB)* | Tab `Main`: `Normal`/`God Mode`, `Waypoint` (`OnPlayerClickMap`), `Coords` (`/gotoco`), `Teleport Back`, `Heal Self`, `Heal All` (Lv 4+ re-check DB + 4 kontrol destruktif), `Send Announcement` + Tab `Pengumuman`, `Toggle Player IDs` (on-duty <= 40m), `Clear Area` (kendaraan kosong <= 100m, 4 kontrol destruktif), `Copy Coords` (tampil teks; tombol salin bersyarat uji CEF), `Fix Vehicle` & `Delete Vehicle` (kendaraan dikendarai), plus `/gotols`, `/gotosf`, `/sendto`, `/sendtoplayer`, `/ann`, `/annp`, `/settime`, `/setweather`, `/togooc`, `/clearallchat`. | `server/src/admin/admin_world.inc`, perluasan `admin_panel.inc` & UI | Seluruh fitur Tab `Main` lulus uji; kendaraan berpenumpang & mapping aman; semua aksi masuk `audit_logs`. |
| **Irisan 5 — NoClip, Tiket Report/Ask & Utilitas Lanjutan** | **`003c3`** (`backup -> SOURCE 2x -> verifikasi -> build`) | Tulis `003c3_admin_reports.sql` & berhenti untuk migrasi pemilik. Setelah konfirmasi: **NoClip** kustom (wajib on-duty, terpisah dari spectate, tanpa command debug), sistem `/report`/`/ask` + Tab Tiket (`admin_reports` + trigger tanpa `DELETE`), utilitas lanjutan (`/stafflist`, `/ahide`, `/slap`, `/setint`, `/setvw`, `/setarmour`, `/setskin`, `/setlevel`, `/changegender`, `/achangename`, `/schedulemt`, `/near`, `/fixes`, `/id`, `/setbankmoney` Lv 5 via API ekonomi, demosi offline). | `server/sql/003c3_admin_reports.sql`, `server/src/admin/admin_noclip.inc`, `server/src/admin/admin_reports.inc`, `server/src/admin/admin_tools.inc` | `003c3` 2x idempoten; NoClip tidak konflik dengan spectate/charselect; tiket & audit penuh lulus. |

### 6.5 Hubungan Branch `port-admin` dengan `main`, `port-inventory`, dan `rename-launcher`

| Branch | Basis / Status | Konflik File dengan `port-admin` Saat Ini | Catatan Integrasi |
|---|---|---|---|
| **`main`** (`fe2e530`) | `port-admin` bercabang langsung dari `main` terbaru (`merge-base = fe2e530`) | **0 konflik** | Seluruh 5 irisan admin dikerjakan di `port-admin` sebelum uji inventory. |
| **`rename-launcher`** (`a0bc7ac`) | **Sudah di-merge ke `main`** pada `2fe7a55` (`merge: rename launcher ke Kota Impian`) | **0 konflik** (sudah menjadi basis `port-admin`) | Tidak ada pekerjaan merge tersisa. |
| **`port-inventory`** (`00e07d7`) | Bercabang paralel dari `main` (`fe2e530`); **jangan di-merge ke `port-admin`** | **0 konflik file** pada Tahap 0 (`port-admin` hanya menyentuh `docs/` dan `server/sql/003c1_admin_core.sql`) | Pada Tahap B, `port-admin` tidak menyentuh kode inventory (`server/src/inventory/*`) dan memakai `BROWSER_ID_ADMIN = 1008` (bebas bentrok dari `BROWSER_ID_SHOP = 1007`). Bila perlu uji gabungan bersama inventory kelak, dibuat branch uji sekali pakai terpisah atas perintah pemilik. |
