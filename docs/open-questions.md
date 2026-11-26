# Daftar Pertanyaan Terbuka, TODO & Asumsi Belum Terverifikasi

Dokumen ini mencatat seluruh item yang masih berupa asumsi/placeholder, TODO teknis, serta hal-hal yang belum dapat diverifikasi tanpa pengujian in-game di PC Windows Anda.

---

## 1. Isian Identitas Server yang Masih Menggunakan Default
- **Nama Server:** Identitas tampilan sudah dimigrasikan ke `"Kota Impian Roleplay"` pada `server/config.example.json`, `server/src/core/config.inc`, UI CEF, dan Launcher (catatan: nama crate/identifier Tauri/folder `%LOCALAPPDATA%` masih dipertahankan sementara agar tidak memutus konfigurasi lokal pengguna).

---

## 2. Hal yang Belum Terverifikasi Secara Runtime / In-Game
1. **Rendering & Fokus Input `omp-cef v1.4.1` pada SA-MP `0.3.DL-R1`:**
   - Komponen server `Cef.dll` (`v1.4.1`) sudah lolos startup & mengemas `scriptfiles/cef/rp_ui.pak` (AES-256), namun sisi klien (`cef.asi`, `client.dll`, `renderer.exe`, `client-files-v1.4.1.zip` + `dinput8.dll`) **belum diuji di dalam `gta_sa.exe`**.
   - **TODO verifikasi manual:** Pastikan input keyboard saat mengetik di halaman Login tidak bocor ke kontrol game (`T`/`F`/`Enter`) dan `CEF_ToggleSpawnScreen(playerid, false)` menyembunyikan tombol Spawn bawaan SA-MP dengan bersih.
2. **Koneksi Nyata `pBlueG/SA-MP-MySQL R41-4` ke MySQL 8 / MariaDB Lokal:**
   - Plugin `mysql.dll` (`R41-4`) sudah terverifikasi **termuat sukses** di `open.mp v1.6.7.3218`, tetapi belum diuji terhadap server MySQL/MariaDB aktif (khususnya jika MySQL 8 Anda memakai plugin autentikasi default `caching_sha2_password` — `libmariadb.dll` bawaan `R41-4` tahun 2017 kadang memerlukan user MySQL dengan `mysql_native_password` atau MariaDB 10.x/11.x).
   - **TODO verifikasi manual:** Jika muncul error autentikasi MySQL 8 saat Tahap 5, laporkan isi `server/log.txt` agar kita tangani sesuai opsi MySQL/MariaDB Anda.
3. **Verifikasi Hash `samp.dll` Spesifik untuk SA-MP `0.3.DL-R1`:**
   - `launcher/src-tauri/src/gta.rs` sudah menghitung SHA-256 `samp.dll`, tetapi belum menerapkan pemblokiran keras berdasarkan hash `samp.dll` karena kita belum memiliki nilai SHA-256 resmi dari instalasi `samp.dll` `0.3.DL-R1` yang Anda gunakan.
   - **TODO:** Setelah Anda menjalankan launcher di PC Anda, catat `samp_dll_sha256` dari instalasi `0.3.DL-R1` bersih Anda jika ingin mengaktifkan peringatan ketidakcocokan versi klien otomatis.
4. **Distribusi File Klien CEF Besar (`client-files-v1.4.1.zip`, ~168 MB):**
   - Arsip `client-files-v1.4.1.zip`, `cef.asi`, `client.dll`, dan `renderer.exe` dari `aurora-mp/omp-cef v1.4.1` belum diunduh ke `vendor/downloads/` pada sesi ini karena ukurannya besar (~176 MB) dan hanya dipakai untuk staging CDN/klien GTA:SA saat tes manual Tahap 2/4.
   - **TODO:** Unduh dari https://github.com/aurora-mp/omp-cef/releases/tag/v1.4.1 saat Anda siap melakukan pengujian in-game atau mengisi folder staging `manifest-tools`.
5. **Launcher Launch Metode A (`samp.exe <ip>:<port>`):**
   - Belum diuji terhadap `samp.exe` aktual di PC Anda (apakah langsung connect atau membutuhkan interaksi UI `samp.exe` bergantung revisi `samp.exe`). Jika `samp.exe` pada instalasi `0.3.DL-R1` Anda membuka dialog konfirmasi sebelum connect, kita bisa mengevaluasi integrasi dengan `omp-launcher` resmi di iterasi berikutnya.
6. **Sinkronisasi Katalog Item Database (`items`) vs Pawn (`Inv_InitCatalogDefaults`):**
   - Saat ini katalog 4 item awal (`Air Mineral`, `Nasi Goreng`, `Kotak P3K`, `Rompi Anti Peluru`) didefinisikan di `server/sql/001_init.sql` dan dicerminkan di `Inv_InitCatalogDefaults()` agar tetap jalan saat Mode Tes CEF tanpa DB.
   - **TODO:** Pada pengembangan lanjutan Tahap 5.5, muat katalog `items` secara dinamis dari tabel MySQL saat `OnGameModeInit`.
