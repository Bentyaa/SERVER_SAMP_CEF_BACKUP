# Audit Migrasi Fitur Server Lama (`GM-HOPE-3.0`) ke Kota Impian Roleplay (`open.mp` + `omp-cef`)

- **Tanggal Audit:** 2026-11-26
- **Sumber Audit (Read-Only):** `C:\Users\Pongo\Downloads\GM-HOPE-3.0` (karya tim pemilik proyek; tidak ada file yang diubah, dijalankan, dikompilasi, atau disalin ke repositori ini)
- **Target Repositori:** `d:\SERVER_SAMP_CEF` (`open.mp v1.6.7.3218`, klien SA-MP `0.3.DL-R1`, `omp-cef v1.4.1`, MariaDB `10.4.32`, tema 3D Glass Navy-Emas-Perak)
- **Basis Branch Audit:** Branch `port-audit` dibuat dari **`launcher-ime` (`4b86f3a`)** — dipilih karena `launcher-ime` adalah branch aktif paling baru yang seluruh tahapnya (M1 in-game, tema CEF 3D Glass, dan Launcher Fase 1–3) telah lulus uji manual, sedangkan Fase 4 (pembersihan aset lama & merge ke `theme-identity` -> `main`) belum disetujui untuk digabung.
- **Keputusan Pemilik Proyek:**
  1. **Migrasi Data Pemain Asli:** **Tidak** (mulai dengan database bersih; hanya memindahkan desain struktur & fitur secara bertahap).
  2. **Prioritas Fitur:** **Inti dulu** (ekonomi/bank, kendaraan, properti, inventory lanjutan) -> **Job** -> **Faksi** -> **Fitur lain** (smartphone, pakaian, radial menu, dll.).

---

## Ringkasan Eksekutif

`GM-HOPE-3.0` adalah gamemode SA-MP 0.3.7/0.3.DL berskala besar: **251 file `.pwn`/`.inc`** (~**185.000+ baris Pawn**), **~515+ perintah**, **168 array/grup TextDraw aktif** (~3.500+ pemanggilan `CreatePlayerTextDraw`/`TextDrawCreate`), dan **92 tabel MySQL** (0 foreign key, campuran engine `MyISAM`/`InnoDB` dan charset `latin1`/`utf8mb4`).

**Temuan Kunci Sebelum Porting:**
1. **Jangan menyalin kode mentah (lift-and-shift):** Gamemode lama bergantung berat pada `YSI\y_hooks` (464 hook), `easyDialog` (258 dialog berbasis `#emit`), 203 `mysql_query` sinkron (memblokir thread utama server), dan ribuan TextDraw manual. Porting harus dilakukan sebagai **penulisan ulang bersih per irisan vertikal** di `server/src/<domain>/` + UI CEF.
2. **Keamanan kritis di kode lama wajib tidak terbawa:** ditemukan bug **hilangnya `return 1;`** pada validasi deposit/withdraw bank (`systems_bank.inc`) yang memungkinkan duplikasi uang, `169` titik risiko SQL injection (`15` `format` + `154` `mysql_format` memakai `%s` tanpa `%e`), hash sandi lemah (`SHA256_PassHash` + `random()` salt), serta beberapa rahasia aktif (termasuk token bot Discord dan `rcon_password`) di file konfigurasi lama.
3. **Kabar baik kompatibilitas:** Server lama **sudah memakai `MySQL R41-4`**, `Pawn.CMD`, `streamer`, dan `sscanf2` — sama dengan stack yang sudah berjalan dan terverifikasi di repositori ini. Tidak ada ketergantungan nyata pada `SIF`, `colandreas`, `zcmd`, atau `izcmd` (hanya ada di `pawno/include/` tanpa `#include` aktif).

---

## 1. Inventaris Modul (`gamemodes/SERVER` & `gamemodes/commands`)

Total pada `gamemodes/`: **251 file `.pwn`/`.inc`** (termasuk `Main.pwn` sebesar 8.318 baris yang memuat ~197 file aktif via `#include` dan masih menyimpan beberapa file versi lama berdampingan seperti `PlayerSmartphone` vs `PlayerSmartphoneNew`, `ui_shortkeys` vs `ui_shortkeysnew`, `warung_functions` vs `warung_functionsnew`).

### 1.1 Modul Inti (Auth/Karakter, Spawn, Inventory, Ekonomi/Bank, Kendaraan, Properti)

| Folder / Modul | Tujuan | File | Baris | Perintah Utama | Tabel DB Dipakai | Dependensi Plugin/Include |
| :--- | :--- | :-: | :-: | :--- | :--- | :--- |
| `Main.pwn` (`<root>`) | Entry point, deklarasi `#include`, koneksi MySQL, orkestrasi load data & callback inti | 1 | 8.318 | *(tidak ada `CMD:` langsung)* | Memicu load ~38 tabel (`atms`, `house`, `player_vehicles`, `playerucp`, dll.) | `a_samp`, `a_mysql`, `streamer`, `sscanf2`, `Pawn.CMD`, `YSI`, `easyDialog`, `nex-ac`, `discord-connector`, `sampvoice`, dll. |
| `SERVER/systems` | Inti login/register UCP, ban check, dialog inti, native helper, bank dialog, anticheat v1/v2, emote, race, fade, spawn, update UI | 16 | 14.617 | `eprop1`, `race`, `relationcheck`, `update`, `updateall` (5) | `playerucp`, `player_characters`, `player_bans`, `blacklist_players`, `inventory`, `toys`, `weaponsettings`, `contacts`, `adminlogs`, `playerlogs`, `factionlogs`, `familieslogs`, `warninglogs`, `race_list`, `race_cps`, `stuffs` | `a_mysql`, `YSI\y_hooks`, `easyDialog`, `screen-colour-fader`, `strlib`, `nex-ac` |
| `SERVER/PlayerStuff` | Login UI, pemilihan karakter, pemilihan baju/toys, asuransi, starterpack, radial menu, kompas, FPS display, nametag, AFK, mancing, mini-game slot/XO/poker | 22 | 5.121 | `alscreen`, `changebet`, `cvc`, `do`, `flashlight`, `me`, `ntag`, `place`, `sid`, `spin`, `testscreen`, `xo` (12) | `player_characters`, `toys` | `YSI\y_hooks`, `Pawn.CMD`, `streamer`, `easyDialog` |
| `SERVER/inventory` | Sistem tas (inventory grid/slot), berat ransel, drop & pickup item dunia, pemakaian item, perintah admin item | 3 | 5.286 | `aremoveinv`, `asetitem`, `clearitems`, `giveitem`, `giveitemall`, `itemlist`, `setitem` (7) | `inventory`, `dropped`, `player_characters` | `a_mysql`, `streamer`, `sscanf2`, `Pawn.CMD`, `YSI\y_hooks`, `strlib` |
| `SERVER/Dynamic/Dynamic_Atm` | ATM dinamis (tarik, setor, transfer antar rekening, cek saldo) | 1 | 546 | `addatm`, `editatm`, `gotoatm`, `removeatm` (4) | `atms`, `player_characters` | `a_mysql`, `streamer`, `Pawn.CMD`, `YSI\y_hooks` |
| `SERVER/[Althaf]` | Paycheck/Payday, Dokter Lokal (NPC revive), Gacha & Coin Shop, Akses Gov, Area Santai, `ox_target` interaksi | 7 | 2.975 | `dokterloc`, `gacha`, `pclose` (3) | `player_characters` | `a_mysql`, `YSI\y_hooks`, `streamer`, `Pawn.CMD` |
| `SERVER/invoices` | Tagihan/invoice antar pemain & faksi | 1 | 333 | `invoice` (1) | `invoices`, `player_characters`, `stuffs` | `a_mysql`, `Pawn.CMD`, `easyDialog` |
| `SERVER/voucher` | Kode voucher / kompensasi pemain | 1 | 101 | `addkompensasi`, `klaimkompensasi`, `removekompensasi` (3) | `voucher`, `player_characters` | `a_mysql`, `Pawn.CMD` |
| `SERVER/vehicles` | Kepemilikan kendaraan pribadi & faksi, spawn/despawn, parkir, kunci, mesin, jual kendaraan, towing, bagasi | 3 | 4.611 | `myv`, `en`, `sl`, `sellveh`, `tow`, `untow`, `eject`, `windows`, `trunkfix`, `createpv`, `deletepv`, `setfuel`, dll. (30) | `player_vehicles`, `player_factionvehicle`, `vehicle_bagasi`, `vehicle_object` | `a_mysql`, `streamer`, `sscanf2`, `Pawn.CMD`, `EVF2`, `3DTryg`, `YSI\y_hooks` |
| `SERVER/fuel_system` | Konsumsi bahan bakar kendaraan & pengisian SPBU | 1 | 478 | *(interaksi tombol/dialog)* | `player_vehicles` *(via variabel memori)* | `YSI\y_hooks`, `streamer` |
| `SERVER/showroom` | Dealer / showroom pembelian kendaraan baru | 1 | 818 | *(interaksi tombol/TD)* | `player_vehicles`, `stuffs` | `a_mysql`, `YSI\y_hooks`, `streamer` |
| `SERVER/vehiclemod` | Modshop & aksesoris/stiker objek tempel kendaraan | 6 | 1.596 | `buymod` (1) | `vehicle_object` | `a_mysql`, `streamer`, `easyDialog`, `Pawn.CMD` |
| `SERVER/Dynamic` *(Properti & Garasi: House, Rusun, Gudang, Business, Warung, Workshop, GarasiKota, GarasiPribadi, Door, Gate, Rental, Pasar)* | Properti rumah/rusun/gudang + storage, bisnis & warung, workshop mekanik, garasi kota & pribadi, pintu/gerbang dinamis, rental motor/sepeda, pasar | 25 *(bagian dari 53)* | 17.078 | `addhouse`, `klaimrumah`, `addrusun`, `addgudang`, `createbisnis`, `bisnis`, `bwithdraw`, `addwarung`, `mywarung`, `addws`, `addgarkot`, `addgarage`, `createdoor`, `lockdoor`, `addgate`, `gate`, `addrental`, `addpasar`, dll. (~70) | `house`, `player_housestorage`, `dynamic_rusun`, `player_rusunstorage`, `gudang`, `player_gudang`, `business`, `warung`, `workshop`, `public_garage`, `private_garage`, `doors`, `gate`, `bike_rentals`, `pasar`, `player_characters`, `inventory`, `player_vehicles` | `a_mysql`, `streamer`, `sscanf2`, `Pawn.CMD`, `YSI\y_hooks`, `garageblock`, `easyDialog` |

