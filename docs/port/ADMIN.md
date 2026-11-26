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
| `/aka` | Admin Lv 1+ | `<ID/Name>` | Melihat akun/karakter lain milik IP/user yang sama | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (menggunakan korelasi IP/serial -> khusus Lv 5/RCON + wajib catat `view_identifiers` di `audit_logs`) |
| `/akaip` | Admin Lv 1+ | `<IP>` | Mencari akun berdasarkan alamat IP | Tabel `users`, `bans` (tabel legacy: `player_characters`) | Port dengan perubahan (pencarian berdasarkan IP -> khusus Lv 5/RCON + wajib catat `view_identifiers` di `audit_logs`) |
| `/ans` | Admin Lv 1+ (+Ex Start) | `[#Ask ID] [Jawaban]` | Menjawab pertanyaan pemain dari antrean `/ask` | Tabel `admin_reports` (003c) | Port dengan perubahan (catat jawaban di `admin_reports`) |
| `/ar` | Admin Lv 1+ (+Ex Start) | `[#Report ID] [Jawaban]` | Menerima & menjawab laporan pemain | Tabel `admin_reports` (003c) | Port dengan perubahan (tabel `admin_reports`, catat admin penangan & resolusi) |
| `/arevive` | Admin Lv 1+ (+Ex Start) | `[name/playerid] (/arevive me - diri sendiri)` | Memulihkan pemain yang pingsan/mati & kebutuhan dasar | Modul `needs_system` + `hud_system` | Port dengan perubahan (nama `/revive`, sinkron HUD + log; tombol Heal di `/tx`) |
| `/asks` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean pertanyaan pemain (`/ask`) | Tabel `admin_reports` (003c) | Port dengan perubahan (gabung antrean `admin_reports` kind=`ask`) |
| `/astats` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Melihat statistik lengkap pemain online | Modul player + ekonomi | Port dengan perubahan (tanpa IP; tersedia juga di `/tx` Tab Players -> Info) |
| `/aweap` | Admin Lv 1+ | `[name/playerid]` | Melihat daftar senjata yang dibawa pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/checkdiscorducp` *(alias: /cdu)* | Admin Lv 1+ (+Ex Start) | `[discord id]` | Mencari akun UCP berdasarkan Discord ID | Kolom `users.discord_id` (tabel legacy: `playerucp`) | Ditunda (integrasi Discord bot belum dibuat) |
| `/checkmask` | Admin Lv 1+ | `[mask number]` | Mencari pemilik nomor masker pemain | Sistem masker (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul masker/identitas belum dibuat) |
| `/checknetwork` | Admin Lv 1+ | `(tanpa argumen)` | Melihat statistik jaringan server | Core open.mp | Port dengan perubahan (metrik tickrate, uptime, DB, dan `/txstats` di Tab Dashboard `/tx`) |
| `/checkucp` | Admin Lv 1+ (+Ex Start) | `[ucp name]` | Melihat daftar karakter milik satu akun UCP | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (adaptasi ke `users` + `characters`, 0 `%s`) |
| `/dveh` | Admin Lv 1+ (+Ex Start) | `[pVehID]` | Menghancurkan kendaraan sementara admin berdasarkan VID | Modul Kendaraan | Port dengan perubahan (tahap awal khusus kendaraan yang sedang dikendarai; hapus kendaraan milik pemain/DB menunggu modul kendaraan) |
| `/entercar` | Admin Lv 1+ | `[vehicle id]` | Memasukkan admin ke dalam kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/fixes` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memperbaiki kamera/virtual world/bug visual diri sendiri | Core SA-MP | Port dengan perubahan (reset kamera/animasi/VW aman, tidak merusak `pAdminSpectating`) |
| `/gethere` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Menarik pemain target ke lokasi admin | Modul admin inti | Port dengan perubahan (cek hierarki ketat & cegah tarik pemain jailed; tombol Bring di `/tx`) |
| `/getip` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Melihat alamat IP pemain online | Modul admin inti | Port dengan perubahan (dibatasi level tertinggi Lv 5/RCON, WAJIB log `view_identifiers` ke `audit_logs`) |
| `/goto` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Teleport admin ke lokasi pemain target | Modul admin inti | Port apa adanya (+integrasi tombol Go To di `/tx` Tab Players) |
| `/gotols` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke pusat Los Santos | Modul admin inti | Port apa adanya (+simpan posisi Teleport Back) |
| `/gotosf` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke San Fierro | Modul admin inti | Port apa adanya (+simpan posisi Teleport Back) |
| `/jail` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [minutes] [denda [0 jika tanpa denda]] [alasan]` | Memasukkan pemain ke admin jail dengan durasi & alasan | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (hapus denda `TakeMoney`, wajib durasi + alasan, `jail_expires_at DATETIME` waktu DB, hierarki ketat) |
| `/jetpack` | Admin Lv 1+ (+Ex Start) | `[otherid]` | Memberikan jetpack ke admin/pemain | Core SA-MP | Dibuang (berbenturan dengan anti-cheat standar & diganti `/noclip`) |
| `/joblist` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar ID pekerjaan | Modul Job | Ditunda (modul job belum dibuat) |
| `/kick` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [reason]` | Mengeluarkan pemain online dari server dengan alasan | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat `>` & alasan wajib) |
| `/listafk` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain yang sedang AFK | Sistem deteksi AFK | Port dengan perubahan (badge & filter status pada Tab Players `/tx`) |
| `/makefire` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memunculkan objek api untuk event/damkar | Efek map lama | Dibuang (rawan penyalahgunaan / lag klien) |
| `/masked` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar pemain yang sedang memakai masker | Sistem masker (belum ada) | Ditunda (modul masker/identitas belum dibuat) |
| `/near` | Admin Lv 1+ | `(tanpa argumen)` | Melihat ID entitas dinamis terdekat (ATM/Shop/Storage) | Modul dunia dinamis | Port dengan perubahan (adaptasi ke ATM/Shop/Storage server baru) |
| `/onlinelist` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain online | Admin Panel CEF | Port dengan perubahan (Tab Players `/tx` dengan Search, Sort ID/Nama/Jarak/Playtime & filter) |
| `/ostats` | Admin Lv 1+ (+Ex Start) | `[player name]` | Melihat data karakter pemain offline | Tabel `characters`, `users` (tabel legacy: `player_characters`) | Port dengan perubahan (query async 0 `%s`, tanpa IP kecuali Lv 5) |
| `/reports` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean laporan pemain (`/report`) | Tabel `admin_reports` (003c) | Port dengan perubahan (tabel `admin_reports` persisten + tab Tiket) |
| `/sendto` *(alias: /st)* | Admin Lv 1+ (+Ex Start) | `[name/playerid] (ls, lv, sf, asuransi, carnaval, bandara, rs, balkot)` | Memindahkan pemain ke lokasi preset kota | Modul admin inti | Port dengan perubahan (preset lokasi Kota Impian, cek hierarki) |
| `/setint` | Admin Lv 1+ | `[name/playerid] [Int ID]` | Mengubah interior ID pemain target | Modul admin inti | Port dengan perubahan (naik ke Lv 2+, cek hierarki, log) |
| `/setvw` | Admin Lv 1+ | `[name/playerid] [VWID]` | Mengubah virtual world ID pemain target | Modul admin inti | Port dengan perubahan (naik ke Lv 2+, cek hierarki, log) |
| `/slap` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Mengangkat posisi pemain sedikit ke atas (unstuck/peringatan) | Modul admin inti | Port dengan perubahan (cek hierarki & log `audit_logs`) |
| `/sound` | Admin Lv 1+ | `[sound id]` | Memainkan efek suara SA-MP untuk pengujian | Core SA-MP | Dibuang (utilitas dev lama; tidak diperlukan di produksi) |
| `/spec` | Admin Lv 1+ (+Ex Start) | `[playerid/Name] / '/spec off' untuk berhenti spectating!` | Memantau pemain secara tersembunyi (spectate / spec off) | Modul admin + HUD spectate | Port dengan perubahan (flag `pAdminSpectating` terisolasi dari charselect, pulihkan Pos/Int/VW, tangani target DC/switchchar) |
| `/tpm` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport ke penanda waypoint peta | Modul admin inti | Port dengan perubahan (memakai `OnPlayerClickMap`, wajib mode aktif/on-duty, simpan posisi untuk Teleport Back) |
| `/unjail` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Membebaskan pemain dari admin jail | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (reset `jail_expires_at = NULL`, spawn aman & log) |
| `/veh` | Admin Lv 1+ (+Ex Start) | `[model ID/name] [pVehcolor 1] [pVehcolor 2]` | Memunculkan kendaraan sementara admin | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vehname` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar nama kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vmodels` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar model kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/warning` | Admin Lv 1+ | `[name/playerid] [alasan]` | Mengirim peringatan teks cepat tanpa menambah poin warn | Modul chat | Port dengan perubahan (digabung ke `/dm` untuk teguran verbal atau `/warn` untuk peringatan tercatat) |
| `/ahelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan daftar bantuan command admin per level | Modul admin inti | Port dengan perubahan (daftar dari matriks terpusat, turun dari Lv 2 lama ke Lv 1+) |
| `/ann` | Admin Lv 2+ | `<msg>` | Mengirim pengumuman global ke seluruh pemain | Modul chat / HUD CEF + `audit_logs` | Port dengan perubahan (sanitasi teks, rate limit 10d, tersedia di `/tx` Tab Main -> Send Announcement) |
| `/areviveall` | Admin Lv 2+ | `(tanpa argumen)` | Memulihkan seluruh pemain online yang knockdown | Modul `needs_system` | Port dengan perubahan (konfirmasi 2 tahap, cooldown, log `audit_logs`; Tab Main -> Heal All Players) |
| `/aunarrest` | Admin Lv 2+ | `[name/playerid]` | Membebaskan pemain dari arrest polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/avehall` | Admin Lv 2+ | `[seconds]` | Merespawn kendaraan tak terpakai dengan hitung mundur | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/awarn` | Admin Lv 2+ | `[name/playerid]` | Melihat riwayat peringatan pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (membaca `player_warns`; tampil juga di `/tx` sub-tab History) |
| `/ban` | Admin Lv 2+ (fitur penuh Lv 3+) | `[name/playerid] [hari] [reason]` | Memblokir akun/IP pemain (temp/permanen) & kick | Tabel `bans`, `audit_logs` (tabel legacy: `player_bans, warninglogs`) | Port dengan perubahan (hapus `%s`, hierarki ketat, `DATETIME` DB, preset durasi txAdmin, cek connect & charload) |
| `/banip` | Admin Lv 2+ | `<IP Address>` | Memblokir alamat IP secara langsung | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (simpan di tabel `bans` bukan `SendRconCommand`, alasan wajib) |
| `/cd` | Admin Lv 2+ | `(tanpa argumen)` | Menjalankan hitung mundur global 3-2-1 | Modul event | Ditunda (modul event belum dibuat) |
| `/dynhelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan bantuan command objek/properti dinamis | Modul dunia dinamis | Ditunda (digabung ke `/ahelp` / dokumentasi seiring modul dinamis hadir) |
| `/freeze` | Admin Lv 2+ | `[playerid/Name]` | Membekukan pergerakan pemain target | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat, log `audit_logs`, tombol Freeze di `/tx`) |
| `/makequiz` | Admin Lv 2+ | `[option] / question, answer, prize, end` | Membuat kuis interaktif berhadiah di chat | Modul event + ekonomi | Ditunda (modul event belum dibuat; hadiah wajib via API ekonomi) |
| `/mute` | Admin Lv 2+ | `[playerid] [reason]` | Membungkam chat pemain dengan durasi & alasan | Kolom `characters.mute_until` (003c) | Port dengan perubahan (wajib durasi menit + alasan, simpan waktu DB `mute_expires_at DATETIME`, persisten lintas relog) |
| `/ojail` | Admin Lv 2+ | `[name] [minutes] [reason]` | Memasukkan pemain offline ke admin jail | Tabel `characters` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki DB, `jail_expires_at DATETIME`, 0 `%s`) |
| `/owarn` | Admin Lv 2+ | `[name player] [reason]` | Memberikan peringatan ke pemain offline | Tabel `player_warns` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki `users.role` di DB, 0 `%s`) |
| `/respawnjobvehicle` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan kerja/job | Modul Kendaraan & Job | Ditunda (modul kendaraan & job belum dibuat) |
| `/respawnrad` | Admin Lv 2+ | `[radius] / respawn vehicle nearest` | Merespawn kendaraan dalam radius tertentu | Modul Kendaraan | Port dengan perubahan (HANYA kendaraan kosong dalam radius terbatas, konfirmasi 2 tahap, log) |
| `/respawnsidejob` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan sidejob | Modul Kendaraan & Job | Ditunda (modul kendaraan & sidejob belum dibuat) |
| `/sendtoplayer` *(alias: /stp)* | Admin Lv 2+ | `[playerid/Name] to [playerid/name]` | Memindahkan pemain A ke lokasi pemain B | Modul admin inti | Port dengan perubahan (cek hierarki ketat & log) |
| `/setbone` | Admin Lv 2+ | `[name/playerid] [value]` | Mengatur kondisi tulang karakter (sistem cedera bagian tubuh) | Kolom `Char_Head`..`Foot` | Ditunda (sistem cedera anatomi belum dibuat) |
| `/setjob` | Admin Lv 2+ | `[name/playerid] [job id] / /joblist untuk melihat id job` | Mengatur pekerjaan pemain | Modul Job (`characters.job_id`) | Ditunda (modul job belum dibuat) |
| `/togooc` | Admin Lv 2+ | `(tanpa argumen)` | Membuka/menutup akses chat OOC global `/o` | Modul `rp_chat.inc` | Port apa adanya (log `audit_logs`) |
| `/unban` | Admin Lv 2+ | `[ban name]` | Mencabut ban akun/username/ID ban aktif | Tabel `bans` (003c), `audit_logs` (tabel legacy: `player_bans`) | Port dengan perubahan (soft-revoke `active=0`, alasan wajib, `unbanned_by_user_id`, bukan DELETE) |
| `/unbanip` | Admin Lv 2+ | `<IP Address>` | Mencabut blokir berdasarkan alamat IP | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (soft-revoke pada tabel `bans` + alasan wajib) |
| `/unfreeze` | Admin Lv 2+ | `[playerid/PartOfName]` | Melepas status beku pemain target | Modul admin + `audit_logs` | Port dengan perubahan (cek hierarki ketat & log `audit_logs`) |
| `/unmute` | Admin Lv 2+ | `[playerid]` | Melepas status mute pemain | Kolom `characters.mute_until` (003c) | Port dengan perubahan (reset `mute_expires_at = NULL` di DB & log) |
| `/unwarn` | Admin Lv 2+ | `[name/playerid]` | Mencabut/menonaktifkan 1 peringatan aktif pemain | Tabel `player_warns` (003c), `audit_logs` | Port dengan perubahan (soft-revoke `active=0` di `player_warns` + alasan wajib) |
| `/warn` | Admin Lv 2+ | `[name/playerid] [reason]` | Memberikan peringatan tercatat ke pemain online | Tabel `player_warns` (003c), `audit_logs` (tabel legacy: `warninglogs`) | Port dengan perubahan (alasan wajib, tabel `player_warns`, hierarki ketat, 0 `%s`) |
| `/acuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Memborgol pemain secara paksa oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat; gunakan `/freeze`) |
| `/afactduty` | Admin Lv 3+ | `(tanpa argumen)` | Toggle status duty faksi oleh admin | Modul Faksi | Ditunda (modul faksi belum dibuat) |
| `/afix` | Admin Lv 3+ | `[vehicle id]` | Memperbaiki kondisi kendaraan berdasarkan VID | Modul Kendaraan | Port dengan perubahan (tahap awal khusus kendaraan yang sedang dikendarai admin; full VID menunggu modul kendaraan) |
| `/ahealth` | Admin Lv 3+ | `[name/playerid]` | Melihat status kesehatan/bagian tubuh pemain | Modul medis/cedera | Ditunda (modul medis/cedera belum dibuat) |
| `/ahide` | Admin Lv 3+ | `(tanpa argumen)` | Menyembunyikan diri dari daftar `/admins` publik | Kolom `users`/memori admin | Port dengan perubahan (persisten di `users.admin_hidden`; tidak sembunyi dari level >= sendiri) |
| `/annp` | Admin Lv 3+ | `[name/playerid] [message]` | Mengirim notifikasi layar khusus ke 1 pemain | HUD CEF | Port dengan perubahan (notifikasi banner 1 pemain, sanitasi teks & log) |
| `/auncuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Melepas borgol pemain oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/blockucp` | Admin Lv 3+ | `[ucp name] [waktu [hari]] [reason]` | Memblokir akun UCP langsung di `player_bans` | Tabel `bans` (tabel legacy: `player_bans`) | Port dengan perubahan (digabung ke `/ban` & `/oban` berbasis `users.id`) |
| `/changegender` | Admin Lv 3+ | `[playerid/Name] [gender] / 1.Laki-Laki, 2.Perempuan` | Mengubah jenis kelamin karakter | Tabel `characters.gender` (tabel legacy: `player_characters`) | Port dengan perubahan (update `characters.gender` & log) |
| `/clearask` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean pertanyaan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (soft-dismiss `status='dismissed'` + log) |
| `/clearreports` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean laporan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (soft-dismiss `status='dismissed'` + log) |
| `/explode` | Admin Lv 3+ | `[name/playerid] (/explode me - meledakkan diri sendiri)` | Meledakkan pemain di tempat | Tidak ada (troll command) | Dibuang (berbahaya, merusak RP sekitar & fitur troll) |
| `/fightstyle` | Admin Lv 3+ | `(tanpa argumen)` | Mengubah gaya bertarung pemain | Core SA-MP | Dibuang (fitur kosmetik tidak esensial untuk admin) |
| `/givemoneyall` | Admin Lv 3+ | `[value]` | Memberikan uang ke semua pemain online | API Ekonomi | Dibuang (berisiko merusak ekonomi & tidak atomik untuk massal; gunakan event/payday terkontrol) |
| `/goodmood` | Admin Lv 3+ | `(tanpa argumen)` | Toggle mode suasana hati admin tanpa batas | Status karakter lama | Dibuang (duplikat `/revive` & `/aduty`) |
| `/gotoasur` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi asuransi kendaraan | Modul Kendaraan/Asuransi | Ditunda (modul asuransi kendaraan belum dibuat) |
| `/gotocarnaval` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi karnaval/event | Modul Event | Dibuang (lokasi khusus map lama) |
| `/makewarga` | Admin Lv 3+ | `[playerid/Name]` | Menyetujui status warga / whitelist karakter | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (server baru memakai alur auth + buat karakter CEF) |
| `/makewargaoff` | Admin Lv 3+ | `[player name]` | Menyetujui status warga offline | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (alur pendaftaran lama) |
| `/oban` | Admin Lv 3+ | `[player name] [durasi (0 untuk permanent)] [reason]` | Memblokir akun pemain yang sedang offline | Tabel `users`, `bans` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (cek hierarki `users.role` di DB, `DATETIME` DB, 0 `%s`) |
| `/peject` | Admin Lv 3+ | `<ID>` | Mengeluarkan paksa pemain dari kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/reloadweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Memuat ulang data senjata pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/resetweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Menghapus semua senjata pemain online | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/respawnallveh` | Admin Lv 3+ | `(tanpa argumen)` | Merespawn seluruh kendaraan pemain/dunia | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/restart` | Admin Lv 3+ | `[seconds]` | Memicu `SendRconCommand("gmx")` dari in-game | RCON `gmx` | Dibuang (`gmx` tidak aman untuk state plugin CEF/MySQL; lakukan restart proses via host) |
| `/setam` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur nilai armour pemain target | Modul admin + `hud_system` | Port dengan perubahan (nama `/setarmour`, sinkron HUD & log) |
| `/setboneall` | Admin Lv 3+ | `[value]` | Mengatur kondisi tulang seluruh pemain | Kolom `Char_Head`..`Foot` | Dibuang (aksi massal & modul medis belum ada) |
| `/sethbe` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur lapar/haus/energi pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada) |
| `/sethbeall` | Admin Lv 3+ | `[value]` | Mengatur lapar/haus seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/sethp` | Admin Lv 3+ | `[name/playerid] [health]` | Mengatur nilai HP pemain target | Modul admin + `hud_system` + `audit_logs` | Port dengan perubahan (sudah ada di Lv 2+; tambah cek hierarki ketat) |
| `/sethpall` | Admin Lv 3+ | `[health]` | Mengatur HP seluruh pemain online | Modul player + `hud_system` | Port dengan perubahan (digabung ke `/healall` di Tab Main `/tx`) |
| `/setstress` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur tingkat stres pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada) |
| `/setstressall` | Admin Lv 3+ | `[value]` | Mengatur stres seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/takemoney` | Admin Lv 3+ | `[name/playerid] [value]` | Mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash` negatif) | Port dengan perubahan (digabung ke `/givemoney` delta negatif via `Econ_AdminGiveCash`) |
| `/togspy` | Admin Lv 3+ | `(tanpa argumen)` | Mengaktifkan mode intip chat lokal/PM pemain | Modul chat | Dibuang (berisiko melanggar privasi chat; investigasi cukup via log moderasi teraudit) |
| `/vsethealth` | Admin Lv 3+ | `[vehicle id] [health]` | Mengatur HP kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/arelease` | Admin Lv 4+ | `<ID/Name>` | Membebaskan pemain dari penahanan/jail polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/clearallchat` *(alias: /cac, /cca)* | Admin Lv 4+ | `(tanpa argumen)` | Membersihkan layar chat semua pemain online | Modul chat | Port dengan perubahan (notif pembersih & log `audit_logs`) |
| `/giveweap` | Admin Lv 4+ | `[playerid/PartOfName] [weaponid] [ammo]` | Memberikan senjata ke pemain target | Sistem senjata (belum ada) | Ditunda (modul senjata & anti-cheat senjata belum dibuat) |
| `/gotoco` | Admin Lv 4+ | `[x coordinate] [y coordinate] [z coordinate] [interior]` | Teleport admin ke koordinat X Y Z [Int] [VW] | Modul admin inti | Port apa adanya (+integrasi Tab Main -> Teleport to Coords di Irisan 4) |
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
| `/setbankmoney` *(alias: /setbmoney)* | Admin Lv 5+ | `[name/playerid] [value]` | Menetapkan saldo rekening bank pemain | API Ekonomi (perlu endpoint baru jika diperlukan) (tabel legacy: `player_characters`) | Port dengan perubahan (hanya setelah ada API ekonomi bank atomik + ledger, tidak boleh UPDATE langsung) |
| `/atoggle` | Admin Lv 6+ | `(tanpa argumen)` | Toggle notifikasi chat/alert admin | Modul admin inti | Port dengan perubahan (toggle notifikasi staff di panel `/tx`) |
| `/customnumber` | Admin Lv 6+ | `[playerid] [number]` | Mengubah nomor telepon karakter secara manual | Modul HP (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul telepon/HP belum dibuat) |
| `/customplate` | Admin Lv 6+ | `[VID] [Custom Plate]` | Mengatur plat nomor kustom kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/customrek` | Admin Lv 6+ | `[name/playerid] [new rekening]` | Mengubah nomor rekening bank karakter secara manual | Kolom `characters.bank_account` (tabel legacy: `player_characters`) | Dibuang (nomor rekening otomatis unik `10000000+id` di modul Ekonomi) |
| `/givemoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menambah/mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash`) | Port dengan perubahan (WAJIB via `Econ_AdminGiveCash` + ledger + alasan wajib) |
| `/giveredmoney` *(alias: /grm)* | Admin Lv 6+ | `[name/playerid] [ammount]` | Memberikan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/kickall` | Admin Lv 6+ | `(tanpa argumen)` | Mengeluarkan seluruh pemain online sekaligus | Modul kick | Dibuang (rawan abuse; maintenance cukup lewat `/schedulemt` + restart terkelola) |
| `/osetstars` | Admin Lv 6+ | `[player name]` | Memberikan status `Ex Start` offline | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/panel` | Admin Lv 6+ (atau RCON) | `(tanpa argumen)` | Membuka panel kontrol server (legacy dialog RCON) | Admin Panel CEF (`adminpanel`) | Port dengan perubahan (ganti total dialog RCON lama -> Admin Panel CEF `/tx` ala txAdmin; buang `SendRconCommand` password lock) |
| `/removeexstart` | Admin Lv 6+ | `[name/playerid]` | Mencabut status `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setadmin` *(alias: /setalevel)* | Admin Lv 6+ | `[name/playerid] [level]` | Mengatur level admin pemain online | Tabel `users.role`, `audit_logs` (tabel legacy: `player_characters`) | Port dengan perubahan (nama `/makeadmin`, hierarki ketat, `users.role`, auto-close `/tx`) |
| `/setadminname` *(alias: /setaname)* | Admin Lv 6+ | `[name/playerid] [admin name]` | Mengatur nama alias/samaran admin | Tabel `users` (opsional) (tabel legacy: `player_characters`) | Dibuang (server baru memakai nama akun/display konsisten dari `users` + rank `admin_ranks`) |
| `/setexstart` *(alias: /setstars)* | Admin Lv 6+ | `[name/playerid]` | Memberikan status khusus legacy `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setmoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menetapkan jumlah uang tunai pemain | API Ekonomi (`Econ_AdminSetCash`) (tabel legacy: `player_characters`) | Port dengan perubahan (WAJIB via `Econ_AdminSetCash` + ledger + alasan wajib) |
| `/setvip` | Admin Lv 6+ | `[playerid/Name] [level 0 - 3] [time (hari) 0 untuk permanent]` | Menetapkan tier & durasi VIP pemain | Sistem VIP (belum ada) | Ditunda (modul VIP/donasi belum dibuat) |
| `/stafflist` | Admin Lv 6+ | `(tanpa argumen)` | Menampilkan daftar staff lengkap termasuk status hide | Modul admin inti | Port dengan perubahan (lihat seluruh staff termasuk hidden; skala 0..5) |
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
| `/schedulemt` *(alias: /smt)* | Admin Lv 4+ | `[option] (jam, menit)` | Menjadwalkan countdown maintenance server | Core server | Port dengan perubahan (countdown terkelola & notif CEF, tanpa `gmx`) |
| `/gmessage` *(alias: /serverann)* | Admin Lv 5+ | `[pesan]` | Mengirim pesan pengumuman banner global server | HUD CEF + `audit_logs` | Port dengan perubahan (digabung ke Send Announcement `/ann` + `/tx`) |
| `/playnearsong` | Admin Lv 5+ | `<link>` | Memutar audio stream URL ke pemain sekitar | Audio stream eksternal | Dibuang (risiko privasi IP klien & URL eksternal) |
| `/setfaction` *(alias: /setfact)* | Admin Lv 5+ | `[name/playerid], [faction id] [pangkat]` | Mengatur faksi dan pangkat pemain | Modul Faksi (`characters.faction_id`) (tabel legacy: `player_characters`) | Ditunda (modul faksi belum dibuat) |
| `/setredmoney` *(alias: /srm)* | Admin Lv 5+ | `[name/playerid] [ammount]` | Menetapkan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/updatedb` *(alias: /backupdb, /saveall, /saveallplayer)* | Admin Lv 5+ | `(tanpa argumen)` | Memaksa simpan massal seluruh data ke DB secara sinkron/berat | DB lama (`player_characters`) | Dibuang (arsitektur baru menulis transaksi atomik async; tidak butuh flush massal) |
| `/achangename` | Admin Lv 6+ | `[name/playerid] [new name]` | Mengubah nama RP karakter pemain | Tabel `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (validasi format & unik `uq_characters_name`, 0 `%s`, log) |
| `/clearwarn` | Admin Lv 6+ | `[name/playerid]` | Menghapus/menonaktifkan semua warn aktif pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (WAJIB async `mysql_tquery`, soft-revoke, bukan `mysql_query` sinkron) |
| `/resetplaytime` | Admin Lv 6+ | `[name/playerid]` | Mereset counter playtime pemain | Tabel `characters.playtime_sec` | Dibuang (tidak perlu; merusak catatan aktivitas) |
| `/resetweapoff` | Admin Lv 6+ | `[player name]` | Menghapus senjata pemain offline di DB | Sistem senjata (tabel legacy: `player_characters`) | Ditunda (modul senjata belum dibuat) |
| `/addapoint` | Admin Lv 7+ | `[name/playerid] [amount (1 - 5)]` | Menambah poin report admin secara manual | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresetpoint` | Admin Lv 7+ | `[name/playerid]` | Mereset poin report admin (`Char_AdminPoint`) | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresign` | Admin Lv 7+ | `[ucp name]` | Menurunkan status admin offline via UCP | Tabel `player_characters` | Port dengan perubahan (demosi akun offline via `users.role = 0` + log) |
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
| `/addatm` | Admin Lv 5+ | `(tanpa argumen)` | Membuat titik ATM baru di lokasi admin | Tabel `atms` (Irisan 1 Ekonomi) | Port apa adanya (sudah terverifikasi di Ekonomi Irisan 1) |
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
| `/clearitems` | Admin Lv 6+ | `[name/playerid]` | Mengosongkan seluruh inventory pemain | Modul Inventory (`port-inventory`) | Port dengan perubahan (nama `/clearinv`; menunggu inventory terverifikasi) |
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
| `/apm` | Admin Lv 2+ | `[playerid/Name] [pesan]` | Mengirim pesan pribadi admin (bypass toggle PM) | Modul chat & admin | Port dengan perubahan (diselaraskan dengan DM txAdmin, tag `[Admin DM]`, log) |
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

## 3. Perbandingan Implementasi Saat Ini, Usulan Skema `003c`, dan Pemetaan Level

### 3.1 Kondisi Saat Ini pada Repositori (`main` @ `fe2e530`)

| Aspek | Server Lama (`GM-HOPE-3.0`) | Server Baru Saat Ini (`main`) | Kesenjangan yang Perlu Ditutup di `port-admin` |
|---|---|---|---|
| **Penyimpanan Level** | Per karakter (`player_characters.Char_Admin`, 0–7) | Per akun (`users.role TINYINT UNSIGNED`, 0–5; `002_m1_core_rp.sql:8`) | Pertahankan **per akun (`users.role`)**; tambahkan tabel referensi `admin_ranks` (0–5) agar nama rank, warna badge, dan batas durasi ban seragam di Pawn & CEF. |
| **Daftar Level** | 0..7 + `Ex Start` + hardcode 3 UCP | 0..5 tanpa nama resmi di DB | Standarkan 6 tingkat bersih (`0=Pemain`, `1=Helper`, `2=Moderator`, `3=Senior Admin`, `4=Head Admin`, `5=Owner`), tanpa `Ex Start` dan tanpa hardcode UCP. |
| **Matriks Hak Aksi** | Tersebar hardcode (`CheckAdmin`/`pAdmin < N`) | Tersebar hardcode (`Admin_HasLevel(playerid, N)`) | Satukan ke **matriks hak aksi terpusat** di `server/src/admin/admin_config.inc` (`E_ADMIN_ACTION` -> level minimal) yang dipakai server sekaligus pembangkit `capabilities` pada `admin:init`. |
| **Cek Hierarki** | Parsial (`>` pada kick/ban/warn) | **Belum ada sama sekali** (Lv 1 bisa `/kick` Lv 5; Lv 2 bisa `/ban` Lv 5!) | Wajibkan cek ketat `actorLevel > targetLevel` pada seluruh aksi moderasi & promosi/demosi. |
| **Perintah Admin (`main`)** | 309 command aktif | **16 command admin di `main`** (11 di `admin_cmds.inc`, 4 ekonomi, 1 inventory) + **8 di `port-inventory`** | Perluas bertahap dalam 5 irisan, dengan perintah panel utama **`/tx`** (alias `/ap`, `/admin`). |
| **Keamanan SQL & Cek Ban** | `%s` di banyak query + MyISAM | `admin_cmds.inc:174` masih memakai `%s`; cek ban (`auth_system.inc:310`) baru berjalan saat login password, **belum** saat `OnPlayerConnect` & `OnCharSelectedLoaded` | Hapus semua `%s` (hanya `%d` & `%e` + `NULLIF(%d,0)` / cabang query terpisah), simpan `expires_at` sebagai `DATETIME` waktu DB, dan cek ban di **3 titik** (`OnPlayerConnect`, autentikasi akun, dan saat karakter dimuat). |
| **Spectate vs Charselect** | `TogglePlayerSpectating` campur | Charselect memakai `TogglePlayerSpectating(playerid, true)` di `main.pwn:131,145` & `char_system.inc:502`, lalu keluar via `Player_SpawnCharacter` (`player_data.inc:235`) | Wajib pisahkan jalur Spectate Admin memakai flag **`pAdminSpectating`** + snapshot posisi/Int/VW agar tidak merusak `pLoggedIn`, `pSpawned`, maupun alur `/gantikarakter`. |
| **Waktu Jail & Mute** | `pJailTime--` per detik, mute hilang saat relog | `characters.jail_until INT UNSIGNED DEFAULT 0` (`002_m1_core_rp.sql:31`); belum ada mute/alasan/catatan | Gunakan **satu sumber waktu DB** (`DATETIME` / `UNIX_TIMESTAMP()` di SQL, **bukan `gettime()` Pawn**); tambah `player_warns` dan `player_notes`. |
| **Audit Log** | `adminlogs` tanpa PK/FK + SQLi `%s` | `audit_logs` terpadu aktif (`002_m1_core_rp.sql:66-80`) | Tetap pakai `audit_logs`, tambah indeks filter panel, dan pasang trigger `BEFORE UPDATE/DELETE` (oleh `root`) agar append-only di level DB. |
| **Integrasi Ekonomi** | `GiveMoney` / `UPDATE` langsung | `/setmoney` & `/givemoney` sudah lewat `Econ_AdminSetCash` / `Econ_AdminGiveCash` | Pertahankan 100%: panel `/tx` dan command admin **hanya** mengubah uang lewat `Econ_*` API. |

### 3.2 Usulan Skema Migrasi `003c` (Rancangan Saja — Belum Menulis File `.sql`)

Seluruh tabel menggunakan **`ENGINE=InnoDB`**, **`DEFAULT CHARSET=utf8mb4`**, **`COLLATE=utf8mb4_unicode_ci`**, FK eksplisit, dan **satu sumber waktu DB (`NOW()` / `CURRENT_TIMESTAMP` / `UNIX_TIMESTAMP()`)**. Migrasi bersifat idempoten dan dijalankan manual oleh pemilik sebagai `root` pada fase implementasi.

#### A. Tabel Baru `admin_ranks` (Referensi Metadata Level 0–5)
- `level TINYINT UNSIGNED NOT NULL` — `PRIMARY KEY` (`0..5`)
- `code VARCHAR(24) NOT NULL` — `UNIQUE KEY uq_admin_ranks_code` (`player`, `helper`, `moderator`, `senior_admin`, `head_admin`, `owner`)
- `display_name VARCHAR(32) NOT NULL` (`Pemain`, `Helper`, `Moderator`, `Senior Admin`, `Head Admin`, `Owner`)
- `color_hex CHAR(7) NOT NULL` (`#94A3B8`, `#38BDF8`, `#22C55E`, `#F59E0B`, `#FB7185`, `#EAB308`)
- `max_ban_minutes INT UNSIGNED NOT NULL DEFAULT 0` (`0` = tidak boleh ban; Lv 2 = `20160` [2 minggu, cocok dengan preset txAdmin]; Lv 3+ = `4294967295` / flag permanen diizinkan)
- `can_perm_ban TINYINT UNSIGNED NOT NULL DEFAULT 0` (`1` untuk Lv 3..5)
- `can_open_panel TINYINT UNSIGNED NOT NULL DEFAULT 0` (`1` untuk Lv 1..5)
- `updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP`

