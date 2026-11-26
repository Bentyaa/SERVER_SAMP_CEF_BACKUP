-- Migrasi 003c2 (Irisan 3 Sistem Admin) — Moderasi Ban, Warn, Notes, Jail/Mute, Identifiers & Trigger
-- Target: MariaDB 10.4+ (database samp_cef_rp, InnoDB, utf8mb4_unicode_ci)
-- Sifat : IDEMPOTENT (aman dijalankan dua kali berturut-turut dengan SOURCE sebagai root)
--
-- URUTAN DEPLOY WAJIB:
--   1. Backup database terlebih dahulu ke luar repositori (mis. D:\DB_BACKUPS).
--   2. Jalankan file ini sebagai root via client mysql dengan perintah SOURCE (BUKAN pipa PowerShell),
--      jalankan DUA KALI untuk memastikan idempoten.
--   3. Verifikasi tabel, kolom, indeks, seluruh FK = RESTRICT, dan 5 trigger aktif
--      (plus uji tolak DELETE oleh sampuser -> ERROR 1644).
--   4. Laporkan hasil verifikasi sebelum kode Pawn/UI Irisan 3 ditulis & di-build.
--
-- JANGAN menjalankan file ini melalui akun aplikasi `sampuser` (tanpa hak DDL/TRIGGER).
-- JANGAN mengedit file migrasi lama (001, 002, 003a, 003c1).

-- ============================================================================
-- 1. Perluasan Tabel `users` (jejak IP & serial GPCI terakhir — akses khusus Lv 5)
--    Catatan kebijakan: IP & serial hanya sinyal investigasi tambahan, BUKAN dasar
--    ban otomatis tunggal; setiap pembacaan via /tx IDs wajib masuk audit_logs.
-- ============================================================================
ALTER TABLE users
    ADD COLUMN IF NOT EXISTS last_ip VARCHAR(45) NULL DEFAULT NULL AFTER last_login_at,
    ADD COLUMN IF NOT EXISTS last_serial VARCHAR(64) NULL DEFAULT NULL AFTER last_ip,
    ADD INDEX IF NOT EXISTS idx_users_last_ip (last_ip),
    ADD INDEX IF NOT EXISTS idx_users_last_serial (last_serial);

-- ============================================================================
-- 2. Perluasan Tabel `bans` (expires_at DATETIME, serial, kolom soft-revoke,
--    FK RESTRICT, dan trigger BEFORE DELETE)
-- ============================================================================
ALTER TABLE bans
    MODIFY COLUMN expires_at DATETIME NULL DEFAULT NULL,
    ADD COLUMN IF NOT EXISTS serial VARCHAR(64) NULL DEFAULT NULL AFTER ip,
    ADD COLUMN IF NOT EXISTS revoked_at DATETIME NULL DEFAULT NULL AFTER active,
    ADD COLUMN IF NOT EXISTS revoked_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER revoked_at,
    ADD COLUMN IF NOT EXISTS revoked_by_name VARCHAR(24) NULL DEFAULT NULL AFTER revoked_by_user_id,
    ADD COLUMN IF NOT EXISTS revoke_reason VARCHAR(160) NULL DEFAULT NULL AFTER revoked_by_name,
    ADD INDEX IF NOT EXISTS idx_bans_active_created (active, created_at),
    ADD INDEX IF NOT EXISTS idx_bans_serial_active (serial, active),
    ADD INDEX IF NOT EXISTS idx_bans_revoked_by (revoked_by_user_id);

ALTER TABLE bans
    DROP FOREIGN KEY IF EXISTS fk_bans_revoked_by;