### 1.2 Modul Pekerjaan (`SERVER/jobs`)

Total `SERVER/jobs`: **32 file**, **28.267 baris**, mencakup **1 pusat Disnaker + 20 sub-pekerjaan**.

| Sub-Folder | Tujuan | File | Baris | Perintah | Tabel DB | Dependensi |
| :--- | :--- | :-: | :-: | :--- | :--- | :--- |
| `Disnaker` | Pusat pendaftaran & informasi pekerjaan | 1 | 268 | *(interaksi dialog/key)* | `player_characters` | `YSI\y_hooks`, `easyDialog`, `streamer` |
| `farmer` + `Farmers` | Petani, tanam/panen, lumbung stok, sistem ladang | 6 | 12.354 | `buyplant`, `sellplant`, `setlumbung` | `lumbung`, `weeds`, `plants` | `a_mysql`, `streamer`, `YSI\y_hooks`, `YSI\y_timers` |
| `electrican` | Teknisi listrik kota (support grup) | 1 | 2.835 | `group`, `takekit`, `toggleelectric` | `player_characters` | `streamer`, `YSI\y_hooks`, `Pawn.CMD` |
| `miner` | Penambang (v1 + `minerv2_functions`) | 2 | 2.750 | *(interaksi checkpoint/key)* | — *(in-memory + inventory)* | `streamer`, `YSI\y_hooks` |
| `RicycleJob` | Daur ulang sampah/rongsokan | 2 | 2.014 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `bus` | Supir bus rute kota | 1 | 1.888 | *(rute CP)* | — | `streamer`, `YSI\y_hooks` |
| `mixer` | Pencampur beton / mini-game TD | 3 | 645 | *(TD interaktif)* | — | `YSI\y_hooks` |
| `tailor` | Penjahit pakaian | 2 | 635 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `chicken factory` | Pemotong/pengolah ayam (`butcher`) | 1 | 596 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `lumberjack` | Penebang kayu | 1 | 532 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `oilman` | Pekerja minyak | 1 | 526 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `fisherman` | Nelayan (`fishermanv2` + `nelayan_funcs`) | 2 | 508 | *(interaksi)* | `player_vehicles` | `streamer`, `YSI\y_hooks` |
| `hauling` | Pengiriman kargo truk | 2 | 463 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `milker` | Peternak sapi perah | 1 | 430 | *(interaksi)* | — | `streamer`, `YSI\y_hooks` |
| `sawit` | Pekerja perkebunan sawit | 1 | 354 | `joinjob`, `endjob`, `angkatsawit`, `jualSawit` | `player_characters` | `streamer`, `Pawn.CMD`, `YSI\y_hooks` |
| `forklift` | Sidejob forklift pelabuhan | 1 | 351 | *(sidejob CP)* | `player_characters` | `streamer`, `YSI\y_hooks` |
| `mowingjob` | Sidejob pemotong rumput | 1 | 345 | *(sidejob CP)* | `player_characters` | `streamer`, `YSI\y_hooks` |
| `delivery` | Sidejob kurir pengiriman | 1 | 328 | *(sidejob CP)* | `player_characters` | `streamer`, `YSI\y_hooks` |
| `trashmaster` | Sidejob truk sampah | 1 | 290 | *(sidejob CP)* | `player_characters` | `streamer`, `YSI\y_hooks` |
| `sweeper` | Sidejob penyapu jalan | 1 | 155 | *(sidejob CP)* | `player_characters` | `streamer`, `YSI\y_hooks` |

### 1.3 Modul Faksi & Organisasi (`SERVER/FractionPlayer`)

Total `SERVER/FractionPlayer`: **23 file**, **22.211 baris**, **37 perintah**.

| Sub-Folder | Tujuan | File | Baris | Perintah | Tabel DB | Dependensi |
| :--- | :--- | :-: | :-: | :--- | :--- | :--- |
| `<root>` (`FactionList`, `FactionMenu`, `stuff_goodside`) | Daftar faksi on-duty, menu faksi umum, utilitas faksi legal | 3 | 494 | `acomponent` | `player_characters`, `stuffs` | `a_mysql`, `easyDialog`, `Pawn.CMD` |
| `Bengkel` | Faksi mekanik, perbaikan, modifikasi, brankas komponen | 2 | 5.135 | `modif`, `setbrankasbengkel` | `brankas_bengkel`, `bengkel_brankas`, `inventory`, `player_vehicles`, `stuffs` | `a_mysql`, `streamer`, `easyDialog`, `EVF2` |
| `Police` | SAPD: borgol, tilang/SKCK/SIM/plat/lisensi senjata, callsign, MDC/criminal log, brankas | 3 | 3.682 | `callsign`, `giveplate`, `givesim`, `makegunlic`, `melt`, `pdm`, `setbpolice`, `takegunlic`, `takesim`, `takeskck` | `brankas_police`, `polisi_brankas`, `criminallogs`, `inventory`, `player_characters`, `player_vehicles`, `stuffs` | `a_mysql`, `streamer`, `easyDialog`, `Pawn.CMD`, `sscanf2` |
| `Pedagang` | Faksi restoran/lounge, stok bahan makanan & minuman | 3 | 3.061 | `setblounge` | `brankas_lounges`, `player_characters`, `player_vehicles`, `stuffs` | `a_mysql`, `easyDialog` |
| `families` | Geng/badside (keluarga ilegal), brankas, garasi & pintu markas | 2 | 2.817 | `famcreate`, `famdelete`, `famedit`, `families`, `myfam`, `setfamilies`, `addfamgarkot`, `editfamgarkot`, `gotofamdoor`, `gotofamgarage` | `families`, `families_garage`, `badside_brankas`, `inventory`, `player_characters` | `a_mysql`, `streamer`, `Pawn.CMD`, `easyDialog` |
| `EMS` | Medis/rumah sakit, revive, tandu, SKS/BPJS, brankas obat | 3 | 2.150 | `setbems`, `tandu` | `brankas_ems`, `ems_brankas`, `inventory`, `player_characters`, `player_vehicles`, `stuffs` | `a_mysql`, `streamer`, `easyDialog` |
| `Gojek` | Faksi ojek/transport online, saldo GoPay, order | 3 | 1.898 | `ag`, `cg`, `cgopay`, `eg`, `setbgojek` | `brankas_gojek`, `gojek_brankas`, `inventory`, `player_characters`, `stuffs` | `a_mysql`, `Pawn.CMD`, `easyDialog` |
| `Pemerintah` | Pemerintahan: buat/ubah KTP, lisensi berburu, kas kota, pemilu | 2 | 1.572 | `makektp`, `ubahnamaktp`, `makehuntlic` | `pemerintah_brankas`, `families`, `inventory`, `player_characters`, `stuffs`, `toys` | `a_mysql`, `Pawn.CMD`, `easyDialog` |
| `Trans` | Faksi taksi/transportasi, argo, duty | 2 | 1.402 | `jobduty`, `setargo`, `taxiduty` | `trans_brankas`, `inventory`, `player_characters`, `player_vehicles`, `stuffs` | `a_mysql`, `Pawn.CMD` |

### 1.4 Fitur Lain, Utilitas, UI & Perintah Global