#### B. Perluasan Tabel `users`
- Pertahankan `users.role TINYINT UNSIGNED NOT NULL DEFAULT 0` sebagai sumber kebenaran level admin per akun.
- Tambah `admin_hidden TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER role` (persistensi `/ahide`, efektif untuk Lv 3+).
- Tambah `last_ip VARCHAR(45) NULL DEFAULT NULL` dan `last_serial VARCHAR(64) NULL DEFAULT NULL` *(disimpan saat connect/login untuk inspeksi Lv 5/RCON di sub-tab IDs & cek ban offline; tidak pernah ditampilkan di log umum atau UI selain sub-tab IDs Lv 5)*.
- Indeks: `KEY idx_users_role (role)`.

#### C. Perluasan Tabel `bans` (Sudah Ada di `002` — Soft-Revoke, Durasi Menit/Preset & `DATETIME`)
- Ubah `expires_at` dari `TIMESTAMP NULL` -> **`DATETIME NULL DEFAULT NULL`** (mendukung durasi melampaui 2038 dan dihitung 100% di SQL: `DATE_ADD(NOW(), INTERVAL %d MINUTE)`, atau `NULL` untuk permanen).
- Tambah `serial VARCHAR(64) NULL DEFAULT NULL AFTER ip` (opsional untuk pencocokan `GPCI` saat connect).
- Tambah `unbanned_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER active`
- Tambah `unbanned_by_name VARCHAR(24) NULL DEFAULT NULL AFTER unbanned_by_user_id`
- Tambah `unban_reason VARCHAR(160) NULL DEFAULT NULL AFTER unbanned_by_name`
- Tambah `unbanned_at DATETIME NULL DEFAULT NULL AFTER unban_reason`
- FK & Indeks: `fk_bans_unbanned_by -> users(id) ON DELETE SET NULL`, `KEY idx_bans_active_created (active, created_at)`, `KEY idx_bans_serial_active (serial, active)`.
- **Pengecekan ban di 3 titik:**
  1. **`OnPlayerConnect`:** cek `WHERE active=1 AND (expires_at IS NULL OR expires_at > NOW()) AND (ip='%e' OR (serial IS NOT NULL AND serial='%e')) LIMIT 1` -> bila cocok, tampilkan alasan/durasi lalu jadwalkan kick lebih awal.
  2. **Autentikasi Akun (`OnAuthPasswordChecked`):** cek berdasarkan `user_id`, `ip`, dan `serial`.
  3. **Saat Karakter Dimuat (`OnCharSelectedLoaded`):** cek ulang berdasarkan `user_id` sebelum `Player_SpawnCharacter` agar akun yang diban ketika sedang berada di layar pilih karakter tetap diblokir masuk kota.

