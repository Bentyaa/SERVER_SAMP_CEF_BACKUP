# Desain Irisan 2 (M2b) — Inventory Lanjutan, Drop/Pickup, Storage Terpadu & Warung/Toko CEF

- **Branch:** `port-inventory` (berbasis `main` `8d44bcc`, mencakup `economy-verified` + branding `Kota Impian`)
- **Status:** **TAHAP B — Pra-Migrasi (Smoke Test Runtime 24/24 LULUS, Menunggu Eksekusi Manual `003b_inventory_storage_shop.sql` oleh Pemilik sebagai `root`)**
- **Referensi Arsitektur:** [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), [ECONOMY.md](file:///d:/SERVER_SAMP_CEF/docs/port/ECONOMY.md), [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql), [003b_inventory_storage_shop.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003b_inventory_storage_shop.sql), [inventory_system.inc](file:///d:/SERVER_SAMP_CEF/server/src/inventory/inventory_system.inc), [economy_api.inc](file:///d:/SERVER_SAMP_CEF/server/src/economy/economy_api.inc), [economy_db.inc](file:///d:/SERVER_SAMP_CEF/server/src/economy/economy_db.inc), [assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json)
- **Prinsip Wajib:**
  - **Tulis ulang bersih** (mengacu pola fitur di [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), **tanpa** menyalin kode lama, tanpa `YSI\y_hooks`, tanpa `easyDialog`, tanpa `mysql_query` sinkron).
  - **Seluruh nilai uang, harga, berat, dan jumlah bertipe integer bulat** (`price INT UNSIGNED`, `weight_gram INT UNSIGNED`, `quantity SMALLINT UNSIGNED` dibatasi `<= 32767` — tanpa `FLOAT`/`DOUBLE` untuk uang/berat/qty; `%f` hanya dipakai untuk koordinat dunia 3D GTA yang sudah tervalidasi finite).
  - **Satu jalur legal mutasi uang (1 transaksi atomik):** pembelian warung/toko dijalankan dalam **satu transaksi InnoDB tunggal** (potong uang + kurangi stok + beri item + baris ledger `bank_transactions` + `audit_logs`) lewat API baru di modul ekonomi **`Econ_ChargeWithGrant`** ([economy_api.inc](file:///d:/SERVER_SAMP_CEF/server/src/economy/economy_api.inc)). Tidak ada modul di luar `server/src/economy/` yang menyentuh `characters.cash` / `characters.bank`.
  - **Anti-duplikasi, anti-race & anti-variabel sisa:** setiap batch SQL diawali `ROLLBACK; START TRANSACTION; SET @... = NULL/0;` untuk mereset seluruh variabel sesi; seluruh prasyarat (`item_id`, `quantity`, `slot`, `expires_at`, batas `max_stack`/`32767`/berat) diverifikasi langsung pada klausa `WHERE` tiap statement mutasi; **0 `ON DUPLICATE KEY UPDATE`** yang dapat menambah jumlah ke item berbeda; **0 `%s`** (hanya `%d` & `%e` untuk teks + `NULLIF(%d, 0)`).
  - **UI Tema 3D Glass Opsi A:** latar halaman in-game transparan penuh, maks **1 lapisan `backdrop-filter`** per layar (`0` blur di seluruh slot/kartu/daftar), **0 `innerHTML`** untuk data server (murni `textContent`).

---

## 0. Tujuan Irisan 2, Hasil Smoke Test Runtime & Masalah yang Diselesaikan

### 0.1 Hasil Verifikasi Empiris Smoke Test Runtime (`omp-server v1.6.7.3218` + `mysql.dll R41-4` + `MariaDB 10.4.32`)

Sebelum menulis migrasi `003b_inventory_storage_shop.sql`, seluruh 7 template batch multi-statement telah diuji langsung pada runtime nyata menggunakan `sampuser` pada tabel sementara InnoDB (`CREATE TEMPORARY TABLE ... ENGINE=InnoDB`, 0 modifikasi ke tabel permanen): **24/24 PASS, 0 FAIL**.

| # | Template SQL | Konstanta | Jumlah RS Terverifikasi | Indeks `SELECT` Akhir | Cakupan Uji Runtime (`PASS`) |
| :-: | :--- | :--- | :-: | :-: | :--- |
| 1 | Move / Split / Merge / Swap | `INV_RS_MOVE` | **`20`** | `19` | Split ke kosong, merge stack, swap penuh 2 item berbeda, tolak stale cache (`ok=0, reason=1`). |
| 2 | Drop ke Tanah | `INV_RS_DROP` | **`20`** | `19` | Drop valid (`dropped_items.item_id` dari `@s_item` terkunci), tolak stale cache tanpa kebocoran `@var`, batas drop per pemain (`reason=3`), **uji gagal tengah batch -> `ROLLBACK` -> qty tas utuh**. |
| 3 | Pickup dari Tanah | `INV_RS_PICKUP` | **`19`** | `18` | Tolak `dstSlot` berisi item berbeda (`reason=3`, 0 korupsi), tolak stack penuh (`9+2>10`), **race 2 pemain pada `drop_id` sama (`wins=1, fails_taken=1`)**. |
| 4 | Storage Deposit | `INV_RS_STORAGE_DEPOSIT` | **`23`** | `22` | Deposit valid, tolak kelebihan bobot akumulatif (`reason=3`). |
| 5 | Storage Withdraw | `INV_RS_STORAGE_WITHDRAW` | **`23`** | `22` | **Race 2 pemain pada 1 item terakhir di `shared_locker` sama (`wins=1, fails=1`)**. |
| 6 | Admin Grant (`/beriitem`) | `INV_RS_ADMIN_GRANT` | **`17`** | `16` | Grant valid ke slot kosong, tolak `dstSlot` berisi item berbeda (`reason=3`). |
| 7 | Beli Warung 1-TX Atomik | `ECON_RS_CHARGE_SHOP_ITEM` | **`24`** | `23` | Beli tunai valid, konflik slot **0 uang terpotong** (`bank=25000`), **race 2 pemain pada `stock=1` (`wins=1 bank=24750 stock=0`, kalah `bank=25000 reason=2`)**, **uji gagal tengah batch setelah potong uang -> `ROLLBACK` -> saldo & ledger utuh (`actual_rs=7 < 24`)**. |
| 8 | Eksklusi 2 Koneksi TCP | `gTx` vs `gConn2` | — | — | 2 koneksi terpisah (`sampuser`) berebut `SELECT ... FOR UPDATE` (`ROLLBACK` tanpa tulis): koneksi ke-2 terblokir `305 ms` (`>= 200 ms`), membuktikan eksklusi baris InnoDB lintas koneksi. |

> **Dua Temuan Teknis Penting dari Smoke Test Runtime:**
> 1. **Buffer query SQL di Pawn WAJIB memakai `static q[...]` (bukan `new q[4096]` di stack lokal):** alokasi `new q[4096]` menghabiskan seluruh stack default Pawn (`16 KB` = `4096` cell -> `estimated max. usage=4292 cells` memicu stack overflow saat `RunShopBuy`). Mengubah ke `static q[...]` menurunkan pemakaian stack menjadi `854 cells` (`3,416 byte`).
> 2. **Pola `INSERT ... SELECT ... FROM DUAL WHERE ... AND @dst_item IS NULL` (tanpa `ON DUPLICATE KEY UPDATE`, tanpa `IGNORE`, tanpa subquery `NOT EXISTS` ke tabel sama):** menghindari `ERROR 1137 (Can't reopen table)` pada tabel sementara MariaDB sekaligus memastikan bila terjadi benturan PK tak terduga, InnoDB langsung melempar `ERROR 1062` yang membatalkan batch sebelum `COMMIT;` -> `ROLLBACK;` penuh!

### 0.2 Masalah Server Lama / M1 yang Diselesaikan

| Sumber Masalah | Akar Masalah Sebelumnya | Solusi pada Irisan 2 (`M2b`) |
| :--- | :--- | :--- |
| Technical debt M1 ([PROJECT_STATUS.md](file:///d:/SERVER_SAMP_CEF/PROJECT_STATUS.md)) | Katalog item hardcoded ganda di `Inv_InitCatalogDefaults()` & `001_init.sql`; deskripsi item di `inventory.js:10-11` tidak sinkron dengan efek M1. | Katalog `items` dimuat dinamis dari MariaDB saat `OnGameModeInit` dan disinkronkan ke UI CEF (`inv:catalog`); 1 sumber kebenaran tunggal. |
| Bug duplikasi storage lama (`HOPE-AUDIT.md §5.4`) | `cmds_hooks.inc:195-216` mencampur `mysql_tquery` + `mysql_query` sinkron tanpa transaksi; disconnect/crash menggandakan item. | Transaksi InnoDB atomik (`ROLLBACK; START TRANSACTION; ... FOR UPDATE ... COMMIT`) + reset seluruh `@var` + lock `pInvTxBusy` + sinkronisasi memori dari `SELECT` pasca-commit. |
| Bug kapasitas bagasi lama (`HOPE-AUDIT.md §5.3`) | Hanya mengecek `pVehCapacity >= 30`, bukan akumulatif `current + (weight * qty) <= max`. | Validasi kapasitas berat (`weight_gram`) & jumlah slot dilakukan secara akumulatif di Pawn dan diverifikasi ulang di dalam transaksi SQL. |
| Bug urutan `PickupItem` lama (`HOPE-AUDIT.md §5.4`) | Menampilkan `"Received Nx"` sebelum cek inventory penuh (`id == -1`) dan tidak aman terhadap 2 pemain mengambil item bersamaan. | Kunci baris `characters` + `dropped_items` + `character_inventory` (`FOR UPDATE`), `DELETE` bersyarat penuh, tanpa `ON DUPLICATE KEY UPDATE`; toast & hapus objek **hanya** saat `@ok = 1`. |
| Duplikasi 16 tabel brankas lama (`HOPE-AUDIT.md §3.1`) | Tabel terpisah untuk rumah, rusun, gudang, bagasi, dan 7 brankas faksi. | **2 tabel terpadu (`storages` & `storage_items`)** dengan satu `ENUM` final yang langsung siap dipakai ulang oleh Kendaraan (Irisan 3), Properti (Irisan 4), dan Faksi (Irisan 6). |

---

## 1. Skema Database Migrasi `003b` ([003b_inventory_storage_shop.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003b_inventory_storage_shop.sql))

> **Catatan Eksekusi & Idempotensi:** [003b_inventory_storage_shop.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003b_inventory_storage_shop.sql) dirancang idempotent untuk MariaDB `10.4.32` (`ADD COLUMN IF NOT EXISTS`, `CREATE TABLE IF NOT EXISTS`, seed `id` eksplisit + `ON DUPLICATE KEY UPDATE`, plus query verifikasi read-only di akhir) dan **hanya dijalankan manual oleh pemilik sebagai `root`** setelah backup `mysqldump --result-file`.

### 1.0 Penyelarasan Tipe FK & Kolom Eksisting (`001`–`003a`)

Verifikasi langsung terhadap [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), dan [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql):

| Tabel Eksisting | Kolom & Definisi Nyata Saat Ini | Relevansi pada `003b` |
| :--- | :--- | :--- |
| `users` ([001_init.sql:7-15](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L7-L15)) | `id INT UNSIGNED NOT NULL AUTO_INCREMENT` | FK `storages.created_by_user_id`, `shops.created_by_user_id` (`INT UNSIGNED NULL`, `ON DELETE SET NULL`). |
| `characters` ([001_init.sql:17-36](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L17-L36)) | `id INT UNSIGNED NOT NULL AUTO_INCREMENT`, `cash INT`, `bank INT` | FK `dropped_items.dropped_by_char_id` (`INT UNSIGNED NULL`, `ON DELETE SET NULL`), kunci baris `FOR UPDATE`. |
| `items` ([001_init.sql:38-47](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L38-L47) + [002_m1_core_rp.sql:35-38](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L35-L38)) | **9 kolom eksisting:** `id INT UNSIGNED`, `code VARCHAR(32) UNIQUE`, `display_name VARCHAR(48)`, `max_stack SMALLINT UNSIGNED DEFAULT 20`, `heal_amount FLOAT`, `armour_amount FLOAT`, `hunger_amount FLOAT` *(002)*, `thirst_amount FLOAT` *(002)*, `stress_relief FLOAT` *(002)* | Seluruh 9 kolom dipertahankan tanpa mengubah nama/tipe; `003b` hanya menambah 7 kolom baru sesudah `stress_relief` (`ADD COLUMN IF NOT EXISTS`). |
| `character_inventory` ([001_init.sql:49-57](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L49-L57)) | `character_id INT UNSIGNED`, `slot TINYINT UNSIGNED`, `item_id INT UNSIGNED`, `quantity SMALLINT UNSIGNED DEFAULT 1`, `PRIMARY KEY (character_id, slot)` | Dipertahankan utuh (0 perubahan struktur merusak); `storage_items` memakai tipe `slot`/`quantity` identik dan batas aman SQL `<= LEAST(max_stack, 32767)`. |
| `audit_logs` ([002_m1_core_rp.sql:66-80](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L66-L80)) | `category VARCHAR(24)`, `action VARCHAR(48)`, `actor_user_id`, `actor_char_id`, `target_user_id`, `target_char_id` (`INT UNSIGNED NULL`), `summary VARCHAR(255)` | Seluruh mutasi item, storage, admin, dan pembelian warung dicatat memakai `NULLIF(%d, 0)` (0 `%s`). |
| `bank_transactions` ([003a_economy.sql:45-66](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql#L45-L66)) | `owner_char_id INT UNSIGNED NOT NULL` (FK `RESTRICT`), `tx_type VARCHAR(24)`, `wallet ENUM('cash','bank')`, `balance_after INT` | Diisi secara atomik oleh `Econ_ChargeWithGrant` (`tx_type = 'shop_buy'`) di dalam transaksi tunggal pembelian warung. |

### 1.1 Perluasan Tabel `items` (`InnoDB`, `utf8mb4_unicode_ci`)

Berdasarkan 9 kolom eksisting (`id`, `code`, `display_name`, `max_stack`, `heal_amount`, `armour_amount`, `hunger_amount`, `thirst_amount`, `stress_relief`), migrasi `003b` menambahkan 7 kolom baru secara idempotent (`AFTER stress_relief`):

| Urutan | Operasi Idempotent (`ALTER TABLE items`) | Tipe & Batasan | Keterangan |
| :-: | :--- | :--- | :--- |
| 1 | `ADD COLUMN IF NOT EXISTS category` | `VARCHAR(24) NOT NULL DEFAULT 'consumable'` | Kategori (`consumable`, `medical`, `armor`, `tool`, `material`, `misc`) untuk filter UI & toko. |
| 2 | `ADD COLUMN IF NOT EXISTS weight_gram` | `INT UNSIGNED NOT NULL DEFAULT 250` | Berat per 1 unit dalam **gram** (integer bulat; tas pemain default maks `20.000` g = `20 kg`). |
| 3 | `ADD COLUMN IF NOT EXISTS icon_file` | `VARCHAR(64) NOT NULL DEFAULT ''` | Nama file ikon relatif di `pages/inventory/images/` (divalidasi whitelist & terdaftar di `ui/assets-keep.json`). |
| 4 | `ADD COLUMN IF NOT EXISTS world_model` | `INT UNSIGNED NOT NULL DEFAULT 1279` | ID objek SA-MP saat item dijatuhkan ke tanah (default `1279` paket kecil). |
| 5 | `ADD COLUMN IF NOT EXISTS description` | `VARCHAR(128) NOT NULL DEFAULT ''` | Deskripsi efek item otoritatif (menggantikan teks hardcoded lama di `inventory.js`). |
| 6 | `ADD COLUMN IF NOT EXISTS droppable` | `TINYINT UNSIGNED NOT NULL DEFAULT 1` | `1` = boleh di-drop ke tanah, `0` = item terikat karakter. |
| 7 | `ADD COLUMN IF NOT EXISTS storable` | `TINYINT UNSIGNED NOT NULL DEFAULT 1` | `1` = boleh disimpan ke `storages`, `0` = tidak boleh disimpan. |

#### Verifikasi Ikon Item 1–8 terhadap `ui/src/pages/inventory/images/` & `ui/assets-keep.json`

Hasil pemeriksaan langsung direktori [ui/src/pages/inventory/images/](file:///d:/SERVER_SAMP_CEF/ui/src/pages/inventory/images) dan [ui/assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json):
- **Temuan ikon yang TIDAK ADA pada rancangan awal:**
  - `coffee.png` / `coffee_cup.png` (untuk item 5 awal `coffee_cup`) — **TIDAK ADA**.
  - `sandwich.png` (untuk item 6 awal `sandwich`) — **TIDAK ADA**.
  - `repair_kit.png` (untuk item 8 awal `repair_kit`) — **TIDAK ADA**.
- **Temuan ikon yang ADA:** `water.png`, `burger.png`, `medikit.png` *(ejaan `medikit`, bukan `medkit`)*, `armour.png`, `bandage.png`, `sprunk.png`, `burger_chicken.png`, `advancedkit.png` *(juga tersedia `donut.png`, `fries.png`, `pizza_ham_slice.png`, `WEAPON_WRENCH.png`)*.

**Katalog Final Seed `items` (`id = 1..8`, idempotent via `ON DUPLICATE KEY UPDATE`):**

| ID | `code` | `display_name` | Kategori | Berat (g) | `max_stack` | Efek (`HP / Arm / Hun / Thi / Str`) | `icon_file` (Terverifikasi ADA) | Status `ui/assets-keep.json` |
| :-: | :--- | :--- | :--- | :-: | :-: | :--- | :--- | :--- |
| 1 | `water_bottle` | Air Mineral | `consumable` | 250 | 10 | `+5 / 0 / 0 / +35 / -5` | `water.png` | Sudah terdaftar |
| 2 | `fried_rice` | Nasi Goreng | `consumable` | 350 | 10 | `+10 / 0 / +40 / 0 / -5` | `burger.png` | Sudah terdaftar |
| 3 | `medkit` | Kotak P3K | `medical` | 600 | 5 | `+50 / 0 / 0 / 0 / 0` | `medikit.png` | Sudah terdaftar |
| 4 | `kevlar_vest` | Rompi Anti Peluru | `armor` | 2500 | 2 | `0 / +50 / 0 / 0 / 0` | `armour.png` | Sudah terdaftar |
| 5 | `sprunk_can` *(pengganti `coffee_cup`)* | Minuman Soda Sprunk | `consumable` | 330 | 10 | `+5 / 0 / 0 / +45 / -5` | `sprunk.png` | **Tambah di Tahap B** |
| 6 | `chicken_burger` *(pengganti `sandwich`)* | Burger Ayam | `consumable` | 300 | 10 | `+12 / 0 / +45 / 0 / -5` | `burger_chicken.png` | **Tambah di Tahap B** |
| 7 | `bandage` | Perban Medis | `medical` | 150 | 10 | `+20 / 0 / 0 / 0 / 0` | `bandage.png` | **Tambah di Tahap B** |
| 8 | `repair_kit` | Kotak Perkakas | `tool` | 1500 | 3 | `0 / 0 / 0 / 0 / 0` *(siap dipakai Irisan 3 Kendaraan)* | `advancedkit.png` *(pengganti `repair_kit.png`)* | **Tambah di Tahap B** |

**Daftar final `keep` di [ui/assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json) untuk Tahap B (8 file, seluruhnya terverifikasi ada):**
- `pages/inventory/images/water.png`
- `pages/inventory/images/burger.png`
- `pages/inventory/images/medikit.png`
- `pages/inventory/images/armour.png`
- `pages/inventory/images/sprunk.png`
- `pages/inventory/images/burger_chicken.png`
- `pages/inventory/images/bandage.png`
- `pages/inventory/images/advancedkit.png`

*(Halaman `ui/src/pages/shop/` merujuk ikon yang sama secara relatif `../inventory/images/<icon_file>` dan memvalidasi nama file terhadap whitelist 8 ikon / daftar katalog terpercaya agar tidak menduplikasi aset di `rp_ui.pak`.)*

---

### 1.2 Tabel Baru: `dropped_items` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `BIGINT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `item_id` | `INT UNSIGNED` | NO | — | FK ke `items(id)` `ON DELETE RESTRICT` |
| `quantity` | `SMALLINT UNSIGNED` | NO | — | Jumlah unit (`1..LEAST(max_stack, 32767)`) |
| `dropped_by_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter yang menjatuhkan (FK `characters(id)` `ON DELETE SET NULL`) |
| `pos_x`, `pos_y`, `pos_z` | `FLOAT` | NO | — | Koordinat jatuh di dunia *(koordinat 3D, bukan uang/berat)* |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `expires_at` | **`DATETIME`** | NO | — | Waktu kedaluwarsa (`DATE_ADD(NOW(), INTERVAL 30 MINUTE)`) |
| `created_at` | `DATETIME` | NO | `CURRENT_TIMESTAMP` | Waktu jatuh |

- **Mengapa `expires_at` WAJIB memakai `DATETIME` (bukan `TIMESTAMP`) pada MariaDB `10.4.32`:**
  1. **Batas Tahun 2038 (Y2038):** `TIMESTAMP` pada MariaDB 10.4 bertipe 32-bit (`1970-01-01 00:00:01` s.d. `2038-01-19 03:14:07 UTC`), sedangkan `DATETIME` aman hingga `9999-12-31 23:59:59`.
  2. **Jebakan `explicit_defaults_for_timestamp = OFF` (default MariaDB 10.4):** kolom `TIMESTAMP NOT NULL` pertama tanpa `DEFAULT` eksplisit otomatis diberi `DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP` oleh MariaDB 10.4. Jika suatu saat terjadi `UPDATE` pada baris tersebut (atau urutan kolom berubah), `expires_at` dapat diam-diam tertimpa waktu sekarang.
  3. **Ketergantungan `session.time_zone` & ambiguitas DST:** `TIMESTAMP` dikonversi bolak-balik antara UTC dan `session.time_zone`; perubahan zona waktu host OS/MySQL dapat membuat item jatuh kedaluwarsa lebih cepat atau bertahan jauh lebih lama. `DATETIME` menyimpan nilai dinding-jam konsisten yang langsung sejalan dengan `NOW()` / `DATE_ADD(NOW(), INTERVAL 30 MINUTE)`.
- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `KEY idx_drop_world_exp (virtual_world, interior, expires_at)` *(pencarian sekitar & startup load)*
  - `KEY idx_drop_char_exp (dropped_by_char_id, expires_at)` *(cek cepat batas drop aktif per pemain)*
  - `KEY idx_drop_expires (expires_at)` *(pembersihan berkala)*
  - `CONSTRAINT fk_drop_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT`
  - `CONSTRAINT fk_drop_char FOREIGN KEY (dropped_by_char_id) REFERENCES characters (id) ON DELETE SET NULL`
- **Siklus Hidup Drop (Satu Sumber Waktu = Jam DB MariaDB `NOW()`, Batas Per Pemain, Startup Reload & Pembersihan Berkala):**
  - **Aturan satu sumber waktu (anti-clock-drift):** seluruh perhitungan kedaluwarsa drop (`insert`, validasi `pickup`, startup reload, dan pembersihan berkala) **WAJIB** menggunakan jam database MariaDB (`NOW()` / `expires_at`), **BUKAN** `GetTickCount()` atau `gettime()` di Pawn!
  - **Batas per pemain:** `INV_MAX_DROPS_PER_CHAR = 10` drop aktif bersamaan per karakter (selain batas global `INV_MAX_DROPPED = 256`), ditegakkan di cache DAN diverifikasi ulang di dalam transaksi SQL (`SELECT COUNT(*) ... WHERE dropped_by_char_id = %d AND expires_at > @now_ts FOR UPDATE`).
  - **Startup reload (`OnGameModeInit` setelah DB + katalog `items` siap):**
    1. Hapus drop kedaluwarsa berdasarkan waktu DB: `DELETE FROM dropped_items WHERE expires_at <= NOW();` (async).
    2. Muat drop yang belum kedaluwarsa menurut waktu DB: `SELECT id, item_id, quantity, dropped_by_char_id, pos_x, pos_y, pos_z, interior, virtual_world FROM dropped_items WHERE expires_at > NOW() ORDER BY id ASC LIMIT 256;`
    3. Rekonstruksi array memori `gDropped[]`, objek Streamer (`items.world_model`), dan 3D Text Label sehingga seluruh drop aktif bertahan pasca-restart server.
  - **Pembersihan berkala (timer 60 detik berbasis waktu DB):**
    - Server **tidak** memakai `GetTickCount()` untuk menentukan kapan drop kedaluwarsa. Setiap 60 detik, server mengirim query read ke `gDbHandle`:
      `SELECT id FROM dropped_items WHERE expires_at <= NOW() ORDER BY id ASC LIMIT 64;`
    - Untuk setiap `id` yang kembali dari DB dan sedang `!dropClaiming`: hancurkan objek Streamer + 3D Text Label + lepaskan slot `gDropped[]`, lalu hapus barisnya di DB dengan syarat waktu DB yang sama (`DELETE FROM dropped_items WHERE id = %d AND expires_at <= NOW();`). Konsisten 100% dengan waktu insert dan validasi pickup!

---

### 1.3 Tabel Baru: `storages` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `owner_type` | `ENUM('personal_locker','shared_locker','vehicle','property','faction')` | NO | — | Jenis kontainer terpadu (final untuk Irisan 2–6) |
| `owner_id` | `INT UNSIGNED` | NO | — | ID entitas pemilik (`characters.id` untuk `personal_locker`, ID loker untuk `shared_locker`, `vehicles.id` di M3, `properties.id` di M4, `factions.id` di M6) |
| `label` | `VARCHAR(48)` | NO | `'Penyimpanan'` | Nama tampilan kontainer |
| `max_slots` | `TINYINT UNSIGNED` | NO | `20` | Jumlah slot maksimum (`1..30`) |
| `max_weight_gram` | `INT UNSIGNED` | NO | `50000` | Batas bobot total dalam gram (default `50 kg`) |
| `pos_x`, `pos_y`, `pos_z` | `FLOAT` | YES | `NULL` | Koordinat untuk loker stasioner (`NULL` untuk kontainer bergerak seperti bagasi kendaraan) |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK ke `users(id)` `ON DELETE SET NULL` |
| `created_at` | `DATETIME` | NO | `CURRENT_TIMESTAMP` | Waktu dibuat |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `UNIQUE KEY uq_storages_owner (owner_type, owner_id)` *(menjamin tepat 1 kontainer per pemilik/entitas)*
  - `KEY idx_storages_world_int (virtual_world, interior)`
  - `CONSTRAINT fk_storages_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL`
- **Semantik Tipe Loker pada Irisan 2:**
  - `shared_locker`: loker stasioner yang dapat diakses bersamaan oleh pemain yang berada dalam jarak `<= 2.5m` (mendukung pengujian skenario anti-race multi-pemain). Seed idempotent awal (`id = 1..2`): **Loker Bersama Stasiun Unity** (`owner_type = 'shared_locker', owner_id = 1`) dan **Loker Bersama Balai Kota** (`owner_type = 'shared_locker', owner_id = 2`).
  - `personal_locker`: loker pribadi per karakter (`owner_type = 'personal_locker', owner_id = charId`), dibuat otomatis on-demand secara idempotent (`INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('personal_locker', %d, 'Loker Pribadi', 20, 50000)`) ketika karakter membuka `/loker pribadi` di titik loker stasiun.
  - `vehicle`, `property`, `faction`: dicadangkan untuk Irisan 3, 4, dan 6 tanpa perlu `ALTER TABLE` ulang dan **tidak memiliki Foreign Key** pada `003b` karena tabel pemiliknya (`vehicles`, `properties`, `factions`) belum dibuat.
- **Aturan Baris Yatim (*Orphan Rows*) & Cara Mendeteksinya:**
  - **Mengapa bisa timbul baris yatim:** karena `storages.owner_id` bersifat polimorfik (tidak memakai FK ke tabel pemilik yang berbeda-beda/belum ada), penghapusan keras pada baris pemilik tidak otomatis memicu `ON DELETE CASCADE` ke `storages`.
  - **Aturan wajib saat pemilik dihapus:**
    1. **Karakter (`personal_locker`):** karakter tidak boleh dihapus keras (lihat [ECONOMY.md §1.3](file:///d:/SERVER_SAMP_CEF/docs/port/ECONOMY.md#L143-L144) — `bank_transactions` memakai `ON DELETE RESTRICT`, penghapusan karakter wajib soft-delete). Jika pada kasus pemeliharaan khusus karakter dihapus, `storages` terkait wajib dibersihkan dalam transaksi yang sama.
    2. **Kendaraan / Properti / Faksi (Irisan 3, 4, 6):** setiap prosedur penghapusan permanen pemilik (`DELETE` kendaraan/properti/faksi) **WAJIB** menghapus kontainernya di dalam **transaksi atomik yang sama**:
       `DELETE FROM storages WHERE owner_type = '<tipe>' AND owner_id = %d;` (yang otomatis memicu `ON DELETE CASCADE` ke `storage_items`) disertai pencatatan ringkasan isi ke `audit_logs`.
    3. **Blokir akses runtime:** server tidak pernah membuka `storages` berdasarkan `storage_id` mentah saja; otorisasi selalu memverifikasi entitas pemilik masih eksis dan aktif sehingga baris yatim tidak dapat diakses pemain.
  - **Cara mendeteksi baris yatim (query audit read-only untuk pemeriksaan rutin & rekonsiliasi):**
    ```sql
    -- 1. Deteksi personal_locker yatim (karakter pemilik tidak ada di tabel characters)
    SELECT s.id, s.owner_id, s.label, COUNT(si.slot) AS occupied_slots, COALESCE(SUM(si.quantity), 0) AS total_qty
      FROM storages s
      LEFT JOIN characters c ON c.id = s.owner_id
      LEFT JOIN storage_items si ON si.storage_id = s.id
     WHERE s.owner_type = 'personal_locker' AND c.id IS NULL
     GROUP BY s.id;

    -- 2. Pada 003b (sebelum Irisan 3/4/6 aktif): pastikan belum ada baris owner_type masa depan
    SELECT id, owner_type, owner_id, label
      FROM storages
     WHERE owner_type IN ('vehicle', 'property', 'faction');

    -- 3. Setelah Irisan 3/4/6 hadir, jalankan LEFT JOIN sepadan ke tabel pemiliknya:
    --    WHERE s.owner_type = 'vehicle'  AND v.id IS NULL  (LEFT JOIN vehicles v)
    --    WHERE s.owner_type = 'property' AND p.id IS NULL  (LEFT JOIN properties p)
    --    WHERE s.owner_type = 'faction'  AND f.id IS NULL  (LEFT JOIN factions f)
    ```

---

### 1.4 Tabel Baru: `storage_items` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `storage_id` | `INT UNSIGNED` | NO | — | FK ke `storages(id)` `ON DELETE CASCADE` |
| `slot` | `TINYINT UNSIGNED` | NO | — | Indeks slot (`0..max_slots - 1`) |
| `item_id` | `INT UNSIGNED` | NO | — | FK ke `items(id)` `ON DELETE RESTRICT` |
| `quantity` | `SMALLINT UNSIGNED` | NO | — | Jumlah unit (`1..LEAST(max_stack, 32767)`) |

- **Indeks & FK:** `PRIMARY KEY (storage_id, slot)`, `KEY idx_sitems_item (item_id)`, `fk_sitems_storage (ON DELETE CASCADE)`, `fk_sitems_item (ON DELETE RESTRICT)`.

---

### 1.5 Tabel Baru: `shops` & `shop_items` (`InnoDB`, `utf8mb4_unicode_ci`)

**Tabel `shops`:**

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `code` | `VARCHAR(32)` | NO | — | Kode unik (`warung_unity`, `warung_idlewood`, `apotek_pershing`) |
| `label` | `VARCHAR(48)` | NO | — | Nama warung/toko |
| `shop_type` | `ENUM('warung','farmasi','perkakas')` | NO | `'warung'` | Jenis toko |
| `pos_x`, `pos_y`, `pos_z`, `rot_z` | `FLOAT` | NO | `0.0` | Koordinat titik interaksi + 3D label / aktor |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK `users(id)` `ON DELETE SET NULL` |
| `created_at` | `DATETIME` | NO | `CURRENT_TIMESTAMP` | Waktu dibuat |

- **Indeks & FK:** `PRIMARY KEY (id)`, `UNIQUE KEY uq_shops_code (code)`, `KEY idx_shops_world_int (virtual_world, interior)`, `fk_shops_creator`.
- **Seed Awal (3 Titik Toko Idempotent `id = 1..3`):** Warung 24/7 Unity Station (`warung`), Warung Idlewood (`warung`), Apotek Pershing Square (`farmasi`).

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
| `SELECT`, `INSERT`, `UPDATE`, `DELETE` | **Sudah ada (tidak berubah)** | Memuat katalog `items`, `shops`, `shop_items`, `dropped_items`, `storages`, serta seluruh transaksi atomik pindah/tumpuk/drop/pickup/storage/belanja + `bank_transactions` + `audit_logs`. |
| `CREATE TEMPORARY TABLES`, `LOCK TABLES` | **Sudah ada (tidak berubah)** | Backup `mysqldump` & smoke test runtime tabel sementara pada Tahap B; tidak dipakai runtime produksi. |
| `CREATE`, `ALTER`, `DROP`, `EXECUTE`, `SUPER` | **DILARANG / TIDAK PERLU** | Migrasi `003b` dijalankan manual oleh pemilik sebagai `root`. |

---

## 3. Aturan Transaksi Atomik, Anti-Duplikasi Item & Anti-Race

### 3.1 Disiplin Mutlak Batch SQL (Anti-Variabel Sisa & Anti-Korupsi Slot)

Seluruh batch multi-statement pada `gEconDbHandle` (`MULTI_STATEMENTS = true`, `POOL_SIZE = 1`, `AUTO_RECONNECT = true`, `utf8mb4`) **WAJIB** memenuhi 6 aturan keras berikut:

1. **Reset Penuh Variabel Sesi di Awal Setiap Batch:** karena variabel `@var` bertahan sepanjang koneksi `POOL_SIZE = 1` dan `SELECT ... INTO @var` **tidak mengubah `@var`** bila 0 baris cocok, setiap batch WAJIB diawali:
   ```sql
   ROLLBACK;
   START TRANSACTION;
   SET @now_ts = NOW(), @ok = 0, @reason = 0, /* seluruh @var yang dipakai di batch = NULL atau 0 */;
   ```
2. **Prasyarat Mutasi Selalu di Klausa `WHERE`:** setiap `UPDATE`, `DELETE`, dan `INSERT ... SELECT` wajib menyertakan syarat entitas (`character_id`, `slot`, `item_id`, `quantity`, `expires_at > @now_ts`, batas stack `LEAST(@max_stack, 32767)`) langsung pada klausa `WHERE`-nya, **bukan hanya mengandalkan `@flag = 1`**.
3. **Nilai Item Bersumber dari Pembacaan DB Terkunci:** kolom seperti `dropped_items.item_id` atau `storage_items.item_id` **selalu** diisi dari variabel hasil `SELECT ... FOR UPDATE` (`@s_item`, `@d_item`) yang sebelumnya di-reset ke `NULL` dan dicocokkan dengan `item_id = %d` pada klausa `WHERE`.
4. **Dilarang `ON DUPLICATE KEY UPDATE` untuk Penambahan Item:** penambahan item ke `character_inventory` maupun `storage_items` (pada pickup, deposit, withdraw, admin grant, maupun pembelian warung) **TIDAK BOLEH** memakai `ON DUPLICATE KEY UPDATE quantity = quantity + ...` karena bisa secara diam-diam menambah jumlah ke `item_id` berbeda bila cache slot usang. Sebagai gantinya, server memilih `dstSlot` dari cache, lalu SQL memverifikasi kondisi aktual slot terkunci dan menjalankan **tepat satu** dari 2 jalur yang saling eksklusif:
   - **Slot kosong (`@dst_item IS NULL`):** `INSERT INTO ... SELECT ... FROM DUAL WHERE ... AND @dst_item IS NULL AND @src_item IS NOT NULL;` (tanpa `IGNORE` dan tanpa `ON DUPLICATE KEY UPDATE` — bila terjadi benturan PK tak terduga, InnoDB melempar `ERROR 1062` yang langsung membatalkan batch sebelum `COMMIT;` -> `ROLLBACK;`).
   - **Slot berisi item sama (`@dst_item = @src_item`):** `UPDATE ... SET quantity = quantity + @add_qty WHERE owner = %d AND slot = %d AND item_id = @src_item AND quantity = @dst_qty AND (quantity + @add_qty) <= LEAST(@max_stack, 32767);`
   - Jika verifikasi gagal (slot ternyata berisi item lain, stack penuh, `quantity + qty > 32767`, atau bobot akumulatif melebihi batas): **`@ok = 0`**, `@reason` terisi kode alasan jujur, **0 mutasi terjadi**, server mengirim pesan jujur ke UI, dan server **memuat ulang state otoritatif dari DB** (`inv:sync` / `inv:storage_sync`) agar cache & UI segera sinkron.
5. **Validasi Result Set & Rollback 3 Lapis:** setiap callback wajib memanggil `Econ_AssertResultSet(cbName, INV_RS_*)` dengan konstanta jumlah result set yang terverifikasi pada smoke test runtime tabel sementara di Tahap B. Jika meleset atau terjadi `OnQueryError`, segera kirim `ROLLBACK;` sebelum melepas lock.
6. **Format SQL Ketat & Lock Tanpa Timer:** **0 `%s`** (`%d` untuk integer/ID/berat/qty/uang, `%e` untuk string tersanitasi, `NULLIF(%d, 0)` untuk ID nullable; `%f` hanya untuk koordinat dunia 3D tervalidasi). Lock `pInvTxBusy` diset `true` tepat sebelum `mysql_tquery` dan **HANYA** dilepas pada callback selesai, `OnEconRollbackDone`, `OnEconErrorRollbackDone`, reconnect, atau `OnPlayerDisconnect` (bersamaan increment `epSessionSeq`).

---

### 3.2 Template SQL Atomik per Operasi Item

#### A. Memindahkan, Menukar, Menumpuk & Memisah Slot di Dalam Tas (`inv:move` / `inv:split`)
- **Validasi awal:** `srcSlot != dstSlot`, keduanya `0..INV_MAX_SLOTS - 1`, `amount >= 1 && amount <= srcQty`, `!pInvTxBusy`, `!pKnockedDown`, cooldown `300 ms`.
- **Template SQL (`INV_RS_MOVE`):**
  ```sql
  ROLLBACK;
  START TRANSACTION;
  SET @s_item = NULL, @s_qty = 0, @max_stack = 0,
      @d_item = NULL, @d_qty = 0,
      @mode = 0, @move = 0, @src_ok = 0, @dst_ok = 0, @ok = 0, @reason = 0;

  -- Kunci baris karakter terlebih dahulu (serialisasi per-karakter), lalu baca & kunci slot sumber & tujuan
  SELECT id INTO @char_lock FROM characters WHERE id = %d FOR UPDATE;
  SELECT ci.item_id, ci.quantity, i.max_stack
    INTO @s_item, @s_qty, @max_stack
    FROM character_inventory ci
    JOIN items i ON i.id = ci.item_id
   WHERE ci.character_id = %d AND ci.slot = %d
   FOR UPDATE;
  SELECT item_id, quantity
    INTO @d_item, @d_qty
    FROM character_inventory
   WHERE character_id = %d AND slot = %d
   FOR UPDATE;

  -- mode: 1=pindah/pisah ke kosong, 2=tumpuk item sama, 3=tukar penuh item berbeda
  SET @mode = IF(
      @s_item IS NULL OR @s_item <> %d OR @s_qty < %d, 0,
      IF(@d_item IS NULL AND %d <= LEAST(@max_stack, 32767), 1,
      IF(@d_item = @s_item AND (@d_qty + %d) <= LEAST(@max_stack, 32767), 2,
      IF(@d_item IS NOT NULL AND @d_item <> @s_item AND %d = @s_qty, 3, 0)))
  );
  SET @reason = IF(@mode > 0, 0, IF(@s_item IS NULL OR @s_item <> %d OR @s_qty < %d, 1, 2));

  -- Mode 1 & 2: kurangi/hapus sumber dengan klausa WHERE lengkap
  DELETE FROM character_inventory
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND quantity = @s_qty
     AND @mode IN (1, 2) AND @s_qty = %d;
  SET @src_ok = ROW_COUNT();

  UPDATE character_inventory
     SET quantity = quantity - %d
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND quantity = @s_qty
     AND @mode IN (1, 2) AND @s_qty > %d AND @src_ok = 0;
  SET @src_ok = @src_ok + ROW_COUNT();

  -- Mode 1: sisipkan ke slot tujuan kosong (tanpa ON DUPLICATE KEY UPDATE / IGNORE)
  INSERT INTO character_inventory (character_id, slot, item_id, quantity)
  SELECT %d, %d, @s_item, %d FROM DUAL
   WHERE @mode = 1 AND @src_ok = 1 AND @d_item IS NULL AND @s_item IS NOT NULL;
  SET @dst_ok = ROW_COUNT();

  -- Mode 2: tumpuk ke slot tujuan berisi item sama + cek max_stack & 32767 di WHERE
  UPDATE character_inventory
     SET quantity = quantity + %d
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND quantity = @d_qty
     AND @mode = 2 AND @src_ok = 1 AND @dst_ok = 0
     AND (quantity + %d) <= LEAST(@max_stack, 32767);
  SET @dst_ok = @dst_ok + ROW_COUNT();

  -- Mode 3: tukar penuh 2 slot dalam 1 UPDATE atomik (syarat kedua slot diverifikasi di WHERE)
  UPDATE character_inventory
     SET item_id  = CASE slot WHEN %d THEN @d_item ELSE @s_item END,
         quantity = CASE slot WHEN %d THEN @d_qty  ELSE @s_qty  END
   WHERE character_id = %d
     AND ((slot = %d AND item_id = @s_item AND quantity = @s_qty)
       OR (slot = %d AND item_id = @d_item AND quantity = @d_qty))
     AND @mode = 3;
  SET @ok = IF((@mode IN (1, 2) AND @src_ok = 1 AND @dst_ok = 1) OR (@mode = 3 AND ROW_COUNT() = 2), 1, 0);

  COMMIT;
  SELECT @ok AS ok, @reason AS reason;
  ```
- **Sinkronisasi pasca-commit:** baik `@ok = 1` maupun `@ok = 0` (cache usang/stack penuh), server memuat ulang slot tas dari `SELECT slot, item_id, quantity FROM character_inventory WHERE character_id = %d ORDER BY slot ASC` dan mengirim `inv:sync` + `inv:feedback` ke UI.

---

#### B. Menjatuhkan Item ke Tanah (`inv:drop` -> `dropped_items`)
- **Validasi awal:** `item.droppable == 1`, `1 <= amount <= srcQty`, `activeDropsByChar < INV_MAX_DROPS_PER_CHAR` (`10`), `totalActiveDrops < INV_MAX_DROPPED` (`256`), `!pInvTxBusy`, `!pKnockedDown`, pemain tidak di dalam kendaraan, cooldown `800 ms`.
- **Template SQL (`INV_RS_DROP` — anti-cache-usang & `dropped_items.item_id` dari pembacaan DB terkunci):**
  ```sql
  ROLLBACK;
  START TRANSACTION;
  SET @now_ts = NOW(), @char_lock = NULL,
      @s_item = NULL, @s_qty = 0, @droppable = 0,
      @active_drops = 0, @can_drop = 0,
      @del_ok = 0, @upd_ok = 0, @src_ok = 0,
      @ins_ok = 0, @drop_id = 0, @ok = 0, @reason = 0;

  -- Kunci karakter agar batas drop per pemain tidak bisa ditembus serentak
  SELECT id INTO @char_lock FROM characters WHERE id = %d FOR UPDATE;

  -- Baca otoritatif isi slot sumber + flag droppable (FOR UPDATE)
  SELECT ci.item_id, ci.quantity, i.droppable
    INTO @s_item, @s_qty, @droppable
    FROM character_inventory ci
    JOIN items i ON i.id = ci.item_id
   WHERE ci.character_id = %d AND ci.slot = %d
   FOR UPDATE;

  -- Hitung jumlah drop aktif karakter ini di DB
  SELECT COUNT(*) INTO @active_drops
    FROM dropped_items
   WHERE dropped_by_char_id = %d AND expires_at > @now_ts
   FOR UPDATE;

  -- Cocokkan item_id terhadap expectedItemId (%d) agar cache usang ditolak!
  SET @can_drop = IF(
      @s_item IS NOT NULL AND @s_item = %d AND @droppable = 1
      AND @s_qty >= %d AND @active_drops < %d,
      1, 0
  );
  SET @reason = IF(@can_drop = 1, 0,
      IF(@active_drops >= %d, 3,
      IF(@s_item IS NOT NULL AND @droppable = 0, 2, 1)));

  -- Mutasi character_inventory dengan seluruh prasyarat di klausa WHERE
  DELETE FROM character_inventory
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND item_id = %d
     AND quantity = @s_qty AND quantity = %d AND @can_drop = 1;
  SET @del_ok = ROW_COUNT();

  UPDATE character_inventory
     SET quantity = quantity - %d
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND item_id = %d
     AND quantity = @s_qty AND quantity > %d AND @can_drop = 1 AND @del_ok = 0;
  SET @upd_ok = ROW_COUNT();
  SET @src_ok = @del_ok + @upd_ok;

  -- dropped_items.item_id WAJIB memakai @s_item hasil baca DB terkunci!
  INSERT INTO dropped_items
      (item_id, quantity, dropped_by_char_id, pos_x, pos_y, pos_z, interior, virtual_world, expires_at, created_at)
  SELECT @s_item, %d, %d, %f, %f, %f, %d, %d, DATE_ADD(@now_ts, INTERVAL %d MINUTE), @now_ts
    FROM DUAL
   WHERE @src_ok = 1 AND @s_item IS NOT NULL AND @s_item = %d;
  SET @ins_ok = ROW_COUNT();
  SET @drop_id = IF(@ins_ok = 1, LAST_INSERT_ID(), 0);
  SET @ok = IF(@src_ok = 1 AND @ins_ok = 1 AND @drop_id > 0, 1, 0);

  INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
  SELECT 'inventory', 'drop', NULLIF(%d, 0), %d, NULL, NULL, '%e'
    FROM DUAL WHERE @ok = 1;

  COMMIT;
  SELECT @ok AS ok, @reason AS reason, @drop_id AS drop_id, COALESCE(@s_item, 0) AS item_id, @active_drops AS active_drops;
  ```
- **Aturan Spawn Objek Dunia & Disconnect Safety:** objek Streamer (`world_model`) + 3D Text Label **HANYA** dibuat di callback ketika `ok == 1 && drop_id > 0` (dan tetap dibuat walau pemain sudah disconnect, karena item memang sudah sah di `dropped_items`!). Jika `ok == 0` (mis. `reason = 1` cache usang atau `reason = 3` batas drop `10/10` tercapai), server mengirim pesan jujur dan memuat ulang tas dari DB (`Inv_LoadFromDb`).

---

#### C. Mengambil Item dari Tanah (`inv:pickup` / `/ambil` — Anti-Race & Anti-Tertukar Slot)
- **Validasi awal:** jarak `<= 2.5m`, `interior` & `virtual_world` cocok, `!pInvTxBusy`, `!pKnockedDown`, `gDropped[idx][dropClaiming] == false`. Server memilih **`dstSlot`** kandidat dari cache (`gPlayerInv[playerid]`): prioritaskan slot berisi `item_id` sama dengan ruang stack cukup (`qty + dropQty <= maxStack`), jika tidak ada pilih slot kosong pertama (`0..19`). Jika tidak ada slot kandidat sama sekali di cache, tolak cepat sebelum query.
- **Kunci 2 Lapis:** set `gDropped[idx][dropClaiming] = true` & `pInvTxBusy = true` sebelum kirim query; lalu InnoDB memverifikasi mutlak seluruh syarat di SQL.
- **Template SQL (`INV_RS_PICKUP` — 0 `ON DUPLICATE KEY UPDATE`):**
  ```sql
  ROLLBACK;
  START TRANSACTION;
  SET @now_ts = NOW(), @char_lock = NULL,
      @d_item = NULL, @d_qty = 0, @item_weight = 0, @max_stack = 0,
      @cur_weight = 0, @dst_item = NULL, @dst_qty = 0,
      @can_fit = 0, @del_ok = 0, @ins_ok = 0, @upd_ok = 0, @ok = 0, @reason = 0;

  -- Urutan kunci tetap: characters -> dropped_items -> character_inventory
  SELECT id INTO @char_lock FROM characters WHERE id = %d FOR UPDATE;

  SELECT d.item_id, d.quantity, i.weight_gram, i.max_stack
    INTO @d_item, @d_qty, @item_weight, @max_stack
    FROM dropped_items d
    JOIN items i ON i.id = d.item_id
   WHERE d.id = %d AND d.expires_at > @now_ts
   FOR UPDATE;

  SELECT COALESCE(SUM(ci.quantity * it.weight_gram), 0)
    INTO @cur_weight
    FROM character_inventory ci
    JOIN items it ON it.id = ci.item_id
   WHERE ci.character_id = %d
   FOR UPDATE;

  SELECT item_id, quantity
    INTO @dst_item, @dst_qty
    FROM character_inventory
   WHERE character_id = %d AND slot = %d
   FOR UPDATE;

  -- SQL memverifikasi: slot kosong ATAU item sama, stack <= LEAST(max_stack, 32767), berat <= batas
  SET @can_fit = IF(
      @d_item IS NOT NULL AND @d_qty >= 1
      AND %d >= 0 AND %d < %d
      AND (@cur_weight + (@d_qty * @item_weight)) <= %d
      AND (
          (@dst_item IS NULL AND @d_qty <= LEAST(@max_stack, 32767))
          OR
          (@dst_item = @d_item AND (@dst_qty + @d_qty) <= LEAST(@max_stack, 32767))
      ),
      1, 0
  );
  -- reason: 1=sudah diambil/kedaluwarsa, 2=kelebihan berat, 3=slot tujuan penuh/item berbeda
  SET @reason = IF(@can_fit = 1, 0,
      IF(@d_item IS NULL OR @d_qty < 1, 1,
      IF((@cur_weight + (@d_qty * @item_weight)) > %d, 2, 3)));

  -- Hapus dropped_items hanya jika semua syarat terpenuhi (tepat 1 pemenang!)
  DELETE FROM dropped_items
   WHERE id = %d AND item_id = @d_item AND quantity = @d_qty
     AND expires_at > @now_ts AND @can_fit = 1;
  SET @del_ok = ROW_COUNT();

  -- Jalur 1: dstSlot kosong -> INSERT bersyarat (tanpa ON DUPLICATE KEY UPDATE / IGNORE)
  INSERT INTO character_inventory (character_id, slot, item_id, quantity)
  SELECT %d, %d, @d_item, @d_qty FROM DUAL
   WHERE @del_ok = 1 AND @dst_item IS NULL AND @d_item IS NOT NULL
     AND @d_qty >= 1 AND @d_qty <= LEAST(@max_stack, 32767);
  SET @ins_ok = ROW_COUNT();

  -- Jalur 2: dstSlot berisi item SAMA -> UPDATE dengan item_id & batas stack di klausa WHERE
  UPDATE character_inventory
     SET quantity = quantity + @d_qty
   WHERE character_id = %d AND slot = %d AND item_id = @d_item AND quantity = @dst_qty
     AND @del_ok = 1 AND @ins_ok = 0 AND @dst_item = @d_item
     AND (quantity + @d_qty) <= LEAST(@max_stack, 32767);
  SET @upd_ok = ROW_COUNT();

  SET @ok = IF(@del_ok = 1 AND (@ins_ok + @upd_ok) = 1, 1, 0);

  INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
  SELECT 'inventory', 'pickup', NULLIF(%d, 0), %d, NULL, NULL, '%e'
    FROM DUAL WHERE @ok = 1;

  COMMIT;
  SELECT @ok AS ok, @reason AS reason, COALESCE(@d_item, 0) AS item_id, @d_qty AS qty;
  ```
- **Penanganan Callback:**
  - Bila `ok == 1`: hapus objek Streamer + 3D label + slot `gDropped[]`, muat ulang `character_inventory` ke memori & UI (`inv:sync`), kirim toast `"Mengambil Nx ..."`.
  - Bila `ok == 0`:
    - `reason == 1` (sudah diambil pemain lain / kedaluwarsa): hapus objek lokal jika masih tersisa, beri pesan *"Item sudah diambil atau kedaluwarsa."*
    - `reason == 2` (berat melebihi 20 kg) atau `reason == 3` (slot tujuan di DB berbeda/stack penuh): **lepaskan `dropClaiming = false`**, kirim pesan jujur, dan **muat ulang `Inv_LoadFromDb` (`inv:sync`)** agar UI pemain langsung memperbarui state slot yang sebenarnya!

---

#### D. Memindahkan Item Tas <-> Storage Terpadu (`inv:storage_deposit` / `inv:storage_withdraw`)
- **Validasi awal:** hak akses ke `storageId` valid (`personal_locker` milik `charId` atau `shared_locker` jarak `<= 2.5m`, interior & VW cocok), `!pInvTxBusy`, `!pKnockedDown`, `amount >= 1`, cooldown `500 ms`. Server menentukan `dstSlot` dari cache (atau slot pilihan pemain di UI).
- **Urutan Kunci Tetap Anti-Deadlock (IDENTIK di Deposit maupun Withdraw):**
  1. `storages (id)` `FOR UPDATE` *(menyerialisasi multi-pemain yang mengakses loker sama)*
  2. `characters (id)` `FOR UPDATE`
  3. `character_inventory (character_id)` `FOR UPDATE`
  4. `storage_items (storage_id)` `FOR UPDATE`
- **Template SQL Deposit (`INV_RS_STORAGE_DEPOSIT` — Withdraw simetris dengan arah sumber/tujuan dibalik dan urutan kunci TETAP sama):**
  ```sql
  ROLLBACK;
  START TRANSACTION;
  SET @st_max_slots = 0, @st_max_weight = 0, @char_lock = NULL,
      @s_item = NULL, @s_qty = 0, @item_weight = 0, @max_stack = 0, @storable = 0,
      @st_cur_weight = 0, @dst_item = NULL, @dst_qty = 0,
      @can_move = 0, @del_ok = 0, @upd_src_ok = 0, @src_ok = 0,
      @ins_dst_ok = 0, @upd_dst_ok = 0, @ok = 0, @reason = 0;

  -- Urutan kunci tetap: storages -> characters -> character_inventory -> storage_items
  SELECT max_slots, max_weight_gram
    INTO @st_max_slots, @st_max_weight
    FROM storages WHERE id = %d FOR UPDATE;
  SELECT id INTO @char_lock FROM characters WHERE id = %d FOR UPDATE;

  SELECT ci.item_id, ci.quantity, i.weight_gram, i.max_stack, i.storable
    INTO @s_item, @s_qty, @item_weight, @max_stack, @storable
    FROM character_inventory ci
    JOIN items i ON i.id = ci.item_id
   WHERE ci.character_id = %d AND ci.slot = %d
   FOR UPDATE;

  SELECT COALESCE(SUM(si.quantity * it.weight_gram), 0)
    INTO @st_cur_weight
    FROM storage_items si
    JOIN items it ON it.id = si.item_id
   WHERE si.storage_id = %d
   FOR UPDATE;

  SELECT item_id, quantity
    INTO @dst_item, @dst_qty
    FROM storage_items
   WHERE storage_id = %d AND slot = %d
   FOR UPDATE;

  SET @can_move = IF(
      @st_max_slots > 0 AND %d >= 0 AND %d < @st_max_slots
      AND @s_item IS NOT NULL AND @s_item = %d AND @storable = 1 AND @s_qty >= %d
      AND (@st_cur_weight + (%d * @item_weight)) <= @st_max_weight
      AND (
          (@dst_item IS NULL AND %d <= LEAST(@max_stack, 32767))
          OR
          (@dst_item = @s_item AND (@dst_qty + %d) <= LEAST(@max_stack, 32767))
      ),
      1, 0
  );
  SET @reason = IF(@can_move = 1, 0,
      IF(@s_item IS NULL OR @s_item <> %d OR @s_qty < %d, 1,
      IF(@storable = 0, 2,
      IF((@st_cur_weight + (%d * @item_weight)) > @st_max_weight, 3, 4))));

  -- Kurangi sumber (character_inventory) dengan klausa WHERE lengkap
  DELETE FROM character_inventory
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND item_id = %d
     AND quantity = @s_qty AND quantity = %d AND @can_move = 1;
  SET @del_ok = ROW_COUNT();

  UPDATE character_inventory
     SET quantity = quantity - %d
   WHERE character_id = %d AND slot = %d AND item_id = @s_item AND item_id = %d
     AND quantity = @s_qty AND quantity > %d AND @can_move = 1 AND @del_ok = 0;
  SET @upd_src_ok = ROW_COUNT();
  SET @src_ok = @del_ok + @upd_src_ok;

  -- Tambah ke storage_items (0 ON DUPLICATE KEY UPDATE; item_id dari @s_item terkunci)
  INSERT INTO storage_items (storage_id, slot, item_id, quantity)
  SELECT %d, %d, @s_item, %d FROM DUAL
   WHERE @src_ok = 1 AND @dst_item IS NULL AND @s_item IS NOT NULL
     AND %d <= LEAST(@max_stack, 32767);
  SET @ins_dst_ok = ROW_COUNT();

  UPDATE storage_items
     SET quantity = quantity + %d
   WHERE storage_id = %d AND slot = %d AND item_id = @s_item AND quantity = @dst_qty
     AND @src_ok = 1 AND @ins_dst_ok = 0 AND @dst_item = @s_item
     AND (quantity + %d) <= LEAST(@max_stack, 32767);
  SET @upd_dst_ok = ROW_COUNT();

  SET @ok = IF(@src_ok = 1 AND (@ins_dst_ok + @upd_dst_ok) = 1, 1, 0);

  INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
  SELECT 'inventory', 'storage_deposit', NULLIF(%d, 0), %d, NULL, NULL, '%e'
    FROM DUAL WHERE @ok = 1;

  COMMIT;
  SELECT @ok AS ok, @reason AS reason;
  ```
- **Withdraw (`INV_RS_STORAGE_WITHDRAW`):** memakai urutan kunci identik (`storages -> characters -> character_inventory -> storage_items`), membaca sumber dari `storage_items`, memverifikasi bobot akumulatif tas `<= INV_MAX_WEIGHT_GRAM` (`20.000 g`) serta `dstSlot` pada `character_inventory` (`NULL` atau item sama, `<= LEAST(@max_stack, 32767)`), mengurangi `storage_items` lalu menyisipkan/menambah `character_inventory` tanpa `ON DUPLICATE KEY UPDATE`.
- **Sinkronisasi Multi-Pengamat:** setelah transaksi selesai, muat ulang `character_inventory` pelaku dan (saat `@ok = 1`) kirim `inv:storage_sync` ke **semua pemain online yang sedang membuka `storageId` sama**. Jika `@ok = 0`, tetap muat ulang state tas & storage pelaku agar cache usang langsung terperbaiki.

---

#### E. Pemberian Item oleh Admin (`Inv_AdminGrantItem` / `/beriitem`)
- Memakai pola identik (reset seluruh `@var`, kunci `characters FOR UPDATE` -> `character_inventory FOR UPDATE`, baca `items.weight_gram` & `items.max_stack`, pilih `dstSlot` dari cache, verifikasi di SQL bahwa `dstSlot` kosong atau berisi `item_id` sama, `qty + dst_qty <= LEAST(@max_stack, 32767)`, berat akumulatif `<= 20.000 g`, lalu `INSERT ... NOT EXISTS` atau `UPDATE ... WHERE item_id = @g_item AND quantity = @dst_qty`, catat `audit_logs('admin','giveitem')`, `COMMIT;`). **Tidak ada `ON DUPLICATE KEY UPDATE`.**

---

## 4. Pembelian Warung/Toko CEF dalam Satu Transaksi Atomik (`Econ_ChargeWithGrant`)

**Aturan Keras:** Modul ekonomi (`server/src/economy/`) tetap menjadi **satu-satunya jalur legal** untuk mengubah `characters.cash` dan `characters.bank`. Modul warung (`shop_system.inc`) **tidak pernah** menulis SQL mutasi `cash`/`bank` sendiri, dan **tidak ada pemisahan 2 transaksi** antara pemotongan uang dan pemberian barang.

### 4.1 Antarmuka API Baru di `server/src/economy/economy_api.inc`

```pawn
// Jenis grant yang diizinkan (whitelist ketat — TIDAK PERNAH menerima fragmen SQL mentah dari pemanggil!)
enum E_ECON_GRANT_KIND
{
    ECON_GRANT_SHOP_ITEM = 1
    // Ekstensi masa depan: ECON_GRANT_VEHICLE = 2 (Irisan 3), ECON_GRANT_PROPERTY = 3 (Irisan 4)
};

// Kontrak callback selesai:
//   forward OnShopBuyDone(charId, resolvedPid, bool:ok, reasonCode, newStock, extraArg);
//   - resolvedPid = Econ_FindOnlineByCharId(charId) (INVALID_PLAYER_ID jika pemain sudah offline).
//   - Karena uang, stok, item, ledger, dan audit sudah commit/rollback dalam 1 transaksi,
//     callback hanya bertugas melepas invTxBusy, menyinkronkan cache/UI bila pemain masih online,
//     serta memperbarui cache stok toko.
stock bool:Econ_ChargeWithGrant(
    playerid,
    E_ECON_WALLET:wallet,
    expectedUnitPrice,
    const txType[],
    const counterparty[],
    const reason[],
    E_ECON_GRANT_KIND:grantKind,
    shopId,
    shopItemId,
    expectedItemId,
    qty,
    dstSlot,
    maxInvWeightGram,
    const onDoneCb[] = "",
    extraArg = 0
);
```

### 4.2 Cara Fragmen SQL Grant Divalidasi & Dibangun dengan Aman

1. **Zero Raw SQL Surface:** `Econ_ChargeWithGrant` **TIDAK menerima string SQL** dari modul pemanggil. Pemanggil hanya mengirim enum whitelist `E_ECON_GRANT_KIND` beserta parameter integer terstruktur (`shopId`, `shopItemId`, `expectedItemId`, `qty`, `dstSlot`, `maxInvWeightGram`).
2. **Validasi Pra-Query di `economy_api.inc`:**
   - Cek koneksi `Econ_DbIsConnected()`, `!gEconPlayer[playerid][epTxBusy]`, `grantKind == ECON_GRANT_SHOP_ITEM` (switch whitelist; nilai lain langsung `return false;`).
   - Cek batas integer aman: `qty >= 1 && qty <= 20`, `expectedUnitPrice >= 1`, `expectedUnitPrice <= (ECON_MAX_TX_AMOUNT / qty)` (anti integer overflow saat menghitung `totalPrice = expectedUnitPrice * qty`), `dstSlot >= 0 && dstSlot < 20`, `maxInvWeightGram > 0`, `shopId > 0`, `shopItemId > 0`, `expectedItemId > 0`.
   - Cek saldo awal di cache (`pCash` / `pBank >= totalPrice`), sanitasi `txType`/`counterparty`/`reason` memakai `Econ_SanitizeText`.
3. **Builder Internal Terisolasi (`Econ_BuildShopGrantQuery` di `economy_api.inc`):**
   - Membangun batch multi-statement tunggal dengan `mysql_format(gEconDbHandle, ...)` menggunakan **100% `%d` dan `%e`** (**0 `%s`**), diawali `ROLLBACK; START TRANSACTION; SET @... = NULL/0;`, dan memiliki konstanta jumlah result set tetap **`ECON_RS_CHARGE_SHOP_ITEM`** yang divalidasi `Econ_AssertResultSet("OnEconChargeWithGrantDone", ECON_RS_CHARGE_SHOP_ITEM)`.
4. **Template SQL 1-Transaksi Atomik (`ECON_RS_CHARGE_SHOP_ITEM` — varian `cash` & `bank` terpisah):**
   ```sql
   ROLLBACK;
   START TRANSACTION;
   SET @cur_bal = NULL, @s_item = NULL, @unit_price = 0, @cur_stock = -2,
       @item_weight = 0, @max_stack = 0, @cur_weight = 0,
       @dst_item = NULL, @dst_qty = 0, @total_price = 0,
       @can_buy = 0, @money_ok = 0, @stock_ok = 0, @ins_ok = 0, @upd_ok = 0,
       @new_stock = -1, @ok = 0, @reason = 0;

   -- Urutan kunci tetap: shops/shop_items -> characters -> character_inventory
   SELECT si.item_id, si.price, si.stock, i.weight_gram, i.max_stack
     INTO @s_item, @unit_price, @cur_stock, @item_weight, @max_stack
     FROM shop_items si
     JOIN items i ON i.id = si.item_id
    WHERE si.id = %d AND si.shop_id = %d
    FOR UPDATE;

   -- Kunci karakter & baca saldo otoritatif (cash atau bank sesuai varian wallet)
   SELECT cash INTO @cur_bal FROM characters WHERE id = %d FOR UPDATE;

   -- Kunci seluruh baris tas karakter & hitung berat akumulatif + kondisi dstSlot
   SELECT COALESCE(SUM(ci.quantity * it.weight_gram), 0)
     INTO @cur_weight
     FROM character_inventory ci
     JOIN items it ON it.id = ci.item_id
    WHERE ci.character_id = %d
    FOR UPDATE;

   SELECT item_id, quantity
     INTO @dst_item, @dst_qty
     FROM character_inventory
    WHERE character_id = %d AND slot = %d
    FOR UPDATE;

   SET @total_price = IF(@unit_price > 0, @unit_price * %d, 0);

   -- Verifikasi seluruh prasyarat sekaligus: item & harga cocok, stok cukup, saldo cukup, berat & dstSlot valid
   SET @can_buy = IF(
       @s_item IS NOT NULL AND @s_item = %d
       AND @unit_price = %d AND @total_price > 0 AND @total_price <= %d
       AND (@cur_stock = -1 OR @cur_stock >= %d)
       AND @cur_bal IS NOT NULL AND @cur_bal >= @total_price
       AND (@cur_weight + (%d * @item_weight)) <= %d
       AND (
           (@dst_item IS NULL AND %d <= LEAST(@max_stack, 32767))
           OR
           (@dst_item = @s_item AND (@dst_qty + %d) <= LEAST(@max_stack, 32767))
       ),
       1, 0
   );
   -- reason: 1=produk/harga berubah, 2=stok habis, 3=saldo kurang, 4=tas penuh/berat berlebih/slot konflik
   SET @reason = IF(@can_buy = 1, 0,
       IF(@s_item IS NULL OR @s_item <> %d OR @unit_price <> %d, 1,
       IF(@cur_stock <> -1 AND @cur_stock < %d, 2,
       IF(@cur_bal IS NULL OR @cur_bal < @total_price, 3, 4))));

   -- 1) Potong uang (dengan kondisi lengkap di WHERE)
   UPDATE characters
      SET cash = cash - @total_price
    WHERE id = %d AND cash >= @total_price AND @total_price > 0 AND @can_buy = 1;
   SET @money_ok = ROW_COUNT();

   -- 2) Kurangi stok terbatas bila stock >= 0 (jika stock = -1 dianggap langsung lolos)
   UPDATE shop_items
      SET stock = stock - %d
    WHERE id = %d AND shop_id = %d AND item_id = @s_item
      AND stock >= %d AND @money_ok = 1;
   SET @stock_ok = IF(@money_ok = 1 AND (@cur_stock = -1 OR ROW_COUNT() = 1), 1, 0);
   SET @new_stock = IF(@cur_stock = -1, -1, IF(@stock_ok = 1, @cur_stock - %d, @cur_stock));

   -- 3) Beri item ke character_inventory (0 ON DUPLICATE KEY UPDATE / IGNORE!)
   INSERT INTO character_inventory (character_id, slot, item_id, quantity)
   SELECT %d, %d, @s_item, %d FROM DUAL
    WHERE @money_ok = 1 AND @stock_ok = 1 AND @dst_item IS NULL AND @s_item IS NOT NULL
      AND %d <= LEAST(@max_stack, 32767);
   SET @ins_ok = ROW_COUNT();

   UPDATE character_inventory
      SET quantity = quantity + %d
    WHERE character_id = %d AND slot = %d AND item_id = @s_item AND quantity = @dst_qty
      AND @money_ok = 1 AND @stock_ok = 1 AND @ins_ok = 0 AND @dst_item = @s_item
      AND (quantity + %d) <= LEAST(@max_stack, 32767);
   SET @upd_ok = ROW_COUNT();

   SET @ok = IF(@money_ok = 1 AND @stock_ok = 1 AND (@ins_ok + @upd_ok) = 1, 1, 0);

   -- 4) Catat ledger bank_transactions & audit_logs hanya jika @ok = 1
   INSERT INTO bank_transactions
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
   SELECT '%e', 'cash', id, id, NULL, @total_price, 0, cash, '%e', '%e'
     FROM characters WHERE id = %d AND @ok = 1;

   INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
   SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e'
     FROM characters WHERE id = %d AND @ok = 1;

   COMMIT;
   SELECT @ok AS ok, @reason AS reason, cash, bank, payday_accrued, @new_stock AS new_stock
     FROM characters WHERE id = %d;
   ```

### 4.3 Diagram Alur 1-Transaksi Pembelian (`shop:buy`)

```mermaid
sequenceDiagram
    participant UI as CEF Shop (1007)
    participant Shop as shop_system.inc
    participant Econ as Econ_ChargeWithGrant (economy_api.inc)
    participant DB as MariaDB (gEconDbHandle)

    UI->>Shop: shop:buy(shopItemId, qtyStr, walletMode)
    Note over Shop: Validasi jarak <=2.5m, !epTxBusy, !invTxBusy, pilih dstSlot dari cache
    Shop->>Shop: Set invTxBusy = true
    Shop->>Econ: Econ_ChargeWithGrant(pid, wallet, unitPrice, "shop_buy", ..., ECON_GRANT_SHOP_ITEM, shopId, shopItemId, itemId, qty, dstSlot, 20000, "OnShopBuyDone", reqId)
    Note over Econ: Validasi whitelist enum, overflow harga, set epTxBusy = true
    Econ->>DB: 1 TX Atomik: ROLLBACK; START TX -> SET @vars=0 -> LOCK shop_items+characters+inv -> cek saldo/stok/berat/dstSlot -> potong uang + kurangi stok + beri item + ledger + audit -> COMMIT
    alt Semua Syarat Terpenuhi (@ok = 1)
        DB-->>Econ: ok=1, cash, bank, new_stock
        Econ->>Econ: Lepas epTxBusy, sinkronkan HUD cash/bank dari SELECT pasca-commit
        Econ->>Shop: OnShopBuyDone(charId, resolvedPid, ok=1, reason=0, newStock, reqId)
        Note over Shop: Lepas invTxBusy, update cache stok; bila online: reload Inv + shop:state + shop:result + toast
    else Syarat Gagal (@ok = 0: saldo/stok/tas/slot berubah)
        DB-->>Econ: ok=0, reason=1..4, cash, bank (UTUH!), new_stock
        Econ->>Econ: Lepas epTxBusy, sinkronkan saldo utuh
        Econ->>Shop: OnShopBuyDone(charId, resolvedPid, ok=0, reason, newStock, reqId)
        Note over Shop: 0 uang terpotong, 0 refund diperlukan! Reload Inv & shop:state agar UI/cache sinkron + pesan jujur
    else Error SQL di Tengah Batch (sebelum COMMIT)
        DB-->>Econ: OnQueryError / AssertResultSet gagal -> ROLLBACK eksplisit
        Note over Econ,Shop: 0 perubahan uang, stok, item, ledger, maupun audit! Lepas epTxBusy & invTxBusy
    end
```

### 4.4 Penghapusan Alur Kompensasi/Refund Normal & Jaring Pengaman Permanen
- **Tidak ada alur refund/kompensasi otomatis pada kasus normal:** seluruh kegagalan umum (saldo kurang, stok baru saja habis dibeli pemain lain 1 ms sebelumnya, tas penuh, berat berlebih, slot tujuan konflik dengan item berbeda, harga berubah) langsung terdeteksi di dalam transaksi tunggal (`@can_buy = 0`, `@ok = 0`) sehingga **uang tidak pernah terpotong sejak awal**.
- **Disconnect saat `shop:buy`:** karena seluruh efek (uang + stok + item + ledger + audit) berjalan dalam 1 transaksi atomik pada `charId`, jika pemain disconnect di tengah query tidak dibutuhkan query susulan: saat login ulang saldo dan isi tas pasti 100% konsisten.
- **Jaring pengaman permanen (ekstraordinari):** jika suatu saat anomali tak terduga terjadi di tingkat DB (mis. `money_ok = 1` tetapi `ok = 0` terdeteksi pada log audit/monitoring, atau admin perlu membatalkan transaksi secara manual), satu-satunya jalur pemulihan adalah mencatat insiden permanen di `audit_logs` (`category='economy'`, `action='shop_anomaly_alert'`) + log konsol `[ECON][CRITICAL]` dan rekonsiliasi/pengembalian lewat jalur resmi modul ekonomi (`Econ_AdminGiveCash` / `Econ_Credit` yang tercatat permanen di `bank_transactions` dan `audit_logs`).

---

## 5. Kontensi Koneksi Tunggal (`gEconDbHandle`)

Seluruh transaksi kritis Ekonomi (ATM, Transfer, Payday, Admin Money, `Econ_ChargeWithGrant`) dan Inventory (Move, Drop, Pickup, Storage, Admin Grant) berbagi **1 koneksi transaksional** `gEconDbHandle` (`POOL_SIZE = 1`, `MULTI_STATEMENTS = true`), sedangkan pembacaan non-transaksional (load katalog, login, riwayat bank, load inventory awal, pembersihan periodik drop basi) tetap memakai `gDbHandle` terpisah.

### 5.1 Pengukuran & Logging Latensi Antrean
- Setiap dispatch ke `gEconDbHandle` dibungkus helper `Econ_QueueTxQuery(...)` yang:
  1. Menyimpan `enqueueTick = GetTickCount()` (diteruskan sebagai parameter integer ke callback) dan menaikkan `gEconQueueDepth++` (maksimum tercatat di `gEconMaxQueueDepth`).
  2. Di awal callback (maupun di `Econ_OnQueryError` / `OnEconRollbackDone`): menurunkan `gEconQueueDepth--` (clamp `>= 0`), menghitung `latencyMs = GetTickCount() - enqueueTick`, memperbarui ringkasan (`gEconTxTotal`, `gEconTxSlowCount`, `gEconMaxLatencyMs`, bucket histogram `<25ms`, `25–100ms`, `100–200ms`, `>200ms`).
  3. Menulis log peringatan otomatis jika `latencyMs >= 150` ms atau `gEconQueueDepth >= 6`:
     `[TX][SLOW] cb=%s latency=%dms queue_depth=%d max_depth=%d`
  4. Menyediakan perintah diagnostik admin Lv 4+ **`/txstats`** (read-only, tanpa query DB) untuk memantau p95/maks latensi dan kedalaman antrean secara langsung saat uji beban.

### 5.2 Ambang Keputusan untuk Menambah Handle Transaksional Kedua (`gInvDbHandle`)
- **Tetap 1 handle (`gEconDbHandle`)** selama operasional berada di bawah ambang berikut (tipikal `<= 80–100` pemain aktif dengan MariaDB lokal `1–3 ms` per transaksi):
  - `p95` latensi antrean `< 100 ms`
  - Kedalaman antrean puncak `<= 4`
  - Persentase slow query (`>= 150 ms`) `< 1%`
- **Ambang keputusan pemisahan ke handle kedua (`gInvDbHandle`):** hanya dibenarkan bila dalam pengujian beban nyata / produksi terjadi **salah satu** kondisi berkelanjutan selama `>= 5 menit`:
  1. `p95` latensi antrean `>= 200 ms`, atau lonjakan `> 500 ms` saat siklus payday massal menahan interaksi inventory/warung;
  2. Kedalaman antrean rata-rata `>= 8` atau puncak `>= 15`;
  3. Beban sustained `> 40` transaksi/detik (`> 120` pemain aktif serentak).

### 5.3 Argumen Deadlock Jika Dua Handle Transaksional Dipakai Bersamaan
- **Keuntungan 1 handle (`POOL_SIZE = 1`):** seluruh transaksi pada `gEconDbHandle` dieksekusi serial (FIFO) oleh 1 koneksi MariaDB. Karena tidak pernah ada dua transaksi pada `gEconDbHandle` yang memegang kunci InnoDB secara bersamaan, **deadlock antar-transaksi aplikasi (`ER_LOCK_DEADLOCK` / error `1213`) secara struktural mustahil terjadi**.
- **Risiko nyata bila dipecah menjadi 2 handle (`gEconDbHandle` + `gInvDbHandle`):**
  1. **Tabel yang saling beririsan:** `Econ_ChargeWithGrant` (di `gEconDbHandle`) mengunci `shop_items` -> `characters` -> `character_inventory`, sedangkan `storage_deposit` / `pickup` (di `gInvDbHandle`) mengunci `storages` -> `characters` -> `character_inventory` -> `storage_items` dan `transfer` mengunci 2 baris `characters`.
  2. **Siklus kunci & gap-lock InnoDB:** perbedaan urutan kunci di satu jalur saja — atau benturan next-key/gap lock InnoDB pada `character_inventory(character_id, slot)` / indeks sekunder `audit_logs` saat 2 koneksi melakukan `FOR UPDATE` + `INSERT` bersamaan — dapat memicu **`ERROR 1213 (40001): Deadlock found when trying to get lock`** maupun **`ERROR 1205: Lock wait timeout exceeded`**.
  3. **Biaya rekayasa tambahan:** memakai 2 handle mewajibkan disiplin urutan kunci global lintas seluruh modul (`storages -> shops/shop_items -> characters (ASC id) -> dropped_items -> character_inventory -> storage_items`), implementasi **bounded retry otomatis untuk error `1213`** di Pawn, serta verifikasi ulang seluruh kombinasi konflik silang. Karena itu, **1 handle terukur dengan instrumentasi latensi** adalah pilihan paling andal dan bersih untuk skala awal Kota Impian.

---

## 6. Validasi Server, Batas & Daftar Perintah

### 6.1 Konstanta Validasi
- `INV_MAX_SLOTS = 20`, `INV_MAX_WEIGHT_GRAM = 20000` (`20 kg`), `INV_MAX_SLOT_QTY = 32767` (batas aman `SMALLINT`), `INV_MAX_CATALOG = 64`, `INV_INTERACT_RANGE = 2.5` m.
- `INV_DROP_EXPIRE_MIN = 30` menit, `INV_MAX_DROPS_PER_CHAR = 10` drop aktif per karakter, `INV_MAX_DROPPED = 256` global, `INV_DROP_CLEANUP_MS = 60000` (60 detik).
- `INV_MOVE_COOLDOWN_MS = 300` ms, `INV_DROP_COOLDOWN_MS = 800` ms, `INV_SHOP_MAX_QTY_PER_BUY = 20`, `INV_SHOP_COOLDOWN_MS = 1200` ms.
- Semua validasi gagal **wajib** diikuti early `return 1;`.

### 6.2 Perintah Pemain & Admin (Semua Perintah Admin Tercatat di `audit_logs`)

| Perintah | Hak Akses | Audit Log | Fungsi |
| :--- | :--- | :-: | :--- |
| `/tas` (alias `/inv`, `/inventory`) | Semua pemain login | — | Membuka UI Inventory CEF (`BROWSER_ID_INVENTORY = 1003`) termasuk daftar item jatuh di sekitar (`<= 2.5m`). |
| `/ambil` (alias `/pickup`) | Semua pemain login | `inventory / pickup` | Mengambil item jatuh terdekat dalam radius `<= 2.5m`. |
| `/loker` (alias `/storage`, `/stash`) | Semua pemain login | `inventory / storage_*` | Membuka UI Inventory mode ganda (Tas <-> Storage) bila berada `<= 2.5m` dari titik loker sah. |
| `/warung` (alias `/toko`, `/beli`) | Semua pemain login | `economy / shop_buy` | Membuka UI Warung/Toko CEF (`BROWSER_ID_SHOP = 1007`) bila berada `<= 2.5m` dari titik toko. |
| `/beriitem [id/nama] [item_id] [qty]` | **Admin Lv 2+ / RCON** | `admin / giveitem` | Memberikan item secara atomik ke karakter target (tercatat di `audit_logs`). |
| `/clearinv [id/nama]` | **Admin Lv 3+ / RCON** | `admin / clearinv` | Mengosongkan tas target secara atomik (tercatat di `audit_logs`). |
| `/addshop [tipe] [nama]` / `/delshop [id]` | **Admin Lv 4+ / RCON** | `admin / addshop`, `delshop` | Menambah/menghapus titik warung/toko dinamis di DB & Streamer. |
| `/addstorage [shared/personal] [nama]` / `/delstorage [id]` | **Admin Lv 4+ / RCON** | `admin / addstorage`, `delstorage` | Menambah/menghapus titik loker/storage dinamis di DB & Streamer. |
| `/gotoshop [id]` / `/gotostorage [id]` | **Admin Lv 2+ / RCON** | `admin / gotoshop`, `gotostorage` | Teleport aman di depan titik toko/loker untuk pengujian & moderasi. |
| `/txstats` | **Admin Lv 4+ / RCON** | — | Menampilkan metrik latensi antrean, `queue_depth`, dan jumlah slow query `gEconDbHandle`. |

---

## 7. Daftar Event Bridge CEF

### 7.1 Perluasan Inventory (`BROWSER_ID_INVENTORY = 1003` — Kompatibel Mundur M1)

| Arah | Nama Event | Argumen | Validasi / Keterangan |
| :-: | :--- | :--- | :--- |
| CEF -> Pawn | `inv:ui_ready` | *(kosong)* | Kirim `inv:catalog`, `inv:sync`, `inv:nearby_drops`, dan `inv:storage_sync` (jika dibuka lewat `/loker`). |
| CEF -> Pawn | `inv:use` | `Integer (slot)` | Validasi slot, `!pInvTxBusy`, `!pKnockedDown`, kurangi atomik & terapkan efek HP/armour/needs. |
| CEF -> Pawn | `inv:move` | `Integer (srcSlot)`, `Integer (dstSlot)`, `Integer (amount)` | Pindah/tumpuk/tukar/pisah slot atomik (`INV_RS_MOVE`). |
| CEF -> Pawn | `inv:drop` | `Integer (slot)`, `Integer (amount)` | Kurangi tas + buat baris `dropped_items` (`DATETIME`, maks 10/pemain, `INV_RS_DROP`) -> spawn objek Streamer setelah `ok == 1`. |
| CEF -> Pawn | `inv:pickup` | `Integer (dropId)` | Validasi jarak `<= 2.5m`, interior/VW, pilih `dstSlot` dari cache, SQL verifikasi penuh (`INV_RS_PICKUP`). |
| CEF -> Pawn | `inv:storage_deposit` | `Integer (invSlot)`, `Integer (dstStorageSlot)`, `Integer (amount)` | Validasi akses & jarak `<= 2.5m`, urutan kunci tetap, cek bobot akumulatif (`INV_RS_STORAGE_DEPOSIT`). |
| CEF -> Pawn | `inv:storage_withdraw` | `Integer (storageSlot)`, `Integer (dstInvSlot)`, `Integer (amount)` | Urutan kunci identik, cek bobot tas `<= 20 kg` (`INV_RS_STORAGE_WITHDRAW`). |
| CEF -> Pawn | `inv:close` | *(kosong)* | Tutup `BROWSER_ID_INVENTORY` dan bersihkan `pOpenStorageId = 0`. |
| Pawn -> CEF | `inv:catalog` | `String` (`id~code~name~category~maxStack~weightGram~iconFile~desc\|...`) | Metadata katalog otoritatif dari DB (dirender via `textContent`; ikon divalidasi whitelist). |
| Pawn -> CEF | `inv:sync` | `String` (`slot:itemId:qty\|...`), `Int (weightGram)`, `Int (maxWeightGram)` | State 20 slot tas otoritatif hasil `SELECT` pasca-commit (juga dikirim ulang bila transaksi gagal karena cache usang). |
| Pawn -> CEF | `inv:nearby_drops` | `String` (`dropId~itemId~qty~distCm\|...`) | Daftar item jatuh dalam radius `<= 2.5m` untuk tab **Sekitar**. |
| Pawn -> CEF | `inv:storage_sync` | `Int (storageId)`, `Str (label)`, `Int (maxSlots)`, `Int (curWeight)`, `Int (maxWeight)`, `Str (slotsEncoded)` | Isi kontainer aktif (juga dibroadcast ke pemain lain yang membuka storage sama). |
| Pawn -> CEF | `inv:feedback` | `Bool (ok)`, `String (message)` | Melepas status sibuk UI dan menampilkan pesan status jujur. |

### 7.2 Halaman Baru Warung / Toko (`BROWSER_ID_SHOP = 1007`, `CEF_URL_SHOP`)

| Arah | Nama Event | Argumen | Validasi / Keterangan |
| :-: | :--- | :--- | :--- |
| CEF -> Pawn | `shop:ui_ready` | *(kosong)* | Cek `pShopOpen && pLoggedIn` + jarak toko `<= 2.5m`; kirim `shop:state`. |
| CEF -> Pawn | `shop:buy` | `Integer (shopItemId)`, `String (qtyStr)`, `String (walletMode)` | Parse `qty` ketat (`1..20`), validasi `walletMode` (`"cash"`/`"bank"`), jarak `<= 2.5m`, `!epTxBusy && !invTxBusy`, pilih `dstSlot` dari cache -> panggil **`Econ_ChargeWithGrant`** (1 transaksi atomik). |
| CEF -> Pawn | `shop:close` | *(kosong)* | Lepas fokus & tutup `BROWSER_ID_SHOP`. |
| Pawn -> CEF | `shop:state` | `Str (shopLabel)`, `Str (shopType)`, `Int (cash)`, `Int (bank)`, `Int (curWeight)`, `Int (maxWeight)`, `Str (itemsEncoded)` | Katalog produk toko (`shopItemId~itemId~name~price~stock~weightGram~iconFile~desc\|...`). |
| Pawn -> CEF | `shop:result` | `Bool (ok)`, `String (message)` | Melepas loading tombol beli dan memperbarui umpan balik. |

---

## 8. Wireframe Halaman CEF (Tema 3D Glass Opsi A — Transparan Penuh)

- **Aturan Kinerja & Visual:** `html, body { background: transparent !important; }` (0 gambar/vinyet penuh), tepat **1 lapisan `backdrop-filter`** hanya pada `.glass-card--strong` utama, **0 `backdrop-filter`** di seluruh slot tas, slot storage, kartu produk toko, badge, dan baris sekitar. Seluruh teks server dirender lewat `textContent`.

### 8.1 Perluasan Halaman Inventory (`ui/src/pages/inventory/`) — Mode Tas + Sekitar / Storage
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

### 8.2 Halaman Baru Warung / Toko (`ui/src/pages/shop/`)
```text
  +==================================================================================+
  | [Logo]  WARUNG 24/7 UNITY STATION       Tunai: $5.000 | Bank: $25.000   [X ESC]  |
  |         Kapasitas Tas: 3,75 / 20,00 kg  Bayar via: (o) Tunai  ( ) Bank           |
  +----------------------------------------------------------------------------------+
  |  KATALOG BARANG (Kartu .ki-well — 0 blur)       |  KERANJANG / KONFIRMASI        |
  |  +---------------------+ +--------------------+ |  +--------------------------+  |
  |  | [Ikon] Air Mineral  | | [Ikon] Burger Ayam | |  | Item   : Burger Ayam     |  |
  |  | +5 HP · +35 Haus    | | +12 HP · +45 Lapar | |  | Harga  : $45 / pcs       |  |
  |  | 250g · Stok: ∞      | | 300g · Stok: ∞     | |  | Jumlah : [-] [ 2 ] [+]   |  |
  |  | $25       [ Pilih ] | | $45      [ Pilih ] | |  | Berat  : +600g (Muat)    |  |
  |  +---------------------+ +--------------------+ |  | Total  : $90 (Tunai)     |  |
  |  +---------------------+ +--------------------+ |  |                          |  |
  |  | [Ikon] Perban Medis | | [Ikon] Kotak P3K   | |  | [  Beli Sekarang ($90) ] |  |
  |  | +20 HP · 150g       | | +50 HP · 600g      | |  | *(1 TX atomik via        |  |
  |  | $75       [ Pilih ] | | $250     [ Pilih ] | |  |   Econ_ChargeWithGrant)* |  |
  |  +---------------------+ +--------------------+ |  +--------------------------+  |
  +==================================================================================+
```

---

## 9. Matriks Kasus Uji (`I-01` s.d. `I-25`)

| ID | Jalur / Skenario | Input / Kondisi | Hasil Diharapkan (Server + DB + UI) |
| :-: | :--- | :--- | :--- |
| **I-01** | **Katalog Dinamis dari DB** | Startup server + buka `/tas` | 8 item dimuat dari `items` (tanpa hardcode); deskripsi & ikon (`water.png`, `burger.png`, `medikit.png`, `armour.png`, `sprunk.png`, `burger_chicken.png`, `bandage.png`, `advancedkit.png`) sinkron penuh. |
| **I-02** | **Pakai Item (`inv:use`)** | Pakai Air Mineral & Nasi Goreng | HP/Hunger/Thirst/Stress berubah sesuai `items`, qty `-1` di `character_inventory`, HUD & tas sinkron. |
| **I-03** | **Pindah, Tumpuk, Tukar & Pisah Slot (`inv:move`)** | Pindah ke slot kosong, gabung 2 stack sejenis (`<= max_stack`), tukar 2 item berbeda, pisah stack `4 -> 2 + 2` | Total `SUM(quantity)` per `item_id` sebelum & sesudah identik; state UI berasal dari `SELECT` pasca-commit. |
| **I-04** | **Anti-Duplikasi Drag / Klik Cepat** | Drag/klik pindah/pisah/drop/simpan 5× sangat cepat pada slot sama | Permintaan ke-1 berjalan; ke-2..5 ditolak `pInvTxBusy`/cooldown; tepat **1** operasi terjadi, **0 item terduplikasi**. |
| **I-05** | **Drop Item ke Tanah (`inv:drop`)** | Drop `2x Air Mineral` dari slot berisi `5` | Slot tersisa `3`, +1 baris `dropped_items` (`item_id` dari `@s_item` terkunci, `expires_at` bertipe `DATETIME`), +1 objek Streamer & 3D label, +1 `audit_logs`. |
| **I-06** | **Disconnect Tepat Saat Drop** | Klik Drop lalu segera `/q` saat query berjalan, lalu login ulang | Transaksi atomik tunggal menjamin 0 duplikasi & 0 item hilang: jika commit -> tas berkurang & item ada di `dropped_items` + dunia; jika batal -> tas utuh & 0 `dropped_items`. |
| **I-07** | **Anti-Race 2 Pemain Pickup Item Sama** | Pemain A & Pemain B di dekat 1 `dropped_items` sama lalu klik **Ambil** / `/ambil` bersamaan | Tepat **1** pemain berhasil (`@ok = 1`, terima item + toast), pemain lain ditolak (`@ok = 0`, `reason=1`, *"Item sudah diambil"*); objek hilang, total item tidak bertambah. |
| **I-08** | **Pickup Saat Tas Penuh / Kelebihan Berat** | Tas 20/20 penuh atau berat `19,9 kg`, coba ambil item `500 g` | Ditolak server (`@ok = 0`, `reason=2`), objek tetap di tanah (`dropClaiming` dilepas), 0 toast palsu. |
| **I-09** | **Kedaluwarsa Item Jatuh (`DATETIME expires_at`)** | Biarkan item jatuh melewati `expires_at` (atau percepat uji expiry) | Timer 60 detik menghapus baris `dropped_items` & objek Streamer; pickup item kedaluwarsa ditolak (`reason=1`). |
| **I-10** | **Simpan & Ambil Storage Terpadu (`/loker`)** | Buka loker, simpan `3x Nasi Goreng`, relog/restart, ambil kembali `2x` | `character_inventory` & `storage_items` konsisten; total item tetap; `audit_logs` mencatat `storage_deposit` & `storage_withdraw`. |
| **I-11** | **2 Pemain Akses `shared_locker` Bersamaan** | Pemain A & Pemain B membuka `shared_locker` sama lalu bersamaan mengambil stack terakhir `1x Kotak P3K` | `SELECT ... FROM storages WHERE id=%d FOR UPDATE` menyerialisasi; tepat 1 pemain mendapat item, tampilan pemain lain langsung ter-refresh via `inv:storage_sync`. |
| **I-12** | **Batas Berat & Slot Storage** | Simpan item yang membuat `SUM(qty * weight_gram) > max_weight_gram` | Ditolak secara akumulatif (`reason=3`), 0 perubahan DB. |
| **I-13** | **Beli di Warung Pakai Tunai & Bank (`Econ_ChargeWithGrant`)** | Buka `/warung`, beli `2x Air Mineral` via Tunai dan `1x Kotak P3K` via Bank | Dalam **1 transaksi atomik**: saldo terpotong, item masuk `character_inventory`, 1 baris `bank_transactions` (`tx_type='shop_buy'`) & 1 baris `audit_logs` tercatat bersamaan; HUD & tas sinkron pasca-commit. |
| **I-14** | **Disconnect Tepat Saat Pembelian Warung** | Klik Beli di `/warung` lalu segera `/q` saat query `Econ_ChargeWithGrant` berjalan, lalu login ulang | Karena seluruh mutasi (uang + stok + item + ledger + audit) terjadi dalam **1 transaksi atomik**, saat login ulang uang dan barang 100% konsisten (keduanya commit atau keduanya batal — tanpa perlu query susulan maupun refund). |
| **I-15** | **Pembelian Invalid (Saldo Kurang / Input Invalid / Tas Penuh)** | (a) Uang kurang; (b) `qty = 0` / `-5` / `999`; (c) tas penuh / berat `> 20 kg` | (a)-(b) ditolak pra-query (`return 1;`); (c) ditolak di dalam transaksi tunggal (`@ok = 0`, `reason=4`), **saldo 100% utuh** (0 uang terpotong, 0 refund), UI reload state tas & toko. |
| **I-16** | **Kegagalan di Tengah Batch Pembelian Warung** | Uji terkontrol: sengaja gagalkan 1 statement di tengah batch `Econ_ChargeWithGrant` setelah `UPDATE characters SET cash = ...` dan sebelum `COMMIT;` | `OnQueryError` / `Econ_AssertResultSet` mengirim `ROLLBACK;` eksplisit -> `characters.cash/bank`, `shop_items.stock`, `character_inventory`, `bank_transactions`, dan `audit_logs` **0 perubahan**. |
| **I-17** | **Pembelian Saat Stok Habis Tepat Saat Commit** | `shop_items.stock = 1`, Pemain A & Pemain B klik Beli `1x` bersamaan | `SELECT ... FROM shop_items FOR UPDATE` menyerialisasi: tepat 1 pemenang (`@ok = 1`, `stock -> 0`, uang terpotong, dapat item); pemain ke-2 menerima `@ok = 0` (`reason=2`, *"Stok habis"*), **uang tidak terpotong**, katalog toko langsung ter-refresh. |
| **I-18** | **Pickup ke Slot Berisi Item Berbeda (Anti-Tertukar)** | Cache memilih `dstSlot = 2` (dikira kosong/item A), namun di DB slot `2` sudah berisi item B | SQL memverifikasi `@dst_item` -> gagal (`@ok = 0`, `reason=3`), **tidak menambah qty ke item B** (0 `ON DUPLICATE KEY UPDATE`), item tetap di tanah, `dropClaiming` dilepas, UI memuat ulang state tas dari DB. |
| **I-19** | **Pickup Saat Target Stack Penuh** | `dstSlot` berisi `9x Air Mineral` (`max_stack = 10`), coba pickup `2x Air Mineral` (`9 + 2 = 11 > 10`) atau melewati `32767` | SQL menolak (`@ok = 0`, `reason=3`), item tetap di tanah (`dropClaiming` dilepas), pesan jujur, UI reload state tas. |
| **I-20** | **Drop dengan Cache Usang (Slot Sudah Berubah)** | Permintaan `inv:drop` membawa `(slot, expectedItemId, qty)` dari cache lama sementara di DB slot sudah kosong/berganti item/qty berkurang | Klausa `WHERE item_id = %d AND quantity >= %d` gagal (`@ok = 0`, `reason=1`), 0 baris `dropped_items` terbuat, 0 objek Streamer muncul, UI memuat ulang state tas dari DB. |
| **I-21** | **Spam Drop Sampai Batas Per Pemain** | Jatuhkan item berturut-turut sampai `INV_MAX_DROPS_PER_CHAR` (`10`), lalu coba drop ke-11 | Drop ke-1..10 berhasil (`10` baris `dropped_items` aktif); drop ke-11 ditolak (`@active_drops >= 10`, `@ok = 0`, `reason=3`), isi tas tidak berkurang. |
| **I-22** | **Restart Server dengan Drop Aktif** | Drop 2 item aktif (`expires_at > NOW()`) + 1 drop kedaluwarsa (`expires_at <= NOW()`), restart `omp-server.exe` | Saat startup, 1 drop kedaluwarsa dibersihkan, 2 drop aktif dimuat ulang otomatis ke `gDropped[]` beserta objek Streamer & 3D label dan dapat di-pickup kembali. |
| **I-23** | **Bypass Jarak `> 2.5m`, Interior/VW & Knockdown** | Menjauh `> 2.5m` dari loker/warung/drop atau pingsan saat UI terbuka | Server menolak aksi dan menutup browser terkait (`inv:close` / `shop:close`); 0 perubahan uang maupun item. |
| **I-24** | **SQLi, XSS & Format-String pada Label Toko/Storage** | Admin `/addshop` dengan nama `<script>alert(1)</script>` atau `'; DROP TABLE items; --` | Disanitasi + `%e` di SQL + dirender via `textContent` di CEF; 0 eksekusi HTML/SQL. |
| **I-25** | **Hak `sampuser`, Rekonsiliasi & Metrik `/txstats`** | Uji DDL via `sampuser`, rekonsiliasi `SUM(cash + bank)` vs `bank_transactions` + total item, cek `/txstats` | `sampuser` ditolak DDL (`ERROR 1142`); `reconciliation_diff = 0`, 0 item terduplikasi, `/txstats` melaporkan latensi & `queue_depth` akurat. |

---

## 10. Rencana Tahap B (Hanya Setelah Desain Revisi Ini Disetujui)

1. **Smoke test runtime tabel sementara** pada `MariaDB 10.4.32` + `mysql.dll R41-4` untuk seluruh konstanta result set (`INV_RS_MOVE`, `INV_RS_DROP`, `INV_RS_PICKUP`, `INV_RS_STORAGE_DEPOSIT`, `INV_RS_STORAGE_WITHDRAW`, `INV_RS_ADMIN_GRANT`, `ECON_RS_CHARGE_SHOP_ITEM`), termasuk uji kegagalan di tengah batch untuk `Econ_ChargeWithGrant` dan uji anti-variabel-sisa.
2. Tulis migrasi idempotent `server/sql/003b_inventory_storage_shop.sql` (diserahkan ke pemilik untuk backup `mysqldump` dan eksekusi manual sebagai `root`).
3. Tambahkan `Econ_ChargeWithGrant` + instrumentasi latensi `gEconDbHandle` (`/txstats`) di `server/src/economy/`, lalu implementasikan modul Pawn di `server/src/inventory/` dan `server/src/shop/`.
4. Perbarui `ui/src/pages/inventory/`, buat `ui/src/pages/shop/`, daftarkan 4 ikon tambahan (`sprunk.png`, `burger_chicken.png`, `bandage.png`, `advancedkit.png`) ke [ui/assets-keep.json](file:///d:/SERVER_SAMP_CEF/ui/assets-keep.json), jalankan `node ui/scripts/build.mjs` & unit test Node (`inventory.test.mjs`, `shop.test.mjs`).
5. Susun `docs/manual-test-inventory.md` untuk pengujian in-game.
