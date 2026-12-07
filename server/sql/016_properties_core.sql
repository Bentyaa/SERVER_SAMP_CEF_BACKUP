-- Migrasi 016 — Skema Properti Inti Ter-Normalisasi & Perluasan Storage Terpadu (Fase 1)
-- Sumber koordinat seed non-pemain: `hope3.0.sql` (`dynamic_rusun` 7 unit, `gudang` 2 unit).
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- Namespace Virtual World Terisolasi (Anti-Bentrok dengan `world_doors` VW 0..100 & Helipad EMS Int=5/VW=5):
--   - Rusun:          int_vw = 2000 + rusun.id   (2001..2999)
--   - Rumah:          int_vw = 3000 + house.id   (3001..3999)
--   - Gudang:         int_vw = 5000 + gudang.id  (5001..5999)
--   - Bisnis/Toko:    int_vw = 6000 + biz.id     (6001..6999)

-- 1. Perluas ENUM `storages.owner_type` agar mendukung house, rusun, gudang, dan family
--    tanpa menghapus nilai lama & tanpa membuat tabel storage terpisah.
ALTER TABLE storages
    MODIFY COLUMN owner_type ENUM(
        'personal_locker',
        'shared_locker',
        'vehicle',
        'property',
        'faction',
        'house',
        'rusun',
        'gudang',
        'family'
    ) NOT NULL;

