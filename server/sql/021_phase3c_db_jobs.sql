-- =============================================================================
-- 021_phase3c_db_jobs.sql
-- Fase 3C: Pekerjaan DB & Mini-Game Khusus
--   1. Petani (tabel weeds & lumbung)
--   2. Nelayan (komoditas ikan & tarif Pasar Ikan #8)
--   3. Recycler (79 titik trash dari GM lama + tarif Pasar Hasil Daur #2)
--   4. Mixer Beton (item #111 Adonan Beton + tarif Pasar #3)
--   5. Teknisi Listrik (15 titik socket dari GM lama)
-- Standar: 100% InnoDB, utf8mb4_unicode_ci, Idempoten (ON DUPLICATE KEY UPDATE),
--          0 perintah USE, 0 perintah DELETE, tidak menimpa pasar_prices id=1..27.
-- =============================================================================

SET NAMES utf8mb4;

-- 1. Tabel Tanaman Petani (weeds)
CREATE TABLE IF NOT EXISTS weeds (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    crop_type TINYINT UNSIGNED NOT NULL DEFAULT 1,
    owner_char_id INT UNSIGNED NOT NULL DEFAULT 0,
    growth_sec INT UNSIGNED NOT NULL DEFAULT 45,
    pos_x FLOAT NOT NULL DEFAULT 0,
    pos_y FLOAT NOT NULL DEFAULT 0,
    pos_z FLOAT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_weeds_active (active),
    KEY idx_weeds_owner (owner_char_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Tabel Lumbung Petani (lumbung)
CREATE TABLE IF NOT EXISTS lumbung (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL DEFAULT 'Lumbung Tani Flint County',
    padi_stock INT UNSIGNED NOT NULL DEFAULT 0,
    cabe_stock INT UNSIGNED NOT NULL DEFAULT 0,
    tebu_stock INT UNSIGNED NOT NULL DEFAULT 0,
    total_stock INT UNSIGNED NOT NULL DEFAULT 0,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO lumbung (id, name, padi_stock, cabe_stock, tebu_stock, total_stock) VALUES
    (1, 'Lumbung Tani Flint County', 20, 20, 20, 60)
ON DUPLICATE KEY UPDATE
    name = VALUES(name);

-- 3. Tabel 79 Titik Sampah Recycler (trash)
CREATE TABLE IF NOT EXISTS trash (
    id INT UNSIGNED NOT NULL,
    model_id INT UNSIGNED NOT NULL DEFAULT 1300,
    cooldown_sec INT UNSIGNED NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    pos_x FLOAT NOT NULL DEFAULT 0,
    pos_y FLOAT NOT NULL DEFAULT 0,
    pos_z FLOAT NOT NULL DEFAULT 0,
    rot_x FLOAT NOT NULL DEFAULT 0,
    rot_y FLOAT NOT NULL DEFAULT 0,
    rot_z FLOAT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id),
    KEY idx_trash_active (active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO trash (id, model_id, cooldown_sec, interior, virtual_world, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, active) VALUES
    ( 0, 1300, 187, 0, 0, 1676.6200, -2309.6900, 12.9424, 0.0000, 0.0000, 0.0000, 1),
    ( 1, 1227, 187, 0, 0, 1479.9500, -2181.3100, 13.4765, 1.8000, 0.6000, 89.9000, 1),
    ( 2, 1227, 0, 0, 0, 1239.4700, -2032.5300, 59.8014, -0.8000, 0.0000, 91.5001, 1),
    ( 3, 1227, 0, 0, 0, 2404.8800, -1241.8100, 23.6624, 0.0000, 0.0000, 88.4000, 1),
    ( 4, 1300, 187, 0, 0, 1286.6600, 749.0360, 10.2903, 0.0000, 0.0000, 0.0000, 1),
    ( 5, 1227, 0, 0, 0, 2867.1200, -2013.3700, 11.0215, 1.7000, -0.4000, -90.4000, 1),
    ( 6, 1300, 0, 0, 0, 1304.7500, -901.2340, 38.9282, 0.0000, 0.0000, 0.0000, 1),
    ( 7, 1300, 0, 0, 0, 1661.5300, -1692.4600, 19.8871, 0.0000, 0.0000, 0.0000, 1),
    ( 8, 1300, 300, 0, 0, 375.8570, -2067.2900, 7.2459, 0.0000, 0.0000, 0.0000, 1),
    ( 9, 1300, 0, 0, 0, 852.3600, -2014.6400, 12.3172, 0.0000, 0.0000, 0.0000, 1),
    (10, 1300, 187, 0, 0, 670.6960, -623.5230, 15.6759, 0.0000, 0.0000, 0.0000, 1),
    (11, 1300, 187, 0, 0, 1533.6500, 8.6514, 23.3370, 0.0000, 0.0000, -78.3000, 1),
    (12, 1227, 0, 0, 0, -52.2606, -229.3650, 5.2749, -0.8000, 0.0000, -178.1000, 1),
    (13, 1227, 187, 0, 0, 41.0016, 1138.8000, 19.5931, 0.0000, 0.0000, -179.4000, 1),
    (14, 1227, 187, 0, 0, 1936.3100, 172.5620, 37.1419, 1.0000, -0.1000, -107.9000, 1),
    (15, 1300, 0, 0, 0, -2022.8600, 475.7240, 34.5919, 0.0000, 0.0000, 89.5000, 1),
    (16, 1300, 0, 0, 0, 871.3740, -1216.2200, 16.2765, 0.0000, 0.0000, -92.2000, 1),
    (17, 1300, 187, 0, 0, 2730.8800, -2448.4500, 13.0550, 0.0000, 0.0000, 0.0000, 1),
    (18, 1227, 0, 0, 0, -2329.8900, 995.8570, 50.7753, 0.0000, 0.0000, 91.4000, 1),
    (19, 1227, 187, 0, 0, 2190.0500, -2280.4700, 13.4155, 0.0000, 0.0000, -136.4000, 1),
    (20, 1227, 187, 0, 0, -1731.1400, 82.0497, 3.4096, 0.0000, 0.0000, 48.2000, 1),
    (21, 1300, 0, 0, 0, -2448.7200, 755.4670, 34.5419, 0.0000, 0.0000, 0.0000, 1),
    (22, 1300, 0, 0, 0, -2621.7100, 1359.4400, 6.4162, 0.0000, 0.0000, 0.0000, 1),
    (23, 1300, 0, 0, 0, -2865.3500, 508.7880, 4.2541, 0.0000, 0.0000, 0.0000, 1),
    (24, 1227, 187, 0, 0, -358.2390, 1149.2500, 19.5630, 0.0000, 0.0000, 179.2000, 1),
    (25, 1227, 0, 0, 0, 2.4038, 1363.1000, 9.0371, 0.0000, 0.0000, -88.1000, 1),
    (26, 1227, 300, 0, 0, 287.8510, 1381.7400, 10.4359, 0.0000, 0.0000, -89.5000, 1),
    (27, 1227, 187, 0, 0, 490.6750, 1522.2600, 0.9015, 0.0000, 0.0000, 92.7999, 1),
    (28, 1300, 0, 0, 0, 638.9660, 1679.1000, 6.5322, 0.0000, 0.0000, -51.4999, 1),
    (29, 1227, 187, 0, 0, 483.1530, 1284.1400, 9.1254, 0.0000, 0.0000, -25.1000, 1),
    (30, 1227, 187, 0, 0, 313.4660, 1144.0300, 8.4548, 0.0000, 0.0000, 2.9000, 1),
    (31, 1227, 0, 10, 0, 2549.8400, 1662.0700, -14.6435, 0.0000, 0.0000, -84.3998, 1),
    (32, 1300, 0, 10, 0, 2480.9100, 1679.9900, -24.7164, 0.0000, 0.0000, 0.0000, 1),
    (33, 1300, 0, 0, 0, 1676.4700, 1301.9900, 10.3703, 0.0000, 0.0000, 0.0000, 1),
    (34, 1300, 0, 0, 0, 2296.7200, 946.7260, 10.2003, 0.0000, 0.0000, 0.0000, 1),
    (35, 1300, 0, 0, 0, 2188.2500, 1805.1900, 10.3500, 0.0000, 0.0000, 0.0000, 1),
    (36, 1300, 0, 0, 0, 2291.1400, 2774.5000, 10.0803, 0.0000, 0.0000, 0.0000, 1),
    (37, 1300, 0, 0, 0, 2355.6800, -88.5847, 25.9044, 0.0000, 0.0000, 0.0000, 1),
    (38, 1300, 0, 0, 0, 2584.8600, 51.0834, 25.8961, 0.0000, 0.0000, 0.0000, 1),
    (39, 1300, 0, 0, 0, 1391.7900, 290.6400, 18.9569, 0.0000, 0.0000, -21.9000, 1),
    (40, 1300, 0, 0, 0, 256.3170, -62.5320, 0.9581, 0.0000, 0.0000, 0.0000, 1),
    (41, 1300, 0, 0, 0, -57.7270, 106.0410, 2.4672, 0.0000, 0.0000, -36.9000, 1),
    (42, 1300, 0, 0, 0, 35.7934, -287.3360, 1.4658, 0.0000, 0.0000, 0.0000, 1),
    (43, 1300, 187, 0, 0, -438.3610, -60.1532, 58.2541, 0.0000, 0.0000, 0.0000, 1),
    (44, 1300, 0, 0, 0, -382.6490, -1448.2700, 25.1666, 0.0000, 0.0000, 0.0000, 1),
    (45, 1227, 0, 0, 0, -566.1350, -2361.6300, 28.2135, 0.0000, 0.0000, -124.3000, 1),
    (46, 1227, 0, 0, 0, -2118.0000, -2476.1400, 30.4650, 0.0000, 0.0000, -131.0000, 1),
    (47, 1300, 0, 0, 0, -2197.0000, -2269.3900, 30.0150, 0.0000, 0.0000, 140.1000, 1),
    (48, 1300, 0, 0, 0, -1570.8300, -2726.3400, 48.0869, 0.0000, 0.0000, -33.7000, 1),
    (49, 1300, 0, 0, 0, 126.3340, -1865.2300, 2.3705, 0.0000, 0.0000, 0.0000, 1),
    (50, 1300, 0, 0, 0, 153.4130, -1967.2200, 3.1134, 0.0000, 0.0000, 0.0000, 1),
    (51, 1227, 0, 0, 0, 311.8900, -1797.8700, 4.3990, 0.0000, 0.0000, 178.8000, 1),
    (52, 1300, 0, 0, 0, 651.1220, -1873.0100, 4.8409, 0.0000, 0.0000, 0.0000, 1),
    (53, 1300, 0, 0, 0, 1091.7800, -1223.1800, 15.1903, 0.0000, 0.0000, 0.0000, 1),
    (54, 1300, 0, 0, 0, 1684.2000, -1093.0400, 23.4362, 0.0000, 0.0000, 45.9000, 1),
    (55, 1300, 187, 0, 0, 2402.1800, -1377.6700, 23.6895, 0.0000, 0.0000, 0.0000, 1),
    (56, 1300, 0, 0, 0, 2793.4800, -1080.6100, 30.0987, 0.0000, 0.0000, 0.0000, 1),
    (57, 1300, 0, 0, 0, -82.8607, -1183.8800, 1.1200, 0.0000, 0.0000, -24.1000, 1),
    (58, 1300, 0, 0, 0, 595.9850, -1497.3000, 14.5432, 0.0000, 0.0000, 0.0000, 1),
    (59, 1300, 187, 0, 0, 1928.9400, -1785.5300, 12.9028, 0.0000, 0.0000, 0.0000, 1),
    (60, 1300, 187, 0, 0, 2117.7900, -1910.7100, 12.9828, 0.0000, 0.0000, 0.0000, 1),
    (61, 1300, 187, 0, 0, 2173.3700, -1786.8300, 12.9117, 0.0000, 0.0000, 0.0000, 1),
    (62, 1300, 0, 0, 0, 2235.8600, -1150.1800, 25.1969, 0.0000, 0.0000, 0.0000, 1),
    (63, 1300, 300, 0, 0, 1303.5800, -1868.1200, 13.0069, 0.0000, 0.0000, -88.7000, 1),
    (64, 1227, 187, 0, 0, 418.1090, -1320.2700, 14.7344, 0.0000, 0.0000, -60.0000, 1),
    (65, 1227, 187, 0, 0, 51.2451, 1225.4700, 18.7604, 0.0000, 0.0000, -90.0000, 1),
    (66, 1300, 0, 0, 0, 2497.5400, -1687.9000, 12.8406, -0.9000, 0.0000, 9.6000, 1),
    (67, 1227, 0, 0, 0, -2172.4400, 701.9440, 53.5906, 0.0000, 0.0000, -90.0000, 1),
    (68, 1300, 0, 0, 0, 328.0820, 1836.0700, 7.1074, 0.0000, 0.0000, 90.0000, 1),
    (69, 1300, 0, 0, 0, 1181.1300, -1333.3100, 12.9317, -0.2000, -0.3000, -92.5000, 1),
    (70, 1300, 0, 0, 0, -2413.0300, 505.2110, 29.4381, 0.0000, 0.0000, 23.2000, 1),
    (71, 1344, 0, 0, 0, 1542.9800, -1664.9200, 13.2653, 0.0000, 0.0000, -89.3000, 1),
    (72, 1300, 0, 0, 0, 1266.2400, -1295.3400, 1060.4900, 0.0000, 0.0000, 0.0000, 1),
    (73, 1300, 0, 0, 0, 122.7650, 1930.5700, 18.5294, 0.0000, 0.0000, 0.0000, 1),
    (74, 1300, 0, 0, 0, 1022.4100, 1680.5700, -83.7005, 0.0000, 0.0000, 0.0000, 1),
    (75, 1300, 187, 0, 0, -76.7686, 1067.7700, 19.3422, 0.0000, 0.0000, 10.0000, 1),
    (76, 1300, 187, 0, 0, 647.6990, -1525.7200, 14.7395, 0.0000, 0.0000, 90.0000, 1),
    (77, 1300, 187, 0, 0, 2022.6000, -1419.4600, 16.3922, 0.0000, 0.0000, 0.0000, 1),
    (78, 1300, 187, 0, 0, 564.8160, -1810.2500, 6.3792, 0.0000, 0.0000, 0.0000, 1)
ON DUPLICATE KEY UPDATE
    model_id      = VALUES(model_id),
    interior      = VALUES(interior),
    virtual_world = VALUES(virtual_world),
    pos_x         = VALUES(pos_x),
    pos_y         = VALUES(pos_y),
    pos_z         = VALUES(pos_z),
    rot_x         = VALUES(rot_x),
    rot_y         = VALUES(rot_y),
    rot_z         = VALUES(rot_z),
    active        = VALUES(active);

-- 4. Tabel 15 Titik Panel Listrik (socket)
CREATE TABLE IF NOT EXISTS socket (
    id INT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL DEFAULT 0,
    pos_y FLOAT NOT NULL DEFAULT 0,
    pos_z FLOAT NOT NULL DEFAULT 0,
    rot_a FLOAT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id),
    KEY idx_socket_active (active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO socket (id, pos_x, pos_y, pos_z, rot_a, interior, virtual_world, active) VALUES
    ( 1, 360.7240, -2042.3600, 7.3359, 447.9350, 0, 0, 1),
    ( 2, 360.7190, -2040.3300, 7.3359, 448.4610, 0, 0, 1),
    ( 3, 1681.7200, 1454.0400, 10.2727, 452.0100, 0, 0, 1),
    ( 4, 2038.2200, -1408.7900, 16.6641, 269.1750, 0, 0, 1),
    ( 5, 1538.6200, -1661.1000, 13.0469, 267.1390, 0, 0, 1),
    ( 6, 283.7930, 1828.8400, 7.5757, 445.9870, 0, 0, 1),
    ( 7, 1238.7800, -2041.4500, 59.3679, 447.3160, 0, 0, 1),
    ( 8, 79.7126, -1608.6500, 11.4315, 355.4920, 0, 0, 1),
    ( 9, 225.9600, 1865.6500, 12.6406, 264.0980, 0, 0, 1),
    (10, 2423.2000, -1246.8700, 23.3314, 363.6850, 0, 0, 1),
    (11, 2424.9600, -1246.8700, 23.3400, 363.7900, 0, 0, 1),
    (12, 1694.8000, -2334.6000, 13.0469, 539.3730, 0, 0, 1),
    (13, 1692.4900, -2334.6000, 13.0469, 539.3730, 0, 0, 1),
    (14, 1664.6000, -1722.5800, 19.9844, 181.8640, 0, 0, 1),
    (15, 614.6230, -1686.1000, 15.7365, 444.5120, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    pos_x         = VALUES(pos_x),
    pos_y         = VALUES(pos_y),
    pos_z         = VALUES(pos_z),
    rot_a         = VALUES(rot_a),
    interior      = VALUES(interior),
    virtual_world = VALUES(virtual_world),
    active        = VALUES(active);

-- 5. Sinkronisasi Katalog Item Fase 3C (#50..#55, #58, #68..#73, #81..#84, + #111 Beton)
INSERT INTO items (
    id, code, display_name, max_stack,
    heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief,
    category, weight_gram, icon_file, world_model, description, droppable, storable
) VALUES
    ( 50, 'bibit_padi',        'Bibit Padi',             30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  100, '',               2663, 'Bibit padi siap tanam di lahan pertanian.', 1, 1),
    ( 51, 'bibit_cabe',        'Bibit Cabe',             30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  100, '',               2663, 'Bibit cabai siap tanam di lahan pertanian.', 1, 1),
    ( 52, 'bibit_tebu',        'Bibit Tebu',             30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  100, '',               2663, 'Bibit tebu siap tanam di lahan pertanian.', 1, 1),
    ( 53, 'padi',              'Padi Panen',             25, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  300, '',                804, 'Hasil panen padi. Setor ke Lumbung atau jual di Pasar.', 1, 1),
    ( 54, 'cabe',              'Cabai Segar',            25, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  200, '',               2253, 'Hasil panen cabai segar untuk Lumbung atau Pasar.', 1, 1),
    ( 55, 'tebu',              'Batang Tebu',            25, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  350, '',                806, 'Hasil panen tebu untuk Lumbung atau Pasar.', 1, 1),
    ( 58, 'sampah_makanan',    'Sampah Makanan',         25, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  200, 'garbage.png',    2840, 'Limbah organik untuk didaur ulang.', 1, 1),
    ( 68, 'pancingan',         'Alat Pancing',            2, 0.0, 0.0, 0.0, 0.0, 0.0, 'tool',      800, '',              18632, 'Joran pancing lengkap untuk memancing di laut/danau.', 1, 1),
    ( 69, 'umpan_ikan',        'Umpan Pancing',          50, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',   40, '',               1603, 'Umpan pancing untuk menangkap ikan.', 1, 1),
    ( 70, 'ikan_laut',         'Ikan Laut Segar',        20, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  400, '',              19630, 'Hasil tangkapan ikan laut siap jual di Pasar Ikan.', 1, 1),
    ( 71, 'ikan_tawar',        'Ikan Air Tawar',         20, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  350, '',               1599, 'Hasil pancingan air tawar untuk Pasar Ikan.', 1, 1),
    ( 72, 'ikan_hiu',          'Ikan Hiu',                5, 0.0, 0.0, 0.0, 0.0, 0.0, 'illegal',  1800, '',               1608, 'Tangkapan satwa laut langka bernilai tinggi.', 1, 1),
    ( 73, 'penyu',             'Penyu Langka',            5, 0.0, 0.0, 0.0, 0.0, 0.0, 'illegal',  1500, '',               1609, 'Satwa laut langka dilindungi.', 1, 1),
    ( 81, 'botol_bekas',       'Botol Bekas',            30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  150, 'garbage.png',   19570, 'Rongsokan botol untuk didaur ulang di Recycler.', 1, 1),
    ( 82, 'plastik_bekas',     'Plastik Daur Ulang',     30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  150, 'garbage.png',    1264, 'Bahan plastik olahan hasil mesin daur ulang.', 1, 1),
    ( 83, 'kaca_bekas',        'Kaca Daur Ulang',        30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  200, 'scrapmetal.png', 1649, 'Material kaca hasil daur ulang untuk Pasar.', 1, 1),
    ( 84, 'karet_mentah',      'Karet Mentah',           30, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  220, 'scrapmetal.png', 1316, 'Bahan karet hasil daur ulang untuk Pasar.', 1, 1),
    (111, 'beton_campuran',    'Adonan Beton Siap Cor',  20, 0.0, 0.0, 0.0, 0.0, 0.0, 'material',  500, 'scrapmetal.png', 2912, 'Adonan beton mutu tinggi hasil racikan Batching Plant Mixer.', 1, 1)
ON DUPLICATE KEY UPDATE
    code = VALUES(code),
    display_name = VALUES(display_name),
    max_stack = VALUES(max_stack),
    category = VALUES(category),
    weight_gram = VALUES(weight_gram),
    icon_file = VALUES(icon_file),
    world_model = VALUES(world_model),
    description = VALUES(description),
    droppable = VALUES(droppable),
    storable = VALUES(storable);

-- 6. Tambahan Harga Pasar Kota (id = 28..40, tidak menimpa id = 1..27)
INSERT INTO pasar_prices (id, pasar_type, item_id, sell_price, active) VALUES
    -- Petani -> Pasar Susu & Pangan (pasar_type = 1, Kios #5)
    (28, 1,  53, 135, 1),
    (29, 1,  54, 150, 1),
    (30, 1,  55, 140, 1),

    -- Nelayan -> Pasar Ikan Nelayan (pasar_type = 9, Kios #8)
    (31, 9,  70, 185, 1),
    (32, 9,  71, 145, 1),
    (33, 9,  72, 420, 1),
    (34, 9,  73, 390, 1),

    -- Recycler -> Pasar Hasil Daur (pasar_type = 5, Kios #2)
    (35, 5,  58,  35, 1),
    (36, 5,  81,  45, 1),
    (37, 5,  82, 145, 1),
    (38, 5,  83, 160, 1),
    (39, 5,  84, 170, 1),

    -- Mixer Beton -> Pasar Hasil Tambang & Material (pasar_type = 2, Kios #3)
    (40, 2, 111, 210, 1)
ON DUPLICATE KEY UPDATE
    pasar_type = VALUES(pasar_type),
    item_id    = VALUES(item_id),
    sell_price = VALUES(sell_price),
    active     = VALUES(active);