| Folder / Modul | Tujuan | File | Baris | Perintah | Tabel DB | Dependensi |
| :--- | :--- | :-: | :-: | :--- | :--- | :--- |
| `SERVER/PlayerSmartphoneNew` *(aktif)* & `PlayerSmartphone` *(lama)* | Smartphone in-game (WA, Kontak, Telpon, Twitter, Ads/YellowPages, M-Banking, GPS, Spotify, Garasi, Trans, Airdrop, Pengaturan, Mini-game XO/Poker) | 4 | 23.296 | *(klik TD)* | `contacts`, `whatsapp_chats`, `tweets`, `yellowpages`, `player_characters` | `a_mysql`, `YSI\y_hooks`, `easyDialog`, `strlib` |
| `SERVER/utils` | Definisi konstan, enum, variabel global, warna, dan `utils_textdraws.inc` (16.258 baris!) | 7 | 18.174 | — | — | `YSI\y_colours`, `a_mysql` |
| `commands/` | Perintah global pemain, admin, pengurus, manajemen, faksi, hook bagasi/dialog, bot Discord, NoClip, boxing, earthquake | 10 | 10.340 | **247 perintah** (`cmds_admin`: 4.444L, `cmds_player`: 1.898L, `cmds_faction`: 713L, `DISCORD.inc`: 389L, dll.) | `playerucp`, `player_characters`, `player_bans`, `warninglogs`, `inventory`, `vehicle_bagasi`, `player_housestorage`, `player_rusunstorage`, `player_gudang`, `player_vehicles`, `families`, `contacts`, `toys` | `Pawn.CMD`, `sscanf2`, `a_mysql`, `discord-connector`, `discord-cmd`, `YSI\y_hooks` |
| `SERVER/user-interface` | Antarmuka TextDraw: notifikasi, clothes selector, emotes, shortkeys, garage, spawn selector, smoking, names, animations | 17 | 9.006 | `aindex`, `e`, `eilist`, `einter`, `emotemenu`, `eprop`, `epropmenu` (7) | — | `YSI\y_hooks`, `Pawn.CMD` |
| `SERVER/Dynamic` *(Non-properti: Actor, Basement, Button, FactionStuffs, Garbage, Hunting, IconMap, Label, Ladang, Machine, Object, ObjectText, Robbery, SpeedCam, Uranium)* | Sistem dunia dinamis, kriminal (perampokan, ladang kanabis, uranium), speedcam, mesin slot, dekorasi objek/label | 28 *(bagian dari 53)* | 7.203 | `addactor`, `basement`, `addbutton`, `fgarage`, `addtrash`, `hunt`, `addicon`, `addlabel`, `addkanabis`, `addslot`, `createobject`, `createobjecttext`, `addrobbery`, `speedmenu`, `adduranium`, dll. (~45) | `actors`, `underground`, `buttons`, `factiongarage`, `trash`, `hunting`, `iconmaps`, `icons`, `label_fivem`, `ladang`, `slotmachine`, `objects`, `objecttext`, `robbery`, `speedcameras`, `uranium` | `a_mysql`, `streamer`, `Pawn.CMD`, `YSI\y_hooks`, `garageblock` |
| `SERVER/events` | Event admin & TDM | 8 | 2.650 | `event`, `xmas` (2) | — | `YSI\y_hooks`, `easyDialog`, `Pawn.CMD` |
| `SERVER/PlayerCrafting` | Meja crafting item & senjata | 1 | 1.692 | *(interaksi dialog)* | `inventory` | `YSI\y_hooks`, `easyDialog` |
| `SERVER/timers` | Timer global & per-player (`ptask` update kebutuhan/HUD/gaji/jail/anticheat) | 4 | 1.593 | `mytime` (1) | `player_characters`, `player_vehicles`, `player_bans`, `tweets`, `yellowpages`, `warninglogs` | `YSI_Coding\y_timers`, `a_mysql` |
| `SERVER/[AlthafDrone]` | Sistem drone kamera & thermal TD | 4 | 1.148 | `drone` (1) | — | `YSI\y_hooks`, `Pawn.CMD` |
| `SERVER/carsteal` | Pencurian kendaraan | 1 | 949 | `carsteal`, `csinfo` (2) | `player_vehicles` | `YSI\y_hooks`, `streamer`, `Pawn.CMD` |
| `SERVER/reports` | Sistem `/report`, `/ask`, dan `/warn` + `/jail` | 3 | 738 | `report`, `reports`, `ar`, `ask`, `asks`, `ans`, `warn`, `unwarn`, `mywarn`, `jail`, `ajail`, `ojail`, dll. (16) | `player_characters`, `warninglogs` | `a_mysql`, `Pawn.CMD`, `sscanf2` |
| `SERVER/toys` | Aksesoris tubuh & helm/seatbelt | 2 | 637 | `fashion`, `helm`, `sb`, `seatbelt` (4) | `toys` | `a_mysql`, `Pawn.CMD`, `YSI\y_hooks` |
| `SERVER/tags` | Grafiti / spray tag dinding 3D | 4 | 626 | `tag` (1) | `tags` | `a_mysql`, `streamer`, `Pawn.CMD` |
| `SERVER/voice` | Radio frekuensi suara (`radiosystem.inc`) | 1 | 540 | `atakeradio`, `r`, `sv`, `vkeys` (4) | `player_characters` | `Pawn.CMD`, `YSI\y_hooks` *(plugin `sampvoice` utama justru di `filterscripts/testvoice2.pwn`)* |
| `SERVER/weapons` | Pengaturan posisi senjata di tubuh & senjata faksi | 2 | 430 | `weapon` (1) | `weaponsettings`, `weapon_factions` | `a_mysql`, `Pawn.CMD` |
| `SERVER/clothes` | Lemari pakaian (wardrobe) | 1 | 407 | `sc` (1) | `clothes_wardrobe` | `a_mysql`, `Pawn.CMD`, `easyDialog` |
| `SERVER/blacklist` | Blacklist faksi per pemain | 1 | 398 | `blacklist`, `unblacklist` (2) | `blacklist_players` | `a_mysql`, `Pawn.CMD` |
| `SERVER/damages` | Log luka / damage per bagian tubuh | 2 | 339 | `adlog`, `dlog`, `dlogoff` (3) | `damagelogs`, `player_characters` | `a_mysql`, `Pawn.CMD` |
| `SERVER/Gym` | Latihan gym & stamina | 1 | 286 | *(interaksi)* | — | `YSI\y_hooks`, `streamer` |
| `SERVER/streamer` | Pengaturan jarak render objek per pemain | 1 | 239 | `setrender` (1) | — | `streamer`, `Pawn.CMD` |
| `SERVER/toll` | Gerbang tol otomatis + TD | 1 | 185 | *(interaksi)* | — | `YSI\y_hooks`, `streamer` |
| `SERVER/area` | Zona area peta (`map-zones`) | 1 | 149 | — | — | `map-zones`, `streamer` |
| `SERVER/toko-olahraga` | Toko perlengkapan olahraga | 1 | 141 | *(dialog)* | — | `YSI\y_hooks`, `easyDialog` |
| `SERVER/chat` | Mute/unmute chat | 1 | 108 | `mute`, `unmute` (2) | — | `Pawn.CMD` |
| `SERVER/playermarker` | Penanda GPS/map pemain | 3 | 82 | — | — | `YSI\y_hooks` |

---

## 2. Inventaris UI TextDraw & Padanan CEF (Tema 3D Glass Kota Impian)

Seluruh pengganti CEF wajib mengikuti aturan tema proyek ini: **palet Opsi A (Navy-Emas-Perak)**, tipografi lokal **Barlow Condensed + Inter**, **halaman in-game 100% transparan** (`html`/`body` tanpa background gelap), dan **maksimal 2 lapisan `backdrop-filter`** aktif per layar (`0` blur pada HUD, slot inventory, badge, dan baris daftar).

| Kategori | Antarmuka TextDraw Lama (Array & Lokasi) | Jml TD Aktif | Padanan Halaman / Komponen CEF | Status di Repo Ini |
| :--- | :--- | :-: | :--- | :--- |
| **Login & Register** | `Althaf_LoginHopeUI` (24), `Althaf_RegisterTD` (97), `VR_BANNEDTD` (21) (`utils_textdraws.inc`) | 142 | Halaman `ui/src/pages/login/` (panel kaca login/register + state ban, berlatar `bg-splash.jpg`) | **Sudah ada** (M1 lulus) |
| **Character Select & Spawn** | `Althaf_MultiCharTD` (47), `UI_Char` (24), `Althaf_HopeCharSpawn` (30), `HopeSpawn` (25), `SpawnSelect` (23), `Althaf_SpawnInfoChar` (13), `Spawntextdraws` (10) | 172 | Halaman `ui/src/pages/charselect/` (kartu slot karakter + pemilihan titik spawn terakhir/kota/rumah, berlatar `bg-ambient.jpg`) | **Sebagian ada** (M1 charselect; tambah pemilih lokasi spawn) |
| **HUD, Needs, Speedo & Kompas** | `Althaf_HbeNew` (33), `HbeStuffs` (43), `Hope_HbeNew` (15), `GradientSpeedo` (40), `HopeCompass` (11), `FPSDISPLAY` (11), `CircleBar` (3), `Hope_Injured` (55), `StressPurple` (1) | 212 | Halaman `ui/src/pages/hud/` (`0` `backdrop-filter`, transparan penuh): bar HP/Armour/Hunger/Thirst/Stress, speedometer, kompas atas, overlay status knockdown/injured | **Sebagian ada** (M1 HUD + needs; tambah kompas & banner knockdown) |
| **Inventory & Drop** | `Inv_Textdraw` (161) (`inventory_cmds.inc`) + item box (`box_func.inc`, 12) | 173 | Halaman `ui/src/pages/inventory/` (1 panel `.glass-card--strong`, 0 blur di 20+ slot, tab Tas / Bagasi / Brankas / Sekitar + toast item diterima) | **Sebagian ada** (M1 tas; perluas ke Drop & Storage Terpadu) |
| **ATM, Bank & Payday** | `AtmTD` (76), `ALTHAF_PayCheckWithdrawTD` (25), `ALTHAF_PaycheckLoginTD` (11), `ALTHAF_PilihanPayTD` (4) | 116 | Halaman baru `ui/src/pages/bank/` (1 panel kaca ATM/Bank: saldo, setor, tarik, transfer rekening, riwayat transaksi, klaim Payday) | **Baru (M2)** |
| **Notifikasi & Shortkeys** | `notifyTextdraws` (40), `TextDrawsNotification` (19), `infinite_notif` (19), `ui_shortkeysnew` (28), `ui_shortkeys` (4), `oxtarget` (8), `Althf_SegelTD` (8), `ATRP_Warning` (10) | 136 | Komponen terintegrasi dalam `hud/` (stack toast notifikasi kanan-atas, prompt interaksi `[E]/[H]` pengganti `ox_target`, panel shortcut tombol toggleable — 0 `backdrop-filter`) | **Baru (M2)** |
| **Showroom, Garasi & Asuransi** | `ATRP_ShowroomTD` (15), `Garage_TD` (30), `Textdraw_Asuransi` (11), `Althaf_TollTD` (26) | 82 | Halaman baru `ui/src/pages/vehicles/` (mode Showroom katalog 3D-camera, daftar Garasi, dan klaim Asuransi) | **Baru (M3)** |
| **Warung / Toko / Pasar** | `WarungBiasaTD` (51), `ElektronikTD` (23), `MenuUI_Textdraw` + Box/Model/Name/Price (49), `ConfirmBuyTD` (8), `Althaf_ConfirmTD` (16) | 147 | Halaman baru `ui/src/pages/shop/` (katalog toko/warung reusable + dialog konfirmasi beli; 0 blur pada kartu item) | **Baru (M2/M4)** |
| **Radial Menu & Emote** | `Radial_New` (57), `RadialTD` (55), `ui_emotesnew` (`emoteList`/`EpropList1-3`/`EmoteMenu`: 158), `EmotesTD`/`EmotesPTD` (35) | 305 | Halaman baru `ui/src/pages/radial/` (menu radial cepat kendaraan/aksi/emote, tanpa blur berat) | **Baru (M5+)** |
| **Clothes & Toys Selector** | `cloth_Txd` (125), `ClothesSelect` (84), `ClothesPlayerSelect` (20), `P_TOYS` (28) | 257 | Halaman baru `ui/src/pages/wardrobe/` (panel samping kiri/kanan agar karakter 3D di tengah tetap jelas, slider posisi aksesoris) | **Baru (M7)** |
| **Identitas, Gov & Faksi** | `Althaf_GovTD` (95), `FlistDuty` (72), `KTAtextdraws` (41), `ktpTextdraws` (26), `Althf_Bpjs` (18), `ALTHAF_AksesGovTD` (12), `ATRP_DutyTD` (1) | 265 | Halaman baru `ui/src/pages/documents/` (kartu KTP/SIM/BPJS/KTA gaya 3D Glass) + modal `faction/` (daftar duty & brankas) | **Baru (M6)** |
| **Smartphone In-Game** | `PlayerSmartphoneNew` (`HandphoneWhatsapp`, `MenuApk`, `Kontak`, `GameXo`, `MenuVehicle`, `Twitter`, `Ads`, `Telpon`, `Gps`, `Mbanking`, `Spotify`, `Setting`, `Airdrop`, `Trans`, `LockScreen`, `Kalkulator`, `Poker`: **943+ TD** aktif; plus `PlayerSmartphone` lama 655 TD) | 1.598 | Halaman baru `ui/src/pages/phone/` (1 frame ponsel kaca kanan-bawah, SPA tab ringan untuk Kontak, Chat, M-Banking, GPS, Iklan, Garasi) — jauh lebih ringan dari 943 TextDraw! | **Baru (M7)** |
| **Aktivitas, Radio, Drone, Gacha, Race, Robbery** | `ATRP_RadioTD` (13), `Althaf_DroneTD` (56), `Althf_GachaTD` (65), `RobberyBankTD` (37), `PreparingHocksTD` (14), `Race_Tablet` + `Leaderboard` (43), `FishingTD` (12), `Gmixer`/`Pmixer` (30), `eventTextdraws` (29), `Althaf_UpdateTD` (56), `UI_Stats` (12), `SpectatorInfoTD` (8) | 375 | Komponen mini-overlay / modal ringan sesuai domain saat fitur terkait diporting (radio HUD pill, progress/minigame bar, panel stats & changelog) | **Bertahap (M5–M7)** |

