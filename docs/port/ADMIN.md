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
| `gamemodes/Main.pwn:1451` | Kredensial / Password MySQL | Jangan disalin; sudah dirotasi pemilik |
| `gamemodes/password.txt` | File Password *(tidak dibaca isinya)* | Jangan disalin; tidak dipakai kode |
| `gamemodes/SERVER/Dynamic/Dynamic_Door/dynamic_doors.inc:46` | Kredensial / Password MySQL | Jangan disalin |
| `gamemodes/SERVER/utils/utils_defines.inc:10` & `:17` | Kredensial / Password MySQL | Jangan disalin |
| `plugins/server.cfg:8` | Password RCON | Jangan disalin |
| `plugins/server.cfg:23` | Token Bot / Webhook Discord | Jangan disalin |
| `server.cfg:8` | Password RCON | Jangan disalin |
| `gamemodes/commands/DISCORD.inc` (12 baris `DCC_FindChannelById` / `DCC_FindGuildById`) | ID Channel / Guild Discord lama | Jangan disalin |

---

## 2. Daftar Lengkap Command Admin Lama (`GM-HOPE-3.0`)

Total teraudit: **309 command admin aktif** (termasuk 4 bug command tanpa cek level di file admin dan 2 `DCMD:` Discord) serta **37 command admin pada file tidak aktif** (tidak di-include `Main.pwn`). Daftar berikut sinkron 1-ke-1 dengan [`docs/COMMANDS.md`](../COMMANDS.md).

| Status Usulan (Command Admin Aktif) | Jumlah |
|---|---:|
| Port apa adanya | 9 |
| Port dengan perubahan | 88 |
| Ditunda (bergantung modul lain) | 165 |
| Dibuang (fitur lama / berbahaya) | 47 |
| **Total Admin Aktif** | **309** |

#### 2.1 Admin Inti & Moderasi (151 Command)