#### D. Tabel Baru `player_warns` (Riwayat Peringatan — Tab `History`)
- `id INT UNSIGNED NOT NULL AUTO_INCREMENT` — `PRIMARY KEY`
- `user_id INT UNSIGNED NOT NULL` (FK `users.id` `ON DELETE CASCADE`)
- `char_id INT UNSIGNED NULL DEFAULT NULL` (FK `characters.id` `ON DELETE SET NULL`)
- `admin_user_id INT UNSIGNED NULL DEFAULT NULL` (FK `users.id` `ON DELETE SET NULL`)
- `admin_name VARCHAR(24) NOT NULL`
- `reason VARCHAR(160) NOT NULL`
- `active TINYINT UNSIGNED NOT NULL DEFAULT 1`
- `revoked_by_user_id INT UNSIGNED NULL DEFAULT NULL` (FK `users.id` `ON DELETE SET NULL`)
- `revoke_reason VARCHAR(160) NULL DEFAULT NULL`
- `revoked_at DATETIME NULL DEFAULT NULL`
- `created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP`
- Indeks: `KEY idx_warns_user_active (user_id, active, id)`, `KEY idx_warns_char_active (char_id, active)`.

#### E. Tabel Baru `player_notes` (Catatan Internal Admin — Sub-tab `Info` -> Player Notes)
- `id INT UNSIGNED NOT NULL AUTO_INCREMENT` — `PRIMARY KEY`
- `user_id INT UNSIGNED NOT NULL` (FK `users.id` `ON DELETE CASCADE`)
- `author_user_id INT UNSIGNED NULL DEFAULT NULL` (FK `users.id` `ON DELETE SET NULL`)
- `author_name VARCHAR(24) NOT NULL`
- `note VARCHAR(255) NOT NULL`
- `active TINYINT UNSIGNED NOT NULL DEFAULT 1` *(soft-archive `active=0`, tanpa `DELETE`)*
- `archived_by_user_id INT UNSIGNED NULL DEFAULT NULL` (FK `users.id` `ON DELETE SET NULL`)
- `archived_at DATETIME NULL DEFAULT NULL`
- `created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP`
- `updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP`
- Indeks: `KEY idx_notes_user_active (user_id, active, id)`.

#### F. Perluasan Tabel `characters` — Aturan Satu Sumber Waktu DB (Jail & Mute)
- **Aturan Wajib (Konsisten dengan Ekonomi):** **DILARANG** memakai `gettime()` Pawn untuk menghitung atau menyimpan waktu akhir jail/mute. Seluruh penulisan dan perhitungan sisa durasi WAJIB berasal dari jam database MariaDB (`NOW()` / `UNIX_TIMESTAMP()` / `TIMESTAMPDIFF()`).
- **Kolom tambahan pada `characters`:**
  - `jail_expires_at DATETIME NULL DEFAULT NULL AFTER jail_until`
  - `jail_reason VARCHAR(160) NULL DEFAULT NULL AFTER jail_expires_at`
  - `jail_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER jail_reason`
  - `mute_expires_at DATETIME NULL DEFAULT NULL AFTER jail_by_user_id`
  - `mute_reason VARCHAR(160) NULL DEFAULT NULL AFTER mute_expires_at`
  - `mute_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER mute_reason`
- **Alur waktu DB:**
  - Saat menjail/mute `M` menit: `UPDATE characters SET jail_expires_at = DATE_ADD(NOW(), INTERVAL %d MINUTE), jail_until = UNIX_TIMESTAMP(DATE_ADD(NOW(), INTERVAL %d MINUTE)), jail_reason = '%e', jail_by_user_id = %d WHERE id = %d` *(kolom lama `jail_until` dari `002` hanya diisi nilai `UNIX_TIMESTAMP(...)` dari SQL bila dibutuhkan kompatibilitas, sedangkan sumber kebenaran adalah `jail_expires_at DATETIME`)*.
  - Saat unjail/unmute: `SET jail_expires_at = NULL, jail_until = 0, jail_reason = NULL`.
  - Saat karakter dimuat (`OnCharSelectedLoaded`): query mengambil `IF(jail_expires_at IS NOT NULL, GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), jail_expires_at)), 0) AS jail_rem_sec` dan `IF(mute_expires_at IS NOT NULL, GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), mute_expires_at)), 0) AS mute_rem_sec`. Server hanya menghitung mundur sisa detik tersebut selama sesi berjalan dan memverifikasi ulang saat habis.
- FK & Indeks: `fk_char_jail_by -> users(id) ON DELETE SET NULL`, `fk_char_mute_by -> users(id) ON DELETE SET NULL`, `KEY idx_characters_jail_exp (jail_expires_at)`, `KEY idx_characters_mute_exp (mute_expires_at)`.

#### G. `audit_logs` + Trigger Append-Only (`BEFORE UPDATE` / `BEFORE DELETE`)
- Tetap memakai tabel `audit_logs` yang sudah ada (`002_m1_core_rp.sql:66-80`) dengan indeks tambahan `KEY idx_audit_cat_id (category, id)` dan `KEY idx_audit_action_id (action, id)`.
- **Kategori konvensi:** `admin` (aksi moderasi/panel), `admin_sec` (penolakan hak, pelanggaran hierarki, rate limit, dan **setiap akses `view_identifiers`**), `economy` (perubahan uang via `Econ_*`), `auth` (login/ban).
- **Trigger Append-Only di `003c` (dibuat oleh pemilik sebagai `root`):**
  - `trg_audit_logs_no_update` (`BEFORE UPDATE ON audit_logs FOR EACH ROW`): `SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'audit_logs bersifat append-only (UPDATE ditolak)';`
  - `trg_audit_logs_no_delete` (`BEFORE DELETE ON audit_logs FOR EACH ROW`): `SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'audit_logs bersifat append-only (DELETE ditolak)';`
- **Dampak Operasional Trigger (Wajib Dipahami):**
  - Melindungi jejak audit secara nyata di mesin MariaDB dari modifikasi/penghapusan oleh akun aplikasi `sampuser` maupun bug kode.
  - **Pembersihan/arsip log lama (*retention pruning*)** tidak bisa dijalankan lewat `DELETE` biasa; pemilik harus menjalankannya secara sadar sebagai **`root`** pada jendela maintenance (ekspor arsip -> `DROP TRIGGER trg_audit_logs_no_delete;` -> hapus baris di bawah tanggal retensi -> `CREATE TRIGGER` kembali; atau memigrasikan `audit_logs` ke tabel berpartisi bulanan bila volume sudah besar).

#### H. Tabel Baru `admin_reports` (Irisan 5 — Report & Ask)
- `id INT UNSIGNED PK AI`, `kind ENUM('report','ask')`, `reporter_user_id INT UNSIGNED NOT NULL`, `reporter_char_id INT UNSIGNED NULL`, `target_char_id INT UNSIGNED NULL`, `message VARCHAR(200) NOT NULL`, `status ENUM('open','claimed','resolved','dismissed') DEFAULT 'open'`, `handled_by_user_id INT UNSIGNED NULL`, `resolution_note VARCHAR(200) NULL`, `created_at DATETIME DEFAULT CURRENT_TIMESTAMP`, `closed_at DATETIME NULL`.
- FK ke `users(id)` & `characters(id)`, indeks `(status, created_at)` dan `(reporter_user_id, status)`.

#### I. Hak `sampuser` dan Penegakan Kebijakan Tanpa `DELETE`
- **Fakta Teknis MariaDB/MySQL:** Pada sistem hak akses MariaDB/MySQL, **hak tingkat tabel (`GRANT ... ON samp_cef_rp.tbl`) bersifat *additive* (union) dan TIDAK dapat mempersempit hak tingkat database (`GRANT SELECT, INSERT, UPDATE, DELETE ON samp_cef_rp.*`)** yang sudah dimiliki `sampuser`. Oleh karena itu, skema ini **tidak mengklaim** pembatasan `DELETE` per tabel lewat `GRANT` semata.
- **Penegakan Nyata Berlapis:**
  1. **Tanpa DDL untuk `sampuser`:** `sampuser` tetap hanya memiliki DML (tanpa `CREATE`, `ALTER`, `DROP`, `TRIGGER`, `GRANT`). Seluruh migrasi `003c` dijalankan pemilik sebagai `root`.
  2. **Kebijakan Kode + Uji Statis Otomatis:** Seluruh kode di `server/src/` **dilarang** memuat `DELETE FROM` pada 5 tabel (`bans`, `player_warns`, `player_notes`, `admin_reports`, `audit_logs`) — seluruh pembatalan memakai soft-revoke (`active = 0` / `status = 'dismissed'`). Diverifikasi otomatis lewat pencarian kode (`git grep`) + skrip uji statis (Kasus Uji **A-20**).
  3. **Penegakan Mesin DB pada `audit_logs`:** Trigger `trg_audit_logs_no_update` dan `trg_audit_logs_no_delete` (bagian G) menolak mutasi/hapus secara keras di level MariaDB (`SQLSTATE 45000`).

#### J. Bootstrap Owner (`role = 5`) & Keamanan `rcon_password`
Prosedur dijalankan manual oleh pemilik sebagai **`root`** (tidak dijalankan oleh server/agen):
1. **Pemeriksaan Pra-Migrasi (sebelum menjalankan `003c`):**
   - Jalankan query inspeksi pada tabel `users`:
     - `SELECT id, username, role FROM users WHERE role > 0 ORDER BY role DESC, id ASC;`
     - `SELECT id, username, role FROM users WHERE role > 5;`
   - Pastikan tidak ada nilai `role` di luar `0..5` (jika ada sisa uji dengan `role > 5`, normalkan terlebih dahulu ke `0..5` sebelum mengaktifkan referensi `admin_ranks`).
2. **Bootstrap Akun Pemilik di Akhir `003c`:**
   - Pastikan akun pemilik sudah terdaftar melalui alur pendaftaran normal (sehingga hash kata sandi bcrypt/argon valid).
   - Tetapkan akun pemilik menjadi Owner (`role = 5`):
     - `UPDATE users SET role = 5 WHERE username = '<NAMA_AKUN_PEMILIK>' LIMIT 1;`
   - Verifikasi hasil:
     - `SELECT id, username, role FROM users WHERE role = 5;` *(pastikan hanya akun pemilik yang terdaftar sebagai `role = 5`)*.
3. **Keamanan `rcon_password` Server Baru:**
   - Nilai `rcon_password` pada konfigurasi server baru (`server/config.json`) **wajib unik, acak dan kuat, berbeda dari seluruh password lama di `GM-HOPE-3.0`, dan TIDAK BOLEH pernah di-commit ke repositori** (disimpan lokal di luar pelacakan Git / file konfigurasi ter-ignore).

### 3.3 Tabel Pemetaan Level Lama (`0..7`) -> Level Baru (`0..5`) untuk Semua Command yang Diport

Tabel berikut memetakan seluruh **101 command admin lama** yang diport (termasuk yang sudah ada di `main` / `port-inventory` dan yang direncanakan pada Irisan 1–5) dari skala lama **`0..7`** ke skala baru **`0..5`**, ditambah **3 command pemain** (`/id`, `/report`, `/ask`). Item bertanda **`[KEPUTUSAN]`** mengalami perubahan tingkat wewenang signifikan dan memerlukan persetujuan pemilik.

