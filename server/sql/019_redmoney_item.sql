-- Migrasi 019 — RedMoney (Uang Kotor) sebagai Item Fisik di Inventory & Brankas (#110)
-- 100% InnoDB, utf8mb4_unicode_ci, idempoten dan aman dijalankan berulang oleh user `root`.

-- 1. Perluas kapasitas stack & kuantitas item dari SMALLINT UNSIGNED (65.535) menjadi INT UNSIGNED
--    agar pemain dapat membawa dan menyimpan tumpukan Uang Kotor hingga 10.000.000 per slot.
ALTER TABLE items
    MODIFY COLUMN max_stack INT UNSIGNED NOT NULL DEFAULT 20;

ALTER TABLE character_inventory
    MODIFY COLUMN quantity INT UNSIGNED NOT NULL DEFAULT 1;

ALTER TABLE storage_items
    MODIFY COLUMN quantity INT UNSIGNED NOT NULL;

ALTER TABLE dropped_items
    MODIFY COLUMN quantity INT UNSIGNED NOT NULL;

-- 2. Tambahkan item fisik #110: Uang Kotor (RedMoney)
--    Berat 0 gram/lembar agar tidak membebani kapasitas 20 kg tas, stack hingga 10.000.000,
--    kategori 'illegal' (terdeteksi /geledah & /melt SAPD), ikon terverifikasi 'black_money.png'.
INSERT INTO items
    (id, code, display_name, max_stack, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief, category, weight_gram, icon_file, world_model, description, droppable, storable)
VALUES
    (110, 'red_money', 'Uang Kotor (RedMoney)', 10000000, 0.0, 0.0, 0.0, 0.0, 0.0, 'illegal', 0, 'black_money.png', 1212, 'Uang hasil tindak kriminal ilegal. Cuci di lokasi rahasia (/cuciuang) atau simpan di Brankas Gang.', 1, 1)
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