| Command | Min Level / Hak | Argumen | Tujuan | Tabel / Dependensi | Status Usulan |
|---|---|---|---|---|---|
| `/a` | Admin Lv 1+ (+Ex Start) | `[pesan]` | Chat internal khusus sesama staff/admin online | Modul admin inti | Port apa adanya (tambah tag nama rank dari `admin_ranks`) |
| `/aduty` | Admin Lv 1+ | `(tanpa argumen)` | Toggle mode tugas admin (label, warna, godmode) | Modul admin inti | Port dengan perubahan (tanpa ganti `SetPlayerName` permanen, pakai tag/warna & HP aman, wajib log) |
| `/adveh` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Menghancurkan semua kendaraan sementara admin | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/ainv` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Menginspeksi isi inventory pemain target | Modul Inventory (`port-inventory`) | Ditunda (menunggu inventory terverifikasi; direncanakan integrasi di Admin Panel) |
| `/ajail` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar pemain yang sedang di admin jail | Tabel `characters` / memori | Port dengan perubahan (Lv 1+, tampil juga via filter `Jailed` di Admin Panel) |
| `/aka` | Admin Lv 1+ | `<ID/Name>` | Melihat akun/karakter lain milik IP/user yang sama | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 2+, 0 `%s`) |
| `/akaip` | Admin Lv 1+ | `<IP>` | Mencari akun berdasarkan alamat IP | Tabel `users`, `bans` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 3+, 0 `%s`) |
| `/ans` | Admin Lv 1+ (+Ex Start) | `[#Ask ID] [Jawaban]` | Menjawab pertanyaan pemain dari antrean `/ask` | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 1+, catat jawaban di tiket bantuan) |
| `/ar` | Admin Lv 1+ (+Ex Start) | `[#Report ID] [Jawaban]` | Menerima & menjawab laporan pemain | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 1+, catat waktu respons & admin penangan) |
| `/arevive` | Admin Lv 1+ (+Ex Start) | `[name/playerid] (/arevive me - diri sendiri)` | Memulihkan pemain yang pingsan/mati & kebutuhan dasar | Modul `needs_system` + `hud_system` | Port dengan perubahan (nama di server baru `/revive`, tambah log) |
| `/asks` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean pertanyaan pemain (`/ask`) | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 1+, gabung dalam antrean tiket bantuan) |
| `/astats` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Melihat statistik lengkap pemain online | Modul player + ekonomi | Port dengan perubahan (Lv 1+, tersedia juga di drawer info Admin Panel) |
| `/aweap` | Admin Lv 1+ | `[name/playerid]` | Melihat daftar senjata yang dibawa pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/checkdiscorducp` *(alias: /cdu)* | Admin Lv 1+ (+Ex Start) | `[discord id]` | Mencari akun UCP berdasarkan Discord ID | Kolom `users.discord_id` (tabel legacy: `playerucp`) | Ditunda (integrasi Discord bot belum dibuat) |
| `/checkmask` | Admin Lv 1+ | `[mask number]` | Mencari pemilik nomor masker pemain | Sistem masker (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul masker/identitas belum dibuat) |
| `/checknetwork` | Admin Lv 1+ | `(tanpa argumen)` | Melihat statistik jaringan server | Core open.mp | Port dengan perubahan (terintegrasi di Dashboard Admin Panel) |
| `/checkucp` | Admin Lv 1+ (+Ex Start) | `[ucp name]` | Melihat daftar karakter milik satu akun UCP | Tabel `users`, `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 1+, adaptasi ke `users` + `characters`, Irisan 3) |
| `/dveh` | Admin Lv 1+ (+Ex Start) | `[pVehID]` | Menghancurkan kendaraan sementara admin berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/entercar` | Admin Lv 1+ | `[vehicle id]` | Memasukkan admin ke dalam kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/fixes` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memperbaiki kamera/virtual world/bug visual diri sendiri | Core SA-MP | Port dengan perubahan (Lv 1+, reset kamera & animasi, Irisan 4) |
| `/gethere` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Menarik pemain target ke lokasi admin | Modul admin inti | Port dengan perubahan (tambah cek hierarki & cek target tidak di-jail) |
| `/getip` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Melihat alamat IP pemain online | Modul admin inti | Port dengan perubahan (naikkan ke Lv 3+ demi privasi, catat akses di log) |
| `/goto` | Admin Lv 1+ (+Ex Start) | `[playerid/PartOfName]` | Teleport admin ke lokasi pemain target | Modul admin inti | Port apa adanya (tambah log opsional & dukung interior/VW) |
| `/gotols` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke pusat Los Santos | Modul admin inti | Port apa adanya (Lv 1+) |
| `/gotosf` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport cepat ke San Fierro | Modul admin inti | Port apa adanya (Lv 1+) |
| `/jail` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [minutes] [denda [0 jika tanpa denda]] [alasan]` | Memasukkan pemain ke admin jail dengan durasi & alasan | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (hapus denda langsung `TakeMoney`; pakai timestamp DB `jail_until` + alasan wajib + cek hierarki) |
| `/jetpack` | Admin Lv 1+ (+Ex Start) | `[otherid]` | Memberikan jetpack ke admin/pemain | Core SA-MP | Dibuang (berbenturan dengan anti-cheat standar & diganti `/noclip`) |
| `/joblist` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar ID pekerjaan | Modul Job | Ditunda (modul job belum dibuat) |
| `/kick` | Admin Lv 1+ (+Ex Start) | `[name/playerid] [reason]` | Mengeluarkan pemain online dari server dengan alasan | Modul admin + `audit_logs` | Port dengan perubahan (tambah cek hierarki ketat `>` & alasan wajib) |
| `/listafk` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain yang sedang AFK | Sistem deteksi AFK | Port dengan perubahan (badge AFK di daftar pemain Admin Panel, Irisan 2) |
| `/makefire` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Memunculkan objek api untuk event/damkar | Efek map lama | Dibuang (rawan penyalahgunaan / lag klien) |
| `/masked` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar pemain yang sedang memakai masker | Sistem masker (belum ada) | Ditunda (modul masker/identitas belum dibuat) |
| `/near` | Admin Lv 1+ | `(tanpa argumen)` | Melihat ID entitas dinamis terdekat (ATM/Shop/Storage) | Modul dunia dinamis | Port dengan perubahan (Lv 1+, adaptasi ke ATM/Shop/Storage server baru) |
| `/onlinelist` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat daftar pemain online | Admin Panel CEF | Port dengan perubahan (terintegrasi penuh di tab Pemain Online Admin Panel CEF) |
| `/ostats` | Admin Lv 1+ (+Ex Start) | `[player name]` | Melihat data karakter pemain offline | Tabel `characters`, `users` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 2+, 0 `%s`) |
| `/reports` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Melihat antrean laporan pemain (`/report`) | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 1+, simpan/kelola terstruktur & tampil di Admin Panel) |
| `/sendto` *(alias: /st)* | Admin Lv 1+ (+Ex Start) | `[name/playerid] (ls, lv, sf, asuransi, carnaval, bandara, rs, balkot)` | Memindahkan pemain ke lokasi preset kota | Modul admin inti | Port dengan perubahan (Lv 1+, preset lokasi Kota Impian) |
| `/setint` | Admin Lv 1+ | `[name/playerid] [Int ID]` | Mengubah interior ID pemain target | Modul admin inti | Port dengan perubahan (Lv 2+, cek hierarki, log) |
| `/setvw` | Admin Lv 1+ | `[name/playerid] [VWID]` | Mengubah virtual world ID pemain target | Modul admin inti | Port dengan perubahan (Lv 2+, cek hierarki, log) |
| `/slap` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Mengangkat posisi pemain sedikit ke atas (unstuck/peringatan) | Modul admin inti | Port dengan perubahan (cek hierarki & log) |
| `/sound` | Admin Lv 1+ | `[sound id]` | Memainkan efek suara SA-MP untuk pengujian | Core SA-MP | Dibuang (utilitas dev lama; tidak diperlukan di produksi) |
| `/spec` | Admin Lv 1+ (+Ex Start) | `[playerid/Name] / '/spec off' untuk berhenti spectating!` | Memantau pemain secara tersembunyi (spectate / spec off) | Modul admin + HUD spectate | Port dengan perubahan (Lv 1+, simpan & pulihkan posisi/VW/Int/HP dengan benar, dukung tombol dari Admin Panel) |
| `/tpm` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Teleport ke penanda waypoint peta | Modul admin inti | Port dengan perubahan (Lv 1+, wajib on-duty) |
| `/unjail` | Admin Lv 1+ (+Ex Start) | `[name/playerid]` | Membebaskan pemain dari admin jail | Kolom `characters.jail_until` (002/003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (Lv 1+, kembalikan ke spawn aman, reset DB & log) |
| `/veh` | Admin Lv 1+ (+Ex Start) | `[model ID/name] [pVehcolor 1] [pVehcolor 2]` | Memunculkan kendaraan sementara admin | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vehname` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar nama kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/vmodels` | Admin Lv 1+ | `(tanpa argumen)` | Melihat daftar model kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/warning` | Admin Lv 1+ | `[name/playerid] [alasan]` | Mengirim peringatan teks cepat tanpa menambah poin warn | Modul chat | Port dengan perubahan (digabung ke `/apm` atau `/warn`) |
| `/ahelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan daftar bantuan command admin per level | Modul admin inti | Port dengan perubahan (perbarui daftar & hierarki Irisan 1) |
| `/ann` | Admin Lv 2+ | `<msg>` | Mengirim pengumuman global ke seluruh pemain | Modul chat / HUD CEF + `audit_logs` | Port dengan perubahan (Lv 2+, sanitasi tilde/teks, rate limit, tersedia di Admin Panel) |
| `/areviveall` | Admin Lv 2+ | `(tanpa argumen)` | Memulihkan seluruh pemain online yang knockdown | Modul `needs_system` | Port dengan perubahan (Lv 4+, konfirmasi + log) |
| `/aunarrest` | Admin Lv 2+ | `[name/playerid]` | Membebaskan pemain dari arrest polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/avehall` | Admin Lv 2+ | `[seconds]` | Merespawn kendaraan tak terpakai dengan hitung mundur | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/awarn` | Admin Lv 2+ | `[name/playerid]` | Melihat riwayat peringatan pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (Lv 1+, tampil via chat/Admin Panel) |
| `/ban` | Admin Lv 2+ (fitur penuh Lv 3+) | `[name/playerid] [hari] [reason]` | Memblokir akun/IP pemain (temp/permanen) & kick | Tabel `bans`, `audit_logs` (tabel legacy: `player_bans, warninglogs`) | Port dengan perubahan (hapus `%s`, hierarki ketat, Lv 2 temp / Lv 3+ perm) |
| `/banip` | Admin Lv 2+ | `<IP Address>` | Memblokir alamat IP secara langsung | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (Lv 3+, simpan di tabel `bans` bukan `SendRconCommand banip`) |
| `/cd` | Admin Lv 2+ | `(tanpa argumen)` | Menjalankan hitung mundur global 3-2-1 | Modul event | Ditunda (modul event belum dibuat) |
| `/dynhelp` | Admin Lv 2+ | `(tanpa argumen)` | Menampilkan bantuan command objek/properti dinamis | Modul dunia dinamis | Ditunda (digabung ke `/ahelp` / dokumentasi seiring modul dinamis hadir) |
| `/freeze` | Admin Lv 2+ | `[playerid/Name]` | Membekukan pergerakan pemain target | Modul admin + `audit_logs` | Port dengan perubahan (tambah cek hierarki ketat & log `audit_logs`) |
| `/makequiz` | Admin Lv 2+ | `[option] / question, answer, prize, end` | Membuat kuis interaktif berhadiah di chat | Modul event + ekonomi | Ditunda (modul event belum dibuat; hadiah wajib via API ekonomi) |
| `/mute` | Admin Lv 2+ | `[playerid] [reason]` | Membungkam chat pemain dengan durasi & alasan | Kolom `characters.mute_until` (003c) | Port dengan perubahan (tambah durasi menit wajib, simpan ke DB agar persisten saat relog, cek hierarki) |
| `/ojail` | Admin Lv 2+ | `[name] [minutes] [reason]` | Memasukkan pemain offline ke admin jail | Tabel `characters` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 2+, cek hierarki via `users.role`, 0 `%s`) |
| `/owarn` | Admin Lv 2+ | `[name player] [reason]` | Memberikan peringatan ke pemain offline | Tabel `player_warns` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 2+, cek hierarki DB, 0 `%s`) |
| `/respawnjobvehicle` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan kerja/job | Modul Kendaraan & Job | Ditunda (modul kendaraan & job belum dibuat) |
| `/respawnrad` | Admin Lv 2+ | `[radius] / respawn vehicle nearest` | Merespawn kendaraan dalam radius tertentu | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/respawnsidejob` | Admin Lv 2+ | `(tanpa argumen)` | Merespawn kendaraan sidejob | Modul Kendaraan & Job | Ditunda (modul kendaraan & sidejob belum dibuat) |
| `/sendtoplayer` *(alias: /stp)* | Admin Lv 2+ | `[playerid/Name] to [playerid/name]` | Memindahkan pemain A ke lokasi pemain B | Modul admin inti | Port dengan perubahan (Lv 2+, cek hierarki) |
| `/setbone` | Admin Lv 2+ | `[name/playerid] [value]` | Mengatur kondisi tulang karakter (sistem cedera bagian tubuh) | Kolom `Char_Head`..`Foot` | Ditunda (sistem cedera anatomi belum dibuat) |
| `/setjob` | Admin Lv 2+ | `[name/playerid] [job id] / /joblist untuk melihat id job` | Mengatur pekerjaan pemain | Modul Job (`characters.job_id`) | Ditunda (modul job belum dibuat) |
| `/togooc` | Admin Lv 2+ | `(tanpa argumen)` | Membuka/menutup akses chat OOC global `/o` | Modul `rp_chat.inc` | Port apa adanya (Lv 2+, log) |
| `/unban` | Admin Lv 2+ | `[ban name]` | Mencabut ban akun/username/ID ban aktif | Tabel `bans` (003c), `audit_logs` (tabel legacy: `player_bans`) | Port dengan perubahan (soft-revoke `active=0` + `unban_reason` wajib + `unbanned_by_user_id`, bukan DELETE) |
| `/unbanip` | Admin Lv 2+ | `<IP Address>` | Mencabut blokir berdasarkan alamat IP | Tabel `bans` (003c), `audit_logs` | Port dengan perubahan (Lv 3+, soft-revoke pada `bans` + alasan wajib) |
| `/unfreeze` | Admin Lv 2+ | `[playerid/PartOfName]` | Melepas status beku pemain target | Modul admin + `audit_logs` | Port dengan perubahan (tambah cek hierarki & log `audit_logs`) |
| `/unmute` | Admin Lv 2+ | `[playerid]` | Melepas status mute pemain | Kolom `characters.mute_until` (003c) | Port dengan perubahan (Lv 1+, reset di DB & log) |
| `/unwarn` | Admin Lv 2+ | `[name/playerid]` | Mencabut/menonaktifkan 1 peringatan aktif pemain | Tabel `player_warns` (003c), `audit_logs` | Port dengan perubahan (Lv 2+, soft-revoke `active=0` + alasan, bukan sekadar `pWarn--`) |
| `/warn` | Admin Lv 2+ | `[name/playerid] [reason]` | Memberikan peringatan tercatat ke pemain online | Tabel `player_warns` (003c), `audit_logs` (tabel legacy: `warninglogs`) | Port dengan perubahan (Lv 1+, cek hierarki ketat, alasan wajib, 0 `%s`, auto-escalate opsional) |
| `/acuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Memborgol pemain secara paksa oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat; gunakan `/freeze`) |
| `/afactduty` | Admin Lv 3+ | `(tanpa argumen)` | Toggle status duty faksi oleh admin | Modul Faksi | Ditunda (modul faksi belum dibuat) |
| `/afix` | Admin Lv 3+ | `[vehicle id]` | Memperbaiki kondisi kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/ahealth` | Admin Lv 3+ | `[name/playerid]` | Melihat status kesehatan/bagian tubuh pemain | Modul medis/cedera | Ditunda (modul medis/cedera belum dibuat) |
| `/ahide` | Admin Lv 3+ | `(tanpa argumen)` | Menyembunyikan diri dari daftar `/admins` publik | Kolom `users`/memori admin | Port dengan perubahan (Lv 3+, tidak menyembunyikan dari admin setara/lebih tinggi) |
| `/annp` | Admin Lv 3+ | `[name/playerid] [message]` | Mengirim notifikasi layar khusus ke 1 pemain | HUD CEF | Port dengan perubahan (Lv 2+, sanitasi input, log) |
| `/auncuff` | Admin Lv 3+ | `[playerid/PartOfName]` | Melepas borgol pemain oleh admin | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/blockucp` | Admin Lv 3+ | `[ucp name] [waktu [hari]] [reason]` | Memblokir akun UCP langsung di `player_bans` | Tabel `bans` (tabel legacy: `player_bans`) | Port dengan perubahan (digabung ke `/ban` & `/oban` berbasis `users.id`) |
| `/changegender` | Admin Lv 3+ | `[playerid/Name] [gender] / 1.Laki-Laki, 2.Perempuan` | Mengubah jenis kelamin karakter | Tabel `characters.gender` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 3+, simpan DB & log, Irisan 4) |
| `/clearask` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean pertanyaan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 3+, log `audit_logs`) |
| `/clearreports` | Admin Lv 3+ | `(tanpa argumen)` | Menghapus semua antrean laporan terbuka | Tabel `admin_reports` (003c) | Port dengan perubahan (Lv 3+, log `audit_logs`) |
| `/explode` | Admin Lv 3+ | `[name/playerid] (/explode me - meledakkan diri sendiri)` | Meledakkan pemain di tempat | Tidak ada (troll command) | Dibuang (berbahaya, merusak RP sekitar & fitur troll) |
| `/fightstyle` | Admin Lv 3+ | `(tanpa argumen)` | Mengubah gaya bertarung pemain | Core SA-MP | Dibuang (fitur kosmetik tidak esensial untuk admin) |
| `/givemoneyall` | Admin Lv 3+ | `[value]` | Memberikan uang ke semua pemain online | API Ekonomi | Dibuang (berisiko merusak ekonomi & tidak atomik untuk massal; gunakan event/payday terkontrol) |
| `/goodmood` | Admin Lv 3+ | `(tanpa argumen)` | Toggle mode suasana hati admin tanpa batas | Status karakter lama | Dibuang (duplikat `/revive` & `/aduty`) |
| `/gotoasur` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi asuransi kendaraan | Modul Kendaraan/Asuransi | Ditunda (modul asuransi kendaraan belum dibuat) |
| `/gotocarnaval` | Admin Lv 3+ | `(tanpa argumen)` | Teleport ke lokasi karnaval/event | Modul Event | Dibuang (lokasi khusus map lama) |
| `/makewarga` | Admin Lv 3+ | `[playerid/Name]` | Menyetujui status warga / whitelist karakter | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (server baru memakai alur auth + buat karakter CEF) |
| `/makewargaoff` | Admin Lv 3+ | `[player name]` | Menyetujui status warga offline | Kolom `Char_Citizen` (tabel legacy: `player_characters`) | Dibuang (alur pendaftaran lama) |
| `/oban` | Admin Lv 3+ | `[player name] [durasi (0 untuk permanent)] [reason]` | Memblokir akun pemain yang sedang offline | Tabel `users`, `bans` (003c) (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 3+, cek hierarki via `users.role` di DB, 0 `%s`) |
| `/peject` | Admin Lv 3+ | `<ID>` | Mengeluarkan paksa pemain dari kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/reloadweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Memuat ulang data senjata pemain | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/resetweap` | Admin Lv 3+ | `[playerid/PartOfName]` | Menghapus semua senjata pemain online | Sistem senjata | Ditunda (modul senjata belum dibuat) |
| `/respawnallveh` | Admin Lv 3+ | `(tanpa argumen)` | Merespawn seluruh kendaraan pemain/dunia | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/restart` | Admin Lv 3+ | `[seconds]` | Memicu `SendRconCommand("gmx")` dari in-game | RCON `gmx` | Dibuang (`gmx` tidak aman untuk state plugin CEF/MySQL; lakukan restart proses via host) |
| `/setam` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur nilai armour pemain target | Modul admin + `hud_system` | Port dengan perubahan (nama `/setarmour`, Lv 2+, sinkron HUD & log) |
| `/setboneall` | Admin Lv 3+ | `[value]` | Mengatur kondisi tulang seluruh pemain | Kolom `Char_Head`..`Foot` | Dibuang (aksi massal & modul medis belum ada) |
| `/sethbe` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur lapar/haus/energi pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada) |
| `/sethbeall` | Admin Lv 3+ | `[value]` | Mengatur lapar/haus seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/sethp` | Admin Lv 3+ | `[name/playerid] [health]` | Mengatur nilai HP pemain target | Modul admin + `hud_system` + `audit_logs` | Port apa adanya (sudah sinkron CEF HUD & log) |
| `/sethpall` | Admin Lv 3+ | `[health]` | Mengatur HP seluruh pemain online | Modul player + `hud_system` | Port dengan perubahan (Lv 4+, log) |
| `/setstress` | Admin Lv 3+ | `[name/playerid] [value]` | Mengatur tingkat stres pemain | Modul `needs_system` | Port dengan perubahan (digabung ke `/setneeds` yang sudah ada) |
| `/setstressall` | Admin Lv 3+ | `[value]` | Mengatur stres seluruh pemain online | Modul `needs_system` | Dibuang (tidak esensial; gunakan `/setneeds` per pemain) |
| `/takemoney` | Admin Lv 3+ | `[name/playerid] [value]` | Mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash` negatif) | Port dengan perubahan (digabung ke `/givemoney [target] [-jumlah]` via `Econ_AdminGiveCash`) |
| `/togspy` | Admin Lv 3+ | `(tanpa argumen)` | Mengaktifkan mode intip chat lokal/PM pemain | Modul chat | Dibuang (berisiko melanggar privasi chat; investigasi cukup via log moderasi teraudit) |
| `/vsethealth` | Admin Lv 3+ | `[vehicle id] [health]` | Mengatur HP kendaraan berdasarkan VID | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/arelease` | Admin Lv 4+ | `<ID/Name>` | Membebaskan pemain dari penahanan/jail polisi | Modul Faksi Polisi | Ditunda (modul Faksi Polisi belum dibuat) |
| `/clearallchat` *(alias: /cac, /cca)* | Admin Lv 4+ | `(tanpa argumen)` | Membersihkan layar chat semua pemain online | Modul chat | Port dengan perubahan (Lv 3+, kirim notifikasi admin pembersih & log) |
| `/giveweap` | Admin Lv 4+ | `[playerid/PartOfName] [weaponid] [ammo]` | Memberikan senjata ke pemain target | Sistem senjata (belum ada) | Ditunda (modul senjata & anti-cheat senjata belum dibuat) |
| `/gotoco` | Admin Lv 4+ | `[x coordinate] [y coordinate] [z coordinate] [interior]` | Teleport admin ke koordinat X Y Z [Int] [VW] | Modul admin inti | Port apa adanya (Lv 3+) |
| `/resetdelay` | Admin Lv 4+ | `[name/playerid] [type] / mower, delivery, sweeper, forklift` | Mereset cooldown kerja sampingan pemain | Modul sidejob (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul sidejob belum dibuat) |
| `/setlevel` | Admin Lv 4+ | `[playerid id/name] <jumlah>` | Mengatur level karakter pemain | Tabel `characters` | Port dengan perubahan (Lv 4+, log) |
| `/setskin` | Admin Lv 4+ | `[name/playerid] [skin]` | Mengubah skin model karakter pemain | Tabel `characters` | Port dengan perubahan (Lv 2+, validasi ID skin valid 0-311, simpan DB, log) |
| `/settime` | Admin Lv 4+ | `[time]` | Mengubah jam dunia server | Core server | Port dengan perubahan (Lv 3+, validasi 0-23, log) |
| `/setweather` | Admin Lv 4+ | `[weather id]` | Mengubah cuaca dunia server | Core server | Port dengan perubahan (Lv 3+, validasi ID cuaca, log) |
| `/noclip` | Admin Lv 5+ | `(tanpa argumen)` | Mode kamera terbang bebas untuk inspeksi map/RP | Modul admin inti | Port dengan perubahan (Lv 2+, wajib on-duty, catat di log) |
| `/oreco` | Admin Lv 5+ | `[player name] [reason]` | Reset ekonomi pemain offline secara langsung | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger) |
| `/playsong` | Admin Lv 5+ | `<link>` | Memutar audio stream URL ke seluruh pemain | Audio stream eksternal | Dibuang (berisiko URL tidak aman/hak cipta/kebocoran IP klien ke host pihak ketiga) |
| `/reco` | Admin Lv 5+ | `[playerid/Name] / NOTE: Hati hati ini mereset economy menjadi $0` | Reset ekonomi pemain online secara langsung | Tabel `player_characters` | Dibuang (bypass API ekonomi & ledger) |
| `/resetinv` | Admin Lv 5+ | `[name/playerid]` | Mereset seluruh isi inventory pemain (online/offline) | Modul Inventory (`port-inventory`) (tabel legacy: `player_characters`) | Port dengan perubahan (digabung ke `/clearinv`; menunggu inventory terverifikasi) |
| `/setbankmoney` *(alias: /setbmoney)* | Admin Lv 5+ | `[name/playerid] [value]` | Menetapkan saldo rekening bank pemain | API Ekonomi (perlu endpoint baru jika diperlukan) (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 4+, hanya via API ekonomi atomik + ledger, tidak boleh UPDATE langsung) |
| `/atoggle` | Admin Lv 6+ | `(tanpa argumen)` | Toggle notifikasi chat/alert admin | Modul admin inti | Port dengan perubahan (pengaturan toggle di Admin Panel, Irisan 2) |
| `/customnumber` | Admin Lv 6+ | `[playerid] [number]` | Mengubah nomor telepon karakter secara manual | Modul HP (belum ada) (tabel legacy: `player_characters`) | Ditunda (modul telepon/HP belum dibuat) |
| `/customplate` | Admin Lv 6+ | `[VID] [Custom Plate]` | Mengatur plat nomor kustom kendaraan | Modul Kendaraan | Ditunda (modul kendaraan belum dibuat) |
| `/customrek` | Admin Lv 6+ | `[name/playerid] [new rekening]` | Mengubah nomor rekening bank karakter secara manual | Kolom `characters.bank_account` (tabel legacy: `player_characters`) | Dibuang (nomor rekening otomatis unik `10000000+id` di modul Ekonomi) |
| `/givemoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menambah/mengurangi uang tunai pemain | API Ekonomi (`Econ_AdminGiveCash`) | Port dengan perubahan (WAJIB via `Econ_AdminGiveCash` + ledger + alasan) |
| `/giveredmoney` *(alias: /grm)* | Admin Lv 6+ | `[name/playerid] [ammount]` | Memberikan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/kickall` | Admin Lv 6+ | `(tanpa argumen)` | Mengeluarkan seluruh pemain online sekaligus | Modul kick | Dibuang (rawan abuse; maintenance cukup lewat `/schedulemt` + restart terkelola) |
| `/osetstars` | Admin Lv 6+ | `[player name]` | Memberikan status `Ex Start` offline | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/panel` | Admin Lv 6+ (atau RCON) | `(tanpa argumen)` | Membuka panel kontrol server (legacy dialog RCON) | Admin Panel CEF (`adminpanel`) | Port dengan perubahan (ganti total jadi Admin Panel CEF `/ap` & `/admin`; buang `SendRconCommand` password lock plaintext) |
| `/removeexstart` | Admin Lv 6+ | `[name/playerid]` | Mencabut status `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setadmin` *(alias: /setalevel)* | Admin Lv 6+ | `[name/playerid] [level]` | Mengatur level admin pemain online | Tabel `users.role`, `audit_logs` (tabel legacy: `player_characters`) | Port dengan perubahan (nama `/makeadmin`, hierarki ketat, auto-close panel) |
| `/setadminname` *(alias: /setaname)* | Admin Lv 6+ | `[name/playerid] [admin name]` | Mengatur nama alias/samaran admin | Tabel `users` (opsional) (tabel legacy: `player_characters`) | Dibuang (server baru memakai nama akun/display konsisten dari `users` + rank `admin_ranks`) |
| `/setexstart` *(alias: /setstars)* | Admin Lv 6+ | `[name/playerid]` | Memberikan status khusus legacy `Ex Start` | Kolom `Char_TheStars` (tabel legacy: `player_characters`) | Dibuang (fitur khusus komunitas lama HOPE 3.0) |
| `/setmoney` | Admin Lv 6+ | `[name/playerid] [value]` | Menetapkan jumlah uang tunai pemain | API Ekonomi (`Econ_AdminSetCash`) (tabel legacy: `player_characters`) | Port dengan perubahan (WAJIB via `Econ_AdminSetCash` + ledger + alasan) |
| `/setvip` | Admin Lv 6+ | `[playerid/Name] [level 0 - 3] [time (hari) 0 untuk permanent]` | Menetapkan tier & durasi VIP pemain | Sistem VIP (belum ada) | Ditunda (modul VIP/donasi belum dibuat) |
| `/stafflist` | Admin Lv 6+ | `(tanpa argumen)` | Menampilkan daftar staff lengkap termasuk status hide | Modul admin inti | Port dengan perubahan (khusus admin Lv 3+ & tampil juga di Admin Panel) |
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
| `/schedulemt` *(alias: /smt)* | Admin Lv 4+ | `[option] (jam, menit)` | Menjadwalkan countdown maintenance server | Core server | Port dengan perubahan (Lv 4+, tanpa `SendRconCommand` berbahaya, notifikasi CEF) |
| `/gmessage` *(alias: /serverann)* | Admin Lv 5+ | `[pesan]` | Mengirim pesan pengumuman banner global server | HUD CEF + `audit_logs` | Port dengan perubahan (digabung ke fitur Pengumuman Server `/ann` + Admin Panel) |
| `/playnearsong` | Admin Lv 5+ | `<link>` | Memutar audio stream URL ke pemain sekitar | Audio stream eksternal | Dibuang (risiko privasi IP klien & URL eksternal) |
| `/setfaction` *(alias: /setfact)* | Admin Lv 5+ | `[name/playerid], [faction id] [pangkat]` | Mengatur faksi dan pangkat pemain | Modul Faksi (`characters.faction_id`) (tabel legacy: `player_characters`) | Ditunda (modul faksi belum dibuat) |
| `/setredmoney` *(alias: /srm)* | Admin Lv 5+ | `[name/playerid] [ammount]` | Menetapkan mata uang ilegal `Red Money` | Kolom `Char_RedMoney` | Dibuang (belum ada mata uang sekunder & bypass API ekonomi) |
| `/updatedb` *(alias: /backupdb, /saveall, /saveallplayer)* | Admin Lv 5+ | `(tanpa argumen)` | Memaksa simpan massal seluruh data ke DB secara sinkron/berat | DB lama (`player_characters`) | Dibuang (arsitektur baru menulis transaksi atomik async; tidak butuh flush massal) |
| `/achangename` | Admin Lv 6+ | `[name/playerid] [new name]` | Mengubah nama RP karakter pemain | Tabel `characters` (tabel legacy: `player_characters`) | Port dengan perubahan (Lv 4+, validasi format & unik `uq_characters_name`, 0 `%s`) |
| `/clearwarn` | Admin Lv 6+ | `[name/playerid]` | Menghapus/menonaktifkan semua warn aktif pemain | Tabel `player_warns` (003c) (tabel legacy: `warninglogs`) | Port dengan perubahan (Lv 4+, WAJIB async `mysql_tquery` bukan `mysql_query` sinkron, soft-revoke) |
| `/resetplaytime` | Admin Lv 6+ | `[name/playerid]` | Mereset counter playtime pemain | Tabel `characters.playtime_sec` | Dibuang (tidak perlu; merusak catatan aktivitas) |
| `/resetweapoff` | Admin Lv 6+ | `[player name]` | Menghapus senjata pemain offline di DB | Sistem senjata (tabel legacy: `player_characters`) | Ditunda (modul senjata belum dibuat) |
| `/addapoint` | Admin Lv 7+ | `[name/playerid] [amount (1 - 5)]` | Menambah poin report admin secara manual | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresetpoint` | Admin Lv 7+ | `[name/playerid]` | Mereset poin report admin (`Char_AdminPoint`) | Kolom `Char_AdminPoint` | Dibuang (diganti analitik `audit_logs` otomatis) |
| `/aresign` | Admin Lv 7+ | `[ucp name]` | Menurunkan status admin offline via UCP | Tabel `player_characters` | Port dengan perubahan (diganti demosi akun via `/makeadmin` / Admin Panel + `users.role`) |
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
| `/gotoatm` | Admin Lv 3+ | `[ID atm]` | Teleport ke titik ATM berdasarkan ID | Tabel `atms` (Irisan 1 Ekonomi) | Port apa adanya (sudah terverifikasi di Irisan 1 Ekonomi) |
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
| `/addatm` | Admin Lv 5+ | `(tanpa argumen)` | Membuat titik ATM baru di lokasi admin | Tabel `atms` (Irisan 1 Ekonomi) | Port apa adanya (sudah terverifikasi di Irisan 1 Ekonomi) |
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
| `/removeatm` | Admin Lv 5+ | `[id atm]` | Menghapus titik ATM dari DB & dunia | Tabel `atms` (Irisan 1 Ekonomi) | Port dengan perubahan (nama di server baru `/delatm`) |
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
| `/addgudang` | Admin Lv 6+ | `[harga 30 hari] [nama gudang]` | Menambah lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) (tabel legacy: `gudang`) | Port dengan perubahan (sebagian tercakup `/addstorage`; menunggu verifikasi) |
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
| `/gotogudang` | Admin Lv 6+ | `[id]` | Teleport ke lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) | Port dengan perubahan (sebagian tercakup `/gotostorage`; menunggu verifikasi) |
| `/gotoicon` | Admin Lv 6+ | `[icon id]` | Teleport ke Ikon peta dinamis | Modul Peta/Navigasi | Ditunda (Modul Peta/Navigasi belum dibangun) |
| `/gotowarung` | Admin Lv 6+ | `[id]` | Teleport ke titik warung/toko berdasarkan ID | Tabel `shops` (`port-inventory`) | Port dengan perubahan (nama `/gotoshop`; menunggu inventory terverifikasi) |
| `/removegudang` | Admin Lv 6+ | `[id gudang]` | Menghapus lokasi gudang/penyimpanan | Tabel `storages` (`port-inventory`) (tabel legacy: `gudang`) | Port dengan perubahan (sebagian tercakup `/delstorage`; menunggu verifikasi) |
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
| `/giveitem` | Admin Lv 6+ | `[name/playerid] [amount] [item name]` | Memberikan item ke inventory pemain target | Modul Inventory (`port-inventory`) | Port dengan perubahan (nama `/beriitem`; menunggu inventory terverifikasi) |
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
| `/ntag` | Admin Lv 1+ (+Ex Start) | `(tanpa argumen)` | Toggle tampilan nametag/wallhack admin | Modul Nametag | Port dengan perubahan (Lv 2+, wajib on-duty, Irisan 4) |
| `/apm` | Admin Lv 2+ | `[playerid/Name] [pesan]` | Mengirim pesan pribadi admin (bypass toggle PM) | Modul chat & admin | Port dengan perubahan (Lv 1+, tandai jelas `[Admin PM]`) |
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