---

## 3. Struktur Database Lama (`database/hope3.0.sql`) & Skema Target `003+`

> **Catatan Kepatuhan Data:** Audit membaca **struktur DDL saja** (`CREATE TABLE` & `ALTER TABLE`). Terdeteksi bahwa **`hope3.0.sql` memuat pernyataan `INSERT` (termasuk data akun dan karakter pemain) pada 46 dari 92 tabel** (`playerucp`, `player_characters`, `contacts`, `tweets`, `yellowpages`, `playerlogs`, `families`, `atms`, `warung`, `clothes_wardrobe`, `vehicle_object`, dll.). Tidak ada satu pun baris data yang dibaca, dikutip, atau dimasukkan ke dokumen ini. File dump tersebut **dilarang** disalin ke repositori ini.

### 3.1 Ringkasan Struktur Lama (92 Tabel)

- **Jumlah Tabel:** **92 tabel** (vs **6 tabel** pada proyek saat ini).
- **Foreign Key:** **0** (`CONSTRAINT ... FOREIGN KEY` tidak ditemukan di satu pun tabel — integritas relasi hanya dijaga manual di kode Pawn).
- **Storage Engine Campuran:** 76 tabel `InnoDB` dan **16 tabel `MyISAM`** (termasuk tabel kritis `player_vehicles`, `atms`, `doors`, `player_bans`, `robbery`, `toys`, `trash`, `voucher`, `weaponsettings`, `workshop`, `ladang`, `hunting`, `lumbung`, `loglogin`, `logpay`) yang tidak mendukung transaksi ACID dan rentan korupsi saat crash.
- **Charset Campuran:** Mayoritas `latin1` / `latin1_swedish_ci` (81 tabel) dan sebagian `utf8mb4_general_ci` (11 tabel).
- **Anti-Pattern Utama:**
  - **Mega-tabel:** `player_characters` (**194 kolom** — mencampur profil, dompet, 26 kolom `Gun1..13`/`Ammo1..13`, 6 kolom damage tubuh, 20+ kolom lisensi/SKS/SKCK/BPJS, 6 kolom duty faksi, 5 kolom delay job, hingga `Char_TwitterPassword`), `player_vehicles` (**69 kolom** — termasuk `PVeh_Mod0..16`, `PVeh_Weapon1..3`), `toys` (**50 kolom**), `clothes_wardrobe` (**47 kolom**), `house` (**46 kolom**), `families` (**41 kolom**).
  - **Duplikasi tabel brankas & storage (16 tabel terpisah untuk pola identik):** `vehicle_bagasi`, `player_housestorage`, `player_rusunstorage`, `player_gudang`, `badside_brankas`, `bengkel_brankas`, `ems_brankas`, `gojek_brankas`, `pemerintah_brankas`, `polisi_brankas`, `trans_brankas`, plus tabel counter hardcoded `brankas_bengkel`, `brankas_ems`, `brankas_gojek`, `brankas_lounges`, `brankas_police`.
  - **Duplikasi tabel log (12+ tabel terpisah):** `adminlogs`, `playerlogs`, `factionlogs`, `familieslogs`, `transferlogs`, `warninglogs`, `criminallogs`, `damagelogs`, `discordlog`, `emergencylog`, `tweetlogs`, `loglogin` (memuat kolom `password`!), `logpay`.

**Pengelompokan 92 Tabel `hope3.0.sql`:**
- **Akun, Karakter & Moderasi (7):** `playerucp` (8 col), `player_characters` (194 col), `player_bans` (9 col, MyISAM), `blacklist_players` (21 col), `reports` (5 col), `warninglogs` (5 col), `loglogin` (5 col, MyISAM, tidak direferensikan kode).
- **Ekonomi, Bank & Transaksi (6):** `atms` (9 col, MyISAM), `invoices` (6 col), `voucher` (4 col, MyISAM), `transferlogs` (5 col), `logpay` (6 col, MyISAM), `stuffs` (16 col — brankas kas global faksi & stok showroom/komponen).
- **Inventory & Storage (6):** `inventory` (5 col), `dropped` (10 col), `vehicle_bagasi` (5 col), `player_housestorage` (5 col), `player_rusunstorage` (5 col), `player_gudang` (5 col).
- **Kendaraan & Garasi (9):** `player_vehicles` (69 col, MyISAM), `player_factionvehicle` (19 col), `vehicle_object` (16 col), `public_garage` (11 col), `private_garage` (11 col), `house_garkot` (11 col), `factiongarage` (12 col), `families_garage` (13 col), `bike_rentals` (12 col).
- **Properti & Bisnis (9):** `house` (46 col), `dynamic_rusun` (16 col), `gudang` (8 col), `business` (22 col), `warung` (9 col), `workshop` (12 col, MyISAM), `pasar` (7 col), `doors` (25 col, MyISAM), `gate` (19 col).
- **Faksi, Hukum & Families (17):** `families` (41 col), `badside_brankas`, `bengkel_brankas`, `ems_brankas`, `pemerintah_brankas`, `polisi_brankas`, `trans_brankas`, `brankas_bengkel`, `brankas_ems`, `brankas_gojek`, `brankas_lounges`, `brankas_police`, `arrestrecord`, `charges`, `warrants`, `bulletin`, `crimebroadcast`, `capres`.
- **Job & Aktivitas Dunia (12):** `lumbung`, `weeds`, `ladang`, `hunting`, `uranium`, `robbery`, `trash`, `slotmachine`, `speedcameras`, `race_list`, `race_cps`, `socket`.
- **Sosial, Smartphone & Kosmetik (11):** `contacts`, `whatsapp_chats`, `tweets`, `tweetlogs`, `yellowpages`, `clothes_wardrobe`, `toys`, `weaponsettings`, `weapon_factions`, `tags`, `damagelogs`.
- **Objek/Map Dinamis & Log Lain (15):** `actors`, `buttons`, `iconmaps`, `icons`, `label_fivem`, `objects`, `objecttext`, `adminlogs`, `playerlogs`, `factionlogs`, `familieslogs`, `discordlog`, `emergencylog` *(+ 2 tabel lain dari kelompok di atas — total tepat 92)*.

### 3.2 Perbandingan dengan Skema Proyek Saat Ini (6 Tabel)

| Tabel Proyek Ini (`001` + `002`) | Engine / Charset | Padanan di `hope3.0.sql` | Keunggulan Skema Baru |
| :--- | :--- | :--- | :--- |
| `users` | `InnoDB` / `utf8mb4_unicode_ci` | `playerucp` | `password_hash VARCHAR(72)` untuk `bcrypt` (bukan SHA-256), `role`, `max_chars`, `discord_id`, `UNIQUE(username)`. |
| `characters` | `InnoDB` / `utf8mb4_unicode_ci` | `player_characters` (194 col) | Ramping (29 kolom inti), FK `user_id -> users(id) ON DELETE CASCADE`, sudah siap kolom `bank`, `bank_account`, `phone_number`, `faction_id`, `faction_rank`, `job_id`, `jail_until`. |
| `items` | `InnoDB` / `utf8mb4_unicode_ci` | Hardcoded di Pawn (`inventory_functions.inc`) | Katalog terpusat & ternormalisasi (`code`, `max_stack`, efek HP/armour/hunger/thirst/stress). |
| `character_inventory` | `InnoDB` / `utf8mb4_unicode_ci` | `inventory` | Kunci primer `(character_id, slot)`, FK ke `characters` & `items` (`ON DELETE RESTRICT`). |
| `bans` | `InnoDB` / `utf8mb4_unicode_ci` | `player_bans` (MyISAM) | `InnoDB`, FK `user_id` & `admin_user_id`, indeks `(user_id, active)`, `(username, active)`, `(ip, active)`. |
| `audit_logs` | `InnoDB` / `utf8mb4_unicode_ci` | 12+ tabel `*logs` terpisah | Satu tabel audit terpadu dengan `category`, `action`, `actor_*`, `target_*`, indeks `(category, created_at)` — tanpa menyimpan password. |

