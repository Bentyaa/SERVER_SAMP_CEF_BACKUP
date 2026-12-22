# CODEX.md — Handoff EVOSTATE ROLEPLAY

## Pergantian Codex ↔ Antigravity

- [PROJECT_CONTEXT.md](PROJECT_CONTEXT.md) menyimpan konteks bersama.
- [CODEX.md](CODEX.md) menyimpan fokus dan log sesi Codex.
- [ANTIGRAVITY.md](ANTIGRAVITY.md) menyimpan fokus dan log sesi Antigravity.
- Hanya satu agen aktif per waktu. Awali sesi dengan cek status, branch, dan log kedua repo.
- Akhiri sesi dengan pembaruan log handoff, lalu sinkronkan konteks bersama sesuai ruang lingkup.
- Gunakan Bahasa Indonesia dan akhiri laporan dengan kesimpulan singkat.

## Aturan permanen

- Lindungi server/config.json, server/scriptfiles/db.ini, server/components/Cef.dll localhost,
  server/svlog.txt, .env, wrapper EVO_LOCAL_TEST, serta D:\EVOSTATE-local-backups\ dari commit.
- Pisahkan AETHER pada feat/aether-ai-tester dan kecualikan tools/ai-tester/.
- Simpan kredensial dan kunci privat di luar Git dan log.
- Build produksi lewat server/scripts/build.ps1 memakai Pawn -O1 dengan 0 error dan 0 warning,
  tanpa EVO_LOCAL_TEST, dan LOADING_LOCAL_BYPASS=0. UI offline tanpa <img src="">.
- Azure Standard_B2ats_v2 memerlukan cek pemain online dan backup quiesced dengan SHA256SUMS.
  Uji restore dan migrasi di clone DB, lalu rollback otomatis jika terjadi kegagalan fatal.
- Pakai aplikasi Discord SERVER BOT (1375043002610745405) dengan izin minimum Manage Roles.
  Dilarang membuat aplikasi baru atau mereset token bot.
