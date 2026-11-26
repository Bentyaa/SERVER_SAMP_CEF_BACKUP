# Panduan Pengujian Manual (Tahap 1 s.d. Tahap 5)

Karena agen tidak dapat menjalankan `gta_sa.exe`, `samp.exe`, atau melihat rendering DirectX 9 CEF secara langsung, silakan jalankan pengujian manual berikut **secara berurutan**. Jika terjadi kegagalan di salah satu tahap, kirimkan file log yang disebutkan pada bagian **"Log untuk Dikirim Jika Gagal"**.

---

## Prasyarat Firewall & Lingkungan Lokal
1. **Instalasi GTA:SA 1.0 US bersih** + klien **SA-MP `0.3.DL-R1`** (banner `"SA-MP 0.3DL Started"`, tanpa mod ENB/CLEO/SAMPFUNCS selama pengujian awal).
2. **Port UDP yang Wajib Dibuka di Windows Firewall (dan VPS/Router untuk produksi):**
   - **UDP `7777`** — Port utama server `open.mp` (`network.port` di `server/config.json`).
   - **UDP `7779`** — Port protokol jaringan **`omp-cef`** (**wajib `server_port + 2`** sesuai Wiki `Installation-Server-side.md`). Jika port ini terblokir firewall, `OnCefInitialize` akan gagal dengan `CEF_INIT_TIMEOUT`.
3. **Konfigurasi Lokal Rahasia (Di-ignore Git):**
   - Pastikan `server/config.json` sudah ada (salin dari `server/config.example.json`) dan isi `cef.master_resource_key` sepanjang **16, 24, atau 32 byte ASCII**.
   - **PERINGATAN PENTING (`cef.master_resource_key`):** `omp-cef v1.4.1` tidak otomatis mendeteksi perubahan `cef.master_resource_key` pada file `.pak` yang sudah ter-cache. **Setiap kali Anda mengganti `cef.master_resource_key`**, wajib hapus:
     1. `server/scriptfiles/cef/rp_ui.pak` dan `server/scriptfiles/cef/rp_ui.pak.manifest` (di server)
     2. `%USERPROFILE%\Documents\GTA San Andreas User Files\cef\cache\<ip>_<port>\rp_ui.pak` (di klien)
     Lalu restart `omp-server.exe` dan pastikan `server/log.txt` mencetak `Packing and encrypting resource 'rp_ui' ...` (bukan `Loaded from cache`). Jika tidak, klien akan gagal mendekripsi file (`Failed to decode file`) dan menampilkan `ERR_FAILED`.
   - Untuk Tahap 5: salin `server/scriptfiles/db.example.ini` menjadi `server/scriptfiles/db.ini`, isi kredensial MySQL/MariaDB Anda, lalu jalankan skema `server/sql/001_init.sql`.

---

## Tahap 1 — Server Dasar (`open.mp v1.6.7.3218`) — **[LULUS 2026-11-24]**
1. Pastikan gamemode terkompilasi bersih:
   ```powershell
   powershell -ExecutionPolicy Bypass -File d:\SERVER_SAMP_CEF\server\scripts\build.ps1
   ```
2. Jalankan server dari folder `d:\SERVER_SAMP_CEF\server\`:
   ```powershell
   cd d:\SERVER_SAMP_CEF\server
   .\omp-server.exe
   ```
3. Periksa `server/log.txt` memastikan baris berikut muncul tanpa error:
   - `Successfully loaded component Cef Component (1.4.1.0)`
   - `[CEF Security] Master resource key loaded successfully (32 bytes, for AES-256).`
   - `[CEF] Network Server started successfully on port 7779.`
   - `Successfully loaded component Pawn.CMD (0.3.4.0)`
   - `Successfully loaded component sscanf (2.13.8.0)`
   - `CrashDetect plugin 4.22`
   - `plugin.mysql: R41-4 successfully loaded.`
   - `[SampBcrypt] [info]: Version: 0.4.1`
   - `Streamer Plugin v2.9.6 by Incognito loaded`
   - `Legacy Network started on port 7777`
4. Buka `samp.exe` -> tambahkan `127.0.0.1:7777` -> **Connect**.
5. **Hasil:** **LULUS** pada 2026-11-24 dengan klien **SA-MP `0.3.DL-R1`**.

**Log untuk dikirim jika gagal:** `server/log.txt` dan output terminal `build.ps1`.

---

## Tahap 2 — Integrasi CEF (`omp-cef v1.4.1`) + UI Login & Komunikasi Dua Arah

### 2A. Pratinjau UI di Browser Desktop (Mock Mode — Tanpa Game)
1. Jalankan build UI (Vanilla ES Modules, tanpa `npm install`):
   ```powershell
   node d:\SERVER_SAMP_CEF\ui\scripts\build.mjs
   node --test d:\SERVER_SAMP_CEF\ui\tests\bridge.test.mjs
   ```
2. Buka `ui/dist/pages/login/index.html` lewat HTTP lokal singkat (mis. `python -m http.server 8000 -d d:\SERVER_SAMP_CEF\ui\dist`), lalu buka `http://127.0.0.1:8000/pages/login/index.html`.
3. **Ekspektasi:** Banner `MODE MOCK (Browser Lokal)` muncul; ketik password `salah123` -> muncul pesan error merah; ketik password lain (>= 6 karakter) -> muncul pesan sukses hijau.

