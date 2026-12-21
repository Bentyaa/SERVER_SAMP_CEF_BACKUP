-- 026_remove_jobs.sql
-- Migrasi non-destruktif & idempoten untuk penghapusan 14 pekerjaan di EVOSTATE ROLEPLAY:
--   4=Pabrik Ayam, 5=Perkebunan Sawit, 6=Pekerja Minyak, 7=Truk Kargo, 8=Penjahit,
--   9=Peternak Susu, 11=Nelayan, 12=Recycler, 13=Mixer Beton, 14=Teknisi Listrik
--   (+ 4 Sidejob: Forklift, Petani Rumput/Mowing, Sweeper, Trashmaster tidak punya job_id).
--
-- PENTING (Anti-Destruktif):
--   - Pertahankan JOB_FARMER = 10 (Petani: Padi/Cabe/Tebu, Lumbung, weeds).
--   - Dilarang menghapus baris `items`, inventory/storage pemain, `audit_logs`,
--     atau menghapus tabel `trash`, `socket`, `weeds`, dll.

UPDATE characters
SET job_id = 0
WHERE job_id IN (4, 5, 6, 7, 8, 9, 11, 12, 13, 14);
