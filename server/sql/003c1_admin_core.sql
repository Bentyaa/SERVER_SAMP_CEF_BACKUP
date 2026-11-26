-- Migrasi 003c1 (Irisan 1 Sistem Admin) — Fondasi Rank, Audit Append-Only & FK RESTRICT
-- Target: MariaDB 10.4+ (database samp_cef_rp, InnoDB, utf8mb4_unicode_ci)
-- Sifat : IDEMPOTENT (aman dijalankan dua kali berturut-turut dengan SOURCE sebagai root)
--
-- URUTAN DEPLOY WAJIB:
--   1. Backup database terlebih dahulu ke luar repositori (mis. D:\DB_BACKUPS).
--   2. Jalankan file ini sebagai root via client mysql dengan perintah SOURCE (BUKAN pipa PowerShell),
--      jalankan DUA KALI untuk memastikan idempoten.
--   3. Jalankan bootstrap Owner secara manual (lihat bagian 6 di bawah — TIDAK dieksekusi otomatis).
--   4. Periksa hasil verifikasi tabel, indeks, FK RESTRICT, dan trigger sebelum build kode Irisan 1.
--
-- JANGAN menjalankan file ini melalui akun aplikasi `sampuser` (tanpa hak DDL/TRIGGER).

-- ============================================================================
-- 1. Inspeksi Pra-Migrasi (read-only — memeriksa nilai users.role yang ada)
-- ============================================================================
SELECT id, username, role
  FROM users
 ORDER BY role DESC, id ASC;

SELECT COUNT(*) AS invalid_role_gt5_count
  FROM users
 WHERE role > 5;

