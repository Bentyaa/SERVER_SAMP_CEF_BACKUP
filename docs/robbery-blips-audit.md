# Audit blip dan minigame perampokan EVOSTATE

## Blip yang dimigrasi

Kunci pada kolom pertama adalah tipe ikon lama di `ui/src/shared/map-data.js`. Semua titik bertipe sama memakai satu entri di `ui/src/shared/blip-mapping.js`. HUD, peta jeda, peta penuh, legenda, dan kartu lokasi menggunakan PNG yang sama. Setiap ikon peta tetap punya SVG lokal sebagai fallback.

| Kunci lama | Fitur | ID FiveM | Name dari blips.json |
| --- | --- | ---: | --- |
| `gov` | Pemerintah dan Disnaker | 475 | `radar_office` |
| `sapd` | SAPD dan impound | 60 | `radar_police_station` |
| `ems` | Rumah sakit dan EMS | 61 | `radar_hospital` |
| `airport` | Bandara | 138 | `radar_airport` |
| `bank` | Kantor bank | 272 | `radar_cash_pickup` |
| `bengkel` | Bengkel dan modshop | 72 | `radar_car_mod_shop` |
| `showroom` | Showroom | 831 | `radar_car_showroom` |
| `insurance` | Asuransi dan rental | 235 | `radar_shield_cops` |
| `garage` | Garasi umum | 357 | `radar_garage` |
| `spbu` | SPBU | 361 | `radar_jerry_can` |
| `clothing` | Toko baju dan aksesori | 73 | `radar_clothes_store` |
| `shop` | Warung dan apotek | 628 | `radar_bat_cash_reg` |
| `pasar` | Pasar | 374 | `radar_business` |
| `bus` | Terminal bus | 513 | `radar_bus` |
| `kurir` | Depot kurir | 616 | `radar_bat_truck` |
| `miner` | Tambang dan peleburan | 402 | `radar_repair` |
| `lumber` | Tukang kayu | 141 | `radar_hunting` |
| `farmer` | Pertanian dan lumbung | 846 | `radar_tractor` |
| `rusun` | Rusun | 267 | `radar_property` |
| `locker` | Loker | 473 | `radar_warehouse` |
| Baru `robbery` | Referensi brankas | 52 | `radar_crim_holdups` |
| Baru `carsteal` | Referensi Car Steal | 50 | `radar_crim_carsteal` |

