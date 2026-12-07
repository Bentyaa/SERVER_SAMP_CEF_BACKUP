-- Migrasi 013 — Penyelarasan & Perapian Posisi Loker Bersama (Grounded & Pinggir Dinding Bangunan)
-- Idempotent untuk MariaDB 10.4+ (samp_cef_rp). Nol DELETE; hanya UPDATE baris shared_locker seed.

UPDATE storages
SET
    label = 'Loker Bersama Unity Station',
    pos_x = 1754.2000,
    pos_y = -1899.6000,
    pos_z = 13.5665,
    interior = 0,
    virtual_world = 0
WHERE id = 1 AND owner_type = 'shared_locker';

UPDATE storages
SET
    label = 'Loker Bersama Balai Kota',
    pos_x = 1471.1500,
    pos_y = -1798.5000,
    pos_z = 13.6628,
    interior = 0,
    virtual_world = 0
WHERE id = 2 AND owner_type = 'shared_locker';