### 3.3 Usulan Skema Target Bertahap (Migrasi `003+` — Rancangan Saja, Belum Ditulis)

**Standar Wajib Semua Migrasi `003+`:**
- Penamaan `snake_case` jamak, PK `INT UNSIGNED AUTO_INCREMENT` (log/transaksi `BIGINT UNSIGNED`), `ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci`.
- Semua relasi memakai `FOREIGN KEY` eksplisit (`ON DELETE CASCADE` untuk milik karakter/entitas, `ON DELETE RESTRICT` untuk katalog item, `ON DELETE SET NULL` untuk referensi opsional).
- **Eksekusi & Hak Akses `sampuser`:** Seluruh file `server/sql/003_*.sql` dst. **dijalankan manual oleh pemilik sebagai `root`**. Akun runtime **`sampuser`** tetap cukup dengan hak minimal yang sudah terverifikasi (`SELECT, INSERT, UPDATE, DELETE, CREATE TEMPORARY TABLES, LOCK TABLES` pada `samp_cef_rp.*`) — **tidak perlu menambah hak DDL (`CREATE`/`ALTER`/`DROP`) ke `sampuser`**.

| Migrasi | Domain / Modul | Tabel Baru / Perubahan Utama | Indeks & Foreign Key Utama |
| :--- | :--- | :--- | :--- |
| **`003_m2_economy_storage.sql`** | Ekonomi (ATM/Bank/Payday), Drop Item & Storage Terpadu | `atms`, `bank_transactions`, `dropped_items`, `storages`, `storage_items`; tambah kolom `weight_gram` & `category` di `items`, serta `payday_accrued` di `characters` | `UNIQUE(characters.bank_account)`; FK `bank_transactions.(from_char_id, to_char_id) -> characters(id)`; FK `dropped_items.item_id -> items(id)`; `storages(owner_type, owner_id)` + `UNIQUE(owner_type, owner_id)`; FK `storage_items.(storage_id, item_id)` |
| **`004_m3_vehicles.sql`** | Kendaraan, SPBU, Garasi, Showroom & Modifikasi | `vehicles` (ramping ~26 kolom, bukan 69; terhubung ke `storages` untuk bagasi), `vehicle_mods` (normalisasi 17 mod + objek tempel), `garages`, `fuel_stations` | FK `vehicles.owner_char_id -> characters(id) ON DELETE CASCADE`, `UNIQUE(vehicles.plate)`, `KEY(owner_char_id, garage_id)`; FK `vehicle_mods.vehicle_id -> vehicles(id) ON DELETE CASCADE` |
| **`005_m4_properties.sql`** | Rumah, Rusun, Gudang, Warung/Bisnis & Pintu Dinamis | `properties` (menyatukan `house`, `dynamic_rusun`, `gudang`, `warung`, `business` lewat `property_type` + `storage_id`), `property_doors`, `property_keys` (akses teman/penyewa) | FK `properties.owner_char_id -> characters(id) ON DELETE SET NULL`, `KEY(property_type, owner_char_id)`; FK `property_keys.(property_id, char_id)` |
| **`006_m5_jobs.sql`** | Pekerjaan Awal, Cooldown & Stok Dunia | `character_job_cooldowns` (menggantikan kolom `Char_Delay*` yang melebar di `characters`), `world_resource_nodes` (lumbung/tambang/ladang/pasar) | `PRIMARY KEY (character_id, job_code)`, FK `character_id -> characters(id) ON DELETE CASCADE` |
| **`007_m6_factions.sql`** | Faksi Legal, Families, Dokumen & Catatan Kriminal | `factions` (menggantikan 12+ tabel brankas hardcoded lewat `vault_money` + `storage_id`), `faction_ranks`, `character_licenses` (KTP/SIM/SKCK/BPJS/SKS/Senjata — menormalisasi ~30 kolom `characters`), `criminal_records`, `invoices` | FK `faction_ranks.faction_id -> factions(id)`; `UNIQUE(character_licenses.character_id, license_type)`; FK `criminal_records.(char_id, officer_char_id)`; FK `invoices.(sender_char_id, target_char_id)` |
| **`008_m7_social_cosmetics.sql`** | Smartphone CEF, Wardrobe/Toys & Pengaturan HUD | `phone_contacts`, `phone_messages`, `phone_posts` (Twitter/Iklan terpadu), `character_outfits`, `character_attachments`, `character_ui_prefs` (persistensi `hud:saveSettings`) | `UNIQUE(characters.phone_number)`; FK semua tabel ke `characters(id) ON DELETE CASCADE`; `KEY(phone_messages.thread_key, created_at)` |

*(Hasil konsolidasi: 92 tabel lama yang terfragmentasi dan tanpa FK dipadatkan menjadi **~28 tabel ternormalisasi** yang bersih, transaksional `InnoDB`, `utf8mb4`, dan 100% ber-FK.)*

---

## 4. Audit Kompatibilitas (`open.mp v1.6.7.3218` + `omp-cef v1.4.1`)

Bukti diambil langsung dari `#include` aktif di `Main.pwn`, daftar `plugins` di `server.cfg`, header di `pawno/include/`, dan pemakaian nyata di seluruh `gamemodes/`.

| Dependensi | Dipakai di Kode Lama? (Bukti) | Status untuk `open.mp` + `omp-cef` | Alasan & Rencana Penanganan |
| :--- | :--- | :--- | :--- |
| **`a_mysql` (MySQL R41-4)** | **Ya** (`1.437` `cache_get_value_name*`, `653` `mysql_tquery`, `203` `mysql_query`; `a_mysql.inc` sudah R41-4, plus 17 wrapper R39 di `utils_defines.inc:181-199`) | **Kompatibel** (sudah terpasang `mysql.dll R41-4`) | API R41-4 identik dengan proyek ini. Saat porting, hilangkan wrapper R39 dan ganti semua `mysql_query` sinkron menjadi `mysql_tquery` asinkron. |
| **`Pawn.CMD`** | **Ya** (`570` `CMD:`/`alias:` di 100 file) | **Kompatibel** (sudah terpasang `pawncmd.dll 3.4.0-omp`) | Langsung kompatibel dengan komponen native `Pawn.CMD` proyek ini. |
| **`zcmd` / `izcmd`** | **Tidak** (0 `#include` aktif; hanya file sisa di `pawno/include/`) | **Tidak diperlukan** | Tetap pakai `Pawn.CMD`. |
| **`streamer`** | **Ya** (`824` panggilan `CreateDynamic*` di 89 file) | **Kompatibel** (sudah terpasang `streamer.dll v2.9.6`) | Langsung dipakai untuk objek, pickup, checkpoint, 3D text label, area, dan aktor dinamis. |
| **`sscanf2`** | **Ya** (`485` panggilan di 82 file) | **Kompatibel** (sudah terpasang `sscanf.dll v2.13.8`) | Langsung dipakai untuk parsing parameter perintah. |
| **`samp_bcrypt`** | **Tidak dipakai di gamemode lama** (0 panggilan; hanya file sisa di `plugins/` & `pawno/include/`) | **Kompatibel & Wajib Dipakai** (sudah terpasang `samp_bcrypt.dll 0.4.1`) | Sudah terverifikasi in-game di M1; menggantikan `SHA256_PassHash` lama. |
| **`crashdetect`** | **Ya** (`Main.pwn:52`, `server.cfg`) | **Kompatibel** (sudah terpasang `crashdetect.dll v4.22`) | Tetap dipertahankan untuk deteksi runtime error. |
| **`YSI` (`y_hooks`, `y_timers`, `y_colours`, `y_ini`)** | **Ya** (`464` `hook` di 151 file, `71` `task`/`ptask` di 44 file; `y_ini` **0 panggilan**) | **Perlu Diganti (Disarankan)** | `YSI5` bisa berjalan di open.mp dengan syarat versi terbaru, tetapi ukuran & kompleksitas makro `YSI` besar (64+ MB `Main.amx` di server lama!). Proyek kita sudah memakai pemanggilan eksplisit di `main.pwn` + timer terpusat (`OnHudTick`, `OnNeedsTick`, `OnAutoSaveTick`) yang jauh lebih ringan, mudah di-debug, dan cepat dikompilasi. |
| **`SIF`** | **Tidak** (0 panggilan & 0 `#include` di `gamemodes/`; hanya folder sisa di `pawno/include/SIF/`) | **Jangan Disertakan** | Tidak dipakai sama sekali dan berlisensi **GPLv3** (copyleft). |
| **`colandreas`** | **Tidak** (0 panggilan & 0 `#include` di `gamemodes/`) | **Jangan Disertakan** | Tidak dipakai oleh gamemode lama. |
| **`Pawn.RakNet`** | **Sangat minim** (2 baris di 1 file; tidak ada di `server.cfg` `plugins` aktif) | **Belum Terverifikasi / Hindari** | Tidak dibutuhkan untuk modul inti M2–M6; jika suatu saat diperlukan, harus memakai rilis khusus open.mp. |
| **`sampvoice`** | **Ya di filterscript** (`server.cfg` `plugins` + `filterscripts/testvoice2.pwn`; 0 panggilan `Sv*` langsung di `gamemodes/SERVER/voice/radiosystem.inc`) | **Belum Terverifikasi** | Plugin `sampvoice` biner lama menarget SA-MP 0.3.7/RakNet klasik dan memerlukan plugin klien terpisah; kompatibilitasnya dengan `open.mp v1.6.7.3218` + `omp-cef v1.4.1` + `0.3.DL-R1` **belum terverifikasi**. Tunda ke fase tersendiri setelah uji terpisah. |
| **`nex-ac` (v1.9.57)** | **Ya** (`Main.pwn:65-66`, `systems_anticheatv2.inc`, `cmds_player.inc` 72 referensi) | **Perlu Diganti / Belum Terverifikasi** | Versi `1.9.57` menarget SA-MP `0.3.7` (terlihat di header `VER_VERSION "0.3.7"`), meng-hook puluhan callback/native yang sering bentrok dengan `open.mp` serta memicu false-positive pada sistem spawn/knockdown/CEF. |
| **`discord-connector` (v0.3.5) & `discord-cmd` (v1.0.2)** | **Ya** (`111` `DCC_` di 4 file, `commands/DISCORD.inc`; namun tidak termuat di `server.cfg` utama, hanya di `plugins/server.cfg`) | **Belum Terverifikasi / Perlu Diganti** | `discord-connector v0.3.5` sudah sangat usang terhadap Discord Gateway/Intents modern dan belum terverifikasi di `open.mp`. Bila integrasi bot Discord diperlukan nanti, lebih aman memakai layanan bot terpisah (Node/Python) atau versi terbaru yang mendukung open.mp. |
| **`easyDialog`** | **Ya** (`258` `Dialog:` di 49 file) | **Perlu Diganti** | Memakai trik `#emit LCTRL 5` yang rapuh pada compiler Pawn 3.10.11 / `open.mp`. Mayoritas dialog pemain diganti UI **CEF**; dialog admin sederhana cukup memakai `ShowPlayerDialog` bawaan `open.mp` dengan ID enum terpusat. |
| **`textdraw-streamer`, `progress2`, `selection`, `screen-colour-fader`, `td-string-width`** | `textdraw-streamer` di-include tapi 0 panggilan aktif; `progress2`/`selection` 0 panggilan aktif; `screen-colour-fader` 2 panggilan | **Diganti oleh `omp-cef v1.4.1`** | Seluruh UI, progress bar, model preview, dan transisi layar ditangani oleh CEF HTML/CSS. |
| **`3DTryg` & `EVF2`** | **Minim** (`14` panggilan di 5 file — cek kecepatan/posisi di depan kendaraan) | **Perlu Diganti** | Berukuran sangat besar (~408 KB gabungan) dan berstatus *All rights reserved* (tanpa izin distribusi). Fungsi kecil seperti titik di depan kendaraan atau kecepatan cukup ditulis sendiri dalam ~20 baris Pawn memakai native `open.mp` (`GetVehicleVelocity`, `GetVehicleZAngle`). |
| **`gvar`, `pawn-memory`, `profiler`, `matheval`, `cb.inc`, `garageblock`, `samp-compat`** | `gvar` (3 hit), `garageblock` (400 hit referensi nama/area), `matheval` (1 hit), `pawn-memory`/`cb.inc` (0 hit aktif); `samp-compat` hanya shim SA-MP 0.3.7 | **Perlu Diganti / Tidak Diperlukan** | `samp-compat` tidak relevan di `open.mp`; `garageblock` dapat diganti area `streamer` biasa; `gvar`/`pawn-memory` tidak diperlukan pada arsitektur array/enum terstruktur. |