| Command Lama | Level Lama (`0..7`) | Command / Fitur Baru | Level Baru (`0..5`) | Irisan | Perubahan Level & Alasan |
|---|---|---|---|---|---|
| `/arevive` | Admin Lv 1+ (+Ex Start) | /revive | Lv 1+ | Sudah ada (+Heal Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/gethere` | Admin Lv 1+ (+Ex Start) | /gethere | Lv 1+ | Sudah ada (diperketat Ir. 1, +Bring Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/goto` | Admin Lv 1+ (+Ex Start) | /goto | Lv 1+ | Sudah ada (+Tab Players Ir. 2) | Sama (Lv 1+ -> Lv 1+) |
| `/kick` | Admin Lv 1+ (+Ex Start) | /kick | Lv 1+ | Sudah ada (diperketat Ir. 1) | Sama (Lv 1+ -> Lv 1+) |
| `/ahelp` | Admin Lv 2+ | /ahelp | Lv 1+ | Sudah ada (diperbarui Ir. 1) | Turun (Lv 2 -> Lv 1+): Helper wajib bisa melihat daftar perintahnya sendiri |
| `/ban` | Admin Lv 2+ (fitur penuh Lv 3+) | /ban | Lv 2+ (temp <=14h) / Lv 3+ (perm) | Sudah ada (diperbaiki Ir. 1 & Ir. 3) | Sama (Lv 2+ temp / Lv 3+ perm) |
| `/gotoatm` | Admin Lv 3+ | /gotoatm | Lv 2+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 3 -> Lv 2+): navigasi inspeksi ATM |
| `/sethbe` | Admin Lv 3+ | /setneeds | Lv 2+ | Sudah ada (M1) | Turun (Lv 3 -> Lv 2+): digabung ke `/setneeds` |
| `/sethp` | Admin Lv 3+ | /sethp | Lv 2+ | Sudah ada (diperketat Ir. 1) | Turun (Lv 3 -> Lv 2+): selaras dengan wewenang Moderator saat ini |
| `/setstress` | Admin Lv 3+ | /setneeds | Lv 2+ | Sudah ada (M1) | Turun (Lv 3 -> Lv 2+): digabung ke `/setneeds` |
| `/takemoney` | Admin Lv 3+ | /givemoney (-) | Lv 3+ | Sudah ada (Ekonomi Ir. 1) | Sama (Lv 3+ -> Lv 3+) |
| `/addatm` | Admin Lv 5+ | /addatm | Lv 4+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 5 -> Lv 4+): skala 0..5, Head Admin |
| `/removeatm` | Admin Lv 5+ | /delatm | Lv 4+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 5 -> Lv 4+): skala 0..5, Head Admin |
| `/givemoney` | Admin Lv 6+ | /givemoney | Lv 3+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 6 -> Lv 3+): skala baru 0..5, Senior Admin + audit ledger penuh |
| `/setadmin` | Admin Lv 6+ | /makeadmin | Lv 5 / RCON | Sudah ada (diperketat Ir. 1) | Turun skala (Lv 6 -> Lv 5 / RCON): puncak skala baru 0..5 |
| `/setmoney` | Admin Lv 6+ | /setmoney | Lv 3+ | Sudah ada (Ekonomi Ir. 1) | Turun (Lv 6 -> Lv 3+): skala baru 0..5, Senior Admin + audit ledger penuh |
| `/resetinv` | Admin Lv 5+ | /clearinv | Lv 3+ | Menunggu `port-inventory` | Turun (Lv 5 -> Lv 3+): digabung ke `/clearinv` |
| `/addgudang` | Admin Lv 6+ | /addstorage | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/addwarung` | Admin Lv 6+ | /addshop | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/clearitems` | Admin Lv 6+ | /clearinv | Lv 3+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 3+): sesuai `port-inventory` |
| `/giveitem` | Admin Lv 6+ | /beriitem | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): sesuai M1/Irisan 2, menunggu verifikasi |
| `/gotogudang` | Admin Lv 6+ | /gotostorage | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): navigasi inspeksi loker |
| `/gotowarung` | Admin Lv 6+ | /gotoshop | Lv 2+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 2+): navigasi inspeksi toko |
| `/removegudang` | Admin Lv 6+ | /delstorage | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/removewarung` | Admin Lv 6+ | /delshop | Lv 4+ | Menunggu `port-inventory` | Turun (Lv 6 -> Lv 4+): skala 0..5 |
| `/admins` | Pemain (Lv 0) | /admins | Lv 0 (publik) | Irisan 1 | Sama (Lv 0 -> Lv 0, detail tambahan Lv 3+) |
| `/a` | Admin Lv 1+ (+Ex Start) | /a | Lv 1+ | Irisan 1 | Sama (Lv 1+ -> Lv 1+) |
| `/aduty` | Admin Lv 1+ | /aduty | Lv 1+ | Irisan 1 | Sama (Lv 1+ -> Lv 1+) |
| `/astats` | Admin Lv 1+ (+Ex Start) | /astats | Lv 1+ | Irisan 1 (+Ir. 2 `/tx`) | Sama (Lv 1+ -> Lv 1+) |
| `/setint` | Admin Lv 1+ | /setint | Lv 2+ | Irisan 1 | Naik (Lv 1 -> Lv 2+): cegah Helper memindahkan pemain ke interior acak |
| `/setvw` | Admin Lv 1+ | /setvw | Lv 2+ | Irisan 1 | Naik (Lv 1 -> Lv 2+): cegah Helper memindahkan pemain ke VW terisolasi |
| `/slap` | Admin Lv 1+ (+Ex Start) | /slap | Lv 1+ | Irisan 1 | Sama (Lv 1+ -> Lv 1+) |
| `/apm` | Admin Lv 2+ | /dm (alias `/apm`) | Lv 1+ | Irisan 1 (+Ir. 2 `/tx`) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: Helper butuh kirim DM bantuan ke pemain |
| `/freeze` | Admin Lv 2+ | /freeze | Lv 1+ | Irisan 1 (+Ir. 2 `/tx`) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: agar Helper bisa menahan pelaku pelanggaran sementara menunggu Moderator |
| `/togooc` | Admin Lv 2+ | /togooc | Lv 2+ | Irisan 1 | Sama (Lv 2+ -> Lv 2+) |
| `/unfreeze` | Admin Lv 2+ | /unfreeze | Lv 1+ | Irisan 1 (+Ir. 2 `/tx`) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: pasangan `/freeze` |
| `/ahide` | Admin Lv 3+ | /ahide | Lv 3+ | Irisan 1 | Sama (Lv 3+ -> Lv 3+) |
| `/setam` | Admin Lv 3+ | /setarmour | Lv 2+ | Irisan 1 | Turun (Lv 3 -> Lv 2+): setara `/sethp` |
| `/clearallchat` | Admin Lv 4+ | /clearallchat | Lv 3+ | Irisan 1 | Turun (Lv 4 -> Lv 3+): skala 0..5 |
| `/gotoco` | Admin Lv 4+ | /gotoco | Lv 2+ | Irisan 1 (+Ir. 4 `/tx`) | Turun (Lv 4 -> Lv 2+): koordinat teleport Moderator+ |
| `/setskin` | Admin Lv 4+ | /setskin | Lv 2+ | Irisan 1 | Turun (Lv 4 -> Lv 2+): skala 0..5, koreksi skin karakter |
| `/settime` | Admin Lv 4+ | /settime | Lv 3+ | Irisan 1 | Turun (Lv 4 -> Lv 3+): skala 0..5 |
| `/setweather` | Admin Lv 4+ | /setweather | Lv 3+ | Irisan 1 | Turun (Lv 4 -> Lv 3+): skala 0..5 |
| `/stafflist` | Admin Lv 6+ | /stafflist | Lv 3+ | Irisan 1 | Turun (Lv 6 -> Lv 3+): skala baru 0..5 |
| `/checknetwork` | Admin Lv 1+ | `/tx` Tab Dashboard | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/listafk` | Admin Lv 1+ (+Ex Start) | `/tx` Tab Players (filter) | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/onlinelist` | Admin Lv 1+ (+Ex Start) | `/tx` Tab Players | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/spec` | Admin Lv 1+ (+Ex Start) | /spec (dan `/tx` Spectate) | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/warning` | Admin Lv 1+ | /warn / `/dm` | Lv 1+ | Irisan 2 | Sama (Lv 1+ -> Lv 1+) |
| `/warn` | Admin Lv 2+ | /warn (dan `/tx` Warn) | Lv 1+ | Irisan 2 (+History Ir. 3) | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: selaras alur txAdmin agar Helper dapat memberi peringatan tercatat |
| `/atoggle` | Admin Lv 6+ | `/tx` Pengaturan Notif | Lv 1+ | Irisan 2 | Turun (Lv 6 -> Lv 1+): preferensi pribadi tiap staff |
| `/panel` | Admin Lv 6+ (atau RCON) | /tx (alias `/ap`, `/admin`) | Lv 1+ | Irisan 2 | Turun (Lv 6 -> Lv 1+): panel berbasis matriks hak aksi, tiap tab/tombol disaring sesuai level |
| `/ajail` | Admin Lv 1+ | /ajail | Lv 1+ | Irisan 3 | Sama (Lv 1+ -> Lv 1+) |
| `/aka` | Admin Lv 1+ | /aka | Lv 5 / RCON | Irisan 3 | Naik signifikan (Lv 1 -> Lv 5/RCON) [KEPUTUSAN]: membuka korelasi IP/alt-account |
| `/akaip` | Admin Lv 1+ | /akaip | Lv 5 / RCON | Irisan 3 | Naik signifikan (Lv 1 -> Lv 5/RCON) [KEPUTUSAN]: privasi data IP |
| `/checkucp` | Admin Lv 1+ (+Ex Start) | /checkakun | Lv 2+ | Irisan 3 | Naik (Lv 1 -> Lv 2+) |
| `/getip` | Admin Lv 1+ (+Ex Start) | /getip (dan `/tx` IDs) | Lv 5 / RCON | Irisan 3 | Naik signifikan (Lv 1 -> Lv 5/RCON) [KEPUTUSAN]: privasi data IP & serial, hanya level tertinggi + audit wajib |
| `/jail` | Admin Lv 1+ (+Ex Start) | /jail | Lv 2+ | Irisan 3 | Naik (Lv 1 -> Lv 2+) [KEPUTUSAN]: pemenjaraan karakter mengganggu alur RP penuh, ditetapkan mulai Moderator |
| `/ostats` | Admin Lv 1+ (+Ex Start) | /ostats | Lv 2+ | Irisan 3 | Naik (Lv 1 -> Lv 2+): inspeksi data offline mulai Moderator |
| `/unjail` | Admin Lv 1+ (+Ex Start) | /unjail | Lv 2+ | Irisan 3 | Naik (Lv 1 -> Lv 2+): pasangan `/jail` |
| `/awarn` | Admin Lv 2+ | /awarn (dan `/tx` History) | Lv 1+ | Irisan 3 | Turun (Lv 2 -> Lv 1+): Helper perlu melihat riwayat warn sebelum menindak |
| `/banip` | Admin Lv 2+ | /banip | Lv 4+ | Irisan 3 | Naik (Lv 2 -> Lv 4+): ban IP berdampak luas (shared NAT/warnet) |
| `/mute` | Admin Lv 2+ | /mute | Lv 1+ | Irisan 3 | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: Helper menangani spam chat ringan dengan durasi terbatas (maks 60m di Lv 1) |
| `/ojail` | Admin Lv 2+ | /ojail | Lv 2+ | Irisan 3 | Sama (Lv 2+ -> Lv 2+) |
| `/owarn` | Admin Lv 2+ | /owarn | Lv 2+ | Irisan 3 | Sama (Lv 2+ -> Lv 2+) |
| `/unban` | Admin Lv 2+ | /unban (dan `/tx` Daftar Ban) | Lv 2+ (ban sendiri) / Lv 3+ (semua) | Irisan 3 | Sama/diperketat (Lv 2+ -> Lv 2+ ban sendiri / Lv 3+ semua ban) |
| `/unbanip` | Admin Lv 2+ | /unbanip | Lv 4+ | Irisan 3 | Naik (Lv 2 -> Lv 4+): pasangan `/banip` |
| `/unmute` | Admin Lv 2+ | /unmute | Lv 1+ | Irisan 3 | Turun (Lv 2 -> Lv 1+) [KEPUTUSAN]: pasangan `/mute` |
| `/unwarn` | Admin Lv 2+ | /unwarn | Lv 2+ | Irisan 3 | Sama (Lv 2+ -> Lv 2+) |
| `/blockucp` | Admin Lv 3+ | /ban / `/oban` | Lv 2+ / Lv 3+ | Irisan 3 | Sama (Lv 3+ -> Lv 2+ temp / Lv 3+ offline & perm) |
| `/oban` | Admin Lv 3+ | /oban | Lv 3+ | Irisan 3 | Sama (Lv 3+ -> Lv 3+) |
| `/clearwarn` | Admin Lv 6+ | /clearwarn | Lv 4+ | Irisan 3 | Turun (Lv 6 -> Lv 4+): skala 0..5, Head Admin |
| `/dveh` | Admin Lv 1+ (+Ex Start) | `/tx` Delete Vehicle (dikendarai) | Lv 2+ | Irisan 4 | Naik (Lv 1 -> Lv 2+): cegah penghapusan kendaraan tak sengaja oleh Helper |
| `/gotols` | Admin Lv 1+ (+Ex Start) | /gotols | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/gotosf` | Admin Lv 1+ (+Ex Start) | /gotosf | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/ntag` | Admin Lv 1+ (+Ex Start) | `/tx` Toggle Player IDs | Lv 1+ | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/sendto` | Admin Lv 1+ (+Ex Start) | /sendto | Lv 2+ | Irisan 4 | Naik (Lv 1 -> Lv 2+): memindahkan pemain lain ke lokasi preset |
| `/tpm` | Admin Lv 1+ (+Ex Start) | OnPlayerClickMap (`/tx` Waypoint) | Lv 1+ (wajib duty) | Irisan 4 | Sama (Lv 1+ -> Lv 1+) |
| `/ann` | Admin Lv 2+ | /ann (dan `/tx` Tab Main) | Lv 2+ | Irisan 4 | Sama (Lv 2+ -> Lv 2+) |
| `/areviveall` | Admin Lv 2+ | /healall (dan `/tx` Heal All) | Lv 4+ | Irisan 4 | Naik (Lv 2 -> Lv 4+) [KEPUTUSAN]: aksi massal ke seluruh server dibatasi Head Admin+ |
| `/respawnrad` | Admin Lv 2+ | `/tx` Clear Area (kendaraan kosong) | Lv 3+ | Irisan 4 | Naik (Lv 2 -> Lv 3+): aksi area berdampak ke banyak kendaraan |
| `/sendtoplayer` | Admin Lv 2+ | /sendtoplayer | Lv 2+ | Irisan 4 | Sama (Lv 2+ -> Lv 2+) |
| `/afix` | Admin Lv 3+ | `/tx` Fix Vehicle (dikendarai) | Lv 2+ | Irisan 4 | Turun (Lv 3 -> Lv 2+): perbaikan kendaraan dikendarai |
| `/annp` | Admin Lv 3+ | /annp | Lv 2+ | Irisan 4 | Turun (Lv 3 -> Lv 2+): selaras `/ann` |
| `/sethpall` | Admin Lv 3+ | /healall | Lv 4+ | Irisan 4 | Naik (Lv 3 -> Lv 4+): aksi massal |
| `/gmessage` | Admin Lv 5+ | /ann (banner global) | Lv 2+ | Irisan 4 | Turun (Lv 5 -> Lv 2+): disatukan dengan `/ann` |
| `/ans` | Admin Lv 1+ (+Ex Start) | /ans | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/ar` | Admin Lv 1+ (+Ex Start) | /ar | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/asks` | Admin Lv 1+ (+Ex Start) | /asks (dan `/tx` Tiket) | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/fixes` | Admin Lv 1+ (+Ex Start) | /fixes | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/near` | Admin Lv 1+ | /near | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/reports` | Admin Lv 1+ (+Ex Start) | /reports (dan `/tx` Tiket) | Lv 1+ | Irisan 5 | Sama (Lv 1+ -> Lv 1+) |
| `/changegender` | Admin Lv 3+ | /changegender | Lv 3+ | Irisan 5 | Sama (Lv 3+ -> Lv 3+) |
| `/clearask` | Admin Lv 3+ | /clearask | Lv 3+ | Irisan 5 | Sama (Lv 3+ -> Lv 3+) |
| `/clearreports` | Admin Lv 3+ | /clearreports | Lv 3+ | Irisan 5 | Sama (Lv 3+ -> Lv 3+) |
| `/schedulemt` | Admin Lv 4+ | /schedulemt | Lv 4+ | Irisan 5 | Sama (Lv 4+ -> Lv 4+) |
| `/setlevel` | Admin Lv 4+ | /setlevel | Lv 4+ | Irisan 5 | Sama (Lv 4+ -> Lv 4+) |
| `/noclip` | Admin Lv 5+ | /noclip (dan `/tx` Mode NoClip) | Lv 3+ (wajib duty) | Irisan 5 | Turun (Lv 5 -> Lv 3+): skala 0..5, Senior Admin on-duty |
| `/setbankmoney` | Admin Lv 5+ | /setbankmoney | Lv 4+ | Irisan 5 | Turun (Lv 5 -> Lv 4+): skala 0..5, Head Admin |
| `/achangename` | Admin Lv 6+ | /achangename | Lv 4+ | Irisan 5 | Turun (Lv 6 -> Lv 4+): skala 0..5, Head Admin |
| `/aresign` | Admin Lv 7+ | /makeadmin 0 (offline) | Lv 5 / RCON | Irisan 5 | Turun skala (Lv 7 -> Lv 5 / RCON): puncak skala baru 0..5 |
| `/ask` | Pemain (Lv 0) | /ask | Lv 0 (Pemain) | Irisan 5 | Sama (Lv 0 -> Lv 0): perintah pemain umum |
| `/id` | Pemain (Lv 0) | /id | Lv 0 (Pemain) | Irisan 1 | Sama (Lv 0 -> Lv 0): perintah pemain umum |
| `/report` | Pemain (Lv 0) | /report | Lv 0 (Pemain) | Irisan 5 | Sama (Lv 0 -> Lv 0): perintah pemain umum |

---

## 4. Pemetaan Fitur txAdmin (`docs/reference/txadmin-menu.md`) -> open.mp / SA-MP

Acuan lengkap fitur disalin di [`docs/reference/txadmin-menu.md`](../reference/txadmin-menu.md). Seluruh item dari dokumen referensi dipetakan satu per satu di bawah ini.

### 4.1 Tabel Pemetaan Lengkap Setiap Fitur Referensi txAdmin

| No | Tab / Bagian txAdmin | Fitur Referensi txAdmin | Padanan Teknis open.mp / SA-MP | Bisa / Tidak | Risiko Utama | Irisan Pengerjaan |
|---:|---|---|---|---|---|---|
| 1 | Pembukaan Menu | Perintah `/tx` & keybind FiveM (`Settings > Key Bindings`) | Perintah utama **`/tx`** (alias **`/ap`**, **`/admin`**) membuka `BROWSER_ID_ADMIN` (CEF). Keybind global kustom ala FiveM tidak ada secara native di SA-MP (`OnPlayerKeyStateChange` hanya menangkap tombol aksi GTA terbatas). | **Bisa (via `/tx`, `/ap`, `/admin`)**; keybind bebas **Tidak native** | Konflik tombol aksi GTA jika memaksa keybind `OnPlayerKeyStateChange` | **Irisan 2** |
| 2 | Tab Main — Player Mode | **Normal** (matikan NoClip, God Mode, Super Jump) | Reset flag `pAdminGodMode = false`, hentikan NoClip bila aktif, pulihkan `SetPlayerHealth(playerid, 100.0)` & `SetPlayerArmour` normal. | **Bisa** | Lupa pulihkan HP dari nilai tinggi (godmode) saat off-duty/normal | **Irisan 4** *(reset NoClip ditambah di Ir. 5)* |
| 3 | Tab Main — Player Mode | **NoClip** (terbang menembus dinding & invisible) | Kamera terbang kustom (`AttachCameraToPlayerObject` + kontrol arah WASD/mouse) + sembunyikan/pindah posisi tubuh admin dengan aman (`pAdminNoClip`). | **Bisa (implementasi kustom)** | Sinkronisasi posisi, anticheat false-positive, dan konflik dengan spectate/charselect | **Irisan 5** *(irisan terpisah di akhir)* |
| 4 | Tab Main — Player Mode | **God Mode** (kebal segala damage) | Flag `pAdminGodMode` + blokir/pulihkan HP pada `OnPlayerTakeDamage` / `SetPlayerHealth` tinggi terkontrol (hanya saat on-duty; otomatis mati bila off-duty atau level turun). | **Bisa (parsial — jatuh ekstrim/ledakan perlu guard `OnPlayerTakeDamage`)** | Penyalahgunaan saat RP jika lupa dimatikan -> wajib badge `[GOD]` + wajib on-duty + log | **Irisan 4** |
| 5 | Tab Main — Player Mode | **Super Jump** (tinggi lompatan & lari drastis) | Tidak ada native SA-MP untuk *jump multiplier* atau *sprint speed*; emulasi via `SetPlayerVelocity` berisiko konflik anti-cheat & tidak mulus. | **Tidak (native) -> Ditunda / Dibuang** | Desync klien & false-positive anti-cheat speed/airbreak | **Dibuang / Ditunda** |
| 6 | Tab Main — Teleport | **Teleport to Waypoint** | Callback native **`OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)`** (aktif saat admin on-duty / toggle waypoint aktif) -> simpan posisi sebelumnya (`Teleport Back`), lalu `SetPlayerPosFindZ` / `SetVehiclePos`. | **Bisa** | `fZ` dari peta sering `0.0` di area belum ter-stream -> perlu `SetPlayerPosFindZ` + pengaman tinggi Z | **Irisan 4** |
| 7 | Tab Main — Teleport | **Teleport to Coords** (`X, Y, Z`) | Input `X, Y, Z` (+ opsional `Int`, `VW`) di panel `/tx` & command `/gotoco`; validasi batas koordinat map (`-3000..3000` dsb.), simpan posisi sebelumnya, lalu `SetPlayerPos`. | **Bisa** | Koordinat NaN/ekstrim bikin jatuh ke void -> validasi rentang di server | **Irisan 1** (`/gotoco`) + **Irisan 4** (UI Tab Main) |
| 8 | Tab Main — Teleport | **Teleport Back** | Simpan stack/slot posisi terakhir (`pLastTpX/Y/Z/A/Int/VW`) setiap kali admin menjalankan Go To, Waypoint, atau Teleport Coords -> tombol **Teleport Back** mengembalikan posisi tsb. | **Bisa** | State kosong jika belum pernah teleport -> tampilkan feedback rapi | **Irisan 4** |
| 9 | Tab Main — Vehicle | **Spawn Vehicle** (berdasarkan nama model) | `CreateVehicle` / `AddStaticVehicleEx` — membutuhkan manajemen ID kendaraan, cleanup, ownership, dan anti-abuse modul kendaraan resmi. | **Ditunda** *(menunggu modul kendaraan)* | Kebocoran slot kendaraan & tabrakan dengan sistem kepemilikan/bahan bakar kelak | **Ditunda** *(sampai modul kendaraan)* |
| 10 | Tab Main — Vehicle | **Fix Vehicle** | `RepairVehicle(vid)` + `SetVehicleHealth(vid, 1000.0)` **khusus untuk kendaraan yang sedang dikendarai admin** (`IsPlayerInAnyVehicle`). | **Bisa** | Penyalahgunaan memperbaiki kendaraan RP -> catat ke `audit_logs` | **Irisan 4** *(kendaraan dikendarai dulu)* |
| 11 | Tab Main — Vehicle | **Delete Vehicle** | `DestroyVehicle(vid)` **khusus kendaraan yang sedang dikendarai admin** pada tahap awal *(bukan kendaraan permanen milik pemain begitu modul kendaraan hadir)*. | **Bisa (terbatas kendaraan dikendarai)** | Menghapus kendaraan yang sedang ditumpangi pemain lain atau kendaraan DB kelak -> cek penumpang & log | **Irisan 4** *(kendaraan dikendarai dulu)* |
| 12 | Tab Main — Vehicle | **Boost Vehicle** | `SetVehicleVelocity` multiplier pada kendaraan yang dikendarai. | **Bisa secara teknis -> Ditunda / Dibuang** | Rawan memicu anti-cheat speedhack & merusak RP; tidak esensial bagi moderasi | **Dibuang / Ditunda** |
| 13 | Tab Main — Heal | **Heal Self** | Memanggil alur `/revive` pada diri sendiri (HP 100, lapar/haus 100, stres 0, cabut knockdown, sinkron HUD CEF + `audit_logs`). | **Bisa** | Penyalahgunaan saat baku tembak/RP -> catat ke `audit_logs` | **Irisan 1** (`/revive`) + **Irisan 4** (UI Tab Main) |
| 14 | Tab Main — Heal | **Heal All Players** | Iterasi semua pemain `pLoggedIn` -> pulihkan HP/needs/knockdown + sinkron HUD; wajib konfirmasi 2 tahap, cooldown, dan log. | **Bisa** | Dampak luas ke seluruh skenario RP aktif -> batasi **Lv 4+** + konfirmasi 2 tahap | **Irisan 4** |
| 15 | Tab Main — Server & World | **Send Announcement** | Broadcast ke semua pemain (chat berwarna + toast banner HUD CEF) via `/ann` dan form di `/tx`, sanitasi teks, cooldown 10 detik, log `audit_logs`. | **Bisa** | Spam / injeksi kode warna GTA `~x~` -> sanitasi ketat & rate limit | **Irisan 4** |
| 16 | Tab Main — Server & World | **Clear Area** (kendaraan kosong, NPC, prop) | Iterasi kendaraan dalam radius terpilih (`10–100m`), **HANYA menghapus kendaraan kosong** (tidak ada driver/penumpang & bukan kendaraan terproteksi). Di SA-MP tidak ada traffic ped NPC bebas seperti FiveM, dan objek mapping tidak dihapus massal. | **Bisa (terbatas kendaraan kosong)** | Salah hapus kendaraan yang sedang dipakai atau milik pemain -> wajib cek penumpang, radius maks 100m, konfirmasi 2 tahap, log | **Irisan 4** |
| 17 | Tab Main — Server & World | **Toggle Player IDs** (label melayang ID, nama, status) | `CreateDynamic3DTextLabel` / per-player label melayang di atas kepala pemain dalam radius stream khusus untuk admin yang mengaktifkan mode ini (`pAdminSeeIds`, wajib on-duty). | **Bisa** | Metagaming (melihat posisi pemain di balik tembok) -> wajib on-duty, jarak dibatasi (mis. 40m), catat toggle di log | **Irisan 4** |
| 18 | Tab Main — Server & World | **Copy Coords** (`vec3`/`vec4` + heading) | Server mengirim koordinat aktual admin (`X, Y, Z, Angle, Int, VW` + format Pawn `SetPlayerPos`) untuk **ditampilkan sebagai teks siap-pilih di panel CEF**; tombol salin otomatis (`navigator.clipboard`) hanya diaktifkan jika terbukti berfungsi di WebView CEF in-game saat uji manual. | **Bisa (tampil teks pasti bisa; clipboard otomatis perlu verifikasi CEF)** | Browser CEF in-game kerap membatasi Clipboard API tanpa gesture/secure-origin -> sediakan teks selectable sebagai standar | **Irisan 4** |
| 19 | Tab Players — Daftar | **Daftar Pemain + Search + Sort** (ID, Nama, Jarak, Playtime) | Server mengirim snapshot pemain online (termasuk jarak relatif terhadap admin & `playtime_sec`); UI menyediakan Search (ID/Nama RP/Akun), Sort (`ID`, `Nama`, `Jarak terdekat`, `Playtime`), serta filter badge (`Admin`, `Jailed`, `Muted`, `Frozen`, `KO`). | **Bisa** | Payload besar bila pemain >100 -> ringkas field JSON & rate limit refresh 1/detik | **Irisan 2** |
| 20 | Tab Players — Actions | **Go To** & **Bring** | Memanggil alur `/goto` & `/gethere` (Interior + VW + posisi + simpan posisi `Teleport Back`); `Bring` wajib cek hierarki `actorLevel > targetLevel` & cegah tarik pemain jailed. | **Bisa** | Memindahkan target menembus interior / keluar penjara -> cek status jail & hierarki | **Irisan 2** |
| 21 | Tab Players — Actions | **Spectate** | Mode pantau diam-diam dengan **flag terpisah `pAdminSpectating`** (terisolasi total dari jalur charselect!), simpan & pulihkan Pos/Angle/Int/VW/HP/Armour, tangani target disconnect/ganti karakter/pindah kendaraan. | **Bisa (wajib isolasi ketat)** | Merusak state `pLoggedIn`/`pSpawned` atau alur `/gantikarakter` bila bercampur dengan spectate charselect | **Irisan 2** |
| 22 | Tab Players — Actions | **Freeze / Unfreeze** | `TogglePlayerControllable(targetid, 0/1)` + flag `pAdminFrozen` (termasuk saat target di kendaraan); cek hierarki ketat & log. | **Bisa** | Target tetap beku jika admin DC sebelum unfreeze -> tampilkan badge `[FREEZE]` & bisa dilepas admin lain | **Irisan 1** (cmd) + **Irisan 2** (UI) |
| 23 | Tab Players — Actions | **Heal** | Memanggil alur `/revive` ke target (HP 100, needs pulih, cabut knockdown, sinkron HUD + log). | **Bisa** | Abuse saat konflik RP -> catat ke `audit_logs` | **Irisan 2** |
| 24 | Tab Players — Actions | **DM (Direct Message)** | Pesan pribadi resmi admin ke target (`/dm` / `/apm`, bypass toggle PM, tampil mencolok di chat/toast target, catat `audit_logs`). | **Bisa** | — | **Irisan 1** (cmd) + **Irisan 2** (UI) |
| 25 | Tab Players — Actions | **Warn** | Alasan wajib -> `INSERT INTO player_warns` + notifikasi jelas ke layar/chat target + `audit_logs`, cek hierarki ketat. | **Bisa** | Spam / alasan kosong -> validasi server wajib 3–120 karakter | **Irisan 2** (aksi) + **Irisan 3** (History/Unwarn) |
| 26 | Tab Players — Actions | **Kick** | Alasan wajib -> `audit_logs` + broadcast moderasi + `Admin_ScheduleKick`, cek hierarki ketat. | **Bisa** | Salah target akibat slot reuse -> validasi `targetCharId` cocok | **Irisan 1** (hierarki) + **Irisan 2** (UI) |
| 27 | Tab Players — Actions *(tambahan server)* | **Mute / Jail / Give-Set Money / Set Admin / Item** | Mute & Jail (`DATETIME` waktu DB, Ir. 3); Give/Set Money **WAJIB lewat `Econ_AdminGiveCash`/`Econ_AdminSetCash`** (Ir. 2); Set Admin sesuai hierarki (Ir. 2); Aksi Item terkunci **"Menunggu inventory terverifikasi"** (Ir. 5). | **Bisa** *(Item menunggu inventory)* | Bypass ledger ekonomi -> mutlak hanya lewat `Econ_*` API | **Irisan 2** (Money/Rank) & **Irisan 3** (Mute/Jail) |
| 28 | Tab Players — Info | **Playtime, Durasi Sesi, Join Date, Player Notes** | Ambil `characters.playtime_sec`, durasi sesi sejak `pSessionStartTick`, `users.created_at` (Join Date), dan daftar **Player Notes** dari tabel `player_notes` (tambah & arsip soft-revoke). | **Bisa** | XSS pada isi catatan admin -> sanitasi & render `textContent` saja | **Irisan 2** (Info dasar) + **Irisan 3** (Player Notes DB) |
| 29 | Tab Players — IDs | **Identifiers** (`license`, `discord`, `steam`, dll. -> padanan SA-MP) | Padanan open.mp/SA-MP: `user_id`, `char_id`, `username`, `discord_id` (bila tertaut), serta **IP (`GetPlayerIp`) & Client Serial (`GPCI`) HANYA untuk level tertinggi (Lv 5 / Owner & RCON)**, dan **WAJIB dicatat ke `audit_logs` setiap kali dilihat**. | **Bisa (padanan SA-MP; tanpa steam/fivem/xbl)** | Kebocoran data privasi (IP/serial) -> kunci ke Lv 5/RCON, audit setiap akses, larang tampil di log umum/UI lain | **Irisan 3** |
| 30 | Tab Players — History | **Riwayat Warn & Ban** | Gabungan query async dari `player_warns` dan `bans` milik `user_id` target (termasuk status aktif/dicabut/kadaluarsa, admin pelaku, alasan, waktu DB). | **Bisa** | Query berat bila tanpa indeks -> gunakan `idx_warns_user_active` & `idx_bans_user_active` | **Irisan 3** |
| 31 | Tab Players — Ban | **Ban (Reason + Preset Durasi & Kustom)** | Alasan wajib + durasi **2 jam, 8 jam, 1 hari, 2 hari, 1 minggu, 2 minggu, Permanen, Kustom** -> `DATE_ADD(NOW(), INTERVAL %d MINUTE)` ke `bans.expires_at DATETIME`, cek hierarki ketat, konfirmasi 2 tahap, cek saat connect, login & char load. | **Bisa** | Salah blokir IP warnet atau blokir admin setara/lebih tinggi -> hierarki ketat & batas durasi per level (`admin_ranks`) | **Irisan 3** |
| 32 | Navigasi & Keybind | Panah, Enter, Tab, Backspace/Esc di dalam menu | Di CEF panel `/tx`, navigasi mouse penuh + shortcut keyboard di dalam jendela CEF (`Esc` tutup, `Tab` pindah tab, `Enter` konfirmasi form, panah di daftar pemain). Keybind global saat panel tertutup tidak didukung native seperti FiveM. | **Bisa di dalam CEF** | Konflik input chat SA-MP saat fokus CEF -> `CEF_FocusBrowser(playerid, BROWSER_ID_ADMIN, true)` | **Irisan 2** |

### 4.2 Ringkasan "Yang Bisa dan Tidak Bisa" (Pegangan Teknis Kritis)

1. **Super Jump — Ditunda / Dibuang:** SA-MP/open.mp tidak memiliki *modifier* lompatan/kecepatan lari bawaan. Meniru lewat manipulasi vektor kecepatan berisiko konflik dengan anti-cheat dan merusak sinkronisasi klien.
2. **NoClip — Irisan Terpisah di Akhir (Irisan 5):** Memerlukan implementasi kamera terbang kustom berbasis `AttachCameraToPlayerObject` / pembacaan tombol gerakan tanpa melanggar state spawn karakter maupun meninggalkan command debug terbuka (`/cameraposn`).
3. **Teleport Waypoint — Memakai `OnPlayerClickMap`:** Hanya aktif bagi admin berizin yang mengaktifkan mode waypoint / sedang on-duty, menyimpan posisi asal untuk **Teleport Back**, serta menggunakan `SetPlayerPosFindZ` + validasi Z aman.
4. **Clear Area — Hanya Kendaraan Kosong:** Tidak menghapus NPC (tidak ada traffic ped bebas di SA-MP) maupun objek mapping permanen; hanya menghapus kendaraan tanpa pengemudi/penumpang dalam radius terbatas (`10–100m`) setelah konfirmasi 2 tahap.
5. **Copy Coords — Tampilkan Teks Dulu:** Panel menampilkan koordinat terformat siap-salin (`X, Y, Z, A, Int, VW`). Tombol salin clipboard otomatis hanya diaktifkan jika terbukti berfungsi pada WebView `omp-cef` in-game saat verifikasi Irisan 4.
6. **Spawn / Fix / Delete Vehicle:** **Spawn Vehicle ditunda** sampai modul kendaraan resmi dibangun. **Fix Vehicle** dan **Delete Vehicle** untuk **kendaraan yang sedang dikendarai admin** diizinkan lebih awal pada **Irisan 4** (keduanya dicatat ke `audit_logs`).
7. **Spectate Terisolasi Penuh dari Charselect (`pAdminSpectating`):**
   - **Latar Belakang Risiko di Kode Saat Ini:** Jalur login/charselect menggunakan `TogglePlayerSpectating(playerid, true)` pada `main.pwn:131` (`OnPlayerRequestClass`), `main.pwn:145` (`OnPlayerSpawn`), dan `char_system.inc:502` (`/gantikarakter`), lalu keluar lewat `Player_SpawnCharacter` (`player_data.inc:235`) yang memicu `OnPlayerSpawn`.
   - **Kontrak Isolasi Wajib:**
     - Gunakan flag terpisah pada state admin: `bool:pAdminSpectating`, `pAdminSpecTarget`, `bool:pAdminSpecRestoring`, dan snapshot `pAdminSpecOrigX/Y/Z/A`, `pAdminSpecOrigInt`, `pAdminSpecOrigVw`, `pAdminSpecOrigHp`, `pAdminSpecOrigArmour`.
     - **DILARANG** menyentuh `pCharSelectOpen`, memanggil `Player_ResetCharacterState`, atau mengubah `pLoggedIn` / `pSpawned` (keduanya **wajib tetap `true`** selama spectate berlangsung!).
     - Saat mulai spectate: simpan posisi/angle/Int/VW/HP/Armour admin -> set `pAdminSpectating = true` -> sinkronkan `SetPlayerInterior` & `SetPlayerVirtualWorld` mengikuti target -> `TogglePlayerSpectating(adminid, true)` -> `PlayerSpectateVehicle` (jika target di kendaraan) atau `PlayerSpectatePlayer`.
     - Saat berhenti spectate: set `pAdminSpectating = false`, `pAdminSpecRestoring = true`, `pAdminSpecTarget = INVALID_PLAYER_ID` -> `SetSpawnInfo` ke koordinat snapshot -> `TogglePlayerSpectating(adminid, false)` -> di `OnPlayerSpawn(adminid)` periksa `if (gPlayer[playerid][pAdminSpecRestoring])` untuk memulihkan **persis** `Interior`, `VirtualWorld`, `Pos`, `FacingAngle`, `Health`, `Armour`, `CameraBehindPlayer`, lalu matikan `pAdminSpecRestoring = false` tanpa mereset HUD/inventory/needs!
     - **Pengaman Event Samping:**
       - `Player_Save(adminid)`: jika `pAdminSpectating == true`, simpan koordinat snapshot (`pAdminSpecOrig*`), bukan `GetPlayerPos` kamera!
       - `CMD:gantikarakter`: tolak bila `pAdminSpectating == true` (atau hentikan spectate lebih dulu secara sinkron) agar alur charselect tidak pernah bercampur.
       - Target `OnPlayerDisconnect` & target `CMD:gantikarakter`: panggil `Admin_StopSpectatorsOf(targetid)` agar setiap admin yang memantau otomatis keluar spectate dan kembali ke posisi semula dengan notifikasi jelas.
       - Target pindah kendaraan (`OnPlayerStateChange`) atau pindah Int/VW: timer/hook ringan menyinkronkan ulang `PlayerSpectateVehicle` / `PlayerSpectatePlayer` & Int/VW admin.
8. **Identifiers (`IP` & Serial `GPCI`) — Privasi Ketat:**
   - Hanya ditampilkan pada sub-tab **`IDs`** di `/tx` (dan command `/getip`, `/aka`, `/akaip`) khusus untuk **level tertinggi (`Lv 5 / Owner` dan `RCON`)**.
   - **Setiap kali sub-tab `IDs` dibuka atau query IP/serial dipanggil**, server WAJIB mencatat baris audit ke `audit_logs` (`category='admin_sec'`, `action='view_identifiers'`, mencatat `actor_user_id` dan `target_user_id`, **TANPA menuliskan nilai IP/serial di kolom `summary`!**).
   - IP dan serial **dilarang keras** tampil di log umum (`Tab Log Aksi`), chat publik/staff, daftar pemain, maupun UI lain.

---

## 5. Desain Admin Panel CEF (`/tx`) & Matriks Hak Per Aksi Terpusat

### 5.1 Identitas Teknis, Pola Bridge, dan Kepatuhan Tema

- **Perintah Pembuka:** **`/tx`** (alias **`/ap`** dan **`/admin`** -> `alias:tx("ap", "admin")`), memerlukan `pLoggedIn == true`, `!pKnockedDown`, dan `Admin_HasLevel(playerid, 1)`.
- **Lokasi Frontend:** `ui/src/pages/adminpanel/` (`index.html`, `adminpanel.css`, `adminpanel.js`, unit test di `ui/tests/adminpanel.test.mjs`).
- **Konstanta `server/src/core/config.inc`:**
  - `CEF_URL_ADMIN = "http://cef/rp_ui/pages/adminpanel/index.html"`
  - `BROWSER_ID_ADMIN = 1008` *(tidak bentrok dengan `BROWSER_ID_BANK = 1006` maupun `BROWSER_ID_SHOP = 1007` di `port-inventory`)*.
  - Layer CEF: `75` (di atas HUD `10`, Inventory `50`, Bank `60`; di bawah Login `100` & Loading `200`).
- **Tema 3D Glass Opsi A (`ui/src/shared/theme.css`):**
  - `html, body { background: transparent !important; }`.
  - Palet resmi Navy–Emas–Perak.
  - **Maksimal 1 `backdrop-filter: blur(14px)`** hanya pada shell utama `.tx-shell` (0 `backdrop-filter` pada sidebar, tabel, sub-tab, kartu, dan modal).
  - **Zero `innerHTML`** untuk data dinamis (semua nama, catatan, alasan, dan log memakai `textContent` / DOM builder aman).
- **Pola Event Bridge Identik dengan Bank/Inventory:** Server 100% otoritatif, semua input CEF divalidasi ulang di server, payload besar memakai JSON string terstruktur (`admin:init`, `admin:players`, dll.), dan penutupan paksa dikendalikan server.

### 5.2 Struktur Tab Panel `/tx` (Ala txAdmin + Operasional Server)

| Tab Utama | Posisi / Kapan Hadir | Isi & Sub-tab |
|---|---|---|
| **1. `Main`** *(ala txAdmin)* | Irisan 4 *(NoClip di Ir. 5)* | **Player Mode** (`Normal`, `God Mode`, `NoClip [Ir. 5]`), **Teleport** (`Waypoint [OnPlayerClickMap]`, `Coords`, `Teleport Back`), **Vehicle** (`Fix Vehicle [dikendarai]`, `Delete Vehicle [dikendarai]`; `Spawn Vehicle` ditandai *Menunggu modul kendaraan*), **Heal** (`Heal Self`, `Heal All`), **World & Server Tools** (`Send Announcement`, `Clear Area [kendaraan kosong]`, `Toggle Player IDs`, `Copy Coords [teks tampil dulu]`). |
| **2. `Players`** *(ala txAdmin)* | Irisan 2 *(Info Notes/IDs/History/Ban penuh di Ir. 3)* | Daftar pemain online dengan **Search** (ID/Nama RP/Akun), **Sort** (`ID`, `Nama`, `Jarak terdekat`, `Playtime`), dan **Filter chip** (`Semua`, `Admin`, `Jailed`, `Muted`, `Frozen`, `KO`). Memilih pemain membuka panel kanan dengan **5 sub-tab ala txAdmin**:<br>• **`Actions`**: Go To, Bring, Spectate, Freeze/Unfreeze, Heal, DM, Warn, Kick, Mute/Jail *(Ir. 3)*, Give/Set Money *(via `Econ_*`)*, Set Level Admin *(Lv 5)*, serta blok Item terkunci *"Menunggu inventory terverifikasi"*.<br>• **`Info`**: Playtime total, durasi sesi, Join Date, statistik karakter (HP/needs/saldo read-only), dan **Player Notes** (tambah & arsip catatan internal).<br>• **`IDs`**: `user_id`, `char_id`, `username`, `discord_id`, serta **IP & Serial `GPCI` khusus Lv 5 / RCON** *(dicatat ke `audit_logs` setiap dibuka)*.<br>• **`History`**: Riwayat kronologis **Warn & Ban** dari DB (`player_warns` + `bans`).<br>• **`Ban`**: Form ban dengan **Reason wajib** + pilihan durasi (**2 jam, 8 jam, 1 hari, 2 hari, 1 minggu, 2 minggu, Permanen, Kustom**) + konfirmasi 2 tahap. |
| **3. `Dashboard`** | Irisan 2 | Online/max players, admin on-duty, uptime & tickrate, status DB utama & pool ekonomi, **statistik `/txstats`** *(dengan fallback aman bila `port-inventory` belum merge)*, ringkasan moderasi 24 jam, dan 10 log terbaru. |
| **4. `Daftar Ban`** | Irisan 3 | Daftar ban aktif & riwayat (`bans`), pencarian username/ID ban *(IP hanya tampil/bisa dicari Lv 5/RCON)*, aksi **Unban** soft-revoke dengan alasan wajib. |
| **5. `Log Aksi`** | Irisan 3 | Viewer `audit_logs` dengan filter kategori (`admin`, `economy`, `admin_sec` [Lv 4+]), filter aksi/pelaku/target, paginasi 25 baris/halaman *(tanpa pernah menampilkan IP/serial)*. |
| **6. `Pengumuman`** | Irisan 4 | Form kirim pengumuman global (`Info` / `Peringatan` / `Maintenance`) dengan pratinjau, konfirmasi 2 tahap, cooldown 10 detik, dan riwayat pengumuman terakhir *(terhubung cepat dari tombol Send Announcement di Tab `Main`)*. |

### 5.3 Matriks Hak Aksi Terpusat (`Aksi -> Level Minimal`) — Single Source of Truth

**Lokasi Konfigurasi:** Disimpan terpusat di **`server/src/admin/admin_config.inc`** dalam bentuk `enum E_ADMIN_ACTION` + array konstan `gAdminActionMinLevel[E_ADMIN_ACTION]` (tidak tersebar hardcode angka di puluhan command/callback). Fungsi tunggal **`Admin_HasActionPerm(playerid, E_ADMIN_ACTION:action)`** menegakkan izin di server, sekaligus fungsi **`Admin_BuildCapabilitiesJson(playerid, ...)`** membaca array yang **sama persis** untuk mengisi objek `capabilities` pada event `admin:init`.

> **Tanda `[BERBEDA]`** menandai aksi yang level minimalnya berbeda dibanding server lama (`GM-HOPE-3.0`) beserta alasannya agar pemilik dapat langsung meninjau dan memutuskan.

| Kode Aksi (`E_ADMIN_ACTION`) | Aksi di `/tx` / Command | Level Min Baru (`0..5`) | Level Lama (`0..7`) | Beda? | Alasan / Batasan Khusus |
|---|---|---:|---:|---|---|
| `ACT_OPEN_PANEL` | Buka panel `/tx` (`/ap`, `/admin`) | **1** | 6 (`/panel`) | **`[BERBEDA]`** | Panel baru berbasis matriks hak; tiap tab & tombol disaring per level. |
| `ACT_ADUTY` | Toggle On/Off Duty (`/aduty`) | **1** | 1 | Sama | Wajib untuk fitur tertentu (God Mode, Waypoint, Player IDs, NoClip). |
| `ACT_ADMIN_CHAT` | Chat staff (`/a`) | **1** | 1 | Sama | — |
| `ACT_VIEW_DASHBOARD` | Lihat Tab `Dashboard` & metrik dasar | **1** | 1 (`/checknetwork`) | Sama | `/txstats` detail tetap baca-saja. |
| `ACT_VIEW_PLAYERS` | Lihat Tab `Players`, Search, Sort, Info dasar | **1** | 1 (`/onlinelist`, `/astats`) | Sama | Tanpa IP/serial. |
| `ACT_GOTO` | `Go To` (`/goto`, `/gotols`, `/gotosf`) | **1** | 1 | Sama | — |
| `ACT_BRING` | `Bring` (`/gethere`) | **1** | 1 | Sama | Cek hierarki ketat & cegah tarik pemain jailed. |
| `ACT_SPECTATE` | `Spectate` (`/spec`, flag `pAdminSpectating`) | **1** | 1 | Sama | Terisolasi dari charselect; wajib catat log. |
| `ACT_HEAL_PLAYER` | `Heal` / `Revive` target (`/revive`) | **1** | 1 (`/arevive`) | Sama | Catat `audit_logs`. |
| `ACT_HEAL_SELF` | `Heal Self` (Tab `Main`) | **1** | 1 (`/arevive me`) | Sama | Catat `audit_logs`. |
| `ACT_DM_PLAYER` | `DM` target (`/dm`, alias `/apm`) | **1** | 2 (`/apm`) | **`[BERBEDA]`** | Helper perlu mengirim DM resmi bantuan ke pemain. |
| `ACT_FREEZE` | `Freeze / Unfreeze` (`/freeze`, `/unfreeze`) | **1** | 2 | **`[BERBEDA]`** | Helper dapat menahan pelaku sementara menunggu Moderator; tetap terikat hierarki ketat. |
| `ACT_WARN` | `Warn` target (`/warn`) | **1** | 2 | **`[BERBEDA]`** | Selaras alur txAdmin agar Helper memberi peringatan tercatat (alasan wajib + hierarki ketat). |
| `ACT_MUTE` | `Mute / Unmute` (`/mute`, `/unmute`) | **1** | 2 | **`[BERBEDA]`** | Helper menangani spam chat; dibatasi maks **60 menit** untuk Lv 1, hingga 1440 menit untuk Lv 2+. |
| `ACT_KICK` | `Kick` target (`/kick`) | **1** | 1 | Sama | Alasan wajib + hierarki ketat. |
| `ACT_VIEW_HISTORY` | Sub-tab `History` (riwayat Warn & Ban) | **1** | 2 (`/awarn`) | **`[BERBEDA]`** | Helper perlu melihat rekam jejak pelanggaran sebelum memberi warn/kick. |
| `ACT_NOTES_VIEW_ADD` | Lihat & tambah `Player Notes` (Sub-tab `Info`) | **1** | *(baru)* | Baru | Catatan koordinasi antar-staff; arsip catatan lama butuh Lv 3+. |
| `ACT_TOGGLE_IDS` | `Toggle Player IDs` (Tab `Main`) | **1** | 1 (`/ntag`) | Sama | Wajib on-duty, jarak dibatasi (40m), catat log. |
| `ACT_TP_WAYPOINT` | `Teleport to Waypoint` (`OnPlayerClickMap`) | **1** | 1 (`/tpm`) | Sama | Wajib on-duty + simpan posisi `Teleport Back`. |
| `ACT_COPY_COORDS` | `Copy Coords` (tampil koordinat di Tab `Main`) | **1** | *(baru)* | Baru | Read-only koordinat sendiri; aman untuk Lv 1+. |
| `ACT_REPORTS_HANDLE` | Tangani `/reports`, `/ar`, `/asks`, `/ans` (Ir. 5) | **1** | 1 | Sama | — |
| `ACT_JAIL` | `Jail / Unjail` (`/jail`, `/unjail`, `/ojail`) | **2** | 1 (`/jail`), 2 (`/ojail`) | **`[BERBEDA]`** | Pemenjaraan memutus RP penuh -> dinaikkan ke Moderator (Lv 2+) untuk mencegah salah jail oleh Helper. |
| `ACT_UNWARN` | Cabut 1 warn aktif (`/unwarn`) | **2** | 2 | Sama | Soft-revoke + alasan wajib. |
| `ACT_BAN_TEMP` | `Ban` sementara (2j, 8j, 1h, 2h, 1mgg, 2mgg / <=14h) | **2** | 2 (maks 10h) | **`[BERBEDA]`** | Batas dinaikkan tipis 10h -> **14 hari (2 minggu)** agar pas dengan preset txAdmin; konfirmasi 2 tahap. |
| `ACT_UNBAN_OWN` | `Unban` atas ban yang dibuat sendiri / level di bawahnya | **2** | 2 | Sama | Soft-revoke + alasan wajib. |
| `ACT_VIEW_BANS` | Lihat Tab `Daftar Ban` | **2** | 2 | Sama | Tanpa menampilkan IP untuk Lv < 5. |
| `ACT_VIEW_LOGS` | Lihat Tab `Log Aksi` (`admin` & `economy`) | **2** | *(baru)* | Baru | Kategori `admin_sec` dikunci untuk Lv 4+. |
| `ACT_ANNOUNCE` | `Send Announcement` (`/ann`, Tab `Main`/`Pengumuman`) | **2** | 2 (`/ann`), 5 (`/gmessage`) | Sama | Rate limit 10 detik + konfirmasi 2 tahap. |
| `ACT_TP_COORDS` | `Teleport to Coords` (`/gotoco`, Tab `Main`) & `Teleport Back` | **2** | 4 (`/gotoco`) | **`[BERBEDA]`** | Mempermudah penanganan laporan di titik koordinat spesifik oleh Moderator+. |
| `ACT_SET_HP_NEEDS` | `/sethp`, `/setarmour`, `/setneeds`, `/setskin`, `/setint`, `/setvw` | **2** | 1–4 (bervariasi) | **`[BERBEDA]`** | Diseragamkan di Moderator (Lv 2+) agar konsisten dengan `admin_cmds.inc` saat ini. |
| `ACT_GOD_MODE` | `God Mode` (Tab `Main` -> Player Mode) | **2** | 1 (`/aduty` auto-god) | **`[BERBEDA]`** | Dipisah dari `/aduty` biasa agar Helper tidak otomatis kebal tanpa kebutuhan; wajib on-duty + badge `[GOD]`. |
| `ACT_VEH_FIX_DEL` | `Fix Vehicle` & `Delete Vehicle` (kendaraan dikendarai) | **2** | 3 (`/afix`), 1 (`/dveh`) | **`[BERBEDA]`** | Diseragamkan di Lv 2+ khusus kendaraan yang sedang dikendarai (Ir. 4). |
| `ACT_BAN_PERM` | `Ban` permanen, ban >14 hari & `/oban` offline | **3** | 3 | Sama | Konfirmasi 2 tahap + cek hierarki DB. |
| `ACT_UNBAN_ANY` | `Unban` seluruh ban aktif di Tab `Daftar Ban` | **3** | 2 | **`[BERBEDA]`** | Mencabut ban buatan admin lain dibatasi Senior Admin (Lv 3+). |
| `ACT_MONEY_ADJUST` | `Give Money` & `Set Money` (WAJIB via `Econ_*` API) | **3** | 6 (`/setmoney`, `/givemoney`) | **`[BERBEDA]`** | Skala baru 0..5, selaras `admin_cmds.inc` saat ini; wajib via `Econ_*` + ledger + konfirmasi 2 tahap. |
| `ACT_CLEAR_AREA` | `Clear Area` (kendaraan kosong dalam radius) | **3** | 2 (`/respawnrad`) | **`[BERBEDA]`** | Aksi area berdampak ke banyak entitas -> Senior Admin+ + konfirmasi 2 tahap. |
| `ACT_AHIDE_STAFF` | `/ahide`, `/stafflist`, arsip `Player Notes`, `/clearallchat`, `/settime`, `/setweather` | **3** | 3–6 | **`[BERBEDA]`** | Disesuaikan skala 0..5 (Senior Admin). |
| `ACT_NOCLIP` | `NoClip` (`/noclip`, Tab `Main` -> Mode NoClip, Ir. 5) | **3** | 5 | **`[BERBEDA]`** | Skala 0..5 (Senior Admin on-duty); irisan terakhir. |
| `ACT_HEAL_ALL` | `Heal All Players` (`/healall`, Tab `Main`) | **4** | 2 (`/areviveall`), 3 (`/sethpall`) | **`[BERBEDA]`** | Aksi massal seluruh server dibatasi Head Admin (Lv 4+) + konfirmasi 2 tahap. |
| `ACT_VIEW_SEC_LOGS` | Lihat log keamanan (`category='admin_sec'`) di Tab `Log Aksi` | **4** | *(baru)* | Baru | Audit percobaan eskalasi & akses identifiers. |
| `ACT_CLEAR_WARN_BANIP` | `/clearwarn`, `/banip`, `/unbanip`, `/achangename`, `/setlevel`, `/schedulemt` | **4** | 2–6 | **`[BERBEDA]`** | Aksi berdampak luas (ban IP, ganti nama, hapus semua warn) dibatasi Head Admin (Lv 4+). |
| `ACT_VIEW_IDENTIFIERS` | Sub-tab **`IDs`** (IP & Serial `GPCI`) + `/getip`, `/aka`, `/akaip` | **5** *(atau RCON)* | 1 (`/getip`, `/aka`, `/akaip`) | **`[BERBEDA]`** | **Pegangan pemilik:** IP & serial hanya level tertinggi + WAJIB catat `view_identifiers` ke `audit_logs` tiap dilihat. |
| `ACT_SET_ADMIN` | `/makeadmin` & Set Level Admin di `/tx` | **5** *(atau RCON)* | 6 (`/setadmin`) | **`[BERBEDA]`** | Puncak skala 0..5 (Owner / RCON); Owner Lv 5 mengatur `0..4`, RCON mengatur `0..5`. |
| `ACT_ITEM_PANEL` | Aksi Item (`Give Item` / `Clear Inv`) di `/tx` | **Terkunci** | 6 | — | **Ditandai "Menunggu inventory terverifikasi"** (disabled di UI & ditolak server sampai `port-inventory` terverifikasi & merge). |

### 5.4 Keamanan, Hierarki Ketat, Rate Limit, dan Penutupan Otomatis

1. **Hierarki Ketat (`Admin_CanActOn`):**
   - `actorLevel = IsPlayerAdmin(actorid) ? 6 : gPlayer[actorid][pAdminLevel]`; `targetLevel = IsPlayerAdmin(targetid) ? 6 : gPlayer[targetid][pAdminLevel]`.
   - Aksi moderasi & kontrol target WAJIB memenuhi **`actorLevel > targetLevel`** dan `actorid != targetid`. Aksi offline (`oban`/`ojail`/`owarn`) WAJIB membaca `users.role` target dari DB terlebih dahulu.
   - Pelanggaran ditolak server dan dicatat ke `audit_logs` (`category='admin_sec'`, `action='hierarchy_denied'`).
2. **Validasi 100% di Server & Zero `%s`:**
   - Setiap callback event `admin:*` memeriksa: `browserid == BROWSER_ID_ADMIN`, `pLoggedIn`, `!pKnockedDown`, `pAdminPanelOpen`, `Admin_HasActionPerm(playerid, action)`, kecocokan `targetCharId` (anti *slot reuse*), hierarki, alasan wajib (`3..120` karakter setelah trim untuk kick/warn/mute/jail/ban/unban/setmoney/givemoney/makeadmin), dan batas numerik.
   - 100% query async (`mysql_tquery`), **0 `%s`** di `mysql_format`, **0 `mysql_query` sinkron**.
3. **Rate Limiting & Konfirmasi 2 Tahap:**
   - Refresh list/tab: maks 1 req/detik; aksi cepat pemain: maks 1 aksi/detik (burst maks 10/30 detik); aksi berat (`ban`, `unban`, `setmoney`, `givemoney`, `makeadmin`, `clear_area`, `heal_all`): maks 1 aksi/3 detik + **modal konfirmasi 2 tahap**; pengumuman global: maks 1 pesan/10 detik + konfirmasi 2 tahap.
4. **Penutupan Otomatis (`AdminPanel_ForceClose`):**
   - Panel `/tx` otomatis ditutup (browser dihancurkan, fokus dilepas, mode duty/god/noclip/ids dibersihkan bila relevan) ketika:
     1. **Level admin berubah/turun** (`Admin_OnLevelChanged`: turun ke `0` -> tutup paksa + cabut duty/god/spectate/noclip; turun parsial mis. Lv 4 -> Lv 1 -> perbarui `admin:init` capabilities & tolak request in-flight di atas level baru).
     2. **Admin mengalami knockdown (`pKnockedDown == true`)** — termasuk dicek saat membuka `/tx` maupun saat `Needs_SetKnockdown(playerid, true)` dipanggil.
     3. **`OnPlayerDisconnect`** atau **`CMD:gantikarakter`** (jika sedang spectate, hentikan spectate/tolak ganti karakter agar charselect bersih).

---

## 6. Wireframe (`/tx`), Event Bridge, Kasus Uji, dan Rencana 5 Irisan

### 6.1 Wireframe Antarmuka `/tx` (1280x720, 3D Glass Opsi A)

#### A. Tab `Main` (Ala txAdmin — Irisan 4, NoClip di Irisan 5)
```text
+---------------------------------------------------------------------------------------------------+
|  [KOTA IMPIAN] /tx ADMIN PANEL         Rank: [Head Admin Lv 4]  [ON DUTY ●]  [Refresh]      [ X ] |
+--------------------+------------------------------------------------------------------------------+
|  NAVIGASI          |  MAIN — KONTROL UTAMA                                                        |
|  > Main            |  PLAYER MODE                                                                 |
|    Players (42)    |  [ (●) Normal ]   [ ( ) God Mode ]   [ ( ) NoClip (Ir.5) ]                   |
|    Dashboard       |  --------------------------------------------------------------------------  |
|    Daftar Ban      |  TELEPORT                                                                    |
|    Log Aksi        |  [ Waypoint (Klik Peta) ]  [ Teleport Back ]                                 |
|    Pengumuman      |  Coords: X [ 1715.2 ] Y [ -1912.2 ] Z [ 13.5 ] Int [0] VW [0] [ Teleport ]   |
|                    |  --------------------------------------------------------------------------  |
|                    |  VEHICLE (Kendaraan Dikendarai)                                              |
|                    |  [ Fix Vehicle ]  [ Delete Vehicle ]  [ Spawn Vehicle (Menunggu Modul Veh) ] |
|                    |  --------------------------------------------------------------------------  |
|                    |  HEAL & SERVER / WORLD TOOLS                                                 |
|                    |  [ Heal Self ]  [ Heal All Players (Lv 4+) ]  [ Toggle Player IDs: OFF ]     |
|                    |  [ Send Announcement ]  Clear Area Radius [30m v] [ Hapus Kendaraan Kosong ] |
|                    |  Koordinat Anda: 1715.27, -1912.23, 13.57, A:0.0 | Int:0 VW:0  [Teks Siap]   |
+--------------------+------------------------------------------------------------------------------+
```

#### B. Tab `Players` dengan Search, Sort & 5 Sub-tab (`Actions | Info | IDs | History | Ban`)
```text
+--------------------+---------------------------------------------+--------------------------------+
|  NAVIGASI          |  PLAYERS ONLINE (42)                        |  Budi_Santoso (ID: 12)         |
|    Main            |  [Cari ID / Nama RP / Akun...    ]          |  [Actions][Info][IDs][Hist][Ban]|
|  > Players (42)    |  Sort: [ID v] (ID|Nama|Jarak|Playtime)      |  ----------------------------  |
|    Dashboard       |  [Semua][Admin][Jail][Mute][Freeze][KO]     |  (Sub-tab: Actions)            |
|    Daftar Ban      |  +----+---------------+-------+-----------+ |  [ Go To ]  [ Bring ]          |
|    Log Aksi        |  | ID | Nama Karakter | Jarak | Status    | |  [ Spectate ]  [ Freeze ]      |
|    Pengumuman      |  +----+---------------+-------+-----------+ |  [ Heal ]  [ DM ]              |
|                    |  |  3 | Sari_Wijaya   |  12m  | [DUTY]    | |  Alasan: [__________________]  |
|                    |  | 12 | Budi_Santoso* |  45m  | [WARN:1]  | |  [ Warn ]  [ Kick ]            |
|                    |  | 19 | Riko_Saputra  | 210m  | [JAIL]    | |  Durasi(m): [30] [Mute][Jail]  |
|                    |  | 27 | Andi_Pratama  | 340m  | [MUTE]    | |  ----------------------------  |
|                    |  +----+---------------+-------+-----------+ |  EKONOMI (Econ_* API, Lv 3+)   |
|                    |                                             |  [ Give Money ]  [ Set Money ] |
|                    |                                             |  ITEM (Terkunci)               |
|                    |                                             |  *Menunggu inventory           |
|                    |                                             |   terverifikasi*               |
|                    |                                             |  RANK (Lv 5 / RCON)            |
|                    |                                             |  [ Set Level Admin (0-5) ]     |
+--------------------+---------------------------------------------+--------------------------------+
```
*(Saat sub-tab `Info` aktif: tampil Playtime, Sesi, Join Date, Profil, dan daftar/input **Player Notes**; saat `IDs` aktif [Lv 5/RCON]: tampil `user_id`, `char_id`, `username`, `discord_id`, `IP`, `Serial GPCI` dengan catatan audit; saat `History` aktif: tabel riwayat Warn & Ban; saat `Ban` aktif: form Reason wajib + tombol preset durasi `2j | 8j | 1h | 2h | 1mgg | 2mgg | Permanen | Kustom` + tombol `Ban Pemain` berkonfirmasi 2 tahap.)*

#### C. Tab `Dashboard`, `Daftar Ban`, dan `Log Aksi`
```text
+--------------------+------------------------------------------------------------------------------+
|  Dashboard         |  [Online: 42/100]  [Uptime: 06j 42m | 198t]  [/txstats: 1240 tx, max 18ms]  |
|                    |  [Moderasi 24j: Kick 3 | Warn 5 | Ban 1]   + 10 Log Terbaru (audit_logs)    |
+--------------------+------------------------------------------------------------------------------+
|  Daftar Ban        |  [Aktif] [Riwayat]  [Cari username / ID ban...]                              |
|                    |  Tabel: #ID | Akun | Admin | Alasan | Kadaluarsa (DATETIME) | [Unban]        |
+--------------------+------------------------------------------------------------------------------+
|  Log Aksi          |  Filter: [Kategori v] [Aksi v] [Cari...]  (Tanpa IP/Serial)                  |
|                    |  Tabel audit_logs (25/hal): Waktu | Kategori | Aksi | Pelaku | Ringkasan     |
+--------------------+------------------------------------------------------------------------------+
```

### 6.2 Daftar Lengkap Event Bridge (`admin:*`)

| Event | Arah | Izin (`E_ADMIN_ACTION`) | Payload | Validasi Server & Catatan |
|---|---|---|---|---|
| `admin:ready` | CEF -> Server | `ACT_OPEN_PANEL` | *(kosong)* | Cek `browserid == BROWSER_ID_ADMIN`, `pAdminPanelOpen`, `!pKnockedDown`; kirim `admin:init` + `admin:players` + `admin:dashboard`. |
| `admin:close` | CEF -> Server | `ACT_OPEN_PANEL` | *(kosong)* | Tutup `BROWSER_ID_ADMIN`, lepas fokus kursor. |
| `admin:init` | Server -> CEF | — | JSON `{self: {id, name, account, level, rankName, colorHex, duty, hidden, godMode, noClip, showIds, spectatingTarget}, capabilities: {...dari gAdminActionMinLevel..., maxBanMinutes, canPermBan, itemActionsReady: false}}` | Dibangkitkan langsung dari matriks terpusat `admin_config.inc`. |
| `admin:req_dashboard` | CEF -> Server | `ACT_VIEW_DASHBOARD` | *(kosong)* | Rate limit 1/detik; balas `admin:dashboard` (termasuk metrik `/txstats` dengan fallback aman). |
| `admin:dashboard` | Server -> CEF | — | JSON `{online, maxPlayers, dutyAdmins, uptimeSec, tickRate, dbOk, econDbOk, txStats, mod24h, recentLogs}` | Async dari memori + `audit_logs`. |
| `admin:req_players` | CEF -> Server | `ACT_VIEW_PLAYERS` | *(kosong)* | Rate limit 1/detik; balas `admin:players` (termasuk `distance`, `playtimeSec`, badge status; **tanpa IP/serial**). |
| `admin:players` | Server -> CEF | — | JSON `{players: [{id, charId, userId, name, account, ping, distance, playtimeSec, adminLevel, rankName, duty, jailed, muted, frozen, ko}]}` | Search & Sort dilakukan responsif di UI atas snapshot server. |
| `admin:req_player_info` | CEF -> Server | `ACT_VIEW_PLAYERS` | `int targetId, int targetCharId` | Cocokkan `targetCharId`; balas `admin:player_info` (Playtime, Sesi, Join Date, HP/needs/saldo read-only, `Player Notes` dari `player_notes`). |
| `admin:req_player_ids` | CEF -> Server | `ACT_VIEW_IDENTIFIERS` | `int targetId, int targetCharId` | **Khusus Lv 5 / RCON**; cocokan `targetCharId`, **WAJIB tulis `audit_logs` (`admin_sec`, `view_identifiers`)**, balas `admin:player_ids` (`userId`, `charId`, `username`, `discordId`, `ip`, `serial`). |
| `admin:req_player_history` | CEF -> Server | `ACT_VIEW_HISTORY` | `int targetId, int targetCharId` | Query async `player_warns` + `bans` untuk `user_id` target; balas `admin:player_history`. |
| `admin:note_action` | CEF -> Server | `ACT_NOTES_VIEW_ADD` / `ACT_AHIDE_STAFF` | `string mode, int targetUserId, int noteId, string text` | `mode='add'` (Lv 1+, teks 3–250, `%e`) atau `mode='archive'` (Lv 3+, soft-archive `active=0`, tanpa DELETE); catat `audit_logs`. |
| `admin:player_action` | CEF -> Server | Sesuai `E_ADMIN_ACTION` | `string action, int targetId, int targetCharId, int numParam, string reason` | Whitelist `goto`, `bring`, `spectate`, `spectate_stop`, `freeze`, `unfreeze`, `heal`, `dm`, `warn`, `kick`, `mute`, `unmute`, `jail`, `unjail`, `ban`, `givemoney`, `setmoney`, `setadmin`. Cek izin matriks, `targetCharId`, hierarki ketat, alasan wajib, batas durasi (`ban` dalam menit sesuai preset/kustom & batas level), rate limit; uang HANYA via `Econ_*`; item ditolak (*"Menunggu inventory terverifikasi"*). |
| `admin:main_action` | CEF -> Server | Sesuai `E_ADMIN_ACTION` | `string action, string paramJson` | Whitelist `mode_normal`, `mode_god`, `mode_noclip`, `tp_waypoint_toggle`, `tp_coords`, `tp_back`, `veh_fix`, `veh_delete`, `heal_self`, `heal_all`, `clear_area`, `toggle_ids`, `req_coords`, `toggle_duty`, `toggle_hide`. Semua divalidasi server & dicatat `audit_logs`. |
| `admin:req_bans` | CEF -> Server | `ACT_VIEW_BANS` | `string filterMode, string search, int page` | `%e`, paginasi 20/hal; kolom `ip`/`serial` dikosongkan (`null`) bila `actorLevel < 5`. |
| `admin:unban` | CEF -> Server | `ACT_UNBAN_OWN` / `ACT_UNBAN_ANY` | `int banId, string reason` | Alasan wajib (3–120), rate limit 3s, soft-revoke `UPDATE bans SET active=0 ...`, catat `audit_logs`. |
| `admin:req_logs` | CEF -> Server | `ACT_VIEW_LOGS` / `ACT_VIEW_SEC_LOGS` | `string category, string actionFilter, string search, int page` | Whitelist kategori (`admin_sec` khusus Lv 4+), paginasi 25/hal, `ORDER BY id DESC`. |
| `admin:announce` | CEF -> Server | `ACT_ANNOUNCE` | `string kind, string message` | Whitelist `info`/`warning`/`maintenance`, panjang 5–180, sanitasi tilde/newline, rate limit 10s, `audit_logs`. |
| `admin:feedback` | Server -> CEF | — | `bool ok, string message` | Toast feedback (dirender via `textContent`). |
| `admin:force_close` | Server -> CEF | — | `string reason` | Dikirim sebelum menghancurkan browser saat level berubah, knockdown, atau disconnect. |

### 6.3 Daftar Kasus Uji Wajib (`A-01` s.d. `A-22`)

| ID | Skenario Uji | Prasyarat | Hasil yang Diharapkan |
|---|---|---|---|
| **A-01** | Non-admin mencoba `/tx`, `/ap`, atau `/admin` | Pemain Lv 0 login | Ditolak; browser `BROWSER_ID_ADMIN` tidak dibuat. |
| **A-02** | **Percobaan eskalasi hak dari klien non-admin** | Pemain Lv 0 menembakkan event CEF palsu `admin:player_action`, `admin:main_action`, `admin:unban`, `admin:req_player_ids` | Server menolak total (`Admin_HasActionPerm` gagal), 0 perubahan state/DB, tercatat di `audit_logs` (`admin_sec`, `auth_denied`). |
| **A-03** | **Admin level rendah menindak level lebih tinggi** | Helper (Lv 1) menindak Moderator (Lv 2) / Owner (Lv 5) | Ditolak `Admin_CanActOn`; tercatat `hierarchy_denied` di `audit_logs`. |
| **A-04** | **Admin level setara menindak sesama level** | Moderator (Lv 2) mencoba ban/freeze/jail/warn/mute Moderator (Lv 2) lain | Ditolak ketat (`actorLevel > targetLevel` gagal); tercatat `hierarchy_denied`. |
| **A-05** | Eskalasi fitur di dalam panel | Helper (Lv 1) mengirim event `ban`, `setmoney`, `heal_all`, atau `req_player_ids` | Ditolak matriks `gAdminActionMinLevel`; tercatat `auth_denied`. |
| **A-06** | **Penutupan otomatis saat level turun ke 0** | Admin Lv 2 membuka `/tx` & On-Duty/GodMode, lalu Owner menurunkan ke `0` | Panel langsung ditutup (`admin:force_close` + destroy browser), duty & godmode dicabut, event lanjutan ditolak. |
| **A-07** | Demosi parsial saat panel terbuka | Head Admin (Lv 4) diturunkan ke Helper (Lv 1) saat membuka tab Daftar Ban/Log | `admin:init` menyegarkan `capabilities` (tab/tombol Lv 2+ hilang); request in-flight Lv 2+ ditolak server. |
| **A-08** | Alasan kosong / hanya spasi | Kick/Warn/Mute/Jail/Ban/Unban dengan alasan `""` atau `"   "` | Ditolak `Admin_ValidateReason`; tidak ada perubahan DB. |
| **A-09** | Preset durasi Ban, batas level & cek 3 titik | Moderator (Lv 2) coba ban Permanen & 2 minggu; Senior Admin (Lv 3) ban 2 jam & Permanen | Lv 2 ditolak untuk Permanen/ >14 hari, sukses untuk preset `2j..2mgg`; Lv 3 sukses Permanen (`expires_at IS NULL`); target diblokir saat `OnPlayerConnect` (IP/serial), saat login akun, **dan** saat `OnCharSelectedLoaded` (bila diban ketika di charselect). |
| **A-10** | Soft-revoke Unban & Tab `History` | Unban akun dengan alasan wajib, lalu buka sub-tab `History` & coba login ulang | Baris `bans` tetap ada (`active=0`, `unbanned_by_user_id`, `unban_reason`, `unbanned_at` terisi); riwayat tampil di `History`; akun bisa login kembali. |
| **A-11** | Satu sumber waktu DB untuk Jail & Mute lintas relog | Admin menjail & mute target 5 menit -> target relog setelah 1 menit | DB menyimpan `DATETIME` dari `DATE_ADD(NOW(), INTERVAL 5 MINUTE)` (tanpa `gettime()`); saat relog sisa waktu diambil via `TIMESTAMPDIFF(SECOND, NOW(), ...)` ~240 detik; mute memblokir chat IC/OOC/PM sampai habis. |
| **A-12** | Warn, Unwarn, & `Player Notes` | Beri 2 warn, cabut 1 warn, tambah & arsip 1 Player Note | `player_warns` & `player_notes` menyimpan soft-revoke (`active=0`) tanpa `DELETE`; tampil rapi di sub-tab `History` & `Info`. |
| **A-13** | Pemberian uang lewat `/tx` -> `Econ_*` API | Senior Admin (Lv 3) jalankan Give/Set Money dari Tab `Players` | Memanggil `Econ_AdminGiveCash`/`Econ_AdminSetCash`; baris ledger masuk `bank_transactions`, saldo DB = HUD GTA = HUD CEF, tercatat `audit_logs`. |
| **A-14** | Aksi item terkunci | Admin membuka sub-tab `Actions` / menembakkan event item palsu | UI menampilkan badge *"Menunggu inventory terverifikasi"* (disabled); server menolak event item palsu. |
| **A-15** | Proteksi *slot reuse* (`targetCharId`) | Target ID 5 logout & pemain baru masuk slot ID 5 sebelum tombol aksi diklik | Server mendeteksi mismatch `pCharId`, menolak aksi agar tidak salah sasaran. |
| **A-16** | Uji SQL Injection & XSS | Alasan/Notes/Pengumuman berisi payload SQL (`' OR 1=1; --`) & HTML (`<img src=x onerror=...>`) | Query hanya memakai `%d`/`%e` (tersimpan literal aman); UI merender via `textContent` tanpa eksekusi script. |
| **A-17** | Rate limiting | Spam refresh/aksi/pengumuman melampaui batas | Request berlebih ditolak dengan toast rate limit; pelanggaran berulang masuk `audit_logs`. |
| **A-18** | Offline moderation hierarchy | Admin Lv 2 coba `/ojail` / `/owarn` terhadap akun offline `users.role = 4` | Callback DB mengecek `users.role`, menolak & mencatat `hierarchy_denied`. |
| **A-19** | Unit test Node UI (`ui/tests/adminpanel.test.mjs`) | `node --test` | Memverifikasi: 0 `innerHTML`, maks 1 `backdrop-filter`, `html/body` transparan, struktur Tab `Main`/`Players` + 5 sub-tab, Search/Sort, konfirmasi 2 tahap, badge item terkunci, dan `admin:force_close`. |
| **A-20** | **Kebijakan `sampuser`, 0 `DELETE` di kode, & Trigger `audit_logs`** | Cek runtime sebagai `sampuser`, jalankan `git grep` statis, & uji mutasi `audit_logs` | (1) Seluruh fitur berjalan normal sebagai `sampuser` tanpa DDL; (2) `git grep -E "DELETE\s+FROM\s+(bans\|player_warns\|player_notes\|admin_reports\|audit_logs)" server/src/` mengembalikan **0 baris**; (3) percobaan `UPDATE` atau `DELETE` pada `audit_logs` sebagai `sampuser` ditolak MariaDB oleh trigger (`SQLSTATE 45000`). |
| **A-21** | **Regresi Charselect Setelah Spectate (`pAdminSpectating`)** | Admin Lv 1+ spectate target -> target pindah kendaraan & pindah Int/VW -> stop spectate -> cek posisi/HUD -> jalankan `/gantikarakter` -> pilih karakter sama & karakter lain; plus uji target disconnect saat sedang di-spectate | (1) Selama spectate `pLoggedIn` & `pSpawned` tetap `true`, `Player_Save` tidak menimpa posisi dengan koordinat target; (2) Saat berhenti spectate (atau target DC/switchchar), admin kembali persis ke Pos/Angle/Int/VW/HP/Armour pra-spectate tanpa glitch; (3) `/gantikarakter` ditolak saat masih spectate, dan setelah stop spectate `/gantikarakter` membuka kamera charselect normal, spawn karakter berikutnya tepat di posisi tersimpan, tidak nyangkut spectate, dan tidak ada duplikasi HUD. |
| **A-22** | **Audit Identifiers (`IDs`) & Auto-Close Saat Knockdown** | (a) Lv 4 vs Lv 5 membuka sub-tab `IDs`; (b) Admin membuka `/tx` lalu terkena knockdown (`Needs_SetKnockdown(..., true)`) | (a) Lv 4 ditolak lihat IP/serial; Lv 5 melihat IP & serial `GPCI` dan baris `audit_logs` (`admin_sec`, `view_identifiers`, tanpa nilai IP/serial di `summary`) langsung tercatat; IP/serial tidak muncul di Tab `Log Aksi` atau UI lain; (b) Saat admin knockdown, panel `/tx` otomatis tertutup dan tidak bisa dibuka lagi sampai pulih. |

