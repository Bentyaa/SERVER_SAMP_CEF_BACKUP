-- Migrasi 004 — Akses & Elemen Dunia Mapping (Kota Impian Roleplay)
-- Sumber data dunia: GM-HOPE-3.0 (`hope3.0.sql` + `toll_functions.inc`), direbrand ke Kota Impian.
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Lakukan backup database terlebih dahulu (`mysqldump --result-file=...`).
--   2. Jalankan migrasi ini secara manual sebagai `root` (jalankan 2x untuk verifikasi idempoten).
--   3. Hanya membuat & mengisi 7 tabel dunia baru (`world_*`); tidak menyentuh 6 tabel audit/moderasi terlindungi.

-- 1. Pintu Teleport Interior (`world_doors` — 21 pintu exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_doors (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(64) NOT NULL,
    pickup_model INT NOT NULL DEFAULT 19197,
    map_icon TINYINT UNSIGNED NOT NULL DEFAULT 0,
    locked TINYINT(1) NOT NULL DEFAULT 0,
    min_admin TINYINT UNSIGNED NOT NULL DEFAULT 0,
    faction_id SMALLINT NOT NULL DEFAULT 0,
    family_id SMALLINT NOT NULL DEFAULT -1,
    allow_vehicle TINYINT(1) NOT NULL DEFAULT 0,
    is_custom TINYINT(1) NOT NULL DEFAULT 1,
    ext_x FLOAT NOT NULL DEFAULT 0,
    ext_y FLOAT NOT NULL DEFAULT 0,
    ext_z FLOAT NOT NULL DEFAULT 0,
    ext_a FLOAT NOT NULL DEFAULT 0,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_x FLOAT NOT NULL DEFAULT 0,
    int_y FLOAT NOT NULL DEFAULT 0,
    int_z FLOAT NOT NULL DEFAULT 0,
    int_a FLOAT NOT NULL DEFAULT 0,
    int_interior INT NOT NULL DEFAULT 0,
    int_vw INT NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_world_doors_ext (ext_interior, ext_vw),
    KEY idx_world_doors_int (int_interior, int_vw)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_doors (
    id, name, pickup_model, map_icon, locked, min_admin, faction_id, family_id, allow_vehicle, is_custom,
    ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw,
    int_x, int_y, int_z, int_a, int_interior, int_vw
) VALUES
    ( 1, 'Bahamas East LS',        1318, 0, 0, 0, 0, -1, 0, 1,  2421.5400, -1219.5800,   25.5400, 180.488, 0, 0,  1204.7800,   -13.6534, 1000.9200, 357.277,  2,  55),
    ( 2, 'Tambang / Penambang',   19197, 0, 0, 0, 0, -1, 0, 1,   696.7040,   905.7970,  -38.6118, 113.705, 0, 0,  2541.6800,  1623.1200,   -5.5235, 268.934, 10,   1),
    ( 3, 'Pintu Penjara Federal',  1247, 0, 0, 0, 0,  3, 0, 1,   313.4890,  1838.3300,    7.8281,   0.778, 0, 0,   313.5380,  1835.4000,    7.8074, 182.257,  0,   0),
    ( 4, 'Dragon Casino',         19197, 0, 0, 0, 0, -1, 0, 1,  2019.4800,  1007.8400,   10.8203,  69.879, 0, 0,  2018.7800,  1017.8600,  996.8750,  92.758, 10,   0),
    ( 5, 'Helipad EMS / RS Int.', 19197, 0, 0, 0, 0, -1, 0, 1,  2049.8300, -1406.2700,   48.3359, 100.443, 0, 0,   878.6770,   702.4050, 5005.0400, 183.658,  5,   5),
    ( 6, 'Recycler',               2912, 0, 0, 0, 0, -1, 0, 1,  2291.8700,  2764.0600,   10.8203, 269.608, 0, 0, -1464.8400,  2646.8400,   28.9015, 178.457,  6,   0),
    ( 7, 'Bandara International', 19130, 0, 0, 0, 0, -1, 0, 1,  1685.7400, -2335.3300,   13.5469,   2.294, 0, 0,  1771.7000, -2517.2300,   20.2869,  89.307,  0,   0),
    ( 9, 'SYNDICATE HQ',          19197, 0, 0, 0, 0,  3, 0, 1,  1456.1300,  2773.4100,   10.8203,  89.091, 0, 0,  2324.4600, -1149.5500, 1050.7000, 177.121, 12,   0),
    (10, 'MOLUCCAS HQ',           19197, 0, 0, 0, 0,  2, 0, 1,  2125.4200, -1248.9800,   23.9870, 169.661, 0, 0,  2495.9800, -1692.0900, 1014.7400,  12.952,  3,   0),
    (11, 'LA BOLD HQ',            19197, 0, 0, 0, 0, -1, 0, 1,  2256.8600,   -44.6459,   26.8834, 168.557, 0, 0,   223.0830,  1287.0800, 1082.1400, 150.484,  1,   0),
    (12, 'Boxing Arena',          19197, 0, 0, 0, 0, -1, 0, 1,  2229.8600, -1721.2200,   13.5608, 134.421, 0, 0,   774.0010,   -78.8461, 1000.6600,   1.022,  7,   0),
    (13, 'Bahamas LV',             1314, 0, 0, 0, 0, -1, 0, 1,  2227.1500,  1837.0900,   10.8203,  93.470, 0, 0, -2636.5900,  1402.5500,  906.4610,   0.028,  3, 100),
    (14, 'Bahamas SF',            19197, 0, 0, 0, 0, -1, 0, 1, -2442.9600,   755.4120,   35.1719, 179.937, 0, 0,   493.3940,   -24.4781, 1000.6800,   3.144, 17,   5),
    (15, 'Gangsta Park Cips',     19197, 0, 0, 0, 0, -1, 0, 1,  2392.5300, -1553.2600,   28.0000, 261.462, 0, 0,  2324.3300, -1149.5500, 1050.7000, 177.275, 12,   1),
    (17, 'OPM STILLYOMAN',        19197, 0, 0, 0, 0,  6, 0, 1,  2256.8800, -1407.6200,   24.0000, 359.209, 0, 0,    82.9176,  1322.2800, 1083.8600, 201.087,  9,   0),
    (18, 'NetherMC HQ',           19197, 0, 0, 0, 0,  0, 0, 1,  2536.8700,  2033.4100,   11.1719,  76.982, 0, 0,   261.0390,  1284.3000, 1080.2600, 192.602,  4,   0),
    (22, 'Gedung Bintang',        19197, 0, 0, 0, 0, -1, 0, 1,  1570.4400, -1337.4500,   16.4844, 130.807, 0, 0,  1548.4100, -1363.7400,  326.2180, 177.600,  0,   0),
    (23, 'Ammunation Center',     19197, 0, 0, 0, 0, -1, 0, 1,  1368.8000, -1279.8600,   13.5469,  96.091, 0, 0,   315.6470,  -143.6630,  999.6020, 358.704,  7,   0),
    (25, 'Kantin Penjara',        19130, 0, 0, 0, 0, -1, 0, 1,   288.6030,  1838.2700,    7.7266, 357.048, 0, 0,   288.6710,  1834.6600,    8.0757, 180.614,  0,   0),
    (29, 'STAFF ONLY',            19130, 0, 0, 0, 0, -1, 0, 1,   973.1090,     8.2810, 1001.1500, 182.667, 3, 1,  1494.4700,  1303.8000, 1093.2900,   0.034,  3,   1),
    (33, 'VVIP ROOM',             19130, 3, 0, 0, 0, -1, 0, 1,  -789.4980,   510.4870, 1367.3700, 181.348, 1, 1,   934.5630,     8.2036, 1000.9900, 181.931,  3,   1)
ON DUPLICATE KEY UPDATE
    name = VALUES(name),
    pickup_model = VALUES(pickup_model),
    map_icon = VALUES(map_icon),
    faction_id = VALUES(faction_id),
    family_id = VALUES(family_id),
    is_custom = VALUES(is_custom),
    ext_x = VALUES(ext_x), ext_y = VALUES(ext_y), ext_z = VALUES(ext_z), ext_a = VALUES(ext_a),
    ext_interior = VALUES(ext_interior), ext_vw = VALUES(ext_vw),
    int_x = VALUES(int_x), int_y = VALUES(int_y), int_z = VALUES(int_z), int_a = VALUES(int_a),
    int_interior = VALUES(int_interior), int_vw = VALUES(int_vw);

-- 2. Gerbang Dinamis (`world_gates` — 5 gerbang exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_gates (
    id INT UNSIGNED NOT NULL,
    label VARCHAR(48) NOT NULL DEFAULT 'Gerbang',
    model INT NOT NULL,
    faction_id SMALLINT NOT NULL DEFAULT 0,
    family_id SMALLINT NOT NULL DEFAULT -1,
    speed FLOAT NOT NULL DEFAULT 2.0,
    closed_x FLOAT NOT NULL DEFAULT 0,
    closed_y FLOAT NOT NULL DEFAULT 0,
    closed_z FLOAT NOT NULL DEFAULT 0,
    closed_rx FLOAT NOT NULL DEFAULT 0,
    closed_ry FLOAT NOT NULL DEFAULT 0,
    closed_rz FLOAT NOT NULL DEFAULT 0,
    open_x FLOAT NOT NULL DEFAULT 0,
    open_y FLOAT NOT NULL DEFAULT 0,
    open_z FLOAT NOT NULL DEFAULT 0,
    open_rx FLOAT NOT NULL DEFAULT 0,
    open_ry FLOAT NOT NULL DEFAULT 0,
    open_rz FLOAT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT -1,
    virtual_world INT NOT NULL DEFAULT -1,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_gates (
    id, label, model, faction_id, family_id, speed,
    closed_x, closed_y, closed_z, closed_rx, closed_ry, closed_rz,
    open_x, open_y, open_z, open_rx, open_ry, open_rz, interior, virtual_world
) VALUES
    (1, 'Gerbang Mulholland',      985, 0, -1, 2.0,  325.6520, -1184.7400,  75.6191, 0.0000, 0.0000,  38.8000,  321.2680, -1188.4300,  75.5991, 0.0, 0.0,  38.2000, -1, -1),
    (2, 'Gerbang Vinewood',        971, 0, -1, 4.0, 1098.4200,  -731.4680, 100.8110, 0.0000, 0.0000, -90.0000, 1098.4200,  -731.4680,  96.7112, 0.0, 0.0, -90.0000, -1, -1),
    (3, 'Gerbang Bengkel FC 1',  19912, 5, -1, 2.0,  -74.4970,  1022.7800,  16.2371, 0.0000, 0.0000,   0.0000,  -74.4970,  1022.8800,  19.7371, 0.0, 0.0,   0.0000, -1, -1),
    (4, 'Gerbang Bengkel FC 2',  19912, 5, -1, 2.0,  -86.2796,  1052.0000,  20.2011, 0.0000, 0.0000, -90.0000,  -86.3796,  1052.0000,  16.3011, 0.0, 0.0, -90.0000, -1, -1),
    (5, 'Gerbang Area LV',        2990, 0, -1, 2.0, 1525.7500,  2777.6700,  11.5219, 3.0041, 0.0040,  95.8453, 1530.3000,  2775.1700,  10.6719, 0.0, 0.0,   0.0000, -1, -1)
ON DUPLICATE KEY UPDATE
    label = VALUES(label), model = VALUES(model), faction_id = VALUES(faction_id), family_id = VALUES(family_id), speed = VALUES(speed),
    closed_x = VALUES(closed_x), closed_y = VALUES(closed_y), closed_z = VALUES(closed_z),
    closed_rx = VALUES(closed_rx), closed_ry = VALUES(closed_ry), closed_rz = VALUES(closed_rz),
    open_x = VALUES(open_x), open_y = VALUES(open_y), open_z = VALUES(open_z),
    open_rx = VALUES(open_rx), open_ry = VALUES(open_ry), open_rz = VALUES(open_rz);

-- 3. Tombol Pintu Keypad (`world_buttons` — 21 tombol exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_buttons (
    id INT UNSIGNED NOT NULL,
    faction_id SMALLINT NOT NULL DEFAULT 0,
    faction2_id SMALLINT NOT NULL DEFAULT 0,
    family_id SMALLINT NOT NULL DEFAULT -1,
    door_model INT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    speed FLOAT NOT NULL DEFAULT 3.0,
    btn_x FLOAT NOT NULL DEFAULT 0,
    btn_y FLOAT NOT NULL DEFAULT 0,
    btn_z FLOAT NOT NULL DEFAULT 0,
    btn_rx FLOAT NOT NULL DEFAULT 0,
    btn_ry FLOAT NOT NULL DEFAULT 0,
    btn_rz FLOAT NOT NULL DEFAULT 0,
    door_cx FLOAT NOT NULL DEFAULT 0,
    door_cy FLOAT NOT NULL DEFAULT 0,
    door_cz FLOAT NOT NULL DEFAULT 0,
    door_crx FLOAT NOT NULL DEFAULT 0,
    door_cry FLOAT NOT NULL DEFAULT 0,
    door_crz FLOAT NOT NULL DEFAULT 0,
    door_ox FLOAT NOT NULL DEFAULT 0,
    door_oy FLOAT NOT NULL DEFAULT 0,
    door_oz FLOAT NOT NULL DEFAULT 0,
    door_orx FLOAT NOT NULL DEFAULT 0,
    door_ory FLOAT NOT NULL DEFAULT 0,
    door_orz FLOAT NOT NULL DEFAULT 0,
    PRIMARY KEY (id),
    KEY idx_world_buttons_loc (interior, virtual_world)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_buttons (
    id, faction_id, faction2_id, family_id, door_model, interior, virtual_world, speed,
    btn_x, btn_y, btn_z, btn_rx, btn_ry, btn_rz,
    door_cx, door_cy, door_cz, door_crx, door_cry, door_crz,
    door_ox, door_oy, door_oz, door_orx, door_ory, door_orz
) VALUES
    ( 1, 5, 0, -1,   971, 0, 0,  5.0,  1288.2400,   749.7790,   11.4903, 0, 0,   89.5001,  1291.6000,   749.6340,   11.0703, 0, 0,    0.0000,  1291.6000,   749.6340,    4.5803, 0, 0,    0.0000),
    ( 2, 0, 0,  7, 11327, 0, 0,  4.0, -1852.1700, -1627.0400,   22.4197, 0, 0,    0.0000, -1857.4000, -1627.0200,   22.9173, 0, 0,   89.4000, -1857.4000, -1627.0200,   19.1672, 0, 0,   89.4000),
    ( 3, 0, 0, -1, 19302, 0, 0,  5.0,   830.0980, -2017.4600,   13.2772, 0, 0, -177.8000,   828.7400, -2017.5000,   13.1472, 0, 0,    0.0000,   828.7400, -2017.5000,   10.4972, 0, 0,    0.0000),
    ( 4, 0, 0,  1, 19303, 1, 1,  1.0,  -792.8760,   495.7550, 1372.2700, 0, 0,   88.8000,  -791.8710,   495.3000, 1372.0300, 0, 0,    0.0000,  -790.5990,   495.2380, 1371.9600, 0, 0,    0.0000),
    ( 5, 0, 0, -1,  2634, 3, 1,  1.0,   961.9130,    -4.5352, 1001.6600, 0, 0,    0.0000,   961.0340,    -4.4087, 1001.3200, 0, 0, -179.8000,   961.0340,    -4.4087,  998.5870, 0, 0, -179.8000),
    ( 6, 0, 0, -1, 19336, 0, 0,  1.0,   165.1260, -1962.6900,    4.2597, 0, 0, -124.1000,   155.1360, -1959.2200,    2.7397, 0, 0,    0.0000,   155.1360, -1959.2200,   53.9597, 0, 0,    0.0000),
    ( 7, 3, 0, -1,  3089, 0, 0,  3.0,  1250.5100, -1312.2500, 1061.7100, 0, 0,  179.3000,  1250.8800, -1312.2800, 1061.3100, 0, 0,    0.0000,  1249.3600, -1312.2800, 1061.3100, 0, 0,    0.0000),
    ( 8, 6, 6, -1,  3089, 0, 0,  3.0,  2877.1400, -1997.3500,   11.5684, 0, 0,   -0.3000,  2877.2100, -1998.8600,   11.3184, 0, 0,   89.8000,  2877.2100, -2000.3100,   11.3184, 0, 0,   89.8000),
    ( 9, 1, 3, -1,  3089, 0, 0,  2.5,   238.4030,  1873.3100,   12.0109, 0, 0,  -89.8999,   238.4390,  1873.0600,   11.2809, 0, 0,  -90.0000,   238.4390,  1874.6200,   11.2809, 0, 0,  -90.0000),
    (10, 1, 1, -1, 19857, 0, 0,  2.5,   240.3370,  1862.7800,   14.3773, 0, 0,  178.9000,   238.5830,  1862.7700,   14.3602, 0, 0,    0.0000,   237.0230,  1862.7700,   14.3602, 0, 0,    0.0000),
    (11, 1, 3, -1,  3089, 0, 0,  2.5,   248.1590,  1842.1200,    9.3027, 0, 0, -179.9000,   248.5960,  1842.1200,    9.0135, 0, 0,    0.0000,   250.1360,  1842.1200,    9.0135, 0, 0,    0.0000),
    (12, 1, 3, -1,  3089, 0, 0,  2.5,   295.6290,  1821.6600,    8.4105, 0, 0,    0.0000,   295.9770,  1821.6700,    7.9805, 0, 0,    0.0000,   294.4770,  1821.6700,    7.9805, 0, 0,    0.0000),
    (13, 1, 1, -1,  3089, 6, 6,  3.0,  1498.1900, -2853.0700, 1591.9800, 0, 0,  -90.0000,  1498.2300, -2854.9000, 1591.7000, 0, 0,   90.0000,  1498.2300, -2856.3200, 1591.7000, 0, 0,   90.0000),
    (14, 1, 1, -1,  3089, 6, 6,  3.0,  1497.6900, -2872.7800, 1591.9600, 0, 0,  179.9000,  1495.9000, -2872.8400, 1591.7300, 0, 0,    0.0000,  1497.3600, -2872.8400, 1591.7300, 0, 0,    0.0000),
    (15, 6, 6, -1,  3089, 0, 0,  3.0,  2882.7300, -1998.6000,   16.4684, 0, 0,  -90.0000,  2882.8000, -1996.8600,   16.2084, 0, 0,  -89.7000,  2882.8100, -1998.5300,   16.2084, 0, 0,  -89.7000),
    (16, 6, 6, -1, 10575, 0, 0,  5.0,  2869.0300, -1988.4000,   11.4916, 0, 0,    0.0000,  2868.7200, -1991.2600,   12.1816, 0, 0,    0.0000,  2868.7200, -1991.2600,    8.2516, 0, 0,    0.0000),
    (17, 6, 6, -1, 11416, 0, 0,  5.0,  2876.9000, -2003.1000,   11.3684, 0, 0,  -92.4001,  2875.0400, -2004.7100,   11.1384, 0, 0,   90.5000,  2875.0400, -2004.7100,    8.0584, 0, 0,   90.5000),
    (18, 6, 6, -1,  2963, 0, 0,  5.0,  2894.9700, -2003.5800,   11.5384, 0, 0,   93.5000,  2896.7000, -2004.2200,   11.2784, 0, 0,   89.4000,  2896.7000, -2004.2200,    7.9684, 0, 0,   89.4000),
    (19, 6, 6, -1, 11416, 0, 0,  5.0,  2898.3500, -1989.8400,   11.6184, 0, 0,  -93.0001,  2898.6400, -1992.6800,   11.3684, 0, 0,    0.0000,  2898.6400, -1992.6800,    8.0784, 0, 0,    0.0000),
    (20, 0, 0, -1,  9241, 0, 0, 10.0, -1482.8700,   709.6800,    6.0066, 0, 0,   87.5000, -1464.2700,   697.8070,  -11.0497, 0, 0,  -89.5000, -1464.2700,   697.8070,    1.9403, 0, 0,  -87.2999),
    (21, 0, 0, -1, 19859, 0, 0,  5.0,   847.2910, -1368.4600,   22.9753, 0, 0,   88.4000,   847.2420, -1368.1100,   22.7722, 0, 0,   90.3999,   847.2300, -1366.5400,   22.7722, 0, 0,   90.3999)
ON DUPLICATE KEY UPDATE
    faction_id = VALUES(faction_id), faction2_id = VALUES(faction2_id), family_id = VALUES(family_id),
    door_model = VALUES(door_model), interior = VALUES(interior), virtual_world = VALUES(virtual_world), speed = VALUES(speed),
    btn_x = VALUES(btn_x), btn_y = VALUES(btn_y), btn_z = VALUES(btn_z),
    btn_rx = VALUES(btn_rx), btn_ry = VALUES(btn_ry), btn_rz = VALUES(btn_rz),
    door_cx = VALUES(door_cx), door_cy = VALUES(door_cy), door_cz = VALUES(door_cz),
    door_crx = VALUES(door_crx), door_cry = VALUES(door_cry), door_crz = VALUES(door_crz),
    door_ox = VALUES(door_ox), door_oy = VALUES(door_oy), door_oz = VALUES(door_oz),
    door_orx = VALUES(door_orx), door_ory = VALUES(door_ory), door_orz = VALUES(door_orz);

-- 4. Gerbang Tol Otomatis (`world_tolls` — 10 jalur tol exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_tolls (
    id INT UNSIGNED NOT NULL,
    label VARCHAR(48) NOT NULL,
    fee INT UNSIGNED NOT NULL DEFAULT 100,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    pos_a FLOAT NOT NULL,
    label_x FLOAT NOT NULL,
    label_y FLOAT NOT NULL,
    label_z FLOAT NOT NULL,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_tolls (id, label, fee, pos_x, pos_y, pos_z, pos_a, label_x, label_y, label_z) VALUES
    ( 1, 'Tol Flint Jalur 1',          100,   55.7467, -1534.4113,  4.0821,  83.1000,   60.1277, -1527.3390,  4.5334),
    ( 2, 'Tol Flint Jalur 2',          100,   56.2933, -1529.8938,  4.0821, 263.1000,   50.6772, -1537.1597,  4.7119),
    ( 3, 'Tol Red County Utara',       100,  537.9414,   459.6118, 18.0597,  34.5001,  537.2600,   454.4145, 18.5988),
    ( 4, 'Tol Red County Selatan',     100,  499.3696,   490.9813, 18.0597, 214.5001,  500.0012,   496.6064, 18.5911),
    ( 5, 'Tol Bone County Utara',      100, -174.6729,   315.1921, 11.0581, -14.8000, -173.5992,   358.3904, 12.1705),
    ( 6, 'Tol Bone County Selatan',    100, -178.0897,   356.0090, 11.0481, 165.2000, -179.0582,   312.7829, 12.1705),
    ( 7, 'Tol Arah Penambang 1',       100,  574.3715, -1129.9666, 25.0998,  67.3000,  579.8929, -1136.4073, 25.5710),
    ( 8, 'Tol Arah Penambang 2',       100,  566.6614, -1151.2063, 26.0898,  67.3000,  559.2356, -1151.5155, 27.5269),
    ( 9, 'Tol Las Venturas Timur 1',   100, 1735.2202,   498.6059, 28.2434, 159.2000, 1736.3079,   491.6081, 29.4648),
    (10, 'Tol Las Venturas Timur 2',   100, 1726.4145,   501.9510, 28.2434, 339.2000, 1724.9844,   508.3641, 28.9483)
ON DUPLICATE KEY UPDATE
    label = VALUES(label), fee = VALUES(fee),
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), pos_a = VALUES(pos_a),
    label_x = VALUES(label_x), label_y = VALUES(label_y), label_z = VALUES(label_z);

-- 5. NPC Statis (`world_actors` — 7 NPC exact GM-HOPE-3.0, direbrand Kota Impian)
CREATE TABLE IF NOT EXISTS world_actors (
    id INT UNSIGNED NOT NULL,
    name VARCHAR(48) NOT NULL,
    skin SMALLINT UNSIGNED NOT NULL DEFAULT 1,
    anim_index SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    pos_a FLOAT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_actors (id, name, skin, anim_index, pos_x, pos_y, pos_z, pos_a, interior, virtual_world) VALUES
    (1, 'Melisa',                 93, 384, 1160.9800, -1635.4300, -26.7109,  90.6856, 3, 3),
    (2, 'Reyka',                 140, 738, 1160.9900, -1640.2400, -26.7109,  85.0629, 3, 3),
    (3, 'POLISI TOLL',           284,   7,   55.3915, -1528.5100,   5.0377, 353.4440, 0, 0),
    (4, 'GACHA COINS',           121,   8,  361.1770, -2044.0300,   7.8359, 272.2440, 0, 0),
    (5, 'PAYCHECK',                9,   7, 1472.3200, -1805.0200,  13.6728,   3.1071, 0, 0),
    (6, 'PEMERINTAH KOTA IMPIAN',  9,  32, 1480.5100, -1804.7100,  13.6628,   1.4198, 0, 0),
    (7, 'STARTERPACK',           121,   0, 1674.8800, -2326.5200,  13.5469, 266.9150, 0, 0)
ON DUPLICATE KEY UPDATE
    name = VALUES(name), skin = VALUES(skin), anim_index = VALUES(anim_index),
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z), pos_a = VALUES(pos_a),
    interior = VALUES(interior), virtual_world = VALUES(virtual_world);

-- 6. Papan Label 3D Bergaya FiveM (`world_labels` — 23 label exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_labels (
    id INT UNSIGNED NOT NULL,
    label_text VARCHAR(128) NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_x FLOAT NOT NULL DEFAULT 0,
    rot_y FLOAT NOT NULL DEFAULT 0,
    rot_z FLOAT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_labels (id, label_text, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world) VALUES
    ( 1, '{FFFF00}Garasi Umum',             2425.6700, -1234.0300,   24.6800, 0, 0,  48.5541, 0, 0),
    ( 2, '{FFFF00}Garasi Umum',             1275.2100, -2038.6300,   59.0401, 0, 0, 105.5450, 0, 0),
    ( 3, '{FFFF00}Garasi Umum',             2861.9300, -1950.6500,   10.9376, 0, 0, 105.5450, 0, 0),
    ( 4, '{FFFF00}Garasi Umum',              128.3330,  -273.5370,    1.5781, 0, 0, 105.5450, 0, 0),
    ( 5, '{FFFF00}Garasi Umum',             1929.0000, -1808.2400,   13.6052, 0, 0, 105.5450, 0, 0),
    ( 6, '{FFFF00}Garasi Umum',             2797.9500, -2421.6500,   13.6850, 0, 0, 105.5450, 0, 0),
    ( 7, '{FFFF00}Garasi Umum',             1508.4900, -2350.4900,   13.5469, 0, 0, 105.5450, 0, 0),
    ( 8, '{FFFF00}AREA HENING / BERBISIK',  1257.8600, -1287.4900, 1061.1500, 0, 0,   2.2585, 0, 0),
    ( 9, '{FFFF00}TONGKRONGAN SANTAI',     -2125.4300,  -411.1730,   35.3359, 0, 0, 158.0420, 0, 0),
    (10, '{FFFF00}Garasi Umum',              900.0310, -1172.9200,   16.9766, 0, 0, 105.5450, 0, 0),
    (11, '{FFFF00}Garasi Umum',             -520.7150,   -68.8575,   62.3895, 0, 0, 105.5450, 0, 0),
    (12, '{FFFF00}Garasi Umum',            -1722.3000,    79.9458,    3.5496, 0, 0, 105.5450, 0, 0),
    (13, '{FFFF00}Garasi Umum',              638.4300,   890.1450,  -42.9534, 0, 0, 105.5450, 0, 0),
    (14, '{FFFF00}Garasi Umum',             3498.0000, -2177.8300,   16.0308, 0, 0, 105.5450, 0, 0),
    (15, '{FFFF00}Garasi Umum',             1549.3000,    25.9362,   24.1406, 0, 0, 105.5450, 0, 0),
    (16, '{FFFF00}Garasi Umum',             1912.2200,   175.8900,   37.2775, 0, 0, 105.5450, 0, 0),
    (17, '{FFFF00}MAX PETROL 100',           486.4060,  1300.9400,   10.0656, 0, 0, 180.7980, 0, 0),
    (18, '{FFFF00}MAX PETROL 100',           490.2260,  1294.8400,   10.0656, 0, 0, 272.3460, 0, 0),
    (19, '{FFFF00}MAX GAS 100',              281.7620,  1340.8800,   11.8371, 0, 0,  94.7752, 0, 0),
    (20, '{FFFF00}MAX PUREOIL 100',          485.8420,  1534.1400,    1.8651, 0, 0,  89.9134, 0, 0),
    (21, '{FFFF00}Garasi Umum',             1107.5700, -1218.1400,   17.8047, 0, 0,  87.4698, 0, 0),
    (22, '{FFFF00}Garasi Umum',              367.6790, -2042.9000,    7.6719, 0, 0,  92.4359, 0, 0),
    (23, '{F782A6}TEMPAT SANTAI',            380.7980, -2034.5500,    7.8359, 0, 0, 180.0710, 0, 0)
ON DUPLICATE KEY UPDATE
    label_text = VALUES(label_text),
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z),
    rot_x = VALUES(rot_x), rot_y = VALUES(rot_y), rot_z = VALUES(rot_z),
    interior = VALUES(interior), virtual_world = VALUES(virtual_world);

-- 7. Ikon Radar Peta Kota (`world_map_icons` — 15 ikon unik exact GM-HOPE-3.0)
CREATE TABLE IF NOT EXISTS world_map_icons (
    id INT UNSIGNED NOT NULL,
    icon_type TINYINT UNSIGNED NOT NULL,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    PRIMARY KEY (id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO world_map_icons (id, icon_type, pos_x, pos_y, pos_z, interior, virtual_world) VALUES
    ( 1, 32, 2164.1700, -1801.3700, 13.3760, 0, 0),
    ( 2, 32, 2216.4600, -1167.5300, 25.7266, 0, 0),
    ( 3,  5, 1687.7800, -2292.0900, -1.2281, 0, 0),
    ( 4, 32,  184.9590,  -108.0660,  2.0234, 0, 0),
    ( 5, 32,   -3.6269,  1220.9200, 19.3527, 0, 0),
    ( 6, 32, 2628.1200,   738.5820, 10.8203, 0, 0),
    ( 7, 25, 1967.4500,  1623.2100, 12.8621, 0, 0),
    ( 8, 25, 2196.7900,  1677.2200, 12.4672, 0, 0),
    ( 9, 25, 2238.9100,  1285.6000, 10.9203, 0, 0),
    (10, 40, 2847.9500, -2067.0000, 10.7737, 0, 0),
    (11, 40, 3434.9300, -2066.5700, 15.5637, 0, 0),
    (12, 54,  659.6320, -1866.9100,  5.4609, 0, 0),
    (13, 48, 2194.1600,  -999.3070, 63.2494, 0, 0),
    (14, 49, 2027.4600,  1008.6700, 10.8203, 0, 0),
    (15,  1, 2182.7800, -1986.6500, 13.5503, 0, 0)
ON DUPLICATE KEY UPDATE
    icon_type = VALUES(icon_type),
    pos_x = VALUES(pos_x), pos_y = VALUES(pos_y), pos_z = VALUES(pos_z),
    interior = VALUES(interior), virtual_world = VALUES(virtual_world);

-- Verifikasi pasca-migrasi (read-only)
SELECT COUNT(*) AS world_doors_count FROM world_doors;
SELECT COUNT(*) AS world_gates_count FROM world_gates;
SELECT COUNT(*) AS world_buttons_count FROM world_buttons;
SELECT COUNT(*) AS world_tolls_count FROM world_tolls;
SELECT COUNT(*) AS world_actors_count FROM world_actors;
SELECT COUNT(*) AS world_labels_count FROM world_labels;
SELECT COUNT(*) AS world_map_icons_count FROM world_map_icons;
