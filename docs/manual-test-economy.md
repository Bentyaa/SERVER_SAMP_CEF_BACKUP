# Panduan Uji Manual In-Game — Irisan 1: Ekonomi (ATM, Bank, Transfer & Payday)

- **Branch:** `port-economy`
- **Referensi Desain:** [docs/port/ECONOMY.md](file:///d:/SERVER_SAMP_CEF/docs/port/ECONOMY.md), [server/sql/003a_economy.sql](file:///d:/SERVER_SAMP_CEF/server/sql/003a_economy.sql)
- **Prinsip Pengujian:**
  - Seluruh query verifikasi di dokumen ini dijalankan menggunakan akun **`sampuser`** (bukan `root`).
  - Lakukan **Snapshot Awal (§0)** tepat sebelum mulai pengujian, lalu jalankan **Ceklis Rekonsiliasi Akhir (§4)** setelah semua kasus selesai.
  - Tandai `[x]` pada setiap kasus yang lulus. Jika ada yang gagal, catat langkah, tangkapan layar/log server, dan hasil query `SELECT`.

---

## 0. Persiapan & Snapshot Awal (Wajib Sebelum Mulai)

### 0.1 Prasyarat
- `[ ]` Migrasi `003a_economy.sql` sudah dijalankan dan terverifikasi (`atm_count >= 5`).
- `[ ]` `node ui/scripts/build.mjs` lulus dan `main.pwn` ter-compile 0 error / 0 warning.
- `[ ]` Server berjalan normal (`omp-server.exe`), di log startup tampak:
  - `[ECON][DB] Terhubung gEconDbHandle (handle=2, main=1, MULTI_STATEMENTS=1, POOL_SIZE=1, user=sampuser, db=samp_cef_rp).`
  - `[ECON][DB] Verifikasi MULTI_STATEMENTS gEconDbHandle: LULUS (rs=2, ok=1).`
  - `[ATM] Berhasil memuat 5 titik ATM dari database.`
- `[ ]` Siapkan 2 klien/akun uji:
  - **Klien A (`<CHAR_A>`, `<ACC_A>`):** akun Admin Lv 4+ (untuk uji transaksi + perintah admin).
  - **Klien B (`<CHAR_B>`, `<ACC_B>`):** akun pemain biasa Lv 0 (atau Lv 1/2/3 untuk uji batas hak admin).

### 0.2 Koneksi Verifikasi SQL (`sampuser`)
```powershell
& "C:\xampp\mysql\bin\mysql.exe" -u sampuser -p --default-character-set=utf8mb4 samp_cef_rp
```

### 0.3 Snapshot Awal untuk Rekonsiliasi
Catat nilai **`START_SUM_TOTAL`**, **`START_BTX_ID`**, dan **`START_AUDIT_ID`** sebelum menjalankan T-01:
```sql
SELECT COUNT(*) AS total_chars,
       COALESCE(SUM(cash), 0) AS start_sum_cash,
       COALESCE(SUM(bank), 0) AS start_sum_bank,
       COALESCE(SUM(cash + bank), 0) AS start_sum_total,
       COALESCE(SUM(payday_accrued), 0) AS start_sum_payday,
       COALESCE((SELECT MAX(id) FROM bank_transactions), 0) AS start_btx_id,
       COALESCE((SELECT MAX(id) FROM audit_logs), 0) AS start_audit_id
  FROM characters;
```
Catat ID & rekening karakter uji Anda:
```sql
SELECT id, user_id, name, cash, bank, bank_account, payday_minutes, payday_accrued
  FROM characters
 ORDER BY id ASC;
```

- `[ ]` `START_SUM_TOTAL` = `______________`, `START_BTX_ID` = `______`, `START_AUDIT_ID` = `______`

---

## 1. Kasus Uji Inti Ekonomi (`T-01` s.d. `T-15`)

### T-01 — Deposit Valid (`cash -> bank`)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A berdiri di dekat ATM #1 (`/gotoatm 1`), ketik `/atm` (atau `/bank`).
  2. Catat saldo awal tunai & bank di UI Bank, HUD CEF, dan HUD GTA.
  3. Di tab **Setor Tunai**, masukkan nominal `2000` lalu klik **Setor ke Bank**.
- **Hasil Diharapkan:**
  - Tunai berkurang `$2.000`, Bank bertambah `$2.000` secara serentak pada UI Bank, HUD CEF, dan HUD GTA (nilai berasal dari `SELECT` pasca-commit).
  - Muncul umpan balik sukses di panel Bank dan toast hijau di HUD kanan-atas.
  - Tab **Payday & Riwayat** menampilkan 1 baris baru `Setor Tunai` `+$2.000` dengan `balance_after` = saldo bank terbaru A.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT id, tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, balance_after, counterparty_name, note, created_at
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 3;
  SELECT id, category, action, actor_user_id, actor_char_id, summary, created_at
    FROM audit_logs WHERE category = 'economy' AND actor_char_id = <CHAR_A> ORDER BY id DESC LIMIT 3;
  ```

---

### T-02 — Deposit Invalid (Anti-Bug `systems_bank.inc`)
- **Status:** `[ ]`
- **Langkah:**
  1. Pada tab **Setor Tunai**, coba kirim nominal: `0`, `-500`, `abc`, `99999999999`, dan nominal lebih besar dari uang tunai saat ini (mis. `cash + 1000`).
  2. (Opsional via DevTools/console bila diuji bypass UI) kirim `cef.emit('bank:deposit', '-500')` dan `cef.emit('bank:deposit', '99999999')`.
- **Hasil Diharapkan:**
  - UI menonaktifkan tombol untuk input tak valid; bila dikirim paksa ke server, server menolak dengan early `return 1;` dan pesan galat jelas.
  - Saldo `cash` & `bank` di DB maupun HUD **tidak berubah sama sekali**; **0** baris baru di `bank_transactions` dan `audit_logs`.
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT COUNT(*) AS new_btx FROM bank_transactions WHERE owner_char_id = <CHAR_A> AND id > <LAST_BTX_ID>;
  ```

---

### T-03 — Withdraw Valid (`bank -> cash`)
- **Status:** `[ ]`
- **Langkah:**
  1. Di ATM yang sama, pindah ke tab **Tarik Tunai**.
  2. Masukkan nominal `3000` (atau gunakan chip `+$1.000` 3×), klik **Tarik Tunai**.
- **Hasil Diharapkan:**
  - Bank berkurang `$3.000`, Tunai bertambah `$3.000` serentak di UI Bank, HUD CEF, dan HUD GTA.
  - Muncul toast sukses HUD dan +1 baris `withdraw` pada riwayat A dengan `balance_after` = saldo bank terbaru A.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT id, tx_type, wallet, owner_char_id, amount, balance_after, created_at
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 3;
  SELECT id, action, summary, created_at
    FROM audit_logs WHERE action = 'bank_withdraw' AND actor_char_id = <CHAR_A> ORDER BY id DESC LIMIT 3;
  ```

---

### T-04 — Withdraw Invalid (Anti-Bug `systems_bank.inc`)
- **Status:** `[ ]`
- **Langkah:**
  1. Di tab **Tarik Tunai**, uji nominal `0`, `-1000`, `10.5`, dan nominal `> bank` saat ini.
- **Hasil Diharapkan:**
  - Ditolak dengan early `return 1;`, saldo `cash` & `bank` tidak berubah, 0 baris baru di `bank_transactions` dan `audit_logs`.
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT COUNT(*) AS new_btx FROM bank_transactions WHERE owner_char_id = <CHAR_A> AND id > <LAST_BTX_ID>;
  ```

---

### T-05 — Transfer 2 Langkah Valid (Penerima Online & Offline)
- **Status:** `[ ]`
- **Langkah:**
  1. **Uji Online:** Klien A & Klien B sama-sama login. Klien A di ATM membuka tab **Transfer**, isi Rekening `<ACC_B>`, Nominal `5000`, Catatan `Sewa bengkel`, klik **Cek Penerima**.
  2. Verifikasi kartu konfirmasi muncul menampilkan nama RP Klien B, rekening `<ACC_B>`, nominal `$5.000`, catatan `Sewa bengkel`, serta hitung mundur `30` detik.
  3. Klik **Konfirmasi Kirim $5.000**.
  4. **Uji Offline:** Klien B logout/disconnect, lalu Klien A ulangi transfer `$1.000` ke `<ACC_B>`, kemudian Klien B login kembali.
- **Hasil Diharapkan:**
  - **Online:** Bank A `-5000`, Bank B `+5000`; Klien B langsung menerima toast emas `Transfer Masuk` di HUD + pesan chat + saldo HUD CEF terbarui tanpa relog.
  - **Offline:** Transfer tetap sukses, saldo Bank B di DB bertambah `$1.000`, dan saat Klien B login kembali saldo terbaru langsung tampil.
  - Tiap transfer menulis tepat **2 baris** `bank_transactions` (1 milik A `transfer_out`, 1 milik B `transfer_in`) dan **1 baris** `audit_logs('economy', 'bank_transfer')`.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank, bank_account FROM characters WHERE id IN (<CHAR_A>, <CHAR_B>);
  SELECT id, tx_type, owner_char_id, from_char_id, to_char_id, amount, balance_after, counterparty_name, note
    FROM bank_transactions
   WHERE tx_type IN ('transfer_out', 'transfer_in')
     AND owner_char_id IN (<CHAR_A>, <CHAR_B>)
   ORDER BY id DESC LIMIT 6;
  SELECT id, action, actor_char_id, target_char_id, summary, created_at
    FROM audit_logs WHERE action = 'bank_transfer' ORDER BY id DESC LIMIT 3;
  ```

---

### T-06 — Transfer Lookup Invalid (Anti-Bug `systems_bank.inc`)
- **Status:** `[ ]`
- **Langkah:**
  1. Pada tab **Transfer**, uji: (a) rekening tidak ada `99999999`; (b) kurang dari 8 digit `100001`; (c) rekening sendiri `<ACC_A>`; (d) nominal `0` / `-100` / `> bank`.
- **Hasil Diharapkan:**
  - Semua ditolak pada Langkah 1 (`return 1;`), kartu konfirmasi **tidak muncul**, tidak ada token diterbitkan, 0 mutasi DB.
- **Query Verifikasi:**
  ```sql
  SELECT id, bank FROM characters WHERE id = <CHAR_A>;
  SELECT COUNT(*) AS new_btx FROM bank_transactions WHERE id > <LAST_BTX_ID>;
  ```

---

### T-07 — Spam Klik & Anti Double Spend
- **Status:** `[ ]`
- **Langkah:**
  1. Masukkan nominal Setor `1000` (atau Tarik `1000` / Klaim Payday), lalu klik tombol submit 5× secepat mungkin.
  2. Ulangi pola spam klik pada tombol **Konfirmasi Kirim** setelah lookup transfer.
- **Hasil Diharapkan:**
  - UI langsung menonaktifkan tombol saat `busy = true`; permintaan susulan di sisi server ditolak oleh `epTxBusy` / rate limit `1500 ms`.
  - Tepat **1** mutasi terjadi di `characters` dan tepat **1** entri di `bank_transactions`.
- **Query Verifikasi:**
  ```sql
  SELECT id, tx_type, owner_char_id, amount, balance_after, created_at
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 5;
  ```

---

### T-08 — Dua Klien Transfer Bersamaan `A -> B` dan `B -> A` (Anti-Deadlock)
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A dan Klien B sama-sama berdiri di ATM dan membuka tab **Transfer**.
  2. Klien A lookup rekening `<ACC_B>` nominal `2000`; Klien B lookup rekening `<ACC_A>` nominal `2000`.
  3. Pada hitungan bersama ("3-2-1"), kedua klien mengklik **Konfirmasi Kirim** secara bersamaan (ulangi 2–3 kali).
- **Hasil Diharapkan:**
  - Tidak ada deadlock InnoDB, tidak ada error di `server/logs/errors.log` maupun `server/logs/plugins/mysql.log`.
  - Kedua transfer selesai atomik (`ORDER BY id ASC FOR UPDATE`); saldo akhir A & B kembali sesuai neto (`+2000 - 2000 = 0`) dan setiap transfer punya pasangan `transfer_out` + `transfer_in`.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, bank FROM characters WHERE id IN (<CHAR_A>, <CHAR_B>);
  SELECT tx_type, COUNT(*) AS cnt, SUM(amount) AS total_amt
    FROM bank_transactions
   WHERE id > <BEFORE_T08_BTX_ID> AND tx_type IN ('transfer_out', 'transfer_in')
   GROUP BY tx_type;
  ```

---

### T-09 — Disconnect di Tengah Transaksi & Disconnect dengan UI Bank Terbuka
- **Status:** `[ ]`
- **Langkah:**
  1. **UI Bank Terbuka:** Klien A membuka `/atm`, lalu langsung keluar (`/q`) tanpa menekan ESC/Tutup. Login kembali dan buka `/atm`.
  2. **Disconnect Tepat Pasca-Klik:** Klien A klik **Setor ke Bank** (`1000`) lalu segera `/q` (atau disconnect). Login kembali, cek `/stats` dan `/atm`.
  3. Pastikan `Player_Save` pada disconnect tidak menimpa saldo `cash`/`bank` hasil commit.
- **Hasil Diharapkan:**
  - Tidak ada crash server / pesan error CEF di log.
  - Saat login kembali, UI bersih (tidak tersangkut kursor/browser Bank lama), saldo di HUD & `/stats` **100% identik** dengan `characters.cash` & `characters.bank` di DB dan selaras dengan `balance_after` terakhir di `bank_transactions`.
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT id, tx_type, wallet, amount, balance_after, created_at
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 3;
  ```

---

### T-10 — Payday Akumulasi (`/payday`, `/paydaynow`) & Klaim 2× di ATM
- **Status:** `[ ]`
- **Langkah:**
  1. Klien A ketik `/payday` untuk melihat progres menit & saldo siap klaim awal.
  2. Jalankan `/paydaynow <ID_A>` (sebagai Admin Lv 4+).
  3. Buka `/atm` -> tab **Payday & Riwayat** -> klik **Klaim Payday**.
  4. Setelah klaim berhasil, coba klaim kedua kalinya (tombol harus nonaktif; bila dipaksa via event `bank:claim_payday`, harus ditolak).
- **Hasil Diharapkan:**
  - `/paydaynow` menambah `payday_accrued` sebesar `1500 + min(25000, floor(bank / 1000))`, mereset `payday_minutes = 0`, memunculkan toast emas HUD, serta mencatat `audit_logs('admin', 'paydaynow')` dan `audit_logs('economy', 'payday_accrue')`.
  - Klaim ke-1 memindahkan seluruh `payday_accrued` -> `bank`, mereset `payday_accrued = 0` (`ECON_RS_PAYDAY_CLAIM = 10`), menambah +1 baris `bank_transactions(tx_type='payday')` & +1 `audit_logs('economy', 'payday_claim')`.
  - Klaim ke-2 ditolak dan saldo tidak bertambah lagi.
- **Query Verifikasi:**
  ```sql
  SELECT id, bank, payday_minutes, payday_accrued FROM characters WHERE id = <CHAR_A>;
  SELECT id, tx_type, owner_char_id, from_char_id, to_char_id, amount, balance_after, counterparty_name
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> AND tx_type = 'payday' ORDER BY id DESC LIMIT 3;
  SELECT id, category, action, actor_char_id, target_char_id, summary
    FROM audit_logs WHERE action IN ('paydaynow', 'payday_accrue', 'payday_claim') ORDER BY id DESC LIMIT 5;
  ```

---

### T-11 — Jarak ATM `> 2.5m`, Interior / Virtual World Berbeda & Bypass Event CEF
- **Status:** `[ ]`
- **Langkah:**
  1. **Jarak `> 2.5m` saat membuka:** Menjauh sekitar 4–5 meter dari ATM #1, ketik `/atm`.
  2. **Menjauh saat UI Bank terbuka:** Berdiri dekat ATM, buka `/atm`, lalu dorong/teleport karakter keluar radius `> 2.5m` (mis. admin lain `/gethere` ke lokasi jauh), lalu coba klik **Setor** / **Tarik** / **Cek Penerima** / **Klaim Payday**.
  3. **Interior / Virtual World berbeda:** Pindah ke interior/VW berbeda pada koordinat X/Y/Z yang sama dengan ATM (atau gunakan ATM di VW 0 saat pemain berada di interior/VW `!= 0`), ketik `/atm`.
- **Hasil Diharapkan:**
  - Langkah 1: ditolak dengan pesan *"Anda harus berada di dekat mesin ATM (maksimal 2.5 meter)"*.
  - Langkah 2: server menolak transaksi, menutup browser Bank otomatis (`Bank_Close`), 0 mutasi saldo.
  - Langkah 3: ditolak karena `interior` / `virtual_world` ATM tidak cocok dengan pemain.
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_A>;
  SELECT COUNT(*) AS new_btx FROM bank_transactions WHERE id > <LAST_BTX_ID>;
  ```

---

### T-12 — SQL Injection & XSS pada Catatan / Rekening
- **Status:** `[ ]`
- **Langkah:**
  1. Di tab **Transfer**, coba masukkan rekening `1' OR 1=1` -> klik Cek Penerima (wajib ditolak parser 8 digit).
  2. Masukkan rekening valid `<ACC_B>`, nominal `100`, catatan `'; DROP TABLE characters; --` -> lookup & konfirmasi transfer.
  3. Ulangi transfer `$100` dengan catatan `<img src=x onerror=alert(1)>` (sanitasi server menghapus `<` `>`, serta UI merender murni `textContent`).
  4. Buka tab **Payday & Riwayat** di akun A dan akun B.
- **Hasil Diharapkan:**
  - Tabel `characters` tetap utuh; catatan tersimpan aman sebagai teks biasa; tidak ada dialog `alert()` atau tag HTML tereksekusi di UI CEF.
- **Query Verifikasi:**
  ```sql
  SHOW TABLES LIKE 'characters';
  SELECT id, tx_type, owner_char_id, note FROM bank_transactions
   WHERE owner_char_id IN (<CHAR_A>, <CHAR_B>) ORDER BY id DESC LIMIT 4;
  ```

---

### T-13 — Keamanan Token Konfirmasi Transfer (TTL 30 dtk, Sekali Pakai, Tamper & Batal)
- **Status:** `[ ]`
- **Langkah:**
  1. **Kedaluwarsa `> 30 dtk`:** Lookup transfer `<ACC_B>` nominal `500`, tunggu hitung mundur sampai `0` detik. Pastikan kartu konfirmasi tertutup & tombol nonaktif. (Bila diuji kirim ulang token kedaluwarsa lewat console, server wajib menolak.)
  2. **Ubah input setelah lookup:** Lookup `<ACC_B>` nominal `500` -> ubah kolom nominal menjadi `5000` atau rekening menjadi nomor lain -> kartu konfirmasi otomatis batal (`bank:transfer_cancel`) dan token dihanguskan.
  3. **Tombol Batal:** Lookup lagi -> klik **Batal** -> konfirmasi tertutup, 0 mutasi.
  4. **Replay token bekas:** Lakukan 1 transfer sukses, lalu pastikan mengulang token yang sama ditolak server (0 mutasi ganda).
- **Hasil Diharapkan:**
  - Seluruh kasus kedaluwarsa, perubahan input, batal, dan replay ditolak server; hanya transfer sah yang mengurangi/menambah saldo.
- **Query Verifikasi:**
  ```sql
  SELECT id, tx_type, owner_char_id, amount, balance_after, created_at
    FROM bank_transactions WHERE owner_char_id = <CHAR_A> ORDER BY id DESC LIMIT 5;
  ```

---

### T-14 — Integritas Handle Multi-Statement & Kegagalan Tengah Batch
- **Status:** `[ ]`
- **Langkah:**
  1. Periksa log startup `omp-server.exe` untuk memastikan `gEconDbHandle` terpisah (`handle=2, main=1`) dan probe `MULTI_STATEMENTS` lulus (`rs=2, ok=1`).
  2. Periksa `server/logs/errors.log` dan `server/logs/plugins/mysql.log` setelah seluruh transaksi T-01..T-13 selesai.
  3. Verifikasi setiap perubahan saldo di `characters` selalu berpasangan dengan baris `bank_transactions` dan tidak ada transaksi InnoDB yang menggantung (`information_schema.INNODB_TRX`).
- **Hasil Diharapkan:**
  - `server/logs/errors.log` = `0` error; tidak ada `[ECON][ASSERT][ERR]` atau transaksi terbuka menggantung.
- **Query Verifikasi:**
  ```sql
  -- Pastikan tidak ada baris ledger tanpa owner_char_id atau saldo minus
  SELECT COUNT(*) AS invalid_owner FROM bank_transactions WHERE owner_char_id IS NULL OR owner_char_id = 0;
  SELECT COUNT(*) AS negative_balance FROM characters WHERE cash < 0 OR bank < 0;
  ```

---

### T-15 — Isolasi Riwayat Ledger per Pemilik (`owner_char_id`)
- **Status:** `[ ]`
- **Langkah:**
  1. Lakukan tepat **1** transfer baru dari Klien A ke Klien B sebesar `$1.234` dengan catatan unik `UjiT15`.
  2. Buka tab **Payday & Riwayat** pada Klien A, lalu pada Klien B.
- **Hasil Diharapkan:**
  - Pada riwayat **Klien A** muncul **tepat 1 baris** (`Transfer Keluar · <Nama B>`, `-$1.234`, `Bank: <saldo akhir A>`). Baris `Transfer Masuk` milik B **tidak muncul** di A.
  - Pada riwayat **Klien B** muncul **tepat 1 baris** (`Transfer Masuk · <Nama A>`, `+$1.234`, `Bank: <saldo akhir B>`). Baris `Transfer Keluar` milik A **tidak muncul** di B.
- **Query Verifikasi:**
  ```sql
  SELECT owner_char_id, tx_type, from_char_id, to_char_id, amount, balance_after, counterparty_name, note
    FROM bank_transactions
   WHERE note = 'UjiT15'
   ORDER BY id ASC;
  -- Wajib tepat 2 baris total: 1 baris owner_char_id=<CHAR_A> (transfer_out) & 1 baris owner_char_id=<CHAR_B> (transfer_in)
  SELECT owner_char_id, COUNT(*) AS rows_per_owner
    FROM bank_transactions
   WHERE note = 'UjiT15'
   GROUP BY owner_char_id;
  ```

---

## 2. Kasus Uji Lanjutan (`T-16` s.d. `T-23`)

### T-16 — Karakter Baru Mendapat Rekening 8 Digit Otomatis (+ Cadangan Load)
- **Status:** `[ ]`
- **Langkah:**
  1. Masuk ke layar pemilihan karakter (`/gantikarakter`), buat karakter baru **Karakter C** (mis. `Raka_Pratama`).
  2. Sebelum masuk kota (atau segera sesudah klik Mainkan), cek tabel `characters` untuk karakter C.
  3. Masuk kota dengan Karakter C, ketik `/stats`, pergi ke ATM #1 (`/gotoatm 1` atau jalan dari Unity Station), buka `/atm`.
  4. Lakukan: (a) Setor `$1.000`, (b) Transfer `$500` ke `<ACC_A>`, (c) terima transfer `$500` dari Klien A ke `<ACC_C>`, (d) buka tab **Payday & Riwayat** Karakter C.
- **Hasil Diharapkan:**
  - Karakter C otomatis memiliki `bank_account` 8 digit unik format `LPAD(10000000 + id, 8, '0')` (terlihat di DB, `/stats`, dan header UI Bank).
  - Seluruh fitur ATM, transfer keluar/masuk, dan riwayat per `owner_char_id` bekerja penuh untuk Karakter C.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank, bank_account,
         LPAD(10000000 + id, 8, '0') AS expected_account,
         (bank_account = LPAD(10000000 + id, 8, '0')) AS format_match
    FROM characters
   ORDER BY id DESC LIMIT 3;
  SELECT id, tx_type, owner_char_id, amount, balance_after
    FROM bank_transactions WHERE owner_char_id = <CHAR_C> ORDER BY id DESC LIMIT 5;
  ```

---

### T-17 — `/gotoatm 1..5`, `/addatm`, `/delatm` & Verifikasi Hak Level Admin
- **Status:** `[ ]`
- **Langkah:**
  1. **Uji `/gotoatm 1` s.d. `5`:** Sebagai Admin Lv 2+ (atau Lv 4+), jalankan `/gotoatm` tanpa argumen (menampilkan daftar 5 ATM), lalu jalankan `/gotoatm 1`, `/gotoatm 2`, `/gotoatm 3`, `/gotoatm 4`, `/gotoatm 5`.
  2. Di tiap lokasi, periksa secara visual: objek mesin ATM (model `2942`) berdiri rapi di atas tanah/trotoar, 3D Text Label tampil jelas di atas mesin, karakter berdiri di depan mesin (**tidak menembus/tersangkut objek**), dan `/atm` langsung bisa dibuka.
  3. **Uji `/addatm` & `/delatm` (Lv 4+):** Jalankan `/addatm ATM Uji Sementara` -> verifikasi objek & label langsung muncul -> cek DB (`atms`) -> hapus dengan `/delatm <NEW_ATM_ID>` -> verifikasi objek & label langsung hilang dari dunia & DB.
  4. **Uji batas hak level (sesuai `ECONOMY.md §5.1`):**
     - Admin Lv 1 mencoba `/gotoatm 1` -> **ditolak** (butuh Lv 2+).
     - Admin Lv 2 mencoba `/gotoatm 1` -> **lulus**; mencoba `/addatm`, `/delatm`, `/paydaynow` -> **ditolak** (butuh Lv 4+).
     - Admin Lv 3 mencoba `/setmoney`, `/givemoney` -> **lulus**; mencoba `/addatm`, `/delatm`, `/paydaynow` -> **ditolak** (butuh Lv 4+).
- **Hasil Diharapkan:**
  - Seluruh 5 titik ATM memiliki koordinat valid, tidak menembus objek, dan semua eksekusi `/gotoatm`, `/addatm`, `/delatm` tercatat di `audit_logs`.
- **Query Verifikasi:**
  ```sql
  SELECT id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world FROM atms ORDER BY id ASC;
  SELECT id, category, action, actor_user_id, actor_char_id, summary, created_at
    FROM audit_logs
   WHERE category = 'admin' AND action IN ('gotoatm', 'addatm', 'delatm', 'paydaynow')
   ORDER BY id DESC LIMIT 10;
  ```

---

### T-18 — Toast HUD (`hud:toast`) & Kualitas Visual 3D Glass
- **Status:** `[ ]`
- **Langkah:**
  1. Saat membuka `/atm`, pastikan latar belakang halaman Bank **transparan** (dunia GTA:SA terlihat langsung di belakang panel kaca, tanpa overlay gelap penuh).
  2. Lakukan Setor, Tarik, Transfer Masuk (dari klien lain), dan `/paydaynow`.
  3. Amati toast notifikasi di pojok kanan-atas HUD (tepat di bawah info uang/logo).
- **Hasil Diharapkan:**
  - Toast muncul rapi (hijau untuk sukses, emas untuk transfer masuk/payday), tidak menutupi saldo tunai/bank di kanan-atas, otomatis menghilang setelah ~4–5 detik, dan tidak menyebabkan penurunan FPS.

---

### T-19 — Knockdown Saat Membuka Bank / Saat UI Bank Terbuka
- **Status:** `[ ]`
- **Langkah:**
  1. **Membuka `/atm` saat pingsan:** Buat karakter uji pingsan (mis. `/sethp <ID> 1` + lapar/damage atau death), lalu ketik `/atm`.
  2. **Pingsan saat Bank sedang terbuka:** Pulihkan (`/revive`), buka `/atm` dan biarkan panel terbuka, lalu buat karakter menjadi pingsan (mis. `/setneeds <ID> 0 0 0` dan tunggu tick atau serang hingga knockdown).
- **Hasil Diharapkan:**
  - Langkah 1: `/atm` ditolak dengan pesan *"Tidak dapat menggunakan ATM saat sedang pingsan."*
  - Langkah 2: Saat `Needs_SetKnockdown(..., true)` terpanggil, UI Bank langsung tertutup otomatis (`Bank_Close`); event transaksi apa pun yang masih terkirim ditolak server.
- **Query Verifikasi:**
  ```sql
  SELECT id, knocked_down, cash, bank FROM characters WHERE id = <CHAR_A>;
  ```

---

### T-20 — Ganti Karakter (`/gantikarakter`) Saat Transaksi Berjalan & Pasca-Transaksi
- **Status:** `[ ]`
- **Langkah:**
  1. **Pasca-Transaksi:** Di ATM, lakukan Deposit `$500` sampai selesai, biarkan UI Bank terbuka (atau tutup), lalu ketik `/gantikarakter`.
  2. Pastikan UI Bank otomatis tertutup, masuk layar pilih karakter, lalu pilih kembali karakter yang sama.
  3. **Saat Transaksi Berjalan (`epTxBusy == true`):** (Jika diuji dengan mengetik `/gantikarakter` sesaat setelah klik transaksi / beban DB tinggi) server menolak `/gantikarakter` dengan pesan *"Tunggu transaksi keuangan Anda selesai sebelum ganti karakter."*
- **Hasil Diharapkan:**
  - Tidak ada browser Bank tertinggal di layar charselect; saat karakter dipilih kembali, saldo `cash` & `bank` dimuat segar dari DB (bukan cache memori lama).
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank, bank_account, payday_minutes, payday_accrued
    FROM characters WHERE id = <CHAR_A>;
  ```

---

### T-21 — Restart Server & Persistensi Saldo + ATM
- **Status:** `[ ]`
- **Langkah:**
  1. Catat saldo `cash`, `bank`, `payday_accrued`, dan jumlah ATM saat ini.
  2. Keluar klien, matikan `omp-server.exe` secara bersih (`exit` di konsol atau `Stop-Process`), lalu jalankan ulang `omp-server.exe`.
  3. Login ulang dengan Klien A dan Klien B, buka `/stats` dan `/atm` -> tab **Payday & Riwayat**.
- **Hasil Diharapkan:**
  - Seluruh saldo (`cash`, `bank`, `payday_accrued`), nomor rekening, 20 riwayat transaksi terakhir, dan 5 titik ATM termuat kembali **100% identik** dengan sebelum restart.
- **Query Verifikasi:**
  ```sql
  SELECT id, name, cash, bank, bank_account, payday_accrued FROM characters WHERE id IN (<CHAR_A>, <CHAR_B>);
  SELECT COUNT(*) AS atm_count FROM atms;
  ```

---

### T-22 — Perintah Admin `/setmoney` & `/givemoney` Lewat API Ekonomi
- **Status:** `[ ]`
- **Langkah:**
  1. Sebagai Admin Lv 3+, jalankan `/givemoney <ID_B> 2500`, lalu `/givemoney <ID_B> -500`.
  2. Jalankan `/setmoney <ID_B> 7000`.
- **Hasil Diharapkan:**
  - Saldo tunai Klien B di DB, HUD GTA, dan HUD CEF langsung diperbarui dari `SELECT` pasca-commit.
  - Klien B mendapat toast HUD `Penyesuaian Admin`.
  - Setiap perintah menulis tepat 1 baris `bank_transactions(tx_type='admin_adjust', wallet='cash', owner_char_id=<CHAR_B>)` dan 1 baris `audit_logs(category='admin', action='givemoney'/'setmoney')`.
- **Query Verifikasi:**
  ```sql
  SELECT id, cash, bank FROM characters WHERE id = <CHAR_B>;
  SELECT id, tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, balance_after, counterparty_name, note
    FROM bank_transactions WHERE owner_char_id = <CHAR_B> AND tx_type = 'admin_adjust' ORDER BY id DESC LIMIT 5;
  SELECT id, category, action, actor_char_id, target_char_id, summary
    FROM audit_logs WHERE category = 'admin' AND action IN ('setmoney', 'givemoney') ORDER BY id DESC LIMIT 5;
  ```

---

### T-23 — Verifikasi Hak Akses `sampuser` Tidak Bisa DDL
- **Status:** `[ ]`
- **Langkah:**
  1. Login ke MariaDB sebagai **`sampuser`** (bukan `root`).
  2. Jalankan ketiga pernyataan DDL berikut secara berurutan:
     ```sql
     CREATE TABLE _test_ddl_should_fail (id INT);
     ALTER TABLE atms ADD COLUMN _test_col INT;
     DROP TABLE bank_transactions;
     ```
- **Hasil Diharapkan:**
  - Ketiga perintah **WAJIB GAGAL** dengan `ERROR 1142 (42000): CREATE/ALTER/DROP command denied to user 'sampuser'@...`.
  - Konfirmasi `SHOW GRANTS FOR CURRENT_USER();` hanya memiliki `SELECT, INSERT, UPDATE, DELETE, CREATE TEMPORARY TABLES, LOCK TABLES`.

---

## 3. Ringkasan Ceklis Cepat

- `[ ]` T-01 Deposit valid
- `[ ]` T-02 Deposit invalid (anti-bug lama)
- `[ ]` T-03 Withdraw valid
- `[ ]` T-04 Withdraw invalid (anti-bug lama)
- `[ ]` T-05 Transfer 2 langkah online & offline
- `[ ]` T-06 Transfer lookup invalid
- `[ ]` T-07 Spam klik & double spend
- `[ ]` T-08 Dua klien transfer bersamaan `A -> B` dan `B -> A`
- `[ ]` T-09 Disconnect tengah transaksi & UI Bank terbuka
- `[ ]` T-10 Payday akumulasi (`/payday`, `/paydaynow`) & klaim 2×
- `[ ]` T-11 Jarak ATM `> 2.5m`, interior/VW berbeda, bypass event CEF
- `[ ]` T-12 SQL Injection & XSS pada catatan/rekening
- `[ ]` T-13 Keamanan token konfirmasi transfer (TTL 30 dtk, 1× pakai, tamper, batal)
- `[ ]` T-14 Integritas `gEconDbHandle` multi-statement & 0 error log
- `[ ]` T-15 Isolasi riwayat ledger `owner_char_id` (1 baris per pemilik)
- `[ ]` T-16 Karakter baru otomatis mendapat rekening 8 digit & semua fitur bekerja
- `[ ]` T-17 `/gotoatm 1..5`, `/addatm`, `/delatm`, & hak level admin sesuai `ECONOMY.md`
- `[ ]` T-18 Toast HUD `hud:toast` & transparansi visual Bank CEF
- `[ ]` T-19 Knockdown saat membuka bank / saat UI bank terbuka
- `[ ]` T-20 `/gantikarakter` saat transaksi berjalan & pasca-transaksi
- `[ ]` T-21 Restart server -> saldo, riwayat, & ATM tetap utuh
- `[ ]` T-22 `/setmoney` & `/givemoney` melalui API ekonomi + ledger + audit
- `[ ]` T-23 `sampuser` ditolak menjalankan DDL (`CREATE`/`ALTER`/`DROP`)

---

## 4. Ceklis Rekonsiliasi Akhir (Konservasi Uang Global)

Jalankan seluruh query berikut setelah T-01 s.d. T-23 selesai. Ganti `<START_SUM_TOTAL>`, `<START_BTX_ID>`, dan `<NEW_CHARS_SEED_TOTAL>` (mis. `30000` per karakter baru yang dibuat pada T-16 karena `DEFAULT_START_CASH $5.000 + DEFAULT_START_BANK $25.000 = $30.000`; isi `0` bila tidak membuat karakter baru):

```sql
-- 1. Cek keseimbangan transfer (wajib 0: total transfer_in == total transfer_out)
SELECT COALESCE(SUM(CASE WHEN tx_type = 'transfer_in'  THEN amount ELSE 0 END), 0) AS total_xfer_in,
       COALESCE(SUM(CASE WHEN tx_type = 'transfer_out' THEN amount ELSE 0 END), 0) AS total_xfer_out,
       COALESCE(SUM(CASE WHEN tx_type = 'transfer_in'  THEN amount ELSE 0 END), 0)
     - COALESCE(SUM(CASE WHEN tx_type = 'transfer_out' THEN amount ELSE 0 END), 0) AS transfer_imbalance
  FROM bank_transactions
 WHERE id > <START_BTX_ID>;

-- 2. Hitung perubahan neto uang beredar yang SAH menurut ledger sejak <START_BTX_ID>
--    Catatan akuntansi:
--      - deposit & withdraw hanya memindah cash <-> bank (delta total = 0)
--      - transfer_out + transfer_in hanya memindah antar karakter (delta total = 0)
--      - payday menambah uang beredar (+amount)
--      - admin_adjust menambah jika to_char_id IS NOT NULL, mengurangi jika from_char_id IS NOT NULL
--      - Econ_Credit (+amount) / Econ_Charge (-amount) jika ada
SELECT COALESCE(SUM(
         CASE
           WHEN tx_type IN ('deposit', 'withdraw') THEN 0
           WHEN tx_type = 'transfer_in'  THEN  CAST(amount AS SIGNED)
           WHEN tx_type = 'transfer_out' THEN -CAST(amount AS SIGNED)
           WHEN tx_type = 'payday'       THEN  CAST(amount AS SIGNED)
           WHEN tx_type = 'admin_adjust' THEN
             CASE WHEN to_char_id IS NOT NULL THEN CAST(amount AS SIGNED) ELSE -CAST(amount AS SIGNED) END
           WHEN to_char_id IS NOT NULL AND from_char_id IS NULL THEN  CAST(amount AS SIGNED)
           WHEN from_char_id IS NOT NULL AND to_char_id IS NULL THEN -CAST(amount AS SIGNED)
           ELSE 0
         END
       ), 0) AS expected_ledger_net_delta
  FROM bank_transactions
 WHERE id > <START_BTX_ID>;

-- 3. Bandingkan SUM(cash + bank) akhir vs (START_SUM_TOTAL + NEW_CHARS_SEED_TOTAL + expected_ledger_net_delta)
--    KOLOM `reconciliation_diff` WAJIB TEPAT 0!
SELECT end_tot.end_sum_total,
       <START_SUM_TOTAL> AS start_sum_total,
       <NEW_CHARS_SEED_TOTAL> AS new_chars_seed_total,
       led.expected_ledger_net_delta,
       (end_tot.end_sum_total - <START_SUM_TOTAL> - <NEW_CHARS_SEED_TOTAL> - led.expected_ledger_net_delta) AS reconciliation_diff
  FROM (SELECT COALESCE(SUM(cash + bank), 0) AS end_sum_total FROM characters) AS end_tot
  CROSS JOIN (
    SELECT COALESCE(SUM(
             CASE
               WHEN tx_type IN ('deposit', 'withdraw') THEN 0
               WHEN tx_type = 'transfer_in'  THEN  CAST(amount AS SIGNED)
               WHEN tx_type = 'transfer_out' THEN -CAST(amount AS SIGNED)
               WHEN tx_type = 'payday'       THEN  CAST(amount AS SIGNED)
               WHEN tx_type = 'admin_adjust' THEN
                 CASE WHEN to_char_id IS NOT NULL THEN CAST(amount AS SIGNED) ELSE -CAST(amount AS SIGNED) END
               WHEN to_char_id IS NOT NULL AND from_char_id IS NULL THEN  CAST(amount AS SIGNED)
               WHEN from_char_id IS NOT NULL AND to_char_id IS NULL THEN -CAST(amount AS SIGNED)
               ELSE 0
             END
           ), 0) AS expected_ledger_net_delta
      FROM bank_transactions
     WHERE id > <START_BTX_ID>
  ) AS led;

-- 4. Pastikan saldo bank terakhir di ledger tiap karakter yang bertransaksi cocok dengan characters.bank
SELECT c.id, c.name, c.bank AS current_bank, b.balance_after AS last_ledger_bank,
       (c.bank - b.balance_after) AS bank_diff
  FROM characters c
  JOIN (
    SELECT t1.owner_char_id, t1.balance_after
      FROM bank_transactions t1
      JOIN (
        SELECT owner_char_id, MAX(id) AS max_id
          FROM bank_transactions
         WHERE wallet = 'bank'
         GROUP BY owner_char_id
      ) t2 ON t1.id = t2.max_id
  ) b ON b.owner_char_id = c.id;
```

- `[ ]` `transfer_imbalance` = **`0`**
- `[ ]` `reconciliation_diff` = **`0`**
- `[ ]` `bank_diff` = **`0`** untuk seluruh karakter
- `[ ]` `server/logs/errors.log` bersih (0 error) dan `omp-server.exe` berhenti bersih tanpa proses tersisa
