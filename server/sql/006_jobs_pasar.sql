-- Migrasi 006 — Sistem Pekerjaan (Disnaker + 4 Job Inti) & 8 Titik Pasar Kota (Fase M4)
-- Sumber koordinat: GM-HOPE-3.0 (`hope3.0.sql` tabel `pasar`, `disnaker_functions.inc`,
-- `minerv2_functions.inc`, `lumber_functions.inc`, `bus_funcs.inc`, `deliveryside_functions.inc`),
-- direbrand 100% ke Kota Impian Roleplay.
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Lakukan backup database terlebih dahulu (`mysqldump --result-file=...`).
--   2. Jalankan migrasi ini secara manual sebagai `root` (jalankan 2x untuk verifikasi idempoten).
--   3. TIDAK menyentuh 6 tabel audit/moderasi terlindungi dan TIDAK mengubah item ID 1..8.

-- 1. Tambah kolom pekerjaan & KTP pada tabel `characters` (idempotent)
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS job_id TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER level,
    ADD COLUMN IF NOT EXISTS job_exp INT UNSIGNED NOT NULL DEFAULT 0 AFTER job_id,
    ADD COLUMN IF NOT EXISTS has_ktp TINYINT(1) NOT NULL DEFAULT 0 AFTER job_exp;

-- 2. Tambah 6 item hasil kerja (ID 9..14) ke katalog `items` (ID 1..8 tidak diubah)
INSERT INTO items
    (id, code, display_name, max_stack, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief, category, weight_gram, icon_file, world_model, description, droppable, storable)
VALUES
    (9,  'batu_kotor',  'Batu Kotor',  25, 0.0, 0.0, 0, 0, 0, 'material', 400, '', 3930, 'Batu mentah hasil tambang. Cuci di sungai tambang sebelum dilebur.', 1, 1),
    (10, 'batu_bersih', 'Batu Bersih', 25, 0.0, 0.0, 0, 0, 0, 'material', 350, '', 3930, 'Batu tambang bersih siap dilebur di tungku peleburan.', 1, 1),
    (11, 'bijih_besi',  'Besi Olahan', 25, 0.0, 0.0, 0, 0, 0, 'material', 350, '', 1279, 'Hasil peleburan bijih tambang. Jual di Pasar Hasil Tambang.', 1, 1),
    (12, 'bijih_emas',  'Emas Murni',  25, 0.0, 0.0, 0, 0, 0, 'material', 250, '', 1279, 'Logam mulia langka hasil peleburan. Nilai jual tinggi di Pasar Tambang.', 1, 1),
    (13, 'kayu_log',    'Kayu Mentah', 20, 0.0, 0.0, 0, 0, 0, 'material', 600, '', 1463, 'Batang kayu hasil tebangan. Gergaji dan kemas di pos Tukang Kayu.', 1, 1),
    (14, 'kayu_kemas',  'Kayu Kemas',  20, 0.0, 0.0, 0, 0, 0, 'material', 450, '', 1463, 'Kayu olahan siap dijual di Pasar Kayu Kemas.', 1, 1)
ON DUPLICATE KEY UPDATE
    display_name  = VALUES(display_name),
    max_stack     = VALUES(max_stack),
    category      = VALUES(category),
    weight_gram   = VALUES(weight_gram),
    world_model   = VALUES(world_model),
    description   = VALUES(description),
    droppable     = VALUES(droppable),
    storable      = VALUES(storable);

-- 3. Tabel 8 Titik Pasar Kota (`pasar_points` — exact koordinat GM-HOPE-3.0 `pasar`)
CREATE TABLE IF NOT EXISTS pasar_points (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(48) NOT NULL,
    pasar_type TINYINT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_pasar_points_type (pasar_type, active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO pasar_points (id, name, pasar_type, pos_x, pos_y, pos_z, interior, virtual_world, active) VALUES
    (1, 'Pasar Pakaian',       7,  848.2660, -1210.2900, 16.9935, 0, 0, 1),
    (2, 'Pasar Hasil Daur',    5,  829.0550, -1211.2800, 16.9935, 0, 0, 1),
    (3, 'Pasar Hasil Tambang', 2,  830.4180, -1196.4800, 16.9935, 0, 0, 1),
    (4, 'Pasar Ayam Kemas',    4,  834.4920, -1187.6400, 16.9935, 0, 0, 1),
    (5, 'Pasar Susu Olahan',   1,  850.7960, -1187.6400, 16.9935, 0, 0, 1),
    (6, 'Pasar Kayu Kemas',    3,  863.1860, -1209.6700, 16.9935, 0, 0, 1),
    (7, 'Pasar Gas Kota',      8, 1929.9400, -1776.3300, 13.5469, 0, 0, 1),
    (8, 'Pasar Ikan Nelayan',  9,  850.8890, -1200.9100, 16.9935, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    name          = VALUES(name),
    pasar_type    = VALUES(pasar_type),
    pos_x         = VALUES(pos_x),
    pos_y         = VALUES(pos_y),
    pos_z         = VALUES(pos_z),
    interior      = VALUES(interior),
    virtual_world = VALUES(virtual_world),
    active        = VALUES(active);

-- 4. Tabel Harga Jual Komoditas Pasar (`pasar_prices`)
CREATE TABLE IF NOT EXISTS pasar_prices (
    id INT UNSIGNED NOT NULL,
    pasar_type TINYINT UNSIGNED NOT NULL,
    item_id INT UNSIGNED NOT NULL,
    sell_price INT UNSIGNED NOT NULL,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id),
    UNIQUE KEY uq_pasar_type_item (pasar_type, item_id),
    CONSTRAINT fk_pasar_prices_item FOREIGN KEY (item_id) REFERENCES items(id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO pasar_prices (id, pasar_type, item_id, sell_price, active) VALUES
    (1, 2,  9,  35, 1),
    (2, 2, 10,  65, 1),
    (3, 2, 11, 140, 1),
    (4, 2, 12, 320, 1),
    (5, 3, 13,  45, 1),
    (6, 3, 14, 165, 1)
ON DUPLICATE KEY UPDATE
    pasar_type = VALUES(pasar_type),
    item_id    = VALUES(item_id),
    sell_price = VALUES(sell_price),
    active     = VALUES(active);
