-- 027_cleanup_removed_jobs.sql
-- Pembersihan lanjutan non-destruktif & idempoten untuk sisa 14 pekerjaan yang dihapus di EVOSTATE ROLEPLAY.
--
-- KEBIJAKAN NON-DESTRUKTIF:
--   - TIDAK menghapus baris `items` (termasuk #111 `beton_campuran`), inventory/storage pemain,
--     `bank_transactions`, `audit_logs`, atau tabel `trash`, `socket`, `weeds`, `lumbung`.
--   - Pertahankan 100% Petani (JOB_FARMER = 10), Penambang (#1), Tukang Kayu (#2), Supir Bus (#3),
--     Kurir Paket, Crime Berburu (daging_rusa #19 & kulit_rusa #20 di Pasar #4).
--
-- =============================================================================
-- FULL ROW BACKUP UNTUK ROLLBACK MANUAL (sebelum pembersihan world_labels & world_doors)
-- =============================================================================
-- INSERT IGNORE INTO world_labels (id, label_text, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world) VALUES
--   (17, '{FFFF00}MAX PETROL 100', 486.406, 1300.94, 10.0656, 0, 0, 180.798, 0, 0),
--   (18, '{FFFF00}MAX PETROL 100', 490.226, 1294.84, 10.0656, 0, 0, 272.346, 0, 0),
--   (19, '{FFFF00}MAX GAS 100', 281.762, 1340.88, 11.8371, 0, 0, 94.7752, 0, 0),
--   (20, '{FFFF00}MAX PUREOIL 100', 485.842, 1534.14, 1.8651, 0, 0, 89.9134, 0, 0);
--
-- INSERT IGNORE INTO world_doors (id, name, pickup_model, map_icon, locked, min_admin, faction_id, family_id, allow_vehicle, is_custom, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, int_x, int_y, int_z, int_a, int_interior, int_vw) VALUES
--   (6, 'Recycler', 2912, 0, 0, 0, 0, -1, 0, 1, 2291.87, 2764.06, 10.8203, 269.608, 0, 0, -1464.84, 2646.84, 28.9015, 178.457, 6, 0);
--
-- Rollback pasar_points:
--   UPDATE pasar_points SET active = 1 WHERE id IN (1, 2, 7, 8);
--   UPDATE pasar_points SET name = 'Pasar Ayam Kemas' WHERE id = 4;
--   UPDATE pasar_points SET name = 'Pasar Susu Olahan' WHERE id = 5;
-- =============================================================================

-- 1. Hapus 4 papan teks 3D khusus Oilman (tabel world_labels tidak memiliki kolom active)
DELETE FROM world_labels WHERE id IN (17, 18, 19, 20);

-- 2. Hapus 1 pintu teleport interior khusus Recycler (tabel world_doors tidak memiliki kolom active)
DELETE FROM world_doors WHERE id = 6 AND name = 'Recycler';

-- 3. Nonaktifkan 4 kios Pasar yang eksklusif milik job yang dihapus:
--    #1 Pasar Pakaian (Tailor), #2 Pasar Hasil Daur (Recycler/Sawit),
--    #7 Pasar Gas Kota (Oilman), #8 Pasar Ikan Nelayan (Nelayan).
UPDATE pasar_points SET active = 0 WHERE id IN (1, 2, 7, 8);

-- 4. Pertahankan & selaraskan nama 2 kios Pasar aktif:
--    #4 dipakai Crime Berburu (daging_rusa #19 & kulit_rusa #20)
--    #5 dipakai Petani (Padi #53, Cabai #54, Tebu #55)
UPDATE pasar_points SET name = 'Pasar Daging & Berburu', active = 1 WHERE id = 4;
UPDATE pasar_points SET name = 'Pasar Pangan & Hasil Tani', active = 1 WHERE id = 5;

-- 5. Pastikan komoditas Petani (Padi #53, Cabai #54, Tebu #55) aktif dijual di Pasar #5 (pasar_type = 1)
INSERT INTO pasar_prices (id, pasar_type, item_id, sell_price, active) VALUES
  (28, 1, 53, 135, 1),
  (29, 1, 54, 150, 1),
  (30, 1, 55, 140, 1)
ON DUPLICATE KEY UPDATE
  pasar_type = VALUES(pasar_type),
  item_id = VALUES(item_id),
  sell_price = VALUES(sell_price),
  active = VALUES(active);
