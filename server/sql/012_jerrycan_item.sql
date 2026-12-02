-- Migrasi 012: Item Jerigen Kosong (#26) & Jerigen Bensin (#27) untuk fitur SPBU & Pengisian BBM Darurat
-- Idempoten: INSERT IGNORE, 0 DELETE FROM, 0 USE hardcode.

INSERT IGNORE INTO items
    (id, code, display_name, category, max_stack, weight_gram, icon_file, world_model, description, droppable, storable, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief)
VALUES
    (26, 'jerigen_kosong', 'Jerigen Kosong', 'tool', 3, 500, '', 1650, 'Jerigen bahan bakar kosong. Isi di mesin pompa SPBU melalui Otot Mata.', 1, 1, 0, 0, 0, 0, 0),
    (27, 'jerigen_bensin', 'Jerigen Bensin', 'tool', 3, 2500, '', 1650, 'Jerigen berisi bahan bakar darurat (+40% BBM ke kendaraan terdekat).', 1, 1, 0, 0, 0, 0, 0);
