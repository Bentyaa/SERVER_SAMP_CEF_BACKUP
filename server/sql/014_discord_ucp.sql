-- Migrasi 014 — Integrasi Discord UCP, Status Online Karakter & Antrean Log Discord (Fase 1)
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- Tujuan:
--   1. Menyiapkan kolom Discord UCP & reset sandi aman (bcrypt) pada `users`.
--   2. Menambahkan `characters.is_online` untuk mencegah data race perintah admin Bot Discord.
--   3. Menyediakan `discord_log_queue` sebagai pengganti plugin `discord-connector` lama (bebas crash/blocking).

-- 1. Perluas tabel `users` untuk Discord UCP & Reset Sandi Aman
ALTER TABLE users
    ADD COLUMN IF NOT EXISTS discord_id VARCHAR(32) NULL DEFAULT NULL AFTER last_login_at,
    ADD COLUMN IF NOT EXISTS verify_code VARCHAR(12) NULL DEFAULT NULL AFTER discord_id,
    ADD COLUMN IF NOT EXISTS discord_verified TINYINT(1) NOT NULL DEFAULT 0 AFTER verify_code,
    ADD COLUMN IF NOT EXISTS reset_code VARCHAR(12) NULL DEFAULT NULL AFTER discord_verified,
    ADD COLUMN IF NOT EXISTS reset_expires_at DATETIME NULL DEFAULT NULL AFTER reset_code;

-- Normalisasi string kosong ke NULL sebelum memasang UNIQUE index agar aman untuk akun eksisting
UPDATE users SET discord_id = NULL WHERE discord_id = '';

ALTER TABLE users
    ADD UNIQUE KEY IF NOT EXISTS uq_users_discord_id (discord_id);

-- 2. Tambah kolom status online real-time pada `characters`
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS is_online TINYINT(1) NOT NULL DEFAULT 0 AFTER updated_at;

ALTER TABLE characters
    ADD KEY IF NOT EXISTS idx_characters_is_online (is_online);

-- Pastikan seluruh karakter berada pada status offline bersih saat migrasi diterapkan
UPDATE characters SET is_online = 0 WHERE is_online <> 0;

-- 3. Antrean Log Discord Asinkron (`discord_log_queue` -> dikonsumsi Bot Discord v2)
CREATE TABLE IF NOT EXISTS discord_log_queue (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    channel_key VARCHAR(32) NOT NULL,
    title VARCHAR(96) NOT NULL,
    body TEXT NOT NULL,
    color_hex VARCHAR(16) NOT NULL DEFAULT '#38BDF8',
    actor_user_id INT UNSIGNED NULL DEFAULT NULL,
    actor_char_id INT UNSIGNED NULL DEFAULT NULL,
    status ENUM('pending','sent','failed') NOT NULL DEFAULT 'pending',
    attempts TINYINT UNSIGNED NOT NULL DEFAULT 0,
    last_error VARCHAR(160) NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    sent_at DATETIME NULL DEFAULT NULL,
    PRIMARY KEY (id),
    KEY idx_dlog_status_created (status, created_at),
    KEY idx_dlog_channel (channel_key, created_at),
    CONSTRAINT fk_dlog_actor_user FOREIGN KEY (actor_user_id) REFERENCES users (id) ON DELETE SET NULL,
    CONSTRAINT fk_dlog_actor_char FOREIGN KEY (actor_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
