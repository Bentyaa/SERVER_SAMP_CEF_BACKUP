-- Migrasi 010: Kartu Identitas Fisik di Tas (KTP, SIM, BPJS, Lisensi Berburu)
-- Idempoten penuh, tanpa hardcode USE database (menarget database aktif samp_cef_rp), tanpa penghapusan data.

INSERT INTO items
    (id, code, display_name, category, max_stack, weight_gram, icon_file, world_model, description, droppable, storable, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief)
VALUES
    (22, 'card_ktp',  'Kartu Tanda Penduduk (KTP)', 'document', 1, 10, '', 1581, 'Kartu identitas resmi Kota Impian. Gunakan untuk memperlihatkan ke sekitar.', 0, 1, 0, 0, 0, 0, 0),
    (23, 'card_sim',  'Surat Izin Mengemudi (SIM)', 'document', 1, 10, '', 1581, 'Kartu SIM resmi SAPD Kota Impian. Gunakan untuk memperlihatkan ke sekitar.', 0, 1, 0, 0, 0, 0, 0),
    (24, 'card_bpjs', 'Kartu Kesehatan (BPJS)',     'document', 1, 10, '', 1581, 'Kartu jaminan kesehatan resmi EMS. Gunakan untuk memperlihatkan ke sekitar.', 0, 1, 0, 0, 0, 0, 0),
    (25, 'card_hunt', 'Kartu Lisensi Berburu',      'document', 1, 10, '', 1581, 'Kartu lisensi berburu resmi Pemerintah. Gunakan untuk memperlihatkan.',      0, 1, 0, 0, 0, 0, 0)
ON DUPLICATE KEY UPDATE
    code = VALUES(code),
    display_name = VALUES(display_name),
    category = VALUES(category),
    max_stack = VALUES(max_stack),
    weight_gram = VALUES(weight_gram),
    icon_file = VALUES(icon_file),
    world_model = VALUES(world_model),
    description = VALUES(description),
    droppable = VALUES(droppable),
    storable = VALUES(storable);
