---
trigger: always_on
description: Wajib baca dan perbarui PROJECT_CONTEXT.md di awal dan akhir setiap sesi agar handoff lintas akun/sesi tetap sinkron.
---

# Aturan Sinkronisasi Konteks Proyek (`PROJECT_CONTEXT.md`)

Aturan ini bersifat **WAJIB** untuk setiap agen/sesi di workspace `D:\SERVER_SAMP_CEF`.

## 1. Awal Sesi / Akun Baru (Sebelum Mengedit Kode)
- **WAJIB** baca `D:\SERVER_SAMP_CEF\PROJECT_CONTEXT.md` terlebih dahulu sebelum mengedit kode, menjalankan build, atau membuat keputusan arsitektur apa pun.
- Patuhi seluruh bagian **Catatan Teknis Kritis & Anti-Regresi** di `PROJECT_CONTEXT.md` (termasuk aturan `CWorld::ProcessLineOfSight`, larangan polling `VK_LMENU`/blokir `WM_SYSKEYDOWN`, cek `ped->m_nPedFlags.bInVehicle`, format payload 1-string `oxtarget:raycastHit`, flag `-O1` Pawn, serta API ekonomi atomik).

## 2. Akhir Tugas (Auto-Update Wajib)
Setiap kali selesai menjalankan tugas yang mengubah **kode** (Server Pawn, SQL, UI CEF, C++ `D:\omp-cef-custom`, Launcher), **build/deploy biner**, **branch/commit Git**, atau **konfigurasi**, **WAJIB** perbarui `PROJECT_CONTEXT.md` **sebelum menutup jawaban kepada user**:
1. Perbarui tanggal `Terakhir Diperbarui` dan branch/commit aktif.
2. Perbarui bagian **Status Terakhir** (daftar file terdampak & status commit/push).
3. Tambahkan entri baru bertanggal pada **Changelog Ringkas** (format `YYYY-MM-DD`).
4. Jika `client.dll` atau `renderer.exe` di-rebuild/deploy, hitung dan perbarui **SHA-256** serta ukurannya di bagian Prosedur Build & Deploy.
5. Perbarui **Daftar Fitur** atau **Catatan Teknis Kritis** bila ada fitur baru atau temuan anti-regresi baru.
6. Perbarui **Next Steps / Pending Tasks** agar sesi/akun berikutnya langsung tahu langkah lanjutan.

*(Lewati pembaruan `PROJECT_CONTEXT.md` hanya untuk pertanyaan baca-saja / Q&A murni yang tidak mengubah file, build, atau konfigurasi apa pun.)*

## 3. Aturan Kualitas Dokumen
- Jaga agar `PROJECT_CONTEXT.md` tetap **ringkas, faktual, dan tidak duplikatif** (target nyaman dibaca dalam satu kali `read_file`).
- Jangan menulis klaim yang belum diverifikasi di disk/terminal/in-game.
- Jika bagian **Changelog Ringkas** melebihi ~10–12 entri, padatkan entri lama menjadi ringkasan milestone per fase agar ukuran dokumen tetap ramping.
