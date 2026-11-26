# Checklist Uji Manual In-Game — Sistem Admin (`/tx`)

> Panduan uji bertahap per irisan di branch `port-admin`. Jalankan setiap skenario secara berurutan pada server lokal setelah migrasi terkait terverifikasi.

---

## Bagian 1 — Irisan 1 (Rank, Matriks Hak, 15 Command Inti, & Transisi M1)

**Prasyarat:**
- Migrasi `server/sql/003c1_admin_core.sql` sudah dijalankan dua kali sebagai `root` dan terverifikasi.
- Minimal 3 akun uji:
  - **Akun Owner (`role = 5`)**
  - **Akun Staff Uji** (diatur bergantian ke `role = 1` Helper, `role = 2` Moderator, `role = 3` Senior Admin, `role = 4` Head Admin lewat `/makeadmin`)
  - **Akun Pemain Biasa (`role = 0`)**
- Log startup server menampilkan: `[ADMIN] Memuat 6 definisi rank dari tabel admin_ranks.`

### Daftar Kasus Uji Irisan 1

| ID | Skenario | Langkah Uji In-Game / SQL | Hasil yang Diharapkan | Status |
|---|---|---|---|---|
| **I1-01** (`A-01`) | Non-admin ditolak & `/admins` publik | Login sebagai **Lv 0**. Ketik `/ahelp`, `/aduty`, `/a tes`, `/dm 0 halo semua`, `/kick 0 alasan panjang`, `/admins`. | Semua command admin ditolak + tercatat `auth_denied` di `audit_logs`. `/admins` tetap dapat dibuka oleh Lv 0 dan menampilkan admin online (menghormati `admin_hidden`). | [ ] |
| **I1-02** (`A-02a`/`A-05`) | RCON polos ditolak pada aksi Lv 5 | Login sebagai **Lv 0**, lalu login RCON (`/rcon login ...`). Coba `/makeadmin`, `/setmoney`, `/givemoney`. | Ketiga command **ditolak** dengan pesan *"khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan"* dan tercatat `auth_denied` di `audit_logs`. | [ ] |
| **I1-03** (`A-03`) | Hierarki ketat (level rendah -> level tinggi) | Login sebagai **Helper (Lv 1)**. Coba `/kick`, `/gethere` ke **Moderator (Lv 2)** atau **Owner (Lv 5)**. | Ditolak server; target tidak terpengaruh; baris `hierarchy_denied` masuk `audit_logs`. | [ ] |
| **I1-04** (`A-04`) | Hierarki ketat (level setara -> level setara) | Login 2 akun **Moderator (Lv 2)**. Coba `/ban`, `/kick`, `/sethp`, `/setneeds` ke sesama Lv 2. | Semua ditolak ketat (`actor > target` gagal); tercatat `hierarchy_denied` di `audit_logs`. | [ ] |
| **I1-05** (`A-05`) | Eskalasi level antar-command | Sebagai **Helper (Lv 1)** coba `/sethp`, `/setneeds`, `/ban`. Sebagai **Moderator (Lv 2)** coba `/ban <target> 2hari alasan panjang sekali`. Sebagai **Senior Admin (Lv 3)** coba `/ban <target> permanen alasan panjang sekali` dan `/setmoney`. | Helper ditolak pada Lv 2+; Moderator ditolak untuk ban `> 24 jam` (hanya boleh `<= 24 jam`, mis. `2jam`, `8jam`, `1hari`); Senior Admin ditolak untuk ban `permanen` / `> 14 hari` dan ditolak pada `/setmoney`/`/givemoney`. | [ ] |
| **I1-06** (`A-08`) | Alasan wajib minimal 10 karakter | Coba `/kick <id> spam`, `/ban <id> 2jam pendek`, `/setmoney <id> 10000 uji`, `/makeadmin <id> 1 pendek`. | Semua ditolak karena alasan `< 10` karakter (atau hanya spasi); 0 perubahan DB. | [ ] |
| **I1-07** | Fitur `/aduty`, `/a`, `/dm` (`/apm`) Lv 1 | Sebagai **Helper (Lv 1)**: (a) `/aduty` -> cek label 3D `[ON DUTY - Helper]` & muncul `ON DUTY` di `/admins` -> `/aduty` lagi untuk off; (b) `/a uji chat internal`; (c) `/dm <target> Tolong perbaiki aksi roleplay Anda` (dan tes alias `/apm`), lalu ulangi dalam `< 3 detik`. | (a) Label & warna muncul/hilang bersih, nama karakter tidak rusak, `aduty_on`/`aduty_off` masuk `audit_logs`; (b) `/a` hanya diterima staff; (c) `/dm` & `/apm` tampil `[ADMIN DM]` + toast di target, masuk `audit_logs` (`admin_dm`), spam `< 3 detik` ditolak rate limit. | [ ] |
| **I1-08** (`A-13`) | `/setmoney` & `/givemoney` Lv 5 + batas nominal + konfirmasi 2 langkah + `Econ_*` | Sebagai **Owner (Lv 5)**: (a) coba `/givemoney <id> 20000000 Alasan melebihi batas` -> ditolak cap `±$10.000.000`; (b) coba `/setmoney <id> 60000000 Alasan melebihi batas` -> ditolak cap `$50.000.000`; (c) jalankan `/givemoney <id> 5000 Alasan kompensasi uji` (langkah 1 -> muncul prompt konfirmasi 30 detik), lalu ulangi persis sama (langkah 2). | Langkah 1 tidak mengubah saldo; langkah 2 berhasil lewat `Econ_AdminGiveCash`, baris `admin_adjust` tercipta di `bank_transactions`, saldo DB = HUD GTA = HUD CEF, dan `audit_logs` mencatat pelaku, target, nominal, dan alasan. Ulangi pola yang sama untuk `/setmoney`. | [ ] |
| **I1-09** | `/makeadmin` Lv 5 + konfirmasi 2 langkah + auto-cabut duty | Sebagai **Owner (Lv 5)**: (a) coba `/makeadmin <id> 5 Alasan uji owner` -> ditolak (maks level `0..4`); (b) promosikan target ke Lv 1 (2 langkah), target aktifkan `/aduty`; (c) turunkan target ke Lv 0 (2 langkah). | Saat diturunkan ke Lv 0: `users.role` jadi `0`, label 3D & status `ON DUTY` target langsung hilang otomatis, dan command admin berikutnya oleh target langsung ditolak. | [ ] |
| **I1-10** (`A-02b`/`A-02c`) | Demosi langsung lewat DB + Re-Check DB Async Lv 4+ | Owner (Lv 5) sedang online. Jalankan di MariaDB: `UPDATE users SET role = 0 WHERE id = <ID_TEST>;`. Lalu akun tersebut menjalankan `/givemoney <target> 1000 Alasan uji demosi db` (2 langkah) atau `/ban <target> permanen Alasan uji demosi db` (2 langkah). | Callback re-check DB mendeteksi `role = 0`, **menolak aksi**, menyinkronkan `pAdminLevel = 0`, mematikan `ON DUTY`, dan menulis `db_role_mismatch` ke `audit_logs`. *(Kembalikan `role = 5` setelah selesai uji!)* | [ ] |
| **I1-11** (`A-15`) | Proteksi *slot reuse* & `/ban` durasi waktu DB | (a) Arm konfirmasi `/ban <id> 2hari Alasan uji slot reuse`, lalu target disconnect & login akun lain pada slot ID yang sama sebelum konfirmasi ke-2 -> konfirmasi gagal; (b) Lakukan `/ban <id> 2jam Alasan uji ban sementara` -> cek `SELECT expires_at, TIMESTAMPDIFF(MINUTE, created_at, expires_at) FROM bans ORDER BY id DESC LIMIT 1;` -> target coba login ulang. | (a) Ditolak karena `targetCharId`/`targetUserId` berubah; (b) `expires_at` berjarak tepat `120` menit menurut jam DB, login target diblokir; tidak ada error MySQL di log. | [ ] |
| **I1-12** (`A-16`) | Uji SQL Injection pada alasan | Jalankan `/kick <id> ' OR 1=1; DROP TABLE bans; -- uji sqli`. | Tersimpan literal aman di `audit_logs`, tabel `bans` tetap utuh, 0 error SQL di log server. | [ ] |
| **I1-13** (`A-23`) | Trigger `audit_logs` & statis 0 `DELETE`/`UPDATE` | Login MariaDB sebagai `sampuser`: uji `UPDATE audit_logs SET summary='x' WHERE id=1;` dan `DELETE FROM audit_logs WHERE id=1;`. Jalankan `npm test` di folder `ui/`. | MariaDB menolak keduanya dengan `ERROR 1644 (45000)`; tes Node `admin_irisan1.test.mjs` lulus (0 `DELETE` pada 5 tabel, 0 `UPDATE audit_logs`, 0 `%s`). | [ ] |
| **I1-14** | Kompatibilitas transisi 5 command M1/Ekonomi | Uji `/gotoatm`, `/addatm`, `/delatm`, `/paydaynow`, `/beriitem` dengan level masing-masing. | Kelima command berjalan normal tanpa regresi. | [ ] |