## 3. Perbandingan dengan Implementasi Saat Ini & Usulan Skema `003c`

### 3.1 Kondisi Saat Ini pada Repositori (`main` @ `fe2e530`)

| Aspek | Server Lama (`GM-HOPE-3.0`) | Server Baru Saat Ini (`main`) | Kesenjangan yang Perlu Ditutup di `port-admin` |
|---|---|---|---|
| **Penyimpanan Level** | Per karakter (`player_characters.Char_Admin`, 0–7) | Per akun (`users.role TINYINT UNSIGNED`, 0–5; `002_m1_core_rp.sql:8`) | Pertahankan **per akun (`users.role`)**; tambahkan tabel referensi `admin_ranks` (0–5) agar nama rank, badge warna, dan deskripsi seragam di Pawn & CEF. |
| **Daftar Level** | 0..7 + Ex Start + hardcode UCP | 0..5 tanpa nama resmi di DB (hanya teks `/ahelp` menyebut Lv 5 = Owner) | Standarkan 6 tingkat bersih (`0=Pemain`, `1=Helper`, `2=Moderator`, `3=Senior Admin`, `4=Head Admin`, `5=Owner`), tanpa Ex Start dan tanpa hardcode UCP. |
| **Helper Cek Hak** | `CheckAdmin` (terbalik), `GetAdminLevel` | `Admin_HasLevel(playerid, minLevel)` (`admin_cmds.inc:8`), `Econ_HasAdminLevel` (`economy_config.inc:97`) | Konsolidasikan helper publik (`Admin_GetLevel`, `Admin_HasLevel`, `Admin_CanActOn(actorId, targetId)`, `Admin_GetRankName`). |
| **Cek Hierarki** | Parsial (`>` pada kick/ban/warn) | **Belum ada sama sekali** (Lv 1 bisa `/kick` Lv 5; Lv 2 bisa `/ban` Lv 5!) | Wajibkan cek ketat `actorLevel > targetLevel` (kecuali RCON konsol) pada semua aksi moderasi & promosi/demosi. |
| **Perintah Admin (`main`)** | 309 command aktif | **16 command admin di `main`** (11 di `admin_cmds.inc`, 4 ekonomi, 1 inventory) + **8 di `port-inventory`** | Perlu tambah: `/ap` (`/admin`), `/aduty`, `/a`, `/admins`, `/ahide`, `/freeze`, `/unfreeze`, `/unban`, `/oban`, `/warn`, `/unwarn`, `/awarn`, `/clearwarn`, `/mute`, `/unmute`, `/jail`, `/unjail`, `/ajail`, `/ann`, `/spec`, `/setarmour`, `/setskin`, `/setint`, `/setvw`, `/gotoco`, `/astats`, `/getip`, `/togooc`, `/clearallchat`, `/apm`, `/report`/`/ask` (bertahap per irisan). |
| **Keamanan SQL `/ban`** | `%s` di banyak query + MyISAM | `admin_cmds.inc:174` masih memakai **`%s`** untuk `NULL` & `DATE_ADD(...)` + `bans.expires_at` bertipe `TIMESTAMP` | Ganti seluruh `%s` dengan `NULLIF(%d, 0)` dan cabang query terpisah (`%d` & `%e` saja); selaraskan `DATETIME` untuk tanggal kadaluarsa > 2038. |
| **Kolom Jail/Mute/Warn** | Di `player_characters` + `warninglogs` | `characters.jail_until INT UNSIGNED DEFAULT 0` sudah ada (`002_m1_core_rp.sql:31`), belum ada kolom alasan/pelaku, belum ada mute & warn | Tambahkan kolom moderasi di `characters`, perluas `bans` untuk soft-unban, buat tabel `player_warns` dan (Irisan 4) `admin_reports`. |
| **Audit Log** | `adminlogs` tanpa PK/FK + SQLi `%s` | `audit_logs` terpadu sudah aktif (`002_m1_core_rp.sql:66-80`) & dipakai M1 + Ekonomi | **Tetap pakai `audit_logs`** (bukan tabel `admin_actions` terpisah) agar seluruh jejak admin, ekonomi, dan auth berada di satu sumber kebenaran; tambahkan indeks pendukung filter panel. |
| **Integrasi Ekonomi** | `GiveMoney` / `UPDATE` langsung | `/setmoney` & `/givemoney` sudah memanggil `Econ_AdminSetCash` & `Econ_AdminGiveCash` | Pertahankan 100%: panel CEF dan command admin **tidak boleh** menyentuh `cash`/`bank` langsung; wajib melalui `Econ_*` API. |