### 2B. Pengujian In-Game untuk Pemula (Klien SA-MP `0.3.DL-R1`)

> **Dasar resmi:** Wiki `aurora-mp/omp-cef` `Installation-Client-side.md` dan `README.md` (`v1.4.1`). Tidak ada paket khusus terpisah untuk `0.3.DL-R1` — satu paket klien `omp-cef v1.4.1` mendukung `0.3.7-R1`, `0.3.7-R3-1`, `0.3.7-R5-1`, dan `0.3.DL-R1`.

#### Langkah 1 — Siapkan File yang Dibutuhkan (dan Abaikan yang Tidak Dibutuhkan)
**Yang WAJIB ada untuk klien:**
1. **ASI Loader (`dinput8.dll`)** — **SUDAH ADA** di PC Anda di `d:\SERVER_SAMP_CEF\vendor\downloads\Ultimate-ASI-Loader-NoPDB.zip` (dari `https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.0.5/Ultimate-ASI-Loader-NoPDB.zip`).
   - *Catatan:* Cek dulu apakah folder GTA:SA Anda sudah punya `dinput8.dll` atau `vorbisHook.dll`. Jika belum ada, ekstrak `dinput8.dll` dari zip tersebut ke root folder GTA:SA.
2. **`client-files-v1.4.1.zip`** (~168 MB, runtime Chromium/CEF):
   - URL: `https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/client-files-v1.4.1.zip`
3. **File plugin klien `omp-cef v1.4.1`** *(unduh juga 3 file lepas berikut **jika** setelah mengekstrak `client-files-v1.4.1.zip` ketiganya belum ada di dalam arsip)*:
   - `cef.asi` (~102 KB): `https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/cef.asi`
   - `client.dll` (~2.67 MB): `https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/client.dll`
   - `renderer.exe` (~606 KB): `https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/renderer.exe`

**Yang TIDAK dibutuhkan untuk klien (JANGAN ditaruh di GTA:SA):**
- `cef-omp-v1.4.1-x86.zip` — ini komponen server open.mp x86 (sudah terpasang di `server/components/Cef.dll`).
- `cef-omp-v1.4.1-x64.zip` — komponen server open.mp 64-bit (tidak dipakai).
- `cef-samp-v1.4.1.zip` — plugin server SA-MP legacy (tidak dipakai karena server kita `open.mp`).

#### Langkah 2 — Susun File di Folder GTA:SA Anda
Ekstrak ke folder instalasi GTA:SA tempat `gta_sa.exe` dan `samp.exe` berada, hingga struktur akhirnya persis seperti ini (mengikuti `Installation-Client-side.md`):

```text
<Folder GTA San Andreas Anda>/
├── gta_sa.exe          (file asli GTA:SA Anda — jangan diubah)
├── samp.exe            (file SA-MP 0.3.DL-R1 Anda — jangan diubah)
├── samp.dll            (file SA-MP 0.3.DL-R1 Anda — jangan diubah)
├── dinput8.dll         <-- BARU: dari Ultimate-ASI-Loader-NoPDB.zip (ASI Loader)
├── cef.asi             <-- BARU: dari omp-cef v1.4.1 (wajib di root, sejajar gta_sa.exe)
└── cef/                <-- BARU: folder runtime CEF, wajib sejajar gta_sa.exe
    ├── client.dll      <-- BARU: modul utama omp-cef klien
    ├── renderer.exe    <-- BARU: subproses renderer Chromium
    ├── libcef.dll      <-- BARU: dari client-files-v1.4.1.zip
    ├── icudtl.dat      <-- BARU: dari client-files-v1.4.1.zip
    ├── locales/        <-- BARU: dari client-files-v1.4.1.zip
    ├── resources/      <-- BARU: dari client-files-v1.4.1.zip (atau file .pak/.bin lain sesuai isi zip)
    └── ...             (file runtime Chromium lain bawaan client-files-v1.4.1.zip)
```