---

## 5. Audit Keamanan & Kualitas Kode Lama (Laporan Saja — Tidak Diperbaiki)

### 5.1 Hashing Kata Sandi & Autentikasi
- **Algoritma Lama:** `SHA256_PassHash(inputtext, salt, hash, 65)` (`SERVER/systems/systems_dialogs.inc:85, 116`, `commands/cmds_hooks.inc:810`). SHA-256 tunggal sangat cepat dihitung di GPU (bukan KDF tahan brute-force seperti bcrypt/Argon2).
- **Salt Lemah:** Salt 16 karakter dibuat dengan PRNG non-kriptografis `random(94) + 33` (`systems_dialogs.inc:84`).
- **Bug Cek Panjang Password:** `SERVER/systems/systems_functions.inc:318, 324` menulis `if(AccountData[playerid][pPassword] < 1)` dan `else if(AccountData[playerid][pPassword] > 10)` — membandingkan nilai ASCII karakter pertama array (bukan `strlen(...)`).
- **Perbandingan Hash Rentan:** `systems_dialogs.inc:120` memakai `strcmp(hashed_pass, AccountData[playerid][pPassword]) == 0` (non-constant-time dan di Pawn `strcmp("", "") == 0` jika keduanya kosong).
- **Password Plaintext di Fitur Lain:** `Char_TwitterPassword` disimpan apa adanya ke database (`systems_native.inc:405`), dan tabel `loglogin` di skema lama bahkan memiliki kolom `password VARCHAR(40)` (untungnya tidak ditemukan `INSERT` aktif ke `loglogin` di gamemode).
- **Strategi Hash Ulang Saat Login Pertama:** Karena keputusan pemilik adalah **database bersih (tidak migrasi data pemain lama)**, seluruh akun baru langsung menggunakan **`samp_bcrypt` (cost 12)** yang sudah aktif dan terverifikasi in-game di `server/src/auth/auth_system.inc`. *(Catatan arsitektur bila suatu saat migrasi akun lama diaktifkan: deteksi prefix hash — bukan `$2a$`/`$2b$`/`$2y$` berarti hash SHA-256 lama -> verifikasi `SHA256_PassHash` sekali saat login pertama -> jika cocok, segera `bcrypt_hash` dengan cost 12, timpa `users.password_hash`, dan hapus salt lama.)*

### 5.2 Risiko SQL Injection (`169` Titik Temuan)
1. **15 query memakai `format()` standar dengan `%s` tanpa escape:**
   - `SERVER/Dynamic/Dynamic_Business/business_funcs.inc:57` (`UPDATE bisnis SET owner='%s', name='%s'...`)
   - `SERVER/Dynamic/Dynamic_House/dyn_house.inc:122` (`UPDATE house SET HS_Owner='%s'...`)
   - `SERVER/Dynamic/Dynamic_Gudang/gudang_functions.inc:84` (`UPDATE gudang SET GudangName='%s'...`)
   - `SERVER/Dynamic/Dynamic_Rusun/Function.inc:74` (`UPDATE rusuns SET OwnerName='%s', RusunName='%s'...`)
   - `SERVER/Dynamic/Dynamic_GarasiKota/Function.inc:85`, `Dynamic_GarasiPribadi/Function.inc:84`, `Dynamic_Warung/warung_functions.inc:187`, `Dynamic_Workshop/workshop_funcs.inc:29`, `Dynamic_ObjectText/objecttext.inc:62`.
2. **154 query memakai `mysql_format()` tetapi menggunakan `%s` alih-alih `%e`:**
   - Contoh nyata dari input perintah/dialog: `commands/cmds_admin.inc:178, 495, 558, 2291, 2307, 2406, 2487, 2649` (`params`, `number`, `reason`, `PlayerIP` tidak di-escape), `commands/cmds_hooks.inc:201, 206, 211` (`vehicle_bagasi` nama item), `SERVER/systems/systems_native.inc:405` (`Char_TwitterPassword`).
3. **`mysql_tquery(..., sprintf(...))` tanpa escape** di `SERVER/inventory/inventory_functions.inc:174, 240, 264, 630, 632, 2625, 2629`.

### 5.3 Validasi Input pada Dialog & Command
- **[KRITIS — Eksploitasi Uang Tak Terbatas] Hilangnya `return 1;` di `SERVER/systems/systems_bank.inc`:**
  - `Dialog:Bank_Deposit` (`L92-L98`): jika `amount < 1 || amount > pMoney`, hanya memanggil `Info(...)` **tanpa `return 1;`**, lalu tetap mengeksekusi `pMoney -= amount; pBankMoney += amount;`.
  - `Dialog:Bank_Withdraw` (`L112-L118`): **bug identik tanpa `return 1;`** — pemain bersaldo $0 dapat menarik nominal berapapun ke tunai.
  - `Dialog:Bank_Transfer` (`L73-L79`): **tanpa `return 1;`** — tetap mengirim query `Char_BankRek = 0` saat input tidak valid.
- **Integer Overflow 32-bit `strval()`:** `SERVER/Dynamic/Dynamic_Atm/ui_atm.inc:427, 460, 489` dan banyak dialog lain memakai `strval(inputtext)` tanpa membatasi panjang digit (`strlen <= 9`) atau batas nominal maksimum transaksi (input > `2.147.483.647` wrap di sel 32-bit Pawn).
- **Format-String Hazard:** `SERVER/inventory/inventory_drop.inc:468-469` memanggil `format(DroppedItems[i][droppedItem], 32, item)` dengan variabel string sebagai parameter format.
- **Kapasitas Bagasi Tidak Dicek Akumulatif:** `commands/cmds_hooks.inc:188` hanya memeriksa `pVehCapacity >= 30` tanpa memeriksa `pVehCapacity + (item_weight * quantity) > 30`.

### 5.4 Race Condition, Duplikasi Uang/Item & Kualitas Query
- **203 `mysql_query()` sinkron (blocking):** Menahan seluruh tick server saat query berlangsung (mis. `commands/cmds_hooks.inc:56, 112, 202, 244`, `commands/cmds_admin.inc:179, 621, 2806`). Pada `commands/cmds_hooks.inc:243` (`DIALOG_BAGASI_WITHDRAW`), `mysql_query` dipanggil **tanpa `cache_delete()`** sehingga membocorkan memori cache MySQL.
- **Duplikasi / Desinkronisasi Item:** `commands/cmds_hooks.inc:195-216` mengurangi item tas secara asinkron (`Inventory_Remove` -> `mysql_tquery`) lalu mengubah bagasi melalui campuran query sinkron + asinkron tanpa transaksi; disconnect/crash di tengah operasi dapat menggandakan atau menghilangkan item.
- **Urutan Cek `PickupItem` Terbalik:** `SERVER/inventory/inventory_drop.inc:415-425` menampilkan notifikasi `"Received %dx"` **sebelum** memeriksa `if (id == -1)` (inventory penuh).
- **Race Kondisi Transfer ATM:** `ui_atm.inc:403-404, 504-515` memeriksa koneksi penerima saat pencarian rekening, bukan secara atomik saat tombol konfirmasi ditekan, dan memakai `MyISAM` pada beberapa tabel terkait aset.

