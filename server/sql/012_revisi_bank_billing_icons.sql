-- Migrasi 012: Jatuh Tempo Auto-Potong Billing & Ikon Item Inventory 9..25 (100% Cocok 1:1)
-- Idempotent untuk MariaDB 10.4.32 (InnoDB, utf8mb4_unicode_ci).
-- Jalankan secara manual pada database aktif (samp_cef_rp).

-- 1. Tambah kolom jatuh tempo & auto-deduct pada tabel player_bills
ALTER TABLE player_bills
    ADD COLUMN IF NOT EXISTS due_at TIMESTAMP NULL DEFAULT NULL AFTER status,
    ADD COLUMN IF NOT EXISTS auto_deducted TINYINT(1) NOT NULL DEFAULT 0 AFTER due_at;

CREATE INDEX IF NOT EXISTS idx_bills_due ON player_bills (recipient_char_id, status, due_at);

-- 2. Pasang icon_file yang cocok 1:1 pada seluruh item ID 9..25
UPDATE items SET icon_file = 'crushed_stone.png'   WHERE id =  9;
UPDATE items SET icon_file = 'furnace_stone.png'   WHERE id = 10;
UPDATE items SET icon_file = 'iron_ingot.png'      WHERE id = 11;
UPDATE items SET icon_file = 'gold_ingot.png'      WHERE id = 12;
UPDATE items SET icon_file = 'wood_log.png'        WHERE id = 13;
UPDATE items SET icon_file = 'wood_plank.png'      WHERE id = 14;
UPDATE items SET icon_file = 'weed.png'            WHERE id IN (15, 16);
UPDATE items SET icon_file = 'uranium_ore.png'     WHERE id = 17;
UPDATE items SET icon_file = 'uranium.png'         WHERE id = 18;
UPDATE items SET icon_file = 'venison.png'         WHERE id = 19;
UPDATE items SET icon_file = 'deer_pelt.png'       WHERE id = 20;
UPDATE items SET icon_file = 'scrapmetal.png'      WHERE id = 21;
UPDATE items SET icon_file = 'card_id.png'         WHERE id = 22;
UPDATE items SET icon_file = 'driver_license.png'  WHERE id = 23;
UPDATE items SET icon_file = 'healt_license.png'   WHERE id = 24;
UPDATE items SET icon_file = 'hunting_license.png' WHERE id = 25;