> **Hati-hati kesalahan paling umum:** Jangan sampai ada folder ganda seperti `<GTA_SA>/cef/cef/client.dll` atau `<GTA_SA>/client-files-v1.4.1/cef/...`. Pastikan `cef.asi` dan `dinput8.dll` sejajar langsung dengan `gta_sa.exe`, dan `client.dll` + `renderer.exe` + `libcef.dll` langsung berada di dalam `<GTA_SA>/cef/`.

#### Langkah 3 — Jalankan Tes In-Game (Urutan: Loading -> Login -> HUD -> `/tas`)
1. Pastikan file cache lama di klien (`%USERPROFILE%\Documents\GTA San Andreas User Files\cef\cache\127.0.0.1_7777\rp_ui.pak`) sudah dihapus jika sebelumnya pernah gagal decode.
2. Jalankan `omp-server.exe` dan pastikan `server/log.txt` menunjukkan:
   - `[CEF] Network Server started successfully on port 7779.`
   - `[CEF] [ResourceManager] Resource 'rp_ui' successfully packed to 'scriptfiles/cef/rp_ui.pak'` *(bukan `Loaded from cache`)*
3. Buka `samp.exe` (`0.3.DL-R1`) dan connect ke `127.0.0.1:7777`.
4. **Ekspektasi Berurutan:**
   - **a. Loading Screen (~3,5 detik):** Setelah `OnCefReady`, layar **Loading Screen** (adaptasi Asyrafi Community, tanpa audio/CDN) tampil penuh dengan nama pemain Anda dan progress bar berjalan 0% -> 100%, lalu otomatis menutup.
   - **b. Layar Login:** Halaman **Login Kota Impian Roleplay** tampil dengan kursor aktif; mengetik di kotak input tidak memicu tombol game (`T`/`F`/`Enter`).
     - *(Prasyarat MySQL aktif)*: buat akun baru pada tab **Daftar Baru** lalu masuk -> lanjut ke layar **Pilih / Buat Karakter** (M1), buat karakter pertama lalu klik **Mainkan** -> karakter spawn di Los Santos. Mode dev offline tidak lagi aktif secara default (`dev_offline_auth = 0`).
   - **c. Custom HUD (`ASYRAFI HUD`):** HUD tampil di kanan atas (Nama Server, ID, Tunai `$5.000`, Bank `$25.000`) dan bawah tengah (HP/Armor/Status). Coba ketik **`/hudsettings`** untuk membuka panel pengaturan tema/posisi/minimap HUD (tutup via tombol Simpan/Tutup/ESC). Coba juga **`/credits`** untuk melihat halaman Credits.
   - **d. Inventory (`/tas`):** Ketik **`/tas`** (atau `/inv`) -> UI **Tas Karakter** (Vanilla dengan ikon `water.png`, `burger.png`, `medikit.png`, `armour.png` + hotbar 1–5) terbuka menampilkan item awal (`2x Air Mineral`, `1x Nasi Goreng`). Pilih item lalu klik **Pakai Item** / **Buang Item** atau klik ganda, lalu tutup via tombol **Tutup (ESC)**. Coba juga `/beriitem 4 1` lalu pakai `Rompi Anti Peluru` dan pastikan bar Armor di HUD ikut naik.
   - **e. Stabilitas:** Coba disconnect dan reconnect 2x -> tidak terjadi crash.

