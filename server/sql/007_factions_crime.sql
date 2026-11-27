-- Migrasi 007 — Sistem Faksi Inti (8 Faksi + Brankas Terpadu `storages` + MDC) & Kriminal (Fase M6)
-- Sumber koordinat: GM-HOPE-3.0 (`sapd_functions.inc`, `ems.inc`, `pemerintah_functions.inc`,
-- `bengkel_functions.inc`, `lounges_vars.inc`, `gojek_functions.inc`, `trans_functions.inc`,
-- serta tabel `robbery`, `ladang`, `uranium`, `hunting` di `hope3.0.sql`), direbrand 100% ke Kota Impian Roleplay.
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Lakukan backup database terlebih dahulu (`mysqldump --result-file=...`).
--   2. Jalankan migrasi ini secara manual sebagai `root` (jalankan 2x untuk verifikasi idempoten).
--   3. TIDAK menyentuh 6 tabel audit/moderasi terlindungi dan TIDAK mengubah item ID 1..14.

-- 1. Tambah kolom Faksi, Penjara IC (waktu DB), Lisensi & Wanted pada `characters`
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS faction_id TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER has_ktp,
    ADD COLUMN IF NOT EXISTS faction_rank TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER faction_id,
    ADD COLUMN IF NOT EXISTS ic_jail_expires_at DATETIME NULL DEFAULT NULL AFTER faction_rank,
    ADD COLUMN IF NOT EXISTS ic_jail_reason VARCHAR(160) NOT NULL DEFAULT '' AFTER ic_jail_expires_at,
    ADD COLUMN IF NOT EXISTS has_sim TINYINT(1) NOT NULL DEFAULT 0 AFTER ic_jail_reason,
    ADD COLUMN IF NOT EXISTS has_hunt_license TINYINT(1) NOT NULL DEFAULT 0 AFTER has_sim,
    ADD COLUMN IF NOT EXISTS has_bpjs TINYINT(1) NOT NULL DEFAULT 0 AFTER has_hunt_license,
    ADD COLUMN IF NOT EXISTS wanted_level TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER has_bpjs;