### 3.2 Usulan Skema Migrasi `003c` (Rancangan Saja — Belum Menulis File `.sql`)

Seluruh tabel menggunakan **`ENGINE=InnoDB`**, **`DEFAULT CHARSET=utf8mb4`**, **`COLLATE=utf8mb4_unicode_ci`**, kunci asing (`FOREIGN KEY`) eksplisit, dan sumber waktu database (`NOW()` / `CURRENT_TIMESTAMP`). Migrasi bersifat idempoten dan akan dijalankan oleh pemilik sebagai `root` pada fase implementasi.

#### A. Tabel Baru `admin_ranks` (Referensi Metadata Level 0–5)
- **Tujuan:** Menyimpan definisi resmi nama rank, kode warna badge CEF, dan batas wewenang per level agar konsisten antara Pawn (`/a`, `/admins`, `/ahelp`) dan CEF Admin Panel.
- **Kolom:**
  - `level TINYINT UNSIGNED NOT NULL` — `PRIMARY KEY` (`0..5`)
  - `code VARCHAR(24) NOT NULL` — `UNIQUE KEY uq_admin_ranks_code` (`player`, `helper`, `moderator`, `senior_admin`, `head_admin`, `owner`)
  - `display_name VARCHAR(32) NOT NULL` (`Pemain`, `Helper`, `Moderator`, `Senior Admin`, `Head Admin`, `Owner`)
  - `color_hex CHAR(7) NOT NULL` (mis. `#94A3B8`, `#38BDF8`, `#22C55E`, `#F59E0B`, `#FB7185`, `#EAB308`)
  - `max_ban_days SMALLINT UNSIGNED NOT NULL DEFAULT 0` (`0` = tidak boleh ban, `1..30` = batas tempban, `65535` = permanen diizinkan)
  - `can_open_panel TINYINT UNSIGNED NOT NULL DEFAULT 0` (`1` untuk Lv 1..5)
  - `updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP`
- **Seed Awal (6 baris):**
  - `0`: `player` / `Pemain` / `max_ban_days=0` / `can_open_panel=0`
  - `1`: `helper` / `Helper` / `max_ban_days=0` / `can_open_panel=1`
  - `2`: `moderator` / `Moderator` / `max_ban_days=30` / `can_open_panel=1`
  - `3`: `senior_admin` / `Senior Admin` / `max_ban_days=65535` (permanen diizinkan) / `can_open_panel=1`
  - `4`: `head_admin` / `Head Admin` / `max_ban_days=65535` / `can_open_panel=1`
  - `5`: `owner` / `Owner` / `max_ban_days=65535` / `can_open_panel=1`

#### B. Perluasan Tabel `users` (Flag Admin Akun)
- `users.role TINYINT UNSIGNED NOT NULL DEFAULT 0` **tetap digunakan** sebagai sumber kebenaran level admin per akun.
- **Penambahan kolom opsional:**
  - `admin_hidden TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER role` — persistensi status `/ahide` (hanya efektif untuk Lv 3+).
- **Indeks tambahan:** `KEY idx_users_role (role)` agar query daftar staff efisien.

#### C. Perluasan Tabel `bans` (Sudah Ada di `002`, Dilengkapi Soft-Revoke & `DATETIME`)
- **Perubahan tipe & kolom:**
  - Ubah `expires_at` dari `TIMESTAMP NULL` menjadi `DATETIME NULL DEFAULT NULL` (mendukung durasi ban jauh melampaui tahun 2038 pada MariaDB 10.4).
  - Tambah `unbanned_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER active`
  - Tambah `unbanned_by_name VARCHAR(24) NULL DEFAULT NULL AFTER unbanned_by_user_id`
  - Tambah `unban_reason VARCHAR(160) NULL DEFAULT NULL AFTER unbanned_by_name`
  - Tambah `unbanned_at DATETIME NULL DEFAULT NULL AFTER unban_reason`
- **FK & Indeks tambahan:**
  - `CONSTRAINT fk_bans_unbanned_by FOREIGN KEY (unbanned_by_user_id) REFERENCES users (id) ON DELETE SET NULL`
  - `KEY idx_bans_active_created (active, created_at)` — untuk halaman Daftar Ban & pencarian cepat di Admin Panel.
- **Aturan:** Unban **tidak pernah `DELETE` baris**; selalu `UPDATE bans SET active=0, unbanned_by_user_id=..., unban_reason=..., unbanned_at=NOW()`.