#### Langkah 4 — Cara Membatalkan / Uninstall (Rollback Bersih ke GTA:SA Semula)
Jika terjadi crash atau ingin mengembalikan GTA:SA persis seperti semula, cukup **hapus** 3 item berikut (jangan hapus file asli GTA:SA/SA-MP):
1. `<GTA_SA>/dinput8.dll` *(hapus hanya jika file ini memang baru Anda pasang; jika sebelumnya tidak ada, aman dihapus)*
2. `<GTA_SA>/cef.asi`
3. Seluruh folder `<GTA_SA>/cef/`
4. *(Opsional, untuk membersihkan cache `.pak`)* Hapus folder `Documents\GTA San Andreas User Files\cef\`

**Log untuk dikirim jika gagal:**
- `server/log.txt`
- Log klien `omp-cef` (terverifikasi lokasi resminya):
  - `%USERPROFILE%\Documents\GTA San Andreas User Files\cef\client.log`
  - `%USERPROFILE%\Documents\GTA San Andreas User Files\cef\debug.log`
- Screenshot jika UI tidak muncul/terpotong.

---

## Tahap 3 — Launcher Desktop Windows (Tauri v2)
1. Build launcher:
   ```powershell
   powershell -ExecutionPolicy Bypass -File d:\SERVER_SAMP_CEF\launcher\scripts\build.ps1
   ```
2. Jalankan executable hasil build:
   `d:\SERVER_SAMP_CEF\launcher\src-tauri\target\debug\kota-impian-rp-launcher.exe`
3. Uji fitur satu per satu:
   - **Deteksi & Validasi Folder GTA:SA:**
     - Klik **Pilih** dan pilih folder acak (mis. `C:\Windows\Temp`) -> launcher **harus menolak** (`gta_sa.exe tidak ditemukan`).
     - Klik **Deteksi Otomatis** atau pilih folder GTA:SA + SA-MP `0.3.DL-R1` Anda -> status berubah hijau (`Folder GTA:SA + SA-MP valid dan siap digunakan`).
   - **Status Server (UDP Query):**
     - Saat `omp-server.exe` mati -> status `Server Offline`.
     - Nyalakan `omp-server.exe` lalu klik **Segarkan Status** -> status `Server Online`, pemain `0 / 50`, ping muncul, dan nama server terbaca.
   - **Berita:** Panel berita menampilkan item dari `sample-cdn/news.json`.
   - **Launch Game (Metode A):**
     - Isi Nickname (mis. `Budi_Santoso`), klik **Simpan**, lalu klik **MAIN SEKARANG**.
     - **Ekspektasi:** Registry `HKCU\Software\SAMP\PlayerName` terisi `Budi_Santoso` dan `samp.exe` terbuka langsung mengarah ke `127.0.0.1:7777`.

**Log untuk dikirim jika gagal:** Pesan error di bar bawah launcher, output terminal `launcher/scripts/build.ps1`, dan status Windows Defender jika executable terblokir.

---

## Tahap 4 — Manifest & Auto-Update dengan Verifikasi Hash SHA-256
1. Jalankan unit & integration test otomatis:
   ```powershell
   node --test d:\SERVER_SAMP_CEF\launcher\manifest-tools\manifest-tools.test.mjs
   powershell -ExecutionPolicy Bypass -File d:\SERVER_SAMP_CEF\launcher\scripts\build.ps1 -TestOnly
   ```
2. Uji manual end-to-end dengan HTTP static server lokal:
   - Buat folder staging sementara berisi `dinput8.dll`, `cef.asi`, dan folder `cef/...` (JANGAN masukkan `gta_sa.exe`).
   - Buat `manifest.json`:
     ```powershell
     node d:\SERVER_SAMP_CEF\launcher\manifest-tools\generate-manifest.mjs `
       --input <folder_staging> `
       --output <folder_cdn>\manifest.json `
       --base-url http://127.0.0.1:8080/files `
       --version 1.4.1
     ```
   - Jalankan HTTP server lokal di `<folder_cdn>` (`python -m http.server 8080 -d <folder_cdn>`).
   - Masukkan `http://127.0.0.1:8080/manifest.json` di kolom **Manifest URL** pada launcher lalu klik **Cek & Update File**:
     - Pertama kali: file yang belum ada akan diunduh & diverifikasi.
     - Klik kedua kali: `0 diunduh, N sudah cocok`.
     - Ubah 1 byte pada `cef.asi` di folder GTA:SA -> klik lagi -> hanya `cef.asi` yang diunduh ulang.
     - Ubah 1 byte pada `cef.asi` di `<folder_cdn>/files/` tanpa memperbarui `manifest.json` -> launcher **menolak menimpa** dan menampilkan error hash SHA-256 tidak cocok.

**Log untuk dikirim jika gagal:** Output `cargo test`, output `manifest-tools.test.mjs`, dan pesan error di UI launcher.

---

## Tahap 5 — Gameplay Penuh (MySQL + bcrypt, Spawn/Save-Load, HUD CEF, Inventory)
1. Siapkan database MySQL/MariaDB lokal:
   - Buat database `samp_cef_rp` dan jalankan `server/sql/001_init.sql`.
   - Salin `server/scriptfiles/db.example.ini` menjadi `server/scriptfiles/db.ini` dan isi kredensial lokal Anda.
