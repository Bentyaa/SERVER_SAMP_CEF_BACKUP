-- Migrasi 003b (Irisan 2 / Fase M2b) — Katalog Item Dinamis, Drop/Pickup, Storage Terpadu & Warung/Toko CEF
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Jalankan backup mysqldump --result-file terlebih dahulu.
--   2. Jalankan migrasi ini secara manual sebagai root (JANGAN melalui sampuser).
--   3. Semua nilai harga & berat bertipe INTEGER (INT UNSIGNED / INT), bebas FLOAT/DOUBLE.
--   4. Tipe FK & kolom eksisting diverifikasi terhadap 001_init.sql & 002_m1_core_rp.sql:
--      - users.id:      INT UNSIGNED (001_init.sql:8)   -> storages/shops.created_by_user_id INT UNSIGNED NULL
--      - characters.id: INT UNSIGNED (001_init.sql:18)  -> dropped_items.dropped_by_char_id INT UNSIGNED NULL
--      - items.id:      INT UNSIGNED (001_init.sql:39)  -> dropped_items/storage_items/shop_items.item_id INT UNSIGNED
--      - items eksisting (9 kolom): id, code, display_name, max_stack, heal_amount, armour_amount,
--        hunger_amount (002), thirst_amount (002), stress_relief (002).
--   5. dropped_items.expires_at menggunakan DATETIME (bukan TIMESTAMP — bebas Y2038,
--      bebas explicit_defaults_for_timestamp=OFF, dan konsisten 1 sumber waktu DB NOW()).
--   6. storages.owner_id bersifat polimorfik (tanpa FK ke tabel vehicle/property/faction yang belum ada);
--      aturan pembersihan & deteksi baris yatim terdokumentasi di docs/port/INVENTORY.md §1.3.

-- 1. Perluas tabel `items` (idempotent; menambah 7 kolom setelah `stress_relief`)
ALTER TABLE items
    ADD COLUMN IF NOT EXISTS category VARCHAR(24) NOT NULL DEFAULT 'consumable' AFTER stress_relief,
    ADD COLUMN IF NOT EXISTS weight_gram INT UNSIGNED NOT NULL DEFAULT 250 AFTER category,
    ADD COLUMN IF NOT EXISTS icon_file VARCHAR(64) NOT NULL DEFAULT '' AFTER weight_gram,
    ADD COLUMN IF NOT EXISTS world_model INT UNSIGNED NOT NULL DEFAULT 1279 AFTER icon_file,
    ADD COLUMN IF NOT EXISTS description VARCHAR(128) NOT NULL DEFAULT '' AFTER world_model,
    ADD COLUMN IF NOT EXISTS droppable TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER description,
    ADD COLUMN IF NOT EXISTS storable TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER droppable;