#### D. Tabel Baru `player_warns` (Riwayat Peringatan Terstruktur)
- **Tujuan:** Menggantikan `warninglogs` lama (tanpa PK/FK & rawan SQLi) dengan sistem warn berbasis akun/karakter yang mendukung pencabutan (*soft-revoke*).
- **Kolom:**
  - `id INT UNSIGNED NOT NULL AUTO_INCREMENT` — `PRIMARY KEY`
  - `user_id INT UNSIGNED NOT NULL`
  - `char_id INT UNSIGNED NULL DEFAULT NULL`
  - `admin_user_id INT UNSIGNED NULL DEFAULT NULL`
  - `admin_name VARCHAR(24) NOT NULL`
  - `reason VARCHAR(160) NOT NULL`
  - `active TINYINT UNSIGNED NOT NULL DEFAULT 1`
  - `revoked_by_user_id INT UNSIGNED NULL DEFAULT NULL`
  - `revoke_reason VARCHAR(160) NULL DEFAULT NULL`
  - `revoked_at DATETIME NULL DEFAULT NULL`
  - `created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP`
- **FK & Indeks:**
  - `fk_warns_user` -> `users(id)` `ON DELETE CASCADE`
  - `fk_warns_char` -> `characters(id)` `ON DELETE SET NULL`
  - `fk_warns_admin` -> `users(id)` `ON DELETE SET NULL`
  - `fk_warns_revoked_by` -> `users(id)` `ON DELETE SET NULL`
  - `KEY idx_warns_user_active (user_id, active, id)`
  - `KEY idx_warns_char_active (char_id, active)`

#### E. Perluasan Tabel `characters` (Persistensi Jail & Mute)
- Kolom `jail_until INT UNSIGNED NOT NULL DEFAULT 0` sudah ada di `002_m1_core_rp.sql:31` (menyimpan Unix timestamp akhir jail; `0` = tidak dipenjara).
- **Kolom tambahan:**
  - `jail_reason VARCHAR(160) NULL DEFAULT NULL AFTER jail_until`
  - `jail_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER jail_reason`
  - `mute_until INT UNSIGNED NOT NULL DEFAULT 0 AFTER jail_by_user_id`
  - `mute_reason VARCHAR(160) NULL DEFAULT NULL AFTER mute_until`
  - `mute_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER mute_reason`
- **FK & Indeks:**
  - `fk_char_jail_by` -> `users(id)` `ON DELETE SET NULL`
  - `fk_char_mute_by` -> `users(id)` `ON DELETE SET NULL`
  - `KEY idx_characters_jail_until (jail_until)`
  - `KEY idx_characters_mute_until (mute_until)`

#### F. Pemanfaatan `audit_logs` (Tanpa Membuat Tabel `admin_actions` Terpisah)
- **Keputusan arsitektur:** Memakai tabel **`audit_logs`** yang sudah ada (`002_m1_core_rp.sql:66-80`) sehingga log admin, log auth, log ekonomi (`Econ_AdminSetCash`/`Econ_AdminGiveCash`), dan log percobaan eskalasi hak (`category='admin_sec'`, `action='auth_denied'`) terpusat di satu tabel.
- **Indeks tambahan di `003c`:**
  - `KEY idx_audit_action_id (action, id)` dan `KEY idx_audit_cat_id (category, id)` — mempercepat paginasi keyset/offset terurut terbaru (`ORDER BY id DESC LIMIT 50`) di tab Log Admin Panel.
  - **Konvensi kategori:** `admin` (aksi moderasi/panel), `admin_sec` (penolakan hak/hierarki/rate-limit), `economy` (perubahan uang via `Econ_*`).

#### G. Tabel Baru `admin_reports` (Untuk Irisan 4 — Antrean Report & Ask)
- **Kolom:**
  - `id INT UNSIGNED NOT NULL AUTO_INCREMENT` — `PRIMARY KEY`
  - `kind ENUM('report','ask') NOT NULL DEFAULT 'report'`
  - `reporter_user_id INT UNSIGNED NOT NULL`
  - `reporter_char_id INT UNSIGNED NULL DEFAULT NULL`
  - `target_char_id INT UNSIGNED NULL DEFAULT NULL`
  - `message VARCHAR(200) NOT NULL`
  - `status ENUM('open','claimed','resolved','dismissed') NOT NULL DEFAULT 'open'`
  - `handled_by_user_id INT UNSIGNED NULL DEFAULT NULL`
  - `resolution_note VARCHAR(200) NULL DEFAULT NULL`
  - `created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP`
  - `closed_at DATETIME NULL DEFAULT NULL`
- **FK & Indeks:** FK ke `users(id)` & `characters(id)` (`ON DELETE CASCADE`/`SET NULL`), `KEY idx_reports_status_created (status, created_at)`, `KEY idx_reports_reporter (reporter_user_id, status)`.

#### H. Hak Akses `sampuser` (DML-Only, Tanpa DDL)
- Akun runtime `sampuser` **tidak diberikan hak DDL** (`CREATE`, `ALTER`, `DROP`, `INDEX`, `GRANT`).
- Migrasi `003c` dijalankan manual oleh pemilik server sebagai `root`, lalu verifikasi izin `sampuser`:
  - `admin_ranks`: `SELECT` saja (read-only bagi runtime).
  - `bans`, `player_warns`, `admin_reports`: `SELECT, INSERT, UPDATE` (tanpa `DELETE` — menegakkan kebijakan soft-revoke/jejak audit!).
  - `audit_logs`: `SELECT, INSERT` (append-only; tidak boleh `UPDATE`/`DELETE`!).
  - `users`, `characters`: hak DML yang sudah berjalan tetap dipertahankan.

---

## 4. Desain Admin Panel CEF Ala txAdmin (In-Game)

### 4.1 Identitas Teknis, Integrasi Browser, dan Kepatuhan Tema

- **Lokasi Frontend:** `ui/src/pages/adminpanel/` (`index.html`, `adminpanel.css`, `adminpanel.js`, unit test di `ui/tests/adminpanel.test.mjs`).
- **Konstanta `server/src/core/config.inc`:**
  - `CEF_URL_ADMIN = "http://cef/rp_ui/pages/adminpanel/index.html"`
  - `BROWSER_ID_ADMIN = 1008` *(tidak bentrok dengan `BROWSER_ID_BANK = 1006` pada `main` maupun `BROWSER_ID_SHOP = 1007` pada branch `port-inventory`)*.
  - Layer CEF: `75` (di atas HUD `10`, Inventory `50`, Bank `60`; di bawah Login `100` & Loading `200`).
- **Kepatuhan Tema 3D Glass Opsi A (`ui/src/shared/theme.css`):**
  - `html, body { background: transparent !important; }` — dunia GTA tetap terlihat samar di sekitar jendela panel.
  - Palet resmi Navy–Emas–Perak (`--bg-panel`, `--accent-gold`, `--accent-silver`, `--text-primary`, `--danger`, `--success`).
  - **Maksimal 1 `backdrop-filter: blur(14px)`** hanya pada kontainer utama `.admin-shell` (0 `backdrop-filter` pada sidebar, tabel, baris pemain, drawer aksi, kartu statistik, maupun modal konfirmasi — menjaga FPS stabil di WebView/CEF in-game).
  - **Zero `innerHTML`** untuk data dinamis: seluruh nama pemain, akun, alasan ban, dan ringkasan log dirender memakai `textContent` / DOM builder aman (anti-XSS).
  - **Tutup cepat:** tombol `×` di header atau tombol `ESC` memicu event `admin:close` dan melepaskan fokus kursor.

### 4.2 Struktur Tab & Fitur Utama (Terinspirasi txAdmin)

1. **Sidebar Kiri (Navigasi Ringkas + Badge Identitas Admin):**
   - Header: Logo/nama **Kota Impian — Admin Panel**, nama admin, badge rank berwarna (`Helper`..`Owner`), status toggle **On Duty / Off Duty**.
   - Menu Tab (visibilitas & status aktif disaring sesuai level admin, namun **tetap divalidasi penuh di server**):
     1. **Dashboard** *(Lv 1+)*
     2. **Pemain Online** *(Lv 1+)*
     3. **Daftar Ban** *(Lv 2+)*
     4. **Log Aksi** *(Lv 2+ — Lv 2 melihat log moderasi umum; Lv 4+ melihat juga kategori `admin_sec` & `economy`)*
     5. **Pengumuman** *(Lv 2+)*
     6. **Tiket Report/Ask** *(Lv 1+, hadir penuh di Irisan 4)*

2. **Tab 1 — Dashboard (Ringkasan Kesehatan Server):**
   - **Kartu Metrik Utama (4 kartu):**
     - Pemain Online (`online / max_players`, termasuk jumlah Admin On-Duty).
     - Uptime Server (`HHj MMm`, tickrate server, status koneksi DB utama & pool transaksi ekonomi).
     - **Statistik `/txstats` (Pool Transaksi Ekonomi):** Total transaksi, jumlah transaksi lambat (`>=150ms`), latensi maksimum (`max_lat`), kedalaman antrean saat ini & puncak (`cur_q / max_q`), serta distribusi bucket (`<25ms`, `25-99ms`, `100-200ms`, `>200ms`).
       > *Catatan integrasi lintas-branch:* Counter `/txstats` saat ini berada di `port-inventory` (`economy_db.inc`). Jika Irisan 2 Admin diimplementasikan sebelum `port-inventory` di-merge ke `main`, modul admin menyediakan accessor aman `Admin_CollectTxStats(...)` yang membaca counter dari `economy_db.inc` bila tersedia atau menampilkan status `"Menunggu sinkronisasi metrik pool"` tanpa error kompilasi.
     - Ringkasan Moderasi 24 Jam (jumlah kick, warn, jail, mute, ban aktif).
   - **Feed Log Terbaru:** 10 baris terbaru dari `audit_logs` (`category IN ('admin','economy')`) dengan tombol cepat "Buka Semua Log".
   - **Aksi Cepat Admin:** Toggle On/Off Duty (`/aduty`), Toggle Hide (`/ahide`, Lv 3+), Refresh Data (terkena rate limit).

3. **Tab 2 — Daftar Pemain Online & Drawer Aksi Per Pemain:**
   - **Pencarian & Filter (client-side pada snapshot server terbaru + tombol refresh):**
     - Cari berdasarkan ID pemain, nama RP karakter, atau nama akun (`users.username`).
     - Filter chip: `Semua`, `Admin`, `Jailed`, `Muted`, `Frozen`, `Knockdown`.
   - **Tabel Pemain:** Kolom `ID`, `Nama Karakter`, `Akun`, `Ping`, `Level / Rank`, `Status Badge` (`DUTY`, `JAIL`, `MUTE`, `FREEZE`, `KO`), tombol `Kelola`.
   - **Drawer Aksi Per Pemain (sisi kanan saat pemain dipilih):**
     - **Info Detail:** User ID, Char ID, Nama RP, Akun, Rank Admin, HP/Armour, Lapar/Haus/Stres, Uang Tunai & Bank (read-only snapshot dari server), Jumlah Warn Aktif, Sisa Jail/Mute, Lokasi (Int/VW), IP *(hanya dikirim server jika `actorLevel >= 3`)*.
     - **Aksi Cepat (Lv 1+):** `Spectate` *(Irisan 4)*, `Goto`, `Gethere`, `Heal / Revive`, `Freeze / Unfreeze` *(Lv 2+)*.
     - **Aksi Moderasi (dengan input alasan wajib + durasi):**
       - `Kick` *(Lv 1+, alasan wajib)*
       - `Warn` *(Lv 1+, alasan wajib)* & `Lihat/Cabut Warn` *(Lv 2+)*
       - `Mute` / `Unmute` *(Lv 1+, durasi menit 1–1440 + alasan wajib)*
       - `Jail` / `Unjail` *(Lv 1+, durasi menit 1–1440 + alasan wajib)*
       - `Ban` *(Lv 2+: durasi 1–30 hari; Lv 3+: boleh `0` permanen; alasan wajib + modal konfirmasi 2 tahap)*
     - **Aksi Ekonomi (Lv 3+, konfirmasi 2 tahap + alasan wajib):**
       - `Tambah/Kurangi Uang Tunai` -> memanggil **`Econ_AdminGiveCash(adminid, targetid, delta, reason)`**.
       - `Set Uang Tunai` -> memanggil **`Econ_AdminSetCash(adminid, targetid, amount, reason)`**.
       - *Tidak ada input edit langsung kolom DB di luar API Ekonomi.*
     - **Aksi Item (Give Item / Clear Inventory):**
       - Ditampilkan sebagai bagian terkunci dengan badge eksplisit: **"Menunggu Inventory Terverifikasi"** *(disabled di UI dan ditolak di server hingga branch `port-inventory` terverifikasi in-game dan di-merge ke `main`)*.
     - **Aksi Manajemen Rank (Lv 5 / RCON, konfirmasi 2 tahap):**
       - `Set Level Admin (0–5)` sesuai aturan hierarki ketat; otomatis menutup/menyegarkan panel milik target bila target sedang membuka Admin Panel.

