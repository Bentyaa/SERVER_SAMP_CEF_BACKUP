-- Migrasi 003d — Penyelarasan Lokasi ATM & Warung/Toko Exact sesuai Mapping GM-HOPE-3.0
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Jalankan backup mysqldump --result-file terlebih dahulu.
--   2. Jalankan migrasi ini secara manual sebagai root (2x untuk verifikasi idempoten).
--   3. Sumber koordinat: database/hope3.0.sql (tabel `atms` 11 titik & tabel `warung` ShopType 1 & 2,
--      ditambah Apotek Rumah Sakit Baru & Interior RS sesuai mapping.pwn).
--   4. Hanya menyentuh baris seed `atms` (id 1..11), `shops` (id 1..15), dan `shop_items` (shop_id 1..15).
--      Tidak menyentuh 6 tabel audit/moderasi terlindungi.

-- 1. Selaraskan 11 titik ATM exact dari GM-HOPE-3.0 (`atms`, id 1..11)
INSERT INTO atms (id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world) VALUES
    ( 1, 'ATM Toko Baju',          1302.5200, -1868.9100,   13.7540,    0.0, 0, 0),
    ( 2, 'ATM Fort Carson',         -93.2748,  1064.1200,   20.2011,    0.0, 0, 0),
    ( 3, 'ATM Kantor Polisi',       657.1370, -1513.7500,   17.4284,  -90.0, 0, 0),
    ( 4, 'ATM RS Interior',         867.8130,   701.8620, 5005.0400, -180.0, 5, 5),
    ( 5, 'ATM Pasar Kota',          871.3930, -1209.6300,   17.1766,   90.0, 0, 0),
    ( 6, 'ATM East Los Santos',    2429.7000, -1219.0200,   25.2806,    0.0, 0, 0),
    ( 7, 'ATM Bank / Pantai',       575.8290, -1801.0700,    7.1772,    0.0, 0, 0),
    ( 8, 'ATM Fort Carson Utara',    49.0183,  1212.0600,   19.1346,    0.0, 0, 0),
    ( 9, 'ATM Showroom',            392.2040, -1317.3500,   15.0170,   30.0, 0, 0),
    (10, 'ATM Garkot / Idlewood',  1936.0600, -1801.9500,   13.6152,  -91.1, 0, 0),
    (11, 'ATM Rumah Sakit Baru',    321.2960, -1520.9000,   36.9321, -123.8, 0, 0)
ON DUPLICATE KEY UPDATE
    label = VALUES(label),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    rot_z = VALUES(rot_z),
    interior = VALUES(interior),
    virtual_world = VALUES(virtual_world);

-- 2. Selaraskan 15 titik Warung 24/7, Toko Perkakas & Apotek exact sesuai mapping GM-HOPE-3.0 (`shops`, id 1..15)
--    ID 1..11 : 11 Warung 24/7 (ShopType 1 dari hope3.0.sql, bebas duplikat)
--    ID 12..13: 2 Toko Elektronik/Perkakas (ShopType 2 dari hope3.0.sql)
--    ID 14..15: 2 Apotek Rumah Sakit (Lobby RS Baru & Counter Apotek Interior RS)
INSERT INTO shops (id, code, label, shop_type, pos_x, pos_y, pos_z, rot_z, interior, virtual_world) VALUES
    ( 1, 'warung_bandara',         'Warung 24/7 Bandara LS',         'warung',    1741.4600, -2534.3500,   13.5978,   0.0, 0, 0),
    ( 2, 'warung_vinewood',        'Warung 24/7 Vinewood',           'warung',    1310.2100,  -895.6760,   39.6281,   0.0, 0, 0),
    ( 3, 'warung_terminal_bus',    'Warung 24/7 Terminal Bus',       'warung',      25.1696,  -274.0630,    2.4782,   0.0, 0, 0),
    ( 4, 'warung_angelpine',       'Warung 24/7 Angel Pine',         'warung',   -2204.5600, -2258.1300,   30.7981,   0.0, 0, 0),
    ( 5, 'warung_eastls',          'Warung 24/7 East Los Santos',    'warung',    2529.1700, -1517.2400,   24.0181,   0.0, 0, 0),
    ( 6, 'warung_blueberry',       'Warung 24/7 Blueberry Timur',    'warung',     251.8450,   -56.2792,    1.5703,   0.0, 0, 0),
    ( 7, 'warung_juniper_sf',      'Warung 24/7 Juniper Hollow SF',  'warung',   -2352.1900,   998.0870,   51.0181,   0.0, 0, 0),
    ( 8, 'warung_fortcarson',      'Warung 24/7 Fort Carson',        'warung',      42.3407,  1134.6600,   19.7781,   0.0, 0, 0),
    ( 9, 'warung_palomino',        'Warung 24/7 Palomino Creek',     'warung',    2572.1300,    55.1499,   26.6481,   0.0, 0, 0),
    (10, 'warung_battery_sf',      'Warung 24/7 Battery Point SF',   'warung',   -2625.9600,  1346.3000,    7.1643,   0.0, 0, 0),
    (11, 'warung_lasventuras',     'Warung 24/7 Las Venturas',       'warung',    2300.7500,   959.2760,   10.9281,   0.0, 0, 0),
    (12, 'toko_perkakas_eastls',   'Toko Perkakas East LS',          'perkakas',  2409.3000, -1387.4600,   24.4943,   0.0, 0, 0),
    (13, 'toko_perkakas_bandara',  'Toko Perkakas Bandara LS',       'perkakas',  1745.5000, -2516.7800,   20.2869,   0.0, 0, 0),
    (14, 'apotek_rs_baru',         'Apotek Rumah Sakit Baru',        'farmasi',    324.1600, -1513.2200,   36.9321,   0.0, 0, 0),
    (15, 'apotek_rs_interior',     'Apotek Interior Rumah Sakit',    'farmasi',    870.6000,   725.5000, 5005.0400, 180.0, 5, 5)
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