2. Restart `omp-server.exe` dan pastikan `server/log.txt` mencatat:
   - `[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).`
3. Masuk ke game melalui Launcher:
   - **5.1 Register & Login (`samp-bcrypt`):**
     - Buka tab **Daftar Baru**, buat akun baru dengan password >= 6 karakter -> akun tersimpan di tabel `users` (kolom `password_hash` diawali `$2y$`/`$2b$`, bukan plaintext) dan karakter dibuat di tabel `characters`.
     - Relog dan coba login dengan password salah -> ditolak (`Kata sandi salah`).
     - Login dengan password benar -> berhasil masuk.
   - **5.2 Karakter, Spawn & Save/Load:**
     - Jalan/pindah lokasi beberapa meter, lalu disconnect (`/q`) dan login kembali -> karakter muncul kembali di koordinat terakhir.
   - **5.3 HUD CEF:**
     - Pastikan HUD CEF menampilkan Nama Karakter, Tunai (`$5.000`), Bank (`$25.000`), HP, dan AP.
     - Naik kendaraan -> speedometer muncul dan berubah saat kendaraan melaju.
   - **5.4 Inventory CEF:**
     - Ketik `/tas` (atau `/inv`) -> UI Tas Karakter terbuka menampilkan item awal (`2x Air Mineral`, `1x Nasi Goreng`).
     - Ketik `/beriitem 4 1` -> menerima `1x Rompi Anti Peluru`.
     - Buka `/tas`, pilih `Rompi Anti Peluru`, klik **Pakai** -> AP bertambah +50, item berkurang di UI & DB, HUD AP ikut terbarui.
     - Pilih item lain, klik **Buang (1)** -> jumlah berkurang di UI & DB. Relog -> perubahan inventory tetap tersimpan.

**Log untuk dikirim jika gagal:** `server/log.txt`, `server/logs/plugins/mysql.log` (atau `server/mysql_log.txt` bila terbentuk), dan tangkapan layar UI CEF jika bermasalah.

---

## Fase M1 — Multi-Karakter CEF, Kebutuhan Hidup, Chat RP & Perintah Admin Inti

> **Prasyarat wajib:**
> 1. MySQL / MariaDB lokal aktif dan `server/scriptfiles/db.ini` sudah diisi (`dev_offline_auth = 0` — default mati).
> 2. Jalankan SQL secara berurutan pada database `samp_cef_rp`:
>    - `server/sql/001_init.sql` *(jika database masih kosong)*
>    - `server/sql/002_m1_core_rp.sql` *(migrasi Fase M1)*

1. **Verifikasi Mode Offline Mati (b):**
   - Jika MySQL dimatikan sementara dan Anda mencoba login dengan sandi apa pun, layar Login menolak dengan pesan `Database MySQL belum aktif. Login dinonaktifkan saat database offline.` (tidak ada lagi sandi bypass `tescef123`).
2. **Daftar Akun & Multi-Karakter CEF:**
   - Aktifkan MySQL, jalankan `omp-server.exe`, pastikan `server/log.txt` memuat `[DB] Terhubung ke MySQL` dan `[CEF] [ResourceManager] Resource 'rp_ui' successfully packed`.
   - Connect via SA-MP `0.3.DL-R1` -> Loading Screen -> Login/Daftar Baru -> otomatis masuk ke layar **Pilih Karakter** (3 slot kosong).
   - Klik **+ Buat Karakter Baru**, coba nama salah (mis. `budi`) -> ditolak; masukkan format RP valid (mis. `Budi_Santoso`), pilih kelamin/asal/skin -> simpan -> kartu karakter muncul di Slot 1.
   - Klik **Mainkan Karakter** -> spawn di Los Santos dengan nama karakter RP, HUD aktif, dan item awal (`2x Air Mineral`, `1x Nasi Goreng`).
   - Coba `/gantikarakter` -> kembali ke layar Pilih Karakter, buat karakter ke-2 di Slot 2, lalu mainkan dan pastikan uang/posisi tiap karakter terpisah.