4. **Tab 3 — Daftar Ban (Lv 2+):**
   - Pencarian berdasarkan username, IP, nama admin, atau ID ban; filter `Aktif` / `Dicabut/Kadaluarsa`; paginasi (`20` baris/halaman).
   - Tombol **`Unban`** *(Lv 2+ untuk ban yang dibuat oleh level <= level sendiri atau Lv 3+ untuk semua ban aktif)* membuka modal konfirmasi dengan **alasan unban wajib** -> soft-revoke `active=0`.

5. **Tab 4 — Log Aksi Admin (`audit_logs`, Lv 2+):**
   - Filter kategori (`admin`, `economy`, `admin_sec` [Lv 4+]), filter aksi (`kick`, `ban`, `unban`, `warn`, `jail`, `mute`, `makeadmin`, `admin_set_cash`, dll.), filter nama/ID pelaku atau target, paginasi (`25` baris/halaman, terbaru di atas).

6. **Tab 5 — Pengumuman Server (Lv 2+):**
   - Form kirim pengumuman global ke seluruh pemain (chat berwarna + toast banner CEF), pilihan jenis (`Info`, `Peringatan`, `Maintenance`), pratinjau lokal, modal konfirmasi 2 tahap, cooldown global per admin 10 detik, tercatat di `audit_logs`.

---

## 5. Model Keamanan, Validasi, dan Siklus Hidup Panel

### 5.1 Aturan Hierarki Ketat (`Admin_CanActOn`)

```
Definisi level efektif:
  actorLevel  = IsPlayerAdmin(actorid) ? 6 : gPlayer[actorid][pAdminLevel]   // RCON konsol = 6 (di atas Owner Lv 5)
  targetLevel = IsPlayerAdmin(targetid) ? 6 : gPlayer[targetid][pAdminLevel]
```

| Kategori Aksi | Aturan Hierarki Server | Penanganan Pelanggaran |
|---|---|---|
| **Moderasi & Kontrol** (`kick`, `ban`, `oban`, `warn`, `unwarn`, `mute`, `jail`, `ojail`, `freeze`, `slap`, `gethere`, `setint`, `setvw`, `setskin`) | **WAJIB `actorLevel > targetLevel`** dan `actorid != targetid` *(kecuali unfreeze/unjail/revive diri sendiri bila diperlukan)* | Ditolak server (`"Tidak dapat menindak admin dengan level setara atau lebih tinggi."`) + catat ke `audit_logs` (`category='admin_sec'`, `action='hierarchy_denied'`). |
| **Promosi / Demosi (`makeadmin` / Set Level)** | Hanya `actorLevel >= 5` (Owner/RCON). Tidak boleh mengubah level diri sendiri, tidak boleh menindak target dengan `targetLevel >= actorLevel`, dan `newLevel` harus `0..5` (RCON boleh `0..5`; Owner Lv 5 hanya boleh menetapkan `0..4` ke orang lain agar tidak menciptakan konflik sesama Owner tanpa RCON). | Ditolak + catat `audit_logs` (`admin_sec`). |
| **Inspeksi / Non-Destruktif** (`info`, `goto`, `revive`, `sethp`, `setneeds`) | Boleh pada pemain biasa maupun diri sendiri; pada admin lebih tinggi, `goto` & `info` tetap diizinkan sesuai min level, tetapi `sethp`/`setneeds` tetap mematuhi `actorLevel >= targetLevel`. | Ditolak bila kurang level. |
| **Aksi Offline (`oban`, `ojail`, `owarn`)** | Server WAJIB membaca `users.role` target dari database terlebih dahulu dalam callback async sebelum mengeksekusi penindakan; tolak jika `actorLevel <= dbTargetRole`. | Ditolak + catat `audit_logs`. |

### 5.2 Validasi Sisi Server, Alasan Wajib, Rate Limit, dan Konfirmasi

1. **Zero Trust terhadap CEF Client:**
   - Setiap callback event `admin:*` WAJIB memeriksa secara berurutan:
     1. `browserid == BROWSER_ID_ADMIN`
     2. `gPlayer[playerid][pLoggedIn] && gPlayer[playerid][pAdminPanelOpen]`
     3. `Admin_HasLevel(playerid, requiredMinLevel)` (dibaca dari state server `gPlayer[playerid][pAdminLevel]`, **bukan** dari payload JS!)
     4. Validasi target (`targetid` online, `pLoggedIn`, cocok dengan `targetCharId`/`targetUserId` untuk mencegah *slot reuse race condition* jika pemain logout dan ID-nya langsung dipakai pemain lain!)
     5. Cek hierarki `Admin_CanActOn(playerid, targetid)`
     6. Validasi batas nilai numerik & sanitasi string (hapus karakter kontrol `\r`, `\n`, tab, trim spasi awal/akhir, tolak teks kosong).
   - **SQL Safety:** 100% query async (`mysql_tquery`), **0 penggunaan `%s`** di `mysql_format` (hanya `%d` dan `%e` serta `NULLIF(%d, 0)` / cabang query terpisah), **0 `mysql_query` sinkron**.
2. **Alasan Wajib (`Admin_ValidateReason`):**
   - Wajib diisi (`3 <= panjang <= 120` karakter setelah trim) untuk: `kick`, `ban`, `oban`, `unban`, `warn`, `unwarn`, `clearwarn`, `mute`, `jail`, `ojail`, `setmoney`, `givemoney`, `makeadmin`.
   - Input kosong atau hanya spasi langsung ditolak server meskipun klien memodifikasi JS untuk melewati validasi HTML.
3. **Rate Limiting (Per Admin, Berbasis `GetTickCount()`):**
   - Refresh data (`dashboard`, `players`, `bans`, `logs`): maks **1 request / 1.000 ms**.
   - Aksi per pemain (`kick`, `warn`, `mute`, `jail`, `freeze`, `heal`, `tp`): maks **1 aksi / 1.000 ms**; burst maksimum 10 aksi / 30 detik.
   - Aksi berat (`ban`, `unban`, `setmoney`, `givemoney`, `makeadmin`): maks **1 aksi / 3.000 ms**.
   - Pengumuman server (`announce`): maks **1 pesan / 10.000 ms**.
   - Pelanggaran berulang (>5 kali ditolak dalam 30 detik) dicatat ke `audit_logs` (`admin_sec`, `rate_limited`).
4. **Konfirmasi Aksi Berat (2 Tahap di UI + Token Konfirmasi Opsional):**
   - Modal konfirmasi eksplisit di UI (menampilkan ringkasan target, nominal/durasi, dan alasan) wajib disetujui sebelum mengirim event untuk: `ban`, `unban`, `setmoney`, `givemoney`, `makeadmin`, `announce`, `clearwarn`, dan `jail > 60 menit`.
5. **Audit Log 100% & Integritas Ekonomi:**
   - Setiap aksi yang berhasil maupun percobaan pelanggaran hak/hierarki ditulis ke `audit_logs` melalui `Db_AuditLog(...)`.
   - Perubahan uang tunai dari panel maupun command **hanya** memanggil `Econ_AdminSetCash` / `Econ_AdminGiveCash` sehingga saldo DB, tabel `bank_transactions` (ledger), HUD GTA, dan HUD CEF selalu konsisten dan atomik.

### 5.3 Cara Membuka Panel & Penutupan Otomatis Saat Level Berubah

- **Cara Membuka:**
  - Command `/ap` dengan alias `/admin` (`alias:ap("admin")`).
  - Persyaratan: `gPlayer[playerid][pLoggedIn] == true` dan `Admin_HasLevel(playerid, 1)` (Lv 1–5 atau RCON).
  - Pemain Lv 0 yang mengetik `/ap` atau `/admin` mendapat pesan galat standar dan dicatat bila mencoba mengirim event CEF palsu.
  - Tidak boleh dibuka saat panel modal lain sedang aktif (Bank/Inventory/Credits) — atau otomatis menutup panel non-HUD lain terlebih dahulu agar fokus kursor tidak bertabrakan.
- **Penutupan Otomatis & Pencabutan Hak Real-Time (`Admin_OnLevelChanged`):**
  - Setiap kali `gPlayer[targetid][pAdminLevel]` diubah (oleh `/makeadmin`, panel CEF, atau `switchchar` / reset):
    1. Jika `newLevel < 1`: jika `gPlayer[targetid][pAdminPanelOpen]` aktif -> segera panggil `AdminPanel_Close(targetid)` (`CEF_FocusBrowser(..., false)` + `CEF_DestroyBrowser(targetid, BROWSER_ID_ADMIN)`), matikan status `pAdminDuty` (cabut 3D label, pulihkan HP ke `<=100.0` dan warna normal), hentikan `spectate` / `noclip` bila aktif, dan kirim pesan chat bahwa akses admin dicabut.
    2. Jika `newLevel >= 1` dan `newLevel < oldLevel` (demosi parsial, mis. Lv 4 -> Lv 1): tutup paksa atau paksa *re-init* `admin:init` dengan daftar kemampuan (*capabilities*) baru sehingga tab/tombol tingkat tinggi langsung hilang; semua request dalam perjalanan (*in-flight*) yang melebihi `newLevel` otomatis ditolak di server.
    3. Jika `newLevel > oldLevel` dan panel sedang terbuka: kirim ulang `admin:init` dengan level & capabilities terbaru.
  - Pada `OnPlayerDisconnect` dan `/gantikarakter`: bersihkan seluruh state panel, duty, spectate, dan cooldown admin.

---

## 6. Wireframe, Event Bridge, Kasus Uji, dan Rencana Irisan

### 6.1 Wireframe Antarmuka Admin Panel CEF (1280x720, 3D Glass Opsi A)

