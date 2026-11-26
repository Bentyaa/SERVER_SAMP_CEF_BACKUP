# Desain Irisan 1 (M2a) — Sistem Ekonomi: ATM, Bank, Transfer & Payday (Revisi 1)

- **Branch:** `port-economy` (bercabang dari `main` `01bf17a`, setelah merge `theme-verified` + `port-audit`)
- **Status:** **TAHAP A (Revisi Final — Smoke Test MySQL R41-4 `MULTI_STATEMENTS` Terverifikasi Langsung)**
- **Referensi Arsitektur:** [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), [a_mysql.inc](file:///d:/SERVER_SAMP_CEF/server/include/a_mysql.inc), [database.inc](file:///d:/SERVER_SAMP_CEF/server/src/core/database.inc), [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc), [cef_bridge.inc](file:///d:/SERVER_SAMP_CEF/server/src/cef/cef_bridge.inc)
- **Prinsip Wajib:**
  - Database bersih (tidak mengimpor data `hope3.0.sql`).
  - Semua nilai uang bertipe **integer bulat** (tanpa `FLOAT`/`DOUBLE`/`DECIMAL`).
  - **Server-authoritative:** seluruh input dari CEF dianggap tidak dipercaya dan wajib divalidasi ulang di sisi Pawn & MariaDB.
  - **100% query asinkron** (`mysql_tquery` + `mysql_format` **hanya `%d` dan `%e`** — **0 `%s`** pada SQL ekonomi, **0 `mysql_query` sinkron**).
  - Menjamin bug kritis server lama (`systems_bank.inc` validasi tanpa `return 1;`) tidak mungkin terulang.

---

## 0. Hasil Verifikasi Empiris Smoke Test MySQL R41-4 (`MULTI_STATEMENTS`)

Sebelum membangun modul ekonomi, dilakukan smoke test terisolasi langsung menggunakan **`omp-server.exe v1.6.7.3218` + `mysql.dll R41-4` + `MariaDB 10.4.32`** (`sampuser` pada tabel sementara `CREATE TEMPORARY TABLE tmp_econ_smoke, tmp_econ_ledger ENGINE=InnoDB`, tanpa menyentuh tabel permanen).

### 0.1 Verifikasi Nama Fungsi di [a_mysql.inc](file:///d:/SERVER_SAMP_CEF/server/include/a_mysql.inc) (R41-4)
- Opsi koneksi (`enum E_MYSQL_OPTION`, L55–67): `AUTO_RECONNECT`, `MULTI_STATEMENTS`, `POOL_SIZE`, `SERVER_PORT` diset via `mysql_set_option(opt, ...)`.
- Multi-result cache:
  - `cache_get_result_count(&destination)` (`a_mysql.inc:174`) dan wrapper `cache_num_results()` (`a_mysql.inc:191`).
  - `cache_set_result(result_index)` (`a_mysql.inc:177`, 0-indexed).
  - `cache_num_rows()` (`L179`), `cache_num_fields()` (`L185`), `cache_affected_rows()` (`L254`), `cache_get_value_name_int(...)` (`L236`).
- Error callback: `public OnQueryError(errorid, const error[], const callback[], const query[], MySQL:handle)` (`a_mysql.inc:263`).

### 0.2 Perilaku Nyata yang Terbukti di Runtime (2 Temuan Penting!)
1. **Setiap statement dalam batch — TERMASUK `ROLLBACK`, `START TRANSACTION`, `UPDATE`, `SET`, `INSERT`, dan `COMMIT` — menghasilkan 1 entri result set di R41-4!**
   - Pada uji batch 6 statement (`START TRANSACTION; UPDATE; SET; INSERT; SELECT; COMMIT;`): `cache_num_results() == 6`, dengan **`result[4]` = `SELECT`** (`rows=1, fields=3`) dan **`result[5]` = `COMMIT`** (`rows=0, fields=0`).
   - **Penyesuaian Desain Wajib:** Pindahkan `SELECT` final **SETELAH `COMMIT;`** (`ROLLBACK; START TRANSACTION; ...; COMMIT; SELECT ...;`). Hasil uji 7 statement membuktikan `cache_num_results() == 7` dan `result[6]` (`cache_num_results() - 1`) selalu berisi `SELECT` pasca-commit (`ok=1, id=1, bal=700`).
2. **Kegagalan SQL di tengah batch TIDAK memanggil `OnQueryError`, melainkan memanggil callback normal dengan `cache_num_results() < EXPECTED_RESULTS` sambil membiarkan transaksi tetap TERBUKA!**
   - Pada uji kegagalan disengaja setelah `UPDATE bal = bal - 400` (statement berikutnya `INSERT INTO tmp_nonexistent_table_fail`): `mysql.dll R41-4` berhenti di statement yang gagal, tidak memicu `OnQueryError` (karena statement pertama sukses), dan memanggil callback normal dengan `cache_num_results() == 4` (bukan `7`).
   - **Uji Pemulihan Terbukti Lulus (4/4):**
     - **Test 1 (Batch sukses 7 statement):** `nRes=7, ok=1, bal=700`, ledger = 1 baris.
     - **Test 2 (Gagal di tengah batch + `ROLLBACK;` eksplisit dari callback):** callback mendeteksi `nRes=4 != 7`, mengirim `ROLLBACK;`, verifikasi membuktikan **`bal=700, ledger_cnt=1`** (pengurangan `-400` batal sempurna).
     - **Test 3 (Defense-in-depth — transaksi menggantung diikuti batch berikutnya berawalan `ROLLBACK; START TRANSACTION;`):** batch gagal meninggalkan `UPDATE -250` terbuka, lalu batch berikutnya diawali `ROLLBACK; START TRANSACTION; UPDATE -100 ...; COMMIT; SELECT ...;`. Hasil: **`bal=600, ledger_cnt=2`** (terbukti `-250` ikut di-rollback oleh `ROLLBACK;` pembuka, bukan ter-commit implisit oleh `START TRANSACTION;`!).
     - **Test 4 (Gagal bersyarat `@ok = 0` saat saldo kurang):** `nRes=7, ok=0, bal=600, ledger_cnt=2` (0 mutasi).

---

## 1. Skema Database Migrasi `003a` (`server/sql/003a_economy.sql`)

> **Catatan Eksekusi & Idempotensi:** `server/sql/003a_economy.sql` dirancang **idempotent** untuk MariaDB 10.4.32 (`ADD COLUMN IF NOT EXISTS`, backfill `bank_account` **sebelum** `ADD UNIQUE KEY IF NOT EXISTS`, `CREATE TABLE IF NOT EXISTS`, seed ATM dengan `ON DUPLICATE KEY UPDATE`). Migrasi **hanya dijalankan manual oleh pemilik sebagai `root`** (setelah backup `mysqldump`), bukan oleh agent dan bukan oleh `sampuser`.

### 1.1 Perubahan pada Tabel `characters` (`InnoDB`, `utf8mb4_unicode_ci`)

| Urutan | Operasi Idempotent | Tipe & Batasan | Keterangan |
| :-: | :--- | :--- | :--- |
| 1 | `ADD COLUMN IF NOT EXISTS payday_minutes` | `SMALLINT UNSIGNED NOT NULL DEFAULT 0` | Akumulasi menit aktif (0..59) menuju siklus payday berikutnya. |
| 2 | `ADD COLUMN IF NOT EXISTS payday_accrued` | `INT UNSIGNED NOT NULL DEFAULT 0` | Saldo payday siap klaim (integer bulat, maks `5.000.000`). |
| 3 | `UPDATE characters SET bank_account = LPAD(10000000 + id, 8, '0') WHERE bank_account IS NULL OR bank_account = ''` | Backfill deterministik | Dijalankan **SEBELUM** indeks `UNIQUE` agar karakter M1 lama otomatis memiliki rekening 8 digit unik. |
| 4 | `ADD UNIQUE KEY IF NOT EXISTS uq_characters_bank_account (bank_account)` | `UNIQUE (bank_account)` | Menjamin tidak ada nomor rekening ganda. |

*(Batas aman 32-bit bertanda: `ECON_MAX_BALANCE = 1_000_000_000` dan `ECON_MAX_TX_AMOUNT = 50_000_000` sehingga `saldo + nominal <= 1_050_000_000 < INT_MAX 2_147_483_647` — bebas integer overflow di Pawn maupun MariaDB.)*

### 1.2 Tabel Baru: `atms` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `INT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `label` | `VARCHAR(48)` | NO | `'ATM Kota Impian'` | Nama lokasi ATM |
| `pos_x`, `pos_y`, `pos_z`, `rot_z` | `FLOAT` | NO | `0.0` (untuk `rot_z`) | Koordinat & rotasi objek ATM (`2942`) *(bukan uang)* |
| `interior`, `virtual_world` | `INT` | NO | `0` | Interior & Virtual World |
| `created_by_user_id` | `INT UNSIGNED` | YES | `NULL` | FK ke `users(id)` `ON DELETE SET NULL` |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu dibuat |

- **Indeks & FK:** `PRIMARY KEY (id)`, `KEY idx_atms_world_int (virtual_world, interior)`, `CONSTRAINT fk_atms_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL`.
- **Seed Awal (5 ATM):** Unity Station (dekat `DEFAULT_SPAWN`), Pershing Square / Balai Kota, Idlewood Gas Station, Market Plaza, Santa Maria Beach.

### 1.3 Tabel Baru: `bank_transactions` (`InnoDB`, `utf8mb4_unicode_ci`)

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `BIGINT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `tx_type` | `VARCHAR(24)` | NO | — | Kode mutasi tervalidasi server (`deposit`, `withdraw`, `transfer_out`, `transfer_in`, `payday`, `admin_adjust`, serta ekstensi irisan berikut: `shop_buy`, `vehicle_buy`, `job_pay`, dll. tanpa perlu `ALTER TABLE`) |
| `wallet` | `ENUM('cash','bank')` | NO | `'bank'` | Dompet yang terdampak (mendukung API umum `Econ_Charge`/`Econ_Credit` pada tunai maupun bank) |
| `from_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter sumber (FK `characters(id)` **`ON DELETE RESTRICT`**) |
| `to_char_id` | `INT UNSIGNED` | YES | `NULL` | Karakter tujuan (FK `characters(id)` **`ON DELETE RESTRICT`**) |
| `amount` | `INT UNSIGNED` | NO | — | Nominal pokok transaksi (integer > 0) |
| `fee` | `INT UNSIGNED` | NO | `0` | Biaya transaksi (integer >= 0) |
| `balance_after` | `INT` | NO | — | Saldo dompet (`cash`/`bank`) pemilik baris tepat pasca-commit |
| `counterparty_name` | `VARCHAR(32)` | NO | `''` | Label sumber/lawan transaksi untuk tampilan riwayat |
| `note` | `VARCHAR(128)` | NO | `''` | Keterangan singkat yang sudah disanitasi |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu commit |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - `KEY idx_btx_from_time (from_char_id, created_at)`
  - `KEY idx_btx_to_time (to_char_id, created_at)`
  - `KEY idx_btx_type_time (tx_type, created_at)`
  - `CONSTRAINT fk_btx_from_char FOREIGN KEY (from_char_id) REFERENCES characters (id) ON DELETE RESTRICT`
  - `CONSTRAINT fk_btx_to_char FOREIGN KEY (to_char_id) REFERENCES characters (id) ON DELETE RESTRICT`
- **Keputusan `ON DELETE RESTRICT` pada Ledger `bank_transactions`:**
  - Dipilih **`ON DELETE RESTRICT`** (bukan `SET NULL` atau `CASCADE`) agar jejak buku besar keuangan tidak pernah kehilangan identitas pemilik transaksi dan mencegah eksploitasi *"transfer uang lalu hapus karakter"* untuk menghapus bukti audit.
  - *Konsekuensi desain:* jika nanti fitur penghapusan karakter pemain dibuat, wajib menggunakan **soft-delete** (`deleted_at` / `active = 0`) pada `characters`, bukan `DELETE` keras, sehingga integritas ledger dan rekonsiliasi ekonomi tetap 100% utuh. Sementara `atms.created_by_user_id` tetap `ON DELETE SET NULL` karena lokasi ATM bukan buku besar keuangan.

---

## 2. Hak Akses `sampuser` (Tanpa DDL)

| Hak Akses (`samp_cef_rp.*`) | Status `sampuser` | Penggunaan di Modul Ekonomi |
| :--- | :-: | :--- |
| `SELECT`, `INSERT`, `UPDATE`, `DELETE` | **Sudah ada** | Seluruh operasi ATM, ledger, audit, payday, dan transaksi atomik `ROLLBACK; START TRANSACTION; ...; COMMIT;`. |
| `CREATE TEMPORARY TABLES`, `LOCK TABLES` | **Sudah ada** | Hanya untuk prosedur backup `mysqldump` (dan smoke test temporer); tidak dipakai runtime ekonomi. |
| `CREATE`, `ALTER`, `DROP`, `EXECUTE`, `SUPER` | **DILARANG / TIDAK PERLU** | Migrasi `003a_economy.sql` dijalankan manual oleh pemilik sebagai `root`. Tidak memakai Stored Procedure. |

---

## 3. Transaksi Atomik, Penanganan Kegagalan Tengah Batch & Disiplin Lock

### 3.1 Handle Ekonomi Khusus (`gEconDbHandle`)
- **`gDbHandle` (utama):** tetap `MULTI_STATEMENTS = false` untuk seluruh modul lain.
- **`gEconDbHandle` (khusus ekonomi):** koneksi tambahan memakai `sampuser` dari `db.ini` dengan `MULTI_STATEMENTS = true`, `POOL_SIZE = 1`, `AUTO_RECONNECT = true`, `utf8mb4`.
- **Buffer `mysql_format`:** seluruh batch memakai buffer lega (`new query[2048]`) dan **hanya format `%d` dan `%e`** (dilarang `%s` atau `%f` untuk uang; kolom opsional memakai `NULLIF(%d, 0)`).

### 3.2 Tiga Lapis Perlindungan Kegagalan di Tengah Batch
1. **Prefiks `ROLLBACK; START TRANSACTION;` di setiap batch:** menjamin jika ada transaksi terbuka tersisa dari kegagalan sebelumnya pada koneksi `POOL_SIZE = 1`, transaksi menggantung itu langsung di-**rollback** (bukan ter-commit implisit oleh `START TRANSACTION;`).
2. **Deteksi Truncation di Setiap Callback (`cache_num_results() != EXPECTED_RESULTS`):** karena `mysql.dll R41-4` memanggil callback normal saat statement ke-2..N gagal, setiap callback ekonomi **wajib** mengecek jumlah result set tepat sama dengan `EXPECTED_RESULTS`. Jika kurang:
   - Log `[ECON][ERR] Mid-batch failure cb=... expected=%d actual=%d`.
   - Segera kirim `mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconRollbackDone", "iii", playerid, seq, actionCode);`
   - **`pEconTxBusy` tetap `true` sampai `OnEconRollbackDone` selesai!**
3. **Recovery di `OnQueryError` & Reconnect:**
   - Pada `OnQueryError(..., MySQL:handle)`: jika `handle == gEconDbHandle`, kirim `mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconErrorRollbackDone", "")` lalu di `OnEconErrorRollbackDone` lepaskan `pEconTxBusy` pemain terkait dan kirim pesan galat aman ke UI.
   - Pada reconnect / deteksi koneksi terputus (`Econ_EnsureConnected` / `Econ_InitDb`): kirim `ROLLBACK;` inisialisasi dan reset `pEconTxBusy` setelah rollback selesai.

### 3.3 Disiplin Lock `pEconTxBusy` (Tanpa Timer Pelepasan!)
- `pEconTxBusy` diset `true` tepat sebelum `mysql_tquery(gEconDbHandle, ...)` dikirim.
- `pEconTxBusy` **HANYA** dilepas (`false`) oleh:
  1. Callback sukses / gagal bersyarat (`@ok = 0`) yang tuntas,
  2. `OnEconRollbackDone` setelah `ROLLBACK;` eksplisit tuntas,
  3. `OnEconErrorRollbackDone` pasca-`OnQueryError`,
  4. Reconnect koneksi (sesudah `ROLLBACK;`), atau
  5. `Player_ResetCharacterState` / `OnPlayerDisconnect` (bersamaan dengan increment `pSessionSeq` agar callback lama tidak pernah menyentuh slot baru).
- **DILARANG keras** memakai timer (`SetTimer`/`SetTimerEx`) untuk melepas `pEconTxBusy` agar tidak pernah terjadi overlap dua transaksi saat DB sedang lambat.

### 3.4 Menghapus Timpaan Saldo dari `Player_Save()`
- Hapus `cash=%d, bank=%d` dari `UPDATE characters` pada `Player_Save(playerid)` di [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc#L284).
- `Player_Save` hanya menyimpan kolom non-finansial (`skin, health, armour, hunger, thirst, stress, knocked_down, level, playtime_sec, payday_minutes, pos_*`).
- Seluruh perubahan `cash` & `bank` (ATM, transfer, payday, `/setmoney`, `/givemoney`, serta toko/kendaraan/job pada irisan berikut) wajib melalui **API Ekonomi Atomik (§4)**.

### 3.5 Template SQL Atomik (100% `%d` & `%e`, 0 `%s`, `SELECT` Setelah `COMMIT`)

#### A. Deposit (`cash -> bank`, `EXPECTED_RESULTS = 8`)
```sql
ROLLBACK;
START TRANSACTION;
UPDATE characters
   SET cash = cash - %d,
       bank = bank + %d
 WHERE id = %d
   AND cash >= %d
   AND bank <= (%d - %d);
SET @ok = ROW_COUNT();
INSERT INTO bank_transactions (tx_type, wallet, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'deposit', 'bank', id, id, %d, 0, bank, 'ATM Setor Tunai', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_deposit', NULLIF(%d, 0), id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;
```
*(Index result set: `0=ROLLBACK, 1=START TX, 2=UPDATE, 3=SET, 4=INSERT ledger, 5=INSERT audit, 6=COMMIT, 7=SELECT` -> selalu `cache_set_result(7)`.)*

#### B. Withdraw (`bank -> cash`, `EXPECTED_RESULTS = 8`)
Identik dengan Deposit dengan pertukaran kolom `bank = bank - %d, cash = cash + %d WHERE id = %d AND bank >= %d AND cash <= (%d - %d)` dan `tx_type = 'withdraw'`, `action = 'bank_withdraw'`.

#### C. Transfer 2 Langkah dengan Token Konfirmasi (`from.bank -> to.bank`, `EXPECTED_RESULTS = 12`)
1. **Langkah 1 (`bank:transfer_lookup`):** query read-only `SELECT id, user_id, name, bank_account FROM characters WHERE bank_account = '%e' LIMIT 1`. Jika valid dan `targetCharId != senderCharId`, server menerbitkan **token konfirmasi sekali pakai** (`pTransferToken`, terikat pada `playerid + charId + targetCharId + targetAccount + amount + note`, TTL **30 detik**) dan mengirim pratinjau nama penerima ke UI.
2. **Langkah 2 (`bank:transfer_confirm`):** server memvalidasi token (aktif, cocok persis, belum kedaluwarsa <= 30.000 ms, `targetAccount` & `amount` persis sama dengan saat lookup), **segera menghanguskan token (`pTransferTokenActive = false`)**, lalu mengirim batch atomik anti-deadlock (`ORDER BY id ASC FOR UPDATE`):
```sql
ROLLBACK;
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
INSERT INTO bank_transactions (tx_type, wallet, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_out', 'bank', %d, %d, %d, %d, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO bank_transactions (tx_type, wallet, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_in', 'bank', %d, %d, %d, 0, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_transfer', NULLIF(%d, 0), %d, NULLIF(%d, 0), NULLIF(%d, 0), '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;
SELECT @ok AS ok,
       (SELECT bank FROM characters WHERE id = %d) AS sender_bank,
       (SELECT bank FROM characters WHERE id = %d) AS target_bank;
```
*(Index result set: `0..10` statement transaksi & `COMMIT`, `11=SELECT` -> selalu `cache_set_result(11)`. Perhatikan `NULLIF(%d, 0)` menggantikan `%s` sepenuhnya!)*

#### D. Klaim Payday (`payday_accrued -> bank`, `EXPECTED_RESULTS = 9`)
```sql
ROLLBACK;
START TRANSACTION;
SELECT payday_accrued, bank INTO @acc, @cur_bank FROM characters WHERE id = %d FOR UPDATE;
SET @claim = IF(@acc > 0 AND @cur_bank <= (%d - @acc), @acc, 0);
UPDATE characters
   SET bank = bank + @claim,
       payday_accrued = payday_accrued - @claim
 WHERE id = %d AND @claim > 0;
SET @ok = ROW_COUNT();
INSERT INTO bank_transactions (tx_type, wallet, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note)
SELECT 'payday', 'bank', NULL, id, @claim, 0, bank, 'Pemerintah Kota', 'Klaim Payday'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'payday_claim', NULLIF(%d, 0), id, NULL, NULL, CONCAT('Klaim payday sebesar $', @claim)
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;
SELECT @ok AS ok, @claim AS claimed, cash, bank, payday_accrued FROM characters WHERE id = %d;
```

---

## 4. API Uang Umum Atomik (`server/src/economy/economy_api.inc`)

Modul ekonomi menyediakan API tunggal yang **wajib dipakai oleh seluruh fitur saat ini dan irisan berikutnya** sebagai satu-satunya jalur legal mutasi `cash` dan `bank`:

| Fungsi API | Parameter | Perilaku Atomik | Pemakaian |
| :--- | :--- | :--- | :--- |
| **`Econ_Charge`** | `(playerid, E_ECON_WALLET:wallet, amount, const txType[], const counterparty[], const reason[], const onDoneCb[] = "", extraArg = 0)` | Validasi `amount` (`1..ECON_MAX_TX_AMOUNT`), cek `pEconTxBusy`, jalankan `ROLLBACK; START TRANSACTION; UPDATE ... WHERE id=%d AND <wallet> >= %d; INSERT ledger + audit_logs; COMMIT; SELECT ...;`, sinkronkan memori + HUD, lalu panggil `CallLocalFunction(onDoneCb, "iii", playerid, ok, extraArg)`. | Pembelian toko/warung (Irisan 2), pembelian kendaraan/bensin (Irisan 3), beli properti (Irisan 4), bayar invoice/denda (Irisan 6). |
| **`Econ_Credit`** | `(playerid, E_ECON_WALLET:wallet, amount, const txType[], const counterparty[], const reason[], const onDoneCb[] = "", extraArg = 0)` | Validasi `amount`, cek `pEconTxBusy`, jalankan transaksi atomik dengan penjaga anti-overflow `<wallet> <= (ECON_MAX_BALANCE - amount)`, tulis `bank_transactions` + `audit_logs`, sinkronkan memori + HUD, lalu panggil `onDoneCb`. | Gaji pekerjaan/job (Irisan 5), penjualan hasil panen/tambang, klaim voucher/kompensasi. |
| **`Econ_AdminSetCash`** | `(adminid, targetid, newCash, const reason[])` | Validasi `0 <= newCash <= ECON_MAX_BALANCE`, perbarui `characters.cash` atomik, catat `bank_transactions('admin_adjust')` + `audit_logs('admin', 'setmoney')`, sinkronkan target & HUD. | Memperbarui `CMD:setmoney` di `admin_cmds.inc`. |
| **`Econ_AdminGiveCash`** | `(adminid, targetid, delta, const reason[])` | Validasi `delta != 0` dan `abs(delta) <= ECON_MAX_TX_AMOUNT`, hitung clamping aman `GREATEST(0, LEAST(MAX_BALANCE, cash + delta))` di SQL dalam `START TRANSACTION`, catat ledger + `audit_logs('admin', 'givemoney')`. | Memperbarui `CMD:givemoney` di `admin_cmds.inc`. |

**Aturan Integrasi untuk Irisan Berikutnya (Toko, Kendaraan, Job):**
- Barang/kendaraan **hanya diberikan di dalam callback `onDoneCb`** ketika `ok == 1` (jangan pernah memberi barang sebelum commit DB sukses!).
- Dilarang langsung menulis `gPlayer[playerid][pCash] += ...` atau `UPDATE characters SET cash/bank` di luar `server/src/economy/`.

---

## 5. Validasi Server, Rate Limit & Anti-Regresi Bug Lama

- **Konstanta:** `ECON_MIN_TX_AMOUNT = 1`, `ECON_MAX_TX_AMOUNT = 50000000`, `ECON_MAX_BALANCE = 1000000000`, `ECON_MAX_PAYDAY_ACCRUED = 5000000`, `ECON_ATM_RANGE = 2.5` m, `ECON_TX_COOLDOWN_MS = 1500` ms, `ECON_TRANSFER_TOKEN_TTL_MS = 30000` ms (30 detik), `ECON_ACCOUNT_LEN = 8` digit, `ECON_MAX_NOTE_LEN = 64` karakter.
- **Gerbang Early-Return Wajib:** setiap validasi gagal langsung memanggil helper respons galat diikuti **`return 1;`** (memastikan bug `systems_bank.inc` lama — validasi tanpa `return` — tidak mungkin terjadi).
- **Parser Nominal Ketat (`Econ_ParsePositiveInt`):** hanya menerima digit ASCII `'0'..'9'` sepanjang `1..9` karakter (menolak negatif, desimal, spasi, teks, dan angka >= 1 miliar yang berisiko overflow 32-bit `strval`).
- **Session Sequence (`pSessionSeq`):** bertambah setiap connect, disconnect, dan `/gantikarakter`; setiap callback mengabaikan hasil bila `pSessionSeq` berubah.

---

## 6. Daftar Event Bridge CEF (`BROWSER_ID_BANK = 1006` & Toast HUD)

### 6.1 Event CEF -> Pawn

| Nama Event | Argumen `CEF_RegisterEvent` | Validasi Server Wajib |
| :--- | :--- | :--- |
| `bank:ui_ready` | *(tanpa argumen)* | Cek `browserid == BROWSER_ID_BANK && pBankOpen && pLoggedIn`; kirim `bank:state` + `bank:history_data`. |
| `bank:deposit` | `Argument_String` (`amountStr`) | Gerbang lengkap (ATM <= 2.5m, busy/cooldown, parse digit positif, `amount <= pCash`, anti-overflow `pBank`) + `return 1;` pada setiap gagal. |
| `bank:withdraw` | `Argument_String` (`amountStr`) | Gerbang lengkap (ATM <= 2.5m, busy/cooldown, parse digit positif, `amount <= pBank`, anti-overflow `pCash`) + `return 1;` pada setiap gagal. |
| `bank:transfer_lookup` | `Argument_String` (`targetAccount`), `Argument_String` (`amountStr`), `Argument_String` (`note`) | Langkah 1 transfer: validasi rekening 8 digit != diri sendiri, nominal valid <= `pBank`, sanitasi catatan, lookup DB -> terbitkan token konfirmasi 30 dtk + emit `bank:transfer_preview`. |
| `bank:transfer_confirm` | `Argument_String` (`token`), `Argument_String` (`targetAccount`), `Argument_String` (`amountStr`) | Langkah 2 transfer: validasi token aktif, cocok persis, umur <= 30 dtk, rekening & nominal identik dengan lookup -> **hanguskan token langsung** -> jalankan batch transfer atomik `ORDER BY id ASC FOR UPDATE`. |
| `bank:transfer_cancel` | *(tanpa argumen)* | Batalkan & hanguskan `pTransferTokenActive = false` jika pemain menekan Batal pada modal konfirmasi. |
| `bank:claim_payday` | *(tanpa argumen)* | Gerbang lengkap + `pPaydayAccrued > 0` + anti-overflow `pBank` + klaim atomik `FOR UPDATE`. |
| `bank:history` | *(tanpa argumen)* | Cek `pBankOpen && pLoggedIn` + cooldown 1000 ms; ambil 20 mutasi terbaru (`WHERE from_char_id=%d OR to_char_id=%d ORDER BY id DESC LIMIT 20`). |
| `bank:close` | *(tanpa argumen)* | Hanguskan token transfer aktif, lepas fokus kursor, tutup `BROWSER_ID_BANK`. |

### 6.2 Event Pawn -> CEF

| Target Browser | Nama Event | Payload | Tujuan |
| :--- | :--- | :--- | :--- |
| `BROWSER_ID_BANK` | `bank:state` | `(charName, accountNo, cash, bank, paydayAccrued, paydayMinutes, paydayInterval, maxTx)` | Sinkronisasi saldo & progres payday. |
| `BROWSER_ID_BANK` | `bank:transfer_preview` | `(ok: bool, token: str, targetAccount: str, targetName: str, amount: int, fee: int, note: str, ttlSec: int, message: str)` | Menampilkan panel konfirmasi penerima transfer beserta hitung mundur 30 detik. |
| `BROWSER_ID_BANK` | `bank:history_data` | `(rowsEncoded: str)` — `id~type~wallet~amount~balanceAfter~counterparty~note~createdAt` dipisah `\|` (XSS-safe via `textContent`) | Daftar 20 mutasi terakhir. |
| `BROWSER_ID_BANK` | `bank:result` | `(ok: bool, action: str, message: str)` | Melepas status loading UI & menampilkan umpan balik. |
| `BROWSER_ID_HUD` | `hud:toast` | `(tone: str, title: str, message: str, durationMs: int)` | Toast notifikasi pojok kanan-atas HUD (**0 `backdrop-filter`**). |

---

## 7. Wireframe Halaman Bank CEF (Tema 3D Glass Opsi A — Transparan Penuh)

- `html, body { background: transparent !important; }` (0 latar gambar/vinyet penuh).
- **1 lapisan `backdrop-filter`** hanya pada `.glass-card--strong` utama (`width: min(860px, 92vw)`). Seluruh sub-kartu, `.ki-well`, tombol, input, konfirmasi transfer, baris riwayat, dan toast HUD = **0 `backdrop-filter`**.

```text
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
  |  (Tab Transfer — Langkah 1: Input & Cek Penerima)                            |
  |  Rekening Tujuan (8 digit)          Nominal Transfer ($)                     |
  |  [ 10000002                    ]    [ 10000                         ]        |
  |                                     [+$500] [+$1.000] [+$5.000] [+$25.000]   |
  |  Catatan (opsional, maks 64 huruf)                                           |
  |  [ Pembayaran sewa bengkel                                          ]        |
  |                                                  [ Cek Penerima -> ]         |
  |                                                                              |
  |  (Langkah 2: Kartu Konfirmasi Muncul di Dalam Panel — Tanpa Modal Kedua)     |
  |  +------------------------------------------------------------------------+  |
  |  | KONFIRMASI TRANSFER (Berlaku 28 detik)                                 |  |
  |  | Penerima : Siti Rahma (Rek. 10000002)     Nominal : $10.000 (Fee $0)   |  |
  |  | Catatan  : Pembayaran sewa bengkel                                     |  |
  |  |                             [ Batal ]   [ Konfirmasi Kirim $10.000 ]   |  |
  |  +------------------------------------------------------------------------+  |
  +==============================================================================+
```

---

## 8. Matriks Kasus Uji (Termasuk Anti-Bug Lama, Token Transfer & Mid-Batch Fail)

| ID | Jalur / Skenario | Input / Kondisi | Hasil Diharapkan (Server + DB + UI) |
| :-: | :--- | :--- | :--- |
| **T-01** | **Deposit Valid** | Tunai `$5.000`, Bank `$25.000`, setor `"2000"` | Tunai `$3.000`, Bank `$27.000`; +1 `bank_transactions(deposit)` & +1 `audit_logs(bank_deposit)`. |
| **T-02** | **Deposit Invalid (Anti-Bug `systems_bank.inc`)** | `"0"`, `"-500"`, `"abc"`, `"99999999999"`, atau `> pCash` | Ditolak dengan early `return 1;`; saldo & DB **tidak berubah**; 0 baris ledger/audit. |
| **T-03** | **Withdraw Valid** | Bank `$27.000`, tarik `"7000"` | Bank `$20.000`, Tunai `$10.000`; +1 `bank_transactions(withdraw)` & +1 `audit_logs(bank_withdraw)`. |
| **T-04** | **Withdraw Invalid (Anti-Bug `systems_bank.inc`)** | `"0"`, `"-1000"`, `"10.5"`, atau `> pBank` | Ditolak dengan early `return 1;`; saldo & DB **tidak berubah**. |
| **T-05** | **Transfer 2 Langkah Valid (Online & Offline)** | Lookup `10000002` `$5.000` -> tampil nama penerima -> klik Konfirmasi | Bank A `-5000`, Bank B `+5000`; +2 baris ledger (`transfer_out`/`transfer_in`) +1 `audit_logs`. Target online langsung dapat toast & saldo HUD baru. |
| **T-06** | **Transfer Lookup Invalid (Anti-Bug `systems_bank.inc`)** | Rekening tak ada, bukan 8 digit, rekening sendiri, nominal `<= 0` atau `> pBank` | Ditolak pada Langkah 1 (`return 1;`), tidak ada token diterbitkan, 0 mutasi DB. |
| **T-07** | **Spam Klik & Double Spend** | Klik tombol Setor/Tarik/Konfirmasi/Payday 5x cepat | Permintaan ke-1 diproses; ke-2..5 ditolak `pEconTxBusy`/rate-limit `1500 ms`; tepat **1** transaksi terjadi. |
| **T-08** | **Transfer Bersamaan 2 Pemain (Anti-Deadlock)** | A -> B `$5.000` & B -> A `$5.000` bersamaan | `ORDER BY id ASC FOR UPDATE` menyerialisasi tanpa deadlock; saldo akhir konsisten dengan ledger. |
| **T-09** | **Disconnect di Tengah Transaksi** | Pengirim keluar saat query berjalan / target keluar pasca-terima | Transaksi selesai atomik; `Player_Save` tidak menimpa `cash`/`bank`; saldo reconnect identik dengan DB. |
| **T-10** | **Payday Akumulasi & Klaim** | `/paydaynow` -> klaim 2x di ATM | Klaim ke-1 memindahkan `payday_accrued` -> `bank` & reset ke `0`; klaim ke-2 ditolak. |
| **T-11** | **Bypass Event CEF & Jarak ATM** | Menjauh `> 2.5m` atau kirim event saat `pBankOpen == false` / knockdown | Ditolak server + tutup browser; 0 perubahan saldo. |
| **T-12** | **SQL Injection pada Catatan / Rekening** | `note = "'; DROP TABLE characters; --"`, `targetAccount = "1' OR 1=1"` | Rekening ditolak parser digit; catatan di-escape `%e` (dan `sampuser` tanpa DDL). |
| **T-13** | **Keamanan Token Konfirmasi Transfer** | (a) Tunggu `> 30` dtk lalu konfirmasi; (b) kirim ulang token yang sudah dipakai; (c) ubah nominal/rekening setelah lookup | Seluruh kasus (a), (b), (c) ditolak server (`return 1;`), token dihanguskan, 0 mutasi saldo & 0 baris ledger. |
| **T-14** | **Kegagalan di Tengah Batch (`ROLLBACK` & Pemulihan)** | Sengaja menggagalkan 1 statement setelah `UPDATE` di dalam batch (teruji di smoke test `tmp_econ_smoke` + skenario verifikasi runtime) | `cache_num_results() != EXPECTED_RESULTS` terdeteksi -> `ROLLBACK;` eksplisit + prefiks `ROLLBACK;` pada batch berikut membuktikan **0 perubahan saldo tanpa baris ledger**, `pEconTxBusy` dilepas baru setelah rollback selesai, dan transaksi berikutnya berjalan normal. |
