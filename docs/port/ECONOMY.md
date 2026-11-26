# Desain Irisan 1 (M2a) — Sistem Ekonomi: ATM, Bank, Transfer & Payday (Revisi 2)

- **Branch:** `port-economy` (bercabang dari `main` `01bf17a`, setelah merge `theme-verified` + `port-audit`)
- **Status:** **TAHAP A (Revisi Final Pra-Migrasi — Seluruh 8 Template SQL + `owner_char_id` Terverifikasi Runtime)**
- **Referensi Arsitektur:** [HOPE-AUDIT.md](file:///d:/SERVER_SAMP_CEF/docs/HOPE-AUDIT.md), [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql), [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql), [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql), [a_mysql.inc](file:///d:/SERVER_SAMP_CEF/server/include/a_mysql.inc), [omp_core.inc](file:///d:/SERVER_SAMP_CEF/server/include/omp_core.inc), [database.inc](file:///d:/SERVER_SAMP_CEF/server/src/core/database.inc), [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc), [cef_bridge.inc](file:///d:/SERVER_SAMP_CEF/server/src/cef/cef_bridge.inc)
- **Prinsip Wajib:**
  - Database bersih (tidak mengimpor data `hope3.0.sql`).
  - Semua nilai uang bertipe **integer bulat** (`INT` / `INT UNSIGNED`, tanpa `FLOAT`/`DOUBLE`/`DECIMAL`).
  - **Server-authoritative:** seluruh input dari CEF dianggap tidak dipercaya dan wajib divalidasi ulang di sisi Pawn & MariaDB.
  - **100% query asinkron** (`mysql_tquery` + `mysql_format` **hanya `%d` dan `%e`** — **0 `%s`** pada SQL ekonomi, **0 `mysql_query` sinkron**).
  - Menjamin bug kritis server lama (`systems_bank.inc` validasi tanpa `return 1;`) tidak mungkin terulang.

---

## 0. Hasil Verifikasi Empiris Smoke Test MySQL R41-4 (`MULTI_STATEMENTS`)

Sebelum membangun modul ekonomi, dilakukan dua tahap uji runtime terisolasi langsung menggunakan **`omp-server.exe v1.6.7.3218` + `mysql.dll R41-4` + `MariaDB 10.4.32`** (`sampuser` pada tabel sementara `CREATE TEMPORARY TABLE ... ENGINE=InnoDB`, tanpa menyentuh tabel permanen).

### 0.1 Verifikasi Nama Fungsi di [a_mysql.inc](file:///d:/SERVER_SAMP_CEF/server/include/a_mysql.inc) (R41-4)
- Opsi koneksi (`enum E_MYSQL_OPTION`, L55–67): `AUTO_RECONNECT`, `MULTI_STATEMENTS`, `POOL_SIZE`, `SERVER_PORT` diset via `mysql_set_option(opt, ...)`.
- Multi-result cache:
  - `cache_get_result_count(&destination)` (`a_mysql.inc:174`) dan wrapper `cache_num_results()` (`a_mysql.inc:191`).
  - `cache_set_result(result_index)` (`a_mysql.inc:177`, 0-indexed).
  - `cache_num_rows()` (`L179`), `cache_num_fields()` (`L185`), `cache_affected_rows()` (`L254`), `cache_get_value_name_int(...)` (`L236`).
- Error callback: `public OnQueryError(errorid, const error[], const callback[], const query[], MySQL:handle)` (`a_mysql.inc:263`).

### 0.2 Perilaku Nyata yang Terbukti di Runtime (2 Temuan Penting)
1. **Setiap statement dalam batch — TERMASUK `ROLLBACK`, `START TRANSACTION`, `SELECT ... INTO`, `UPDATE`, `SET`, `INSERT`, dan `COMMIT` — menghasilkan 1 entri result set di R41-4!**
   - **Penyesuaian Desain Wajib:** Pindahkan `SELECT` final **SETELAH `COMMIT;`** (`ROLLBACK; START TRANSACTION; ...; COMMIT; SELECT ...;`) agar indeks result terakhir (`ECON_RS_* - 1`) selalu membaca nilai otoritatif pasca-commit.
2. **Kegagalan SQL di tengah batch TIDAK memanggil `OnQueryError`, melainkan memanggil callback normal dengan `cache_num_results() < expectedRs` sambil membiarkan transaksi tetap TERBUKA!**
   - **Uji Pemulihan Terbukti Lulus (4/4):**
     - **Test 1 (Batch sukses):** `nRes == expectedRs`, mutasi & ledger cocok.
     - **Test 2 (Gagal di tengah batch + `ROLLBACK;` eksplisit dari callback):** callback mendeteksi `nRes < expectedRs`, mengirim `ROLLBACK;`, verifikasi membuktikan pengurangan batal sempurna (0 perubahan saldo tanpa baris ledger).
     - **Test 3 (Defense-in-depth — transaksi menggantung diikuti batch berikutnya berawalan `ROLLBACK; START TRANSACTION;`):** `ROLLBACK;` pembuka membatalkan transaksi menggantung (tidak ter-commit implisit oleh `START TRANSACTION;`).
     - **Test 4 (Gagal bersyarat `@ok = 0` saat saldo kurang):** `nRes == expectedRs`, `ok = 0`, 0 mutasi & 0 ledger.

### 0.3 Konstanta Jumlah Result Set & Hasil Uji Runtime per Template (8/8 + T-15 Lulus)

Setiap template SQL memiliki konstanta jumlah result set (`ECON_RS_*`) di `server/src/economy/economy_defs.inc`. Seluruh 8 jalur template sudah diuji langsung pada runtime `omp-server + mysql.dll R41-4 + MariaDB 10.4.32` memakai tabel sementara (`t_chars`, `t_btx`, `t_audit`):

| # | Template SQL | Konstanta | Jumlah RS | Indeks `SELECT` Akhir | Hasil Uji Runtime (`MariaDB 10.4.32`) |
| :-: | :--- | :--- | :-: | :-: | :--- |
| 1 | Deposit (`cash -> bank`) | `ECON_RS_DEPOSIT` | **`8`** | `7` | **PASS** (`ok=1, cash=3000, bank=27000`) |
| 2 | Withdraw (`bank -> cash`) | `ECON_RS_WITHDRAW` | **`8`** | `7` | **PASS** (`ok=1, cash=10000, bank=20000`) |
| 3 | Transfer 2-Langkah (`A.bank -> B.bank`) | `ECON_RS_TRANSFER` | **`12`** | `11` | **PASS** (`ok=1, sender_bank=15000, target_bank=15000`) |
| 4 | Payday Accrue (akumulasi menit -> `payday_accrued`) | `ECON_RS_PAYDAY_ACCRUE` | **`7`** | `6` | **PASS** (`ok=1, min=0, acc=1515`) |
| 5 | Payday Claim (`payday_accrued -> bank`) | `ECON_RS_PAYDAY_CLAIM` | **`10`** | `9` | **PASS** (`ok=1, claimed=1515, bank=16515, acc=0`) *(dikoreksi dari 9 -> 10)* |
| 6 | `Econ_Charge` (`cash`/`bank` debit) | `ECON_RS_API_MUTATE` | **`8`** | `7` | **PASS** (`ok=1, cash=9500, bank=16515`) |
| 7 | `Econ_Credit` (`cash`/`bank` kredit) | `ECON_RS_API_MUTATE` | **`8`** | `7` | **PASS** (`ok=1, cash=9500, bank=17715`) |
| 8a | `Econ_AdminSetCash` (`admin_adjust`) | `ECON_RS_ADMIN_ADJUST` | **`11`** | `10` | **PASS** (`ok=1, old=9500, delta=2500, cash=12000`) |
| 8b | `Econ_AdminGiveCash` (`admin_adjust`) | `ECON_RS_ADMIN_ADJUST` | **`11`** | `10` | **PASS** (`ok=1, old=12000, delta=2000, cash=10000`) |
| T-15 | Isolasi Riwayat `owner_char_id` | `WHERE owner_char_id = %d` | `2` (uji) | — | **PASS** (`char1=1 baris bal=15000`, `char2=1 baris bal=15000`, `failures=0`) |

> **Catatan Temuan Uji Runtime (8b):** Pada MariaDB 10.4.32, membaca variabel `@new_cash` di dalam pernyataan `SET` yang sama tempat `@new_cash` di-assign (`SET @new_cash = ..., @delta = ABS(@new_cash - @old_cash)`) dapat membaca nilai `@new_cash` lama dari sesi sebelumnya. Karena itu `SET @new_cash = ...;` dan `SET @delta = ABS(@new_cash - @old_cash);` **wajib dipisah menjadi 2 statement** (`ECON_RS_ADMIN_ADJUST = 11`, indeks `SELECT` = `10`).

---

## 1. Skema Database Migrasi `003a` ([003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql))

> **Catatan Eksekusi & Idempotensi:** [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql) dirancang **idempotent** untuk MariaDB 10.4.32 (`ADD COLUMN IF NOT EXISTS`, backfill `bank_account` **sebelum** `ADD UNIQUE INDEX IF NOT EXISTS`, `CREATE TABLE IF NOT EXISTS`, seed ATM dengan `id` eksplisit + `ON DUPLICATE KEY UPDATE`). Migrasi **hanya dijalankan manual oleh pemilik sebagai `root`** setelah backup `mysqldump`, bukan oleh agent dan bukan oleh `sampuser`.

### 1.0 Verifikasi Kesesuaian Tipe FK & Kolom terhadap Skema Eksisting

Hasil pembacaan langsung terhadap [001_init.sql](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql) dan [002_m1_core_rp.sql](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql):

| Sumber Skema | Definisi Nyata di Proyek | Penyesuaian di `003a_economy.sql` & Template SQL | Status |
| :--- | :--- | :--- | :-: |
| `users.id` ([001_init.sql:8](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L8)) | `INT UNSIGNED NOT NULL AUTO_INCREMENT` | `atms.created_by_user_id INT UNSIGNED NULL DEFAULT NULL` (`FK ON DELETE SET NULL`) | Cocok |
| `characters.id` ([001_init.sql:18](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L18)) | `INT UNSIGNED NOT NULL AUTO_INCREMENT` | `bank_transactions.owner_char_id INT UNSIGNED NOT NULL`, `from_char_id INT UNSIGNED NULL`, `to_char_id INT UNSIGNED NULL` (semua `FK ON DELETE RESTRICT`) | Cocok |
| `characters.cash`, `characters.bank` ([001_init.sql:22-23](file:///d:/SERVER_SAMP_CEF/server/sql/001_init.sql#L22-L23)) | `INT NOT NULL` (`DEFAULT 5000` / `25000`) | `bank_transactions.balance_after INT NOT NULL` | Cocok |
| `characters.playtime_sec` ([002_m1_core_rp.sql:25](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L25)) | `INT UNSIGNED NOT NULL DEFAULT 0` | `ADD COLUMN IF NOT EXISTS payday_minutes ... AFTER playtime_sec` | Cocok |
| `characters.bank_account` ([002_m1_core_rp.sql:26](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L26)) | `VARCHAR(16) NULL DEFAULT NULL` | Backfill 8 digit `LPAD(10000000 + id, 8, '0')` + `UNIQUE INDEX uq_characters_bank_account` | Cocok |
| `audit_logs` ([002_m1_core_rp.sql:66-80](file:///d:/SERVER_SAMP_CEF/server/sql/002_m1_core_rp.sql#L66-L80)) | `category VARCHAR(24)`, `action VARCHAR(48)`, `actor_user_id INT UNSIGNED NULL`, `actor_char_id INT UNSIGNED NULL`, `target_user_id INT UNSIGNED NULL`, `target_char_id INT UNSIGNED NULL`, `summary VARCHAR(255)` | Seluruh `INSERT INTO audit_logs` memakai 7 nama kolom persis tersebut dengan `NULLIF(%d, 0)` untuk ID opsional (0 `%s`). | Cocok |

### 1.1 Perubahan pada Tabel `characters` (`InnoDB`, `utf8mb4_unicode_ci`)

| Urutan | Operasi Idempotent | Tipe & Batasan | Keterangan |
| :-: | :--- | :--- | :--- |
| 1 | `ADD COLUMN IF NOT EXISTS payday_minutes` | `SMALLINT UNSIGNED NOT NULL DEFAULT 0` | Akumulasi menit aktif (0..59) menuju siklus payday berikutnya. |
| 2 | `ADD COLUMN IF NOT EXISTS payday_accrued` | `INT UNSIGNED NOT NULL DEFAULT 0` | Saldo payday siap klaim (integer bulat, maks `5.000.000`). |
| 3 | `UPDATE characters SET bank_account = LPAD(10000000 + id, 8, '0') WHERE bank_account IS NULL OR bank_account = ''` | Backfill deterministik | Dijalankan **SEBELUM** indeks `UNIQUE` agar karakter M1 lama otomatis memiliki rekening 8 digit unik. |
| 4 | `ADD UNIQUE INDEX IF NOT EXISTS uq_characters_bank_account (bank_account)` | `UNIQUE (bank_account)` | Menjamin tidak ada nomor rekening ganda. |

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
- **Seed Awal (5 ATM) & Penjelasan Idempotensi:**
  - Seed memakai **`id` eksplisit `1..5`** (`ATM Unity Station`, `ATM Pershing Square`, `ATM Idlewood`, `ATM Market Plaza`, `ATM Santa Maria Beach`) disertai klausa `ON DUPLICATE KEY UPDATE`.
  - **Mengapa menjalankan `003a_economy.sql` dua kali tidak menggandakan data:** `id` merupakan `PRIMARY KEY`. Saat dijalankan pertama kali, baris `id = 1..5` disisipkan. Saat dijalankan kedua kali (atau berulang), MariaDB mendeteksi benturan kunci pada `PRIMARY KEY (id)` untuk nilai `1..5` (bukan mengalokasikan `AUTO_INCREMENT` baru `6..10`), sehingga memicu cabang `ON DUPLICATE KEY UPDATE` yang memperbarui kolom 5 baris tersebut secara *in-place*. Jumlah baris seed tetap tepat 5, dan ATM dinamis buatan admin (`/addatm`, `id >= 6`) tidak tersentuh.

### 1.3 Tabel Baru: `bank_transactions` (`InnoDB`, `utf8mb4_unicode_ci`)

Setiap baris di `bank_transactions` dimiliki oleh **tepat satu karakter** (`owner_char_id`), sehingga riwayat transaksi setiap karakter selalu bersih (1 baris per kejadian miliknya) dan `balance_after` selalu unambiguous merujuk pada saldo dompet milik `owner_char_id`. Kolom `from_char_id` dan `to_char_id` dipertahankan sebagai info pihak pengirim/penerima (lawan transaksi) untuk audit dan pelacakan aliran dana.

| Kolom | Tipe | Null | Default | Keterangan |
| :--- | :--- | :-: | :--- | :--- |
| `id` | `BIGINT UNSIGNED` | NO | `AUTO_INCREMENT` | Primary Key |
| `tx_type` | `VARCHAR(24)` | NO | — | Kode mutasi tervalidasi server (`deposit`, `withdraw`, `transfer_out`, `transfer_in`, `payday`, `admin_adjust`, serta kode dari `Econ_Charge`/`Econ_Credit` seperti `shop_buy`, `vehicle_buy`, `job_pay`, dll.) |
| `wallet` | `ENUM('cash','bank')` | NO | `'bank'` | Dompet milik `owner_char_id` yang terdampak |
| `owner_char_id` | `INT UNSIGNED` | NO | — | **Pemilik baris ledger** (FK `characters(id)` **`ON DELETE RESTRICT`**) |
| `from_char_id` | `INT UNSIGNED` | YES | `NULL` | Info karakter sumber dana (FK `characters(id)` **`ON DELETE RESTRICT`**) |
| `to_char_id` | `INT UNSIGNED` | YES | `NULL` | Info karakter penerima dana (FK `characters(id)` **`ON DELETE RESTRICT`**) |
| `amount` | `INT UNSIGNED` | NO | — | Nominal pokok transaksi (integer > 0) |
| `fee` | `INT UNSIGNED` | NO | `0` | Biaya transaksi (integer >= 0) |
| `balance_after` | `INT` | NO | — | **Saldo dompet (`wallet`) milik `owner_char_id` tepat pasca-commit** |
| `counterparty_name` | `VARCHAR(32)` | NO | `''` | Label sumber/lawan transaksi untuk tampilan riwayat |
| `note` | `VARCHAR(128)` | NO | `''` | Keterangan singkat yang sudah disanitasi |
| `created_at` | `TIMESTAMP` | NO | `CURRENT_TIMESTAMP` | Waktu commit |

- **Indeks & FK:**
  - `PRIMARY KEY (id)`
  - **`KEY idx_btx_owner_id (owner_char_id, id)`** — indeks utama query riwayat per karakter (`WHERE owner_char_id = %d ORDER BY id DESC LIMIT 20`, bebas `OR` & bebas `filesort`)
  - `KEY idx_btx_from_time (from_char_id, created_at)`
  - `KEY idx_btx_to_time (to_char_id, created_at)`
  - `KEY idx_btx_type_time (tx_type, created_at)`
  - `CONSTRAINT fk_btx_owner_char FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE RESTRICT`
  - `CONSTRAINT fk_btx_from_char FOREIGN KEY (from_char_id) REFERENCES characters (id) ON DELETE RESTRICT`
  - `CONSTRAINT fk_btx_to_char FOREIGN KEY (to_char_id) REFERENCES characters (id) ON DELETE RESTRICT`
- **Pemetaan Kepemilikan Baris Ledger (`owner_char_id` & `balance_after`):**

| `tx_type` / Sumber | Jumlah Baris | `owner_char_id` | `from_char_id` | `to_char_id` | `wallet` | `balance_after` |
| :--- | :-: | :--- | :--- | :--- | :-: | :--- |
| `deposit` | 1 | `actorCharId` | `actorCharId` | `actorCharId` | `'bank'` | `characters.bank` (milik `owner_char_id`) |
| `withdraw` | 1 | `actorCharId` | `actorCharId` | `actorCharId` | `'bank'` | `characters.bank` (milik `owner_char_id`) |
| `payday` | 1 | `actorCharId` | `NULL` | `actorCharId` | `'bank'` | `characters.bank` (milik `owner_char_id`) |
| `transfer_out` | 1 (sisi pengirim) | `senderCharId` | `senderCharId` | `targetCharId` | `'bank'` | `characters.bank` milik `senderCharId` |
| `transfer_in` | 1 (sisi penerima) | `targetCharId` | `senderCharId` | `targetCharId` | `'bank'` | `characters.bank` milik `targetCharId` |
| `admin_adjust` | 1 | `targetCharId` | `targetCharId` (jika turun) / `NULL` | `targetCharId` (jika naik) / `NULL` | `'cash'` | `characters.cash` milik `targetCharId` |
| `Econ_Charge` | 1 | `charId` | `charId` | `NULL` | `'cash'`/`'bank'` | `cash`/`bank` milik `charId` |
| `Econ_Credit` | 1 | `charId` | `NULL` | `charId` | `'cash'`/`'bank'` | `cash`/`bank` milik `charId` |

- **Keputusan `ON DELETE RESTRICT` pada Ledger `bank_transactions`:**
  - Dipilih **`ON DELETE RESTRICT`** pada `owner_char_id`, `from_char_id`, dan `to_char_id` agar buku besar keuangan tidak pernah kehilangan identitas pemilik transaksi dan mencegah eksploitasi *"transfer lalu hapus karakter"*. Penghapusan karakter di masa depan wajib memakai **soft-delete** (`deleted_at`/`active = 0`).

### 1.4 Query Verifikasi di Akhir [003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql)
Bagian akhir file menyertakan 4 query verifikasi read-only yang langsung mencetak struktur final setelah migrasi dijalankan:
- `SHOW CREATE TABLE atms;`
- `SHOW CREATE TABLE bank_transactions;`
- `SHOW INDEX FROM characters WHERE Key_name = 'uq_characters_bank_account';`
- `SELECT COUNT(*) AS atm_count FROM atms;`

---

## 2. Hak Akses `sampuser` (Tanpa DDL)

| Hak Akses (`samp_cef_rp.*`) | Status `sampuser` | Penggunaan di Modul Ekonomi |
| :--- | :-: | :--- |
| `SELECT`, `INSERT`, `UPDATE`, `DELETE` | **Sudah ada** | Seluruh operasi ATM, ledger, audit, payday, dan transaksi atomik `ROLLBACK; START TRANSACTION; ...; COMMIT;`. |
| `CREATE TEMPORARY TABLES`, `LOCK TABLES` | **Sudah ada** | Hanya untuk backup `mysqldump` dan uji smoke tabel sementara; tidak dipakai runtime ekonomi. |
| `CREATE`, `ALTER`, `DROP`, `EXECUTE`, `SUPER` | **DILARANG / TIDAK PERLU** | Migrasi `003a_economy.sql` dijalankan manual oleh pemilik sebagai `root`. Tidak memakai Stored Procedure. |

---

## 3. Transaksi Atomik, Penanganan Kegagalan Tengah Batch & Disiplin Lock

### 3.1 Handle Ekonomi Khusus (`gEconDbHandle`)
- **`gDbHandle` (utama):** tetap `MULTI_STATEMENTS = false` untuk seluruh modul lain.
- **`gEconDbHandle` (khusus ekonomi):** koneksi tambahan memakai `sampuser` dari `db.ini` dengan `MULTI_STATEMENTS = true`, `POOL_SIZE = 1`, `AUTO_RECONNECT = true`, `utf8mb4`.
- **Buffer `mysql_format`:** seluruh batch memakai buffer lega (`new query[2048]`) dan **hanya format `%d` dan `%e`** (**0 `%s`**, **0 `%f`** untuk uang; kolom opsional memakai `NULLIF(%d, 0)`).

### 3.2 Tiga Lapis Perlindungan Kegagalan di Tengah Batch & Assert Result Set
1. **Prefiks `ROLLBACK; START TRANSACTION;` di setiap batch:** menjamin jika ada transaksi terbuka tersisa dari kegagalan sebelumnya pada koneksi `POOL_SIZE = 1`, transaksi menggantung itu langsung di-**rollback** (tidak ter-commit implisit oleh `START TRANSACTION;`).
2. **Helper Assert Wajib di Setiap Callback (`Econ_AssertResultSet`):**
   ```pawn
   static stock bool:Econ_AssertResultSet(const cbName[], expectedRs)
   {
       new actual = cache_num_results();
       if (actual != expectedRs)
       {
           printf("[ECON][ASSERT][ERR] cb=%s expected_rs=%d actual_rs=%d -> issuing ROLLBACK",
               cbName, expectedRs, actual);
           return false;
       }
       cache_set_result(expectedRs - 1);
       if (cache_num_rows() <= 0)
       {
           printf("[ECON][ASSERT][ERR] cb=%s last_result[%d] returned 0 rows -> issuing ROLLBACK",
               cbName, expectedRs - 1);
           return false;
       }
       return true;
   }
   ```
   Jika `Econ_AssertResultSet` mengembalikan `false`, callback **tidak membaca saldo / tidak mengubah memori**, langsung mengirim `mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconRollbackDone", "iii", playerid, seq, actionCode);`, dan **`pEconTxBusy` tetap `true` sampai `OnEconRollbackDone` selesai!**
3. **Recovery di `OnQueryError` & Reconnect:**
   - Pada `OnQueryError(..., MySQL:handle)`: jika `handle == gEconDbHandle`, kirim `mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconErrorRollbackDone", "")` lalu lepaskan `pEconTxBusy` pemain terkait setelah rollback tuntas.
   - Pada reconnect / inisialisasi (`Econ_InitDb`): kirim `ROLLBACK;` awal dan reset status sibuk setelah selesai.

### 3.3 Disiplin Lock `pEconTxBusy` (Tanpa Timer Pelepasan)
- `pEconTxBusy` diset `true` tepat sebelum `mysql_tquery(gEconDbHandle, ...)` dikirim.
- `pEconTxBusy` **HANYA** dilepas (`false`) oleh: (1) callback sukses/`@ok = 0` tuntas, (2) `OnEconRollbackDone`, (3) `OnEconErrorRollbackDone`, (4) reconnect pasca-`ROLLBACK;`, atau (5) `Player_ResetCharacterState`/`OnPlayerDisconnect` (bersamaan increment `pSessionSeq`).
- **DILARANG** memakai timer untuk melepas `pEconTxBusy`.

### 3.4 Menghapus Timpaan Saldo dari `Player_Save()`
- Hapus `cash=%d, bank=%d` dari `UPDATE characters` pada `Player_Save(playerid)` di [player_data.inc](file:///d:/SERVER_SAMP_CEF/server/src/player/player_data.inc#L284).
- `Player_Save` hanya menyimpan kolom non-finansial (`skin, health, armour, hunger, thirst, stress, knocked_down, level, playtime_sec, payday_minutes, pos_*`).
- Seluruh perubahan `cash` & `bank` wajib melalui **API Ekonomi Atomik (§4)**.

### 3.5 Template SQL Atomik (100% `%d` & `%e`, 0 `%s`, `owner_char_id`, `SELECT` Setelah `COMMIT`)

#### A. Deposit (`cash -> bank` — `ECON_RS_DEPOSIT = 8`, `SELECT` di indeks `7`)
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
UPDATE characters                                                            -- [2]
   SET cash = cash - %d,
       bank = bank + %d
 WHERE id = %d
   AND cash >= %d
   AND bank <= (%d - %d);
SET @ok = ROW_COUNT();                                                       -- [3]
INSERT INTO bank_transactions                                                -- [4]
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'deposit', 'bank', id, id, id, %d, 0, bank, 'ATM Setor Tunai', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [5]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_deposit', NULLIF(%d, 0), id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [6]
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;  -- [7]
```

#### B. Withdraw (`bank -> cash` — `ECON_RS_WITHDRAW = 8`, `SELECT` di indeks `7`)
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
UPDATE characters                                                            -- [2]
   SET bank = bank - %d,
       cash = cash + %d
 WHERE id = %d
   AND bank >= %d
   AND cash <= (%d - %d);
SET @ok = ROW_COUNT();                                                       -- [3]
INSERT INTO bank_transactions                                                -- [4]
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'withdraw', 'bank', id, id, id, %d, 0, bank, 'ATM Tarik Tunai', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [5]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_withdraw', NULLIF(%d, 0), id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [6]
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;  -- [7]
```

#### C. Transfer 2 Langkah dengan Token Konfirmasi (`from.bank -> to.bank` — `ECON_RS_TRANSFER = 12`, `SELECT` di indeks `11`)
1. **Langkah 1 (`bank:transfer_lookup`):**
   - Server memvalidasi rekening 8 digit (`!= senderAccount`), nominal valid (`1..min(pBank, ECON_MAX_TX_AMOUNT)`), dan sanitasi catatan (`<= 64` karakter).
   - Query read-only `SELECT id, user_id, name, bank_account FROM characters WHERE bank_account = '%e' LIMIT 1`.
   - Jika ditemukan dan `targetCharId != senderCharId`, server membangkitkan **token acak berentropi tinggi (64 karakter hex / 256-bit)** menggunakan native **`SHA256_Hash`** ([omp_core.inc:1406](file:///d:/SERVER_SAMP_CEF/server/include/omp_core.inc#L1406)) dari campuran: `gettime()`, `GetTickCount()`, `playerid`, `senderCharId`, `targetCharId`, counter monotonik global `++gTransferTokenSeq`, serta 4× panggilan acak terpisah `random(0x7FFFFFFF)` + salt acak per-sesi.
   - Server menyimpan data otoritatif terikat pada token di struct pemain: `pTransferTokenActive = true`, `pTransferToken[65]`, `pTransferTokenCreatedMs = GetTickCount()`, `pTransferTargetCharId`, `pTransferTargetUserId`, `pTransferTargetAccount`, `pTransferTargetName`, `pTransferAmount`, `pTransferNote`, lalu mengirim `bank:transfer_preview` ke UI (TTL **30 detik**).
2. **Langkah 2 (`bank:transfer_confirm`):**
   - Server memvalidasi: `pTransferTokenActive == true`, token klien cocok persis (`strcmp(token, pTransferToken, false) == 0`), belum kedaluwarsa (`GetTickCount() - pTransferTokenCreatedMs <= 30000`), serta argumen `targetAccount` dan `amount` dari klien **cocok persis** dengan `pTransferTargetAccount` & `pTransferAmount` (bila berbeda sedikit pun -> tolak & hanguskan token).
   - **Token segera dihanguskan (`pTransferTokenActive = false; pTransferToken[0] = '\0';`) sebelum query SQL dikirim** (sekali pakai secara ketat).
   - **Sumber kebenaran tunggal:** SQL batch dibangun **100% dari nilai yang tersimpan di server bersama token** (`pTransferTargetCharId`, `pTransferTargetUserId`, `pTransferTargetAccount`, `pTransferTargetName`, `pTransferAmount`, `pTransferNote`) — argumen dari klien hanya dipakai untuk pencocokan, tidak pernah dimasukkan ke SQL.
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
SELECT id FROM characters WHERE id IN (%d, %d) ORDER BY id ASC FOR UPDATE;   -- [2]
SET @can_recv = (SELECT COUNT(*) FROM characters WHERE id = %d AND bank <= (%d - %d)); -- [3]
UPDATE characters                                                            -- [4]
   SET bank = bank - %d
 WHERE id = %d
   AND bank >= %d
   AND @can_recv = 1;
SET @ok = ROW_COUNT();                                                       -- [5]
UPDATE characters                                                            -- [6]
   SET bank = bank + %d
 WHERE id = %d AND @ok = 1;
INSERT INTO bank_transactions                                                -- [7] (baris milik PENGIRIM)
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_out', 'bank', %d, %d, %d, %d, %d, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO bank_transactions                                                -- [8] (baris milik PENERIMA)
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'transfer_in', 'bank', %d, %d, %d, %d, 0, bank, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [9]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'bank_transfer', NULLIF(%d, 0), %d, NULLIF(%d, 0), NULLIF(%d, 0), '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [10]
SELECT @ok AS ok,                                                            -- [11]
       (SELECT cash FROM characters WHERE id = %d) AS sender_cash,
       (SELECT bank FROM characters WHERE id = %d) AS sender_bank,
       (SELECT cash FROM characters WHERE id = %d) AS target_cash,
       (SELECT bank FROM characters WHERE id = %d) AS target_bank;
```

#### D. Akumulasi Payday (`payday_minutes -> payday_accrued` — `ECON_RS_PAYDAY_ACCRUE = 7`, `SELECT` di indeks `6`)
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
UPDATE characters                                                            -- [2]
   SET payday_minutes = 0,
       payday_accrued = LEAST(payday_accrued + %d, %d)
 WHERE id = %d;
SET @ok = ROW_COUNT();                                                       -- [3]
INSERT INTO audit_logs                                                       -- [4]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'payday_accrue', NULLIF(%d, 0), id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [5]
SELECT @ok AS ok, payday_minutes, payday_accrued FROM characters WHERE id = %d; -- [6]
```

#### E. Klaim Payday (`payday_accrued -> bank` — `ECON_RS_PAYDAY_CLAIM = 10`, `SELECT` di indeks `9`)
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
SELECT payday_accrued, bank INTO @acc, @cur_bank                             -- [2]
  FROM characters WHERE id = %d FOR UPDATE;
SET @claim = IF(@acc > 0 AND @cur_bank <= (%d - @acc), @acc, 0);             -- [3]
UPDATE characters                                                            -- [4]
   SET bank = bank + @claim,
       payday_accrued = payday_accrued - @claim
 WHERE id = %d AND @claim > 0;
SET @ok = ROW_COUNT();                                                       -- [5]
INSERT INTO bank_transactions                                                -- [6]
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'payday', 'bank', id, NULL, id, @claim, 0, bank, 'Pemerintah Kota', 'Klaim Payday'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [7]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', 'payday_claim', NULLIF(%d, 0), id, NULL, NULL, CONCAT('Klaim payday $', @claim)
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [8]
SELECT @ok AS ok, @claim AS claimed, cash, bank, payday_accrued              -- [9]
  FROM characters WHERE id = %d;
```

#### F. API Umum `Econ_Charge` & `Econ_Credit` (`ECON_RS_API_MUTATE = 8`, `SELECT` di indeks `7`)
- **`Econ_Charge`** (varian `cash` atau `bank` dipilih lewat cabang format terpisah — tanpa `%s`!):
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
UPDATE characters SET cash = cash - %d WHERE id = %d AND cash >= %d;         -- [2] (atau kolom bank)
SET @ok = ROW_COUNT();                                                       -- [3]
INSERT INTO bank_transactions                                                -- [4]
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT '%e', 'cash', id, id, NULL, %d, 0, cash, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [5]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [6]
SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;  -- [7]
```
- **`Econ_Credit`**: struktur identik (`8` result set, `SELECT` di indeks `7`), dengan `SET <wallet> = <wallet> + %d WHERE id = %d AND <wallet> <= (%d - %d)` dan `owner_char_id = id, from_char_id = NULL, to_char_id = id`.

#### G. Penyesuaian Admin `Econ_AdminSetCash` & `Econ_AdminGiveCash` (`ECON_RS_ADMIN_ADJUST = 11`, `SELECT` di indeks `10`)
```sql
ROLLBACK;                                                                    -- [0]
START TRANSACTION;                                                           -- [1]
SELECT cash INTO @old_cash FROM characters WHERE id = %d FOR UPDATE;         -- [2]
SET @new_cash = %d;                                                          -- [3] (Give: GREATEST(0, LEAST(%d, @old_cash + (%d))))
SET @delta = ABS(@new_cash - @old_cash);                                     -- [4] (dipisah dari [3]!)
UPDATE characters SET cash = @new_cash WHERE id = %d AND @delta > 0;         -- [5]
SET @ok = ROW_COUNT();                                                       -- [6]
INSERT INTO bank_transactions                                                -- [7]
       (tx_type, wallet, owner_char_id, from_char_id, to_char_id,
        amount, fee, balance_after, counterparty_name, note)
SELECT 'admin_adjust', 'cash', id,
       IF(@new_cash < @old_cash, id, NULL),
       IF(@new_cash >= @old_cash, id, NULL),
       @delta, 0, cash, '%e', '%e'
  FROM characters WHERE id = %d AND @ok = 1;
INSERT INTO audit_logs                                                       -- [8]
       (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary)
SELECT 'admin', '%e', NULLIF(%d, 0), NULLIF(%d, 0), NULLIF(%d, 0), id, '%e'
  FROM characters WHERE id = %d AND @ok = 1;
COMMIT;                                                                      -- [9]
SELECT @ok AS ok, @old_cash AS old_cash, @delta AS delta, cash, bank         -- [10]
  FROM characters WHERE id = %d;
```

---

## 4. API Uang Umum Atomik (`server/src/economy/economy_api.inc`)

Modul ekonomi menyediakan API tunggal yang **wajib dipakai oleh seluruh fitur saat ini dan irisan berikutnya** sebagai satu-satunya jalur legal mutasi `cash` dan `bank`:

| Fungsi API | Parameter | Tanda Tangan Callback `onDoneCb` | Pemakaian |
| :--- | :--- | :--- | :--- |
| **`Econ_Charge`** | `(playerid, E_ECON_WALLET:wallet, amount, const txType[], const counterparty[], const reason[], const onDoneCb[] = "", extraArg = 0)` | `public OnDone(charId, playerid, bool:ok, extraArg)` | Pembelian toko/warung (Irisan 2), beli kendaraan/bensin (Irisan 3), beli properti (Irisan 4), bayar invoice/denda (Irisan 6). |
| **`Econ_Credit`** | `(playerid, E_ECON_WALLET:wallet, amount, const txType[], const counterparty[], const reason[], const onDoneCb[] = "", extraArg = 0)` | `public OnDone(charId, playerid, bool:ok, extraArg)` | Gaji pekerjaan/job (Irisan 5), penjualan hasil panen/tambang, klaim voucher/kompensasi. |
| **`Econ_AdminSetCash`** | `(adminid, targetid, newCash, const reason[])` | *(internal audit + sync)* | Memperbarui `CMD:setmoney` di `admin_cmds.inc`. |
| **`Econ_AdminGiveCash`** | `(adminid, targetid, delta, const reason[])` | *(internal audit + sync)* | Memperbarui `CMD:givemoney` di `admin_cmds.inc`. |

### 4.1 Kontrak Callback Berbasis `charId` & Aturan Aman Saat Pemain Offline
Saat `Econ_Charge` / `Econ_Credit` menyelesaikan transaksi di DB, modul ekonomi:
1. Me-resolve pemain aktif saat ini melalui `new resolvedPlayerId = Econ_FindOnlineByCharId(charId);` (mengembalikan `playerid` aktif jika karakter `charId` tersebut masih login, atau **`INVALID_PLAYER_ID`** jika pemain sudah disconnect atau sudah berganti karakter selama query berjalan).
2. Jika `resolvedPlayerId != INVALID_PLAYER_ID`, langsung menyinkronkan `gPlayer[resolvedPlayerId][pCash]`, `pBank`, `pPaydayAccrued`, `HUD_Sync`, dan melepas `pEconTxBusy`.
3. Selalu memanggil callback pemanggil (bahkan ketika `resolvedPlayerId == INVALID_PLAYER_ID`!):
   ```pawn
   CallLocalFunction(onDoneCb, "iiii", charId, resolvedPlayerId, ok ? 1 : 0, extraArg);
   ```

**Aturan Wajib bagi Seluruh Pemanggil `Econ_Charge` / `Econ_Credit` (Irisan 2..6):**
1. **Efek persisten ke DB yang WAJIB terjadi setelah uang dipotong/dikreditkan** (contoh: `INSERT` item ke `character_inventory`, `INSERT` kendaraan baru ke `vehicles`, perpindahan kepemilikan properti, menandai invoice lunas) **HARUS dieksekusi di dalam `onDoneCb` ketika `ok == true` menggunakan `charId` — WALAUPUN `playerid == INVALID_PLAYER_ID` (pemain sudah offline)!** Dengan cara ini, pemain tidak pernah kehilangan uang tanpa menerima barang/hak yang sudah dibayar.
2. **Efek online-only** (memperbarui memori cache inventaris, mengirim toast CEF, pesan chat, animasi, efek suara, spawn kendaraan di dunia) **WAJIB dijaga dengan `if (playerid != INVALID_PLAYER_ID)`** sehingga dilewati secara aman ketika pemain offline (data DB terbaru otomatis termuat saat login berikutnya).
3. Barang/hak **tidak boleh pernah** diberikan sebelum `onDoneCb` dipanggil dengan `ok == true`.
4. Dilarang langsung menulis `gPlayer[playerid][pCash] += ...` atau `UPDATE characters SET cash/bank` di luar `server/src/economy/`.

---

## 5. Validasi Server, Rate Limit & Anti-Regresi Bug Lama

- **Konstanta:** `ECON_MIN_TX_AMOUNT = 1`, `ECON_MAX_TX_AMOUNT = 50000000`, `ECON_MAX_BALANCE = 1000000000`, `ECON_MAX_PAYDAY_ACCRUED = 5000000`, `ECON_ATM_RANGE = 2.5` m, `ECON_TX_COOLDOWN_MS = 1500` ms, `ECON_TRANSFER_TOKEN_TTL_MS = 30000` ms (30 detik), `ECON_ACCOUNT_LEN = 8` digit, `ECON_MAX_NOTE_LEN = 64` karakter.
- **Gerbang Early-Return Wajib:** setiap validasi gagal langsung memanggil helper respons galat diikuti **`return 1;`** (memastikan bug `systems_bank.inc` lama — validasi tanpa `return` — tidak mungkin terjadi).
- **Parser Nominal Ketat (`Econ_ParsePositiveInt`):** hanya menerima digit ASCII `'0'..'9'` sepanjang `1..9` karakter (menolak negatif, desimal, spasi, teks, dan angka >= 1 miliar yang berisiko overflow 32-bit `strval`).
- **Session Sequence (`pSessionSeq`):** bertambah setiap connect, disconnect, dan `/gantikarakter`; callback UI mengabaikan pembaruan UI jika `pSessionSeq` berubah (sementara callback `Econ_Charge`/`Econ_Credit` tetap meneruskan `charId` + `INVALID_PLAYER_ID` sesuai §4.1).

### 5.1 Daftar Perintah Pemain & Hak Akses Admin Ekonomi

| Perintah | Hak Akses | Audit Log (`audit_logs`) | Fungsi |
| :--- | :--- | :-: | :--- |
| `/atm` (alias `/bank`) | Semua pemain login | *(via transaksi)* | Membuka/menutup Bank CEF (`BROWSER_ID_BANK = 1006`) dalam radius `<= 2.5m` dari ATM (interior & VW cocok, tidak knockdown). |
| `/payday` | Semua pemain login | — | Menampilkan progres menit payday (`x/60`), saldo siap klaim, dan estimasi payday berikutnya. |
| `/gotoatm [id]` | **Admin Lv 2+ / RCON** | `admin / gotoatm` | Teleport ke titik ATM tertentu (atau tampilkan daftar ATM bila `[id]` kosong). |
| `/setmoney [target] [jumlah]` | **Admin Lv 3+ / RCON** | `admin / setmoney` | Menetapkan tunai target secara atomik lewat `Econ_AdminSetCash` (+ baris `bank_transactions`). |
| `/givemoney [target] [delta]` | **Admin Lv 3+ / RCON** | `admin / givemoney` | Menambah/mengurangi tunai target secara atomik lewat `Econ_AdminGiveCash` (+ baris `bank_transactions`). |
| `/addatm [label]` | **Admin Lv 4+ / RCON** | `admin / addatm` | Menambahkan mesin ATM baru (`model 2942` + 3D label) dan menyimpan ke tabel `atms` secara async. |
| `/delatm [id]` | **Admin Lv 4+ / RCON** | `admin / delatm` | Menghapus ATM (ID atau terdekat `<= 5m`) dari dunia & tabel `atms` secara async. |
| `/paydaynow [id/nama]` | **Admin Lv 4+ / RCON** | `admin / paydaynow` | Memicu 1 siklus akumulasi payday untuk pengujian/kompensasi. |

---

## 6. Daftar Event Bridge CEF (`BROWSER_ID_BANK = 1006` & Toast HUD)

### 6.1 Event CEF -> Pawn

| Nama Event | Argumen `CEF_RegisterEvent` | Validasi Server Wajib |
| :--- | :--- | :--- |
| `bank:ui_ready` | *(tanpa argumen)* | Cek `browserid == BROWSER_ID_BANK && pBankOpen && pLoggedIn`; kirim `bank:state` + `bank:history_data`. |
| `bank:deposit` | `Argument_String` (`amountStr`) | Gerbang lengkap (ATM <= 2.5m, busy/cooldown, parse digit positif, `amount <= pCash`, anti-overflow `pBank`) + `return 1;` pada setiap gagal. |
| `bank:withdraw` | `Argument_String` (`amountStr`) | Gerbang lengkap (ATM <= 2.5m, busy/cooldown, parse digit positif, `amount <= pBank`, anti-overflow `pCash`) + `return 1;` pada setiap gagal. |
| `bank:transfer_lookup` | `Argument_String` (`targetAccount`), `Argument_String` (`amountStr`), `Argument_String` (`note`) | Langkah 1 transfer: validasi rekening 8 digit != diri sendiri, nominal valid <= `pBank`, sanitasi catatan, lookup DB -> terbitkan token 64-hex `SHA256_Hash` sekali pakai (TTL 30 dtk) & simpan payload otoritatif di server -> emit `bank:transfer_preview`. |
| `bank:transfer_confirm` | `Argument_String` (`token`), `Argument_String` (`targetAccount`), `Argument_String` (`amountStr`) | Langkah 2 transfer: validasi token aktif, cocok persis, umur <= 30 dtk, cocokkan `targetAccount` & `amountStr` klien dengan nilai tersimpan di token -> **hanguskan token langsung** -> jalankan batch transfer atomik **hanya memakai rekening, nominal, target, dan catatan yang tersimpan di token sisi server**. |
| `bank:transfer_cancel` | *(tanpa argumen)* | Batalkan & hanguskan `pTransferTokenActive = false` jika pemain menekan Batal pada konfirmasi. |
| `bank:claim_payday` | *(tanpa argumen)* | Gerbang lengkap + `pPaydayAccrued > 0` + anti-overflow `pBank` + klaim atomik `FOR UPDATE` (`ECON_RS_PAYDAY_CLAIM = 10`). |
| `bank:history` | *(tanpa argumen)* | Cek `pBankOpen && pLoggedIn` + cooldown 1000 ms; ambil 20 mutasi terbaru **khusus pemilik**: `SELECT id, tx_type, wallet, amount, fee, balance_after, counterparty_name, note, DATE_FORMAT(created_at, '%d/%m %H:%i') AS ts FROM bank_transactions WHERE owner_char_id = %d ORDER BY id DESC LIMIT 20` (memanfaatkan indeks `idx_btx_owner_id`). |
| `bank:close` | *(tanpa argumen)* | Hanguskan token transfer aktif, lepas fokus kursor, tutup `BROWSER_ID_BANK`. |

### 6.2 Event Pawn -> CEF

| Target Browser | Nama Event | Payload | Tujuan |
| :--- | :--- | :--- | :--- |
| `BROWSER_ID_BANK` | `bank:state` | `(charName, accountNo, cash, bank, paydayAccrued, paydayMinutes, paydayInterval, maxTx)` | Sinkronisasi saldo & progres payday. |
| `BROWSER_ID_BANK` | `bank:transfer_preview` | `(ok: bool, token: str, targetAccount: str, targetName: str, amount: int, fee: int, note: str, ttlSec: int, message: str)` | Menampilkan panel konfirmasi penerima transfer beserta hitung mundur 30 detik. |
| `BROWSER_ID_BANK` | `bank:history_data` | `(rowsEncoded: str)` — `id~type~wallet~amount~balanceAfter~counterparty~note~createdAt` dipisah `\|` (XSS-safe via `textContent`) | Daftar 20 mutasi terakhir milik `owner_char_id` (masing-masing 1 baris dengan `balance_after` milik pemilik). |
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
  |  (Langkah 2: Kartu Konfirmasi — Nilai Otoritatif dari Token Server)          |
  |  +------------------------------------------------------------------------+  |
  |  | KONFIRMASI TRANSFER (Berlaku 28 detik)                                 |  |
  |  | Penerima : Siti Rahma (Rek. 10000002)     Nominal : $10.000 (Fee $0)   |  |
  |  | Catatan  : Pembayaran sewa bengkel                                     |  |
  |  |                             [ Batal ]   [ Konfirmasi Kirim $10.000 ]   |  |
  |  +------------------------------------------------------------------------+  |
  +------------------------------------------------------------------------------+
  |  (Tab Payday & Riwayat — 1 Baris per owner_char_id, Saldo Akhir Pemilik)     |
  |  [ Klaim Payday $1.525 -> Bank ]                   [ Muat Ulang Riwayat ]    |
  |  +------------------------------------------------------------------------+  |
  |  | 26/11 12:10 | Transfer Keluar · Siti Rahma        | -$10.000 | $15.000 |  |
  |  |             | Catatan: Pembayaran sewa bengkel    | (Bank)   |         |  |
  |  | 26/11 12:00 | Klaim Payday · Pemerintah Kota      |  +$1.525 | $25.000 |  |
  |  | 26/11 11:45 | Setor Tunai · ATM Setor Tunai       |  +$2.000 | $23.475 |  |
  |  +------------------------------------------------------------------------+  |
  +==============================================================================+
```

*(Pada akun Siti Rahma `owner_char_id = 2`, transfer yang sama tampil tepat **1 baris**: `Transfer Masuk · Budi Santoso | +$10.000 | Saldo Bank: $20.000`, tanpa menampilkan baris `transfer_out` milik Budi.)*

---

## 8. Matriks Kasus Uji (Termasuk Anti-Bug Lama, Token Transfer, Mid-Batch Fail & Owner Ledger)

| ID | Jalur / Skenario | Input / Kondisi | Hasil Diharapkan (Server + DB + UI) |
| :-: | :--- | :--- | :--- |
| **T-01** | **Deposit Valid** | Tunai `$5.000`, Bank `$25.000`, setor `"2000"` | Tunai `$3.000`, Bank `$27.000`; +1 `bank_transactions(deposit, owner_char_id=A, balance_after=27000)` & +1 `audit_logs(bank_deposit)`. |
| **T-02** | **Deposit Invalid (Anti-Bug `systems_bank.inc`)** | `"0"`, `"-500"`, `"abc"`, `"99999999999"`, atau `> pCash` | Ditolak dengan early `return 1;`; saldo & DB **tidak berubah**; 0 baris ledger/audit. |
| **T-03** | **Withdraw Valid** | Bank `$27.000`, tarik `"7000"` | Bank `$20.000`, Tunai `$10.000`; +1 `bank_transactions(withdraw, owner_char_id=A, balance_after=20000)` & +1 `audit_logs(bank_withdraw)`. |
| **T-04** | **Withdraw Invalid (Anti-Bug `systems_bank.inc`)** | `"0"`, `"-1000"`, `"10.5"`, atau `> pBank` | Ditolak dengan early `return 1;`; saldo & DB **tidak berubah**. |
| **T-05** | **Transfer 2 Langkah Valid (Online & Offline)** | Lookup `10000002` `$5.000` -> tampil nama penerima -> klik Konfirmasi | Bank A `-5000`, Bank B `+5000`; +2 baris ledger (`transfer_out` `owner=A`, `transfer_in` `owner=B`) +1 `audit_logs`. Target online langsung dapat toast & saldo HUD baru. |
| **T-06** | **Transfer Lookup Invalid (Anti-Bug `systems_bank.inc`)** | Rekening tak ada, bukan 8 digit, rekening sendiri, nominal `<= 0` atau `> pBank` | Ditolak pada Langkah 1 (`return 1;`), tidak ada token diterbitkan, 0 mutasi DB. |
| **T-07** | **Spam Klik & Double Spend** | Klik tombol Setor/Tarik/Konfirmasi/Payday 5x cepat | Permintaan ke-1 diproses; ke-2..5 ditolak `pEconTxBusy`/rate-limit `1500 ms`; tepat **1** transaksi terjadi. |
| **T-08** | **Transfer Bersamaan 2 Pemain (Anti-Deadlock)** | A -> B `$5.000` & B -> A `$5.000` bersamaan | `ORDER BY id ASC FOR UPDATE` menyerialisasi tanpa deadlock; saldo akhir konsisten dengan ledger. |
| **T-09** | **Disconnect di Tengah Transaksi (`Econ_Charge`/`Transfer`)** | Pengirim keluar saat query berjalan / target keluar pasca-terima | Transaksi selesai atomik; `Player_Save` tidak menimpa `cash`/`bank`; callback `Econ_Charge`/`Econ_Credit` tetap mengeksekusi efek DB wajib lewat `charId` walau `playerid == INVALID_PLAYER_ID`; efek online-only dilewati aman. |
| **T-10** | **Payday Akumulasi & Klaim (`ECON_RS_PAYDAY_CLAIM = 10`)** | `/paydaynow` -> klaim 2x di ATM | Klaim ke-1 memindahkan `payday_accrued` -> `bank` & reset ke `0` (`SELECT` di indeks `9`); +1 `bank_transactions(payday, owner=A)`; klaim ke-2 ditolak. |
| **T-11** | **Bypass Event CEF & Jarak ATM** | Menjauh `> 2.5m` atau kirim event saat `pBankOpen == false` / knockdown | Ditolak server + tutup browser; 0 perubahan saldo. |
| **T-12** | **SQL Injection pada Catatan / Rekening** | `note = "'; DROP TABLE characters; --"`, `targetAccount = "1' OR 1=1"` | Rekening ditolak parser digit; catatan di-escape `%e` (dan `sampuser` tanpa DDL). |
| **T-13** | **Keamanan Token Konfirmasi Transfer** | (a) Tunggu `> 30` dtk lalu konfirmasi; (b) kirim ulang token yang sudah dipakai; (c) ubah rekening/nominal/catatan setelah lookup | Seluruh kasus (a), (b), (c) ditolak server (`return 1;`), token acak `SHA256_Hash` dihanguskan; bila konfirmasi valid, server hanya memakai payload tersimpan di token (bukan argumen klien). |
| **T-14** | **Kegagalan di Tengah Batch (`ROLLBACK` & Assert RS)** | Sengaja menggagalkan 1 statement setelah `UPDATE` di dalam batch | `Econ_AssertResultSet` mendeteksi `actual_rs != ECON_RS_*`, mencetak log error, mengirim `ROLLBACK;` eksplisit + prefiks `ROLLBACK;` pada batch berikut -> **0 perubahan saldo tanpa baris ledger**, `pEconTxBusy` dilepas baru sesudah rollback tuntas. |
| **T-15** | **Isolasi Riwayat Ledger per Pemilik (`owner_char_id`)** | 1 transfer A (`10000001`, bank `$20.000`) -> B (`10000002`, bank `$10.000`) sebesar `$5.000`, lalu buka tab Riwayat di akun A dan akun B | Query `WHERE owner_char_id = %d ORDER BY id DESC LIMIT 20` menampilkan **tepat 1 baris** di riwayat A (`transfer_out`, `-$5.000`, `balance_after = $15.000`) dan **tepat 1 baris** di riwayat B (`transfer_in`, `+$5.000`, `balance_after = $15.000`). Tidak ada duplikasi baris dan tidak ada kebocoran saldo lawan. |
