-- =============================================================================
-- 020_phase3b_main_jobs.sql
-- Fase 3B-1: Sinkronisasi Katalog Komoditas & Harga Pasar Kota (`pasar_prices`)
--            untuk 6 Pekerjaan Utama (Pabrik Ayam, Sawit, Oilman, Hauling,
--            Penjahit/Tailor, dan Peternak Susu/Milker).
-- Standar: 100% InnoDB, utf8mb4_unicode_ci, Idempoten (ON DUPLICATE KEY UPDATE),
--          0 perintah USE, 0 perintah DELETE.
-- =============================================================================

SET NAMES utf8mb4;

-- 1. Pastikan 15 item komoditas mentah & olahan Fase 3B-1 dari 015 tersedia utuh
INSERT INTO items (
    id, code, display_name, max_stack,
    heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief,
    category, weight_gram, icon_file, world_model, description, droppable, storable
) VALUES
    -- Perkebunan Sawit (#56..#57)
    ( 56, 'tandan_sawit',      'Tandan Buah Sawit',     20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    600, '',                    1463, 'Buah kelapa sawit segar hasil perkebunan.', 1, 1),
    ( 57, 'minyak_sawit',      'Minyak Sawit Kemas',    20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, '',                    1650, 'Hasil olahan kelapa sawit siap jual di Pasar.', 1, 1),

    -- Pabrik Ayam / Butcher (#59..#62)
    ( 59, 'ayam_hidup',        'Ayam Hidup',            15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    650, '',                   16776, 'Ayam hidup dari peternakan. Bawa ke tempat potong ayam.', 1, 1),
    ( 60, 'ayam_potong',       'Ayam Potong',           20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, 'venison.png',         2804, 'Daging ayam potongan siap dikemas atau dimasak.', 1, 1),
    ( 61, 'ayam_kemas',        'Ayam Kemas',            20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    400, 'paperbag.png',        2768, 'Ayam kemasan higienis siap jual di Pasar Kota.', 1, 1),
    ( 62, 'bulu_ayam',         'Bulu Ayam',             30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    100, '',                   19517, 'Hasil sampingan pemotongan ayam untuk bahan kerajinan.', 1, 1),

    -- Peternak Susu / Milker (#63..#65)
    ( 63, 'susu_fresh',        'Susu Segar',            20,  0.0, 0.0,  0.0, 20.0,  0.0, 'material',    400, 'water.png',          19569, 'Susu mentah hasil perahan sapi peternakan.', 1, 1),
    ( 64, 'susu_murni',        'Susu Murni',            20,  5.0, 0.0,  5.0, 35.0,  5.0, 'consumable',  350, 'water.png',          19570, 'Susu murni pasteurisasi siap minum atau olah.', 1, 1),
    ( 65, 'susu_olahan',       'Susu Olahan Kemas',     20,  8.0, 0.0, 10.0, 40.0,  8.0, 'consumable',  350, 'water.png',          19570, 'Produk susu olahan siap jual di Pasar Kota.', 1, 1),

    -- Pekerja Minyak / Oilman (#74..#76)
    ( 74, 'pure_oil',          'Minyak Mentah',         20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    600, '',                    3632, 'Minyak bumi mentah dari sumur kilang Oilman.', 1, 1),
    ( 75, 'petrol',            'Petrol Olahan',         20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, '',                   19621, 'Hasil penyulingan minyak siap jual di Pasar.', 1, 1),
    ( 76, 'gas_tabung',        'Tabung Gas Industri',   15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    700, '',                    1650, 'Tabung gas hasil kilang untuk Pasar Gas Kota.', 1, 1),

    -- Penjahit / Tailor (#77..#79)
    ( 77, 'benang',            'Gulungan Benang',       30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    120, '',                    1902, 'Bahan dasar benang untuk pekerjaan Penjahit.', 1, 1),
    ( 78, 'kain',              'Lembaran Kain',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    250, '',                   11747, 'Kain hasil pintalan siap dijahit menjadi pakaian.', 1, 1),
    ( 79, 'pakaian_jadi',      'Pakaian Jadi',          20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    350, 'paperbag.png',        2399, 'Pakaian hasil jahitan siap jual di Pasar Tekstil.', 1, 1)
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

-- 2. Daftarkan harga jual komoditas Fase 3B-1 pada kios Pasar Kota (`pasar_prices`)
-- Pemetaan pasar_points:
--   pasar_type = 1 -> Kios #5 Pasar Susu Olahan (Susu Segar, Susu Murni, Susu Olahan Kemas, Sawit)
--   pasar_type = 4 -> Kios #4 Pasar Ayam Kemas  (Ayam Hidup, Ayam Potong, Ayam Kemas, Bulu Ayam)
--   pasar_type = 5 -> Kios #2 Pasar Hasil Daur  (Tandan Buah Sawit, Minyak Sawit Kemas)
--   pasar_type = 7 -> Kios #1 Pasar Pakaian     (Gulungan Benang, Lembaran Kain, Pakaian Jadi, Bulu Ayam)
--   pasar_type = 8 -> Kios #7 Pasar Gas Kota    (Minyak Mentah, Petrol Olahan, Tabung Gas Industri, Minyak Sawit Kemas)
INSERT INTO pasar_prices (id, pasar_type, item_id, sell_price, active) VALUES
    -- Pabrik Ayam -> Pasar Ayam Kemas (pasar_type = 4)
    ( 9, 4, 59,  45, 1),
    (10, 4, 60, 105, 1),
    (11, 4, 61, 190, 1),
    (12, 4, 62,  50, 1),

    -- Perkebunan Sawit -> Pasar Hasil Daur (pasar_type = 5) & Pasar Susu/Pangan (pasar_type = 1)
    (13, 5, 56,  75, 1),
    (14, 5, 57, 195, 1),
    (15, 1, 56,  75, 1),
    (16, 1, 57, 195, 1),

    -- Peternak Susu -> Pasar Susu Olahan (pasar_type = 1)
    (17, 1, 63,  70, 1),
    (18, 1, 64, 145, 1),
    (19, 1, 65, 225, 1),

    -- Pekerja Minyak -> Pasar Gas Kota Idlewood (pasar_type = 8)
    (20, 8, 74,  80, 1),
    (21, 8, 75, 175, 1),
    (22, 8, 76, 265, 1),
    (23, 8, 57, 195, 1),

    -- Penjahit / Tailor -> Pasar Pakaian (pasar_type = 7)
    (24, 7, 77,  60, 1),
    (25, 7, 78, 135, 1),
    (26, 7, 79, 250, 1),
    (27, 7, 62,  50, 1)
ON DUPLICATE KEY UPDATE
    pasar_type = VALUES(pasar_type),
    item_id    = VALUES(item_id),
    sell_price = VALUES(sell_price),
    active     = VALUES(active);
