-- Migrasi 012: Jatuh Tempo Auto-Potong Billing & Ikon Item Inventory yang Cocok 1:1
-- Idempotent untuk MariaDB 10.4.32 (InnoDB, utf8mb4_unicode_ci).
-- Jalankan secara manual pada database aktif (samp_cef_rp).

-- 1. Tambah kolom jatuh tempo & auto-deduct pada tabel player_bills
ALTER TABLE player_bills
    ADD COLUMN IF NOT EXISTS due_at TIMESTAMP NULL DEFAULT NULL AFTER status,
    ADD COLUMN IF NOT EXISTS auto_deducted TINYINT(1) NOT NULL DEFAULT 0 AFTER due_at;

CREATE INDEX IF NOT EXISTS idx_bills_due ON player_bills (recipient_char_id, status, due_at);

-- 2. Pasang HANYA icon_file yang benar-benar cocok 1:1 dari GAMEMODE-AS-INVENTORY\web\images.
--    Item yang belum memiliki gambar spesifik (9..14, 17..20) dikosongkan ('') agar tidak salah ikon.
UPDATE items SET icon_file = ''                    WHERE id IN (9, 10, 11, 12, 13, 14, 17, 18, 19, 20);
UPDATE items SET icon_file = 'weed.png'            WHERE id IN (15, 16);
UPDATE items SET icon_file = 'scrapmetal.png'      WHERE id = 21;
UPDATE items SET icon_file = 'card_id.png'         WHERE id = 22;
UPDATE items SET icon_file = 'driver_license.png'  WHERE id = 23;
UPDATE items SET icon_file = 'healt_license.png'   WHERE id = 24;
UPDATE items SET icon_file = 'hunting_license.png' WHERE id = 25;