-- 2. Tabel item jatuh di dunia (`dropped_items`, expiry berbasis waktu DB DATETIME)
CREATE TABLE IF NOT EXISTS dropped_items (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    item_id INT UNSIGNED NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL,
    dropped_by_char_id INT UNSIGNED NULL DEFAULT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    expires_at DATETIME NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_drop_world_exp (virtual_world, interior, expires_at),
    KEY idx_drop_char_exp (dropped_by_char_id, expires_at),
    KEY idx_drop_expires (expires_at),
    CONSTRAINT fk_drop_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT,
    CONSTRAINT fk_drop_char FOREIGN KEY (dropped_by_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Tabel kontainer penyimpanan terpadu (`storages` — satu ENUM final untuk Irisan 2-6)
CREATE TABLE IF NOT EXISTS storages (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    owner_type ENUM('personal_locker','shared_locker','vehicle','property','faction') NOT NULL,
    owner_id INT UNSIGNED NOT NULL,
    label VARCHAR(48) NOT NULL DEFAULT 'Penyimpanan',
    max_slots TINYINT UNSIGNED NOT NULL DEFAULT 20,
    max_weight_gram INT UNSIGNED NOT NULL DEFAULT 50000,
    pos_x FLOAT NULL DEFAULT NULL,
    pos_y FLOAT NULL DEFAULT NULL,
    pos_z FLOAT NULL DEFAULT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_storages_owner (owner_type, owner_id),
    KEY idx_storages_world_int (virtual_world, interior),
    CONSTRAINT fk_storages_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 4. Tabel isi slot penyimpanan terpadu (`storage_items`)
CREATE TABLE IF NOT EXISTS storage_items (
    storage_id INT UNSIGNED NOT NULL,
    slot TINYINT UNSIGNED NOT NULL,
    item_id INT UNSIGNED NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL,
    PRIMARY KEY (storage_id, slot),
    KEY idx_sitems_item (item_id),
    CONSTRAINT fk_sitems_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE CASCADE,
    CONSTRAINT fk_sitems_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Tabel titik warung / toko (`shops`)
CREATE TABLE IF NOT EXISTS shops (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    code VARCHAR(32) NOT NULL,
    label VARCHAR(48) NOT NULL,
    shop_type ENUM('warung','farmasi','perkakas') NOT NULL DEFAULT 'warung',
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_by_user_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_shops_code (code),
    KEY idx_shops_world_int (virtual_world, interior),
    CONSTRAINT fk_shops_creator FOREIGN KEY (created_by_user_id) REFERENCES users (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. Tabel katalog produk per warung / toko (`shop_items`)
CREATE TABLE IF NOT EXISTS shop_items (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    shop_id INT UNSIGNED NOT NULL,
    item_id INT UNSIGNED NOT NULL,
    price INT UNSIGNED NOT NULL,
    stock INT NOT NULL DEFAULT -1,
    sort_order SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (id),
    UNIQUE KEY uq_shop_item (shop_id, item_id),
    KEY idx_shop_items_sort (shop_id, sort_order),
    CONSTRAINT fk_shop_items_shop FOREIGN KEY (shop_id) REFERENCES shops (id) ON DELETE CASCADE,
    CONSTRAINT fk_shop_items_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Seed & backfill katalog `items` (id eksplisit 1..8 + ON DUPLICATE KEY UPDATE)
--    Seluruh 8 ikon terverifikasi ada di ui/src/pages/inventory/images/
INSERT INTO items
    (id, code, display_name, max_stack, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief, category, weight_gram, icon_file, world_model, description, droppable, storable)
VALUES
    (1, 'water_bottle',   'Air Mineral',         10,  5.0,  0.0,  0.0, 35.0, 5.0, 'consumable',  250, 'water.png',          1484, 'Menyegarkan dahaga (+5 HP, +35 Haus, -5 Stres).',  1, 1),
    (2, 'fried_rice',     'Nasi Goreng',         10, 10.0,  0.0, 40.0,  0.0, 5.0, 'consumable',  350, 'burger.png',         2768, 'Makanan hangat mengenyangkan (+10 HP, +40 Lapar, -5 Stres).', 1, 1),
    (3, 'medkit',         'Kotak P3K',            5, 50.0,  0.0,  0.0,  0.0, 0.0, 'medical',     600, 'medikit.png',        11738, 'Memulihkan luka berat (+50 HP).',                  1, 1),
    (4, 'kevlar_vest',    'Rompi Anti Peluru',    2,  0.0, 50.0,  0.0,  0.0, 0.0, 'armor',      2500, 'armour.png',         1242, 'Menambah pelindung tubuh (+50 Armor).',            1, 1),
    (5, 'sprunk_can',     'Minuman Soda Sprunk', 10,  5.0,  0.0,  0.0, 45.0, 5.0, 'consumable',  330, 'sprunk.png',         1546, 'Minuman kaleng dingin (+5 HP, +45 Haus, -5 Stres).', 1, 1),
    (6, 'chicken_burger', 'Burger Ayam',         10, 12.0,  0.0, 45.0,  0.0, 5.0, 'consumable',  300, 'burger_chicken.png', 2703, 'Burger renyah cepat saji (+12 HP, +45 Lapar, -5 Stres).', 1, 1),
    (7, 'bandage',        'Perban Medis',        10, 20.0,  0.0,  0.0,  0.0, 0.0, 'medical',     150, 'bandage.png',        11736, 'Pertolongan pertama luka ringan (+20 HP).',        1, 1),
    (8, 'repair_kit',     'Kotak Perkakas',       3,  0.0,  0.0,  0.0,  0.0, 0.0, 'tool',       1500, 'advancedkit.png',    19921, 'Peralatan perbaikan dasar kendaraan.',             1, 1)
ON DUPLICATE KEY UPDATE
    code = VALUES(code),
    display_name = VALUES(display_name),
    max_stack = VALUES(max_stack),
    heal_amount = VALUES(heal_amount),
    armour_amount = VALUES(armour_amount),
    hunger_amount = VALUES(hunger_amount),
    thirst_amount = VALUES(thirst_amount),
    stress_relief = VALUES(stress_relief),
    category = VALUES(category),
    weight_gram = VALUES(weight_gram),
    icon_file = VALUES(icon_file),
    world_model = VALUES(world_model),
    description = VALUES(description),
    droppable = VALUES(droppable),
    storable = VALUES(storable);

-- 8. Seed awal 2 titik `shared_locker` stasioner rapi di pinggir dinding bangunan (id eksplisit 1..2 + ON DUPLICATE KEY UPDATE)
INSERT INTO storages
    (id, owner_type, owner_id, label, max_slots, max_weight_gram, pos_x, pos_y, pos_z, interior, virtual_world)
VALUES
    (1, 'shared_locker', 1, 'Loker Bersama Unity Station', 20, 50000, 1754.2000, -1899.6000, 13.5665, 0, 0),
    (2, 'shared_locker', 2, 'Loker Bersama Balai Kota',    20, 50000, 1471.1500, -1798.5000, 13.6628, 0, 0)
ON DUPLICATE KEY UPDATE
    label = VALUES(label),
    max_slots = VALUES(max_slots),
    max_weight_gram = VALUES(max_weight_gram),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 9. Seed awal 3 titik warung / toko (id eksplisit 1..3 + ON DUPLICATE KEY UPDATE)
INSERT INTO shops
    (id, code, label, shop_type, pos_x, pos_y, pos_z, rot_z, interior, virtual_world)
VALUES
    (1, 'warung_unity',    'Warung 24/7 Unity Station', 'warung',  1728.0000, -1915.0000, 13.5665,  90.0, 0, 0),
    (2, 'warung_idlewood', 'Warung Idlewood',           'warung',  1932.5000, -1776.2000, 13.5469,  90.0, 0, 0),
    (3, 'apotek_pershing', 'Apotek Pershing Square',    'farmasi', 1476.5000, -1750.0000, 15.4453, 180.0, 0, 0)
ON DUPLICATE KEY UPDATE
    code = VALUES(code),
    label = VALUES(label),
    shop_type = VALUES(shop_type),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    rot_z = VALUES(rot_z),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 10. Seed awal katalog `shop_items` (id eksplisit 1..13 + ON DUPLICATE KEY UPDATE)
--     stock = -1: tak terbatas (NPC); stock >= 0: stok terbatas (siap uji balapan stok)
INSERT INTO shop_items (id, shop_id, item_id, price, stock, sort_order) VALUES
    ( 1, 1, 1,  25, -1, 10),
    ( 2, 1, 2,  45, -1, 20),
    ( 3, 1, 5,  35, -1, 30),
    ( 4, 1, 6,  55, -1, 40),
    ( 5, 1, 7,  75, -1, 50),
    ( 6, 1, 8, 350,  5, 60),
    ( 7, 2, 1,  25, -1, 10),
    ( 8, 2, 2,  45, -1, 20),
    ( 9, 2, 5,  35, -1, 30),
    (10, 2, 6,  55, -1, 40),
    (11, 3, 7,  65, -1, 10),
    (12, 3, 3, 250, 10, 20),
    (13, 3, 4, 850,  5, 30)
ON DUPLICATE KEY UPDATE
    shop_id = VALUES(shop_id),
    item_id = VALUES(item_id),
    price = VALUES(price),
    stock = VALUES(stock),
    sort_order = VALUES(sort_order);

-- 11. Verifikasi pasca-migrasi (read-only)
SHOW CREATE TABLE items;
SHOW CREATE TABLE dropped_items;
SHOW CREATE TABLE storages;
SHOW CREATE TABLE storage_items;
SHOW CREATE TABLE shops;
SHOW CREATE TABLE shop_items;
SELECT COUNT(*) AS item_count FROM items;
SELECT COUNT(*) AS storage_count FROM storages;
SELECT COUNT(*) AS shop_count FROM shops;
SELECT COUNT(*) AS shop_item_count FROM shop_items;
