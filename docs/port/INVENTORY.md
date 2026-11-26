# Desain Irisan 2 (M2b) — Inventory Lanjutan, Drop/Pickup, Storage Terpadu & Warung/Toko CEF

- **Branch:** `port-inventory` (bercabang dari `main` `0abe792`, tag `economy-verified`)
- **Status:** **TAHAP A (Desain Saja — Belum Ada SQL Migrasi maupun Kode)**
- **Referensi Arsitektur:** [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), [ECONOMY.md](file:///d:/SERVER_SAMP_CEF/docs/port/ECONOMY.md), [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql), [inventory_system.inc](file:///d:/SERVER_SAMP_CEF/server/src/inventory/inventory_system.inc), [economy_api.inc](file:///d:/SERVER_SAMP_CEF/server/src/economy/economy_api.inc), [assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json)
- **Prinsip Wajib:**
  - **Tulis ulang bersih** (mengacu pola fitur di `docs/HOPE-AUDIT.md`, **tanpa** menyalin kode lama, tanpa `YSI\y_hooks`, tanpa `easyDialog`, tanpa `mysql_query` sinkron).
  - **Seluruh nilai uang & berat bertipe integer bulat** (`price INT UNSIGNED`, `weight_gram INT UNSIGNED` — tanpa `FLOAT`/`DOUBLE`).
  - **Keterkaitan ketat dengan API Ekonomi:** seluruh pembelian/penjualan di warung/toko **WAJIB** memotong/mengredit uang melalui **`Econ_Charge` / `Econ_Credit`** ([economy_api.inc](file:///d:/SERVER_SAMP_CEF/server/src/economy/economy_api.inc)). Barang **HANYA** diberikan di dalam callback setelah commit uang sukses (`ok == true`), dan tetap dieksekusi memakai `charId` walau pemain offline.
  - **Anti-duplikasi & anti-race:** seluruh perpindahan item lintas wadah (tas <-> tas, tas -> tanah, tanah -> tas, tas <-> storage) dilakukan dalam **1 transaksi InnoDB atomik** dengan `FOR UPDATE`, `ROLLBACK; START TRANSACTION;`, konstanta jumlah result set `INV_RS_*` + `Econ_AssertResultSet`, **hanya `%d` dan `%e`** (0 `%s`), dan **0 `mysql_query` sinkron**.
  - **UI Tema 3D Glass Opsi A:** latar halaman in-game transparan penuh, maks **1 lapisan `backdrop-filter`** per layar (`0` blur di seluruh slot/kartu/daftar), **0 `innerHTML`** untuk data server (murni `textContent`).

---

## 0. Tujuan Irisan 2 & Masalah Server Lama / M1 yang Diselesaikan

| Sumber Masalah | Akar Masalah Sebelumnya | Solusi pada Irisan 2 (`M2b`) |
| :--- | :--- | :--- |
| Technical debt M1 (`PROJECT_STATUS.md`) | Katalog item hardcoded ganda di `Inv_InitCatalogDefaults()` & `001_init.sql`; deskripsi item di `inventory.js:10-11` tidak sinkron dengan efek M1. | Katalog `items` dimuat dinamis dari MariaDB saat `OnGameModeInit` dan disinkronkan ke UI CEF (`inv:catalog`); 1 sumber kebenaran tunggal. |
| Bug duplikasi storage lama (`HOPE-AUDIT.md §5.4`) | `cmds_hooks.inc:195-216` mencampur `mysql_tquery` + `mysql_query` sinkron tanpa transaksi; disconnect/crash menggandakan item. | Transaksi InnoDB atomik (`START TRANSACTION ... FOR UPDATE ... COMMIT`) + lock `pInvTxBusy` + sinkronisasi memori dari `SELECT` pasca-commit. |
| Bug kapasitas bagasi lama (`HOPE-AUDIT.md §5.3`) | Hanya mengecek `pVehCapacity >= 30`, bukan akumulatif `current + (weight * qty) <= max`. | Validasi kapasitas berat (`weight_gram`) & jumlah slot dilakukan secara akumulatif di Pawn dan diverifikasi ulang di dalam transaksi SQL. |
| Bug urutan `PickupItem` lama (`HOPE-AUDIT.md §5.4`) | Menampilkan `"Received Nx"` sebelum cek inventory penuh (`id == -1`) dan tidak aman terhadap 2 pemain mengambil item bersamaan. | Kunci baris `dropped_items FOR UPDATE` + `DELETE` bersyarat (`ROW_COUNT() = 1`); notifikasi & penghapusan objek streamer **hanya** pasca-commit `@ok = 1`. |
| Duplikasi 16 tabel brankas lama (`HOPE-AUDIT.md §3.1`) | Tabel terpisah untuk rumah, rusun, gudang, bagasi, dan 7 brankas faksi. | **2 tabel terpadu (`storages` & `storage_items`)** yang langsung siap dipakai ulang oleh Kendaraan (Irisan 3), Properti (Irisan 4), dan Faksi (Irisan 6). |

---

## 1. Skema Database Migrasi `003b` *(Rancangan — Belum Ditulis ke File SQL)*

> **Catatan Eksekusi & Idempotensi:** Nantinya saat Tahap B disetujui, file `server/sql/003b_inventory_storage_shop.sql` dirancang idempotent untuk MariaDB `10.4.32` (`ADD COLUMN IF NOT EXISTS`, `CREATE TABLE IF NOT EXISTS`, seed `id` eksplisit + `ON DUPLICATE KEY UPDATE`, plus query verifikasi di akhir) dan **hanya dijalankan manual oleh pemilik sebagai `root`** setelah backup `mysqldump`.

### 1.0 Penyelarasan Tipe FK terhadap Skema Eksisting (`001`–`003a`)

| Referensi Skema Eksisting | Definisi Nyata | Pemakaian di `003b` |
| :--- | :--- | :--- |
| `users.id` ([001_init.sql:8](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L8)) | `INT UNSIGNED NOT NULL AUTO_INCREMENT` | `storages.created_by_user_id`, `shops.created_by_user_id` (`INT UNSIGNED NULL`, `ON DELETE SET NULL`) |
| `characters.id` ([001_init.sql:18](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L18)) | `INT UNSIGNED NOT NULL AUTO_INCREMENT` | `dropped_items.dropped_by_char_id` (`INT UNSIGNED NULL`, `ON DELETE SET NULL`), `character_inventory.character_id` |
| `items.id` ([001_init.sql:39](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L39)) | `INT UNSIGNED NOT NULL AUTO_INCREMENT` | `dropped_items.item_id`, `storage_items.item_id`, `shop_items.item_id` (`INT UNSIGNED NOT NULL`, `ON DELETE RESTRICT`) |
| `character_inventory` ([001_init.sql:49-57](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L49-L57)) | `PRIMARY KEY (character_id, slot)`, `slot TINYINT UNSIGNED`, `quantity SMALLINT UNSIGNED` | Dipertahankan utuh (0 perubahan struktur merusak); `storage_items` memakai tipe `slot`/`quantity` identik. |
| `audit_logs` ([002_m1_core_rp.sql:66-80](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L66-L80)) | `category VARCHAR(24)`, `action VARCHAR(48)`, `actor_*`/`target_* INT UNSIGNED NULL`, `summary VARCHAR(255)` | Seluruh mutasi item & warung dicatat memakai 7 kolom tersebut dengan `NULLIF(%d, 0)` (0 `%s`). |

### 1.1 Perluasan Tabel `items` (`InnoDB`, `utf8mb4_unicode_ci`)

| Urutan | Operasi Idempotent | Tipe & Batasan | Keterangan |
| :-: | :--- | :--- | :--- |
| 1 | `ADD COLUMN IF NOT EXISTS category` | `VARCHAR(24) NOT NULL DEFAULT 'consumable'` | Kategori (`consumable`, `medical`, `armor`, `tool`, `material`, `misc`) untuk filter UI & toko. |
| 2 | `ADD COLUMN IF NOT EXISTS weight_gram` | `INT UNSIGNED NOT NULL DEFAULT 250` | Berat per 1 unit dalam **gram** (integer bulat; tas pemain default maks `20.000` g = `20 kg`). |
| 3 | `ADD COLUMN IF NOT EXISTS icon_file` | `VARCHAR(64) NOT NULL DEFAULT ''` | Nama file ikon relatif (mis. `water.png`), wajib divalidasi whitelist & terdaftar di [ui/assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json). |
| 4 | `ADD COLUMN IF NOT EXISTS world_model` | `INT UNSIGNED NOT NULL DEFAULT 1279` | ID objek SA-MP saat item dijatuhkan ke tanah (default `1279` paket kecil). |
| 5 | `ADD COLUMN IF NOT EXISTS description` | `VARCHAR(128) NOT NULL DEFAULT ''` | Deskripsi efek item otoritatif (menggantikan teks hardcoded `inventory.js`). |
| 6 | `ADD COLUMN IF NOT EXISTS droppable` | `TINYINT UNSIGNED NOT NULL DEFAULT 1` | `1` = boleh di-drop ke tanah, `0` = item terikat karakter. |
| 7 | `ADD COLUMN IF NOT EXISTS storable` | `TINYINT UNSIGNED NOT NULL DEFAULT 1` | `1` = boleh disimpan ke `storages`, `0` = tidak boleh disimpan. |

- **Seed / Backfill Katalog Awal (`id` eksplisit + `ON DUPLICATE KEY UPDATE`):**
  - Memperbarui 4 item M1 (`1: water_bottle`, `2: fried_rice`, `3: medkit`, `4: kevlar_vest`) dengan `weight_gram`, `icon_file`, `world_model`, dan `description` yang sinkron persis dengan efek M1 (`+5 HP / +35 Haus`, `+10 HP / +40 Lapar`, `+50 HP`, `+50 Armour`).
  - Menambahkan 4 item awal warung/toko (`5: coffee_cup`, `6: sandwich`, `7: bandage`, `8: repair_kit`) memakai ikon yang sudah tersedia di `ui/src/pages/inventory/images/` (dan didaftarkan ke `ui/assets-keep.json` saat Tahap B agar `build.mjs` lulus tanpa bloat).

### 1.2 Tabel Baru: `dropped_items` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `BIGINT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `item_id` | `INT UNSIGNED` | NO | — | FK ke `items(id)` `ON DELETE RESTRICT` |
| `quantity` | `SMALLINT UNSIGNED` | NO | — | Jumlah unit (`1..max_stack`) |
| `dropped_by_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter yang menjatuhkan (FK `characters(id)` `ON DELETE SET NULL`) |
| `pos_x`, `pos_y`, `pos_z` | `FLOAT` | NO | — | Koordinat jatuh di dunia *(bukan uang/berat)* |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `expires_at` | `TIMESTAMP` | NO | — | Waktu kedaluwarsa (`NOW() + INTERVAL 30 MINUTE`) |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu jatuh |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `KEY idx_drop_world_exp (virtual_world, interior, expires_at)`
  - `KEY idx_drop_expires (expires_at)`
  - `CONSTRAINT fk_drop_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT`
  - `CONSTRAINT fk_drop_char FOREIGN KEY (dropped_by_char_id) REFERENCES characters (id) ON DELETE SET NULL`

### 1.3 Tabel Baru: `storages` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `owner_type` | `ENUM('public_locker','vehicle','property','faction','admin_stash')` | NO | — | Jenis pemilik kontainer |
| `owner_id` | `INT UNSIGNED` | NO | — | ID entitas pemilik (`characters.id` untuk loker pribadi, `vehicles.id` di M3, `properties.id` di M4, dst.) |
| `label` | `VARCHAR(48)` | NO | `'Penyimpanan'` | Nama tampilan kontainer |
| `max_slots` | `TINYINT UNSIGNED` | NO | `20` | Jumlah slot maksimum (`1..30`) |
| `max_weight_gram` | `INT UNSIGNED` | NO | `50000` | Batas bobot total dalam gram (default `50 kg`) |
| `pos_x`, `pos_y`, `pos_z` | `FLOAT` | YES | `NULL` | Koordinat untuk loker/stash stasioner (`NULL` untuk bagasi kendaraan bergerak) |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK ke `users(id)` `ON DELETE SET NULL` |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu dibuat |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `UNIQUE KEY uq_storages_owner (owner_type, owner_id)` *(menjamin 1 kendaraan/properti/loker memiliki tepat 1 kontainer)*
  - `KEY idx_storages_world_int (virtual_world, interior)`
  - `CONSTRAINT fk_storages_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL`
- **Seed Awal (2 Titik Loker Stasioner Publik untuk Pengujian Irisan 2):** mis. Loker Stasiun Unity (`id=1`, `owner_type='public_locker', owner_id=1`) dan Loker Balai Kota (`id=2`, `owner_type='public_locker', owner_id=2`) menggunakan `id` eksplisit + `ON DUPLICATE KEY UPDATE` agar idempotent; selain itu tersedia loker pribadi per karakter (`owner_type='public_locker'` -> atau akses brankas pribadi `owner_type='personal_locker'`? Catatan: tambahkan `'personal_locker'` ke `ENUM` agar loker stasiun bersifat pribadi per karakter `owner_id = charId`, sedangkan `'admin_stash'` / `'public_locker'` bersifat berbagi untuk menguji skenario 2 pemain membuka kontainer yang sama!).
  - **Revisi `ENUM` final:** `ENUM('personal_locker','shared_locker','vehicle','property','faction')` — dengan `'shared_locker'` untuk loker berbagi (uji 2 pemain bersamaan) dan `'personal_locker'` untuk loker pribadi per karakter (`owner_id = charId`)!

### 1.4 Tabel Baru: `storage_items` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `storage_id` | `INT UNSIGNED` | NO | — | FK ke `storages(id)` `ON DELETE CASCADE` |
| `slot` | `TINYINT UNSIGNED` | NO | — | Indeks slot (`0..max_slots - 1`) |
| `item_id` | `INT UNSIGNED` | NO | — | FK ke `items(id)` `ON DELETE RESTRICT` |
| `quantity` | `SMALLINT UNSIGNED` | NO | — | Jumlah unit (`>= 1`) |

- **Indeks & FK:** `PRIMARY KEY (storage_id, slot)`, `KEY idx_sitems_item (item_id)`, `fk_sitems_storage (ON DELETE CASCADE)`, `fk_sitems_item (ON DELETE RESTRICT)`.

### 1.5 Tabel Baru: `shops` & `shop_items` (`InnoDB`, `utf8mb4_unicode_ci`)

**Tabel `shops`:**
| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `code` | `VARCHAR(32)` | NO | — | Kode unik (`warung_unity`, `warung_idlewood`, `apotek_ls`) |
| `label` | `VARCHAR(48)` | NO | — | Nama warung/toko |
| `shop_type` | `ENUM('warung','farmasi','perkakas')` | NO | `'warung'` | Jenis toko |
| `pos_x`, `pos_y`, `pos_z`, `rot_z` | `FLOAT` | NO | `0.0` | Koordinat titik interaksi + 3D label / NPC |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK `users(id)` `ON DELETE SET NULL` |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu dibuat |

- **Indeks & FK:** `PRIMARY KEY (id)`, `UNIQUE KEY uq_shops_code (code)`, `KEY idx_shops_world_int (virtual_world, interior)`, `fk_shops_creator`.
- **Seed Awal (3 Titik Toko Idempotent `id = 1..3`):** Warung 24/7 Unity Station, Warung Idlewood, Apotek Pershing Square.

**Tabel `shop_items`:**
| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `shop_id` | `INT UNSIGNED` | NO | — | FK `shops(id)` `ON DELETE CASCADE` |
| `item_id` | `INT UNSIGNED` | NO | — | FK `items(id)` `ON DELETE RESTRICT` |
| `price` | `INT UNSIGNED` | NO | — | Harga satuan (**integer bulat > 0**, bebas float) |
| `stock` | `INT` | NO | `-1` | `-1` = stok tak terbatas (NPC), `>= 0` = stok terbatas |
| `sort_order` | `SMALLINT UNSIGNED` | NO | `0` | Urutan tampilan katalog |

- **Indeks & FK:** `PRIMARY KEY (id)`, `UNIQUE KEY uq_shop_item (shop_id, item_id)`, `KEY idx_shop_items_sort (shop_id, sort_order)`, `fk_shop_items_shop`, `fk_shop_items_item`.

---

## 2. Hak Akses `sampuser` (Tetap Minimal — Tanpa DDL)

| Hak Akses (`samp_cef_rp.*`) | Status `sampuser` | Penggunaan di Irisan 2 |
| :--- | :-: | :--- |
| `SELECT`, `INSERT`, `UPDATE`, `DELETE` | **Sudah ada (tidak berubah)** | Memuat katalog `items`, `shops`, `shop_items`, `dropped_items`, `storages`, serta seluruh transaksi atomik pindah/tumpuk/drop/pickup/storage/belanja + `audit_logs`. |
| `CREATE TEMPORARY TABLES`, `LOCK TABLES` | **Sudah ada (tidak berubah)** | Backup `mysqldump` & smoke test temporer; tidak dipakai runtime. |
| `CREATE`, `ALTER`, `DROP`, `EXECUTE`, `SUPER` | **DILARANG / TIDAK PERLU** | Migrasi `003b` dijalankan manual oleh pemilik sebagai `root`. |

---

## 3. Aturan Transaksi Atomik, Anti-Duplikasi Item & Anti-Race

### 3.1 Handle Transaksional & Perlindungan 3 Lapis
- Modul inventory/storage/toko menggunakan ulang koneksi transaksional **`gEconDbHandle`** (`MULTI_STATEMENTS = true`, `POOL_SIZE = 1`, `AUTO_RECONNECT = true`, `utf8mb4`) melalui accessor `Econ_GetTxHandle()` (tidak menambah koneksi duplikat baru; urutan FIFO antara `Econ_Charge` dan grant item otomatis terjaga!).
- Setiap batch SQL mematuhi seluruh aturan yang terbukti sukses pada Irisan 1:
  1. **Prefiks `ROLLBACK; START TRANSACTION;`** di awal setiap batch.
  2. **100% format `%d` dan `%e`** (**0 `%s`**, **0 `%f`** untuk uang/berat/jumlah; `NULLIF(%d, 0)` untuk ID opsional).
  3. **`SELECT` pasca-commit** diletakkan **setelah `COMMIT;`** dan divalidasi memakai **`Econ_AssertResultSet(cbName, INV_RS_*)`** dengan konstanta terverifikasi uji runtime tabel sementara sebelum implementasi penuh.
  4. **Disiplin lock tanpa timer (`pInvTxBusy`):** diset `true` tepat sebelum `mysql_tquery` dikirim dan **HANYA** dilepas setelah callback tuntas, `OnEconRollbackDone`, `OnEconErrorRollbackDone`, reconnect, atau `OnPlayerDisconnect` (bersamaan increment `epSessionSeq`). Selama `pInvTxBusy == true`, seluruh aksi item (`inv:use`, `inv:move`, `inv:split`, `inv:drop`, `inv:pickup`, `inv:storage_*`, `shop:buy`) serta `/gantikarakter` ditolak!

### 3.2 Aturan Atomik per Operasi Item

#### A. Memindahkan, Menukar, Menumpuk & Memisah Slot di Dalam Tas (`inv:move` / `inv:split`)
- **Validasi awal:** `srcSlot != dstSlot`, keduanya `0..MAX_INVENTORY_SLOTS - 1`, `amount >= 1 && amount <= srcQty`, tidak knockdown, `!pInvTxBusy`, cooldown `300 ms`.
- **Aturan InnoDB atomik:**
  1. `ROLLBACK; START TRANSACTION;`
  2. Kunci kedua slot karakter dalam **urutan menaik** (`SELECT slot, item_id, quantity FROM character_inventory WHERE character_id = %d AND slot IN (%d, %d) ORDER BY slot ASC FOR UPDATE;`) — bebas deadlock.
  3. Server menentukan mode pasti berdasarkan state terkunci:
     - **Merge/Stack** (jika `dst` berisi `item_id` sama): hitung `@move = LEAST(%d, src_qty, max_stack - dst_qty)`. Jika `@move > 0`, kurangi `src` (hapus jika 0) dan tambah `dst` sebesar `@move`.
     - **Move/Split ke slot kosong** (jika `dst` kosong): `@move = LEAST(%d, src_qty)`; kurangi/hapus `src` dan `INSERT` ke `dst` sebesar `@move`.
     - **Swap penuh** (jika `dst` berisi `item_id` berbeda dan `amount == srcQty`): tukar `(item_id, quantity)` kedua slot lewat slot sementara tidak mungkin bentrok (`UPDATE` dengan `CASE slot WHEN src THEN dstItem ELSE srcItem END` dalam 1 statement `UPDATE`!).
  4. `COMMIT;` -> `SELECT slot, item_id, quantity FROM character_inventory WHERE character_id = %d ORDER BY slot ASC;`
  5. **Sinkronisasi otoritatif:** array `gPlayerInv[playerid]` dibangun ulang dari hasil `SELECT` pasca-commit, lalu dikirim ke CEF (`inv:sync`). **Tidak pernah ada kalkulasi optimistik di memori sebelum commit DB!**

#### B. Menjatuhkan Item ke Tanah (`inv:drop` -> `dropped_items`)
- **Validasi awal:** `item.droppable == 1`, `1 <= amount <= srcQty`, `!pInvTxBusy`, `!pKnockedDown`, cooldown `800 ms`, pemain tidak berada di dalam kendaraan.
- **Aturan InnoDB atomik (1 transaksi tunggal — anti-dupe saat disconnect!):**
  1. `ROLLBACK; START TRANSACTION;`
  2. `SELECT item_id, quantity INTO @s_item, @s_qty FROM character_inventory WHERE character_id = %d AND slot = %d FOR UPDATE;`
  3. Cek `@can_drop = IF(@s_item = %d AND @s_qty >= %d, 1, 0)`.
  4. Jika `@s_qty = %d` -> `DELETE FROM character_inventory WHERE character_id = %d AND slot = %d AND @can_drop = 1`; else `UPDATE character_inventory SET quantity = quantity - %d WHERE character_id = %d AND slot = %d AND quantity >= %d AND @can_drop = 1;`.
  5. `SET @ok = ROW_COUNT();`
  6. `INSERT INTO dropped_items (item_id, quantity, dropped_by_char_id, pos_x, pos_y, pos_z, interior, virtual_world, expires_at) SELECT %d, %d, %d, %f, %f, %f, %d, %d, DATE_ADD(NOW(), INTERVAL 30 MINUTE) WHERE @ok = 1;`
  7. `SET @drop_id = IF(@ok = 1, LAST_INSERT_ID(), 0);`
  8. `INSERT INTO audit_logs ... WHERE @ok = 1;`
  9. `COMMIT;` -> `SELECT @ok AS ok, @drop_id AS drop_id;` (+ refresh slot tas).
- **Aturan Spawn Objek Dunia:** objek Streamer (`world_model`) + 3D Text Label **HANYA** dibuat di callback ketika `ok == 1 && drop_id > 0`. Jika pemain disconnect di tengah transaksi, barang tetap konsisten (terpotong dari tas + ada di `dropped_items` dan dunia, atau keduanya batal) — **0% duplikasi, 0% item hilang**.

#### C. Mengambil Item dari Tanah (`inv:pickup` / `/ambil` — Anti-Race 2 Pemain Bersamaan!)
- **Validasi awal:** jarak ke titik drop `<= 2.5m`, `interior` & `virtual_world` cocok, `!pInvTxBusy`, `!pKnockedDown`, `gDropped[idx][dropClaiming] == false`, cek awal slot & berat tas (`curWeight + itemWeight * qty <= MAX_WEIGHT_GRAM`).
- **Kunci 2 Lapis:**
  - *Lapis 1 (Memori):* set `gDropped[idx][dropClaiming] = true` & `pInvTxBusy = true` seketika sebelum query dikirim.
  - *Lapis 2 (Otoritas InnoDB — jaminan mutlak):*
    1. `ROLLBACK; START TRANSACTION;`
    2. `SELECT item_id, quantity INTO @d_item, @d_qty FROM dropped_items WHERE id = %d AND expires_at > NOW() FOR UPDATE;`
    3. Hitung kapasitas berat & cari slot tujuan di `character_inventory` (`FOR UPDATE` pada seluruh baris `character_inventory` milik `charId`) -> `@can_fit = 1` jika cukup slot & berat `<= 20.000 g`.
    4. `DELETE FROM dropped_items WHERE id = %d AND @d_item IS NOT NULL AND @can_fit = 1;`
    5. `SET @ok = ROW_COUNT();` *(hanya **tepat 1** pemain pemenang yang bisa mendapat `@ok = 1`!)*
    6. `INSERT INTO character_inventory (character_id, slot, item_id, quantity) ... ON DUPLICATE KEY UPDATE quantity = quantity + @d_qty` (hanya jika `@ok = 1`).
    7. `INSERT INTO audit_logs ... WHERE @ok = 1;`
    8. `COMMIT;` -> `SELECT @ok AS ok, @d_item AS item_id, @d_qty AS qty;`
- **Aturan Callback:** objek Streamer + 3D label **HANYA** dihapus dan toast `"Mengambil Nx ..."` **HANYA** dikirim saat `ok == 1`. Bila `ok == 0`, lepaskan `dropClaiming = false` (jika item masih ada karena tas penuh) atau hapus objek bila sudah diambil/kedaluwarsa, lalu beri pesan jujur ke pemain.
- **Pembersihan Expiry Otomatis:** timer 60 detik menghapus `dropped_items WHERE expires_at <= NOW()` (async) dan menghancurkan objek streamer yang melewati `expires_at` tanpa mengganggu item yang sedang `dropClaiming`.

#### D. Memindahkan Item Tas <-> Storage Terpadu (`inv:storage_deposit` / `inv:storage_withdraw`)
- **Validasi awal:** pemain memiliki hak akses ke `storageId` (pemilik `personal_locker`, dekat `<= 2.5m` dengan `shared_locker` / bagasi kendaraan / properti, interior & VW cocok), `item.storable == 1`, `!pInvTxBusy`, `!pKnockedDown`, `amount >= 1`, cooldown `500 ms`.
- **Urutan Kunci Tetap Anti-Deadlock (WAJIB sama di Deposit maupun Withdraw!):**
  1. `SELECT id, max_slots, max_weight_gram FROM storages WHERE id = %d FOR UPDATE;` *(mengunci kontainer — menyerialisasi 2 pemain yang membuka loker/bagasi yang sama secara bersamaan!)*
  2. Kunci baris `character_inventory` milik `charId` (`FOR UPDATE`), lalu kunci baris `storage_items` milik `storageId` (`FOR UPDATE`).
  3. Verifikasi `source.quantity >= amount`, kapasitas slot tujuan (`0..max_slots - 1`), `dest_qty + amount <= max_stack`, dan **akumulatif berat** `SUM(qty * weight_gram) + (amount * item_weight) <= max_weight_gram` di sisi SQL!
  4. Kurangi/hapus sumber (`SET @ok = ROW_COUNT()`) -> tambah/sisipkan tujuan hanya bila `@ok = 1` -> tulis `audit_logs('inventory', 'storage_deposit'/'storage_withdraw', ...)` -> `COMMIT;` -> `SELECT @ok`.
- **Sinkronisasi Multi-Pengamat:** setelah `ok == 1`, muat ulang `character_inventory` pemain pelaku DAN kirim `inv:storage_sync` ke **semua pemain online yang saat ini sedang membuka `storageId` yang sama** agar tidak ada tampilan usang!

---

## 4. Keterkaitan Ketat Warung/Toko CEF dengan API Ekonomi (`Econ_Charge`)

**Aturan Keras:** Warung/Toko **TIDAK PERNAH** menyentuh kolom `characters.cash` atau `characters.bank` secara langsung dan **TIDAK PERNAH** memberikan item sebelum `Econ_Charge` selesai commit!

### Alur 2 Tahap Pembelian Atomik (`shop:buy`)

```mermaid
sequenceDiagram
    participant UI as CEF Shop (1007)
    participant Pawn as shop_system.inc
    participant Econ as Econ_Charge (economy_api.inc)
    participant DB as MariaDB (gEconDbHandle)

    UI->>Pawn: shop:buy(shopItemId, qty, wallet)
    Note over Pawn: Validasi jarak <=2.5m, !busy, stok, slot & berat tas, harga integer
    Pawn->>Pawn: Simpan pendingPurchase[id], set pInvTxBusy=true
    Pawn->>Econ: Econ_Charge(pid, wallet, totalPrice, "shop_buy", shopLabel, note, "OnShopChargeDone", purchaseId)
    Econ->>DB: START TX -> UPDATE cash/bank -> INSERT bank_transactions + audit_logs -> COMMIT
    DB-->>Econ: ok=1, cash, bank
    Econ->>Pawn: OnShopChargeDone(charId, resolvedPid, ok=true, purchaseId)
    Note over Pawn: Jalan walau resolvedPid == INVALID_PLAYER_ID (offline-safe!)
    Pawn->>DB: START TX -> cek & kurangi shop_items.stock -> INSERT/UPDATE character_inventory(charId) -> audit_logs -> COMMIT
    alt Grant Item SUKSES (@ok = 1)
        DB-->>Pawn: ok=1
        Note over Pawn: Jika resolvedPid online: reload Inv + sync CEF + toast HUD
    else Grant Item GAGAL (@ok = 0: tas penuh/stok habis mendadak)
        DB-->>Pawn: ok=0
        Pawn->>Econ: Refund atomik via charId (kredit kembali totalPrice + audit shop_refund)
    end
```

### Detail Keamanan Keterkaitan Ekonomi-Inventory
1. **Validasi Harga Server-Authoritative:** UI hanya mengirim `(shopItemId, qtyStr, walletStr)`. Server **selalu** membaca harga dari cache katalog `shop_items` sisi server (`totalPrice = shopItem.price * qty`, cek overflow `qty <= 50` & `totalPrice <= ECON_MAX_TX_AMOUNT`).
2. **Komitmen Offline-Safe (`charId`):** sesuai [ECONOMY.md §4.1](file:///d:/SERVER_SAMP_CEF/docs/port/ECONOMY.md#L406-L422), jika pemain disconnect tepat saat `Econ_Charge` sedang berjalan, `OnShopChargeDone(charId, INVALID_PLAYER_ID, true, purchaseId)` **tetap mengeksekusi pemberian item ke `character_inventory` milik `charId` di MariaDB**. Efek online-only (`Inv_SyncToCef`, `Hud_SendToast`, `shop:result`) dilewati dengan aman lewat `if (resolvedPid != INVALID_PLAYER_ID)`.
3. **Auto-Refund Kompensasi:** jika setelah uang dipotong ternyata stok terbatas habis (dibeli pemain lain 10 ms lebih dulu) atau kapasitas tas tidak lagi muat, server menjalankan kompensasi kredit kembali sebesar `totalPrice` menggunakan `charId` (helper baru `Econ_CreditByCharId` di `economy_api.inc`, menggunakan template identik `ECON_RS_API_MUTATE = 8` dengan `tx_type = 'shop_refund'`) dan mencatatnya ke `bank_transactions` + `audit_logs` — menjamin **0 uang hilang & 0 item gratis**!
4. **Anti-Double-Buy:** `pInvTxBusy` dan `epTxBusy` sama-sama menahan klik ganda sampai seluruh siklus (`Econ_Charge` + `Grant/Refund`) tuntas.

---

## 5. Validasi Server, Batas & Daftar Perintah

### 5.1 Konstanta Validasi
- `INV_MAX_SLOTS = 20`, `INV_MAX_WEIGHT_GRAM = 20000` (20 kg), `INV_MAX_CATALOG = 64`, `INV_INTERACT_RANGE = 2.5` m.
- `INV_DROP_EXPIRE_MIN = 30` menit, `INV_MAX_DROPPED = 256`, `INV_MOVE_COOLDOWN_MS = 300` ms, `INV_DROP_COOLDOWN_MS = 800` ms, `INV_SHOP_MAX_QTY_PER_BUY = 20`, `INV_SHOP_COOLDOWN_MS = 1200` ms.
- Semua validasi gagal **wajib** diikuti early `return 1;`.

### 5.2 Perintah Pemain & Admin (Semua Perintah Admin Tercatat di `audit_logs`)

| Perintah | Hak Akses | Audit Log | Fungsi |
| :--- | :--- | :-: | :--- |
| `/tas` (alias `/inv`, `/inventory`) | Semua pemain login | — | Membuka UI Inventory CEF (`BROWSER_ID_INVENTORY = 1003`) termasuk daftar item jatuh di sekitar (`<= 2.5m`). |
| `/ambil` (alias `/pickup`) | Semua pemain login | `inventory / pickup` | Mengambil item jatuh terdekat dalam radius `<= 2.5m` (shortcut cepat tanpa membuka tas). |
| `/loker` (alias `/storage`, `/stash`) | Semua pemain login | `inventory / storage_*` | Membuka UI Inventory mode ganda (Tas <-> Storage) bila berada `<= 2.5m` dari titik loker/storage yang sah. |
| `/warung` (alias `/toko`, `/beli`) | Semua pemain login | `shop / shop_buy` | Membuka UI Warung/Toko CEF (`BROWSER_ID_SHOP = 1007`) bila berada `<= 2.5m` dari titik toko. |
| `/beriitem [id/nama] [item_id] [qty]` | **Admin Lv 2+ / RCON** | `admin / giveitem` | Memberikan item secara atomik ke karakter target (diperluas dari M1 agar mendukung target & audit log). |
| `/clearinv [id/nama]` | **Admin Lv 3+ / RCON** | `admin / clearinv` | Mengosongkan tas target secara atomik (tercatat di `audit_logs`). |
| `/addshop [tipe] [nama]` / `/delshop [id]` | **Admin Lv 4+ / RCON** | `admin / addshop`, `delshop` | Menambah/menghapus titik warung/toko dinamis di DB & Streamer. |
| `/addstorage [shared/personal] [nama]` / `/delstorage [id]` | **Admin Lv 4+ / RCON** | `admin / addstorage`, `delstorage` | Menambah/menghapus titik loker/storage dinamis di DB & Streamer. |
| `/gotoshop [id]` / `/gotostorage [id]` | **Admin Lv 2+ / RCON** | `admin / gotoshop`, `gotostorage` | Teleport aman di depan titik toko/loker untuk pengujian & moderasi. |

---

## 6. Daftar Event Bridge CEF

### 6.1 Perluasan Inventory (`BROWSER_ID_INVENTORY = 1003` — Kompatibel Mundur M1)

| Arah | Nama Event | Argumen | Validasi / Keterangan |
| :-: | :--- | :--- | :--- |
| CEF -> Pawn | `inv:ui_ready` | *(kosong)* | Kirim `inv:catalog`, `inv:sync`, `inv:nearby_drops`, dan `inv:storage_sync` (jika dibuka lewat `/loker`). |
| CEF -> Pawn | `inv:use` | `Integer (slot)` | Validasi slot, `!pInvTxBusy`, `!pKnockedDown`, kurangi atomik & terapkan efek HP/armour/needs. |
| CEF -> Pawn | `inv:move` | `Integer (srcSlot)`, `Integer (dstSlot)`, `Integer (amount)` | Pindah/tumpuk/tukar/pisah slot atomik dalam 1 transaksi `FOR UPDATE`. |
| CEF -> Pawn | `inv:drop` | `Integer (slot)`, `Integer (amount)` | Kurangi tas + buat baris `dropped_items` atomik -> spawn objek Streamer setelah `ok == 1`. |
| CEF -> Pawn | `inv:pickup` | `Integer (dropId)` | Validasi jarak `<= 2.5m`, interior/VW, kunci `FOR UPDATE` + `DELETE` bersyarat anti-race 2 pemain. |
| CEF -> Pawn | `inv:storage_deposit` | `Integer (invSlot)`, `Integer (dstStorageSlot)`, `Integer (amount)` | Validasi akses & jarak storage `<= 2.5m`, kunci `storages -> char_inv -> storage_items`, cek bobot akumulatif. |
| CEF -> Pawn | `inv:storage_withdraw` | `Integer (storageSlot)`, `Integer (dstInvSlot)`, `Integer (amount)` | Urutan kunci identik (`storages -> char_inv -> storage_items`), cek bobot tas `<= 20 kg`. |
| CEF -> Pawn | `inv:close` | *(kosong)* | Tutup `BROWSER_ID_INVENTORY` dan bersihkan `pOpenStorageId = 0`. |
| Pawn -> CEF | `inv:catalog` | `String` (`id~code~name~category~maxStack~weightGram~iconFile~desc\|...`) | Metadata katalog otoritatif dari DB (dirender via `textContent`; ikon divalidasi whitelist). |
| Pawn -> CEF | `inv:sync` | `String` (`slot:itemId:qty\|...`), `Int (weightGram)`, `Int (maxWeightGram)` | State 20 slot tas terbaru hasil `SELECT` pasca-commit. |
| Pawn -> CEF | `inv:nearby_drops` | `String` (`dropId~itemId~qty~distCm\|...`) | Daftar item jatuh dalam radius `<= 2.5m` untuk tab **Sekitar**. |
| Pawn -> CEF | `inv:storage_sync` | `Int (storageId)`, `Str (label)`, `Int (maxSlots)`, `Int (curWeight)`, `Int (maxWeight)`, `Str (slotsEncoded)` | Isi kontainer aktif (juga dibroadcast ke pemain lain yang membuka storage sama). |
| Pawn -> CEF | `inv:feedback` | `Bool (ok)`, `String (message)` | Melepas status sibuk UI dan menampilkan pesan status. |

### 6.2 Halaman Baru Warung / Toko (`BROWSER_ID_SHOP = 1007`, `CEF_URL_SHOP`)

| Arah | Nama Event | Argumen | Validasi / Keterangan |
| :-: | :--- | :--- | :--- |
| CEF -> Pawn | `shop:ui_ready` | *(kosong)* | Cek `pShopOpen && pLoggedIn` + jarak toko `<= 2.5m`; kirim `shop:state`. |
| CEF -> Pawn | `shop:buy` | `Integer (shopItemId)`, `String (qtyStr)`, `String (walletMode)` | Parse `qty` ketat (`1..20`), validasi `walletMode` (`"cash"`/`"bank"`), jarak `<= 2.5m`, `!busy`, stok & berat tas -> panggil **`Econ_Charge`** -> grant item di callback. |
| CEF -> Pawn | `shop:close` | *(kosong)* | Lepas fokus & tutup `BROWSER_ID_SHOP`. |
| Pawn -> CEF | `shop:state` | `Str (shopLabel)`, `Str (shopType)`, `Int (cash)`, `Int (bank)`, `Int (curWeight)`, `Int (maxWeight)`, `Str (itemsEncoded)` | Katalog produk toko (`shopItemId~itemId~name~price~stock~weightGram~iconFile~desc\|...`). |
| Pawn -> CEF | `shop:result` | `Bool (ok)`, `String (message)` | Melepas loading tombol beli dan memperbarui umpan balik. |

---

## 7. Wireframe Halaman CEF (Tema 3D Glass Opsi A — Transparan Penuh)

- **Aturan Kinerja & Visual:** `html, body { background: transparent !important; }` (0 gambar/vinyet penuh), tepat **1 lapisan `backdrop-filter`** hanya pada `.glass-card--strong` utama, **0 `backdrop-filter`** di seluruh slot tas, slot storage, kartu produk toko, badge, dan baris sekitar. Seluruh teks server dirender lewat `textContent`.

### 7.1 Perluasan Halaman Inventory (`ui/src/pages/inventory/`) — Mode Tas + Sekitar / Storage
```text
  +==================================================================================+
  | [Logo]  TAS KARAKTER · KOTA IMPIAN        Berat: 3,75 / 20,00 kg   [Tutup (ESC)] |
  |         [ Tas & Sekitar ]  [ Loker / Storage (jika terbuka) ]                    |
  +----------------------------------------------------------------------------------+
  |  TAS ANDA (20 Slot — 0 blur)          |  PANEL KANAN (Detail / Sekitar / Loker)  |
  |  [1]Air(2)  [2]NasGor(1) [3]P3K(1) .. |  +------------------------------------+  |
  |  [6] -      [7] -        [8] -     .. |  | (Mode Default: Detail + Sekitar)   |  |
  |  [11] -     [12] -       [13] -    .. |  | [Ikon] Nasi Goreng (x1 · 350g)     |  |
  |  [16] -     [17] -       [18] -    .. |  | Efek: +10 HP, +40 Lapar, -5 Stres  |  |
  |                                       |  | Jumlah: [ 1 ] [Pakai] [Pisah][Drop]|  |
  |  (Klik 1x pilih; klik slot tujuan     |  | ---------------------------------- |  |
  |   atau drag -> inv:move atomik)       |  | ITEM DI SEKITAR (<= 2.5m)          |  |
  |                                       |  | • Air Mineral x2 (0.8m)  [ Ambil ] |  |
  |                                       |  +------------------------------------+  |
  |                                       |  (Mode /loker: Grid Storage 20 Slot +    |
  |                                       |   Berat 12,0 / 50,0 kg + [Simpan/Ambil]) |
  +----------------------------------------------------------------------------------+
  |  HOTBAR (SLOT 1-5): [1] Air (2) | [2] NasGor (1) | [3] P3K (1) | [4] - | [5] -   |
  +==================================================================================+
```

### 7.2 Halaman Baru Warung / Toko (`ui/src/pages/shop/`)
```text
  +==================================================================================+
  | [Logo]  WARUNG 24/7 UNITY STATION       Tunai: $5.000 | Bank: $25.000   [X ESC]  |
  |         Kapasitas Tas: 3,75 / 20,00 kg  Bayar via: (o) Tunai  ( ) Bank           |
  +----------------------------------------------------------------------------------+
  |  KATALOG BARANG (Kartu .ki-well — 0 blur)       |  KERANJANG / KONFIRMASI        |
  |  +---------------------+ +--------------------+ |  +--------------------------+  |
  |  | [Ikon] Air Mineral  | | [Ikon] Nasi Goreng | |  | Item   : Nasi Goreng     |  |
  |  | +5 HP · +35 Haus    | | +10 HP · +40 Lapar | |  | Harga  : $45 / pcs       |  |
  |  | 250g · Stok: ∞      | | 350g · Stok: ∞     | |  | Jumlah : [-] [ 2 ] [+]   |  |
  |  | $25       [ Pilih ] | | $45      [ Pilih ] | |  | Berat  : +700g (Muat)    |  |
  |  +---------------------+ +--------------------+ |  | Total  : $90 (Tunai)     |  |
  |  +---------------------+ +--------------------+ |  |                          |  |
  |  | [Ikon] Perban       | | [Ikon] Kotak P3K   | |  | [  Beli Sekarang ($90) ] |  |
  |  | +20 HP · 150g       | | +50 HP · 600g      | |  | *(Diproses via           |  |
  |  | $75       [ Pilih ] | | $250     [ Pilih ] | |  |   Econ_Charge atomik)*   |  |
  |  +---------------------+ +--------------------+ |  +--------------------------+  |
  +==================================================================================+
```

---

## 8. Matriks Kasus Uji (Termasuk Anti-Duplikasi Item & Integrasi `Econ_Charge`)

| ID | Jalur / Skenario | Input / Kondisi | Hasil Diharapkan (Server + DB + UI) |
| :-: | :--- | :--- | :--- |
| **I-01** | **Katalog Dinamis dari DB** | Startup server + buka `/tas` | Katalog dimuat dari tabel `items` (tanpa hardcode); deskripsi item di UI cocok persis dengan efek M1 (`+5 HP/+35 Haus`, `+10 HP/+40 Lapar`). |
| **I-02** | **Pakai Item (`inv:use`)** | Pakai Air Mineral & Nasi Goreng | HP/Hunger/Thirst/Stress berubah sesuai DB `items`, qty `-1` di `character_inventory`, HUD & tas sinkron. |
| **I-03** | **Pindah, Tumpuk, Tukar & Pisah Slot (`inv:move`)** | Pindah ke slot kosong, gabung 2 stack sejenis (`<= max_stack`), tukar 2 item berbeda, pisah stack `4 -> 2 + 2` | Total `SUM(quantity)` per `item_id` sebelum & sesudah identik; state UI berasal dari `SELECT` pasca-commit. |
| **I-04** | **Anti-Duplikasi Drag / Klik Cepat** | Drag/klik pindah/pisah/drop/simpan 5× sangat cepat pada slot yang sama | Permintaan ke-1 berjalan; ke-2..5 ditolak `pInvTxBusy`/cooldown; tepat **1** operasi terjadi, **0 item terduplikasi**. |
| **I-05** | **Drop Item ke Tanah (`inv:drop`)** | Drop `2x Air Mineral` dari slot berisi `5` | Slot tersisa `3`, +1 baris `dropped_items`, +1 objek Streamer & 3D label di posisi pemain, +1 `audit_logs`. |
| **I-06** | **Disconnect Tepat Saat Drop** | Klik Drop lalu segera `/q` sebelum/saat query berjalan, lalu login ulang | Transaksi atomik tunggal menjamin tidak ada duplikasi maupun kehilangan: bila commit -> tas berkurang & item ada di `dropped_items`; bila batal -> tas utuh & 0 baris `dropped_items`. |
| **I-07** | **Anti-Race 2 Pemain Pickup Item Sama** | Pemain A & Pemain B berdiri di dekat 1 `dropped_items` yang sama dan klik **Ambil** / `/ambil` bersamaan | Tepat **1** pemain berhasil (`@ok = 1`, terima item + toast), pemain lain ditolak (`@ok = 0`, *"Item sudah diambil"*); objek hilang, total jumlah item di dunia + tas tidak bertambah! |
| **I-08** | **Pickup Saat Tas Penuh / Kelebihan Berat** | Tas 20/20 slot penuh atau berat `19,9 kg`, coba ambil item `500 g` | Ditolak server (`@can_fit = 0`), objek tetap di tanah (`dropClaiming` dilepas), tidak muncul notifikasi palsu (anti-bug `PickupItem` lama). |
| **I-09** | **Kedaluwarsa Item Jatuh (`expires_at`)** | Biarkan item jatuh melewati masa berlaku (atau uji query expiry) | Timer pembersihan menghapus baris `dropped_items` dan objek Streamer; pickup item kedaluwarsa ditolak. |
| **I-10** | **Simpan & Ambil Storage Terpadu (`/loker`)** | Buka loker, simpan `3x Nasi Goreng`, relog/restart, ambil kembali `2x` | `character_inventory` & `storage_items` konsisten; total item tetap; `audit_logs` mencatat `storage_deposit` & `storage_withdraw`. |
| **I-11** | **2 Pemain Akses Shared Storage Bersamaan** | Pemain A & Pemain B membuka `shared_locker` yang sama lalu bersamaan mengambil stack terakhir `1x Medkit` | `SELECT ... FROM storages WHERE id=%d FOR UPDATE` menyerialisasi; tepat 1 pemain mendapat item, tampilan storage pemain lain langsung ikut ter-refresh via `inv:storage_sync`. |
| **I-12** | **Batas Berat & Slot Storage** | Coba simpan item yang membuat `SUM(qty * weight_gram) > max_weight_gram` | Ditolak secara akumulatif (anti-bug kapasitas lama `cmds_hooks.inc:188`), 0 perubahan DB. |
| **I-13** | **Beli di Warung Pakai Tunai & Bank (`Econ_Charge`)** | Buka `/warung`, beli `2x Air Mineral` via Tunai dan `1x Kotak P3K` via Bank | Uang dipotong lewat `Econ_Charge` (+ baris `bank_transactions` `tx_type='shop_buy'` + `audit_logs`), barang baru masuk `character_inventory` setelah commit uang sukses; HUD & toast terbarui. |
| **I-14** | **Disconnect Tepat Saat Pembelian Warung (`Econ_Charge` Offline-Safe)** | Klik Beli di `/warung` lalu segera `/q` saat transaksi uang berjalan, lalu login ulang | Karena `OnShopChargeDone` mengeksekusi pemberian item via `charId` walau `playerid == INVALID_PLAYER_ID`, saat login ulang uang sudah terpotong **dan barang sudah ada di tas** (0 uang hilang tanpa barang!). |
| **I-15** | **Pembelian Invalid & Kompensasi Stok/Tas** | (a) Uang kurang; (b) `qty = 0` / `-5` / `999`; (c) stok terbatas habis tepat saat commit | (a)-(b) ditolak sebelum `Econ_Charge` (`return 1;`); (c) jika grant item gagal pasca-charge -> refund atomik via `Econ_CreditByCharId` mengembalikan uang penuh + audit `shop_refund`. |
| **I-16** | **Bypass Jarak `> 2.5m`, Interior/VW & Knockdown** | Menjauh `> 2.5m` dari loker/warung/drop atau pingsan saat UI terbuka | Server menolak aksi dan menutup browser terkait (`inv:close` / `shop:close`); 0 perubahan uang maupun item. |
| **I-17** | **SQLi, XSS & Format-String pada Label Toko/Storage** | Admin `/addshop` dengan nama `<script>alert(1)</script>` atau `'; DROP TABLE items; --` | Disanitasi + `%e` di SQL + dirender via `textContent` di CEF; 0 eksekusi HTML/SQL. |
| **I-18** | **Hak `sampuser` & Rekonsiliasi Item + Uang** | Uji `CREATE/ALTER/DROP` via `sampuser` + hitung total item & `SUM(cash + bank)` vs ledger | `sampuser` tetap ditolak DDL (`ERROR 1142`); total uang sesuai `bank_transactions` (`reconciliation_diff = 0`) dan total item terjaga tanpa duplikasi. |

---

## 9. Rencana Tahap B (Hanya Setelah Desain Ini Disetujui)

1. **Smoke test runtime tabel sementara** untuk seluruh konstanta `INV_RS_*` (`INV_RS_MOVE`, `INV_RS_DROP`, `INV_RS_PICKUP`, `INV_RS_STORAGE_TRANSFER`, `INV_RS_SHOP_GRANT`) pada `MariaDB 10.4.32` + `mysql.dll R41-4`.
2. Tulis migrasi idempotent `server/sql/003b_inventory_storage_shop.sql` (diserahkan kepada pemilik untuk backup `mysqldump` dan eksekusi manual sebagai `root`).
3. Implementasi Pawn modular di `server/src/inventory/` (`inv_config.inc`, `inv_catalog.inc`, `inv_core.inc`, `drop_system.inc`, `storage_system.inc`) dan `server/src/shop/shop_system.inc` + helper `Econ_CreditByCharId` di `economy_api.inc`.
4. Perbarui `ui/src/pages/inventory/` (katalog dinamis, berat, tab Sekitar & Storage) + buat `ui/src/pages/shop/` + daftarkan ikon tambahan di `ui/assets-keep.json` + unit test Node (`ui/tests/inventory.test.mjs`, `ui/tests/shop.test.mjs`).
5. Susun `docs/manual-test-inventory.md` untuk uji in-game.
