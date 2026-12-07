-- Migrasi 015 — Ekspansi Katalog Item Lengkap GM Lama (82 Item Baru: ID #28..#109, Total 109 Item)
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- PENTING:
--   1. Item eksisting ID #1..#27 TIDAK disentuh/diubah.
--   2. Membutuhkan `MAX_ITEM_CATALOG >= 256` pada `server/src/core/config.inc`.
--   3. Seluruh `icon_file` yang diisi terverifikasi ada di `ui/src/pages/inventory/images/` (kosong '' = badge fallback aman).

INSERT INTO items
    (id, code, display_name, max_stack, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief, category, weight_gram, icon_file, world_model, description, droppable, storable)
VALUES
    -- A. Bahan & Menu Restoran / Pedagang / Lounge (#28..#49)
    ( 28, 'sambal',            'Sambal Nusantara',      30,  0.0, 0.0,  2.0,  0.0,  0.0, 'ingredient',  150, '',                   11722, 'Bumbu sambal pedas bahan masakan Pedagang & Lounge.', 1, 1),
    ( 29, 'beras',             'Beras Putih',           30,  0.0, 0.0,  0.0,  0.0,  0.0, 'ingredient',  500, '',                    2060, 'Bahan pokok beras untuk olahan nasi di dapur Lounge.', 1, 1),
    ( 30, 'gula',              'Gula Pasir',            30,  0.0, 0.0,  0.0,  0.0,  0.0, 'ingredient',  250, '',                    1575, 'Bahan pemanis masakan dan minuman segar Lounge.', 1, 1),
    ( 31, 'garam',             'Garam Dapur',           30,  0.0, 0.0,  0.0,  0.0,  0.0, 'ingredient',  200, '',                    1279, 'Bumbu garam dapur untuk olahan restoran.', 1, 1),
    ( 32, 'garam_kristal',     'Garam Kristal',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'ingredient',  250, '',                    1611, 'Garam kristal murni kualitas tinggi hasil tambang/olah.', 1, 1),
    ( 33, 'bakso',             'Bakso Hangat',          10, 12.0, 0.0, 45.0, 10.0,  8.0, 'consumable',  350, 'burger.png',         19567, 'Semangkuk bakso hangat gurih (+12 HP, +45 Lapar, -8 Stres).', 1, 1),
    ( 34, 'bubur_pedas',       'Bubur Pedas',           10, 10.0, 0.0, 40.0, 12.0,  8.0, 'consumable',  320, 'burger.png',         19568, 'Bubur rempah khas nusantara (+10 HP, +40 Lapar, -8 Stres).', 1, 1),
    ( 35, 'nasi_pecel',        'Nasi Pecel',            10, 12.0, 0.0, 48.0,  0.0,  6.0, 'consumable',  350, 'burger.png',          2218, 'Nasi hangat dengan sayuran & bumbu kacang (+12 HP, +48 Lapar).', 1, 1),
    ( 36, 'nasi_uduk',         'Nasi Uduk',             10, 10.0, 0.0, 42.0,  0.0,  5.0, 'consumable',  340, 'burger.png',         19567, 'Nasi uduk gurih santan (+10 HP, +42 Lapar, -5 Stres).', 1, 1),
    ( 37, 'kebab_a5',          'Kebab A5 Spesial',      10, 18.0, 0.0, 60.0,  0.0, 12.0, 'consumable',  380, 'burger_chicken.png',  2768, 'Kebab daging premium olahan Pedagang (+18 HP, +60 Lapar, -12 Stres).', 1, 1),
    ( 38, 'tahu_bulat',        'Tahu Bulat',            15,  5.0, 0.0, 22.0,  0.0,  4.0, 'consumable',  180, 'burger.png',          2703, 'Camilan gorengan hangat (+5 HP, +22 Lapar).', 1, 1),
    ( 39, 'es_teh',            'Es Teh Manis',          10,  5.0, 0.0,  0.0, 45.0,  8.0, 'consumable',  250, 'water.png',           1546, 'Es teh segar pelepas dahaga (+5 HP, +45 Haus, -8 Stres).', 1, 1),
    ( 40, 'teh_jeruk',         'Es Teh Jeruk',          10,  6.0, 0.0,  0.0, 48.0, 10.0, 'consumable',  260, 'water.png',           1546, 'Minuman teh perasan jeruk segar (+6 HP, +48 Haus, -10 Stres).', 1, 1),
    ( 41, 'choco_matcha',      'Choco Matcha',          10,  8.0, 0.0, 10.0, 50.0, 15.0, 'consumable',  280, 'sprunk.png',          1667, 'Minuman cokelat matcha premium (+8 HP, +50 Haus, -15 Stres).', 1, 1),
    ( 42, 'kopi_kenangan',     'Kopi Susu',             10,  5.0, 0.0,  5.0, 40.0, 18.0, 'consumable',  260, 'sprunk.png',         19835, 'Kopi susu dingin pereda lelah (+40 Haus, -18 Stres).', 1, 1),
    ( 43, 'jus_apel',          'Jus Apel Segar',        10,  8.0, 0.0,  8.0, 45.0, 10.0, 'consumable',  260, 'water.png',           1546, 'Jus buah apel menyegarkan (+8 HP, +45 Haus, -10 Stres).', 1, 1),
    ( 44, 'beer',              'Bir Dingin',            10,  0.0, 0.0,  0.0, 20.0, 20.0, 'consumable',  350, 'sprunk.png',          1543, 'Minuman alkohol ringan pereda stres (-20 Stres).', 1, 1),
    ( 45, 'vodka',             'Vodka',                  5,  0.0, 0.0,  0.0, 15.0, 28.0, 'consumable',  450, 'sprunk.png',          1544, 'Minuman keras kadar tinggi (-28 Stres).', 1, 1),
    ( 46, 'wine',              'Anggur Merah (Wine)',    5,  0.0, 0.0,  0.0, 20.0, 25.0, 'consumable',  450, 'sprunk.png',          1544, 'Minuman anggur elegan khas Lounge (-25 Stres).', 1, 1),
    ( 47, 'tequila',           'Tequila',                5,  0.0, 0.0,  0.0, 15.0, 26.0, 'consumable',  450, 'sprunk.png',          1544, 'Minuman keras tequila (-26 Stres).', 1, 1),
    ( 48, 'rokok',             'Rokok',                 20,  0.0, 0.0,  0.0,  0.0, 20.0, 'consumable',   50, '',                   19896, 'Sebatang rokok pereda stres sementara (-20 Stres).', 1, 1),
    ( 49, 'korek_api',         'Korek Api',              5,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',         60, '',                   19998, 'Pemantik api untuk rokok atau petasan.', 1, 1),

    -- B. Hasil Pertanian & Perkebunan Sawit (#50..#58)
    ( 50, 'bibit_padi',        'Bibit Padi',            30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    100, '',                    2663, 'Bibit padi siap tanam di lahan pertanian.', 1, 1),
    ( 51, 'bibit_cabe',        'Bibit Cabe',            30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    100, '',                    2663, 'Bibit cabai siap tanam di lahan pertanian.', 1, 1),
    ( 52, 'bibit_tebu',        'Bibit Tebu',            30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    100, '',                    2663, 'Bibit tebu siap tanam di lahan pertanian.', 1, 1),
    ( 53, 'padi',              'Padi Panen',            25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    300, '',                     804, 'Hasil panen padi. Olah menjadi Beras atau jual di Pasar.', 1, 1),
    ( 54, 'cabe',              'Cabai Segar',           25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    200, '',                    2253, 'Hasil panen cabai segar untuk Sambal atau Pasar.', 1, 1),
    ( 55, 'tebu',              'Batang Tebu',           25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    350, '',                     806, 'Hasil panen tebu. Olah menjadi Gula Pasir.', 1, 1),
    ( 56, 'tandan_sawit',      'Tandan Buah Sawit',     20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    600, '',                    1463, 'Buah kelapa sawit segar hasil perkebunan.', 1, 1),
    ( 57, 'minyak_sawit',      'Minyak Sawit Kemas',    20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, '',                    1650, 'Hasil olahan kelapa sawit siap jual di Pasar.', 1, 1),
    ( 58, 'sampah_makanan',    'Sampah Makanan',        25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    200, 'garbage.png',         2840, 'Limbah organik untuk didaur ulang.', 1, 1),

    -- C. Hasil Peternakan Ayam, Susu, Perburuan & Medis (#59..#67)
    ( 59, 'ayam_hidup',        'Ayam Hidup',            15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    650, '',                   16776, 'Ayam hidup dari peternakan. Bawa ke tempat potong ayam.', 1, 1),
    ( 60, 'ayam_potong',       'Ayam Potong',           20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, 'venison.png',         2804, 'Daging ayam potongan siap dikemas atau dimasak.', 1, 1),
    ( 61, 'ayam_kemas',        'Ayam Kemas',            20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    400, 'paperbag.png',        2768, 'Ayam kemasan higienis siap jual di Pasar Kota.', 1, 1),
    ( 62, 'bulu_ayam',         'Bulu Ayam',             30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    100, '',                   19517, 'Hasil sampingan pemotongan ayam untuk bahan kerajinan.', 1, 1),
    ( 63, 'susu_fresh',        'Susu Segar',            20,  0.0, 0.0,  0.0, 20.0,  0.0, 'material',    400, 'water.png',          19569, 'Susu mentah hasil perahan sapi peternakan.', 1, 1),
    ( 64, 'susu_murni',        'Susu Murni',            20,  5.0, 0.0,  5.0, 35.0,  5.0, 'consumable',  350, 'water.png',          19570, 'Susu murni pasteurisasi siap minum atau olah.', 1, 1),
    ( 65, 'susu_olahan',       'Susu Olahan Kemas',     20,  8.0, 0.0, 10.0, 40.0,  8.0, 'consumable',  350, 'water.png',          19570, 'Produk susu olahan siap jual di Pasar Kota.', 1, 1),
    ( 66, 'tanduk_rusa',       'Tanduk Rusa',           15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, '',                    6865, 'Tanduk rusa langka hasil perburuan bernilai tinggi.', 1, 1),
    ( 67, 'alprazolam',        'Pil Alprazolam',        10,  5.0, 0.0,  0.0,  0.0, 45.0, 'medical',      80, 'medikit.png',         1241, 'Obat penenang resep EMS untuk meredakan stres berat (-45 Stres).', 1, 1),

    -- D. Hasil Nelayan & Memancing (#68..#73)
    ( 68, 'pancingan',         'Alat Pancing',           2,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        800, '',                   18632, 'Joran pancing lengkap untuk memancing di laut/danau.', 1, 1),
    ( 69, 'umpan_ikan',        'Umpan Pancing',         50,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',     40, '',                    1603, 'Umpan pancing untuk menangkap ikan.', 1, 1),
    ( 70, 'ikan_laut',         'Ikan Laut Segar',       20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    400, '',                   19630, 'Hasil tangkapan ikan laut siap jual di Pasar Ikan.', 1, 1),
    ( 71, 'ikan_tawar',        'Ikan Air Tawar',        20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    350, '',                    1599, 'Hasil pancingan air tawar untuk Pasar atau dimasak.', 1, 1),
    ( 72, 'ikan_hiu',          'Ikan Hiu',               5,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',    1800, '',                    1608, 'Tangkapan satwa laut dilindungi bernilai tinggi di pasar gelap.', 1, 1),
    ( 73, 'penyu',             'Penyu Langka',           5,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',    1500, '',                    1609, 'Satwa laut langka dilindungi.', 1, 1),

    -- E. Minyak, Penjahit, Kayu, Daur Ulang & Tambang Lanjutan (#74..#87)
    ( 74, 'pure_oil',          'Minyak Mentah',         20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    600, '',                    3632, 'Minyak bumi mentah dari sumur kilang Oilman.', 1, 1),
    ( 75, 'petrol',            'Petrol Olahan',         20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, '',                   19621, 'Hasil penyulingan minyak siap jual di Pasar.', 1, 1),
    ( 76, 'gas_tabung',        'Tabung Gas Industri',   15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    700, '',                    1650, 'Tabung gas hasil kilang untuk Pasar Gas Kota.', 1, 1),
    ( 77, 'benang',            'Gulungan Benang',       30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    120, '',                    1902, 'Bahan dasar benang untuk pekerjaan Penjahit.', 1, 1),
    ( 78, 'kain',              'Lembaran Kain',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    250, '',                   11747, 'Kain hasil pintalan siap dijahit menjadi pakaian.', 1, 1),
    ( 79, 'pakaian_jadi',      'Pakaian Jadi',          20,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    350, 'paperbag.png',        2399, 'Pakaian hasil jahitan siap jual di Pasar Tekstil.', 1, 1),
    ( 80, 'kayu_potongan',     'Kayu Potongan',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    450, 'wood_plank.png',      1463, 'Kayu gergajian setengah jadi sebelum dikemas.', 1, 1),
    ( 81, 'botol_bekas',       'Botol Bekas',           30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    150, 'garbage.png',        19570, 'Rongsokan botol untuk didaur ulang di Recycler.', 1, 1),
    ( 82, 'plastik_bekas',     'Plastik Daur Ulang',    30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    150, 'garbage.png',         1264, 'Bahan plastik olahan hasil mesin daur ulang.', 1, 1),
    ( 83, 'kaca_bekas',        'Kaca Daur Ulang',       30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    200, 'scrapmetal.png',      1649, 'Material kaca hasil daur ulang untuk crafting/pasar.', 1, 1),
    ( 84, 'karet_mentah',      'Karet Mentah',          30,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    220, 'scrapmetal.png',      1316, 'Bahan karet hasil daur ulang / perkebunan.', 1, 1),
    ( 85, 'tembaga',           'Logam Tembaga',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    300, 'iron_ingot.png',     11748, 'Logam tembaga olahan untuk bahan crafting.', 1, 1),
    ( 86, 'alumunium',         'Logam Alumunium',       25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    280, 'iron_ingot.png',      2937, 'Logam alumunium ringan untuk bahan crafting.', 1, 1),
    ( 87, 'berlian',           'Berlian Murni',         15,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    150, 'gold_ingot.png',     19941, 'Batu mulia langka hasil tambang bernilai jual sangat tinggi.', 1, 1),

    -- F. Material Crafting, Peralatan, Elektronik, Kriminal & Utilitas (#88..#109)
    ( 88, 'baja',              'Batangan Baja',         25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    400, 'iron_ingot.png',     19772, 'Baja kuat bahan baku crafting senjata & komponen.', 1, 1),
    ( 89, 'plat_besi',         'Plat Besi',             25,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    350, 'scrapmetal.png',      3117, 'Lembaran plat besi untuk crafting rompi & peralatan.', 1, 1),
    ( 90, 'material_rakit',    'Material Rakitan',      50,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',    150, 'scrapmetal.png',     19843, 'Komponen dasar rakitan meja crafting.', 1, 1),
    ( 91, 'box_material',      'Box Material',          10,  0.0, 0.0,  0.0,  0.0,  0.0, 'material',   1200, 'paperbag.png',        2912, 'Paket kotak berisi material rakitan dalam jumlah besar.', 1, 1),
    ( 92, 'tools_kit',         'Tools Kit Mekanik',      5,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',       1200, 'WEAPON_WRENCH.png',  19918, 'Peralatan lengkap bengkel untuk servis & modifikasi.', 1, 1),
    ( 93, 'hacking_card',      'Hacking Card',           5,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     100, 'card_id.png',         1581, 'Kartu peretas elektronik untuk membobol brankas bank.', 1, 1),
    ( 94, 'kunci_t',           'Kunci T (Lockpick)',     5,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     250, 'lockpick.png',         334, 'Alat pembobol kunci pintu atau kendaraan.', 1, 1),
    ( 95, 'linggis',           'Linggis Besi',           3,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     900, 'lockpick.png',       18634, 'Linggis baja untuk membuka paksa brankas/pintu.', 1, 1),
    ( 96, 'pilox',             'Cat Semprot Pilox',      5,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        300, '',                     365, 'Kaleng cat semprot untuk membuat grafiti / spray tag.', 1, 1),
    ( 97, 'handgun_magazine',  'Magasin Pistol',        10,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     250, '',                    2061, 'Magasin amunisi pistol hasil crafting.', 1, 1),
    ( 98, 'shotgun_magazine',  'Magasin Shotgun',       10,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     350, '',                    2061, 'Kotak amunisi shotgun hasil crafting.', 1, 1),
    ( 99, 'rifle_magazine',    'Magasin Rifle',         10,  0.0, 0.0,  0.0,  0.0,  0.0, 'illegal',     400, '',                    2061, 'Magasin amunisi senapan serbu hasil crafting.', 1, 1),
    (100, 'smartphone_item',   'Smartphone',             2,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        200, 'phone.png',          18870, 'Ponsel pintar Kota Impian untuk telepon, pesan & GPS.', 1, 1),
    (101, 'radio_ht',          'Radio HT',               2,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        300, 'radio.png',          19942, 'Walkie-talkie frekuensi untuk komunikasi tim.', 1, 1),
    (102, 'boombox_item',      'Boombox Portabel',       1,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',       1500, '',                    2103, 'Pemutar musik portabel untuk diletakkan di lokasi sekitar.', 1, 1),
    (103, 'senter',            'Senter Taktis',          2,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        250, '',                   18641, 'Lampu senter portabel untuk area gelap.', 1, 1),
    (104, 'masker',            'Masker Wajah',           5,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        100, '',                   19036, 'Penutup wajah untuk menyamarkan identitas di kota.', 1, 1),
    (105, 'backpack_extra',    'Tas Ransel Ekstra',      1,  0.0, 0.0,  0.0,  0.0,  0.0, 'tool',        500, '',                    3026, 'Ransel tambahan kapasitas angkut barang.', 1, 1),
    (106, 'petasan',           'Petasan Perayaan',      10,  0.0, 0.0,  0.0,  0.0,  5.0, 'consumable',  150, '',                    1654, 'Kembang api & petasan untuk acara kota.', 1, 1),
    (107, 'chip_kasino',       'Chip Kasino',          500,  0.0, 0.0,  0.0,  0.0,  0.0, 'misc',         10, 'money.png',           1915, 'Koin taruhan resmi Dragon Casino Kota Impian.', 1, 1),
    (108, 'gacha_coin',        'Koin Gacha',           100,  0.0, 0.0,  0.0,  0.0,  0.0, 'misc',         10, 'money.png',           1930, 'Koin khusus penukaran hadiah Gacha & Coin Shop.', 0, 1),
    (109, 'card_kta',          'Kartu Tanda Anggota',    1,  0.0, 0.0,  0.0,  0.0,  0.0, 'document',     10, 'card_id.png',         1581, 'Kartu Tanda Anggota resmi instansi/faksi Kota Impian.', 0, 1)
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
