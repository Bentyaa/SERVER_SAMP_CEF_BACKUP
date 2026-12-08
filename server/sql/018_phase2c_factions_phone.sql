-- Migrasi 018 — Fase 2C: Multi-Gang RedMoney, GoPay, Dokumen Resmi (SKCK/SKS/GunLic/KTA),
--               Kontak Smartphone Lanjutan (Blokir & Unread), dan Riwayat Siaran Kriminal MDC.
-- 100% InnoDB, utf8mb4_unicode_ci, idempoten (ADD COLUMN IF NOT EXISTS / CREATE TABLE IF NOT EXISTS).
-- Aman dijalankan berulang oleh user `root` MariaDB pada database target.

-- 1. Kolom Uang Kotor (`red_money`), Saldo `gopay_balance`, & Lisensi Resmi pada `characters`
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS red_money INT UNSIGNED NOT NULL DEFAULT 0 AFTER bank,
    ADD COLUMN IF NOT EXISTS gopay_balance INT UNSIGNED NOT NULL DEFAULT 0 AFTER red_money,
    ADD COLUMN IF NOT EXISTS has_skck TINYINT(1) NOT NULL DEFAULT 0 AFTER has_bpjs,
    ADD COLUMN IF NOT EXISTS skck_expires_at DATETIME NULL DEFAULT NULL AFTER has_skck,
    ADD COLUMN IF NOT EXISTS has_sks TINYINT(1) NOT NULL DEFAULT 0 AFTER skck_expires_at,
    ADD COLUMN IF NOT EXISTS sks_expires_at DATETIME NULL DEFAULT NULL AFTER has_sks,
    ADD COLUMN IF NOT EXISTS has_gunlic TINYINT(1) NOT NULL DEFAULT 0 AFTER sks_expires_at,
    ADD COLUMN IF NOT EXISTS gunlic_expires_at DATETIME NULL DEFAULT NULL AFTER has_gunlic;

-- 2. Klasifikasi Jenis Dokumen, Status Cabut & Masa Berlaku pada `player_documents`
ALTER TABLE player_documents
    ADD COLUMN IF NOT EXISTS doc_type VARCHAR(24) NOT NULL DEFAULT 'citizen' AFTER owner_char_id,
    ADD COLUMN IF NOT EXISTS status ENUM('active','revoked') NOT NULL DEFAULT 'active' AFTER signature,
    ADD COLUMN IF NOT EXISTS expires_at DATETIME NULL DEFAULT NULL AFTER status;

ALTER TABLE player_documents
    ADD KEY IF NOT EXISTS idx_pdocs_owner_type (owner_char_id, doc_type, status);

-- 3. Blokir Kontak & Hitungan Pesan Belum Dibaca pada `phone_contacts`
ALTER TABLE phone_contacts
    ADD COLUMN IF NOT EXISTS is_blocked TINYINT(1) NOT NULL DEFAULT 0 AFTER contact_number,
    ADD COLUMN IF NOT EXISTS unread_count SMALLINT UNSIGNED NOT NULL DEFAULT 0 AFTER is_blocked;

-- 4. Riwayat Siaran Kriminal Internal MDC SAPD (`mdc_crime_broadcasts`)
CREATE TABLE IF NOT EXISTS mdc_crime_broadcasts (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    sender_char_id INT UNSIGNED NULL DEFAULT NULL,
    sender_name VARCHAR(32) NOT NULL,
    title VARCHAR(80) NOT NULL,
    content VARCHAR(220) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_mdc_cb_time (created_at),
    CONSTRAINT fk_mdc_cb_sender FOREIGN KEY (sender_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