### 5.5 Anti-Cheat
- Gamemode lama menggabungkan **3 lapis anti-cheat sekaligus**: `nex-ac v1.9.57` (target 0.3.7), `SERVER/systems/systems_anticheatv2.inc` (counter deteksi airbreak/teleport/health/armour), `timer_ptask_anticheat.inc`, serta biner tanpa sumber `filterscripts/AC_Black_Diamond.amx`.
- **Risiko:** `AC_Black_Diamond.amx` adalah biner hitam tanpa kode sumber (**dilarang disalin**), sedangkan `nex-ac` lama rentan false-positive pada `open.mp` + CEF. Rekomendasi porting: bangun **validasi server-authoritative** sejak awal di setiap modul (uang, item, posisi, cooldown, jarak interaksi, senjata) dan tambahkan deteksi anti-cheat ringan berbasis native `open.mp` bila diperlukan.

---

## 6. Temuan Rahasia (Hanya Lokasi & Jenis — Tanpa Nilai)

Pemindaian dilakukan di seluruh file teks/konfigurasi dalam `C:\Users\Pongo\Downloads\GM-HOPE-3.0`. **Tidak ada nilai rahasia yang ditampilkan atau disimpan.**

| Lokasi (`file:baris`) | Jenis Temuan | Tingkat Risiko |
| :--- | :--- | :-: |
| `plugins/server.cfg:23` | Token Bot Discord (`discord_bot_token`) | **Kritis** |
| `plugins/server.cfg:8` | Kata sandi RCON (`rcon_password`) | **Tinggi** |
| `server.cfg:8` | Kata sandi RCON (`rcon_password`) | **Tinggi** |
| `gamemodes/password.txt:1` | File teks berisi kata sandi plaintext (`19 B`, 1 baris) | **Tinggi** |
| `gamemodes/SERVER/utils/utils_defines.inc:8-11` | Makro kredensial MySQL lokal/utama (`host`, `user`, `pass`, `db`) | **Tinggi** |
| `gamemodes/SERVER/utils/utils_defines.inc:15-18` | Makro kredensial MySQL cadangan/produksi (`host`, `user`, `pass`, `db`) | **Tinggi** |
| `gamemodes/Main.pwn:1451` | Pemanggilan koneksi `mysql_connect(...)` | **Sedang** |
| `gamemodes/commands/DISCORD.inc` (12 baris) | Snowflake ID channel/guild Discord hardcoded | **Rendah** |
| `database/hope3.0.sql` | Dump SQL mengandung pernyataan `INSERT` akun & data karakter pemain (46 tabel) | **Kritis (Privasi)** |
| `plugins/mysql.log`, `pawno/include/discord-connector.log`, `control.log`, `crashinfo.txt`, `samp.ban` | Artefak log runtime & ban yang dapat memuat IP/query/error historis | **Sedang** |

**Rekomendasi Rotasi & Kebersihan:**
1. **Segera cabut & regenerasi Token Bot Discord** yang tercatat di `plugins/server.cfg:23` melalui Discord Developer Portal (anggap sudah terekspos jika folder pernah dibagikan).
2. **Rotasi kata sandi RCON dan kata sandi database MySQL** yang tercantum di `server.cfg`, `plugins/server.cfg`, `gamemodes/password.txt`, dan `utils_defines.inc` bila masih dipakai di server/hosting mana pun.
3. **Jangan pernah menggunakan ulang** kredensial lama di proyek baru (`d:\SERVER_SAMP_CEF` sudah menggunakan sandi acak 32 karakter terpisah untuk `sampuser` di `server/scriptfiles/db.ini` yang ter-ignore Git).
4. Pastikan folder lama tidak pernah di-push ke repositori publik tanpa pembersihan riwayat (`.git` dan seluruh file sensitif).

---

## 7. Daftar Lisensi Pihak Ketiga (`pawno/include/`)

*(Hanya mencakup pustaka pihak ketiga di `pawno/include/`; kode gamemode milik tim pemilik proyek tidak diaudit lisensinya. Seluruh pustaka yang memang dibutuhkan di repositori ini harus diunduh dari sumber resmi terverifikasi dan dicatat di `vendor/README.md`, **bukan** disalin dari `GM-HOPE-3.0/pawno/include/`.)*

| Pustaka di `pawno/include/` | Lisensi Terdeteksi di Header | Dipakai Aktif di GM? | Boleh Disertakan di Proyek Baru? |
| :--- | :--- | :-: | :--- |
| `Pawn.CMD.inc` (katursis) | **MIT** | Ya | **Ya** *(sudah terpasang resmi `3.4.0-omp` di `vendor/README.md`)* |
| `streamer.inc` (Incognito) | **Apache-2.0** | Ya | **Ya** *(sudah terpasang resmi `v2.9.6`)* |
| `sscanf2.inc` (Y_Less / maddinat0r) | **MPL-1.1** | Ya | **Ya** *(sudah terpasang resmi `v2.13.8`)* |
| `a_mysql.inc` (BlueG / maddinat0r R41-4) | **MPL-1.1** *(upstream; tidak ditulis di header lokal)* | Ya | **Ya** *(sudah terpasang resmi `R41-4`)* |
| `crashdetect.inc` & `profiler.inc` (Zeex) | **BSD-2-Clause** *(teks izin redistribusi Zeex)* | Ya | **Ya** *(`crashdetect v4.22` sudah terpasang resmi)* |
| `gvar.inc` (Incognito) | **Apache-2.0** | Sangat minim (3 hit) | **Boleh, tapi tidak dibutuhkan** |
| `textdraw-streamer.inc` (Burak/Nexor) | **Apache-2.0** | Tidak aktif | **Boleh, tapi tidak dibutuhkan** *(diganti `omp-cef`)* |
| `discord-cmd.inc` (Akshay Mohan) | **MIT** | Ya (opsional) | **Boleh, tapi tidak dibutuhkan saat ini** |
| `YSI` (`YSI_Coding`, `YSI_Server`, `YSI_Storage`) | **MPL-1.1** *(weak copyleft per file)* | Ya | **Boleh secara lisensi, tapi disarankan tidak dipakai** demi kesederhanaan & ukuran `.amx` |
| `Pawn.RakNet.inc` (katursis) | **MIT** | Sangat minim | **Boleh jika butuh versi omp, saat ini tidak dibutuhkan** |
| **`SIF.inc` & `SIF/`** | **GPLv3** *(strong copyleft)* | **Tidak (0 hit)** | **JANGAN disertakan** |
| **`3DTryg.inc` & `EVF2.inc`** (Abyss Morgan) | **All rights reserved** *(hak cipta penuh tanpa lisensi permisif di header)* | Minim (14 hit) | **JANGAN disertakan** (tulis ulang fungsi geometri kecil sendiri) |
| `a_samp.inc` & `a_zones.inc` (SA-MP Team) | **SA-MP License** *(proprietari SA-MP)* | Ya | **Jangan disalin** — proyek ini memakai **`omp-stdlib` (MPL-2.0/Apache-2.0)** resmi |
| `nex-ac.inc`, `easyDialog.inc`, `strlib.inc`, `sampvoice.inc`, `discord-connector.inc`, `progress2.inc`, `selection.inc`, `screen-colour-fader.inc`, `map-zones.inc`, `FiTimestamp.inc`, `matheval.inc`, `cb.inc`, `garageblock.inc`, `memory.inc` | **Tidak tercantum eksplisit / belum terverifikasi di header lokal** | Bervariasi | **Jangan disalin dari folder lama**; verifikasi lisensi upstream dulu jika suatu saat memang diperlukan (mayoritas sudah digantikan oleh `omp-cef` & `open.mp`) |

---

## 8. Matriks Prioritas & Penyelarasan dengan `PLAN.md` (M2–M4+)

Urutan disusun mengikuti prioritas pemilik (**Inti: Ekonomi/Bank -> Kendaraan -> Properti -> Inventory lanjutan -> Job -> Faksi -> Fitur Lain**) dan diselaraskan dengan roadmap `PLAN.md` & `PROJECT_STATUS.md`.

### 8.1 Usulan Penyesuaian terhadap `PLAN.md` / `PROJECT_STATUS.md`
1. **M2 (Ekonomi & Storage)** dipecah menjadi **2 irisan vertikal terpisah** (`M2a`: ATM/Bank + Payday, `M2b`: Inventory Lanjutan + Drop/Pickup + Storage Terpadu + Notifikasi/Shortkeys) agar tiap irisan kecil, cepat diuji in-game, dan bebas bug uang/item.
2. **M3 (Kendaraan)** tetap setelah M2 (dan langsung memanfaatkan `storages`/`storage_items` dari M2b untuk bagasi kendaraan!).
3. **Properti Inti (M4a)** yang sebelumnya ditunda di `PROJECT_STATUS.md` (M5) **diusulkan naik menjadi M4a (sebelum Job) atau paralel tepat setelah M3**, sesuai prioritas pemilik (*"Inti dulu: ekonomi/bank, kendaraan, properti, inventory -> Job -> Faksi -> Fitur lain"*).
4. **Job Awal (M4b/M5)** fokus pada **3–4 job bernilai tinggi & mekanik berbeda** (Disnaker + Bus/Delivery + Miner/Lumberjack + Farmer dasar) lebih dulu, bukan memporting 20 job sekaligus.

### 8.2 Matriks Prioritas & Urutan Irisan Vertikal

