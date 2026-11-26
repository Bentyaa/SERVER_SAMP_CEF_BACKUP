-- Migrasi 003c3 (Irisan 5 Sistem Admin) — Tiket Report & Ask (`admin_reports`) & Trigger
-- Target: MariaDB 10.4+ (database samp_cef_rp, InnoDB, utf8mb4_unicode_ci)
-- Sifat : IDEMPOTENT (aman dijalankan dua kali berturut-turut dengan SOURCE sebagai root)
--
-- URUTAN DEPLOY WAJIB:
--   1. Backup database terlebih dahulu ke luar repositori (mis. D:\DB_BACKUPS).
--   2. Jalankan file ini sebagai root via client mysql dengan perintah SOURCE (BUKAN pipa PowerShell),
--      jalankan DUA KALI untuk memastikan idempoten.
--   3. Verifikasi tabel `admin_reports`, seluruh 4 FK = RESTRICT, dan 6 trigger aktif pada 5 tabel
--      terlindungi (plus uji tolak DELETE pada `admin_reports` oleh `sampuser` -> ERROR 1644).
--   4. Laporkan hasil verifikasi sebelum kode Pawn/UI Irisan 5 ditulis & di-build.
--
-- JANGAN menjalankan file ini melalui akun aplikasi `sampuser` (tanpa hak DDL/TRIGGER).
-- JANGAN mengedit file migrasi lama (001, 002, 003a, 003c1, 003c2).

-- ============================================================================
-- 1. Tabel `admin_reports` (antrean persisten /report & /ask + soft-close)
--    Seluruh 4 FK memakai ON DELETE RESTRICT ON UPDATE RESTRICT agar kaskade FK
--    tidak pernah melewati trigger BEFORE DELETE.
-- ============================================================================
CREATE TABLE IF NOT EXISTS admin_reports (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    kind ENUM('report', 'ask') NOT NULL DEFAULT 'report',
    reporter_user_id INT UNSIGNED NOT NULL,
    reporter_char_id INT UNSIGNED NOT NULL,
    reporter_name VARCHAR(24) NOT NULL,
    target_char_id INT UNSIGNED NULL DEFAULT NULL,
    target_name VARCHAR(24) NULL DEFAULT NULL,
    message VARCHAR(255) NOT NULL,
    status ENUM('open', 'claimed', 'resolved', 'dismissed') NOT NULL DEFAULT 'open',
    handled_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    handled_by_name VARCHAR(24) NULL DEFAULT NULL,
    resolution_note VARCHAR(255) NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    closed_at DATETIME NULL DEFAULT NULL,
    PRIMARY KEY (id),
    KEY idx_reports_status_kind_id (status, kind, id),
    KEY idx_reports_reporter_user (reporter_user_id, status),
    KEY idx_reports_reporter_char (reporter_char_id),
    KEY idx_reports_target_char (target_char_id),
    KEY idx_reports_handled_by (handled_by_user_id),
    CONSTRAINT fk_reports_reporter_user
        FOREIGN KEY (reporter_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_reports_reporter_char
        FOREIGN KEY (reporter_char_id) REFERENCES characters (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_reports_target_char
        FOREIGN KEY (target_char_id) REFERENCES characters (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_reports_handled_by
        FOREIGN KEY (handled_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- ============================================================================
-- 2. Trigger Anti-Hapus (`BEFORE DELETE`) pada `admin_reports`
--    Penutupan/pembersihan tiket (/ar, /ans, /clearreports, /clearask) wajib
--    memakai UPDATE status='resolved' atau 'dismissed' dengan closed_at=NOW().
-- ============================================================================
DROP TRIGGER IF EXISTS trg_admin_reports_no_delete;
CREATE TRIGGER trg_admin_reports_no_delete
BEFORE DELETE ON admin_reports
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'admin_reports tidak boleh dihapus (gunakan UPDATE status=resolved/dismissed)';

-- ============================================================================
-- 3. Query Verifikasi Pasca-Migrasi (read-only)
-- ============================================================================
SELECT TABLE_NAME, ENGINE, TABLE_COLLATION
  FROM INFORMATION_SCHEMA.TABLES
 WHERE TABLE_SCHEMA = DATABASE()
   AND TABLE_NAME = 'admin_reports';

SHOW COLUMNS FROM admin_reports;

SELECT CONSTRAINT_NAME, TABLE_NAME, REFERENCED_TABLE_NAME, UPDATE_RULE, DELETE_RULE
  FROM INFORMATION_SCHEMA.REFERENTIAL_CONSTRAINTS
 WHERE CONSTRAINT_SCHEMA = DATABASE()
   AND TABLE_NAME = 'admin_reports'
 ORDER BY CONSTRAINT_NAME ASC;

SELECT TRIGGER_NAME, EVENT_MANIPULATION, EVENT_OBJECT_TABLE, ACTION_TIMING
  FROM INFORMATION_SCHEMA.TRIGGERS
 WHERE TRIGGER_SCHEMA = DATABASE()
   AND EVENT_OBJECT_TABLE IN ('audit_logs', 'bans', 'player_warns', 'player_notes', 'admin_reports')
 ORDER BY EVENT_OBJECT_TABLE ASC, TRIGGER_NAME ASC;