- Hindari Launcher Dev 15 Desember lama dan restore-original.ps1 lama untuk bermain live.
- **Aturan Wajib Update `CODEX.md` (Setiap Selesai Tugas):** Setiap kali Codex selesai mengerjakan tugas **apa pun** (perubahan C++/Launcher/Worker, skrip rilis, audit read-only, perbaikan bug, dokumentasi, build, maupun Git — sekecil apa pun), Codex **WAJIB** langsung memperbarui `CODEX.md` secara **append-only** (tambahkan entri bertanggal WIB berisi ringkasan tugas, file/commit/hash, status verifikasi/publish, dan *next step* — tanpa menghapus riwayat lama) **sebelum** mengakhiri sesi/laporan. *(Catatan: pada sesi berikutnya, tambahkan pula entri rekonsiliasi `omp-cef-custom` `main == 51782a7` bila belum tercatat).*
- **Aturan Sinkronisasi Otomatis Hub (`D:\New-Project\PROJECT-SAMP-EVOSTATE\`):** Folder kerja utama tetap `D:\SERVER_SAMP_CEF` (dan `D:\omp-cef-custom` untuk C++). Hook `post-commit` menyinkronkan setiap commit lokal secara otomatis ke `01-REPOS\`. Setiap kali selesai **`git push`**, jalankan `pwsh -File D:\SERVER_SAMP_CEF\tools\sync-evostate-hub.ps1 -Event push -Repo <server|cef|all>` (atau `powershell -NoProfile -ExecutionPolicy Bypass -File ...` bila `pwsh` tidak tersedia). Setiap kali selesai **deploy Azure**, jalankan skrip dengan `-Event deploy -BackupTag "<tag>"` (sertakan `-ProductionMainAmx` + `-ExpectedSha256` bila `main.amx` berubah). Setiap kali selesai **rilis publik Launcher**, jalankan `-Event release` setelah Worker 100% aktif.

## Inventaris

- Repo server D:\SERVER_SAMP_CEF, baseline fitur afcff4f sebelum dokumen ini.
- Repo overlay D:\omp-cef-custom, baseline fitur 51782a7.
- SHA-256 client.dll E49C34F3198DF37422F79248FDC091B039B1BAF727F225D5E6EAAD22215592E1.
- Log klien memakai UTC di Documents\GTA San Andreas User Files\cef\client.log.
- Launcher 0.1.3 live sejak 21 Des 2026. Tauri 2.12.7 dan plugin Ed25519 2.14.1.
  Perbaikan TLS, resource Windows, dan restart otomatis lab sekitar 4 detik lulus.
- Worker launcher-update versi 1124da28-6af8-4a25-b4ad-df18155e781b, 21/21 endpoint lolos.
  Manifest terpadu memuat 15 file runtime, termasuk sampvoice.asi 1.8.0.
- Setup Player SHA-256 A986F5DB485B93526AD63F4CBD84505D5E3CAD190A0974FB834E6A62D88BAF5B.
- Developer SHA-256 7EEACD48764AA78E0A03A2317B0B78B4174D00252A8B7EDA1D82590B79344951, terpisah dari update Player.
- Kunci rilis ada di D:\EVOSTATE-local-backups\signing\. Rilis 0.1.4+ dengan pwsh -File launcher/scripts/publish-release.ps1.
- Azure 70.153.25.19, game play.novastate.my.id:7022, [OAuth](https://auth.novastate.my.id).
- Discord Guild 1564110460700069888, #verify 1583328542878343248, Verified 1583338431466184745, Owner 1564133160013267024.
- SHA-256 main.amx E7C2623C3115762CE5692EAD455274FBB7081F5A0368C5D4E55FB961E6D7306A. rp_ui.pak 12,23 MB / 303 file.
- Backup di /opt/evostate/backup/ mencakup stage2-20261218T034854Z/, owner-rank-20261221-200355/,
  remove-jobs-20261221-135410/, cleanup-jobs-20261221-143118/, serta cut-20261218T042311Z/.

## Riwayat ringkas dan backlog

- 0.1.2 live, OAuth2 dan #verify (c371cd5, 6d74d2b, 380854b, CEF 51782a7).
- Auto-rank Owner Lv.5 (0f2943b), penghapusan 14 job dengan Petani tetap aktif (cf4cfa4).
- Cleanup job dan ANTIGRAVITY.md (3323f12, 6937ca4). Updater 0.1.3 (967d5d5, e486f22, afcff4f).
- P2 uji reaksi #verify akun non-verified dan MAIN kedua (/resume).
- P3 posting #download 0.1.3 dan sesuaikan panduan Discord untuk 5 job aktif serta OAuth2.
- P4 seragamkan branding EVOSTATE ROLEPLAY. P5 audit sisa mapping.pwn.
- P7 opsional Rich Presence dan optimasi callback lambat.
- Cadangkan direktori signing secara offline dan tutup proses lab lama 4040/9796 jika masih aktif.

## Log handoff

| Tanggal | Agen | Branch | Commit (SERVER / CEF) | Status | Next Step |
| --- | --- | --- | --- | --- | --- |
| 22 Des 2026 | Codex | feat/ux-pause-loading-discord-auth → main | afcff4f + commit dokumen ini / 51782a7 | Tambah CODEX.md dan integrasi main server. Main CEF divergen 17/3 terhadap origin. | Tentukan rekonsiliasi main CEF sebelum integrasi. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 399034f / 51782a7 | Audit statis read-only. 0 Critical, 3 High, 6 Medium, 3 Low, 4 Info. | Perbaiki validasi target/aksi, konfirmasi DB, dan ekspor sebelum uji lokal. Tangani BOM skrip hub terpisah di main. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | Commit yang memuat entri ini, induk 399034f | H1–H3, M1–M6, L1–L2 ditangani. Pawn -O1 0 error/0 warning, 13.507.404 byte, stack estimasi 28.964 byte, SHA-256 879D7A3AB4B9D4A1DE2A3EBB880C1D50C52960042C4CFF39F8D405D650F69F45. | Tinjau commit lokal dan uji callback/ekspor MariaDB serta alur in-game. L3 tetap terpisah di main. |