-- 2. Tabel Master 8 Faksi Resmi (7 Faksi Legal + 1 Families/Badside)
CREATE TABLE IF NOT EXISTS factions (
    id TINYINT UNSIGNED NOT NULL,
    code VARCHAR(24) NOT NULL,
    name VARCHAR(64) NOT NULL,
    short_tag VARCHAR(16) NOT NULL,
    color_hex VARCHAR(16) NOT NULL DEFAULT '#38BDF8',
    vault_balance INT UNSIGNED NOT NULL DEFAULT 0,
    duty_x FLOAT NOT NULL,
    duty_y FLOAT NOT NULL,
    duty_z FLOAT NOT NULL,
    brankas_x FLOAT NOT NULL,
    brankas_y FLOAT NOT NULL,
    brankas_z FLOAT NOT NULL,
    garage_x FLOAT NOT NULL,
    garage_y FLOAT NOT NULL,
    garage_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    duty_skin SMALLINT UNSIGNED NOT NULL DEFAULT 299,
    veh_model SMALLINT UNSIGNED NOT NULL DEFAULT 596,
    veh_color1 SMALLINT NOT NULL DEFAULT 0,
    veh_color2 SMALLINT NOT NULL DEFAULT 1,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_factions_code (code)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO factions
    (id, code, name, short_tag, color_hex, vault_balance, duty_x, duty_y, duty_z, brankas_x, brankas_y, brankas_z, garage_x, garage_y, garage_z, spawn_x, spawn_y, spawn_z, spawn_a, duty_skin, veh_model, veh_color1, veh_color2, active)
VALUES
    (1, 'sapd',       'Kepolisian Kota Impian',   'SAPD',     '#38BDF8', 500000,   674.7140, -1501.0100, 17.4980,   658.8980, -1516.0830, 20.9640,   659.1280, -1542.2590, 15.4390,   659.1280, -1542.2590, 15.4390,  92.4000, 280, 596,  0,  1, 1),
    (2, 'ems',        'Medis Kota Impian',        'EMS',      '#F43F5E', 350000,   300.0843, -1522.0842, 36.4325,   309.1397, -1537.8535, 36.4325,  2033.4890, -1433.9210, 17.2040,  2033.4890, -1433.9210, 17.2040, 179.4130, 274, 416,  1,  3, 1),
    (3, 'pemerintah', 'Pemerintah Kota Impian',   'PEMDA',    '#F5C842', 750000,  1483.5918, -1804.9786, 13.6628,  1508.7029, -1812.6453, 13.7228,  1423.3306, -1777.9012, 13.5669,  1434.4729, -1766.1222, 13.5669, 181.0115, 147, 409,  0,  0, 1),
    (4, 'bengkel',    'Bengkel Kota Impian',      'MEKANIK',  '#F59E0B', 400000,   -63.4093,   998.6364, 20.2014,   -55.8465,  1011.4169, 20.2014,   -84.8240,  1043.5159, 19.7411,   -84.8240,  1043.5159, 19.7411,  90.0000,  50, 525,  1,  3, 1),
    (5, 'pedagang',   'Pedagang & Lounge Kota',   'PEDAGANG', '#22C55E', 250000,   578.3531, -1811.1190,  6.9772,   583.6188, -1809.5251,  6.9772,   544.8780, -1814.8928,  6.0625,   542.0328, -1812.4612,  5.7672, 178.5000, 171, 482,  1,  1, 1),
    (6, 'gojek',      'Ojek Online Kota',         'GOJEK',    '#10B981', 150000,  1526.4541, -2162.7046, 13.5798,  1491.5472, -2176.1311, 13.5788,  1501.3788, -2182.6367, 13.5669,  1501.3788, -2182.6367, 13.5669,   0.0000,  23, 461, 86,  1, 1),
    (7, 'trans',      'Transportasi Kota',        'TRANS',    '#A855F7', 200000,  1547.8783, -2163.1912, 13.7381,  1557.0094, -2170.8276, 13.7381,  1501.7401, -2160.7627, 13.5650,  1501.7401, -2160.7627, 13.5650,   0.0000, 255, 420,  6,  6, 1),
    (8, 'families',   'Sindikat Kota Impian',     'FAMILIES', '#EF4444', 150000,  2495.2000, -1690.5000, 14.7656,  2498.5000, -1686.2000, 14.7656,  2506.0000, -1675.0000, 13.3800,  2506.0000, -1675.0000, 13.3800,   0.0000, 106, 560,  0,  0, 1)
ON DUPLICATE KEY UPDATE
    name       = VALUES(name),
    short_tag  = VALUES(short_tag),
    color_hex  = VALUES(color_hex),
    duty_x     = VALUES(duty_x),
    duty_y     = VALUES(duty_y),
    duty_z     = VALUES(duty_z),
    brankas_x  = VALUES(brankas_x),
    brankas_y  = VALUES(brankas_y),
    brankas_z  = VALUES(brankas_z),
    garage_x   = VALUES(garage_x),
    garage_y   = VALUES(garage_y),
    garage_z   = VALUES(garage_z),
    spawn_x    = VALUES(spawn_x),
    spawn_y    = VALUES(spawn_y),
    spawn_z    = VALUES(spawn_z),
    spawn_a    = VALUES(spawn_a),
    duty_skin  = VALUES(duty_skin),
    veh_model  = VALUES(veh_model),
    veh_color1 = VALUES(veh_color1),
    veh_color2 = VALUES(veh_color2),
    active     = VALUES(active);

-- 3. Satukan seluruh 8 Brankas Faksi ke tabel `storages` terpadu (`owner_type='faction'`)
INSERT INTO storages
    (owner_type, owner_id, label, max_slots, max_weight_gram, pos_x, pos_y, pos_z, interior, virtual_world)
VALUES
    ('faction', 1, 'Brankas SAPD',       25, 200000,   658.8980, -1516.0830, 20.9640, 0, 0),
    ('faction', 2, 'Brankas EMS',        25, 200000,   309.1397, -1537.8535, 36.4325, 0, 0),
    ('faction', 3, 'Brankas Pemerintah', 25, 200000,  1508.7029, -1812.6453, 13.7228, 0, 0),
    ('faction', 4, 'Brankas Bengkel',    25, 200000,   -55.8465,  1011.4169, 20.2014, 0, 0),
    ('faction', 5, 'Brankas Pedagang',   25, 200000,   583.6188, -1809.5251,  6.9772, 0, 0),
    ('faction', 6, 'Brankas Gojek',      25, 200000,  1491.5472, -2176.1311, 13.5788, 0, 0),
    ('faction', 7, 'Brankas Trans',      25, 200000,  1557.0094, -2170.8276, 13.7381, 0, 0),
    ('faction', 8, 'Brankas Sindikat',   25, 200000,  2498.5000, -1686.2000, 14.7656, 0, 0)
ON DUPLICATE KEY UPDATE
    label           = VALUES(label),
    max_slots       = VALUES(max_slots),
    max_weight_gram = VALUES(max_weight_gram),
    pos_x           = VALUES(pos_x),
    pos_y           = VALUES(pos_y),
    pos_z           = VALUES(pos_z);

-- 4. Catatan Kriminal / MDC SAPD (`criminal_records`)
CREATE TABLE IF NOT EXISTS criminal_records (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    char_id INT UNSIGNED NOT NULL,
    char_name VARCHAR(32) NOT NULL,
    officer_char_id INT UNSIGNED NULL DEFAULT NULL,
    officer_name VARCHAR(32) NOT NULL,
    offense VARCHAR(160) NOT NULL,
    fine_amount INT UNSIGNED NOT NULL DEFAULT 0,
    jail_minutes SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_crimrec_char (char_id, created_at),
    CONSTRAINT fk_crimrec_char FOREIGN KEY (char_id) REFERENCES characters(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Tambah 7 Item Kriminal, Berburu & Bengkel (ID 15..21 — ID 1..14 tidak disentuh)
INSERT INTO items
    (id, code, display_name, max_stack, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief, category, weight_gram, icon_file, world_model, description, droppable, storable)
VALUES
    (15, 'kanabis_mentah',   'Daun Kanabis',     25, 0.0, 0.0, 0, 0, 0, 'illegal',  200, '', 19473, 'Tanaman ilegal mentah dari ladang tersembunyi. Olah di pos pengolahan.', 1, 1),
    (16, 'kanabis_olah',     'Paket Kanabis',    25, 0.0, 0.0, 0, 0, 0, 'illegal',  150, '',  1279, 'Barang terlarang siap jual di Pengepul Pasar Gelap.', 1, 1),
    (17, 'uranium_mentah',   'Bijih Uranium',    20, 0.0, 0.0, 0, 0, 0, 'illegal',  500, '',  3632, 'Material radioaktif ilegal mentah. Olah di mesin mixer uranium.', 1, 1),
    (18, 'uranium_olah',     'Kapsul Uranium',   20, 0.0, 0.0, 0, 0, 0, 'illegal',  350, '',  1279, 'Kapsul uranium terlarang bernilai tinggi di Pasar Gelap.', 1, 1),
    (19, 'daging_rusa',      'Daging Rusa',      20, 0.0, 0.0, 0, 0, 0, 'material', 400, '',  2804, 'Hasil buruan hutan. Jual legal di Pasar #4 (Pasar Daging/Ayam).', 1, 1),
    (20, 'kulit_rusa',       'Kulit Rusa',       20, 0.0, 0.0, 0, 0, 0, 'material', 300, '',  1279, 'Kulit hasil berburu bernilai tinggi. Jual di Pasar #4.', 1, 1),
    (21, 'komponen_bengkel', 'Komponen Bengkel', 50, 0.0, 0.0, 0, 0, 0, 'tool',     150, '', 19627, 'Suku cadang mekanik untuk perbaikan & pengecatan kendaraan.', 1, 1)
ON DUPLICATE KEY UPDATE
    display_name = VALUES(display_name),
    max_stack    = VALUES(max_stack),
    category     = VALUES(category),
    weight_gram  = VALUES(weight_gram),
    world_model  = VALUES(world_model),
    description  = VALUES(description),
    droppable    = VALUES(droppable),
    storable     = VALUES(storable);

-- Tambahkan tarif jual hasil berburu di Pasar #4 (pasar_type = 4)
INSERT INTO pasar_prices (id, pasar_type, item_id, sell_price, active) VALUES
    (7, 4, 19, 180, 1),
    (8, 4, 20, 220, 1)
ON DUPLICATE KEY UPDATE
    pasar_type = VALUES(pasar_type),
    item_id    = VALUES(item_id),
    sell_price = VALUES(sell_price),
    active     = VALUES(active);

-- 6. 11 Titik Perampokan Brankas Toko (`robbery_points` — exact unique GM-HOPE-3.0 `robbery`)
CREATE TABLE IF NOT EXISTS robbery_points (
    id INT UNSIGNED NOT NULL,
    label VARCHAR(48) NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO robbery_points (id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world, active) VALUES
    ( 1, 'Brankas Toko Mulholland',    1308.9500,  -873.8620, 40.7781,    0.0000, 0, 0, 1),
    ( 2, 'Brankas Toko Blueberry',       27.1736,  -268.2450,  2.8082,  -90.4000, 0, 0, 1),
    ( 3, 'Brankas Toko East LS',       2530.5000, -1538.8700, 25.1781, -179.8000, 0, 0, 1),
    ( 4, 'Brankas Toko San Fierro 1', -2353.6300,  1018.9700, 52.1882,    0.1000, 0, 0, 1),
    ( 5, 'Brankas Toko Fort Carson',     63.1940,  1135.9100, 20.9381,  -93.5000, 0, 0, 1),
    ( 6, 'Brankas Toko Palomino',      2570.8500,    76.1996, 27.8481,    0.0000, 0, 0, 1),
    ( 7, 'Brankas Toko San Fierro 2', -2646.8400,  1344.6800,  8.3743,   90.2000, 0, 0, 1),
    ( 8, 'Brankas Toko Las Venturas',  2321.9700,   960.4960, 12.0781,  -90.7001, 0, 0, 1),
    ( 9, 'Brankas Toko Montgomery',     245.1540,   -55.9351,  1.0576,  179.7000, 0, 0, 1),
    (10, 'Brankas Toko LV Selatan',    2213.2900,   924.7960, 11.2069,    0.0000, 0, 0, 1),
    (11, 'Brankas Toko Angel Pine',   -2192.8000, -2240.8000, 31.1281,  -38.0000, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    label = VALUES(label), pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), rot_z = VALUES(rot_z), active = VALUES(active);

-- 7. 24 Titik Ladang Kanabis (`ladang_points` — exact GM-HOPE-3.0 `ladang`)
CREATE TABLE IF NOT EXISTS ladang_points (
    id INT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_x FLOAT NOT NULL DEFAULT 0.0,
    rot_y FLOAT NOT NULL DEFAULT 0.0,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO ladang_points (id, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world, active) VALUES
    ( 1, 2178.1000, -547.5190, 123.4210,  5.1,   0.0, 0.0, 0, 0, 1),
    ( 2, 2174.1100, -561.0630, 124.9540,  0.2,   0.0, 0.0, 0, 0, 1),
    ( 3, 2168.3700, -552.8860, 125.4840,  0.0,   0.0, 0.0, 0, 0, 1),
    ( 4, 2180.1100, -565.4910, 124.2830, 10.0,   0.0, 0.0, 0, 0, 1),
    ( 5, 2177.1500, -575.0520, 125.2570, 12.5,   0.0, 0.0, 0, 0, 1),
    ( 6, 2186.1400, -578.8610, 124.1230,  0.0,   0.0, 0.0, 0, 0, 1),
    ( 7, 2188.5500, -571.9770, 123.2650,  0.0,   0.0, 0.0, 0, 0, 1),
    ( 8, 2187.9000, -565.5980, 123.0490,  8.8,   0.0, 0.0, 0, 0, 1),
    ( 9, 2190.0500, -556.4670, 122.1700,  0.0,   0.0, 0.0, 0, 0, 1),
    (10, 2196.7800, -545.4460, 119.8400,  0.0,   0.0, 0.0, 0, 0, 1),
    (11, 2197.9800, -531.7780, 117.9040,  0.0, -11.4, 0.0, 0, 0, 1),
    (12, 2216.7800, -533.6870, 118.4430,  0.0,   0.0, 0.0, 0, 0, 1),
    (13, 2221.8200, -550.4240, 120.9690,  0.0,   0.0, 0.0, 0, 0, 1),
    (14, 2230.3100, -566.0710, 123.9740,  0.0,  -4.9, 0.0, 0, 0, 1),
    (15, 2234.6400, -558.2990, 123.7190,  0.0,   0.0, 0.0, 0, 0, 1),
    (16, 2237.4500, -543.5480, 122.2630,  0.0,   0.0, 0.0, 0, 0, 1),
    (17, 2249.5000, -540.4550, 123.5070, -6.4,   0.0, 0.0, 0, 0, 1),
    (18, 2248.7000, -549.7160, 124.4200, -8.6,   0.0, 0.0, 0, 0, 1),
    (19, 2246.4200, -560.2420, 125.3800,  0.0,  -6.7, 0.0, 0, 0, 1),
    (20, 2244.1100, -575.3240, 126.5780,  0.0,   0.0, 0.0, 0, 0, 1),
    (21, 2251.2500, -569.5570, 127.0730,  0.0,   0.0, 0.0, 0, 0, 1),
    (22, 2174.5800, -571.2050, 125.1770,  0.0,   0.0, 0.0, 0, 0, 1),
    (23, 2165.1800, -561.6740, 126.4430,  0.0,   0.0, 0.0, 0, 0, 1),
    (24, 2184.7200, -562.3760, 123.1570,  0.0,   0.0, 0.0, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), active = VALUES(active);

-- 8. 31 Titik Uranium (`uranium_points` — exact GM-HOPE-3.0 `uranium`)
CREATE TABLE IF NOT EXISTS uranium_points (
    id INT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO uranium_points (id, pos_x, pos_y, pos_z, interior, virtual_world, active) VALUES
    ( 1, -1120.4600, -1627.5800, 75.8540, 0, 0, 1),
    ( 2, -1120.4900, -1625.2000, 75.8339, 0, 0, 1),
    ( 3, -1120.5400, -1623.8200, 75.8439, 0, 0, 1),
    ( 4, -1120.5000, -1614.6500, 75.8539, 0, 0, 1),
    ( 5, -1120.5200, -1621.8400, 75.8640, 0, 0, 1),
    ( 6, -1120.5100, -1619.1100, 75.8539, 0, 0, 1),
    ( 7, -1120.5400, -1616.8800, 75.8639, 0, 0, 1),
    ( 8, -1117.4700, -1614.5600, 75.8040, 0, 0, 1),
    ( 9, -1114.7500, -1614.5900, 75.7972, 0, 0, 1),
    (10, -1112.2300, -1615.1000, 75.7972, 0, 0, 1),
    (11, -1109.4300, -1615.2300, 75.8372, 0, 0, 1),
    (12, -1106.5200, -1615.1300, 75.8772, 0, 0, 1),
    (13, -1103.6600, -1614.9400, 75.8572, 0, 0, 1),
    (14, -1100.6200, -1614.5800, 75.8372, 0, 0, 1),
    (15, -1098.1200, -1614.6700, 75.8272, 0, 0, 1),
    (16, -1097.8000, -1627.6200, 75.8372, 0, 0, 1),
    (17, -1100.6500, -1627.4500, 75.8372, 0, 0, 1),
    (18, -1103.7800, -1627.4200, 75.8772, 0, 0, 1),
    (19, -1106.8100, -1627.5400, 75.8272, 0, 0, 1),
    (20, -1110.0600, -1627.6500, 75.8239, 0, 0, 1),
    (21, -1113.3100, -1627.6000, 75.8439, 0, 0, 1),
    (22, -1116.1900, -1627.5500, 75.8339, 0, 0, 1),
    (23, -1118.8300, -1627.5800, 75.8439, 0, 0, 1),
    (24, -1120.4200, -1619.3200, 75.7439, 0, 0, 1),
    (25, -1116.8600, -1639.9000, 75.8072, 0, 0, 1),
    (26, -1116.7900, -1637.9000, 75.7572, 0, 0, 1),
    (27, -1116.8300, -1635.8400, 75.8372, 0, 0, 1),
    (28, -1114.1600, -1634.6700, 75.8472, 0, 0, 1),
    (29, -1111.7000, -1634.4600, 75.8272, 0, 0, 1),
    (30, -1108.7100, -1634.3900, 75.8072, 0, 0, 1),
    (31, -1105.8900, -1634.5000, 75.8972, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), active = VALUES(active);

-- 9. 22 Titik Berburu Rusa (`hunting_points` — exact GM-HOPE-3.0 `hunting`)
CREATE TABLE IF NOT EXISTS hunting_points (
    id INT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_x FLOAT NOT NULL DEFAULT 0.0,
    rot_y FLOAT NOT NULL DEFAULT 0.0,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO hunting_points (id, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world, active) VALUES
    ( 1, -546.0810, -2237.0000, 31.4628,  0.0, -10.0,    0.0, 0, 0, 1),
    ( 2, -586.0000, -2263.0000, 25.0000,  0.0,   0.0,    0.0, 0, 0, 1),
    ( 3, -588.0000, -2290.0000, 26.7600,  0.0,   0.0,    0.0, 0, 0, 1),
    ( 4, -590.0000, -2351.0000, 27.0000,  0.0,   0.0,    0.0, 0, 0, 1),
    ( 5, -583.0000, -2383.0000, 28.0000,  0.0, -13.0,  -34.0, 0, 0, 1),
    ( 6, -609.0000, -2392.0000, 27.0000,  0.0,   0.0,    0.0, 0, 0, 1),
    ( 7, -564.3510, -2400.0000, 45.8716,  0.0, -22.0,    0.0, 0, 0, 1),
    ( 8, -525.0000, -2365.0000, 51.0000,  0.0, -22.0,    0.0, 0, 0, 1),
    ( 9, -520.0000, -2345.0000, 49.0000, -5.0, -23.0,   -2.0, 0, 0, 1),
    (10, -495.7540, -2251.6400, 37.9210,  0.0,   8.3, -172.9, 0, 0, 1),
    (11, -500.9220, -2199.1000, 53.6064,  0.0,  12.0,  -53.0, 0, 0, 1),
    (12, -533.0030, -2208.0600, 42.5260,  0.0,   7.0,  -93.0, 0, 0, 1),
    (13, -531.9230, -2279.9100, 30.8913,  0.0,  -8.0, -128.0, 0, 0, 1),
    (14, -611.0000, -2311.0000, 29.0000,  0.0,   6.0,    0.0, 0, 0, 1),
    (15, -620.0000, -2289.0000, 26.0000,  7.0,  -2.0,  150.0, 0, 0, 1),
    (16, -618.9780, -2262.0000, 24.6396,  2.0,   0.0,  101.0, 0, 0, 1),
    (17, -639.0000, -2312.0000, 35.0000,  0.0,  -1.0,   11.0, 0, 0, 1),
    (18, -567.0000, -2320.0000, 27.0000,  3.0,  -7.0,   75.0, 0, 0, 1),
    (19, -507.0570, -2292.0100, 33.4867,  3.0,   6.0, -146.0, 0, 0, 1),
    (20, -610.0000, -2233.0000, 24.0000,  0.0,   2.0, -177.0, 0, 0, 1),
    (21, -653.0510, -2277.9400, 27.9265,  0.0,   5.0,  130.0, 0, 0, 1),
    (22, -666.0000, -2306.0000, 32.1700,  0.0,   0.0,  -85.0, 0, 0, 1)
ON DUPLICATE KEY UPDATE
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), active = VALUES(active);

-- 10. Log Duty, Laporan Shift & Kegiatan Per-Faksi (`faction_duty_logs` — idempoten)
CREATE TABLE IF NOT EXISTS faction_duty_logs (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    faction_id TINYINT UNSIGNED NOT NULL,
    char_id INT UNSIGNED NOT NULL,
    char_name VARCHAR(32) NOT NULL,
    action_type VARCHAR(24) NOT NULL DEFAULT 'report',
    summary VARCHAR(180) NOT NULL,
    duration_sec INT UNSIGNED NOT NULL DEFAULT 0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_fac_duty_logs (faction_id, id),
    KEY idx_fac_duty_char (char_id, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
