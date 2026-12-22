# ANTIGRAVITY.md — Panduan Handoff Khusus Agen Antigravity (EVOSTATE ROLEPLAY)

> **Dokumen Handoff Multi-Agent (Khusus Antigravity — Bebas Rahasia)**
> **Terakhir Diperbarui:** 2026-12-21 WIB
> **Branch Aktif:** `feat/ux-pause-loading-discord-auth`
> **Repositori Utama:** `D:\SERVER_SAMP_CEF` (`https://github.com/Bent009/server-samp-cef.git`)

---

## 1. Identitas Dokumen & Protokol Ganti Agen (`Antigravity ↔ Codex`)

### Peran Masing-Masing Dokumen Handoff
| Dokumen | Pemilik | Peran |
|---|---|---|
| `PROJECT_CONTEXT.md` | Bersama (Antigravity & Codex) | Sumber kebenaran teknis induk (*Single Source of Truth*), arsitektur, anti-regresi, dan changelog ringkas. |
| `ANTIGRAVITY.md` | **Khusus Antigravity** | Buku kerja, standar operasional, inventaris artefak/ID produksi, backlog prioritas, dan log handoff sesi Antigravity. |
| `CODEX.md` | Khusus Codex | Ruang terpisah yang akan dibuat/dikelola Codex sendiri nanti. **Antigravity dilarang membuat atau menimpa `CODEX.md`.** |