ALTER TABLE bans
    ADD CONSTRAINT fk_bans_revoked_by
        FOREIGN KEY (revoked_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT;

DROP TRIGGER IF EXISTS trg_bans_no_delete;
CREATE TRIGGER trg_bans_no_delete
BEFORE DELETE ON bans
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'bans tidak boleh dihapus (gunakan UPDATE soft-revoke active=0)';

-- ============================================================================
-- 3. Tabel `player_warns` (riwayat peringatan persisten + soft-revoke + trigger)
--    Seluruh 4 FK memakai ON DELETE RESTRICT ON UPDATE RESTRICT agar kaskade FK
--    tidak pernah melewati trigger BEFORE DELETE.
-- ============================================================================
CREATE TABLE IF NOT EXISTS player_warns (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id INT UNSIGNED NOT NULL,
    char_id INT UNSIGNED NULL DEFAULT NULL,
    admin_user_id INT UNSIGNED NULL DEFAULT NULL,
    admin_name VARCHAR(24) NOT NULL,
    reason VARCHAR(160) NOT NULL,
    active TINYINT UNSIGNED NOT NULL DEFAULT 1,
    revoked_at DATETIME NULL DEFAULT NULL,
    revoked_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    revoked_by_name VARCHAR(24) NULL DEFAULT NULL,
    revoke_reason VARCHAR(160) NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_warns_user_active (user_id, active, id),
    KEY idx_warns_char (char_id),
    KEY idx_warns_admin (admin_user_id),
    KEY idx_warns_revoked_by (revoked_by_user_id),
    CONSTRAINT fk_warns_user
        FOREIGN KEY (user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_warns_char
        FOREIGN KEY (char_id) REFERENCES characters (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_warns_admin
        FOREIGN KEY (admin_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_warns_revoked_by
        FOREIGN KEY (revoked_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TRIGGER IF EXISTS trg_player_warns_no_delete;
CREATE TRIGGER trg_player_warns_no_delete
BEFORE DELETE ON player_warns
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'player_warns tidak boleh dihapus (gunakan UPDATE soft-revoke active=0)';

-- ============================================================================
-- 4. Tabel `player_notes` (catatan staf per akun + soft-revoke + trigger)
--    Seluruh 3 FK memakai ON DELETE RESTRICT ON UPDATE RESTRICT.
-- ============================================================================
CREATE TABLE IF NOT EXISTS player_notes (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id INT UNSIGNED NOT NULL,
    author_user_id INT UNSIGNED NULL DEFAULT NULL,
    author_name VARCHAR(24) NOT NULL,
    note VARCHAR(255) NOT NULL,
    active TINYINT UNSIGNED NOT NULL DEFAULT 1,
    revoked_at DATETIME NULL DEFAULT NULL,
    revoked_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    revoked_by_name VARCHAR(24) NULL DEFAULT NULL,
    revoke_reason VARCHAR(160) NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_notes_user_active (user_id, active, id),
    KEY idx_notes_author (author_user_id),
    KEY idx_notes_revoked_by (revoked_by_user_id),
    CONSTRAINT fk_notes_user
        FOREIGN KEY (user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_notes_author
        FOREIGN KEY (author_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    CONSTRAINT fk_notes_revoked_by
        FOREIGN KEY (revoked_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TRIGGER IF EXISTS trg_player_notes_no_delete;
CREATE TRIGGER trg_player_notes_no_delete
BEFORE DELETE ON player_notes
FOR EACH ROW
SIGNAL SQLSTATE '45000'
    SET MESSAGE_TEXT = 'player_notes tidak boleh dihapus (gunakan UPDATE soft-revoke active=0)';

-- ============================================================================
-- 5. Perluasan Tabel `characters` (Jail & Mute — Satu Sumber Waktu DB DATETIME)
--    Kolom lama `jail_until` dipertahankan untuk kompatibilitas dan disinkronkan
--    dari UNIX_TIMESTAMP(jail_expires_at) di SQL (tanpa gettime() Pawn).
-- ============================================================================
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS jail_expires_at DATETIME NULL DEFAULT NULL AFTER jail_until,
    ADD COLUMN IF NOT EXISTS jail_reason VARCHAR(160) NULL DEFAULT NULL AFTER jail_expires_at,
    ADD COLUMN IF NOT EXISTS jail_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER jail_reason,
    ADD COLUMN IF NOT EXISTS mute_expires_at DATETIME NULL DEFAULT NULL AFTER jail_by_user_id,
    ADD COLUMN IF NOT EXISTS mute_reason VARCHAR(160) NULL DEFAULT NULL AFTER mute_expires_at,
    ADD COLUMN IF NOT EXISTS mute_by_user_id INT UNSIGNED NULL DEFAULT NULL AFTER mute_reason,
    ADD INDEX IF NOT EXISTS idx_char_jail_expires (jail_expires_at),
    ADD INDEX IF NOT EXISTS idx_char_mute_expires (mute_expires_at),
    ADD INDEX IF NOT EXISTS idx_char_jail_by (jail_by_user_id),
    ADD INDEX IF NOT EXISTS idx_char_mute_by (mute_by_user_id);

ALTER TABLE characters
    DROP FOREIGN KEY IF EXISTS fk_char_jail_by,
    DROP FOREIGN KEY IF EXISTS fk_char_mute_by;

ALTER TABLE characters
    ADD CONSTRAINT fk_char_jail_by
        FOREIGN KEY (jail_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT,
    ADD CONSTRAINT fk_char_mute_by
        FOREIGN KEY (mute_by_user_id) REFERENCES users (id)
        ON DELETE RESTRICT ON UPDATE RESTRICT;

-- ============================================================================
-- 6. Query Verifikasi Pasca-Migrasi (read-only)
-- ============================================================================
SHOW COLUMNS FROM users WHERE Field IN ('last_ip', 'last_serial');
SHOW COLUMNS FROM bans WHERE Field IN ('expires_at', 'serial', 'revoked_at', 'revoked_by_user_id', 'revoked_by_name', 'revoke_reason');
SHOW COLUMNS FROM characters WHERE Field IN ('jail_expires_at', 'jail_reason', 'jail_by_user_id', 'mute_expires_at', 'mute_reason', 'mute_by_user_id');
SELECT TABLE_NAME, ENGINE, TABLE_COLLATION
  FROM INFORMATION_SCHEMA.TABLES
 WHERE TABLE_SCHEMA = DATABASE()
   AND TABLE_NAME IN ('player_warns', 'player_notes')
 ORDER BY TABLE_NAME ASC;

SELECT CONSTRAINT_NAME, TABLE_NAME, REFERENCED_TABLE_NAME, UPDATE_RULE, DELETE_RULE
  FROM INFORMATION_SCHEMA.REFERENTIAL_CONSTRAINTS
 WHERE CONSTRAINT_SCHEMA = DATABASE()
   AND TABLE_NAME IN ('bans', 'player_warns', 'player_notes', 'characters')
   AND CONSTRAINT_NAME IN (
       'fk_bans_user', 'fk_bans_admin', 'fk_bans_revoked_by',
       'fk_warns_user', 'fk_warns_char', 'fk_warns_admin', 'fk_warns_revoked_by',
       'fk_notes_user', 'fk_notes_author', 'fk_notes_revoked_by',
       'fk_char_jail_by', 'fk_char_mute_by'
   )
 ORDER BY TABLE_NAME ASC, CONSTRAINT_NAME ASC;

SELECT TRIGGER_NAME, EVENT_MANIPULATION, EVENT_OBJECT_TABLE, ACTION_TIMING
  FROM INFORMATION_SCHEMA.TRIGGERS
 WHERE TRIGGER_SCHEMA = DATABASE()
   AND EVENT_OBJECT_TABLE IN ('audit_logs', 'bans', 'player_warns', 'player_notes')
 ORDER BY EVENT_OBJECT_TABLE ASC, TRIGGER_NAME ASC;
