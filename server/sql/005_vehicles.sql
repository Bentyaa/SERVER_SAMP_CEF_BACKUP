-- Migrasi 005 — Sistem Kendaraan Lengkap (Kota Impian Roleplay — Fase M3)
-- Sumber koordinat & katalog: GM-HOPE-3.0 (`hope3.0.sql`, `showroom_functions.inc`,
-- `fuel_functions.inc`, `dyn_rental.inc`, `player_asuransi.inc`), direbrand 100% ke Kota Impian.
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Lakukan backup database terlebih dahulu (`mysqldump --result-file=...`).
--   2. Jalankan migrasi ini secara manual sebagai `root` (jalankan 2x untuk verifikasi idempoten).
--   3. Hanya membuat & mengisi 6 tabel kendaraan baru; tidak menyentuh 6 tabel audit/moderasi terlindungi.

-- 1. Kendaraan Milik Karakter (`vehicles` — persisten, soft-sell via sold_at, 0 DELETE)
CREATE TABLE IF NOT EXISTS vehicles (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    owner_char_id INT UNSIGNED NOT NULL,
    model SMALLINT UNSIGNED NOT NULL,
    name VARCHAR(48) NOT NULL,
    plate VARCHAR(16) NOT NULL DEFAULT 'KI-0000',
    color1 SMALLINT NOT NULL DEFAULT 1,
    color2 SMALLINT NOT NULL DEFAULT 1,
    fuel TINYINT UNSIGNED NOT NULL DEFAULT 100,
    health FLOAT NOT NULL DEFAULT 1000.0,
    pos_x FLOAT NOT NULL DEFAULT 400.109,
    pos_y FLOAT NOT NULL DEFAULT -1321.088,
    pos_z FLOAT NOT NULL DEFAULT 14.943,
    pos_a FLOAT NOT NULL DEFAULT 200.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    locked TINYINT(1) NOT NULL DEFAULT 0,
    parked_garage_id INT UNSIGNED NULL DEFAULT NULL,
    in_insurance TINYINT(1) NOT NULL DEFAULT 0,
    insurance_slots TINYINT UNSIGNED NOT NULL DEFAULT 3,
    insurance_ready_at DATETIME NULL DEFAULT NULL,
    purchase_price INT UNSIGNED NOT NULL DEFAULT 0,
    trunk_slots TINYINT UNSIGNED NOT NULL DEFAULT 15,
    trunk_weight_gram INT UNSIGNED NOT NULL DEFAULT 30000,
    sold_at DATETIME NULL DEFAULT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_vehicles_owner_active (owner_char_id, sold_at),
    KEY idx_vehicles_garage (parked_garage_id),
    CONSTRAINT fk_vehicles_owner_char FOREIGN KEY (owner_char_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Katalog Showroom (`vehicle_catalog` — 62 model exact harga GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS vehicle_catalog (
    id INT UNSIGNED NOT NULL,
    model SMALLINT UNSIGNED NOT NULL,
    name VARCHAR(48) NOT NULL,
    category VARCHAR(24) NOT NULL,
    price INT UNSIGNED NOT NULL,
    trunk_slots TINYINT UNSIGNED NOT NULL DEFAULT 15,
    trunk_weight_gram INT UNSIGNED NOT NULL DEFAULT 30000,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_vehicle_catalog_model (model),
    KEY idx_vehicle_catalog_cat (category, active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO vehicle_catalog (id, model, name, category, price, trunk_slots, trunk_weight_gram, active) VALUES
    -- Motor & Sepeda (10)
    ( 1, 509, 'Bike',           'motor',     200,  0,     0, 1),
    ( 2, 481, 'BMX',            'motor',     250,  0,     0, 1),
    ( 3, 510, 'Mountain Bike',  'motor',     500,  0,     0, 1),
    ( 4, 462, 'Faggio',         'motor',     700,  6, 10000, 1),
    ( 5, 468, 'Sanchez',        'motor',    4000,  6, 10000, 1),
    ( 6, 586, 'Wayfarer',       'motor',   11000,  8, 15000, 1),
    ( 7, 461, 'PCJ-600',        'motor',   11100,  6, 10000, 1),
    ( 8, 581, 'BF-400',         'motor',   11200,  6, 10000, 1),
    ( 9, 521, 'FCR-900',        'motor',   11450,  6, 10000, 1),
    (10, 463, 'Freeway',        'motor',   11700,  8, 15000, 1),
    -- Truk Ringan & Vans (8)
    (11, 440, 'Rumpo',          'truk',    21800, 24, 60000, 1),
    (12, 478, 'Walton',         'truk',    21900, 24, 60000, 1),
    (13, 413, 'Pony',           'truk',    22000, 24, 60000, 1),
    (14, 418, 'Moonbeam',       'truk',    22000, 22, 55000, 1),
    (15, 543, 'Sadler',         'truk',    22100, 24, 60000, 1),
    (16, 422, 'Bobcat',         'truk',    22250, 24, 60000, 1),
    (17, 482, 'Burrito',        'truk',    22500, 26, 65000, 1),
    (18, 554, 'Yosemite',       'truk',    22750, 26, 65000, 1),
    -- SUV & Wagon (7)
    (19, 479, 'Regina',         'suv',     21800, 20, 45000, 1),
    (20, 404, 'Perennial',      'suv',     21900, 20, 45000, 1),
    (21, 458, 'Solair',         'suv',     22000, 20, 45000, 1),
    (22, 505, 'Rancher',        'suv',     22100, 22, 50000, 1),
    (23, 579, 'Huntley',        'suv',     22250, 22, 50000, 1),
    (24, 400, 'Landstalker',    'suv',     22500, 22, 50000, 1),
    (25, 589, 'Club',           'suv',     22750, 16, 35000, 1),
    -- Classic & Lowrider (6)
    (26, 576, 'Tornado',        'classic', 21950, 15, 30000, 1),
    (27, 567, 'Savanna',        'classic', 22000, 15, 30000, 1),
    (28, 412, 'Voodoo',         'classic', 22100, 15, 30000, 1),
    (29, 536, 'Blade',          'classic', 22150, 15, 30000, 1),
    (30, 534, 'Remington',      'classic', 22350, 15, 30000, 1),
    (31, 575, 'Broadway',       'classic', 22700, 15, 30000, 1),
    -- 2 Pintu & Compact (13)
    (32, 527, 'Cadrona',        'compact', 22650, 12, 25000, 1),
    (33, 545, 'Hustler',        'compact', 22700, 12, 25000, 1),
    (34, 419, 'Esperanto',      'compact', 22900, 12, 25000, 1),
    (35, 526, 'Fortune',        'compact', 22900, 12, 25000, 1),
    (36, 600, 'Picador',        'compact', 22900, 18, 40000, 1),
    (37, 587, 'Euros',          'compact', 23050, 12, 25000, 1),
    (38, 474, 'Hermes',         'compact', 23050, 12, 25000, 1),
    (39, 518, 'Buccaneer',      'compact', 23150, 12, 25000, 1),
    (40, 496, 'Blista Compact', 'compact', 23250, 12, 25000, 1),
    (41, 401, 'Bravura',        'compact', 23400, 12, 25000, 1),
    (42, 602, 'Alpha',          'compact', 23450, 12, 25000, 1),
    (43, 533, 'Feltzer',        'compact', 23500, 12, 25000, 1),
    (44, 517, 'Majestic',       'compact', 23850, 14, 28000, 1),
    -- 4 Pintu & Luxury (18)
    (45, 529, 'Willard',        'luxury',  22500, 16, 35000, 1),
    (46, 492, 'Greenwood',      'luxury',  22650, 16, 35000, 1),
    (47, 547, 'Primo',          'luxury',  22700, 16, 35000, 1),
    (48, 546, 'Intruder',       'luxury',  22750, 16, 35000, 1),
    (49, 551, 'Merit',          'luxury',  22900, 16, 35000, 1),
    (50, 467, 'Oceanic',        'luxury',  22900, 16, 35000, 1),
    (51, 540, 'Vincent',        'luxury',  22900, 16, 35000, 1),
    (52, 566, 'Tahoma',         'luxury',  23000, 16, 35000, 1),
    (53, 516, 'Nebula',         'luxury',  23050, 16, 35000, 1),
    (54, 580, 'Stafford',       'luxury',  23050, 18, 38000, 1),
    (55, 421, 'Washington',     'luxury',  23100, 18, 38000, 1),
    (56, 466, 'Glendale',       'luxury',  23150, 16, 35000, 1),
    (57, 507, 'Elegant',        'luxury',  23250, 18, 38000, 1),
    (58, 585, 'Emperor',        'luxury',  23400, 18, 38000, 1),
    (59, 445, 'Admiral',        'luxury',  23450, 18, 38000, 1),
    (60, 426, 'Premier',        'luxury',  23500, 18, 38000, 1),
    (61, 550, 'Sunrise',        'luxury',  23850, 18, 38000, 1),
    (62, 560, 'Sultan',         'luxury',  27500, 20, 40000, 1)
ON DUPLICATE KEY UPDATE
    model = VALUES(model),
    name = VALUES(name),
    category = VALUES(category),
    price = VALUES(price),
    trunk_slots = VALUES(trunk_slots),
    trunk_weight_gram = VALUES(trunk_weight_gram),
    active = VALUES(active);

-- 3. 36 Garasi Umum Kota (`public_garages` — exact GM-HOPE-3.0 `public_garage` IDs 0..35 -> 1..36)
CREATE TABLE IF NOT EXISTS public_garages (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO public_garages (id, name, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world) VALUES
    ( 1, 'Garasi Umum',       2006.6500, -1414.1500,  16.9922,  2001.6900, -1423.2400,  16.6665, 190.403, 0, 0),
    ( 2, 'Terminal Desa',      128.4000,  -273.5010,   1.5781,   130.0870,  -256.6180,   1.5781,  84.564, 0, 0),
    ( 3, 'Karnaval Pantai',    367.8660, -2043.6500,   7.6719,   371.9820, -2044.2900,   7.6719, 342.618, 0, 0),
    ( 4, 'Karnaval Utara',    2271.2300,   579.7010,  10.8300,  2294.0200,   554.8230,  10.8300,   8.222, 0, 0),
    ( 5, 'Bengkel Kota',       -81.5664,  1077.4400,  19.7422,   -81.1177,  1088.5100,  19.7380, 351.486, 0, 0),
    ( 6, 'Garasi Pantai',      325.2950, -1801.0100,   4.6522,   348.6610, -1803.7400,   4.6952, 358.134, 0, 0),
    ( 7, 'Garasi PD',          655.1200, -1469.2900,  15.4395,   657.2580, -1461.4000,  15.4395,  89.744, 0, 0),
    ( 8, 'Garasi Pasar',       900.1980, -1173.0900,  16.9766,   887.6650, -1218.0800,  16.9766, 274.251, 0, 0),
    ( 9, 'Bahamas LS',        2432.0100, -1232.2300,  24.9489,  2413.5700, -1229.7600,  24.3218, 180.056, 0, 0),
    (10, 'Bahamas LV',        2215.1500,  1862.3700,  10.8203,  2215.6700,  1816.6300,  10.8203,   1.668, 0, 0),
    (11, 'Bahamas SF',       -2457.8900,   735.4380,  35.0156, -2427.5000,   736.2010,  35.0156, 173.412, 0, 0),
    (12, 'Garasi Bank LV',    2174.5100,  1001.3100,  10.8203,  2151.8200,  1009.6900,  10.8203, 165.476, 0, 0),
    (13, 'Job Listrik',      -2525.2100,  -612.3530, 132.5620, -2505.8200,  -606.4310, 132.5620, 172.153, 0, 0),
    (14, 'Peternakan Ayam 1', 1555.5900,    35.5081,  24.1641,  1581.8000,    36.2916,  24.5714,  27.586, 0, 0),
    (15, 'Peternakan Ayam 2', 1909.9500,   168.7750,  37.1855,  1899.0800,   144.1990,  35.5722,  58.058, 0, 0),
    (16, 'Tukang Kayu',       -454.7500,   -59.6415,  59.7452,  -461.9360,   -79.0665,  59.9286,   5.088, 0, 0),
    (17, 'Tambang #1',         674.1920,   885.4030, -40.0818,   672.7040,   903.9720, -40.3984,  90.621, 0, 0),
    (18, 'Tambang #2',        -357.0360,  1161.7400,  19.7422,  -340.5670,  1173.1600,  19.7361, 182.786, 0, 0),
    (19, 'Tambang #3',        2202.1400, -2234.3300,  13.5469,  2205.9800, -2260.2500,  13.5469, 323.935, 0, 0),
    (20, 'Penjahit #1',       2348.0800,  -105.2320,  26.6180,  2361.0000,   -96.3645,  26.8807,  53.782, 0, 0),
    (21, 'Penjahit #2',        663.8120,  -584.2560,  16.3359,   630.6300,  -601.7120,  16.3359, 270.046, 0, 0),
    (22, 'Recycler #1',       2309.3800,  2759.3000,  10.8203,  2303.9900,  2786.1500,  10.8203, 192.090, 0, 0),
    (23, 'Recycler #2',        -10.4415,  1374.3700,   9.1719,   -14.0848,  1392.0900,   9.1719,  78.854, 0, 0),
    (24, 'Minyak #1',          505.1330,  1268.6200,   9.4842,   477.4940,  1275.8400,   9.3949, 147.153, 0, 0),
    (25, 'Minyak #2',          496.3720,  1504.6000,   1.0000,   518.3790,  1517.3600,   1.0000, 303.020, 0, 0),
    (26, 'Minyak #3',          273.6370,  1383.4400,  10.5859,   268.5890,  1411.4400,  10.4633, 261.813, 0, 0),
    (27, 'Minyak #4',         1927.2400, -1808.1200,  13.6052,  1939.0600, -1812.7800,  13.6152, 261.431, 0, 0),
    (28, 'Nelayan #1',         155.3490, -1862.0000,   3.7734,   155.3780, -1852.2700,   3.7734, 352.964, 0, 0),
    (29, 'Garasi Trans',      1515.5300, -2212.4200,  13.5469,  1514.5900, -2223.9300,  13.5469, 277.945, 0, 0),
    (30, 'Garasi Pedagang',    546.1130, -1767.9600,   5.7512,   503.4600, -1775.6600,   5.6041,  89.702, 0, 0),
    (31, 'Pemerintah',        1420.8800, -1764.6500,  13.5469,  1426.8900, -1779.5200,  13.5469,  93.299, 0, 0),
    (32, 'Garasi Kargo',     -1724.0200,    80.0166,   3.5547, -1726.4400,    66.0752,   3.5547, 191.614, 0, 0),
    (33, 'Gedung Serbaguna',   825.7820, -1991.5800,  12.8672,   836.5590, -1987.6600,  12.8672,  20.622, 0, 0),
    (34, 'Garasi Dealer',      412.1830, -1316.4800,  14.9226,   414.7720, -1327.1000,  14.9208, 210.774, 0, 0),
    (35, 'Garasi Umum Timur', 2217.0800, -1164.3600,  25.7266,  2225.1400, -1160.6800,  25.7417, 359.801, 0, 0),
    (36, 'Garasi RS',          395.6970, -1536.9900,  32.2663,   401.8100, -1529.8700,  32.2734,  43.785, 0, 0)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    spawn_x = VALUES(spawn_x),
    spawn_y = VALUES(spawn_y),
    spawn_z = VALUES(spawn_z),
    spawn_a = VALUES(spawn_a),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 4. 17 Stasiun SPBU (`fuel_stations` — mencakup seluruh 140 pompa dari `fuel_functions.inc`)
CREATE TABLE IF NOT EXISTS fuel_stations (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    radius FLOAT NOT NULL DEFAULT 14.0,
    price_per_pct SMALLINT UNSIGNED NOT NULL DEFAULT 10,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO fuel_stations (id, name, pos_x, pos_y, pos_z, radius, price_per_pct, interior, virtual_world) VALUES
    ( 1, 'SPBU Montgomery',         1382.0200,   459.6800, 20.0300, 12.0, 10, 0, 0),
    ( 2, 'SPBU Temple LS',          1004.0100,  -936.8000, 42.1800, 15.0, 10, 0, 0),
    ( 3, 'SPBU Whetstone',         -1605.6800, -2714.4100, 48.5400, 18.0, 10, 0, 0),
    ( 4, 'SPBU Angel Pine',        -2244.1900, -2560.9800, 31.9200, 12.0, 10, 0, 0),
    ( 5, 'SPBU Flint Highway',       -91.1800, -1168.0200,  2.2400, 16.0, 10, 0, 0),
    ( 6, 'SPBU Dillimore',           655.6300,  -565.0600, 16.3400, 13.0, 10, 0, 0),
    ( 7, 'SPBU Idlewood LS',        1941.5200, -1772.8400, 13.3900, 15.0, 10, 0, 0),
    ( 8, 'SPBU Blueberry',            54.0100,  -299.4600,  1.6500, 10.0, 10, 0, 0),
    ( 9, 'SPBU Come-A-Lot LV',      2114.9200,   920.1100, 10.8200, 16.0, 10, 0, 0),
    (10, 'SPBU Redsands LV',        1596.1500,  2199.0000, 10.8200, 16.0, 10, 0, 0),
    (11, 'SPBU Bone County',         613.7600,  1692.4200,  6.9900, 24.0, 10, 0, 0),
    (12, 'SPBU El Quebrados',      -1328.1900,  2677.4400, 50.0600, 16.0, 10, 0, 0),
    (13, 'SPBU Juniper Hollow SF', -2410.9500,   976.2100, 45.3000, 14.0, 10, 0, 0),
    (14, 'SPBU Tierra Robada',     -1471.3600,  1863.9400, 32.6400, 15.0, 10, 0, 0),
    (15, 'SPBU Fort Carson',          70.3000,  1218.2300, 18.8200, 13.0, 10, 0, 0),
    (16, 'SPBU Easter Basin SF',   -1675.6000,   413.1000,  7.1800, 22.0, 10, 0, 0),
    (17, 'SPBU Pulau Timur',        3525.6400, -1961.3400, 16.0300, 12.0, 10, 0, 0)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    radius = VALUES(radius),
    price_per_pct = VALUES(price_per_pct),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 5. Titik Rental Kendaraan (`vehicle_rentals` — exact Bandara LS dari `bike_rentals`)
CREATE TABLE IF NOT EXISTS vehicle_rentals (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL,
    rent_type TINYINT UNSIGNED NOT NULL DEFAULT 1,
    duration_sec INT UNSIGNED NOT NULL DEFAULT 4500,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO vehicle_rentals (id, name, rent_type, duration_sec, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world) VALUES
    (1, 'Rental Bandara LS', 1, 4500, 1637.1000, -2307.0200, 13.5946, 1640.3300, -2306.6900, 13.5946, 181.751, 0, 0)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    rent_type = VALUES(rent_type),
    duration_sec = VALUES(duration_sec),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    spawn_x = VALUES(spawn_x),
    spawn_y = VALUES(spawn_y),
    spawn_z = VALUES(spawn_z),
    spawn_a = VALUES(spawn_a),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 6. Kantor Asuransi Kendaraan (`insurance_offices` — exact 2 titik LS & LV dari `player_asuransi.inc`)
CREATE TABLE IF NOT EXISTS insurance_offices (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL,
    claim_fee INT UNSIGNED NOT NULL DEFAULT 700,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO insurance_offices (id, name, claim_fee, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world) VALUES
    (1, 'Asuransi Kendaraan LS', 700, 2792.8000, -1087.5990, 30.8180, 2816.7820, -1089.6060, 30.5050, 115.353, 0, 0),
    (2, 'Asuransi Kendaraan LV', 700,   51.3536,  1222.1011, 18.9170,   38.8462,  1226.8042, 18.8938, 183.293, 0, 0)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    claim_fee = VALUES(claim_fee),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    spawn_x = VALUES(spawn_x),
    spawn_y = VALUES(spawn_y),
    spawn_z = VALUES(spawn_z),
    spawn_a = VALUES(spawn_a),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);