### 6.4 Rencana 5 Irisan Pengerjaan Bertahap (Sesuai Pegangan Pemilik)

| Irisan | Ruang Lingkup Utama | Modul / File Target (Usulan) | Kriteria Selesai |
|---|---|---|---|
| **Irisan 1 — Rank Admin, Skema `003c`, Matriks Hak & Command Inti** | Migrasi `003c` (dijalankan pemilik sebagai `root`, termasuk `admin_ranks`, perluasan `users`/`bans`/`characters`, `player_warns`, `player_notes`, trigger append-only `audit_logs`, bootstrap Owner `role=5`), matriks hak terpusat di `admin_config.inc`, helper `Admin_HasActionPerm` & `Admin_CanActOn`, perbaikan `%s` di `/ban`, cek hierarki semua command `admin_cmds.inc`, serta command inti (`/aduty`, `/a`, `/admins`, `/stafflist`, `/ahide`, `/freeze`, `/unfreeze`, `/dm` [`/apm`], `/slap`, `/astats`, `/setarmour`, `/setskin`, `/setint`, `/setvw`, `/gotoco`, `/togooc`, `/clearallchat`, `/settime`, `/setweather`, `/id`). | `server/sql/003c_admin.sql`, `server/src/admin/admin_config.inc`, `server/src/admin/admin_core.inc`, `server/src/commands/admin_cmds.inc` | Kompilasi 0 warning/error; migrasi `003c` 2x idempoten; trigger `audit_logs` aktif; bootstrap Owner terverifikasi; uji hierarki & command inti lulus. |
| **Irisan 2 — Panel `/tx` Tab `Players` + Aksi Inti + Spectate + Dashboard** | Halaman CEF `ui/src/pages/adminpanel/` (`BROWSER_ID_ADMIN = 1008`, 3D Glass Opsi A, maks 1 `backdrop-filter`, 0 `innerHTML`), perintah `/tx` (alias `/ap`, `/admin`), **Tab `Players`** (daftar, Search, Sort ID/Nama/Jarak/Playtime, Filter) + sub-tab **`Actions`** (**Go To, Bring, Freeze, Heal, DM, Kick, Warn, Spectate** dengan `pAdminSpectating` terisolasi penuh dari charselect), **Tab `Dashboard`** (online, uptime, `/txstats` fallback aman, ringkasan log), Give/Set Money via `Econ_*`, tombol item terkunci *"Menunggu inventory terverifikasi"*, auto-close saat level berubah/knockdown/DC, unit test Node. | `server/src/admin/admin_panel.inc`, `server/src/admin/admin_spectate.inc`, `ui/src/pages/adminpanel/*`, `ui/tests/adminpanel.test.mjs` | `node --test` lulus; uji A-01 s.d. A-08, A-13 s.d. A-17, A-19, **A-21 (regresi charselect)**, A-22b lulus in-game. |
| **Irisan 3 — Ban, `History`, `Info` (Notes), `IDs`, Daftar Ban, Log & Moderasi Persisten** | Sub-tab **`Ban`** (preset `2j/8j/1h/2h/1mgg/2mgg/Permanen/Kustom`, `DATETIME` waktu DB, cek ban 3 titik: `OnPlayerConnect`, autentikasi, & `OnCharSelectedLoaded`), sub-tab **`History`** (Warn & Ban), sub-tab **`Info`** (Playtime, Sesi, Join Date, **Player Notes**), sub-tab **`IDs`** (IP & Serial `GPCI` khusus Lv 5/RCON + wajib catat `view_identifiers` ke `audit_logs`), **Tab `Daftar Ban`** & unban soft-revoke, **Tab `Log Aksi`** (`audit_logs`), plus command `/unban`, `/oban`, `/banip`, `/unbanip`, `/unwarn`, `/awarn`, `/owarn`, `/clearwarn` (async), `/mute`, `/unmute`, `/jail`, `/unjail`, `/ojail`, `/ajail` (waktu DB), `/ostats`, `/checkakun`, `/getip`, `/aka`, `/akaip`. | `server/src/admin/admin_moderation.inc`, perluasan `admin_panel.inc`, `auth_system.inc`, `char_system.inc`, `main.pwn`, `ui/src/pages/adminpanel/*` | Uji A-09 s.d. A-12, A-18, **A-20 (static 0 DELETE + trigger)**, **A-22a (audit IDs)** lulus in-game. |
| **Irisan 4 — Tab `Main` (God Mode, Teleport, Heal All, Pengumuman, Player IDs, Kendaraan Dikendarai)** | **Tab `Main`** ala txAdmin: **Player Mode** (`Normal`, `God Mode`), **Teleport** (`Waypoint` via `OnPlayerClickMap`, `Coords`, `Teleport Back`), **Heal** (`Heal Self`, `Heal All Players`), **Send Announcement** + **Tab `Pengumuman`**, **Toggle Player IDs** (label melayang on-duty), **Clear Area** (hanya kendaraan kosong), **Copy Coords** (tampilkan teks dulu; uji clipboard CEF), serta **Fix Vehicle & Delete Vehicle** khusus kendaraan yang sedang dikendarai. | `server/src/admin/admin_world.inc`, perluasan `admin_panel.inc` & `ui/src/pages/adminpanel/*` | Seluruh fitur Tab `Main` teruji in-game tanpa merusak kendaraan berpenumpang / state RP; seluruh aksi tercatat `audit_logs`. |
| **Irisan 5 — NoClip & Fitur Lanjutan** | **NoClip** (kamera terbang kustom terpisah, wajib on-duty), sistem tiket **Report & Ask** (`admin_reports`, `/report`, `/reports`, `/ar`, `/clearreports`, `/ask`, `/asks`, `/ans`, `/clearask`), utilitas lanjutan (`/achangename`, `/setlevel`, `/changegender`, `/schedulemt`, `/near`, `/fixes`, `/setbankmoney` via perluasan API ekonomi, demosi offline). *(Aktivasi tombol item di `/tx` dan Spawn Vehicle dilakukan setelah `port-inventory` terverifikasi / modul kendaraan dibangun.)* | `server/src/admin/admin_noclip.inc`, `server/src/admin/admin_reports.inc`, `server/src/admin/admin_tools.inc` | NoClip tidak konflik dengan spectate/charselect; antrean tiket & audit penuh lulus uji in-game. |