Semua 22 PNG yang dirujuk berukuran 32 × 32 piksel dan tersedia di `ui/src/shared/blips/`. Build menyertakannya ke `rp_ui` melalui `ui/assets-keep.json`. Unduhan manual untuk panel aktif berjumlah nol. Nama, ID, dan path asal mengikuti lampiran `blips.json`. PNG berasal dari host gambar [referensi Cfx.re](https://docs.fivem.net/docs/game-references/blips/).

Entri referensi heist (59 `radar_heist`), toko senjata (110 `radar_gun_shop`), barber (71 `radar_barber`), dan tattoo (75 `radar_tattoo`) tersedia sebagai metadata. Bila suatu panel kelak memakainya, ambil PNG bernama sama dari `https://docs-backend.fivem.net/blips/` dan tambahkan ke daftar aset build.

### Radar native dan ikon kendali

Pawn memakai namespace sprite GTA SA melalui `CreateDynamicMapIcon`. Misalnya sprite native 52 dipakai ATM, pasar, dan asuransi, sedangkan FiveM 52 berarti perampokan. Memasukkan ID FiveM ke API itu akan memilih sprite GTA SA lain atau keluar dari rentang. Audit memeriksa pemanggil berikut.

| Sumber Pawn | Sprite native atau sumber ID |
| --- | --- |
| `economy/atm_system.inc` | ATM 52 |
| `world/world_props.inc`, `world/world_doors.inc` | Kolom DB `world_map_icons.icon_type` dan `world_doors.map_icon` |
| `inventory/shop_system.inc` | Warung 17, farmasi 22, perkakas 48 |
| `lifestyle/lifestyle_wardrobe.inc` | Pakaian 45 |
| `vehicles/veh_world_points.inc` | Showroom, garasi, rental 55, SPBU 47, asuransi 52 |
| `factions/faction_core.inc` | SAPD 30, EMS 22, pemerintah 56, bengkel 27, pedagang 50, Gojek dan Trans 55, families 23, default 58 |
| `jobs/job_disnaker_pasar.inc`, `jobs/job_db_minigames.inc` | Disnaker dan Petani 56, Tambang 11, Kayu 60, Bus 61, Kurir 51, Pasar 52 |

Cakupan migrasi gambar adalah blip lokasi CEF. Radar native tetap memakai sprite GTA SA dan data dunia yang sudah berlaku. ATM dan lokasi kriminal tetap mengikuti aturan visibilitas peta publik. Ikon item inventaris, tombol antarmuka, kursor, checkpoint, arah pemain, dan GPS mengikuti renderer masing-masing.

## Minigame yang dipasang

Sumber memakai SolidJS dan memulai permainan lewat `skillchecks:settings`. Callback `skillchecks:minigameResult` semula mengembalikan boolean, termasuk `false` dari timer umum. Port vanilla mempertahankan mekanik delapan mode dengan panel dan input CEF tersendiri. Lisensi MIT dan aset suara/grafik yang dipakai disertakan bersama panel.

| Mode | Input dan kondisi lulus |
| --- | --- |
| Alphabet | Ketik 15 huruf QWERASD sesuai video. Contoh di client/main.js memakai 20. |
| Direction | Pilih arah ikan tengah dua kali, kisi 3–7, tombol atau panah |
| Words | Seen/New, penghitung /5, 109.166 kata. Seperti sumber, New saat 4/5 lanjut ke 5/5 dan membutuhkan satu jawaban lagi. |
| Lockpicking | Putar tiap cincin dari dalam ke luar dengan A/D, panah, roda mouse atau tombol. Cocokkan warna busur lalu Unlock/Spasi. |
| Untangle | Seret enam titik agar tidak ada garis merah yang berpotongan |
| Same | Hapus kelompok sewarna pada kisi 11×8 sampai kosong. Sel turun dan kolom merapat ke kiri. |
| Flood | Klik warna untuk memperluas wilayah kiri atas, kisi 5×5, batas simulasi greedy ditambah lima |
| Flip | Ubah semua kotak menjadi hijau pada kisi 5×5 dengan membalik sel dan tetangga ortogonal |

Panel memakai ikon controller asli untuk kedua jenis target. Batas muat 8 detik, Alphabet 10 detik, lainnya 30 detik. Font lokal Inter dipakai jika Gilroy tidak tersedia. [Pratinjau Chromium dengan data simulasi](robbery-preview.jpg).

Pawn menyimpan jenis tindakan, ID target, karakter, attempt ID, revisi, deadline, dan papan. CEF mengirim pilihan selama sesi aktif. Server menghitung hasil dan memeriksa jarak, world/interior, status pemain, dan kelayakan target. Pesan lama dan pengiriman ulang revisi ditolak. Batas waktu server menghasilkan `timeout`. Menutup panel, disconnect, mati, atau perubahan target membersihkan sesi. Pemain yang mencoba lagi mendapatkan pilihan acak dari tujuh mode selain mode sebelumnya selama masih tersambung. Validasi ini menghalangi klaim menang langsung, replay, dan hasil kedaluwarsa. Input yang dapat dilihat pemain masih bisa diotomasi.

## Semua entry point yang ditemukan

- **Brankas toko**, lewat `/rampok` atau **Otot Mata → Bobol Brankas Toko**. Seed `server/sql/007_factions_crime.sql` berisi 11 titik (Mulholland, Blueberry, East LS, San Fierro 1, Fort Carson, Palomino, San Fierro 2, Las Venturas, Montgomery, LV Selatan, Angel Pine). Titik aktif tambahan di `robbery_points` otomatis memakai jalur yang sama. Alarm SAPD dikirim saat percobaan dibuka. Sukses membuka animasi/progres 6 detik, kemudian cooldown lokasi, Wanted +2, dan reward melalui jalur ekonomi lama.
- **Kendaraan Car Steal**, lewat **Otot Mata → Bobol Kunci Kendaraan (Car Steal)** setelah mengambil kontrak. Empat target berada di Ocean Docks LS, El Quebrados, Ocean Flats SF, dan Angel Pine. Sukses memulai progres 8 detik, lalu validasi dan konsumsi Kunci T yang sudah ada. Alarm SAPD dan payout tetap mengikuti tahap kontrak.
- Audit tidak menemukan entry point perampokan terpisah untuk ATM, bank, rumah, atau gudang. Perbankan, loot kriminal lain, dan minigame job memiliki alurnya masing-masing.

## Uji in-game

1. Jalankan server lokal dengan `main.amx` dan folder `scriptfiles/cef/rp_ui` dari build yang sama. Masuk dengan klien CEF dan datangi brankas pada titik yang aktif. Jalankan `/rampok`, lalu periksa panel, fokus, dan alarm dari akun SAPD yang sedang bertugas.
2. Buat input salah pada mode yang menilai jawaban langsung atau tunggu batas waktu mode. Pastikan panel dan fokus terlepas. Mulai lagi lewat perintah yang sama dan periksa bahwa mode berbeda. Ulangi dengan Esc dan disconnect.
3. Selesaikan brankas. Setelah progres 6 detik, periksa reward, Wanted, dan cooldown. Uji pindah keluar jarak sebelum progres selesai untuk memeriksa pembatalan.
4. Ambil kontrak Car Steal dengan Kunci T dan uji skenario yang sama di kendaraan target. Periksa bahwa percobaan gagal tidak mengonsumsi alat. Setelah sukses, periksa konsumsi alat, alarm, dan rute menuju lokasi setor.
5. Buka HUD, menu jeda, peta penuh, legenda, dan kartu lokasi. Periksa bahwa blip mengikuti kategori lokasi dan tidak bergantung pada koneksi ke situs Cfx.re.
