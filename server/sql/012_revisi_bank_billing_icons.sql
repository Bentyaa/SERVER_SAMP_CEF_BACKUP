-- Migrasi 012: Jatuh Tempo Auto-Potong Billing & Ikon Item Inventory 9..25
-- Idempotent untuk MariaDB 10.4.32 (InnoDB, utf8mb4_unicode_ci).
-- Jalankan secara manual pada database aktif (samp_cef_rp).

-- 1. Tambah kolom jatuh tempo & auto-deduct pada tabel player_bills
ALTER TABLE player_bills
    ADD COLUMN IF NOT EXISTS due_at TIMESTAMP NULL DEFAULT NULL AFTER status,
    ADD COLUMN IF NOT EXISTS auto_deducted TINYINT(1) NOT NULL DEFAULT 0 AFTER due_at;

CREATE INDEX IF NOT EXISTS idx_bills_due ON player_bills (recipient_char_id, status, due_at);

-- 2. Lengkapi icon_file pada seluruh item ID 9..25 yang sebelumnya kosong
UPDATE items SET icon_file = 'garbage.png'         WHERE id =  9 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'scrapmetal.png'      WHERE id = 10 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'scrapmetal.png'      WHERE id = 11 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'money.png'           WHERE id = 12 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'paperbag.png'        WHERE id = 13 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'paperbag.png'        WHERE id = 14 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'weed.png'            WHERE id = 15 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'weed.png'            WHERE id = 16 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'meth.png'            WHERE id = 17 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'cocaine.png'         WHERE id = 18 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'burger.png'          WHERE id = 19 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'paperbag.png'        WHERE id = 20 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'WEAPON_WRENCH.png'   WHERE id = 21 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'card_id.png'         WHERE id = 22 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'driver_license.png'  WHERE id = 23 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'healt_license.png'   WHERE id = 24 AND (icon_file IS NULL OR icon_file = '');
UPDATE items SET icon_file = 'hunting_license.png' WHERE id = 25 AND (icon_file IS NULL OR icon_file = '');