-- 2. Rumah Pribadi (`houses`) + Kunci Tamu/Teman (`house_keys`)
CREATE TABLE IF NOT EXISTS houses (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(64) NOT NULL DEFAULT 'Rumah Warga',
    house_type TINYINT UNSIGNED NOT NULL DEFAULT 1,
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    price INT UNSIGNED NOT NULL DEFAULT 50000,
    locked TINYINT(1) NOT NULL DEFAULT 1,
    ext_x FLOAT NOT NULL,
    ext_y FLOAT NOT NULL,
    ext_z FLOAT NOT NULL,
    ext_a FLOAT NOT NULL DEFAULT 0.0,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_x FLOAT NOT NULL,
    int_y FLOAT NOT NULL,
    int_z FLOAT NOT NULL,
    int_a FLOAT NOT NULL DEFAULT 0.0,
    int_interior INT NOT NULL DEFAULT 1,
    int_vw INT NOT NULL DEFAULT 3001,
    has_garage TINYINT(1) NOT NULL DEFAULT 0,
    garage_x FLOAT NULL DEFAULT NULL,
    garage_y FLOAT NULL DEFAULT NULL,
    garage_z FLOAT NULL DEFAULT NULL,
    garage_spawn_x FLOAT NULL DEFAULT NULL,
    garage_spawn_y FLOAT NULL DEFAULT NULL,
    garage_spawn_z FLOAT NULL DEFAULT NULL,
    garage_spawn_a FLOAT NULL DEFAULT NULL,
    has_helipad TINYINT(1) NOT NULL DEFAULT 0,
    helipad_x FLOAT NULL DEFAULT NULL,
    helipad_y FLOAT NULL DEFAULT NULL,
    helipad_z FLOAT NULL DEFAULT NULL,
    helipad_a FLOAT NULL DEFAULT NULL,
    storage_id INT UNSIGNED NULL DEFAULT NULL,
    claimed_at DATETIME NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_houses_owner (owner_char_id),
    KEY idx_houses_ext (ext_vw, ext_interior),
    CONSTRAINT fk_houses_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_houses_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS house_keys (
    house_id INT UNSIGNED NOT NULL,
    char_id INT UNSIGNED NOT NULL,
    granted_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (house_id, char_id),
    KEY idx_house_keys_char (char_id),
    CONSTRAINT fk_hkeys_house FOREIGN KEY (house_id) REFERENCES houses (id) ON DELETE CASCADE,
    CONSTRAINT fk_hkeys_char FOREIGN KEY (char_id) REFERENCES characters (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Rusun / Flat Sewa (`rusuns`) — 7 unit dari `hope3.0.sql` dengan int_vw terisolasi (2001..2007)
CREATE TABLE IF NOT EXISTS rusuns (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(64) NOT NULL DEFAULT 'Rusun Kota Impian',
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    rent_price INT UNSIGNED NOT NULL DEFAULT 10000,
    rent_expires_at DATETIME NULL DEFAULT NULL,
    locked TINYINT(1) NOT NULL DEFAULT 1,
    ext_x FLOAT NOT NULL,
    ext_y FLOAT NOT NULL,
    ext_z FLOAT NOT NULL,
    ext_a FLOAT NOT NULL DEFAULT 0.0,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_x FLOAT NOT NULL,
    int_y FLOAT NOT NULL,
    int_z FLOAT NOT NULL,
    int_a FLOAT NOT NULL DEFAULT 0.0,
    int_interior INT NOT NULL DEFAULT 5,
    int_vw INT NOT NULL,
    storage_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_rusuns_int_vw (int_vw),
    KEY idx_rusuns_owner (owner_char_id),
    CONSTRAINT fk_rusuns_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_rusuns_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Seed 7 unit Rusun East LS (rID 0..6 -> id 1..7, int_vw = 2000 + id agar 0 bentrok antar penghuni & Helipad EMS)
-- Catatan: rID 0 di dump lama memiliki harga uji 1 -> dinormalisasi ke 10000 agar seimbang dengan unit lainnya.
INSERT INTO rusuns
    (id, name, rent_price, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, int_x, int_y, int_z, int_a, int_interior, int_vw)
VALUES
    (1, 'Rusun East LS #1', 10000, 2233.2100, -1165.9200, 25.8906, 286.5650, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2001),
    (2, 'Rusun East LS #2', 10000, 2223.9400, -1180.6000, 25.8906, 162.5390, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2002),
    (3, 'Rusun East LS #3', 10000, 2218.8400, -1180.6000, 25.8906, 174.1400, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2003),
    (4, 'Rusun East LS #4', 10000, 2213.4900, -1180.6000, 25.8906, 201.4330, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2004),
    (5, 'Rusun East LS #5', 10000, 2209.3400, -1180.6000, 25.8906, 219.9490, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2005),
    (6, 'Rusun East LS #6', 10000, 2205.0600, -1180.6000, 25.8906, 144.4030, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2006),
    (7, 'Rusun East LS #7', 10000, 2233.2100, -1170.7700, 25.8972, 271.7880, 0, 0, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, 2007)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    rent_price = VALUES(rent_price),
    ext_x = VALUES(ext_x),
    ext_y = VALUES(ext_y),
    ext_z = VALUES(ext_z),
    ext_a = VALUES(ext_a),
    int_x = VALUES(int_x),
    int_y = VALUES(int_y),
    int_z = VALUES(int_z),
    int_a = VALUES(int_a),
    int_interior = VALUES(int_interior),
    int_vw = VALUES(int_vw);

-- 4. Gudang Sewa (`gudangs`) — 2 unit dari `hope3.0.sql` dengan int_vw terisolasi (5001..5002)
CREATE TABLE IF NOT EXISTS gudangs (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(64) NOT NULL DEFAULT 'Gudang Sewa',
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    rent_price INT UNSIGNED NOT NULL DEFAULT 10000,
    rent_expires_at DATETIME NULL DEFAULT NULL,
    locked TINYINT(1) NOT NULL DEFAULT 1,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_vw INT NOT NULL,
    storage_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_gudangs_int_vw (int_vw),
    KEY idx_gudangs_owner (owner_char_id),
    CONSTRAINT fk_gudangs_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_gudangs_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO gudangs
    (id, name, rent_price, pos_x, pos_y, pos_z, ext_interior, ext_vw, int_vw)
VALUES
    (1, 'Gudang Willowfield', 10000, 2075.6300, -2033.3300, 13.5469, 0, 0, 5001),
    (2, 'Gudang Fort Carson', 10000, -134.5880,  1116.6900, 20.1966, 0, 0, 5002)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    rent_price = VALUES(rent_price),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    int_vw = VALUES(int_vw);

-- 5. Garasi Pribadi (`private_garages`)
CREATE TABLE IF NOT EXISTS private_garages (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(64) NOT NULL DEFAULT 'Garasi Pribadi',
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    price INT UNSIGNED NOT NULL DEFAULT 25000,
    max_vehicles TINYINT UNSIGNED NOT NULL DEFAULT 3,
    locked TINYINT(1) NOT NULL DEFAULT 1,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_pgarage_owner (owner_char_id),
    CONSTRAINT fk_pgarage_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Bisnis / Warung Milik Pemain (`businesses`)
CREATE TABLE IF NOT EXISTS businesses (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    code VARCHAR(32) NOT NULL,
    name VARCHAR(64) NOT NULL DEFAULT 'Bisnis Warga',
    biz_type ENUM('warung','resto','showroom','club','sport','other') NOT NULL DEFAULT 'warung',
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    price INT UNSIGNED NOT NULL DEFAULT 100000,
    vault_balance INT UNSIGNED NOT NULL DEFAULT 0,
    stock INT UNSIGNED NOT NULL DEFAULT 0,
    locked TINYINT(1) NOT NULL DEFAULT 0,
    ext_x FLOAT NOT NULL,
    ext_y FLOAT NOT NULL,
    ext_z FLOAT NOT NULL,
    ext_a FLOAT NOT NULL DEFAULT 0.0,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_x FLOAT NULL DEFAULT NULL,
    int_y FLOAT NULL DEFAULT NULL,
    int_z FLOAT NULL DEFAULT NULL,
    int_a FLOAT NULL DEFAULT NULL,
    int_interior INT NOT NULL DEFAULT 0,
    int_vw INT NULL DEFAULT NULL,
    linked_shop_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_businesses_code (code),
    KEY idx_businesses_owner (owner_char_id),
    CONSTRAINT fk_businesses_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_businesses_shop FOREIGN KEY (linked_shop_id) REFERENCES shops (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Bengkel Bisnis Pemain (`workshops` + `workshop_employees`)
CREATE TABLE IF NOT EXISTS workshops (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(64) NOT NULL DEFAULT 'Workshop Warga',
    owner_char_id INT UNSIGNED NULL DEFAULT NULL,
    price INT UNSIGNED NOT NULL DEFAULT 150000,
    vault_balance INT UNSIGNED NOT NULL DEFAULT 0,
    component_stock INT UNSIGNED NOT NULL DEFAULT 0,
    repairkit_stock INT UNSIGNED NOT NULL DEFAULT 0,
    is_open TINYINT(1) NOT NULL DEFAULT 1,
    ext_x FLOAT NOT NULL,
    ext_y FLOAT NOT NULL,
    ext_z FLOAT NOT NULL,
    ext_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    storage_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_workshops_owner (owner_char_id),
    CONSTRAINT fk_workshops_owner FOREIGN KEY (owner_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_workshops_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS workshop_employees (
    workshop_id INT UNSIGNED NOT NULL,
    char_id INT UNSIGNED NOT NULL,
    rank_level TINYINT UNSIGNED NOT NULL DEFAULT 1,
    hired_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (workshop_id, char_id),
    UNIQUE KEY uq_ws_emp_char (char_id),
    CONSTRAINT fk_wsemp_ws FOREIGN KEY (workshop_id) REFERENCES workshops (id) ON DELETE CASCADE,
    CONSTRAINT fk_wsemp_char FOREIGN KEY (char_id) REFERENCES characters (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
