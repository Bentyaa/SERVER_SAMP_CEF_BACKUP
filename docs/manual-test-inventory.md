# Panduan Uji Manual In-Game — Irisan 2: Inventory Lanjutan, Drop/Pickup, Storage Terpadu & Warung CEF

- **Branch:** `port-inventory`
- **Referensi Desain:** [docs/port/INVENTORY.md](file:///d:/SERVER_SAMP_CEF/docs/port/INVENTORY.md), [server/sql/003b_inventory_storage_shop.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003b_inventory_storage_shop.sql)
- **Prinsip Pengujian:**
  - Seluruh query verifikasi di dokumen ini dijalankan menggunakan akun **`sampuser`** (bukan `root`).
  - Lakukan **Snapshot Awal (§0.3)** tepat sebelum menjalankan `I-01`, catat mutasi terotorisasi selama sesi uji (`shop_buy`, `giveitem`, `inv:use`, `expired`, `clearinv`), lalu jalankan **Ceklis Rekonsiliasi Akhir (§6)** setelah semua kasus selesai.
  - Tandai `[x]` pada setiap kasus yang lulus. Jika ada yang gagal, catat langkah, tangkapan layar, `server/log.txt`, `server/logs/errors.log`, dan hasil query `SELECT`.

---

## 0. Persiapan & Snapshot Awal (Wajib Sebelum Mulai)

### 0.1 Prasyarat Startup
- `[ ]` Migrasi `003b_inventory_storage_shop.sql` sudah dijalankan dua kali sebagai `root` dan terverifikasi (`item_count=8`, `storage_count=2`, `shop_count=3`, `shop_item_count=13`).
- `[ ]` `node ui/scripts/build.mjs` lulus (`55` file, `8` keep eksplisit, `0` path hilang, `0` peringatan dinamis) dan `main.pwn` terkompilasi **0 error / 0 warning**.
- `[ ]` Jalankan `omp-server.exe`, pastikan pada `server/log.txt` tampak:
  - `[ECON][DB] Terhubung gEconDbHandle (handle=2, main=1, MULTI_STATEMENTS=1, POOL_SIZE=1, user=sampuser, db=samp_cef_rp).`
  - `[ECON][TEST] Econ_BuildShopGrantQuery C.4 self-test: LULUS (14 lulus, 0 gagal).`
  - `[ECON][DB] Verifikasi MULTI_STATEMENTS gEconDbHandle: LULUS (rs=2, ok=1).`
  - `[INV][CAT] Katalog item dimuat dari MariaDB (8 item).`
  - `[INV][STORAGE] Dimuat 2 titik loker stasioner dari MariaDB.`
  - `[INV][SHOP] Dimuat 3 titik warung/toko dari MariaDB.`
  - `[INV][SHOP] Dimuat 13 produk warung/toko dari MariaDB.`
  - `[INV][DROP] Dimuat ... drop aktif dari MariaDB (berdasarkan expires_at > NOW()).`
- `[ ]` `server/logs/errors.log` dan `server/logs/warnings.log` berukuran `0` byte.
- `[ ]` Siapkan 2 klien/akun uji:
  - **Klien A (`<CHAR_A>`):** Admin Lv 4+ (uji transaksi + `/beriitem`, `/clearinv`, `/gotoshop`, `/gotostorage`, `/addshop`, `/txstats`).
  - **Klien B (`<CHAR_B>`):** Pemain biasa Lv 0 (uji balapan pickup, balapan loker bersama, balapan stok warung, batas hak admin).

### 0.2 Koneksi Verifikasi SQL (`sampuser`)
```powershell
& "C:\xampp\mysql\bin\mysql.exe" -u sampuser -p --default-character-set=utf8mb4 samp_cef_rp
```

### 0.3 Snapshot Awal (Item di Seluruh Wadah + Saldo Uang)
Jalankan **sebelum `I-01`** dan simpan tabel hasilnya:

```sql
-- 1. Snapshot total jumlah setiap item di SEMUA wadah (tas + tanah + loker)
SELECT i.id AS item_id,
       i.code,
       COALESCE(inv.qty, 0) AS qty_in_bags,
       COALESCE(drp.qty, 0) AS qty_on_ground,
       COALESCE(stg.qty, 0) AS qty_in_storages,
       COALESCE(inv.qty, 0) + COALESCE(drp.qty, 0) + COALESCE(stg.qty, 0) AS start_total_qty
  FROM items i
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM character_inventory GROUP BY item_id) inv ON inv.item_id = i.id
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM dropped_items WHERE expires_at > NOW() GROUP BY item_id) drp ON drp.item_id = i.id
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM storage_items GROUP BY item_id) stg ON stg.item_id = i.id
 ORDER BY i.id ASC;

-- 2. Snapshot total uang, stok toko, dan penanda ID log awal
SELECT COALESCE(SUM(cash), 0) AS start_sum_cash,
       COALESCE(SUM(bank), 0) AS start_sum_bank,
       COALESCE(SUM(cash + bank), 0) AS start_sum_money,
       COALESCE((SELECT MAX(id) FROM bank_transactions), 0) AS start_btx_id,
       COALESCE((SELECT MAX(id) FROM audit_logs), 0) AS start_audit_id
  FROM characters;

SELECT id, shop_id, item_id, price, stock FROM shop_items ORDER BY id ASC;
```

- `[ ]` `START_SUM_MONEY` = `____________`, `START_BTX_ID` = `______`, `START_AUDIT_ID` = `______`
- `[ ]` `START_TOTAL_QTY` per item 1..8 tercatat.

---

## 1. Kasus Uji Katalog, Pakai & Operasi Slot Tas (`I-01` s.d. `I-04`)

### I-01 — Katalog Dinamis dari DB & Ikon Item 1–8
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A beri item 1..8 secukupnya (`/beriitem <A> 5 1`, `/beriitem <A> 6 1`, `/beriitem <A> 7 1`, `/beriitem <A> 8 1`).
  2. Buka `/tas`, klik masing-masing item 1..8.
- **Hasil Diharapkan:**
  - Seluruh 8 ikon tampil jernih (`water.png`, `burger.png`, `medikit.png`, `armour.png`, `sprunk.png`, `burger_chicken.png`, `bandage.png`, `advancedkit.png`) tanpa gambar pecah.
  - Deskripsi & berat sinkron persis dengan DB (`Air Mineral: +5 HP, +35 Haus`, `Nasi Goreng: +10 HP, +40 Lapar`, `Kotak Perkakas: 1500g`).
  - Latar belakang belakang panel tetap transparan penuh (dunia GTA terlihat).
- **Query Verifikasi:**
  ```sql
  SELECT id, code, display_name, weight_gram, max_stack, icon_file, description FROM items ORDER BY id ASC;
  ```

### I-02 — Pakai Item Atomik (`inv:use`)
- **Status:** `[ ]`
- **Langkah:**
  1. Turunkan HP/lapar/haus Klien A (`/sethp <A> 60`, `/setneeds <A> 50 50 20`).
  2. Buka `/tas`, pakai `1x Air Mineral` dan `1x Nasi Goreng` (klik tombol **Pakai Item** atau klik 2x slot).
  3. Coba pakai `Kotak Perkakas` (item tanpa efek konsumsi).
- **Hasil Diharapkan:**
  - HP, Lapar, Haus, Stres di HUD naik sesuai katalog DB; jumlah di tas berkurang 1.
  - Memakai `Kotak Perkakas` ditolak dengan pesan jujur dan jumlahnya tidak berkurang.
- **Query Verifikasi:**
  ```sql
  SELECT slot, item_id, quantity FROM character_inventory WHERE character_id = <CHAR_A> ORDER BY slot ASC;
  ```

### I-03 — Pindah, Tumpuk, Tukar & Pisah Slot (`inv:move`)
- **Status:** `[ ]`
- **Langkah:**
  1. Pastikan Klien A memiliki `4x Air Mineral` di slot 1 dan `2x Nasi Goreng` di slot 2.
  2. Gunakan tombol **Pindah / Pisah** dengan jumlah `2` untuk memisah `Air Mineral` ke slot kosong (mis. slot 6) -> hasil `2 + 2`.
  3. Seret (drag-and-drop) `2x Air Mineral` dari slot 6 kembali ke slot 1 -> menumpuk kembali jadi `4`.
  4. Seret seluruh stack slot 1 (`4x Air Mineral`) ke slot 2 (`2x Nasi Goreng`) -> bertukar penuh.
- **Hasil Diharapkan:**
  - Seluruh 4 operasi berhasil, `SUM(quantity)` per `item_id` tidak berubah sebelum & sesudah, UI memuat hasil `SELECT` pasca-commit.
- **Query Verifikasi:**
  ```sql
  SELECT item_id, SUM(quantity) AS total_qty FROM character_inventory WHERE character_id = <CHAR_A> GROUP BY item_id;
  ```

### I-04 — Anti-Duplikasi Drag / Klik Cepat
- **Status:** `[ ]`
- **Langkah:**
  1. Klik cepat 5x tombol **Pakai Item** atau **Buang ke Tanah** atau seret cepat slot yang sama beruntun.
- **Hasil Diharapkan:**
  - Hanya permintaan pertama yang dieksekusi; sisanya ditolak oleh busy-lock UI / `pInvTxBusy` / cooldown server.
  - Tidak ada item ganda maupun pengurangan berlebih.

---

## 2. Kasus Uji Drop, Pickup, Expiry, Anti-Tertukar & Restart (`I-05`..`I-09`, `I-18`..`I-22`)

### I-05 — Drop Item ke Tanah (`inv:drop`)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A membuka `/tas`, memilih slot berisi `4x Air Mineral`, isi jumlah `2`, klik **Buang ke Tanah**.
- **Hasil Diharapkan:**
  - Slot di tas berkurang menjadi `2`.
  - Muncul objek model `1484` + 3D Text Label di depan Klien A dan entri di daftar **SEKITAR (`<= 2.5m`)**.
  - Baris baru muncul di `dropped_items` dengan `expires_at` bertipe `DATETIME` (+30 menit waktu DB) dan 1 baris `audit_logs` (`inventory / drop`).
- **Query Verifikasi:**
  ```sql
  SELECT id, item_id, quantity, dropped_by_char_id, expires_at, created_at,
         TIMESTAMPDIFF(MINUTE, created_at, expires_at) AS ttl_min
    FROM dropped_items ORDER BY id DESC LIMIT 5;
  SELECT id, action, actor_char_id, summary FROM audit_logs WHERE category='inventory' ORDER BY id DESC LIMIT 5;
  ```

### I-06 — Disconnect Tepat Saat Drop
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A klik **Buang ke Tanah** lalu segera `/q` secepat mungkin.
  2. Login kembali dengan karakter A dan periksa tas serta posisi tanah.
- **Hasil Diharapkan:**
  - Total item (tas + `dropped_items`) tetap konstan (commit penuh = tas berkurang & objek ada di tanah; atau batal penuh = tas utuh & 0 baris `dropped_items`). **0 duplikasi, 0 kehilangan.**

### I-07 — Anti-Race 2 Pemain Pickup Item Sama
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A dan Klien B berdiri berdampingan di depan 1 `dropped_items` yang sama (`<= 2.5m`).
  2. Keduanya mengetik `/ambil` (atau klik tombol **Ambil** di tab Sekitar) secara bersamaan.
- **Hasil Diharapkan:**
  - Tepat **1** pemain berhasil menerima item + toast sukses; pemain lainnya mendapat pesan *"Item sudah diambil pemain lain atau telah kedaluwarsa."*
  - Objek dan 3D label lenyap; `dropped_items` untuk `id` tersebut `0` baris; total kuantitas item tidak bertambah.
- **Query Verifikasi:**
  ```sql
  SELECT id, item_id, quantity FROM dropped_items WHERE id = <DROP_ID>;
  SELECT character_id, slot, item_id, quantity FROM character_inventory
   WHERE character_id IN (<CHAR_A>, <CHAR_B>) ORDER BY character_id, slot;
  ```

### I-08 — Pickup Saat Tas Penuh / Kelebihan Berat
- **Status:** `[ ]`
- **Langkah:**
  1. Isi tas Klien B mendekati `20,00 kg` (mis. beri `7x Rompi Anti Peluru` = `17,5 kg` + `1x Kotak Perkakas` = `19,0 kg` + `1x Kotak Perkakas` di tanah `1,5 kg` -> total `20,5 kg > 20 kg`).
  2. Klien B ketik `/ambil`.
- **Hasil Diharapkan:**
  - Ditolak dengan pesan *"Tas Anda terlalu berat (batas 20,00 kg)."*
  - Objek tetap di tanah dan tetap bisa diambil pemain lain (`dropClaiming` tidak nyangkut); **tidak muncul toast palsu**.

### I-09 — Kedaluwarsa Drop Berbasis Satu Sumber Waktu DB (`DATETIME`)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A drop `1x Perban Medis`, catat `<DROP_ID>`.
  2. Percepat uji expiry via `sampuser` (`UPDATE dropped_items SET expires_at = DATE_SUB(NOW(), INTERVAL 1 MINUTE) WHERE id = <DROP_ID>;`).
  3. Coba `/ambil` sebelum timer 60 detik berjalan -> harus ditolak (`expires_at > @now_ts` gagal).
  4. Tunggu maksimal 60 detik (timer pembersihan DB).
- **Hasil Diharapkan:**
  - Objek & 3D label hilang otomatis dan baris `dropped_items` terhapus oleh timer berbasis waktu DB.
- **Query Verifikasi:**
  ```sql
  SELECT COUNT(*) AS remaining FROM dropped_items WHERE id = <DROP_ID>;
  ```

### I-18 — Pickup ke Slot Berisi Item Berbeda (Anti-Tertukar)
- **Status:** `[ ]`
- **Langkah:**
  1. Kondisi terverifikasi otomatis pada smoke test runtime (`T3a PASS`), dan dapat direproduksi in-game: ketika Klien B sedang login dengan slot `0` kosong, ubah/isi slot `0` di DB dengan item berbeda sebelum pickup dieksekusi (atau uji lewat `inv_smoke`).
- **Hasil Diharapkan:**
  - SQL menolak (`@ok = 0, reason = 3`), **tidak menambah qty ke item berbeda**, item tetap di tanah, UI Klien B memuat ulang isi tas otoritatif dari DB.

### I-19 — Pickup Saat Target Stack Penuh
- **Status:** `[ ]`
- **Langkah:**
  1. Isi seluruh 20 slot Klien B, dengan slot 0 berisi `9x Air Mineral` (`max_stack = 10`) dan 19 slot lain terisi item lain.
  2. Jatuhkan `2x Air Mineral` di depan Klien B (`9 + 2 = 11 > 10`), lalu Klien B coba `/ambil`.
- **Hasil Diharapkan:**
  - Ditolak (`Tas penuh atau tumpukan slot sudah maksimal`), item tetap di tanah, slot 0 tetap `9x Air Mineral` (tidak overflow melebihi `max_stack` atau `32767`).

### I-20 — Drop dengan Cache Usang (Slot Sudah Berubah)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A membuka `/tas` (tampilan menampilkan `Air Mineral` di slot 1).
  2. Admin lain menjalankan `/clearinv <A>` (atau perubahan slot terjadi) sebelum Klien A sempat menekan **Buang ke Tanah** pada slot 1.
- **Hasil Diharapkan:**
  - Klausa `WHERE item_id = %d AND quantity >= %d` gagal (`@ok = 0`), 0 baris `dropped_items` terbuat, 0 objek muncul, dan UI Klien A segera memuat ulang tas terbaru dari DB.

### I-21 — Spam Drop Sampai Batas Per Pemain (`10` Drop Aktif)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A membawa `11x Air Mineral` (atau 11 item kecil), lalu menjatuhkan `1x` secara berulang sebanyak 11 kali.
- **Hasil Diharapkan:**
  - Drop ke-1 s.d. ke-10 berhasil (10 baris aktif di `dropped_items`).
  - Drop ke-11 **ditolak** dengan pesan batas maksimum 10 item aktif di tanah; sisa 1 item tetap utuh di tas.
- **Query Verifikasi:**
  ```sql
  SELECT COUNT(*) AS active_drops_char_a
    FROM dropped_items
   WHERE dropped_by_char_id = <CHAR_A> AND expires_at > NOW();
  ```

### I-22 — Restart Server dengan Drop Aktif
- **Status:** `[ ]`
- **Langkah:**
  1. Pastikan ada minimal 2 drop aktif (`expires_at > NOW()`) di depan Unity Station, dan 1 baris drop kedaluwarsa (`expires_at <= NOW()`).
  2. Hentikan lalu nyalakan kembali `omp-server.exe`.
  3. Masuk kembali dengan Klien A dan dekati titik drop.
- **Hasil Diharapkan:**
  - Log startup menampilkan `[INV][DROP] Dimuat 2 drop aktif dari MariaDB (berdasarkan expires_at > NOW()).`
  - 1 drop kedaluwarsa terhapus otomatis saat startup; 2 drop aktif muncul kembali sebagai objek Streamer + 3D label dan dapat diambil lewat `/ambil`.

---

## 3. Kasus Uji Penyimpanan Terpadu (`I-10` s.d. `I-12`)

### I-10 — Simpan & Ambil Loker Bersama & Pribadi (`/loker`, `/loker pribadi`)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A teleport ke Loker #1 (`/gotostorage 1`), ketik `/loker`.
  2. Pindah ke tab **Detail & Sekitar**, pilih `Nasi Goreng`, isi jumlah `2`, klik **Simpan ke Loker**.
  3. Relog (atau restart server), buka `/loker` kembali, pindah ke tab **Loker / Storage**, pilih slot loker lalu klik **Ambil ke Tas** (`1x`).
  4. Uji `/loker pribadi` -> simpan `1x Perban Medis`, lalu verifikasi Klien B yang mengetik `/loker pribadi` di titik yang sama **tidak melihat** isi loker pribadi A.
- **Hasil Diharapkan:**
  - Isi `storage_items` persisten pasca-relog, isolasi `personal_locker` (`owner_id = charId`) terjaga, `audit_logs` mencatat `storage_deposit` & `storage_withdraw`.
- **Query Verifikasi:**
  ```sql
  SELECT id, owner_type, owner_id, label, max_slots, max_weight_gram FROM storages ORDER BY id ASC;
  SELECT storage_id, slot, item_id, quantity FROM storage_items ORDER BY storage_id, slot;
  ```

### I-11 — 2 Pemain Akses `shared_locker` Bersamaan
- **Status:** `[ ]`
- **Langkah:**
  1. Simpan tepat `1x Kotak P3K` di Loker Bersama #1 (`/gotostorage 1`).
  2. Klien A dan Klien B sama-sama membuka `/loker`, memilih slot `Kotak P3K` tersebut, lalu klik **Ambil ke Tas** bersamaan.
- **Hasil Diharapkan:**
  - Tepat **1** pemain menerima `Kotak P3K`; pemain lain mendapat pesan *"Item di loker sudah diambil pemain lain atau berubah."*
  - Tampilan grid loker **kedua pemain** langsung ter-refresh otomatis via broadcast `inv:storage_sync`.

### I-12 — Batas Berat Akumulatif Storage
- **Status:** `[ ]`
- **Langkah:**
  1. Cek batas `max_weight_gram` loker (`50.000 g = 50 kg`), atau sementara turunkan loker uji khusus (admin `/addstorage shared UjiBerat`) lalu coba simpan item hingga melebihi batas berat akumulatif.
- **Hasil Diharapkan:**
  - Ditolak dengan pesan *"Kapasitas berat loker penuh."* (validasi akumulatif, bukan jumlah slot saja), 0 perubahan di DB.

---

## 4. Kasus Uji Warung/Toko CEF & 1-Transaksi `Econ_ChargeWithGrant` (`I-13` s.d. `I-17`)

### I-13 — Beli di Warung Pakai Tunai & Bank (`Econ_ChargeWithGrant`)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A pergi ke Warung #1 (`/gotoshop 1`), ketik `/warung`.
  2. Pilih **Air Mineral** (`$25`), jumlah `2`, metode **Bayar Tunai** -> klik **Beli**.
  3. Pergi ke Apotek #3 (`/gotoshop 3`), buka `/warung`, pilih **Kotak P3K** (`$250`), jumlah `1`, metode **Bayar Bank** -> klik **Beli**.
- **Hasil Diharapkan:**
  - Saldo Tunai berkurang `$50` & Saldo Bank berkurang `$250` di UI Warung, HUD CEF, dan HUD GTA.
  - Barang langsung masuk ke `character_inventory`; muncul 2 baris baru di `bank_transactions` (`tx_type = 'shop_buy'`) dan 2 baris di `audit_logs` (`economy / shop_buy`).
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT id, tx_type, wallet, owner_char_id, amount, balance_after, counterparty_name, note
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 4;
  SELECT slot, item_id, quantity FROM character_inventory WHERE character_id = <CHAR_A> ORDER BY slot ASC;
  ```

### I-14 — Disconnect Tepat Saat Pembelian Warung
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A membuka `/warung`, klik **Beli** pada `1x Nasi Goreng` (`$45`), lalu segera `/q`.
  2. Login ulang dan cek saldo serta isi tas.
- **Hasil Diharapkan:**
  - Karena seluruh operasi berjalan dalam **1 transaksi InnoDB atomik**, saat login ulang kondisi 100% konsisten: uang terpotong `$45` **dan** `Nasi Goreng` bertambah `1` (atau keduanya batal). Tidak ada uang hilang tanpa barang.

### I-15 — Pembelian Invalid (Saldo Kurang / Input Invalid / Tas Penuh)
- **Status:** `[ ]`
- **Langkah:**
  1. Set tunai Klien B menjadi `$10` (`/setmoney <B> 10`), coba beli `Air Mineral` (`$25`) lewat Tunai.
  2. Coba ubah input jumlah ke `0`, `-5`, `25`.
  3. Penuhi berat tas Klien B mendekati `20 kg`, lalu coba beli `Rompi Anti Peluru` (`2.500 g`) via Bank (saldo cukup).
- **Hasil Diharapkan:**
  - Semua ditolak jujur; **saldo Tunai & Bank 100% utuh** (0 uang terpotong, 0 baris `bank_transactions`, 0 refund diperlukan).

### I-16 — Kegagalan di Tengah Batch Pembelian Warung (Terverifikasi Runtime + Audit)
- **Status:** `[ ]`
- **Verifikasi:**
  - Sudah dibuktikan pada smoke test runtime Tahap B (`T7a PASS`: error paksa sesudah `UPDATE cash` sebelum `COMMIT` menghasilkan `actual_rs=7 < 24` -> `ROLLBACK` -> `cash=4950` utuh & `btx_cnt=2` tanpa ledger tambahan) dan self-test `Econ_BuildShopGrantQuery` C.4 (`14 lulus, 0 gagal`) pada log startup.
  - Periksa log startup `server/log.txt` memuat `[ECON][TEST] Econ_BuildShopGrantQuery C.4 self-test: LULUS (14 lulus, 0 gagal).`

### I-17 — Pembelian Saat Stok Habis Tepat Saat Commit (2 Pemain Berebut Stok = 1)
- **Status:** `[ ]`
- **Langkah:**
  1. Set stok `Kotak Perkakas` di Warung #1 (`shop_items.id = 6`) menjadi `1` via `sampuser`:
     `UPDATE shop_items SET stock = 1 WHERE id = 6;` lalu restart atau uji setelah stok tersisa 1 dari pembelian sebelumnya.
  2. Klien A dan Klien B sama-sama membuka `/warung` di Warung #1, memilih `Kotak Perkakas` (`qty = 1`), lalu klik **Beli** secara bersamaan.
- **Hasil Diharapkan:**
  - Tepat **1** pemain sukses (`stock -> 0`, uang berkurang `$350`, dapat `1x Kotak Perkakas`, 1 baris `bank_transactions`).
  - Pemain lainnya mendapat pesan *"Stok produk baru saja habis dibeli pemain lain. Uang Anda utuh."*, **saldo tidak terpotong**, 0 baris `bank_transactions` baru, dan katalog warung langsung menampilkan `Stok: 0`.
- **Query Verifikasi:**
  ```sql
  SELECT id, shop_id, item_id, stock FROM shop_items WHERE id = 6;
  SELECT id, name, cash, bank FROM characters WHERE id IN (<CHAR_A>, <CHAR_B>);
  ```

---

## 5. Kasus Uji Keamanan, Jarak, Hak `sampuser` & Diagnostik (`I-23` s.d. `I-25`)

### I-23 — Bypass Jarak `> 2.5m`, Interior/VW & Knockdown
- **Status:** `[ ]`
- **Langkah:**
  1. Buka `/loker` atau `/warung`, lalu menjauh `> 2.5m` (atau admin men-teleport pemain menjauh / menjatuhkan pingsan `/sethp <target> 1`).
- **Hasil Diharapkan:**
  - Dalam `<= 500 ms`, server otomatis menutup browser loker/warung dengan pesan peringatan; tidak ada aksi yang bisa dikirim dari jarak jauh.

### I-24 — SQLi, XSS & Format-String pada Label Toko / Loker
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A (Admin Lv 4+) menjalankan:
     `/addshop warung <script>alert(1)</script>`
     `/addstorage shared '; DROP TABLE items; --`
  2. Buka warung dan loker baru tersebut, lalu hapus lagi dengan `/delshop <id>` dan `/delstorage <id>`.
- **Hasil Diharapkan:**
  - Karakter `<`, `>`, `|`, `~` disanitasi; teks dirender literal via `textContent` (tidak ada popup/eksekusi HTML); tabel `items` tetap utuh (`8` baris).

### I-25 — Hak Minimal `sampuser` & Diagnostik `/txstats`
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A (Admin Lv 4+) mengetik `/txstats`; Klien B (Lv 0) mengetik `/txstats`, `/beriitem`, `/clearinv`, `/addshop`, `/addstorage`.
  2. Melalui CLI `mysql -u sampuser -p samp_cef_rp`, coba DDL:
     ```sql
     CREATE TABLE should_fail_inv (id INT);
     ALTER TABLE items ADD COLUMN should_fail INT;
     DROP TABLE dropped_items;
     ```
- **Hasil Diharapkan:**
  - `/txstats` menampilkan metrik total transaksi, jumlah slow query (`>=150ms`), `max_lat`, `cur_q`, `max_q`, dan bucket latensi untuk Admin Lv 4+; seluruh perintah admin ditolak untuk Klien B.
  - Seluruh perintah DDL `sampuser` ditolak dengan `ERROR 1142 (42000)`.

---

## 6. Ceklis Rekonsiliasi Akhir (Item, Uang & Deteksi Baris Yatim)

Jalankan seluruh query di bawah via **`sampuser`** setelah `I-01` s.d. `I-25` selesai:

### 6.1 Rekonsiliasi Kuantitas Item Lintas Semua Wadah
```sql
-- Bandingkan `end_total_qty` terhadap `start_total_qty` dari Snapshot §0.3!
SELECT i.id AS item_id,
       i.code,
       COALESCE(inv.qty, 0) AS qty_in_bags,
       COALESCE(drp.qty, 0) AS qty_on_ground,
       COALESCE(stg.qty, 0) AS qty_in_storages,
       COALESCE(inv.qty, 0) + COALESCE(drp.qty, 0) + COALESCE(stg.qty, 0) AS end_total_qty
  FROM items i
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM character_inventory GROUP BY item_id) inv ON inv.item_id = i.id
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM dropped_items WHERE expires_at > NOW() GROUP BY item_id) drp ON drp.item_id = i.id
  LEFT JOIN (SELECT item_id, SUM(quantity) AS qty FROM storage_items GROUP BY item_id) stg ON stg.item_id = i.id
 ORDER BY i.id ASC;

-- Ringkasan seluruh mutasi item & admin yang tercatat di audit_logs selama sesi uji
SELECT category, action, COUNT(*) AS event_count
  FROM audit_logs
 WHERE id > <START_AUDIT_ID>
 GROUP BY category, action
 ORDER BY category, action;
```
**Rumus Verifikasi per `item_id`:**
`end_total_qty - start_total_qty == (+beli_warung + admin_beriitem) - (dipakai_inv_use + drop_kedaluwarsa + admin_clearinv)`
- `[ ]` Selisih item tak tercatat = **`0`** untuk semua `item_id = 1..8` (tidak ada duplikasi dari move/drop/pickup/storage/warung).

### 6.2 Rekonsiliasi Uang Ekonomi (`bank_transactions` vs `characters`)
```sql
SELECT COALESCE(SUM(cash + bank), 0) AS end_sum_money,
       COALESCE(SUM(cash + bank), 0) - <START_SUM_MONEY> AS actual_money_delta,
       COALESCE((
           SELECT SUM(
               CASE
                   WHEN tx_type IN ('payday') OR (tx_type = 'admin_adjust' AND to_char_id IS NOT NULL) THEN CAST(amount AS SIGNED)
                   WHEN tx_type IN ('shop_buy', 'charge') OR (tx_type = 'admin_adjust' AND from_char_id IS NOT NULL) THEN -CAST(amount AS SIGNED)
                   ELSE 0
               END
           )
           FROM bank_transactions
           WHERE id > <START_BTX_ID>
       ), 0) AS expected_money_delta
  FROM characters;
```
- `[ ]` `actual_money_delta - expected_money_delta` = **`0`**!

### 6.3 Deteksi Baris Yatim `storages` (C.3) & Kebersihan Log
```sql
-- Harus 0 baris yatim personal_locker
SELECT s.id, s.owner_id, s.label
  FROM storages s
  LEFT JOIN characters c ON c.id = s.owner_id
 WHERE s.owner_type = 'personal_locker' AND c.id IS NULL;

-- Harus 0 baris bertipe masa depan (sebelum Irisan 3/4/6)
SELECT id, owner_type, owner_id, label
  FROM storages
 WHERE owner_type IN ('vehicle', 'property', 'faction');
```
- `[ ]` Kedua query deteksi baris yatim mengembalikan `0` baris.
- `[ ]` `server/logs/errors.log` dan `server/logs/warnings.log` tetap `0` byte.