#### A. Layar Dashboard (`/ap`)
```text
+---------------------------------------------------------------------------------------------------+
|  [KOTA IMPIAN] ADMIN PANEL             Rank: [Head Admin Lv 4]  [ON DUTY ●]  [Refresh]      [ X ] |
+--------------------+------------------------------------------------------------------------------+
|  NAVIGASI          |  DASHBOARD SERVER                                                            |
|  > Dashboard       |  +------------------+ +------------------+ +------------------+ +----------+ |
|    Pemain Online   |  | PEMAIN ONLINE    | | UPTIME & CORE    | | POOL TRANSAKSI   | | MOD 24J  | |
|    Daftar Ban      |  |   42 / 100       | | 06j 42m | 198t   | | Total: 1.240     | | Kick:  3 | |
|    Log Aksi        |  | Admin Duty: 3    | | DB: OK | Econ:OK | | Slow:0 Max:18ms  | | Warn:  5 | |
|    Pengumuman      |  +------------------+ +------------------+ +------------------+ +----------+ |
|    Tiket [Ir.4]    |                                                                              |
|                    |  DISTRIBUSI LATENSI (/txstats)                                               |
|  ----------------  |  <25ms: 1.190 (96%) | 25-99ms: 46 | 100-200ms: 4 | >200ms: 0 | Q: 0 (Max 2) |
|  AKSI CEPAT        |                                                                              |
|  [Toggle Aduty]    |  LOG AKSI TERBARU (audit_logs)                                 [Lihat Semua] |
|  [Toggle Ahide]    |  +----------+---------------+-----------+----------------------------------+ |
|                    |  | Waktu    | Pelaku        | Aksi      | Ringkasan                        | |
|                    |  +----------+---------------+-----------+----------------------------------+ |
|                    |  | 16:40:12 | AdminBudi(L3) | ban       | Ban Riko_S (7 hari): RDM         | |
|                    |  | 16:38:05 | AdminSari(L3) | givemoney | Econ_AdminGiveCash +$5.000 ...   | |
|                    |  | 16:31:44 | HelperAdi(L1) | kick      | Kick Doni_P: AFK di tengah jalan | |
|                    |  +----------+---------------+-----------+----------------------------------+ |
+--------------------+------------------------------------------------------------------------------+
```

#### B. Layar Pemain Online + Drawer Aksi Per Pemain
```text
+--------------------+----------------------------------------------+-------------------------------+
|  NAVIGASI          |  PEMAIN ONLINE (42)                          |  DETAIL & AKSI PEMAIN         |
|    Dashboard       |  [Cari ID / Nama RP / Akun...       ] [Cari] |  Budi_Santoso (ID: 12)        |
|  > Pemain Online   |  [Semua] [Admin] [Jail] [Mute] [Freeze] [KO] |  Akun: budi99 | Role: Lv 0    |
|    Daftar Ban      |  +----+----------------+--------+----------+ |  HP: 85 | Lapar: 70 | Warn: 1 |
|    Log Aksi        |  | ID | Nama Karakter  | Ping   | Status   | |  Cash: $12.500 | Bank:$45.000 |
|    Pengumuman      |  +----+----------------+--------+----------+ |  IP: 10.x.x.x (Lv 3+)         |
|                    |  |  3 | Sari_Wijaya    |  24ms  | [DUTY]   | |  ---------------------------  |
|                    |  | 12 | Budi_Santoso * |  41ms  | [WARN:1] | |  [Goto] [Gethere] [Revive]    |
|                    |  | 19 | Riko_Saputra   |  55ms  | [JAIL]   | |  [Freeze] [Spec (Ir.4)]       |
|                    |  | 27 | Andi_Pratama   |  38ms  | [MUTE]   | |  ---------------------------  |
|                    |  +----+----------------+--------+----------+ |  MODERASI (Alasan Wajib)      |
|                    |                                              |  [Kick] [Warn] [Mute] [Jail]  |
|                    |                                              |  [Ban (Konfirmasi 2 Tahap)]   |
|                    |                                              |  ---------------------------  |
|                    |                                              |  EKONOMI (via Econ_* API)     |
|                    |                                              |  [Give Money] [Set Money]     |
|                    |                                              |  ITEM (Disabled)              |
|                    |                                              |  *Menunggu inventory          |
|                    |                                              |   terverifikasi*              |
|                    |                                              |  RANK (Lv 5 / RCON)           |
|                    |                                              |  [Set Level Admin 0-5]        |
+--------------------+----------------------------------------------+-------------------------------+
```

#### C. Layar Daftar Ban & Log Aksi (Pola Seragam)
```text
+--------------------+------------------------------------------------------------------------------+
|  NAVIGASI          |  DAFTAR BAN                                      [Aktif (14)] [Riwayat (62)] |
|    Dashboard       |  [Cari username / IP / ID ban...          ] [Cari]                           |
|    Pemain Online   |  +-----+------------+-------------+------------+------------+--------------+ |
|  > Daftar Ban      |  | #ID | Akun / IP  | Oleh Admin  | Alasan     | Kadaluarsa | Aksi         | |
|    Log Aksi        |  +-----+------------+-------------+------------+------------+--------------+ |
|    Pengumuman      |  | 108 | riko_s     | AdminBudi   | RDM berul..| 2026-12-03 | [Unban]      | |
|                    |  | 107 | cheater99  | OwnerRaka   | Mod ilegal | Permanen   | [Unban]      | |
|                    |  +-----+------------+-------------+------------+------------+--------------+ |
|                    |                                       [ < Sebelumnya ]  Hal 1/4  [ Berikut > ] |
+--------------------+------------------------------------------------------------------------------+
```

### 6.2 Daftar Lengkap CEF Event Bridge (`admin:*`)

Semua payload besar menggunakan JSON terstruktur satu string (pola sama seperti `bank:state` / `inv:state`) agar mudah diuji unit di Node (`ui/tests/adminpanel.test.mjs`) dan bebas batasan jumlah argumen CEF.

| Nama Event | Arah | Min Level | Payload | Validasi Server & Catatan |
|---|---|---|---|---|
| `admin:ready` | CEF -> Server | Lv 1+ | *(kosong)* | Cek `browserid == BROWSER_ID_ADMIN`, `pAdminPanelOpen`, `Admin_HasLevel(1)`; balas `admin:init` + `admin:dashboard`. |
| `admin:close` | CEF -> Server | Lv 1+ | *(kosong)* | Tutup browser `BROWSER_ID_ADMIN`, lepas fokus kursor, set `pAdminPanelOpen = false`. |
| `admin:init` | Server -> CEF | — | JSON `{self: {id, name, account, level, rankName, colorHex, duty, hidden}, capabilities: {canBan, maxBanDays, canUnban, canMoney, canSetAdmin, canAnnounce, canViewIp, canViewSecLogs, itemActionsReady: false}}` | Dikirim saat panel siap & setiap kali level/duty berubah; `itemActionsReady` selalu `false` sampai inventory terverifikasi. |
| `admin:req_dashboard` | CEF -> Server | Lv 1+ | *(kosong)* | Rate limit 1/detik; balas `admin:dashboard`. |
| `admin:dashboard` | Server -> CEF | — | JSON `{online, maxPlayers, dutyAdmins, uptimeSec, tickRate, dbOk, econDbOk, txStats: {...}, mod24h: {...}, recentLogs: [...]}` | Diambil async dari memori + query ringkas `audit_logs` & `bans`. |
| `admin:req_players` | CEF -> Server | Lv 1+ | *(kosong)* | Rate limit 1/detik; balas `admin:players`. |
| `admin:players` | Server -> CEF | — | JSON `{players: [{id, charId, userId, name, account, ping, level, adminLevel, rankName, duty, jailed, muted, frozen, ko}]}` | Tanpa IP (IP hanya di `admin:player_detail` untuk Lv 3+). |
| `admin:req_player_detail` | CEF -> Server | Lv 1+ | `int targetId, int targetCharId` | Verifikasi target online & `pCharId == targetCharId`; balas `admin:player_detail` (termasuk saldo, needs, warn aktif, jail/mute, IP khusus Lv 3+). |
| `admin:player_detail` | Server -> CEF | — | JSON `{id, charId, userId, name, account, hp, armour, hunger, thirst, stress, cash, bank, warnCount, jailRemSec, muteRemSec, interior, vw, ipOrNull, warns: [...]}` | `ipOrNull` bernilai `null` jika `actorLevel < 3`. |
| `admin:toggle_duty` | CEF -> Server | Lv 1+ | *(kosong)* | Jalankan logika sama dengan `/aduty`; catat `audit_logs`; kirim ulang `admin:init` & `admin:feedback`. |
| `admin:toggle_hide` | CEF -> Server | Lv 3+ | *(kosong)* | Jalankan logika sama dengan `/ahide`; simpan `users.admin_hidden`; kirim `admin:init`. |
| `admin:player_action` | CEF -> Server | Bervariasi (1–5) | `string action, int targetId, int targetCharId, int numParam, string reason` | **Handler terpusat**: validasi `action` whitelist (`goto`, `gethere`, `revive`, `sethp`, `freeze`, `unfreeze`, `kick`, `warn`, `mute`, `unmute`, `jail`, `unjail`, `ban`, `givemoney`, `setmoney`, `setadmin`, `spec`), cek min level per aksi, cocokkan `targetCharId`, cek hierarki `Admin_CanActOn`, cek alasan wajib & batas `numParam`, rate limit, eksekusi (uang HANYA via `Econ_*`), tulis `audit_logs`, balas `admin:feedback`. Aksi item (`giveitem`/`clearinv`) ditolak dengan pesan `"Menunggu inventory terverifikasi"`. |
| `admin:req_bans` | CEF -> Server | Lv 2+ | `string filterMode, string search, int page` | Sanitasi `search` (`%e`), validasi `filterMode` (`active`/`all`), `page >= 1`, rate limit 1/detik; balas `admin:bans`. |
| `admin:bans` | Server -> CEF | — | JSON `{page, totalPages, totalRows, rows: [{id, username, ip, adminName, reason, expiresAt, active, createdAt, unbannedBy, unbanReason}]}` | `ip` disamarkan/null jika `actorLevel < 3`. |
| `admin:unban` | CEF -> Server | Lv 2+ | `int banId, string reason` | Validasi `banId > 0`, alasan wajib (3–120), rate limit 3s, cek hak unban, soft-revoke `UPDATE bans SET active=0 ...`, catat `audit_logs`, balas `admin:feedback` & refresh `admin:bans`. |
| `admin:req_logs` | CEF -> Server | Lv 2+ | `string category, string actionFilter, string search, int page` | Whitelist `category` (`all`, `admin`, `economy`, `admin_sec` [khusus Lv 4+]), `%e` saja, paginasi `LIMIT 25 OFFSET ...`; balas `admin:logs`. |
| `admin:logs` | Server -> CEF | — | JSON `{page, totalPages, rows: [{id, category, action, actorUserId, targetUserId, summary, createdAt}]}` | Selalu terbaru di atas (`ORDER BY id DESC`). |
| `admin:announce` | CEF -> Server | Lv 2+ | `string kind, string message` | Whitelist `kind` (`info`/`warning`/`maintenance`), panjang 5–180 karakter, sanitasi tilde/newline, rate limit 10s, broadcast, catat `audit_logs`, balas `admin:feedback`. |
| `admin:feedback` | Server -> CEF | — | `bool ok, string message` | Menampilkan toast hasil aksi di pojok panel CEF (rendered via `textContent`). |
| `admin:force_close` | Server -> CEF | — | `string reason` | Dikirim server sebelum menghancurkan browser jika level admin target dicabut/berubah. |

### 6.3 Daftar Kasus Uji Wajib (Unit + Integrasi + In-Game)