-- 3. Segarkan katalog produk `shop_items` untuk 15 toko seed (100% deterministik & idempoten)
--    11 Warung x 6 produk (66) + 2 Toko Perkakas x 3 produk (6) + 2 Apotek x 3 produk (6) = 78 produk.
DELETE FROM shop_items WHERE shop_id BETWEEN 1 AND 15;

INSERT INTO shop_items (shop_id, item_id, price, stock, sort_order) VALUES
    -- Warung 24/7 #1 (Bandara LS)
    ( 1, 1,  25, -1, 10), ( 1, 2,  45, -1, 20), ( 1, 5,  35, -1, 30), ( 1, 6,  55, -1, 40), ( 1, 7,  75, -1, 50), ( 1, 8, 350,  5, 60),
    -- Warung 24/7 #2 (Vinewood)
    ( 2, 1,  25, -1, 10), ( 2, 2,  45, -1, 20), ( 2, 5,  35, -1, 30), ( 2, 6,  55, -1, 40), ( 2, 7,  75, -1, 50), ( 2, 8, 350,  5, 60),
    -- Warung 24/7 #3 (Terminal Bus)
    ( 3, 1,  25, -1, 10), ( 3, 2,  45, -1, 20), ( 3, 5,  35, -1, 30), ( 3, 6,  55, -1, 40), ( 3, 7,  75, -1, 50), ( 3, 8, 350,  5, 60),
    -- Warung 24/7 #4 (Angel Pine)
    ( 4, 1,  25, -1, 10), ( 4, 2,  45, -1, 20), ( 4, 5,  35, -1, 30), ( 4, 6,  55, -1, 40), ( 4, 7,  75, -1, 50), ( 4, 8, 350,  5, 60),
    -- Warung 24/7 #5 (East Los Santos)
    ( 5, 1,  25, -1, 10), ( 5, 2,  45, -1, 20), ( 5, 5,  35, -1, 30), ( 5, 6,  55, -1, 40), ( 5, 7,  75, -1, 50), ( 5, 8, 350,  5, 60),
    -- Warung 24/7 #6 (Blueberry Timur)
    ( 6, 1,  25, -1, 10), ( 6, 2,  45, -1, 20), ( 6, 5,  35, -1, 30), ( 6, 6,  55, -1, 40), ( 6, 7,  75, -1, 50), ( 6, 8, 350,  5, 60),
    -- Warung 24/7 #7 (Juniper Hollow SF)
    ( 7, 1,  25, -1, 10), ( 7, 2,  45, -1, 20), ( 7, 5,  35, -1, 30), ( 7, 6,  55, -1, 40), ( 7, 7,  75, -1, 50), ( 7, 8, 350,  5, 60),
    -- Warung 24/7 #8 (Fort Carson)
    ( 8, 1,  25, -1, 10), ( 8, 2,  45, -1, 20), ( 8, 5,  35, -1, 30), ( 8, 6,  55, -1, 40), ( 8, 7,  75, -1, 50), ( 8, 8, 350,  5, 60),
    -- Warung 24/7 #9 (Palomino Creek)
    ( 9, 1,  25, -1, 10), ( 9, 2,  45, -1, 20), ( 9, 5,  35, -1, 30), ( 9, 6,  55, -1, 40), ( 9, 7,  75, -1, 50), ( 9, 8, 350,  5, 60),
    -- Warung 24/7 #10 (Battery Point SF)
    (10, 1,  25, -1, 10), (10, 2,  45, -1, 20), (10, 5,  35, -1, 30), (10, 6,  55, -1, 40), (10, 7,  75, -1, 50), (10, 8, 350,  5, 60),
    -- Warung 24/7 #11 (Las Venturas)
    (11, 1,  25, -1, 10), (11, 2,  45, -1, 20), (11, 5,  35, -1, 30), (11, 6,  55, -1, 40), (11, 7,  75, -1, 50), (11, 8, 350,  5, 60),
    -- Toko Perkakas #12 (East LS)
    (12, 8, 320, 10, 10), (12, 4, 850,  5, 20), (12, 1,  25, -1, 30),
    -- Toko Perkakas #13 (Bandara LS)
    (13, 8, 320, 10, 10), (13, 4, 850,  5, 20), (13, 1,  25, -1, 30),
    -- Apotek #14 (Rumah Sakit Baru)
    (14, 7,  65, -1, 10), (14, 3, 250, 10, 20), (14, 4, 850,  5, 30),
    -- Apotek #15 (Interior Rumah Sakit)
    (15, 7,  65, -1, 10), (15, 3, 250, 10, 20), (15, 4, 850,  5, 30)
ON DUPLICATE KEY UPDATE
    price = VALUES(price),
    stock = VALUES(stock),
    sort_order = VALUES(sort_order);

-- 4. Verifikasi pasca-migrasi (read-only)
SELECT COUNT(*) AS atm_count FROM atms;
SELECT COUNT(*) AS shop_count FROM shops;
SELECT COUNT(*) AS shop_item_count FROM shop_items;
SELECT id, label, pos_x, pos_y, pos_z, interior, virtual_world FROM atms ORDER BY id ASC;
SELECT id, code, label, shop_type, pos_x, pos_y, pos_z, interior, virtual_world FROM shops ORDER BY id ASC;