### Checklist Wajib Setiap Mulai Sesi / Ganti Agen
1. Jalankan `git status -s`, `git branch -vv`, dan `git log -n 10 --oneline` sebelum menyentuh file apa pun.
2. Baca `PROJECT_CONTEXT.md`, `ANTIGRAVITY.md`, dan `CODEX.md` (apabila sudah ada).
3. **Satu agen aktif per waktu** pada branch yang sama; pastikan tidak menimpa perubahan agen lain yang belum di-commit.
4. Jangan pernah melakukan `git push --force` atau merge ke `main` tanpa instruksi eksplisit dari pemilik proyek.
5. Sebelum menutup sesi yang mengubah kode/build/deploy/konfigurasi, wajib perbarui **Tabel Log Handoff Sesi** di bawah serta `PROJECT_CONTEXT.md`.
6. **Aturan Wajib Update `ANTIGRAVITY.md` (Setiap Selesai Tugas):** Setiap kali Antigravity selesai mengerjakan tugas **apa pun** (perubahan kode, audit read-only, perbaikan bug, migrasi DB, dokumentasi, build, Git, maupun deploy Azure — sekecil apa pun), Antigravity **WAJIB** langsung memperbarui `ANTIGRAVITY.md` secara **append-only** (tambahkan entri bertanggal WIB berisi ringkasan tugas, file/commit/hash, status verifikasi/deploy, dan *next step* — tanpa menghapus riwayat lama) **sebelum** mengakhiri sesi/laporan.
7. **Aturan Sinkronisasi Otomatis Hub (`D:\New-Project\PROJECT-SAMP-EVOSTATE\`):** Folder kerja utama tetap `D:\SERVER_SAMP_CEF` (dan `D:\omp-cef-custom` untuk C++). Hook `post-commit` menyinkronkan setiap commit lokal secara otomatis ke `01-REPOS\`. Setiap kali selesai **`git push`**, jalankan `pwsh -File D:\SERVER_SAMP_CEF\tools\sync-evostate-hub.ps1 -Event push -Repo <server|cef|all>` (atau `powershell -NoProfile -ExecutionPolicy Bypass -File ...` bila `pwsh` tidak tersedia). Setiap kali selesai **deploy Azure**, jalankan skrip dengan `-Event deploy -BackupTag "<tag>"` (sertakan `-ProductionMainAmx` + `-ExpectedSha256` bila `main.amx` berubah). Setiap kali selesai **rilis publik Launcher**, jalankan `-Event release` setelah Worker 100% aktif.

---

## 2. Peraturan Permanen, Standar & Batasan Wajib

### Komunikasi & Keamanan
- **Bahasa:** Seluruh jawaban, laporan, dan dokumentasi menggunakan **Bahasa Indonesia** dan selalu menyertakan **kesimpulan** di akhir laporan/jawaban.
- **Nol Kebocoran Rahasia:** Dilarang keras mencetak, menyalin, atau menulis isi `.env`, `DISCORD_BOT_TOKEN`, `DISCORD_CLIENT_SECRET`, password MySQL, session cookies, kunci SSH (`.pem`), atau private signing key ke output chat, dokumentasi, maupun commit Git.
- **Daftar File Lokal yang Dilarang Di-stage / Di-commit / Ditimpa:**
  - `server/config.json` (konfigurasi lokal/produksi terpisah)
  - `server/scriptfiles/db.ini`
  - `server/components/Cef.dll` (varian loopback localhost)
  - `server/svlog.txt`
  - `C:\xampp\mysql\bin\my.ini`
  - `.env` (baik di root maupun `bot/.env`)
  - `D:\EVOSTATE-local-backups\` dan wrapper `EVO_LOCAL_TEST`
  - Artefak & branch **AETHER** (`feat/aether-ai-tester`, `tools/ai-tester/`)

### Standar Build, Pengujian & Anti-Regresi
- **UI CEF (`ui/`):** Vanilla HTML/CSS/ES Modules (0 dependensi npm, 0 `innerHTML`, 0 `backdrop-filter` berat, 0 `@keyframes`/`infinite`, 0 `<select>` native, 0 CDN, 0 `<img src="">`). Wajib lulus `npm run build` (0 path hilang) dan `npm test`.
- **Pawn (`open.mp`):** Wajib compile lewat `server\scripts\build.ps1` dengan flag **`-O1`** (dilarang `-O2`), hasil wajib **`0 error, 0 warning`**. Build produksi wajib **tanpa `EVO_LOCAL_TEST`** dan dengan **`LOADING_LOCAL_BYPASS = 0`**.
- **Database & Ekonomi Pawn:** 0 `%s` pada `mysql_format`, 0 `mysql_query` sinkron, 0 `gettime()`, 0 `SendClientMessage` mentah; seluruh perubahan uang wajib lewat `Econ_Charge` / `Econ_Credit` (`gEconDbHandle`).
- **Bot (`bot/`):** Wajib lulus `npm run check` dan `npm test` bila ada perubahan; 100% *parameterized queries* (`?`).
- **Launcher (`launcher/`):** Jalankan `cargo test` bila ada perubahan Rust/Tauri. Jangan gunakan Launcher Developer build lama (15 Des); selalu pakai rilis `0.1.2+`. Jangan jalankan `restore-original.ps1` lama saat ingin bermain di server live Azure.
- **Kebersihan Git:** Selalu jalankan `git diff --check` sebelum commit.

### Standar Deploy Produksi Azure (`Standard_B2ats_v2`, 1 GiB RAM)
1. Selalu cek jumlah pemain online (`characters.is_online <> 0`) terlebih dahulu. Jika `> 0`, buat backup dulu lalu **jeda dan minta konfirmasi** sebelum restart `evostate-samp`.
2. Buat backup *quiesced* bertimestamp di `/opt/evostate/backup/<nama>-<timestamp>/` berisi `nova.sql.gz`, `live.tar`, dan `SHA256SUMS`.
3. Uji restore backup + jalankan file migrasi SQL pada database sementara (clone) terlebih dahulu sebelum diterapkan ke `nova`.
4. **Non-Destruktif terhadap Data Pemain:** Dilarang menghapus baris `items` (termasuk `#111 beton_campuran`), isi inventory/storage pemain, uang, karakter, riwayat transaksi, `audit_logs`, atau menjalankan `DROP TABLE` pada `trash`, `socket`, `weeds`, dll.
5. Jangan pernah menimpa `config.json`, `db.ini`, `.env`, atau plugin/komponen `.so` Linux di produksi.
6. **Auto-Rollback Wajib:** Jika muncul Error startup fatal, `QueryError`, atau crash setelah restart, segera pulihkan dari folder backup lalu restart layanan dan laporkan penyebabnya.

### Aturan Discord, Autentikasi & Keputusan UX Permanen
- **Discord App & Keamanan:** Gunakan aplikasi bot eksisting **`SERVER BOT`** (`1375043002610745405`). Dilarang membuat aplikasi Discord baru atau mereset bot token. Terapkan izin minimum (`Manage Roles`, bukan `Administrator`). Validasi role bersifat 100% server-side (*anti-spoofing* mutlak).
- **Alur Autentikasi:** Wajib role `Verified` dari reaksi `✅` di `#verify`, `1 Discord = maksimal 1 karakter aktif`, tanpa form password & UCP, *sliding session* 30 hari (terenkripsi DPAPI Windows), tiket sekali pakai 45 detik.
- **Auto-Rank Owner Real-Time:** Role Discord `1564133160013267024` otomatis sinkron ke `users.role = 5` (`Admin Lv.5 / Owner`) di `/session`, `/resume`, dan `/ticket`, dicatat di `audit_logs` (`category='discord_owner'`, evaluasi entri terakhir `ORDER BY id DESC LIMIT 1`). Auto-revoke (`OWNER_ROLE_AUTO_REVOKE=true`) hanya mencabut Owner otomatis dan melindungi staf manual (`Lv.1..4`) maupun Owner manual.
- **Keputusan UX & Fitur Terkunci:**
  - `ox_target`: tahan `ALT` → `RMB` fokus kursor → `LMB` pilih (1 opsi = 1 tombol terpusat tanpa duplikat).
  - Loading screen produksi minimal **90 detik** + tombol `MASUK SEKARANG`.
  - Chatlog transparan; peta penuh (*Fullscreen Interactive Map*) transparan tanpa latar gelap solid.
  - **Pekerjaan Aktif (5 Job):** **Penambang (`#1`)**, **Tukang Kayu (`#2`)**, **Supir Bus (`#3`)**, **Petani (`JOB_FARMER = 10` — Padi/Cabai/Tebu, Toko Bibit, Lumbung, `weeds`, Pasar `#5`)**, dan **Kurir Paket** (plus Pengangguran `#0`). **14 job lain telah dihapus bersih** (Pabrik Ayam, Sawit, Oilman, Truk Kargo, Penjahit, Peternak Susu, Nelayan, Recycler, Mixer Beton, Teknisi Listrik, Forklift, Petani Rumput/Mowing, Sweeper, Trashmaster).
  - Sistem lain dipertahankan penuh: 8 Faksi resmi, Crime (berburu + Pasar `#4`, kanabis, uranium, perampokan), Family, Properti, Kendaraan/Showroom/Rental/Modshop, Warung, Loker, `sampvoice.asi` 1.8.0, serta fondasi reusable `pages/minigame/`.
  - **Target Branding Seragam:** **`EVOSTATE ROLEPLAY`** (migrasi bertahap dari sisa teks `KOTA IMPIAN ROLEPLAY`).

---

## 3. Inventaris Lingkungan, Arsitektur, ID & Artefak Terkini (Tanpa Secret)

### Direktori Lokal
- Server & UI Monorepo: `D:\SERVER_SAMP_CEF` (`main`, pengembangan baru bercabang dari `main` di kedua repo)
- Custom `omp-cef` C++ Client: `D:\omp-cef-custom` (`main` == `origin/main` == `feat/ux-pause-loading-discord-auth` == `51782a7`, linear fast-forward selaras `client.dll` `E49C34F3…`; referensi upstream `v1.4.2` `baecbee` di branch lokal `upstream-v1.4.2`)
- Client Overlay GTA: `D:\gta\GTA SAMP ORI`
- Backup Lokal: `D:\EVOSTATE-local-backups\`

### Produksi Azure Utama
- **VM / Host:** `evostate-relay-vm` (`Standard_B2ats_v2`, 1 GiB RAM) — IP `70.153.25.19`
- **Domain Game & Auth:** `play.novastate.my.id:7022` | `https://auth.novastate.my.id` (`/health` → `{"ok":true,"ready":true}`)
- **Direktori Live Server:** `/opt/evostate/samp` (`user: azureuser`)
- **Database Produksi:** MariaDB `nova` (`127.0.0.1:3306`)
- **Layanan Systemd Aktif:** `evostate-samp`, `evostate-auth`, `evostate-bot`, `evostate-tunnel`, `mariadb`
- **Port Aktif (`omp-server`):** `7022/udp` (Game), `7023/udp` (SampVoice), `7025/tcp` (Artwork HTTP), `8022/udp` (CEF KCP)

### Discord IDs (Publik / Non-Secret)
- **Bot Application (`SERVER BOT`):** `1375043002610745405`
- **Guild EVOSTATE:** `1564110460700069888`
- **Channel `#verify`:** `1583328542878343248`
- **Role `Verified`:** `1583338431466184745`
- **Role `Owner` (Auto-Rank Lv.5):** `1564133160013267024`
- **Akun Pemilik:** `Bent` / `Sir_Don` (`users.id = 1`, Discord berakhiran `...6663`)

### Artefak & SHA-256 Terverifikasi
- **`client.dll` (EVOSTATE 0.1.2):** `E49C34F3198DF37422F79248FDC091B039B1BAF727F225D5E6EAAD22215592E1`
- **Launcher Player `0.1.2`:** `570C16B4…`
- **Launcher Developer `0.1.2`:** `F510A8EA…`
- **Installer Setup `0.1.2` (`EVOSTATE-Voice-1.8.0-Launcher-0.1.2-setup.exe`):** `56E81A9900A1E467F3CD8CF61DCF2E6C0AE6A0C00218F8C7053B11E025301E59`
- **Cloudflare Worker `launcher-update`:** Version ID `fa281857-d0da-4b9e-aba7-2bfd093daa22`
- **`main.amx` Produksi Terbaru:** SHA-256 `E7C2623C3115762CE5692EAD455274FBB7081F5A0368C5D4E55FB961E6D7306A` (kompilasi `-O1`, 0 error / 0 warning, tanpa `EVO_LOCAL_TEST`, `LOADING_LOCAL_BYPASS = 0`).

### Daftar Backup Produksi Azure (`/opt/evostate/backup/`)
- `preflight-20261218T034150Z/`
- `stage2-20261218T034854Z/`
- `cut-20261218T042311Z/` (snapshot cutover 0.1.2)
- `owner-rank-20261221-200355/`
- `remove-jobs-20261221-135410/`
- `cleanup-jobs-20261221-143118/` (snapshot pembersihan sisa 14 job & migrasi `027`)

---

## 4. Sudah Dikerjakan (Kronologis + Hash Commit + Bukti)

1. **2026-12-13 — Setup Awal Server Discord EVOSTATE:** Struktur channel (referensi IME Roleplay), 5 aturan AutoMod, role staf/Donatur, serta panduan awal `#peraturan`, `#cara-bermain`, `#panduan-cef`, `#faq`, `#info-server`, dan `#server-status`.
2. **2026-12-17 — UI & Gameplay Core (`d1650c2`, `160a592`):** Chatlog transparan 14 detik, kamera Modshop 360° anti-tembok garasi, Inventory 50+50 slot + uang tunai fisik `#112`, Loker sewa 24 jam (`Open Stash`), Warung split drag-to-buy, `F2` kontekstual Glovebox, serta migrasi SQL `022`–`024` (live di Azure).
3. **2026-12-18 — Tahap 1, Tahap 2 & Cutover EVOSTATE ROLEPLAY v0.1.2 (`51782a7` client, `c371cd5`, `6d74d2b`, `380854b`):**
   - Cutover live pukul `11:23:27 WIB`: loading gate 90 detik offline + audio lokal, `ox_target` ALT+RMB, map fullscreen transparan, Discord OAuth2 + role `Verified` + sliding session 30 hari DPAPI + tiket 45 detik, SQL `025_evostate.sql` (1 Discord = 1 karakter aktif), rilis Launcher `0.1.2` + Worker Cloudflare.
   - Uji login nyata `EVOSTATE-player.exe` berhasil menerbitkan sesi & membuka Character Select `1005`.
4. **2026-12-21 — Auto-Rank Owner (`Admin Lv.5`) dari Role Discord (`0f2943b`):**
   - `bot/src/oauth.js` & `oauth-main.js` menyinkronkan role `1564133160013267024` → `users.role = 5` secara real-time + audit di `audit_logs` + proteksi staf manual & Owner manual (`ORDER BY id DESC LIMIT 1`). Lulus `17/17` test bot, deployed live ke `evostate-auth` tanpa downtime server game.
5. **2026-12-21 — Penghapusan 14 Pekerjaan & Pertahankan Petani (`cf4cfa4`):**
   - Hapus 14 job (6 job 3B-1, 4 job 3C, 4 sidejob 3A), hapus `job_sidejobs.inc` & `job_main_batch1.inc`, pertahankan **Petani (`JOB_FARMER = 10`)**, buat SQL non-destruktif `026_remove_jobs.sql`, lulus `130/130` UI test & Pawn `-O1` `0 error/0 warning`, deployed ke Azure (`rp_ui.pak` 12,23 MB / 303 file, `0 Error`, `0 QueryError`, `6` NPC `ox_target`).
6. **2026-12-21 — Pembersihan Lanjutan Sisa 14 Job + Pembuatan `ANTIGRAVITY.md` (sesi ini):**
   - Bersihkan sisa konstanta/enum mati di `job_config.inc`, hapus `gPasarGasIcon` di `job_disnaker_pasar.inc`, hapus landmark `pasar_gas` & perbarui deskripsi `pasar_kota` di `map-data.js`, buat migrasi `027_cleanup_removed_jobs.sql` (hapus 4 `world_labels` Oilman `id 17..20` & 1 `world_doors` Recycler `id 6` disertai backup rollback lengkap; nonaktifkan 4 kios Pasar mati `#1, #2, #7, #8`; selaraskan nama `#4 Pasar Daging & Berburu` & `#5 Pasar Pangan & Hasil Tani`; aktifkan tarif jual Padi/Cabai/Tebu `#53..#55` di Pasar `#5`).

---

## 5. Sedang Dikerjakan

- **Agen Aktif:** Antigravity
- **Branch:** `main` (pengembangan baru bercabang dari `main` di `D:\SERVER_SAMP_CEF` & `D:\omp-cef-custom`)
- **Status:** Rekonsiliasi `main` di kedua repo selesai (`omp-cef-custom` linear fast-forward di `51782a7`, `upstream-v1.4.2` di `baecbee`). Siap melanjutkan backlog prioritas (**P2** / **P3**).

---

## 6. Akan Dikerjakan (Backlog Terprioritas)

- **P1 — Sistem Update Terpadu di Dalam Launcher (`0.1.3`):** Tauri Updater Ed25519 atau silent NSIS + verifikasi SHA-256 + sinkronisasi runtime dalam 1 pipeline, pemisahan kanal Developer, serta skrip rilis `publish-release.ps1`.
- **P2 — Pengujian End-to-End Produksi Discord Auth:** Uji auto-role `#verify` menggunakan akun Discord non-verified + uji klik `MAIN` kedua (`/resume` *sliding session*) di produksi.
- **P3 — Pembaruan Kanal Discord:** Posting `#download` Launcher (`0.1.2` / `0.1.3`) dan perbarui `#cara-bermain`, `#faq`, `#info-server`, `#guidebook` agar sesuai dengan 5 job aktif + alur Discord OAuth2.
- **P4 — Penyeragaman Branding:** Ganti sisa teks `KOTA IMPIAN ROLEPLAY` → `EVOSTATE ROLEPLAY` (HUD kanan atas, log startup, dll.).
- **P5 — Audit Sisa Statis & Skema Lama:** Evaluasi dekorasi statis `mapping.pwn` (mis. area `Trashmaster Sidejob` baris `60251`) serta arsip/evaluasi tabel `trash`, `socket`, dan item `#111 beton_campuran`.
- **P6 — Merge ke `main`:** Merge `feat/ux-pause-loading-discord-auth` → `main` pada `D:\SERVER_SAMP_CEF` dan `D:\omp-cef-custom` setelah seluruh uji live stabil.
- **P7 — Opsional & Optimasi:** Discord Rich Presence (`discord-ipc-0`), aktivasi Onboarding Discord, optimasi callback lambat startup/tick (`LoadMap`, `PawnCmd_OnGameModeInit`, `OnHudTick`, `CefBridge_SyncEscapeCapture`), serta perapian log penutupan audio stream loading.

---

## 7. Tabel Log Handoff Sesi

| Tanggal (WIB) | Agen | Branch | Commit | Status Deploy | Catatan / Next Step |
|---|---|---|---|---|---|
| 2026-12-18 | Codex / Antigravity | `feat/ux-pause-loading-discord-auth` | `380854b` | LIVE (Azure 0.1.2) | Cutover EVOSTATE 0.1.2, Discord Auth, SQL 025, Launcher 0.1.2. |
| 2026-12-21 | Antigravity | `feat/ux-pause-loading-discord-auth` | `0f2943b` | LIVE (`evostate-auth`) | Auto-rank Owner Lv.5 dari role Discord `1564133160013267024`. |
| 2026-12-21 | Antigravity | `feat/ux-pause-loading-discord-auth` | `cf4cfa4` | LIVE (`evostate-samp`) | Hapus 14 job, pertahankan Petani (`JOB_FARMER = 10`), SQL `026`. |
| 2026-12-21 | Antigravity | `feat/ux-pause-loading-discord-auth` | `3323f12` | LIVE (`evostate-samp`) | Pembersihan sisa 14 job, SQL `027` (`world_labels`/`world_doors`/`pasar`), & `ANTIGRAVITY.md`. Backup: `cleanup-jobs-20261221-143118`. Next: P1 Launcher `0.1.3` / P2 uji `/resume` & `#verify`. |
| 2026-12-22 | Antigravity | `main` | *(sync docs)* | Git only (no deploy) | Rekonsiliasi `omp-cef-custom` `main == origin/main == 51782a7` (linear FF, selaras `client.dll` `E49C34F3…`); `upstream/main` (`v1.4.2`, `baecbee`) dipisahkan ke branch lokal `upstream-v1.4.2` untuk *cherry-pick* selektif (`f1c7b03`, `554ef77`, `5a98a01`, `db668d4`, `3e6e09b`, `5f59e25`; hindari merge langsung `7830fdf` & `192062b`). Mulai sekarang pengembangan baru bercabang dari `main` di kedua repo. |
| 2026-12-22 | Antigravity | `main` | *(rules + reorg)* | Git + Local Copy | Tambah aturan wajib update `.md` setiap selesai tugas apa pun (append-only) di `ANTIGRAVITY.md`, `CODEX.md`, & `PROJECT_CONTEXT.md`, serta susun workspace terpusat non-destruktif di `D:\New-Project\PROJECT-SAMP-EVOSTATE\` (isolasi rahasia ke `99-PRIVATE-DO-NOT-SHARE\`). Next: P2 uji `#verify` & `/resume`, P3 `#download` `0.1.3`. |
| 2026-12-22 06:59 WIB | Antigravity | `main` | `30fe2ab` | Git + Local Copy Verified | Verifikasi penuh `D:\New-Project\PROJECT-SAMP-EVOSTATE\`: `01-REPOS\SERVER_SAMP_CEF` & `omp-cef-custom` (`51782a7`, `upstream-v1.4.2` `baecbee`) `git status` 0 baris, `SECRET_LEAKS_IN_00_TO_05=0`, ACL `99-PRIVATE-DO-NOT-SHARE\signing` terkunci `PONGO\Pongo:(OI)(CI)(F)` (4 file hash cocok), `SHA256SUMS.txt` cocok 4/4, sumber lama utuh, sisa disk `D:` `189,02 GB`. Next: P2 uji `#verify` & `/resume`, P3 `#download` `0.1.3`. |
| 2026-12-22 07:20 WIB | Antigravity | `main` | `960a7d7` + auto-sync | Git + Hub Auto-Sync | Buat `tools/sync-evostate-hub.ps1` (`commit`/`push`/`deploy`/`release`/`manual` + `-DryRun` + audit anti-kebocoran + `SYNC_LOG.md`), pasang hook `.git/hooks/post-commit` lokal di `D:\SERVER_SAMP_CEF` & `D:\omp-cef-custom`, dan tambahkan aturan sinkronisasi otomatis ke `ANTIGRAVITY.md`, `CODEX.md`, `PROJECT_CONTEXT.md`, & `ATURAN_MULTI_AGEN.md`. Next: P2 uji `#verify` & `/resume`, P3 `#download` `0.1.3`. |
| 2026-12-22 07:21 WIB | Antigravity | `main` | `857e540` | Git + Hub Auto-Sync Verified | Uji live hook `post-commit` (`960a7d7->857e540`) & `-Event push -Repo all` lulus 100% (`LEAK=0`, `SYNC_LOG.md` tabel GFM rapi, ACL `signing` utuh `PONGO\Pongo:(OI)(CI)(F)`). Next: P2 uji `#verify` & `/resume`, P3 `#download` `0.1.3`. |
| 2026-12-22 15:32 WIB | Antigravity | `feat/oxtarget-admin-manager` | *(local commit)* | Lokal saja (menunggu review, belum push/deploy) | Implementasi **in-game `ox_target` Manager & Inspector** khusus Admin Lv.5 / Owner (`users.role >= 5`), 0 perubahan C++/`client.dll`/Launcher/`rp_ui/`. File baru: `server/sql/028_oxtarget_manager.sql` (`ox_target_rules` + `ox_target_audit`, `CREATE TABLE IF NOT EXISTS`, non-destruktif), `server/src/lifestyle/oxtarget_manager.inc` (RAM cache, whitelist `action_key` + 17 ikon offline `oxtarget.js`, `/oxdebug` per-player `CreatePlayer3DTextLabel` maks 18 label, `/oxnear`, `/oxinspect`, `/oxlist`, `/oxactions`, `/oxtp`, `/oxtarget` dialog, `/oxaddmodel`, `/oxaddpoint`, `/oxaddnpc`, `/oxsetlabel`, `/oxsetradius`, `/oxsetoffset`, `/oxsetaction`, `/oxseticon`, `/oxmove`, `/oxtoggle`, `/oxreset`, `/oxdel`, `/oxreload`, `/oxexport`), `docs/OXTARGET_ADMIN_GUIDE.md`. Edit minimal: `server/src/lifestyle/oxtarget_system.inc` & `server/gamemodes/main.pwn`. Verifikasi: Pawn `-O1` **0 error, 0 warning** (`main.amx` `12,318,643` B, SHA-256 `FD1F451D…99E`, max stack 28,964 B), UI test `130/130` lulus, audit statis (`0 %s` di `mysql_format`, `0 mysql_query`, `0 gettime()`, `0 SendClientMessage`, `0` query destruktif SQL). Catatan: uji live SQL di DB sementara dilewati karena XAMPP MariaDB `root` memerlukan password (tidak dibaca/dicetak). `tools/sync-evostate-hub.ps1` (diff BOM pra-ada) & `tools/ai-tester/` tidak disentuh/di-stage. Next: review pengguna → uji in-game lokal/SQL `028` → baru `git push` & deploy Azure. |
