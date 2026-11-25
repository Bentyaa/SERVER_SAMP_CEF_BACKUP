# Desain Irisan 1 (M2a) — Sistem Ekonomi: ATM, Bank, Transfer & Payday

- **Branch:** `port-economy` (bercabang dari `main` `01bf17a`, setelah merge `theme-verified` + `port-audit`)
- **Tahap:** **TAHAP A — Desain Saja (Belum Ada Kode / Migrasi SQL)**
- **Referensi Arsitektur:** [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), [database.inc](file:///d:/SERVER_SAMP_CEF/server/src/core/database.inc), [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc), [cef_bridge.inc](file:///d:/SERVER_SAMP_CEF/server/src/cef/cef_bridge.inc)
- **Prinsip Wajib:**
  - Database bersih (tidak mengimpor data `hope3.0.sql`).
  - Semua nilai uang bertipe **integer bulat** (tanpa `FLOAT`/`DOUBLE`/`DECIMAL`).
  - **Server-authoritative:** seluruh input dari CEF dianggap tidak dipercaya dan wajib divalidasi ulang di sisi Pawn & MariaDB.
  - **100% query asinkron** (`mysql_tquery` + `mysql_format` `%e`/`%d`), **0 `mysql_query` sinkron**.
  - Menjamin bug kritis server lama (`systems_bank.inc` validasi tanpa `return 1;`) tidak mungkin terulang.

---

## 1. Skema Database Migrasi `003a` (`server/sql/003a_economy.sql`)

> **Catatan Eksekusi:** File migrasi `server/sql/003a_economy.sql` baru akan ditulis pada **Tahap B** dan **dijalankan manual oleh pemilik sebagai `root`** (bukan oleh agent dan bukan oleh `sampuser`). Seluruh tabel wajib `ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci`.

### 1.1 Perubahan pada Tabel `characters` (Sudah Ada dari `001` + `002`)

Kolom `cash INT NOT NULL DEFAULT 5000`, `bank INT NOT NULL DEFAULT 25000`, dan `bank_account VARCHAR(16) NULL DEFAULT NULL` sudah ada di `characters`. Migrasi `003a` menambahkan keunikan nomor rekening, pelacakan payday berbasis integer, dan backfill rekening untuk karakter M1 yang sudah ada:

| Operasi | Kolom / Indeks | Tipe & Batasan | Keterangan |
| :--- | :--- | :--- | :--- |
| `ADD UNIQUE KEY` | `uq_characters_bank_account` | `UNIQUE (bank_account)` | Menjamin nomor rekening unik (format 8 digit numerik `"10000001"` = `10000000 + characters.id`). |
| `ADD COLUMN` | `payday_minutes` | `SMALLINT UNSIGNED NOT NULL DEFAULT 0` | Akumulasi menit bermain aktif (0..59) menuju siklus payday berikutnya. |
| `ADD COLUMN` | `payday_accrued` | `INT UNSIGNED NOT NULL DEFAULT 0` | Total saldo payday siap klaim (integer bulat, maks `ECON_MAX_PAYDAY_ACCRUED`). |
| Backfill aman | `UPDATE characters` | `SET bank_account = LPAD(10000000 + id, 8, '0') WHERE bank_account IS NULL` | Memberi nomor rekening deterministik untuk karakter M1 yang belum memilikinya. |

*(Catatan rentang integer Pawn 32-bit bertanda: batas saldo maks ditetapkan `ECON_MAX_BALANCE = 1_000_000_000` dan batas transaksi tunggal `ECON_MAX_TX_AMOUNT = 50_000_000` sehingga `saldo + nominal <= 1_050_000_000`, jauh di bawah `INT_MAX = 2_147_483_647` — mustahil terjadi integer overflow 32-bit baik di Pawn maupun MariaDB.)*

### 1.2 Tabel Baru: `atms`

Menyimpan titik ATM dinamis di dunia game (dimuat sekali saat `OnGameModeInit` ke array memori + objek `streamer` model `2942` + 3D text label).

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `label` | `VARCHAR(48)` | NO | `'ATM Kota Impian'` | Nama lokasi ATM (mis. `ATM Unity Station`) |
| `pos_x` | `FLOAT` | NO | — | Koordinat X dunia *(posisi peta, bukan uang)* |
| `pos_y` | `FLOAT` | NO | — | Koordinat Y dunia |
| `pos_z` | `FLOAT` | NO | — | Koordinat Z dunia |
| `rot_z` | `FLOAT` | NO | `0.0` | Rotasi Z objek ATM (`2942`) |
| `interior` | `INT` | NO | `0` | Interior ID |
| `virtual_world` | `INT` | NO | `0` | Virtual World ID |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK ke `users(id)` `ON DELETE SET NULL` |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu pembuatan |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `KEY idx_atms_world_int (virtual_world, interior)`
  - `CONSTRAINT fk_atms_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL`
- **Seed Awal (5 Lokasi Los Santos):** Unity Station (dekat `DEFAULT_SPAWN` `1715.27, -1912.23, 13.57` agar langsung mudah diuji), Pershing Square / Balai Kota, Idlewood Gas Station, Market Plaza, dan Santa Maria Beach.

### 1.3 Tabel Baru: `bank_transactions`

Buku besar transaksi finansial yang tidak dapat diubah (append-only ledger) untuk riwayat di UI Bank CEF dan rekonsiliasi saldo.

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `BIGINT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `tx_type` | `ENUM('deposit','withdraw','transfer_out','transfer_in','payday','admin_adjust')` | NO | — | Jenis mutasi uang |
| `from_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter sumber (FK `characters(id)` `ON DELETE SET NULL`) |
| `to_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter tujuan (FK `characters(id)` `ON DELETE SET NULL`) |
| `amount` | `INT UNSIGNED` | NO | — | Nominal pokok transaksi (integer > 0) |
| `fee` | `INT UNSIGNED` | NO | `0` | Biaya admin transaksi (integer >= 0, default 0) |
| `balance_after` | `INT` | NO | — | Saldo bank pemilik baris mutasi tepat sesudah transaksi commit |
| `counterparty_name` | `VARCHAR(32)` | NO | `''` | Nama karakter/sumber lawan transaksi untuk tampilan cepat riwayat |
| `note` | `VARCHAR(128)` | NO | `''` | Keterangan singkat yang sudah disanitasi |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu commit transaksi |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `KEY idx_btx_from_time (from_char_id, created_at)`
  - `KEY idx_btx_to_time (to_char_id, created_at)`
  - `KEY idx_btx_type_time (tx_type, created_at)`
  - `CONSTRAINT fk_btx_from_char FOREIGN KEY (from_char_id) REFERENCES characters (id) ON DELETE SET NULL`
  - `CONSTRAINT fk_btx_to_char FOREIGN KEY (to_char_id) REFERENCES characters (id) ON DELETE SET NULL`

---

## 2. Hak Akses `sampuser` (Tanpa DDL)

Akun runtime `sampuser` **tidak memerlukan hak tambahan apa pun** dari hak minimal yang sudah terverifikasi pada M1:

| Hak Akses pada `samp_cef_rp.*` | Status `sampuser` | Penggunaan di Modul Ekonomi |
| :--- | :-: | :--- |
| `SELECT` | **Sudah ada** | Memuat ATM, lookup rekening tujuan, membaca saldo & riwayat `bank_transactions`, `SELECT ... FOR UPDATE`. |
| `INSERT` | **Sudah ada** | Mencatat baris ke `bank_transactions`, `audit_logs`, dan `/addatm` ke `atms`. |
| `UPDATE` | **Sudah ada** | Pembaruan saldo bersyarat pada `characters` (`cash`, `bank`, `payday_minutes`, `payday_accrued`, `bank_account`). |
| `DELETE` | **Sudah ada** | Menghapus ATM via `/delatm`. |
| `CREATE TEMPORARY TABLES`, `LOCK TABLES` | **Sudah ada** | Dipertahankan hanya untuk prosedur backup `mysqldump`; tidak digunakan oleh modul ekonomi. |
| `CREATE`, `ALTER`, `DROP`, `EXECUTE`, `SUPER` | **DILARANG / TIDAK PERLU** | Migrasi `003a_economy.sql` dijalankan manual oleh pemilik sebagai `root`. Tidak menggunakan Stored Procedure sehingga `EXECUTE` tidak diperlukan. |

---

## 3. Arsitektur Transaksi Atomik & Pencegahan Race / Double Spend

### 3.1 Mengapa Tidak Boleh Memisah `START TRANSACTION` di Beberapa `mysql_tquery`
Pada MySQL R41-4 (`gDbHandle`), seluruh `mysql_tquery` berbagi koneksi antrean FIFO yang sama. Jika `START TRANSACTION`, `UPDATE`, dan `COMMIT` dipisah ke beberapa callback `mysql_tquery` terpisah, query milik pemain lain bisa **menyela di tengah transaksi** — menyebabkan rollback silang atau lock macet.

### 3.2 Solusi: Handle Ekonomi Khusus (`gEconDbHandle`) dengan `MULTI_STATEMENTS` + `POOL_SIZE = 1`
- **`gDbHandle` (utama):** tetap `MULTI_STATEMENTS = false` (pertahanan berlapis terhadap stacked-query SQLi untuk seluruh sistem lain).
- **`gEconDbHandle` (khusus ekonomi):** koneksi tambahan memakai kredensial `sampuser` yang sama dari `db.ini`, dengan `MULTI_STATEMENTS = true` dan `POOL_SIZE = 1`. Hanya digunakan oleh `server/src/economy/` dengan parameter integer `%d` dan string ter-escape `%e` ketat.
- Setiap operasi uang dikirim sebagai **1 batch `mysql_tquery(gEconDbHandle, ...)` atomik** yang berjalan utuh dari `START TRANSACTION` hingga `COMMIT` pada satu koneksi InnoDB tanpa mungkin disela query lain.

### 3.3 Pencegahan Timpaan Saldo oleh `Player_Save()` (Temuan Kritis Arsitektur M1)
Saat ini [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc#L284) menulis ulang `cash=%d, bank=%d` pada `OnAutoSaveTick` dan `OnPlayerDisconnect`. Jika Pemain B sedang online lalu menerima transfer dari Pemain A di DB, `Player_Save(B)` dengan cache memori lama bisa menimpa saldo baru B!
- **Aturan Baru pada Tahap B:**
  1. `characters.cash` dan `characters.bank` di MariaDB adalah **Single Source of Truth**.
  2. Hapus `cash=%d, bank=%d` dari `UPDATE characters` pada `Player_Save(playerid)` (simpan hanya atribut non-finansial: skin, HP, armour, needs, knockdown, level, playtime, posisi, `payday_minutes`).
  3. Seluruh mutasi uang — termasuk `/setmoney` dan `/givemoney` di `admin_cmds.inc` — **wajib** melalui fungsi atomik di `server/src/economy/` yang mengeksekusi transaksi DB lalu menyinkronkan `gPlayer[playerid][pCash]`/`pBank`, `Player_ApplyMoney`, dan `Hud_SyncPlayer` dari hasil `SELECT` pasca-commit.

### 3.4 Pola SQL Atomik Per Operasi

#### A. Deposit (`cash -> bank`)
```sql
START TRANSACTION;
UPDATE characters
   SET cash = cash - %d,
       bank = bank + %d
 WHERE id = %d
   AND cash >= %d
   AND bank <= (%d - %d);
SET @ok = ROW_COUNT();
INSERT INTO bank_transactions (tx_type, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'deposit', id, id, %d, 0, bank, 'ATM Setor Tunai', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_deposit', %d, id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;
COMMIT;
```
- `UPDATE ... WHERE id = ? AND cash >= amount AND bank <= (MAX_BALANCE - amount)` otomatis mengambil **InnoDB row exclusive lock (`X-lock`)** dan memastikan saldo cukup + bebas overflow dalam satu langkah atomik.
- `bank_transactions` dan `audit_logs` hanya di-insert jika `@ok = 1`.
- Callback Pawn membaca result set terakhir (`cache_set_result(cache_num_results() - 1)`) untuk menyinkronkan saldo otoritatif.

#### B. Withdraw (`bank -> cash`)
Pola identik dengan kondisi terbalik:
```sql
START TRANSACTION;
UPDATE characters
   SET bank = bank - %d,
       cash = cash + %d
 WHERE id = %d
   AND bank >= %d
   AND cash <= (%d - %d);
SET @ok = ROW_COUNT();
INSERT INTO bank_transactions (tx_type, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'withdraw', id, id, %d, 0, bank, 'ATM Tarik Tunai', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_withdraw', %d, id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;
COMMIT;
```

#### C. Transfer Antar Rekening (`from.bank -> to.bank`, Bebas Deadlock)
1. **Fase 1 (Lookup Asinkron Read-Only):** `SELECT id, user_id, name, bank_account FROM characters WHERE bank_account = '%e' LIMIT 1`. Validasi target ditemukan dan `targetCharId != senderCharId`.
2. **Fase 2 (Transaksi Atomik Berurutan PK — Anti-Deadlock):**
   Mengunci kedua baris **selalu urut `id ASC`** (`ORDER BY id ASC FOR UPDATE`) sehingga skenario **Pemain A -> B dan Pemain B -> A pada milidetik yang sama** tidak pernah deadlock:
```sql
START TRANSACTION;
SELECT id FROM characters WHERE id IN (%d, %d) ORDER BY id ASC FOR UPDATE;
SET @can_recv = (SELECT COUNT(*) FROM characters WHERE id = %d AND bank <= (%d - %d));
UPDATE characters
   SET bank = bank - %d
 WHERE id = %d
   AND bank >= %d
   AND @can_recv = 1;
SET @ok = ROW_COUNT();
UPDATE characters
   SET bank = bank + %d
 WHERE id = %d AND @ok = 1;
INSERT INTO bank_transactions (tx_type, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_out', %d, %d, %d, %d, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO bank_transactions (tx_type, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_in', %d, %d, %d, 0, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_transfer', %d, %d, %s, %d, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
SELECT @ok AS ok,
       (SELECT bank FROM characters WHERE id = %d) AS sender_bank,
       (SELECT bank FROM characters WHERE id = %d) AS target_bank;
COMMIT;
```
- **Target Online maupun Offline:** Jika target sedang online (`Economy_FindOnlineByCharId(targetCharId)`), callback segera memperbarui `gPlayer[targetid][pBank] = targetBank`, memanggil `Hud_SyncPlayer(targetid, false)`, mengirim toast HUD *"Transfer masuk $X dari Nama_Pengirim"*, dan menyegarkan UI Bank jika sedang terbuka. Jika pengirim disconnect di tengah transaksi, transaksi InnoDB tetap selesai atomik tanpa korupsi dan callback tetap menyinkronkan target bila online.

#### D. Akumulasi & Klaim Payday (`payday_accrued -> bank`)
- **Akumulasi (per 60 detik di `OnNeedsTick`):**
  - Hanya bertambah bila `pLoggedIn && pSpawned && !pKnockedDown`.
  - Ketika `pPaydayMinutes >= ECON_PAYDAY_INTERVAL_MIN` (`60` menit):
    - Perhitungan **murni integer**: `basePay = 1500`, `interest = clamp(bank / 1000, 0, 2500)` (`0,1%` saldo bank dibulatkan ke bawah, maks `$2.500`), `totalReward = basePay + interest`.
    - Reset `pPaydayMinutes = 0`, jalankan transaksi atomik menambah `characters.payday_accrued = LEAST(payday_accrued + reward, ECON_MAX_PAYDAY_ACCRUED)` + `payday_minutes = 0` + `audit_logs ('payday_accrue')`, lalu kirim toast HUD *"Payday tersedia ($X)! Kunjungi ATM untuk klaim."*
- **Klaim Payday (melalui UI Bank di ATM):**
```sql
START TRANSACTION;
SELECT payday_accrued, bank INTO @acc, @cur_bank FROM characters WHERE id = %d FOR UPDATE;
SET @claim = IF(@acc > 0 AND @cur_bank <= (%d - @acc), @acc, 0);
UPDATE characters
   SET bank = bank + @claim,
       payday_accrued = payday_accrued - @claim
 WHERE id = %d AND @claim > 0;
SET @ok = ROW_COUNT();
INSERT INTO bank_transactions (tx_type, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'payday', NULL, id, @claim, 0, bank, 'Pemerintah Kota', 'Klaim Payday'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'payday_claim', %d, id, NULL, NULL, CONCAT('Klaim payday sebesar $', @claim)
  FROM characters WHERE id = %d AND @ok = 1;
SELECT @ok AS ok, @claim AS claimed, cash, bank, payday_accrued FROM characters WHERE id = %d;
COMMIT;
```
- **Anti Double-Claim:** Karena baris dikunci `FOR UPDATE` dan `payday_accrued` di-nolkan di dalam transaksi yang sama, klik ganda/spam pada tombol klaim akan selalu melihat `@acc = 0` pada permintaan kedua.

---

## 4. Validasi Server, Rate Limit & Perlindungan Anti-Regresi Bug Lama

### 4.1 Konstanta & Batasan Server (`server/src/economy/economy_config.inc`)
- `ECON_MIN_TX_AMOUNT = 1`
- `ECON_MAX_TX_AMOUNT = 50000000` (`$50.000.000` per transaksi)
- `ECON_MAX_BALANCE = 1000000000` (`$1.000.000.000` maks saldo tunai atau bank)
- `ECON_MAX_PAYDAY_ACCRUED = 5000000` (`$5.000.000` maks akumulasi payday belum diklaim)
- `ECON_ATM_RANGE = 2.5` meter (selalu diperiksa ulang di server saat buka ATM **dan** saat eksekusi event transaksi)
- `ECON_TX_COOLDOWN_MS = 1500` ms per pemain (`GetTickCount()` selisih aman)
- `ECON_MAX_NOTE_LEN = 64` karakter (hanya ASCII cetak aman, tanpa karakter kontrol/`|`/`~`/`<`/`>`)
- `ECON_ACCOUNT_LEN = 8` digit numerik (`0-9`)

### 4.2 Gerbang Validasi Wajib (Early-Return Guard)
Setiap handler event CEF dan perintah ekonomi wajib melewati fungsi gerbang terpusat **yang selalu diakhiri `return 1;`** saat gagal — **menghilangkan kemungkinan terulangnya bug `systems_bank.inc` lama (validasi tanpa `return`)**:

1. **Verifikasi Identitas & Browser:** `browserid == BROWSER_ID_BANK`, `pBankOpen == true`, `pLoggedIn && pSpawned && !pKnockedDown`, `Db_IsConnected() && Econ_IsDbConnected()`.
2. **Verifikasi Jarak ATM:** `Econ_IsNearAnyAtm(playerid)` (jarak <= `2.5m`, interior & virtual world cocok). Jika pemain menjauh/diteleport saat UI terbuka, tutup browser & tolak transaksi.
3. **Verifikasi Lock & Rate Limit:**
   - Jika `gPlayer[playerid][pEconTxBusy]` bernilai `true` -> tolak dengan pesan *"Transaksi sebelumnya masih diproses..."* dan **`return 1;`**.
   - Jika `GetTickCount() - gPlayer[playerid][pLastEconTick] < ECON_TX_COOLDOWN_MS` -> tolak dengan pesan *"Tunggu sebentar sebelum transaksi berikutnya."* dan **`return 1;`**.
4. **Parsing & Validasi Nominal:**
   - Terima nominal sebagai `Argument_String` dari CEF, lalu parse lewat `Econ_ParsePositiveInt(amountStr, amount)`:
     - Wajib non-kosong, panjang `1..9` digit, **hanya karakter `'0'..'9'`** (otomatis menolak `"-500"`, `"10.5"`, `"1e5"`, spasi, dan input > 999.999.999 yang bisa overflow 32-bit `strval`).
     - Wajib `ECON_MIN_TX_AMOUNT <= amount <= ECON_MAX_TX_AMOUNT`.
   - Jika gagal -> emit `bank:result(false, ...)` + **`return 1;`**.
5. **Pre-Check Saldo & Batas Maksimum (Diikuti Enforcement Ulang di SQL `WHERE`):**
   - Deposit: `amount <= pCash` dan `pBank <= ECON_MAX_BALANCE - amount`.
   - Withdraw: `amount <= pBank` dan `pCash <= ECON_MAX_BALANCE - amount`.
   - Transfer: format rekening tujuan 8 digit valid, `strcmp(targetAcc, pBankAccount) != 0`, `amount <= pBank`.
   - Payday claim: `pPaydayAccrued > 0` dan `pBank <= ECON_MAX_BALANCE - pPaydayAccrued`.
   - Jika gagal -> emit `bank:result(false, ...)` + **`return 1;`**.
6. **Session Sequence Token (`pSessionSeq`):** Dinaikkan setiap connect, disconnect, dan ganti karakter. Setiap callback `mysql_tquery` mengecek `IsPlayerConnected(playerid) && gPlayer[playerid][pSessionSeq] == seq && gPlayer[playerid][pCharId] == charId` sebelum menyentuh state pemain, dan **selalu** melepaskan `pEconTxBusy = false` di akhir jalur (sukses maupun error `OnQueryError`).

---

## 5. Pencatatan Audit Log (`audit_logs`)

Setiap perubahan uang **wajib** tercatat di `audit_logs`:

| `category` | `action` | `actor_*` | `target_*` | Contoh `summary` |
| :--- | :--- | :--- | :--- | :--- |
| `economy` | `bank_deposit` | user & char pemain | `NULL` | `Setor tunai $5000 ke rekening 10000001 (bank=$30000)` |
| `economy` | `bank_withdraw` | user & char pemain | `NULL` | `Tarik tunai $2000 dari rekening 10000001 (bank=$28000)` |
| `economy` | `bank_transfer` | user & char pengirim | user & char penerima | `Transfer $10000 dari 10000001 ke 10000002 (Nama_Target) [note]` |
| `economy` | `payday_accrue` | user & char pemain | `NULL` | `Akumulasi payday +$1525 (gaji=$1500 bunga=$25)` |
| `economy` | `payday_claim` | user & char pemain | `NULL` | `Klaim payday sebesar $1525 ke rekening 10000001` |
| `admin` | `atm_create` | user & char admin | `NULL` | `Membuat ATM #6 'ATM Balai Kota' di (1481.0,-1740.0,13.5)` |
| `admin` | `atm_delete` | user & char admin | `NULL` | `Menghapus ATM #6` |
| `admin` | `payday_force` | user & char admin | user & char target | `Memicu siklus payday uji untuk Nama_Target` |
| `admin` | `setmoney` / `givemoney` | user & char admin | user & char target | Tetap tercatat saat diarahkan ke fungsi atomik ekonomi |

---

## 6. Daftar Event Bridge CEF & Perintah

### 6.1 Registrasi Browser & Perintah
- **Browser ID:** `BROWSER_ID_BANK = 1006` (`CEF_URL_BANK = "http://cef/rp_ui/pages/bank/index.html"`, layer `55`, fokus kursor aktif, `html`/`body` **100% transparan**).
- **Perintah Pemain:**
  - `/atm` (alias `/bank`): membuka UI Bank CEF jika berada dalam radius `2.5m` dari ATM aktif, tidak knockdown, dan tidak sedang membuka inventory/credits.
  - `/payday`: menampilkan status progres menit & saldo payday siap klaim di chat/toast.
- **Perintah Admin:**
  - `/addatm [label]` (Lv 4+): menambah ATM di posisi admin dan menyimpan ke `atms` (async `mysql_tquery`).
  - `/delatm [id]` (Lv 4+): menghapus ATM dari dunia & DB.
  - `/gotoatm [id]` (Lv 2+): teleport ke ATM tertentu.
  - `/paydaynow [id/nama]` (Lv 4+): memicu 1 siklus akumulasi payday untuk pengujian manual.

### 6.2 Event CEF -> Pawn (Masuk ke Server)

| Nama Event | Argumen `CEF_RegisterEvent` | Validasi Server Wajib |
| :--- | :--- | :--- |
| `bank:ui_ready` | *(tanpa argumen)* | Cek `browserid == BROWSER_ID_BANK && pBankOpen && pLoggedIn`. Server membalas `bank:state` + `bank:history_data` (20 transaksi terbaru). |
| `bank:deposit` | `Argument_String` (`amountStr`) | Gerbang §4.2 (jarak ATM, busy/cooldown, parse digit positif `1..50.000.000`, `amount <= pCash`, anti-overflow `pBank`). |
| `bank:withdraw` | `Argument_String` (`amountStr`) | Gerbang §4.2 (jarak ATM, busy/cooldown, parse digit positif `1..50.000.000`, `amount <= pBank`, anti-overflow `pCash`). |
| `bank:transfer` | `Argument_String` (`targetAccount`), `Argument_String` (`amountStr`), `Argument_String` (`note`) | Gerbang §4.2 + rekening tepat 8 digit + bukan rekening sendiri + sanitasi `note` (maks 64 char) + cek target di DB + transaksi terkunci `ORDER BY id ASC FOR UPDATE`. |
| `bank:claim_payday` | *(tanpa argumen)* | Gerbang §4.2 + `pPaydayAccrued > 0` + anti-overflow `pBank` + klaim atomik `FOR UPDATE`. |
| `bank:history` | *(tanpa argumen)* | Cek `pBankOpen && pLoggedIn` + cooldown 1000 ms; mengambil 20 mutasi terbaru `WHERE from_char_id=%d OR to_char_id=%d ORDER BY id DESC LIMIT 20`. |
| `bank:close` | *(tanpa argumen)* | Cek `browserid == BROWSER_ID_BANK`; tutup browser, lepas fokus kursor (`CEF_FocusBrowser(..., false)`), set `pBankOpen = false`. |

### 6.3 Event Pawn -> CEF (Keluar dari Server)

| Target Browser | Nama Event | Payload | Tujuan |
| :--- | :--- | :--- | :--- |
| `BROWSER_ID_BANK` | `bank:state` | `(charName: str, accountNo: str, cash: int, bank: int, paydayAccrued: int, paydayMinutes: int, paydayInterval: int, maxTx: int)` | Sinkronisasi kartu identitas rekening, saldo tunai/bank, dan progres payday. |
| `BROWSER_ID_BANK` | `bank:history_data` | `(rowsEncoded: str)` — format aman `id~type~amount~balanceAfter~counterparty~note~createdAt` dipisah `\|` (karakter `~` & `\|` dibersihkan di server, dirender XSS-safe via `textContent`) | Menampilkan maksimal 20 mutasi terakhir pada tab Riwayat. |
| `BROWSER_ID_BANK` | `bank:result` | `(ok: bool, action: str, message: str)` | Melepas state loading tombol di UI Bank dan menampilkan umpan balik sukses/galat. |
| `BROWSER_ID_HUD` | `hud:toast` | `(tone: str ['info'|'success'|'warning'|'error'], title: str, message: str, durationMs: int)` | Menampilkan notifikasi toast ringan di pojok kanan-atas HUD (**0 `backdrop-filter`**) untuk konfirmasi ATM, transfer masuk, dan notifikasi payday. |

---

## 7. Wireframe Halaman Bank CEF & Toast HUD (Tema 3D Glass Kota Impian)

### 7.1 Kepatuhan Aturan Visual & Kinerja CEF
- **Halaman In-Game Transparan Penuh:** `html, body { background: transparent !important; }` — tidak ada gambar latar atau vinyet gelap menutupi dunia game.
- **Batas `backdrop-filter`:**
  - `ui/src/pages/bank/`: **maksimal 1 lapisan** `backdrop-filter` hanya pada container modal utama `.glass-card--strong` (`width: min(860px, 92vw)`). Seluruh sub-kartu saldo, `.ki-well`, chip nominal cepat, input, tombol, dan baris riwayat menggunakan **0 `backdrop-filter`**.
  - Toast HUD (`ui/src/pages/hud/`): **0 `backdrop-filter`** (latar solid semi-transparan `--ki-navy-surface` + bevel 4 sisi + garis aksen warna status).
- **Tipografi & Palet:** Opsi A (Navy-Emas-Perak `#05102d`–`#1e2446`, `#e7c48b`, `#dadfef`, Barlow Condensed 700/800 + Inter lokal, memakai `../../shared/theme.css`, `../../shared/components.css`, `../../shared/glass-tilt.js`).

### 7.2 Wireframe Halaman Bank (`ui/src/pages/bank/index.html`)

```text
  (Layar game 3D GTA:SA tetap terlihat transparan di sekeliling panel)

  +==============================================================================+
  |  [Logo 128]  BANK KOTA IMPIAN · ATM          No. Rek: 10000001   [Salin] [X] |
  |              Budi Santoso                                                    |
  +------------------------------------------------------------------------------+
  |  +--------------------------+  +--------------------------+  +------------+  |
  |  | UANG TUNAI (.ki-well)    |  | SALDO BANK (.ki-well)    |  | PAYDAY     |  |
  |  | $5.000                   |  | $25.000                  |  | $1.525     |  |
  |  +--------------------------+  +--------------------------+  | 42/60 mnt  |  |
  |                                                              +------------+  |
  +------------------------------------------------------------------------------+
  |  [ Setor Tunai ]  [ Tarik Tunai ]  [ Transfer ]  [ Payday & Riwayat ]        |
  +------------------------------------------------------------------------------+
  |  (Contoh Tab Aktif: Transfer)                                                |
  |                                                                              |
  |  Rekening Tujuan (8 digit)          Nominal Transfer ($)                     |
  |  [ 10000002                    ]    [ 10000                         ]        |
  |                                     [+$500] [+$1.000] [+$5.000] [+$25.000]   |
  |  Catatan (opsional, maks 64 huruf)                                           |
  |  [ Pembayaran sewa bengkel                                          ]        |
  |                                                                              |
  |  Status: Siap mengirim transaksi.                   [ Kirim Transfer -> ]    |
  |          (Tombol terkunci & spinner ringan selama menunggu bank:result)      |
  +==============================================================================+
```

### 7.3 Wireframe Toast Notifikasi di HUD (`ui/src/pages/hud/`)

```text
                                      +----------------------------------------+
                                      | [Ikon] TRANSFER MASUK                  |
                                      | Anda menerima $10.000 dari Siti Rahma. |
                                      +----------------------------------------+
                                      (Maks 3 toast bertumpuk, auto-hilang 4 dtk,
                                       pointer-events: none, 0 backdrop-filter)
```

---

## 8. Matriks Kasus Uji & Pencegahan Bug Lama (`systems_bank.inc`)

Setiap jalur wajib diuji (unit test bridge Node + verifikasi manual in-game & `SELECT` DB di Tahap B–C) untuk memastikan tidak ada celah validasi tanpa `return`, integer overflow, atau race condition:

| ID | Jalur / Skenario | Input / Kondisi | Hasil Diharapkan (Server + DB + UI) |
| :-: | :--- | :--- | :--- |
| **T-01** | **Deposit Valid** | Tunai `$5.000`, Bank `$25.000`, setor `"2000"` | Tunai menjadi `$3.000`, Bank `$27.000` di DB & HUD; 1 baris `bank_transactions(deposit)` + 1 baris `audit_logs(bank_deposit)`. |
| **T-02** | **Deposit Invalid (Anti-Bug Lama `systems_bank.inc`)** | Setor `"0"`, `"-500"`, `"abc"`, `"99999999999"`, atau `"999999"` (> tunai) | Server langsung menolak (`return 1;`) sebelum query DB; tunai & bank **tidak berubah sama sekali**; 0 baris baru di `bank_transactions` & `audit_logs`; pesan galat tampil di UI. |
| **T-03** | **Withdraw Valid** | Bank `$27.000`, tarik `"7000"` | Bank `$20.000`, Tunai `$10.000`; 1 baris `bank_transactions(withdraw)` + 1 baris `audit_logs(bank_withdraw)`. |
| **T-04** | **Withdraw Invalid (Anti-Bug Lama `systems_bank.inc`)** | Tarik `"0"`, `"-1000"`, `"10.5"`, atau melebihi saldo bank | Server langsung menolak (`return 1;`); saldo tunai & bank **tetap identik**; 0 mutasi DB. |
| **T-05** | **Transfer Valid (Target Online & Offline)** | A (`10000001`) kirim `"5000"` ke B (`10000002`) | Bank A berkurang `$5.000`, Bank B bertambah `$5.000`; tercatat `transfer_out` + `transfer_in` + `audit_logs(bank_transfer)`. Jika B online, saldo HUD B langsung naik & toast masuk tampil; jika B offline, saldo B sudah bertambah saat login berikutnya. |
| **T-06** | **Transfer Invalid (Anti-Bug Lama `systems_bank.inc`)** | Rekening tidak terdaftar, format bukan 8 digit, rekening sendiri (`10000001`), nominal `<= 0`, atau > saldo bank | Ditolak bersih (`return 1;`), tidak ada pengurangan saldo A, tidak ada penambahan ke siapa pun, 0 baris mutasi. |
| **T-07** | **Spam Klik & Double Spend** | Klik tombol Setor/Tarik/Transfer/Klaim Payday 5x cepat berturut-turut | Permintaan ke-1 diproses; permintaan ke-2..5 ditolak oleh `pEconTxBusy` / rate-limit `1500 ms`; hanya **1** transaksi terjadi di DB. |
| **T-08** | **Transfer Bersamaan 2 Pemain (Anti-Deadlock)** | A -> B `$5.000` dan B -> A `$5.000` dikirim pada saat bersamaan | Kunci `ORDER BY id ASC FOR UPDATE` mengeksekusi keduanya berurutan tanpa deadlock, saldo akhir A & B konsisten dengan seluruh baris `bank_transactions`. |
| **T-09** | **Disconnect di Tengah Transaksi** | Pengirim keluar game saat transaksi sedang berjalan / sesudah terima transfer | Transaksi DB selesai atomik atau rollback utuh; `Player_Save` pada disconnect **tidak menimpa** `cash`/`bank`; saldo saat reconnect 100% cocok dengan DB. |
| **T-10** | **Payday Akumulasi & Klaim** | `/paydaynow` -> cek saldo `payday_accrued` -> klaim 2x di ATM | Klaim ke-1 memindahkan tepat `payday_accrued` ke `bank` dan me-reset `payday_accrued = 0`; klaim ke-2 ditolak (*"Belum ada payday yang dapat diklaim"*). |
| **T-11** | **Bypass Event CEF & Jarak ATM** | Menjauh > `2.5m` dari ATM lalu kirim event `bank:withdraw`, atau kirim event saat `pBankOpen == false` / `pKnockedDown == true` | Server menolak seluruh event dan menutup browser bila terbuka; 0 perubahan saldo. |
| **T-12** | **SQL Injection pada Catatan/Rekening** | Kirim `note = "'; DROP TABLE characters; --"` atau `targetAccount = "1' OR '1'='1"` | `targetAccount` ditolak validasi digit ketat; `note` disanitasi & di-escape `%e` (plus `sampuser` tak punya hak `DROP`); tabel tetap utuh. |

---

## Ringkasan File yang Akan Dibuat / Diubah di Tahap B–C *(Menunggu Persetujuan)*

- **Tahap B:**
  - `server/sql/003a_economy.sql` *(tidak dijalankan oleh agent; dijalankan manual oleh pemilik sebagai `root`)*
  - `server/src/economy/` (`economy_config.inc`, `economy_db.inc`, `atm_system.inc`, `bank_system.inc`, `payday_system.inc`)
  - Integrasi minimal di `server/src/core/{config.inc,database.inc}`, `server/src/player/{player_data.inc,needs_system.inc}`, `server/src/character/char_system.inc`, `server/src/commands/admin_cmds.inc`, `server/src/cef/cef_bridge.inc`, `server/gamemodes/main.pwn`
  - `ui/src/pages/bank/{index.html,bank.css,bank.js}` + komponen toast di `ui/src/pages/hud/` + unit test Node di `ui/tests/`
- **Tahap C:**
  - `docs/manual-test-economy.md`
