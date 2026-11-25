# Checklist Uji Manual In-Game — Fase M1 (`SA-MP 0.3.DL-R1`)

Dokumen ini berisi checklist pengujian end-to-end **Fase M1** (Auth MySQL + `samp-bcrypt`, Multi-Karakter CEF, Kebutuhan Hidup & Knockdown, Chat RP, Perintah Admin & Audit Log, serta Persistensi Reconnect).

> **Prasyarat Terverifikasi (2026-11-25):**
> - MariaDB `10.4.32` aktif pada `127.0.0.1:3306` dengan database `samp_cef_rp` (6 tabel, 5 foreign key).
> - `server/scriptfiles/db.ini` memakai `sampuser` (hak minimal + `CREATE TEMPORARY TABLES, LOCK TABLES` pada `samp_cef_rp.*`, `dev_offline_auth = 0`).
> - `omp-server.exe` terverifikasi terhubung ke MySQL (`[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).`) dan mengemas `rp_ui.pak` tanpa error/warning.

---

## 0. Persiapan Sebelum Uji
- [ ] **0.1** Pastikan MariaDB XAMPP berjalan (`127.0.0.1:3306`).
- [ ] **0.2** *(Jika pernah gagal decode `.pak` sebelumnya)* Hapus cache klien di `%USERPROFILE%\Documents\GTA San Andreas User Files\cef\cache\127.0.0.1_7777\`.
- [ ] **0.3** Jalankan `server\omp-server.exe`, lalu pastikan `server/log.txt` memuat:
  - `[DB] Terhubung ke MySQL (127.0.0.1:3306 / samp_cef_rp).`
  - `[CEF] Network Server started successfully on port 7779.`
  - `[CORE] OnGameModeInit selesai (Fase M1 aktif).`
- [ ] **0.4** Jalankan SA-MP `0.3.DL-R1` (dengan `dinput8.dll`, `cef.asi`, dan folder `cef/` terpasang) dan connect ke `127.0.0.1:7777`.
  - **Hasil diharapkan:** Layar Loading Screen muncul (~3,5 detik), lalu otomatis beralih ke halaman **Login / Daftar Baru** dengan kursor aktif dan tombol game tidak bocor saat mengetik.

*(Untuk menjalankan query SQL verifikasi di bawah, buka terminal lokal Anda lalu masuk sebagai `sampuser` secara interaktif — jangan tulis sandi di argumen perintah:)*
```powershell
& "C:\xampp\mysql\bin\mysql.exe" -h 127.0.0.1 -u sampuser -p samp_cef_rp
```

---

## 1. Registrasi Akun Baru (`samp-bcrypt`)
- [ ] **1.1 Validasi input tidak valid:** Pada tab **Daftar Baru**, coba daftar dengan sandi < 6 karakter atau konfirmasi sandi berbeda.
  - **Hasil diharapkan:** Ditolak dengan pesan error merah di UI Login; tidak ada baris baru di tabel `users`.
- [ ] **1.2 Daftar akun baru valid:** Daftar akun baru (mis. `uji_m1`) dengan sandi >= 6 karakter.
  - **Hasil diharapkan:** Muncul pesan sukses, layar Login menutup, dan layar **Pilih Karakter** (`charselect`, 3 slot kosong) langsung terbuka.
- [ ] **1.3 Verifikasi SQL (jalankan sebagai `sampuser`):**
  ```sql
  SELECT id, username, LEFT(password_hash, 4) AS hash_prefix, LENGTH(password_hash) AS hash_len, role, max_chars, created_at
  FROM users
  WHERE username = 'uji_m1';

  SELECT category, action, actor_user_id, summary, created_at
  FROM audit_logs
  WHERE category = 'auth'
  ORDER BY id DESC LIMIT 5;
  ```
  - **Hasil diharapkan:** `hash_prefix` diawali `$2y$` atau `$2b$` (`hash_len = 60`, bukan plaintext), `role = 0`, `max_chars = 3`, dan tercatat aksi `register` di `audit_logs`.

---

## 2. Login Akun (Sandi Salah vs Benar)
- [ ] **2.1 Uji sandi salah:** Klik **Ganti Akun** di layar Pilih Karakter (atau reconnect `/q`), lalu coba masuk ke `uji_m1` dengan sandi salah.
  - **Hasil diharapkan:** Ditolak dengan pesan `Kata sandi salah.` dan tetap berada di layar Login.
- [ ] **2.2 Uji sandi benar:** Masukkan sandi `uji_m1` yang benar.
  - **Hasil diharapkan:** Berhasil masuk, layar Login menutup, dan layar **Pilih Karakter** terbuka.
- [ ] **2.3 Verifikasi SQL:**
  ```sql
  SELECT id, username, last_login_at FROM users WHERE username = 'uji_m1';
  SELECT category, action, actor_user_id, summary, created_at
  FROM audit_logs WHERE category = 'auth' ORDER BY id DESC LIMIT 5;
  ```
  - **Hasil diharapkan:** `last_login_at` terisi timestamp terbaru dan ada entri `login` di `audit_logs`.

---

## 3. Pembuatan & Pemilihan Karakter (`charselect` — Multi-Karakter)
- [ ] **3.1 Validasi nama non-RP:** Klik **+ Buat Karakter Baru**, coba nama tidak valid (mis. `budi`, `budi_santoso`, `Budi123_Tes`).
  - **Hasil diharapkan:** Ditolak dengan pesan error format Roleplay `Nama_Belakang` (huruf saja, awalan kapital).
- [ ] **3.2 Buat Karakter Slot 1:** Buat karakter valid (mis. `Budi_Santoso`, kelamin Laki-laki, tanggal lahir `1998-05-15`, asal `Jakarta`, pilih skin awal).
  - **Hasil diharapkan:** Muncul pesan sukses, kembali ke daftar slot, dan kartu `Budi Santoso` muncul di **Slot 1** (`Lv. 1`, Tunai `$5,000`, Bank `$25,000`).
- [ ] **3.3 Masuk ke Kota (`Mainkan Karakter`):** Klik **Mainkan Karakter** pada `Budi Santoso`.
  - **Hasil diharapkan:** Layar `charselect` menutup, karakter spawn di Los Santos dengan nama `Budi_Santoso`, Custom HUD tampil (`$5,000` tunai, `$25,000` bank, ring HP/Lapar/Haus), dan `/tas` berisi item awal (`2x Air Mineral`, `1x Nasi Goreng`).
- [ ] **3.4 Ganti Karakter & Slot 2:** Ketik `/gantikarakter` → buat karakter kedua di **Slot 2** (mis. `Siti_Rahma`, Perempuan) → klik **Mainkan Karakter**.
  - **Hasil diharapkan:** Spawn sebagai `Siti_Rahma` dengan skin, posisi, dan inventory terpisah dari Slot 1.
- [ ] **3.5 Regresi Spawn & Keluar Spectate (`charselect`):**
  - **(a) Login lalu pilih karakter pertama kali:** Setelah masuk dari Login → `charselect` → klik **Mainkan Karakter**, kamera langsung berada di belakang karakter, `server/log.txt` mencatat `[CORE] Spawn playerid=... state=... knocked=0`, dan karakter **bisa langsung berjalan/bergerak bebas** (tidak stuck di kamera spectate).
  - **(b) `/gantikarakter` ke karakter lain:** Jalan menjauh dari spawn dengan Karakter 1 → ketik `/gantikarakter` → pilih Karakter 2 → pastikan Karakter 2 bisa bergerak bebas, dan jalankan query `SELECT` di 3.6 untuk memastikan posisi terakhir Karakter 1 tersimpan benar di DB (bukan tertimpa posisi spectate).
  - **(c) Disconnect di layar `charselect` lalu reconnect:** Catat koordinat Karakter 1 di DB, ketik `/gantikarakter` hingga berada di layar `charselect`, lalu keluar game (`/q`) **tanpa memilih karakter**. Cek kembali DB → koordinat Karakter 1 & 2 **tidak berubah**; reconnect dan masuk kembali berjalan normal.
  - **(d) Respawn setelah knockdown tetap benar:** Lanjutkan ke seluruh kasus Bagian **5 (5.1–5.10)** dan pastikan respawn pasca knockdown tetap di posisi jatuh (tidak teleport ke spawn awal).
- [ ] **3.6 Verifikasi SQL:**
  ```sql
  SELECT c.id, u.username, c.name, c.gender, c.birthdate, c.origin, c.skin, c.cash, c.bank, c.hunger, c.thirst, c.stress
  FROM characters c
  JOIN users u ON u.id = c.user_id
  WHERE u.username = 'uji_m1'
  ORDER BY c.id ASC;

  SELECT ci.character_id, c.name, ci.slot, i.display_name, ci.quantity
  FROM character_inventory ci
  JOIN characters c ON c.id = ci.character_id
  JOIN items i ON i.id = ci.item_id
  ORDER BY ci.character_id, ci.slot;
  ```
  - **Hasil diharapkan:** Terdapat 2 baris karakter milik `uji_m1` dengan starter items masing-masing di `character_inventory`, serta entri `char_create` di `audit_logs`.

---

## 4. Perubahan Needs Seiring Waktu & Pemulihan via Inventory (`/tas`)
- [ ] **4.1 Cek kondisi awal:** Ketik `/stats`.
  - **Hasil diharapkan:** Menampilkan `Lapar: 100% | Haus: 100% | Stres: 0% | Kondisi: Sehat`.
- [ ] **4.2 Decay otomatis (timer `OnNeedsTick`, tiap 60 detik):** Diam di dalam game selama minimal 2 menit, lalu ketik `/stats` kembali.
  - **Hasil diharapkan:** `Lapar` turun ~1%/menit (`<= 98%`), `Haus` turun ~2%/menit (`<= 96%`), `Jam Main` bertambah (`>= 2 menit`), dan ring Lapar/Haus di HUD ikut berkurang.
- [ ] **4.3 Pemulihan via `/tas`:** *(Setelah needs berkurang atau setelah uji `/setneeds` di bagian 6)* Buka `/tas`, pakai `Nasi Goreng` (+40 lapar, +10 HP, -5 stres) dan `Air Mineral` (+35 haus, +5 HP, -5 stres).
  - **Hasil diharapkan:** Jumlah item berkurang di UI & DB, nilai `Lapar`/`Haus` naik di `/stats` dan ring HUD langsung terbarui.
- [ ] **4.4 Verifikasi SQL (setelah autosave/disconnect/ganti karakter):**
  ```sql
  SELECT name, hunger, thirst, stress, playtime_sec, updated_at
  FROM characters
  WHERE name = 'Budi_Santoso';
  ```
  - **Hasil diharapkan:** Nilai `hunger`, `thirst`, `stress`, dan `playtime_sec` sesuai dengan yang tampil di `/stats`.

---

## 5. Knockdown Ringan, Posisi Tetap & Pemulihan (Uji Regresi Bug Teleport)

> **Query SQL verifikasi posisi & status knockdown (jalankan sebagai `sampuser`):**
> ```sql
> SELECT name, skin, health, hunger, thirst, stress, knocked_down,
>        ROUND(pos_x, 2) AS x, ROUND(pos_y, 2) AS y, ROUND(pos_z, 2) AS z,
>        ROUND(pos_a, 1) AS angle, interior, virtual_world, updated_at
> FROM characters
> WHERE name = 'Budi_Santoso';
> ```

- [ ] **5.1 (a) Knockdown di jalan datar (jalur HP habis):** Berjalan jauh dari titik spawn awal ke jalan datar, turunkan HP sampai mati (`OnPlayerDeath`).
  - **Hasil diharapkan:** Setelah respawn singkat, karakter tetap berada **di lokasi jalan datar tempat jatuh** (tidak teleport ke titik spawn awal), animasi `CRACK/crckdeth2` aktif, tidak bisa bergerak, dan pesan pingsan tampil.
- [ ] **5.2 (b) Knockdown di lereng atau tangga:** Uji knockdown di permukaan miring (lereng bukit / tangga gedung).
  - **Hasil diharapkan:** Karakter tetap berada di lereng/tangga tempat jatuh (`z + 0.15`), tidak menembus lantai dan tidak teleport ke spawn awal.
- [ ] **5.3 (c) Knockdown di dalam interior:** Masuk ke interior (mis. interior ID > 0 atau VW > 0), lalu picu knockdown.
  - **Hasil diharapkan:** Setelah respawn, interior dan virtual world dipulihkan lebih dulu sebelum `SetPlayerPos` sehingga karakter tetap di dalam interior dan tidak jatuh menembus map/void.
- [ ] **5.4 (d) Knockdown di dekat tebing:** Berdiri di dekat tepi tebing/ketinggian lalu picu knockdown.
  - **Hasil diharapkan:** Karakter tetap di posisi jatuh dekat tebing tanpa meluncur jatuh menembus tekstur dan tanpa teleport ke spawn awal.
- [ ] **5.5 (e) Knockdown di dalam atau dekat air *(uji keterbatasan)*:** Uji di tepi air dan di air dalam.
  - **Hasil diharapkan:** Di tepi air dangkal posisi tetap; di air dalam catat bila animasi berenang GTA menimpa animasi `CRACK/crckdeth2` (keterbatasan mesin GTA/SA-MP yang diketahui).
- [ ] **5.6 (f) Knockdown di dalam kendaraan *(uji keterbatasan)*:** Duduk di dalam kendaraan lalu picu kematian/knockdown.
  - **Hasil diharapkan:** Karakter keluar dari kendaraan dan tetap berada di sekitar koordinat kendaraan (tidak teleport ke spawn awal); catat bila posisi sedikit di atas atap/berdempetan dengan bodi kendaraan.
- [ ] **5.7 (g) Jalur needs (lapar/haus 0) vs jalur HP habis:**
  - *Jalur needs:* `/setneeds [id] 0 0 80` dan `/sethp [id] 12`, tunggu maksimal 1 menit (`OnNeedsTick`).
  - *Jalur HP habis:* kurangi HP hingga 0 (`OnPlayerDeath`).
  - **Hasil diharapkan:** Kedua jalur mempertahankan posisi tempat jatuh, menampilkan ring `stress` berkedip merah (`>= 70`), dan mengunci kontrol dengan animasi `CRACK/crckdeth2`.
- [ ] **5.8 (h) Pemulihan `/bangun` & `/revive`:**
  - Coba `/bangun` sebelum 60 detik selesai → ditolak dengan sisa waktu tunggu.
  - Setelah >= 60 detik, ketik `/bangun` → karakter berdiri di lokasi yang sama, tidak tersangkut, HP `25.0`, lapar/haus minimal `20%`, `/stats` menampilkan `Kondisi: Sehat`.
  - Picu knockdown lagi lalu jalankan `/revive [id]` → karakter langsung berdiri di lokasi yang sama dengan HP `100`, Lapar `100`, Haus `100`, Stres `0`.
- [ ] **5.9 (i) Disconnect saat knockdown lalu reconnect:** Saat sedang pingsan di lokasi jauh dari spawn awal (bukan di spawn), keluar game (`/q`), jalankan query SQL di atas, lalu login ulang dan pilih karakter yang sama.
  - **Hasil diharapkan:** Query SQL menunjukkan `knocked_down = 1` dan koordinat `(x, y, z, angle, interior, virtual_world)` **persis sama dengan lokasi jatuh** (bukan koordinat spawn awal). Saat reconnect, karakter langsung masuk dalam kondisi pingsan di lokasi jatuh tersebut.
- [ ] **5.10 (j) Skin dan senjata tetap setelah respawn:** Sebelum memicu knockdown lewat `OnPlayerDeath`, pastikan karakter memakai skin non-default dan memegang senjata + amunisi.
  - **Hasil diharapkan:** Setelah respawn dalam kondisi knockdown (dan setelah `/bangun` atau `/revive`), skin dan seluruh senjata + amunisi yang dimiliki sebelum jatuh tetap utuh (tidak kembali ke skin default atau tangan kosong).

---

## 6. Perintah Admin & Penolakan untuk Non-Admin
- [ ] **6.1 Penolakan Non-Admin (sebelum `/makeadmin`):** Dengan akun `role = 0` (dan belum `/rcon login`), coba ketik `/ahelp`, `/givemoney 0 5000`, `/setmoney 0 99999`, `/sethp 0 50`, `/beriitem 4 1`, `/kick 0 tes`, `/ban 0 1 tes`.
  - **Hasil diharapkan:** **Semua ditolak** dengan pesan tidak memiliki izin (`Anda tidak memiliki akses admin` / `izin`); uang, HP, dan inventory tidak berubah.
- [ ] **6.2 Promosi Admin via RCON:** *(Pastikan `rcon.enable` sementara `true` di `server/config.json` jika ingin memakai RCON, atau naikkan `role = 5` manual di DB)* Jalankan `/rcon login <rcon_password>` lalu `/makeadmin [id_anda] 5`.
  - **Hasil diharapkan:** Muncul pesan level admin diubah menjadi `5`, dan `/stats` menampilkan `Role Admin: 5`.
- [ ] **6.3 Uji perintah admin aktif:** Jalankan `/ahelp`, `/givemoney [id] 1000`, `/setmoney [id] 7500`, `/sethp [id] 85`, `/setneeds [id] 15 10 40`, `/beriitem 4 1` (lalu pakai `Rompi Anti Peluru` di `/tas` → AP naik +50).
  - **Hasil diharapkan:** Setiap perintah berhasil, HUD & `/stats` langsung sinkron, dan semua aksi tercatat di `audit_logs`.
- [ ] **6.4 Uji Chat Roleplay:** Ketik chat biasa (`Halo semua`), `/me memeriksa jam tangan`, `/do Pukul 12 siang`, `/b tes ooc lokal`, `/o tes ooc global`.
  - **Hasil diharapkan:** Chat biasa tampil `Budi Santoso berkata: Halo semua` (tanpa bocor ke chat global bawaan); `/me`, `/do`, `/b`, `/o` tampil dengan warna & format masing-masing.
- [ ] **6.5 *(Opsional dengan akun uji ke-2)* Uji `/kick` & `/ban`:** Jalankan `/ban [id_akun2] 1 Uji ban M1`, lalu coba login kembali dengan akun ke-2.
  - **Hasil diharapkan:** Akun ke-2 dikeluarkan, baris aktif tercipta di tabel `bans`, dan percobaan login ulang ditolak di layar Login CEF dengan menampilkan alasan ban & nama admin.
- [ ] **6.6 Verifikasi SQL:**
  ```sql
  SELECT id, username, role FROM users WHERE username = 'uji_m1';

  SELECT id, category, action, actor_user_id, target_user_id, summary, created_at
  FROM audit_logs
  ORDER BY id DESC LIMIT 15;

  SELECT id, username, admin_name, reason, expires_at, active, created_at
  FROM bans
  ORDER BY id DESC LIMIT 5;
  ```
  - **Hasil diharapkan:** `users.role = 5`; `audit_logs` mencatat `makeadmin`, `givemoney`, `setmoney`, `sethp` (dan `ban`/`kick` bila diuji); tabel `bans` mencatat blokir bila langkah 6.5 dijalankan.

---

## 7. Persistensi Data Setelah Reconnect
- [ ] **7.1 Ubah state karakter:** Pindahkan posisi karakter beberapa puluh meter dari titik spawn awal, pastikan uang tunai berubah (mis. `$7,500`), ubah jumlah item di `/tas`, lalu keluar game (`/q`).
  - **Hasil diharapkan:** `server/log.txt` mencatat `[part] Budi_Santoso has left the server` tanpa error `[DB][QueryError]`.
- [ ] **7.2 Verifikasi SQL sebelum login ulang:**
  ```sql
  SELECT name, cash, bank, health, armour, hunger, thirst, stress,
         ROUND(pos_x, 2) AS x, ROUND(pos_y, 2) AS y, ROUND(pos_z, 2) AS z, updated_at
  FROM characters
  WHERE name = 'Budi_Santoso';
  ```
  - **Hasil diharapkan:** Koordinat `x, y, z`, `cash`, `health`, `armour`, `hunger`, `thirst`, `stress` tersimpan sesuai state terakhir sebelum `/q`.
- [ ] **7.3 Login ulang & pilih `Budi Santoso`:** Connect kembali ke `127.0.0.1:7777` → Login → Pilih `Budi Santoso` → **Mainkan Karakter**.
  - **Hasil diharapkan:** Karakter muncul tepat di koordinat terakhir (bukan di spawn awal), uang tunai/bank, HP/AP, lapar/haus/stres, dan isi `/tas` identik dengan sebelum `/q`.

---

## 8. Uji Visual & Regresi Tema 3D Glass (`Kota Impian Roleplay` — CEF In-Game)

> **Catatan sebelum uji:** Hapus cache klien CEF lama di `%USERPROFILE%\Documents\GTA San Andreas User Files\cef\cache\127.0.0.1_7777\` agar klien mengunduh paket `rp_ui.pak` terbaru secara bersih.

- [ ] **8.1 Halaman `loading`:** Latar `bg-splash.jpg` (kota malam + emblem 3D) tampil penuh tanpa gambar pecah/hilang, kartu kredit kanan atas memakai `logo-128.png` (tanpa `person1.png`), efek kaca 3D & tilt halus bekerja saat kursor bergerak, progress bar emas terisi mulus dari `0%` → `100%`.
- [ ] **8.2 Halaman `login`:** Latar `bg-ambient.jpg` tampil bersih, `logo-512.png` tampil tajam tanpa halo putih, tab **Masuk / Daftar Baru** berganti warna emas saat diklik, input fokus menampilkan focus ring emas, tombol 3D emas terangkat saat hover dan menekan saat diklik.
- [ ] **8.3 Halaman `charselect`:** Latar `bg-ambient.jpg` + `logo-128.png` tampil rapi, 3 kartu slot karakter terbaca jelas, tombol **Mainkan Karakter** & **+ Buat Karakter Baru** serta formulir **Buat Karakter Baru** (input, dropdown jenis kelamin gelap terbaca, pemilih skin) berfungsi penuh.
- [ ] **8.4 Halaman `hud` & `/hudsettings`:** HUD transparan di atas dunia game dengan `logo-128.png`, nama server & nominal uang terbaca tajam, ring kesehatan/armor/lapar/haus/stres sinkron, speedometer terbaca saat naik kendaraan, dan menu `/hudsettings` terbuka dengan tema navy-emas tanpa lag.
- [ ] **8.5 Halaman `inventory` (`/tas`):** Panel utama kaca 3D tampil rapi dengan `logo-128.png`, seluruh 20 slot item (`Air Mineral`, `Nasi Goreng`, `Kotak P3K`, `Rompi Anti Peluru`) tampil tanpa gambar rusak, klik pilih slot menyorot emas, klik 2x / tombol **Pakai Item** & **Buang Item** serta hotbar slot 1–5 berfungsi.
- [ ] **8.6 Halaman `credits` (`/credits`):** Kartu kaca 3D + efek tilt tampil rapi di atas `bg-ambient.jpg`, daftar atribusi (termasuk ASYRAFI STUDIOS, Asyrafi Community, yaroph, Barlow Condensed & Inter OFL, open.mp/omp-cef) terbaca jelas, dan tombol **Tutup (ESC)** / tombol `ESC` menutup halaman.
- [ ] **8.7 Tipografi Lokal (Tanpa CDN):** Pastikan judul/tombol memakai **Barlow Condensed** (tegas/condensed) dan teks isi memakai **Inter** (bukan fallback Times/Arial) di seluruh halaman, termasuk saat koneksi internet diputus.
- [ ] **8.8 Kinerja & FPS:** Pantau FPS saat bermain dengan **HUD aktif terus-menerus** dan saat **Inventory (`/tas`) dibuka** — tidak terjadi drop FPS signifikan, tidak ada animasi berdenyut terus-menerus pada HUD, dan tidak ada efek blur pada 20 slot inventory.
- [ ] **8.9 Tidak Ada Gambar Rusak & Alur End-to-End Tetap Utuh:** Pastikan tidak ada ikon gambar rusak (broken image) di seluruh 6 halaman, dan alur penuh **`loading` → `login` → `charselect` → spawn + `HUD` → `/tas` (`inventory`) → `/credits`** berjalan mulus tanpa error di `server/log.txt` maupun `errors.log`.

---

## Catatan Hasil Uji (Diisi Pemilik Setelah Selesai)
- **Tanggal Uji:** `____-__-__`
- **Status Akhir M1:** `[ ] LULUS` / `[ ] GAGAL (lampirkan server/log.txt & bagian yang gagal)`
- **Status Uji Visual Tema CEF (Bagian 8):** `[ ] LULUS` / `[ ] PERLU PERBAIKAN`
- **Temuan / Bug:** *(isi jika ada)*
