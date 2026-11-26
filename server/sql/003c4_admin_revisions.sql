-- Migrasi 003c4 (Revisi Pasca-Irisan 5) — Chat 2 Arah Tiket (`admin_report_messages`) & Slot Karakter Default 1
-- Target: MariaDB 10.4+ (database samp_cef_rp, InnoDB, utf8mb4_unicode_ci)
-- Sifat : IDEMPOTENT (aman dijalankan dua kali berturut-turut dengan SOURCE sebagai root)
--
-- URUTAN DEPLOY WAJIB:
--   1. Backup database terlebih dahulu ke luar repositori (mis. D:\DB_BACKUPS).
--   2. Jalankan file ini sebagai root via client mysql dengan perintah SOURCE (BUKAN pipa PowerShell),
--      jalankan DUA KALI untuk memastikan idempoten.
--   3. Verifikasi tabel `admin_report_messages`, 2 FK = RESTRICT, total 7 trigger aktif pada 6 tabel
--      terlindungi, serta default `users.max_chars = 1`.
--   4. Laporkan hasil verifikasi sebelum kode Pawn/UI revisi 10 poin ditulis & di-build.
--
-- JANGAN menjalankan file ini melalui akun aplikasi `sampuser` (tanpa hak DDL/TRIGGER).
-- JANGAN mengedit file migrasi lama (001, 002, 003a, 003c1, 003c2, 003c3).

-- ============================================================================
-- 1. Indeks percepatan pemeriksaan timeout tiket terbuka (`admin_reports`)
-- ============================================================================
ALTER TABLE admin_reports
    ADD INDEX IF NOT EXISTS idx_reports_open_created (status, created_at);

-- ============================================================================
-- 2. Tabel `admin_report_messages` (chat langsung Player <-> Admin per tiket)
--    Seluruh FK memakai ON DELETE RESTRICT ON UPDATE RESTRICT + trigger BEFORE DELETE.
-- ============================================================================
CREATE TABLE IF NOT EXISTS admin_report_messages (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    report_id INT UNSIGNED NOT NULL,
    sender_user_id INT UNSIGNED NOT NULL,
    sender_name VARCHAR(24) NOT NULL,
    sender_is_admin TINYINT UNSIGNED NOT NULL DEFAULT 0,
    message VARCHAR(255) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_repmsg_report_id (report_id, id),
    KEY idx_repmsg_sender (sender_user_id),
    CONSTRAINT fk_repmsg_report
        FOREIGN KEY (report_id) REFERENCES admin_reports (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_repmsg_user
        FOREIGN KEY (sender_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TRIGGER IF EXISTS trg_admin_report_messages_no_delete;
CREATE TRIGGER trg_admin_report_messages_no_delete
BEFORE DELETE ON admin_report_messages
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'admin_report_messages tidak boleh dihapus (jejak komunikasi tiket bersifat permanen)';

-- ============================================================================
-- 3. Default `users.max_chars = 1` untuk pemain biasa (Poin #8)
--    Akun baru default 1 karakter; akun lama role=0 yang baru memiliki <= 1 karakter
--    juga disesuaikan menjadi max_chars = 1 (kecuali admin/izin khusus via /setcharslot).
-- ============================================================================
ALTER TABLE users
    MODIFY COLUMN max_chars TINYINT UNSIGNED NOT NULL DEFAULT 1;

UPDATE users u
   SET u.max_chars = 1
 WHERE u.role = 0
   AND u.max_chars > 1
   AND (SELECT COUNT(*) FROM characters c WHERE c.user_id = u.id) <= 1;

-- ============================================================================
-- 4. Query Verifikasi Pasca-Migrasi (read-only)
-- ============================================================================
SELECT TABLE_NAME, ENGINE, TABLE_COLLATION
  FROM INFORMATION_SCHEMA.TABLES
 WHERE TABLE_SCHEMA = DATABASE()
   AND TABLE_NAME = 'admin_report_messages';

SHOW COLUMNS FROM users WHERE Field = 'max_chars';

SELECT CONSTRAINT_NAME, TABLE_NAME, REFERENCED_TABLE_NAME, UPDATE_RULE, DELETE_RULE
  FROM INFORMATION_SCHEMA.REFERENTIAL_CONSTRAINTS
 WHERE CONSTRAINT_SCHEMA = DATABASE()
   AND TABLE_NAME = 'admin_report_messages'
 ORDER BY CONSTRAINT_NAME ASC;

SELECT TRIGGER_NAME, EVENT_MANIPULATION, EVENT_OBJECT_TABLE, ACTION_TIMING
  FROM INFORMATION_SCHEMA.TRIGGERS
 WHERE TRIGGER_SCHEMA = DATABASE()
   AND EVENT_OBJECT_TABLE IN ('audit_logs', 'bans', 'player_warns', 'player_notes', 'admin_reports', 'admin_report_messages')
 ORDER BY EVENT_OBJECT_TABLE ASC, TRIGGER_NAME ASC;