---

### Poin yang Memerlukan Persetujuan Pemilik Sebelum Implementasi Irisan 1
1. **Urutan 5 irisan** di Bagian 6.4 (1: Rank+Matriks+Core -> 2: `/tx` Players+Actions+Spectate -> 3: Ban+History+Notes+IDs+Daftar Ban+Log -> 4: Tab Main -> 5: NoClip & sisanya).
2. **Item bertanda `[BERBEDA]` pada Matriks Hak Aksi (§5.3) & Pemetaan Level (§3.3)** — terutama keputusan untuk:
   - `warn`, `mute` (maks 60m di Lv 1), `freeze`, `dm` di **Lv 1 (Helper)** vs Lv 2 di server lama;
   - `jail` di **Lv 2 (Moderator)** vs Lv 1 di server lama;
   - `ban` sementara Lv 2 maks **14 hari (2 minggu)** agar cocok preset txAdmin (permanen tetap mulai Lv 3);
   - `getip` / `aka` / `akaip` / sub-tab `IDs` (IP & Serial) dikunci di **Lv 5 (Owner) / RCON** + audit wajib;
   - `heal_all` di **Lv 4 (Head Admin)** vs Lv 2 di server lama.
3. **Skema `003c`** (penambahan `player_notes`, `jail_expires_at`/`mute_expires_at DATETIME`, trigger append-only pada `audit_logs`, dan prosedur bootstrap Owner `role=5`).