| Urutan Irisan | Modul / Fitur | Nilai Pemain | Kompleksitas | Ketergantungan | Cakupan Irisan (Pawn + SQL + CEF + Uji Manual) |
| :-: | :--- | :-: | :-: | :--- | :--- |
| **Irisan 1 (M2a)** | **Ekonomi: ATM, Bank, Transfer & Payday** | Sangat Tinggi | Sedang | M1 (`characters`, `audit_logs`) | **Pawn:** `server/src/economy/` (`atm_system.inc`, `bank_system.inc`, `payday_system.inc`); **SQL:** `003a_economy.sql` (`atms`, `bank_transactions`); **CEF:** `ui/src/pages/bank/` + toast notifikasi di `hud/`; **Uji:** `docs/manual-test-m2a.md` (setor, tarik, transfer, tolak nominal <=0/overflow, payday, relog). |
| **Irisan 2 (M2b)** | **Inventory Lanjutan: Drop/Pickup, Storage Terpadu & Warung/Toko** | Sangat Tinggi | Sedang | M1 (`inventory`, `items`), Irisan 1 | **Pawn:** `server/src/inventory/` (dinamisasi katalog dari DB + drop/pickup `streamer` + `storage_system.inc`) & `server/src/shop/`; **SQL:** `003b_storage_shop.sql` (`dropped_items`, `storages`, `storage_items`); **CEF:** perluas `inventory/` (tab Tas/Sekitar/Storage) + `ui/src/pages/shop/`; **Uji:** `docs/manual-test-m2b.md` (beli, drop, pickup, simpan/ambil storage, uji anti-dupe). |
| **Irisan 3 (M3)** | **Kendaraan: Kepemilikan, Parkir, Mesin/Kunci, SPBU, Showroom & Bagasi** | Sangat Tinggi | Tinggi | Irisan 1 (uang), Irisan 2 (`storages`) | **Pawn:** `server/src/vehicles/` (`vehicle_core.inc`, `fuel_system.inc`, `showroom_system.inc`, `garage_system.inc`); **SQL:** `004_vehicles.sql` (`vehicles`, `vehicle_mods`, `garages`, `fuel_stations`); **CEF:** `ui/src/pages/vehicles/` (Showroom/Garasi) + speedometer/bensin `hud/`; **Uji:** `docs/manual-test-m3.md`. |
| **Irisan 4 (M4)** | **Properti Inti: Rumah, Rusun & Gudang (Pintu + Storage)** | Tinggi | Tinggi | Irisan 1, Irisan 2 (`storages`), Irisan 3 (garasi rumah opsional) | **Pawn:** `server/src/properties/` (`property_system.inc`, `door_system.inc`); **SQL:** `005_properties.sql` (`properties`, `property_doors`, `property_keys`); **CEF:** panel properti & kelola kunci + integrasi `inventory/` storage; **Uji:** `docs/manual-test-m4.md`. |
| **Irisan 5 (M5)** | **Pekerjaan Awal (Disnaker + 3–4 Job Inti)** | Tinggi | Sedang–Tinggi | Irisan 1 (gaji/bank), Irisan 2 (item hasil kerja), Irisan 3 (kendaraan kerja) | **Pawn:** `server/src/jobs/` (`disnaker.inc` + 3–4 job prioritas: Delivery/Bus, Miner, Lumberjack/Farmer); **SQL:** `006_jobs.sql` (`character_job_cooldowns`, `world_resource_nodes`); **CEF:** `ui/src/pages/disnaker/` + indikator kerja di `hud/`; **Uji:** `docs/manual-test-m5.md`. |
| **Irisan 6 (M6)** | **Faksi Legal Inti (SAPD, EMS, Mekanik/Bengkel, Pemerintah) & Dokumen** | Tinggi | Tinggi | Irisan 1–5 (brankas pakai `storages`, kendaraan dinas pakai `vehicles`, knockdown M1 untuk EMS) | **Pawn:** `server/src/factions/` (`faction_core.inc`, `sapd.inc`, `ems.inc`, `mechanic.inc`, `gov.inc`); **SQL:** `007_factions.sql` (`factions`, `faction_ranks`, `character_licenses`, `criminal_records`, `invoices`); **CEF:** `ui/src/pages/documents/` (KTP/SIM/BPJS) + menu faksi/brankas; **Uji:** `docs/manual-test-m6.md`. |
| **Irisan 7 (M7a)** | **Families (Badside) & Aktivitas Kriminal Terkendali** | Sedang–Tinggi | Sedang | Irisan 4, Irisan 6 | **Pawn:** `server/src/families/` + perampokan/ladang terkendali; **SQL:** perluas `factions` (`type = 'family'`); **CEF:** panel faksi/family reusable; **Uji:** `docs/manual-test-m7a.md`. |
| **Irisan 8 (M7b)** | **UI Gaya Hidup: Radial Menu, Emote, Wardrobe/Toys & Smartphone CEF** | Sedang–Tinggi | Tinggi | Irisan 1 (M-Banking), Irisan 3 (Garasi di HP) | **Pawn:** `server/src/social/` (`phone_system.inc`, `wardrobe_system.inc`, `emote_system.inc`); **SQL:** `008_social_cosmetics.sql`; **CEF:** `ui/src/pages/radial/`, `ui/src/pages/wardrobe/`, `ui/src/pages/phone/`; **Uji:** `docs/manual-test-m7b.md`. |
| **Irisan 9 (Opsional)** | **Voice/Radio, Integrasi Bot Discord Modern, Event/Race/Drone** | Rendah–Sedang | Variabel | Setelah inti stabil; butuh verifikasi kompatibilitas `sampvoice` & bot terpisah | Dievaluasi ulang setelah Irisan 1–8 lulus uji in-game. |

---

## 9. Strategi & Konvensi Porting

### 9.1 Struktur Direktori Standar
```text
server/
├── sql/
│   ├── 001_init.sql
│   ├── 002_m1_core_rp.sql
│   └── 003a_economy.sql            # 1 migrasi per irisan (dijalankan pemilik sebagai root)
└── src/
    ├── core/                       # config.inc, database.inc
    ├── cef/                        # cef_bridge.inc (registry browserid & event terpusat)
    ├── economy/                    # contoh domain baru (atm_system.inc, bank_system.inc, payday_system.inc)
    ├── vehicles/                   # domain kendaraan
    ├── properties/                 # domain properti
    ├── jobs/                       # domain pekerjaan
    └── factions/                   # domain faksi
ui/src/pages/<domain>/              # 1 folder halaman CEF memakai shared/theme.css & components.css
docs/manual-test-<irisan>.md        # checklist uji manual in-game per irisan
```
- **Tanpa `YSI\y_hooks`:** Setiap modul baru mengekspos fungsi eksplisit (`<Domain>_Init()`, `<Domain>_OnPlayerConnect()`, `<Domain>_OnPlayerDisconnect()`, `<Domain>_OnKeyStateChange()`) yang dipanggil terurut dari `server/gamemodes/main.pwn`.

### 9.2 Pola Event Bridge CEF (Server Tetap Otoritatif)
- **Penamaan event:** `<domain>:<aksi>` untuk CEF -> Pawn (mis. `bank:withdraw`, `bank:transfer`, `shop:buy`) dan `<domain>:state` / `<domain>:error` untuk Pawn -> CEF.
- **Klien CEF dianggap tidak dipercaya (untrusted):** Setiap handler `CEF_RegisterEvent` di sisi Pawn **wajib** memvalidasi ulang:
  1. `gPlayer[playerid][pLoggedIn] && gPlayer[playerid][pSpawned]` dan tidak sedang knockdown/terkunci.
  2. Browser UI terkait benar-benar sedang terbuka untuk pemain tersebut (mencegah pengiriman event palsu).
  3. Jarak fisik ke titik ATM/NPC/bagasi/toko (`IsPlayerInRangeOfPoint`) serta kepemilikan entitas/hak akses.
  4. Rentang nilai numerik (`1 <= amount <= MAX_TX_AMOUNT`), panjang string, tipe item, kapasitas tas/storage, dan **rate-limit / cooldown** (minimal 500–1000 ms untuk transaksi DB).
  5. Seluruh mutasi uang/item dilakukan di server, dicatat ke `audit_logs`, lalu state terbaru dikirim balik ke CEF (`Hud_SyncPlayer` / `<domain>:state`).

### 9.3 Pola Query MySQL Asinkron & Anti-Duplikasi
- **Wajib `mysql_format` + `%e`** untuk setiap string (dilarang keras `format()`/`sprintf()` untuk menyusun SQL).
- **Wajib `mysql_tquery` asinkron** (dilarang `mysql_query` sinkron pada runtime gameplay).
- **Race-check token:** Setiap pemain memiliki `gPlayer[playerid][pSessionSeq]` yang dinaikkan setiap connect/disconnect/ganti karakter; semua callback `mysql_tquery` wajib memverifikasi `IsPlayerConnected(playerid) && gPlayer[playerid][pSessionSeq] == seq`.
- **Anti-duplikasi transaksi:**
  - Terapkan flag kunci per pemain (`pTxBusy`) selama transaksi async berjalan (transfer rekening, buka/tarik storage, beli kendaraan) sehingga klik ganda tidak dapat memicu dua transaksi paralel.
  - Gunakan query atomik di sisi InnoDB bila menyentuh target offline atau saldo bersama (mis. `UPDATE characters SET bank = bank - %d WHERE id = %d AND bank >= %d` dan periksa `cache_affected_rows() == 1`).

### 9.4 Alur Kerja Git & Verifikasi Per Irisan
- **1 Irisan Vertikal = 1 Branch (`port-<irisan>`, mis. `port-m2a-economy`)**, dengan commit terpisah & terukur:
  1. `sql: migrasi 003a ekonomi (atms & bank_transactions)` *(dijalankan manual oleh pemilik sebagai `root`)*
  2. `server: modul ATM, bank & payday` *(harus lulus `server/scripts/build.ps1` 0 error/0 warning)*
  3. `ui: halaman bank/ATM CEF 3D glass` *(harus lulus `node ui/scripts/build.mjs` & `node --test`, cek `backdrop-filter <= 2`, latar transparan penuh)*
  4. `docs: checklist uji manual m2a`
- Tidak ada irisan yang digabung ke `main` sebelum lolos build, tes otomatis, dan uji manual in-game pemilik.

---

### Rekomendasi Irisan Pertama (Menunggu Persetujuan)

Disarankan memulai dari **Irisan 1 (M2a — Ekonomi: ATM, Bank, Transfer & Payday)** karena:
1. Tidak memiliki ketergantungan ke modul baru lain (cukup M1 yang sudah terverifikasi in-game).
2. Menjadi prasyarat finansial bagi semua irisan berikutnya (toko, kendaraan, properti, gaji job, kas faksi).
3. Ruang lingkup kecil dan aman untuk memvalidasi pola migrasi `003a` + `server/src/economy/` + halaman CEF transparan `ui/src/pages/bank/` secara end-to-end.