| ID | Skenario Uji | Prasyarat | Hasil yang Diharapkan |
|---|---|---|---|
| **A-01** | Non-admin mencoba membuka panel (`/ap` / `/admin`) | Pemain Lv 0 login | Ditolak dengan pesan error; browser `BROWSER_ID_ADMIN` tidak pernah dibuat. |
| **A-02** | **Percobaan eskalasi hak dari klien non-admin** | Pemain Lv 0 menembakkan event CEF palsu `admin:player_action` / `admin:unban` / `admin:announce` | Server menolak total (`Admin_HasLevel` gagal), tidak ada perubahan state/DB, tercatat di `audit_logs` (`category='admin_sec'`, `action='auth_denied'`). |
| **A-03** | **Admin level rendah menindak level lebih tinggi** | Helper (Lv 1) mencoba `/kick` atau `admin:player_action(kick)` ke Moderator (Lv 2) / Owner (Lv 5) | Ditolak oleh `Admin_CanActOn`; target tidak terpengaruh; tercatat di `audit_logs` (`hierarchy_denied`). |
| **A-04** | **Admin level setara menindak sesama level** | Moderator (Lv 2) mencoba `/ban`, `/freeze`, `/jail`, `/warn`, atau `/mute` ke Moderator (Lv 2) lain | Ditolak ketat (`actorLevel > targetLevel` gagal); tercatat di `audit_logs` (`hierarchy_denied`). |
| **A-05** | Eskalasi privilege fitur di dalam panel | Helper (Lv 1) yang membuka panel secara sah menembakkan event `admin:player_action(ban)` atau `setmoney` atau `req_logs(admin_sec)` | Server menolak karena `requiredMinLevel` tidak terpenuhi; tercatat di `audit_logs`. |
| **A-06** | **Penutupan otomatis saat level turun ke 0** | Admin Lv 2 sedang membuka panel CEF & On-Duty, lalu Owner (Lv 5) menurunkan levelnya ke `0` via `/makeadmin` atau Panel | Panel CEF target langsung tertutup (`admin:force_close` + destroy browser), `pAdminDuty` dicabut (3D label hapus, HP kembali <=100), dan percobaan event lanjutan langsung ditolak. |
| **A-07** | Demosi parsial saat panel terbuka | Head Admin (Lv 4) sedang membuka tab Ban/Log, lalu diturunkan ke Helper (Lv 1) | Panel target menyegarkan `admin:init` (tab Ban/Log & tombol Ban/Money hilang) dan server menolak request Lv 2+ yang tersisa. |
| **A-08** | Alasan kosong / hanya spasi | Admin Lv 2 menjalankan `kick`, `ban`, `warn`, `mute`, `jail`, atau `unban` dengan alasan `""` atau `"   "` | Ditolak server (`Admin_ValidateReason` gagal), tidak ada penindakan maupun penulisan DB. |
| **A-09** | Batas durasi ban per level | Moderator (Lv 2) mencoba ban `0` (permanen) atau `45` hari; Senior Admin (Lv 3) mencoba ban `0` (permanen) | Lv 2 ditolak (maks 30 hari sesuai `admin_ranks.max_ban_days`); Lv 3 berhasil ban permanen (`expires_at IS NULL`), login ulang target diblokir. |
| **A-10** | Soft-revoke unban & re-login | Admin Lv 3 melakukan unban dengan alasan wajib via Panel / `/unban` | Baris di `bans` tetap ada dengan `active=0`, `unbanned_by_user_id`, `unban_reason`, `unbanned_at` terisi; akun bisa login kembali; tercatat di `audit_logs`. |
| **A-11** | Persistensi Jail & Mute lintas relog | Admin menjail (5 menit) & mute (5 menit) pemain, lalu pemain disconnect & login lagi setelah 1 menit | Sisa waktu `jail_until` & `mute_until` tetap aktif dari DB (tidak hilang saat relog); pemain mute tidak bisa chat IC/OOC/PM sampai waktu habis. |
| **A-12** | Warn & Unwarn soft-revoke | Admin memberi 2 warn ke pemain, cek `/awarn`, lalu cabut 1 warn dengan `/unwarn` | `player_warns` menyimpan 2 baris (1 `active=1`, 1 `active=0` lengkap dengan `revoked_by_user_id` & `revoke_reason`). |
| **A-13** | Pemberian uang lewat Panel -> `Econ_*` API | Admin Lv 3 melakukan `givemoney +5000` & `setmoney 10000` dari Admin Panel | Memanggil `Econ_AdminGiveCash`/`Econ_AdminSetCash`; baris ledger tercipta di `bank_transactions`, saldo DB = HUD GTA = HUD CEF, tercatat di `audit_logs`. |
| **A-14** | Aksi item terkunci sebelum inventory terverifikasi | Admin Lv 3/4 membuka drawer pemain atau mengirim event item palsu | Tombol item di UI disabled dengan label *"Menunggu inventory terverifikasi"*; server menolak event item palsu. |
| **A-15** | Slot reuse protection (`targetCharId` mismatch) | Admin memilih pemain ID 5 (`charId=10`), pemain 5 logout dan pemain baru (`charId=25`) masuk slot ID 5 sebelum admin klik Ban | Server mendeteksi `gPlayer[5][pCharId] != 10`, menolak aksi agar tidak salah sasaran. |
| **A-16** | Uji SQL Injection & XSS di Panel | Alasan ban/warn/pengumuman berisi `'); DROP TABLE bans; --` dan `<img src=x onerror=alert(1)>` | Query menggunakan `%e` sehingga tersimpan aman sebagai teks literal (tabel utuh); UI merender via `textContent` tanpa eksekusi script. |
| **A-17** | Rate limiting aksi & pengumuman | Admin mengirim 2 pengumuman dalam 2 detik atau spam refresh 10x/detik | Request ke-2 ditolak dengan feedback rate limit; server tetap responsif. |
| **A-18** | Offline moderation hierarchy (`oban` / `ojail` / `owarn`) | Admin Lv 2 mencoba `/ojail` atau `/owarn` terhadap akun offline dengan `users.role = 4` | Callback DB mengecek `users.role`, menolak aksi dan mencatat ke `audit_logs` (`hierarchy_denied`). |
| **A-19** | Unit test Node UI (`ui/tests/adminpanel.test.mjs`) | Menjalankan `node --test` | Memverifikasi: 0 `innerHTML` di `adminpanel.js`, maksimal 1 `backdrop-filter` di `adminpanel.css`, `html, body` transparan, visibilitas tab sesuai `capabilities`, modal konfirmasi 2 tahap, badge item terkunci, dan `admin:force_close`. |
| **A-20** | Hak `sampuser` tanpa DDL & tanpa `DELETE` | Cek `SHOW GRANTS FOR 'sampuser'@'localhost'` + uji runtime | Semua fitur panel & command berjalan mulus sebagai `sampuser` tanpa error hak akses dan tanpa memerlukan `root`. |

### 6.4 Rencana Irisan Pengerjaan Bertahap (Menunggu Persetujuan Pemilik)

Implementasi dibagi menjadi **4 irisan kecil** yang masing-masing dapat dikompilasi, diuji, dan diverifikasi secara independen sebelum lanjut ke irisan berikutnya:

| Irisan | Ruang Lingkup Utama | Modul / File Target (Usulan) | Kriteria Selesai |
|---|---|---|---|
| **Irisan 1 — Fondasi Rank, Skema `003c`, Hierarki & Command Inti** | Migrasi `003c` (dijalankan pemilik sebagai `root`), pemuatan `admin_ranks`, helper `Admin_CanActOn` & `Admin_ValidateReason`, perbaikan SQL `%s` pada `/ban`, penegakan hierarki pada seluruh command `admin_cmds.inc`, penambahan `/aduty`, `/a`, `/admins`, `/stafflist`, `/ahide`, `/freeze`, `/unfreeze`, `/slap`, `/setarmour`, `/setskin`, `/setint`, `/setvw`, `/gotoco`, `/settime`, `/setweather`, `/astats`, `/getip`, `/apm`, `/togooc`, `/clearallchat`, `/id`, serta `Admin_OnLevelChanged`. | `server/sql/003c_admin.sql`, `server/src/admin/admin_config.inc`, `server/src/admin/admin_core.inc`, `server/src/commands/admin_cmds.inc` | Kompilasi 0 warning/error; migrasi `003c` lulus 2x idempoten; uji hierarki, `/aduty`, `/a`, `/freeze`, dan `/ban` tanpa `%s` lulus. |
| **Irisan 2 — Admin Panel CEF (Dashboard + Daftar Pemain + Aksi Inti)** | Halaman CEF `ui/src/pages/adminpanel/` (3D Glass Opsi A, maks 1 `backdrop-filter`, 0 `innerHTML`), `BROWSER_ID_ADMIN = 1008`, command `/ap` (`/admin`), tab Dashboard (termasuk metrik `/txstats` dengan fallback aman), tab Pemain Online + pencarian/filter + Drawer Detail & Aksi (teleport, heal/revive, freeze, kick, money via `Econ_*`, set admin level, tombol item terkunci *"menunggu inventory terverifikasi"*), auto-close saat level berubah, rate limit, unit test Node. | `server/src/admin/admin_panel.inc`, `ui/src/pages/adminpanel/*`, `ui/tests/adminpanel.test.mjs` | `node --test` lulus; uji A-01 s.d. A-08, A-13 s.d. A-17, A-19 lulus in-game. |
| **Irisan 3 — Moderasi Persisten (Ban/Unban, Warn, Jail, Mute, Log & Pengumuman)** | Perintah & integrasi Panel untuk `/unban`, `/oban`, `/banip`, `/unbanip`, `/warn`, `/unwarn`, `/awarn`, `/clearwarn`, `/owarn`, `/mute`, `/unmute` (blokir chat saat mute), `/jail`, `/unjail`, `/ojail`, `/ajail` (timer & respawn jail persisten), `/ann`, `/annp`, `/ostats`, `/aka`, `/akaip`, `/checkucp`, tab Daftar Ban, tab Log Aksi (`audit_logs` + filter/paginasi), tab Pengumuman Server. | `server/src/admin/admin_moderation.inc`, perluasan `admin_panel.inc` & `ui/src/pages/adminpanel/*` | Uji A-09 s.d. A-12, A-18, A-20 lulus in-game; 0 `mysql_query` sinkron & 0 `%s`. |
| **Irisan 4 — Spectate, Tiket Report/Ask, NoClip & Utilitas Lanjutan** | `/spec` (+ tombol Spectate di Panel + pemulihan posisi/VW/Int aman), `/noclip`, sistem tiket `/report`, `/reports`, `/ar`, `/clearreports`, `/ask`, `/asks`, `/ans`, `/clearask` (tabel `admin_reports` + tab Tiket di Panel), `/sendto`, `/sendtoplayer`, `/gotols`, `/gotosf`, `/tpm`, `/areviveall`, `/sethpall`, `/setlevel`, `/changegender`, `/achangename`, `/schedulemt`, `/near`, `/fixes`, `/ntag`. *(Aktivasi aksi item di Panel dilakukan terpisah setelah branch `port-inventory` terverifikasi & di-merge ke `main`.)* | `server/src/admin/admin_reports.inc`, `server/src/admin/admin_tools.inc`, perluasan panel CEF | Uji spectate, antrean tiket report/ask, noclip, dan audit log penuh lulus in-game. |

---

### Poin yang Memerlukan Persetujuan Pemilik Sebelum Implementasi
1. **Urutan & cakupan 4 irisan** di Bagian 6.4 (apakah Irisan 1 -> 2 -> 3 -> 4 sudah sesuai prioritas).
2. **Skema 6 level rank** (`0=Pemain`, `1=Helper`, `2=Moderator`, `3=Senior Admin`, `4=Head Admin`, `5=Owner`) dan batas ban Lv 2 maksimal 30 hari (permanen mulai Lv 3+).
3. **Daftar command yang diport / ditunda / dibuang** di Bagian 2 dan [`docs/COMMANDS.md`](../COMMANDS.md) — khususnya apakah ada command bertanda `Ditunda` atau `Dibuang` yang ingin dipindahkan ke salah satu irisan admin.
