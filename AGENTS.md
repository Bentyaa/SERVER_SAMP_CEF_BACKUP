# AGENTS.md — Panduan Agen Workspace `D:\SERVER_SAMP_CEF`

Dokumen ini disinkronkan dengan `.agent/rules/context-sync.md` dan berlaku untuk seluruh agen AI yang bekerja di proyek **Kota Impian Roleplay (SA-MP CEF)**.

## 1. Protokol Handoff Wajib (`PROJECT_CONTEXT.md`)
1. **Mulai Sesi:** Selalu baca `PROJECT_CONTEXT.md` terlebih dahulu sebelum menyentuh kode, build, atau konfigurasi apa pun.
2. **Selesai Tugas:** Setiap kali ada perubahan kode (`D:\SERVER_SAMP_CEF`, `D:\omp-cef-custom`, `D:\gta\GTA SAMP ORI`), build/deploy biner, commit/push, atau konfigurasi, **wajib perbarui `PROJECT_CONTEXT.md`** (Status Terakhir, Changelog bertanggal, daftar fitur/file terdampak, SHA-256 `client.dll`/`renderer.exe` bila di-rebuild, serta *Next Steps*) sebelum memberikan jawaban akhir.
3. **Kualitas:** Jaga `PROJECT_CONTEXT.md` tetap padat, faktual, bebas duplikasi, dan ringkas entri changelog lama bila mulai panjang.

## 2. Pengingat Cepat Anti-Regresi
- **Pawn (`open.mp`):** Selalu compile via `server\scripts\build.ps1` (flag **`-O1`**, dilarang `-O2`, wajib 0 error & 0 warning). Semua perubahan uang wajib lewat API `Econ_*` (`gEconDbHandle`), 0 `%s` di `mysql_format`.
- **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi npm). Verifikasi dengan `npm run build` dan `npm test`.
- **Custom `omp-cef` (`D:\omp-cef-custom`):**
  - Panggil `CWorld::ProcessLineOfSight` (`0x56BA00`) **hanya** di `NetGameHook::OnProcessGameStuffTick` (bukan di `Present()`).
  - **Jangan** tambahkan polling `GetAsyncKeyState(VK_LMENU)` atau blokir `WM_SYSKEYDOWN`/`WM_SYSCOMMAND` di `runtime.cpp`.
  - Cek ped dalam kendaraan via `ped->m_nPedFlags.bInVehicle` (bukan `m_pVehicle != nullptr`).
  - Pertahankan payload 1-string `oxtarget:raycastHit` (`entityType|modelId|hx|hy|hz|dist|ex|ey|ez`), pemblokiran tombol native SA-MP (`T`, `F1`, `F4`, `F6`, `TAB`), serta proteksi `.gitignore` di `D:\gta\GTA SAMP ORI` (file > 100 MB dilarang masuk Git).
