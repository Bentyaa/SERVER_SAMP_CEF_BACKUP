-- Migrasi 003a (Irisan 1 / Fase M2a) — Ekonomi Inti: ATM, Bank, Ledger Transaksi & Payday
-- Idempotent untuk MariaDB 10.4+ (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Jalankan backup mysqldump terlebih dahulu.
--   2. Jalankan migrasi ini secara manual sebagai root (JANGAN melalui sampuser).
--   3. Semua nilai uang bertipe INTEGER (INT / INT UNSIGNED), tanpa FLOAT/DOUBLE.
--   4. Tipe FK & kolom diverifikasi terhadap 001_init.sql & 002_m1_core_rp.sql:
--      - users.id: INT UNSIGNED (001_init.sql) -> atms.created_by_user_id INT UNSIGNED
--      - characters.id: INT UNSIGNED (001_init.sql) -> bank_transactions.{owner,from,to}_char_id INT UNSIGNED
--      - characters.cash/bank: INT (001_init.sql) -> bank_transactions.balance_after INT

-- 1. Perluas tabel `characters` untuk pelacakan payday (idempotent)
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS payday_minutes SMALLINT UNSIGNED NOT NULL DEFAULT 0 AFTER playtime_sec,
    ADD COLUMN IF NOT EXISTS payday_accrued INT UNSIGNED NOT NULL DEFAULT 0 AFTER payday_minutes;

-- 2. Backfill nomor rekening 8 digit deterministik SEBELUM menambahkan indeks UNIQUE
UPDATE characters
   SET bank_account = LPAD(10000000 + id, 8, '0')
 WHERE bank_account IS NULL OR bank_account = '';

-- 3. Tambahkan indeks UNIQUE pada nomor rekening (idempotent)
ALTER TABLE characters
    ADD UNIQUE INDEX IF NOT EXISTS uq_characters_bank_account (bank_account);

-- 4. Tabel titik ATM dinamis di dunia game
CREATE TABLE IF NOT EXISTS atms (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    label VARCHAR(48) NOT NULL DEFAULT 'ATM Kota Impian',
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_atms_world_int (virtual_world, interior),
    CONSTRAINT fk_atms_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Tabel ledger transaksi finansial (append-only; 1 baris = milik tepat 1 owner_char_id)
--    FK ON DELETE RESTRICT mencegah penghapusan keras karakter yang merusak jejak akuntansi.
CREATE TABLE IF NOT EXISTS bank_transactions (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    tx_type VARCHAR(24) NOT NULL,
    wallet ENUM('cash','bank') NOT NULL DEFAULT 'bank',
    owner_char_id INT UNSIGNED NOT NULL,
    from_char_id INT UNSIGNED NULL DEFAULT NULL,
    to_char_id INT UNSIGNED NULL DEFAULT NULL,
    amount INT UNSIGNED NOT NULL,
    fee INT UNSIGNED NOT NULL DEFAULT 0,
    balance_after INT NOT NULL,
    counterparty_name VARCHAR(32) NOT NULL DEFAULT '',
    note VARCHAR(128) NOT NULL DEFAULT '',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_btx_owner_id (owner_char_id, id),
    KEY idx_btx_from_time (from_char_id, created_at),
    KEY idx_btx_to_time (to_char_id, created_at),
    KEY idx_btx_type_time (tx_type, created_at),
    CONSTRAINT fk_btx_owner_char FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE RESTRICT,
    CONSTRAINT fk_btx_from_char FOREIGN KEY (from_char_id) REFERENCES characters (id) ON DELETE RESTRICT,
    CONSTRAINT fk_btx_to_char FOREIGN KEY (to_char_id) REFERENCES characters (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Seed 5 titik ATM awal Los Santos (idempotent via id eksplisit 1..5 + ON DUPLICATE KEY UPDATE)
--    Karena `id` adalah PRIMARY KEY dan diisi eksplisit (1..5), menjalankan ulang file ini akan
--    bertabrakan pada PK yang sama dan memperbarui baris 1..5 secara in-place tanpa menggandakan data
--    serta tanpa menyentuh ATM tambahan buatan admin (id >= 6).
INSERT INTO atms (id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world) VALUES
    (1, 'ATM Unity Station',     1724.1000, -1912.5000, 13.5665,  90.0, 0, 0),
    (2, 'ATM Pershing Square',   1480.9500, -1748.2000, 15.4453, 180.0, 0, 0),
    (3, 'ATM Idlewood',          1928.6000, -1776.4000, 13.5469,  90.0, 0, 0),
    (4, 'ATM Market Plaza',      1172.1000, -1323.3000, 15.4000, 270.0, 0, 0),
    (5, 'ATM Santa Maria Beach',  380.4000, -2028.9000,  7.8359,   0.0, 0, 0)
ON DUPLICATE KEY UPDATE
    label = VALUES(label),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    rot_z = VALUES(rot_z),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 7. Verifikasi pasca-migrasi (read-only)
SHOW CREATE TABLE atms;
SHOW CREATE TABLE bank_transactions;
SHOW INDEX FROM characters WHERE Key_name = 'uq_characters_bank_account';
SELECT COUNT(*) AS atm_count FROM atms;
