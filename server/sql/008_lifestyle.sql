-- ============================================================================
-- Migrasi 008: Fase M7 — Smartphone CEF, Wardrobe/Toko Baju & Aksesoris (Toys),
--              Custom Skin 0.3.DL & Senjata di Badan (Kota Impian Roleplay)
-- 100% Idempoten, InnoDB utf8mb4, tanpa penghapusan data, 0 nama server lama.
-- Jalankan sebagai user `root` MariaDB.
-- ============================================================================

-- 1. Kolom Smartphone & Preferensi Senjata di Badan pada `characters`
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS phone_number VARCHAR(16) DEFAULT NULL,
    ADD COLUMN IF NOT EXISTS hide_weapons TINYINT(1) NOT NULL DEFAULT 0;

UPDATE characters
SET phone_number = CONCAT('555-', LPAD(1000 + id, 4, '0'))
WHERE phone_number IS NULL OR phone_number = '';

-- 2. 6 Toko Baju (shop_type=1) + 3 Toko Aksesoris/Fashion (shop_type=2) — Exact GM-HOPE-3.0 `warung` (ShopType 3 & 4)
CREATE TABLE IF NOT EXISTS clothing_shops (
    id INT UNSIGNED NOT NULL,
    shop_type TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1=Toko Baju/Wardrobe, 2=Toko Aksesoris/Toys',
    label VARCHAR(64) NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO clothing_shops (id, shop_type, label, pos_x, pos_y, pos_z, interior, virtual_world, active) VALUES
    (1, 1, 'Toko Baju Bandara LS',        1741.3900, -2489.8200,   13.6069,   0,  0, 1),
    (2, 1, 'Toko Baju Commerce Kota',     1293.5900, -1874.6400,   13.6740,   0,  0, 1),
    (3, 1, 'Toko Baju Dillimore',          664.9270,  -614.0510,   16.3940,   0,  0, 1),
    (4, 1, 'Toko Baju Market LS',          843.8960, -1211.5700,   16.9935,   0,  0, 1),
    (5, 1, 'Toko Baju Willowfield',       2113.6300, -1919.6800,   13.5996,   0,  0, 1),
    (6, 1, 'Toko Baju San Fierro',       -2031.7300,   479.0390,   35.2981,   0,  0, 1),
    (7, 2, 'Toko Aksesoris & Fashion LS', 1215.5900,   -13.3507, 1000.9200,  55,  2, 1),
    (8, 2, 'Toko Aksesoris & Fashion SF',-2653.1200,  1410.2800,  906.2730, 100,  3, 1),
    (9, 2, 'Toko Aksesoris & Fashion LV',  499.9690,   -20.5244, 1000.6800,   5, 17, 1)
ON DUPLICATE KEY UPDATE
    shop_type     = VALUES(shop_type),
    label         = VALUES(label),
    pos_x         = VALUES(pos_x),
    pos_y         = VALUES(pos_y),
    pos_z         = VALUES(pos_z),
    interior      = VALUES(interior),
    virtual_world = VALUES(virtual_world),
    active        = VALUES(active);

-- 3. Lemari Pakaian Pribadi (`character_wardrobe` — daftar skin yang sudah dibeli karakter)
CREATE TABLE IF NOT EXISTS character_wardrobe (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    char_id INT UNSIGNED NOT NULL,
    skin_id INT NOT NULL,
    label VARCHAR(48) NOT NULL DEFAULT 'Pakaian',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_wardrobe_char_skin (char_id, skin_id),
    CONSTRAINT fk_wardrobe_char FOREIGN KEY (char_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 4. Aksesoris Badan / Toys (`character_toys` — 4 slot 0..3 per karakter, simpan posisi EditAttachedObject)
CREATE TABLE IF NOT EXISTS character_toys (
    char_id INT UNSIGNED NOT NULL,
    slot TINYINT UNSIGNED NOT NULL,
    model_id INT NOT NULL DEFAULT 0,
    bone TINYINT UNSIGNED NOT NULL DEFAULT 2,
    attached TINYINT(1) NOT NULL DEFAULT 1,
    pos_x FLOAT NOT NULL DEFAULT 0.0,
    pos_y FLOAT NOT NULL DEFAULT 0.0,
    pos_z FLOAT NOT NULL DEFAULT 0.0,
    rot_x FLOAT NOT NULL DEFAULT 0.0,
    rot_y FLOAT NOT NULL DEFAULT 0.0,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    scale_x FLOAT NOT NULL DEFAULT 1.0,
    scale_y FLOAT NOT NULL DEFAULT 1.0,
    scale_z FLOAT NOT NULL DEFAULT 1.0,
    label VARCHAR(48) NOT NULL DEFAULT 'Aksesoris',
    PRIMARY KEY (char_id, slot),
    CONSTRAINT fk_toys_char FOREIGN KEY (char_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Kontak Smartphone (`phone_contacts`)
CREATE TABLE IF NOT EXISTS phone_contacts (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    owner_char_id INT UNSIGNED NOT NULL,
    contact_name VARCHAR(40) NOT NULL,
    contact_number VARCHAR(16) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_phone_contact (owner_char_id, contact_number),
    CONSTRAINT fk_contacts_char FOREIGN KEY (owner_char_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Pesan SMS / WA Smartphone (`phone_messages`)
CREATE TABLE IF NOT EXISTS phone_messages (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    sender_number VARCHAR(16) NOT NULL,
    sender_name VARCHAR(32) NOT NULL,
    receiver_number VARCHAR(16) NOT NULL,
    body VARCHAR(180) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_pm_pair (sender_number, receiver_number, id),
    KEY idx_pm_recv (receiver_number, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Linimasa Kicau Kota (Twit) & Iklan Baris (`phone_posts`)
CREATE TABLE IF NOT EXISTS phone_posts (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    post_type VARCHAR(16) NOT NULL DEFAULT 'twit' COMMENT 'twit atau ad',
    char_id INT UNSIGNED NOT NULL,
    author_name VARCHAR(32) NOT NULL,
    author_number VARCHAR(16) NOT NULL,
    content VARCHAR(180) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_posts_type (post_type, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