3. **Kebutuhan Hidup (Lapar, Haus, Stres) & Knockdown:**
   - Ketik `/stats` untuk memeriksa nilai awal (`Lapar: 100%`, `Haus: 100%`, `Stres: 0%`).
   - Beri akses admin ke diri sendiri via RCON: `/rcon login <rcon_password>` lalu `/makeadmin [id_anda] 5`.
   - Uji penurunan & pemulihan: `/setneeds [id_anda] 15 10 40` -> periksa ring Lapar/Haus (berkedip merah) dan ring Stres muncul di HUD. Buka `/tas`, pakai `Nasi Goreng` (+40 lapar) dan `Air Mineral` (+35 haus) -> ring HUD ikut naik.
   - Uji knockdown ringan: `/setneeds [id_anda] 0 0 80` lalu `/sethp [id_anda] 12` -> tunggu 1 menit (`OnNeedsTick`) -> karakter pingsan (`CRACK/crckdeth2`), tunggu 60 detik lalu `/bangun` (atau `/revive [id_anda]`).
4. **Chat RP & Perintah Admin + Audit Log:**
   - Ketik chat biasa -> format `Nama Belakang berkata: ...` (hanya jarak 20m).
   - Uji `/me memeriksa jam tangan`, `/do Terlihat jam menunjukkan pukul 12:00`, `/b tes ooc`, `/o halo kota`, `/stats`.
   - Uji `/ahelp`, `/givemoney [id] 1000`, `/setmoney [id] 7500`, `/sethp [id] 85`, `/beriitem 4 1` -> periksa tabel `audit_logs` di MySQL mencatat setiap aksi admin.
   - *(Opsional uji `/ban` dengan akun uji kedua)* -> periksa baris baru di tabel `bans` dan pastikan akun uji tersebut ditolak saat login kembali dengan alasan ban tampil di layar Login.

---

## Pemeliharaan Database XAMPP (MariaDB 10.4)

### 1. Prosedur Backup `mysqldump` Mingguan
Jalankan secara berkala (minimal mingguan atau sebelum setiap migrasi SQL baru) dari terminal Anda *(gunakan `-p` agar sandi tidak terekam di riwayat perintah)*:

```powershell
$tgl = Get-Date -Format "yyyyMMdd_HHmm"
New-Item -ItemType Directory -Path "D:\backup" -Force | Out-Null
& "C:\xampp\mysql\bin\mysqldump.exe" -u sampuser -p --single-transaction --routines --triggers --databases samp_cef_rp --result-file="D:\backup\samp_cef_rp_$tgl.sql"
```

- Verifikasi ukuran file `.sql` hasil dump > 0 byte.
- Simpan minimal 4 salinan mingguan terakhir di `D:\backup\`.
- Selalu hentikan MariaDB secara bersih lewat XAMPP Control Panel (**Stop**) atau `C:\xampp\mysql\bin\mysqladmin.exe -u root -p shutdown` — **jangan pernah** mematikan paksa (`End Task` / `taskkill /F`) agar halaman Aria & redo log InnoDB tidak rusak.

### 2. Pemulihan Tabel Sistem Aria (`mysql.*`) XAMPP Tanpa Menghapus Data
Jika MariaDB crash saat query hak akses/user (`Table '.\mysql\columns_priv' is marked as crashed` atau `exception 0xc0000005` pada `mysql.user`):

1. Pastikan tidak ada proses `mysqld.exe` berjalan (`Get-Process mysqld*`).
2. Buat salinan cadangan utuh `C:\xampp\mysql\data` ke `C:\xampp\mysql\data_BACKUP` sebelum menyentuh file apa pun.
3. **JANGAN** sentuh `ibdata1`, `ib_logfile*`, folder database lain, 4 tabel InnoDB di `data\mysql\` (`gtid_slave_pos.*`, `innodb_index_stats.*`, `innodb_table_stats.*`, `transaction_registry.*`), maupun `global_priv.*` & `user.frm` (akun user tersimpan di `global_priv`).
4. Pindahkan hanya file tabel Aria grant yang rusak (mis. `columns_priv.{frm,MAD,MAI}`, `db.{frm,MAD,MAI}`, `proxies_priv.{frm,MAD,MAI}`) ke folder karantina **di luar** `data\` (mis. `C:\xampp\mysql\mysql_RUSAK_ARIA\`), lalu salin file pengganti bersihnya dari `C:\xampp\mysql\backup\mysql\`.
5. Uji nyalakan `C:\xampp\mysql\bin\mysqld.exe --defaults-file="C:\xampp\mysql\bin\my.ini" --console`, pastikan 0 `[ERROR]`, lalu verifikasi `SELECT user,host FROM mysql.user; SHOW DATABASES;`.


