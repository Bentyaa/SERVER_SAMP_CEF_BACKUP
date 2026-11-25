-- Migrasi 002 (Fase M1) — Pondasi Roleplay Inti, Multi-Karakter, Kebutuhan Hidup, Ban & Audit Log
-- Jalankan SETELAH server/sql/001_init.sql pada database samp_cef_rp (MySQL 8.x / MariaDB 10.x-11.x):
--   USE samp_cef_rp;
--   SOURCE server/sql/002_m1_core_rp.sql;

-- 1. Perluas tabel akun `users` (role admin, batas slot karakter, tautan Discord opsional)
ALTER TABLE users
    ADD COLUMN role TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER password_hash,
    ADD COLUMN max_chars TINYINT UNSIGNED NOT NULL DEFAULT 3 AFTER role,
    ADD COLUMN discord_id VARCHAR(32) NULL DEFAULT NULL AFTER max_chars;

-- 2. Ubah `characters` dari 1:1 menjadi 1:N (multi-karakter) dan tambah atribut RP Fase M1
ALTER TABLE characters
    ADD KEY idx_characters_user (user_id),
    DROP INDEX uq_characters_user,
    ADD UNIQUE KEY uq_characters_name (name),
    ADD COLUMN gender TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER name,
    ADD COLUMN birthdate VARCHAR(16) NOT NULL DEFAULT '1998-01-01' AFTER gender,
    ADD COLUMN origin VARCHAR(48) NOT NULL DEFAULT 'Los Santos' AFTER birthdate,
    ADD COLUMN hunger TINYINT UNSIGNED NOT NULL DEFAULT 100 AFTER armour,
    ADD COLUMN thirst TINYINT UNSIGNED NOT NULL DEFAULT 100 AFTER hunger,
    ADD COLUMN stress TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER thirst,
    ADD COLUMN knocked_down TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER stress,
    ADD COLUMN level SMALLINT UNSIGNED NOT NULL DEFAULT 1 AFTER knocked_down,
    ADD COLUMN playtime_sec INT UNSIGNED NOT NULL DEFAULT 0 AFTER level,
    ADD COLUMN bank_account VARCHAR(16) NULL DEFAULT NULL AFTER bank,
    ADD COLUMN phone_number VARCHAR(16) NULL DEFAULT NULL AFTER bank_account,
    ADD COLUMN faction_id SMALLINT UNSIGNED NOT NULL DEFAULT 0 AFTER playtime_sec,
    ADD COLUMN faction_rank TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER faction_id,
    ADD COLUMN job_id SMALLINT UNSIGNED NOT NULL DEFAULT 0 AFTER faction_rank,
    ADD COLUMN jail_until INT UNSIGNED NOT NULL DEFAULT 0 AFTER job_id,
    ADD COLUMN created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP AFTER virtual_world;

-- 3. Tambah efek kebutuhan hidup pada katalog `items` agar makanan/minuman mengisi hunger/thirst
ALTER TABLE items
    ADD COLUMN hunger_amount FLOAT NOT NULL DEFAULT 0.0 AFTER armour_amount,
    ADD COLUMN thirst_amount FLOAT NOT NULL DEFAULT 0.0 AFTER hunger_amount,
    ADD COLUMN stress_relief FLOAT NOT NULL DEFAULT 0.0 AFTER thirst_amount;

UPDATE items SET heal_amount = 5.0,  hunger_amount = 0.0,  thirst_amount = 35.0, stress_relief = 5.0  WHERE code = 'water_bottle';
UPDATE items SET heal_amount = 10.0, hunger_amount = 40.0, thirst_amount = 0.0,  stress_relief = 5.0  WHERE code = 'fried_rice';
UPDATE items SET heal_amount = 50.0, hunger_amount = 0.0,  thirst_amount = 0.0,  stress_relief = 0.0  WHERE code = 'medkit';
UPDATE items SET heal_amount = 0.0,  hunger_amount = 0.0,  thirst_amount = 0.0,  stress_relief = 0.0  WHERE code = 'kevlar_vest';

-- 4. Tabel `bans` (moderasi akun & IP, mendukung ban sementara dan permanen)
CREATE TABLE IF NOT EXISTS bans (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id INT UNSIGNED NULL DEFAULT NULL,
    username VARCHAR(24) NOT NULL,
    ip VARCHAR(45) NULL DEFAULT NULL,
    admin_user_id INT UNSIGNED NULL DEFAULT NULL,
    admin_name VARCHAR(24) NOT NULL,
    reason VARCHAR(160) NOT NULL,
    expires_at TIMESTAMP NULL DEFAULT NULL,
    active TINYINT UNSIGNED NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_bans_user_active (user_id, active),
    KEY idx_bans_username_active (username, active),
    KEY idx_bans_ip_active (ip, active),
    CONSTRAINT fk_bans_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE SET NULL,
    CONSTRAINT fk_bans_admin FOREIGN KEY (admin_user_id) REFERENCES users (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Tabel `audit_logs` terpadu (menggantikan belasan tabel log terpisah; tanpa mencatat password)
CREATE TABLE IF NOT EXISTS audit_logs (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    category VARCHAR(24) NOT NULL,
    action VARCHAR(48) NOT NULL,
    actor_user_id INT UNSIGNED NULL DEFAULT NULL,
    actor_char_id INT UNSIGNED NULL DEFAULT NULL,
    target_user_id INT UNSIGNED NULL DEFAULT NULL,
    target_char_id INT UNSIGNED NULL DEFAULT NULL,
    summary VARCHAR(255) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_audit_category_time (category, created_at),
    KEY idx_audit_actor (actor_user_id),
    KEY idx_audit_target (target_user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