-- ============================================================================
-- 2. Tabel Referensi Rank Admin (`admin_ranks`, level 0..5) + Seed Idempoten
-- ============================================================================
CREATE TABLE IF NOT EXISTS admin_ranks (
    level TINYINT UNSIGNED NOT NULL,
    code VARCHAR(24) NOT NULL,
    display_name VARCHAR(32) NOT NULL,
    color_hex CHAR(7) NOT NULL,
    max_ban_minutes INT UNSIGNED NOT NULL DEFAULT 0,
    can_perm_ban TINYINT UNSIGNED NOT NULL DEFAULT 0,
    can_open_panel TINYINT UNSIGNED NOT NULL DEFAULT 0,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (level),
    UNIQUE KEY uq_admin_ranks_code (code)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Batas durasi ban:
--   Lv 0 (Pemain) & Lv 1 (Helper) : 0 menit (tidak boleh ban)
--   Lv 2 (Moderator)              : 1440 menit (maks 24 jam)
--   Lv 3 (Senior Admin)           : 20160 menit (maks 14 hari)
--   Lv 4 (Head Admin) & Lv 5      : permanen diizinkan (can_perm_ban = 1)
INSERT INTO admin_ranks (level, code, display_name, color_hex, max_ban_minutes, can_perm_ban, can_open_panel) VALUES
    (0, 'player',       'Pemain',       '#94A3B8',          0, 0, 0),
    (1, 'helper',       'Helper',       '#38BDF8',          0, 0, 1),
    (2, 'moderator',    'Moderator',    '#22C55E',       1440, 0, 1),
    (3, 'senior_admin', 'Senior Admin', '#F59E0B',      20160, 0, 1),
    (4, 'head_admin',   'Head Admin',   '#FB7185', 4294967295, 1, 1),
    (5, 'owner',        'Owner',        '#EAB308', 4294967295, 1, 1)
ON DUPLICATE KEY UPDATE
    code            = VALUES(code),
    display_name    = VALUES(display_name),
    color_hex       = VALUES(color_hex),
    max_ban_minutes = VALUES(max_ban_minutes),
    can_perm_ban    = VALUES(can_perm_ban),
    can_open_panel  = VALUES(can_open_panel);

-- ============================================================================
-- 3. Perluasan Tabel `users` (kolom admin_hidden + indeks role)
-- ============================================================================
ALTER TABLE users
    ADD COLUMN IF NOT EXISTS admin_hidden TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER role,
    ADD INDEX IF NOT EXISTS idx_users_role (role);

-- ============================================================================
-- 4. Indeks & Trigger Append-Only pada `audit_logs`
--    MariaDB menolak UPDATE dan DELETE secara keras (SQLSTATE 45000).
--    Untuk pembersihan log lama, lihat prosedur maintenance root di docs/port/ADMIN.md.
-- ============================================================================
ALTER TABLE audit_logs
    ADD INDEX IF NOT EXISTS idx_audit_cat_id (category, id),
    ADD INDEX IF NOT EXISTS idx_audit_action_id (action, id);

DROP TRIGGER IF EXISTS trg_audit_logs_no_update;
CREATE TRIGGER trg_audit_logs_no_update
BEFORE UPDATE ON audit_logs
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'audit_logs bersifat append-only (UPDATE ditolak)';

DROP TRIGGER IF EXISTS trg_audit_logs_no_delete;
CREATE TRIGGER trg_audit_logs_no_delete
BEFORE DELETE ON audit_logs
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'audit_logs bersifat append-only (DELETE ditolak)';

-- ============================================================================
-- 5. Perbaikan FK `bans` dari 002_m1_core_rp.sql (SET NULL -> RESTRICT)
--    Di MariaDB/InnoDB, ON DELETE SET NULL / CASCADE TIDAK mengaktifkan trigger.
--    Mengubah fk_bans_user & fk_bans_admin menjadi ON DELETE RESTRICT ON UPDATE RESTRICT
--    melalui migrasi (tanpa mengubah file lama 002_m1_core_rp.sql) melindungi integritas
--    jejak ban dari kaskade penghapusan akun.
-- ============================================================================
ALTER TABLE bans
    ADD INDEX IF NOT EXISTS idx_bans_admin_user (admin_user_id);

ALTER TABLE bans
    DROP FOREIGN KEY IF EXISTS fk_bans_user,
    DROP FOREIGN KEY IF EXISTS fk_bans_admin;

ALTER TABLE bans
    ADD CONSTRAINT fk_bans_user
        FOREIGN KEY (user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    ADD CONSTRAINT fk_bans_admin
        FOREIGN KEY (admin_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT;

-- ============================================================================
-- 6. BOOTSTRAP OWNER (MANUAL OLEH PEMILIK — TIDAK DIEKSEKUSI OTOMATIS)
--    Setelah memeriksa hasil SELECT pada bagian 1, jalankan secara manual sebagai root
--    dengan mengganti <ID> ke ID akun pemilik yang sah:
--
--      UPDATE users SET role = 5 WHERE id = <ID> LIMIT 1;
--      SELECT id, username, role FROM users WHERE role = 5;
--
--    CATATAN KEAMANAN:
--      - Jalur utama Owner adalah akun DB `users.role = 5` (login terenkripsi bcrypt/argon).
--      - RCON hanya jalur darurat host; `rcon_password` server baru harus kuat, unik,
--        dan disimpan di luar repositori Git.
-- ============================================================================

-- ============================================================================
-- 7. Query Verifikasi Pasca-Migrasi (read-only)
-- ============================================================================
SELECT level, code, display_name, max_ban_minutes, can_perm_ban, can_open_panel
  FROM admin_ranks
 ORDER BY level ASC;

SHOW COLUMNS FROM users LIKE 'admin_hidden';
SHOW INDEX FROM users WHERE Key_name = 'idx_users_role';
SHOW INDEX FROM audit_logs WHERE Key_name IN ('idx_audit_cat_id', 'idx_audit_action_id');

SELECT CONSTRAINT_NAME, TABLE_NAME, REFERENCED_TABLE_NAME, UPDATE_RULE, DELETE_RULE
  FROM INFORMATION_SCHEMA.REFERENTIAL_CONSTRAINTS
 WHERE CONSTRAINT_SCHEMA = DATABASE()
   AND TABLE_NAME = 'bans'
 ORDER BY CONSTRAINT_NAME ASC;

SELECT TRIGGER_NAME, EVENT_MANIPULATION, EVENT_OBJECT_TABLE, ACTION_TIMING
  FROM INFORMATION_SCHEMA.TRIGGERS
 WHERE TRIGGER_SCHEMA = DATABASE()
   AND EVENT_OBJECT_TABLE = 'audit_logs'
 ORDER BY TRIGGER_NAME ASC;

SELECT id, username, role
  FROM users
 WHERE role > 0
 ORDER BY role DESC, id ASC;
