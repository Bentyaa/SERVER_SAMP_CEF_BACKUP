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
- Azure 70.153.25.19, game play.evostate.my.id:7022, [OAuth](https://auth.evostate.my.id).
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
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | Basis 9c4bbc1, perubahan lokal | Migrasi 20 tipe blip CEF + 2 ikon panel, 8 mode perampokan untuk 11 brankas dan 4 target Car Steal. Pawn -O1 0 error/0 warning, AMX SHA-256 2B0FE1A74CD7090E943A0900303239C8DE026BA0EEE0FE95791B8D06BFF36692. CEF 333 file, tes 130/130, smoke mock lulus. | Uji in-game dengan checklist docs/robbery-blips-audit.md. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 9c4bbc1 + perubahan lokal yang sudah ada | Rekaman loading 99% cocok dengan MySQL 10061 saat startup. MariaDB XAMPP dan open.mp loopback dijalankan kembali. Database uji tersambung, tetapi query tabel sampuser ditolak 1142. | Pulihkan grant lama khusus samp_cef_rp_stage2 melalui prompt root lokal, restart open.mp dan verifikasi masuk. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 9c4bbc1 + perubahan lokal yang sudah ada | Izin DML/temporary/lock lama untuk samp_cef_rp_stage2 pulih lewat prompt root lokal, open.mp restart saat kosong. CEF dan DB terhubung, 11 brankas dimuat. | Validasi gerbang login. Migrasi 028 tabel ox_target_rules masih di luar pemulihan login. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 9c4bbc1 + perubahan lokal yang sudah ada | Verifikasi GTA di 127.0.0.1:7777 mencapai 100% dan MASUK SEKARANG membuka tahap Discord. | Masuk lewat Launcher Developer untuk tiket Discord dan lanjut uji karakter/perampokan. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 9c4bbc1 + perubahan lokal yang sudah ada | Audit video 22.58 dan log mengonfirmasi loading 100%, lalu auth:failed pada klaim tiket. Developer 0.1.3 mengandung origin OAuth produksi; samp_cef_rp_stage2 memiliki 0 tiket dan belum memiliki auth_sessions. Creator sudah terbuka otomatis setelah char:list kosong pada sesi yang sah. UI login 4/4 dan mock OAuth 4/4; 1 integrasi MariaDB opsional skip. | Gunakan pasangan launcher/server produksi untuk akun live. Uji lokal dengan role asli membutuhkan origin OAuth staging yang menggunakan schema lokal. Tidak ada mutasi DB atau produksi. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | 9c4bbc1 + perubahan lokal | OAuth staging lokal dipersiapkan. Tabel auth_sessions lokal dibuat, tunnel evostate-local-oauth healthy, bot melihat kedua role, launcher lokal dibuat SHA-256 16CE8147AE4BF77123A5A8D7C6BC64CB8637419189182FDD7AF5B1B840EDCB97, Cargo 48 lulus per build. | Prompt tools/start-local-oauth.ps1 menunggu aplikasi Discord staging. Verifikasi health dan login in-game setelah callback disimpan. |
| 22 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | Perubahan lokal | Aplikasi Discord EVOSTATE Local 1584974815079563467 dibuat setelah persetujuan dan verifikasi pengguna, callback staging tersimpan. Launcher Local dibuka, Application ID sudah disiapkan untuk prompt backend lokal. | Tunggu client secret staging di prompt aman, cek health publik, lalu otorisasi Discord dan verifikasi karakter in-game. |
| 23 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | Perubahan lokal | OAuth staging loopback/HTTPS health ready, Launcher Local memperoleh sesi dan Pawn mengonsumsi tiket. DB uji mengonfirmasi Discord verified=1, Owner=5, 0 karakter aktif. GTA menampilkan Buat Karakter Baru. | Menunggu nama karakter uji atau pengisian langsung oleh pengguna. |
| 23 Des 2026 WIB | Codex | feat/oxtarget-admin-manager | Perubahan lokal | Atas pilihan pengguna, Bent_Tester dibuat dengan opsi bawaan dan masuk ke Pershing Square di 127.0.0.1:7777. HUD/minimap tampil dan DB mencatat is_online=1, Discord verified=1, Owner=5. | Sesi GTA dibiarkan terbuka untuk uji in-game oleh pengguna. |

**Status Terakhir dan changelog · 2026-12-23 WIB.** Revisi delapan minigame brankas/Car Steal sesuai d1sa2q.mp4 dan minigames-rampok. ui/src/pages/robbery/ (panel, canvas, aset, kamus), server/src/factions/robbery_minigame.inc (papan dan validasi server), docs/robbery-blips-audit.md dan docs/robbery-preview.jpg. Alphabet 15 sesuai video, Inter jika Gilroy tidak tersedia. Pawn -O1 bersih, main.amx SHA-256 2D23C2F7E424B7FFEAF737ABA513AC73061F4DFBAABC1A9D437B92246DDD7860. UI build lokal 346 file, tes 130/130, Chromium mock 8 input, pawnruns 800 kasus terisolasi dengan posisi lingkaran aproksimasi. Tanpa rebuild C++ atau deploy publik. Next Steps — uji GTA lokal dari brankas dan kontrak kendaraan setelah layanan lokal aktif.

**2026-12-23 WIB · Login lokal.** open.mp 7777 aktif tetapi sampuser@localhost gagal SELECT auth_sessions dan admin_reports (1142). Tunnel evostate-local-oauth via cf aktif lagi, HTTP 530 berubah menjadi JSON ready=false. OAuth Node 3791 tetap berjalan. Prompt root MariaDB ditolak 1045, izin belum berubah. EVOSTATE-Local.cmd dan tools/open-local-launcher.ps1 memeriksa layanan dan membuka launcher bila siap. tools/start-local-oauth.ps1 memeriksa akses tabel sebelum meminta secret. docs/EVOSTATE_STAGE2.md diperbarui. -CheckOnly dan penolakan preflight 1142 teruji, tanpa rebuild. Next Steps — pulihkan izin staging dengan admin sah, segarkan pool OAuth dan restart open.mp saat kosong, cek ready dan login.

**2026-12-23 WIB · MariaDB lokal.** CHECK TABLE mysql.db mengonfirmasi Aria corrupt 176. Salinan awal %LOCALAPPDATA%\EVOSTATE\db-backup-1798010939842. REPAIR QUICK melaporkan 6 menjadi 0, tetap corrupt. Dengan persetujuan pengguna, tabel lama diarsipkan mysql.evo_db_corrupt_20261223, diganti dari mysql_system_tables.sql XAMPP, CHECK OK. Hanya grant sampuser@localhost untuk samp_cef_rp_stage2 dipulihkan (SELECT, INSERT, UPDATE, DELETE, CREATE TEMPORARY TABLES, LOCK TABLES). Hak schema lain belum pulih. Tidak mengubah password atau data karakter. Pool OAuth disegarkan, open.mp direstart kosong. Kedua health ready, 11 brankas dimuat, Bent terhubung lewat launcher lokal. Next Steps — audit izin schema lain dari cadangan tepercaya, rotasi sandi sampuser yang tampil di gambar dan sinkronkan konsumen. Tanpa rebuild.
2026-12-23 WIB · Verifikasi akhir login lokal. Tiket terpakai, Don_Prabu online, discord_verified=1 dan role=5. Bent_Tester tetap di akun Discord berbeda. Tanpa rebuild. Next Steps — uji /rampok di 11 brankas.

**Status Terakhir · Azure 2026-12-23 15:20 WIB.** Push feat/oxtarget-admin-manager, rilis de29735 termasuk 399034f dan 9c4bbc1. Deploy server/gamemodes/main.amx SHA-256 2D23C2F7E424B7FFEAF737ABA513AC73061F4DFBAABC1A9D437B92246DDD7860 dan CEF rp_ui (345 file runtime, 22 PNG blip, delapan mode robbery, LICENSE di direktori sumber) ke /opt/evostate/samp. Migrasi server/sql/028_oxtarget_manager.sql menambahkan ox_target_rules dan ox_target_audit pada nova. Cadangan /opt/evostate/backup/robbery-de29735-20261223/previous.tgz. Pawn -O1 bersih, UI 130/130. Restart saat 0 pemain, 11 brankas termuat, OXMGR 0 aturan, UDP publik 7022 dan health OAuth lulus. Tidak ada rilis launcher publik atau rebuild C++. Next Steps — uji /rampok dan Car Steal in-game Azure. Hub push/deploy tersinkron.

**23 Des 2026 WIB · Launcher EVOSTATE.** Desain ulang dengan aset lokal di branch feat/oxtarget-admin-manager, masih di working tree. Chrome, manifest 4/4, dan build Tauri debug lulus. Tinjau visual serta uji Discord, pembaruan dan MAIN di desktop sebelum rilis.

**23 Des 2026 WIB · Rilis Launcher 0.1.4.** Launcher 0.1.4 live 100% pada Worker launcher-update versi cfed5e82-5d06-4339-9819-b201cdd4f738. Animasi logo berulang otomatis. Kartu GTA Dasar berpindah ke Pengaturan setelah folder valid tersimpan. Verifikasi publik 21/21 SHA-256 cocok. SHA-256 installer Player B83112456AC39D8FD0F74BCF86392D5FC6BE112C8C19B943643303898A21C774, Developer internal 34839FC74588B6415BE65071AF9D0B0BB8FB85C6BB4ECA87060F8327F4F862DE. Uji antarmuka lokal mencakup autoplay, penyimpanan gagal, folder valid, dan folder tak tersedia. Installer bertanda tangan, 48 tes Cargo reguler per varian, 1 tes integrasi rilis, 8 tes Node. Uji pembaruan Windows produksi pada sesi pemain masih terbuka.

**2026-12-24 WIB · Pause dan loading lokal.** ui/src/pages/{pause,loading}, Geist lokal, assets-keep.json, scripts/build.mjs, tests/{build,tuff_ui_pack}.test.mjs, server/src/{cef/cef_bridge,hud/pause_system}.inc. Port pack dengan tema EVOSTATE, metadata pemain/jam, audio dan video VP9 melalui modul lokal. Audit dan checklist docs/pausemenu-loading-audit.md. Pawn -O1 bersih, SHA-256 main.amx 174D3722B22596C729A622422E3AD2992C6DAD9FCD5DA6031A5837BB5C6FDDA6. UI 357 file, 133/133, Chromium mock dan pack open.mp terisolasi 356 entri lulus. Tanpa perubahan C++ atau deploy. Next Steps — pulihkan layanan MariaDB lokal (10061), uji login, media, peta, Esc dan disconnect di GTA.

2026-12-24 02:40 WIB · Server lokal direstart saat kosong agar memuat AMX 174D3722…FDDA6 untuk pause/loading. UDP 127.0.0.1:7777 merespons, CEF 7779 dan manifest 356 file (22 blip) aktif, DB dan OAuth lokal/HTTPS siap. Launcher lokal terbuka. Tabel ox_target_rules staging belum ada (1146). Next Steps — uji MAIN, video dan Esc di GTA. Tidak ada rebuild atau deploy Azure.

**Status Terakhir dan Changelog · 2026-12-25 WIB · HUD lokal.** ui/src/pages/hud (HTML, CSS, JS, emblem), ui/assets-keep.json, server/src/hud/hud_system.inc, ui/tests/hud_smoke.py, docs/hud-audit.md dan dua preview. Adaptasi Tuff EVOSTATE, waktu server, online, senjata, radar dan fokus. Pawn -O1 bersih, main.amx SHA-256 8C9F6DF639E110E2468E015EC5E43AC1E14D5F328030B026B64A2FB20A22177A. UI 358 file, 133/133 tes dan mock Chrome 3 resolusi lulus. Tanpa rebuild native, restart atau deploy. Next Steps — muat ulang lokal saat kosong dan verifikasi GTA sesuai audit.

**Status Terakhir dan Changelog · 2026-12-25 WIB · Persiapan tes HUD.** open.mp lokal PID 27792 merespons 127.0.0.1:7777 (0/50) dan CEF aktif di UDP 7779. AMX 8C9F6DF639E110E2468E015EC5E43AC1E14D5F328030B026B64A2FB20A22177A, rp_ui dipaketkan ulang menjadi 357 entri termasuk emblem HUD. MariaDB staging terhubung, pesan tabel ox_target_rules 1146 masih muncul. Launcher lokal dibuka dan tunnel staging tersambung. Next Steps — masukkan Client Secret Discord staging di prompt lalu verifikasi health dan spawn GTA.

2026-12-25 WIB · Revisi HUD mengikuti rekaman 00:12–01:05. ui/src/pages/hud/{index.html,hud.js,css/style.css}, ui/tests/hud_smoke.py, docs/hud-{preview,settings,picker}.png. Tujuh pratinjau, dialog info dan ambang, kode pos di radar. Build bersih, tes 133/133, Chrome tiga resolusi. Server lokal kosong dimuat ulang PID 13172, paket 22 PNG blip, OAuth lokal dan HTTPS siap. Next Steps — cek /hudsettings dan Esc dalam GTA. Perbedaan visual tersisa pada peta, speedometer, warna dan varian bar.

2026-12-25 01:14 WIB · HUD Tuff. ui/src/pages/hud/{tuff,index.html,hud.js,css/style.css}, ui/assets-keep.json, ui/tests/hud_smoke.py dan docs/hud-*.png. Bundle lokal pack dalam iframe, adapter Pawn, Style 11 dan status 6. Build 363 file, 133 tes lulus, Chrome Tuff 1024×768 dan 1920×1080, fallback 1600×900. Restart kosong PID 20304, 362 entri termasuk 5 file Tuff, OAuth siap. Next Steps — uji iframe, editor dan kendaraan pada klien GTA.

**Status Terakhir dan Changelog · 2026-12-25 01:30 WIB · Azure.** Rilis a189d7c feat/oxtarget-admin-manager, HUD Tuff, pause, loading dan telemetry Pawn. Build produksi terpisah dengan SERVER_ADDRESS_DISPLAY play.evostate.my.id:7022, -O1 bersih, main.amx SHA-256 C06A64DA8549DADA9681D12D484FE08EEEFCE8D46B4B9CDE66599915C7331574. Build 363 file, 133 tes lulus dan smoke Chrome 3 resolusi. Cadangan /opt/evostate/backup/hud-a189d7c/previous.tgz berisi AMX dan UI lama. Restart 0/50, evostate-samp aktif, DB nova, 11 brankas, CEF 8022 dengan 362 entri (5 Tuff, 22 blip), query UDP publik dan OAuth ready. Hub deploy tersinkron. Next Steps — cek login, loading, /hudsettings, kendaraan dan Esc di GTA produksi.

**Status Terakhir dan Changelog · 2026-12-25 WIB · Empat UI lokal.** server/src/{inventory/inventory_system,lifestyle/lifestyle_radial,factions/faction_cef,admin/admin_panel}.inc dan ui/src/pages/{hud/ffd,hud,radial,faction,adminpanel}, ui/assets-keep.json. Lima kartu FFD dan /showbadge, emote kategori/favorit 32 animasi native dengan ilustrasi, MDT via /faksi saat duty (SAPD warga/kendaraan/catatan, EMS warga/cedera), /tx modal pemain dan 21 handler melalui gate. Adaptasi visual parsial. Build CEF 370 file, 0 referensi hilang, Pawn -O1 0 error/warning SHA-256 2D73F1B8D1E47792299CE80344E7CA64B80E776ED974C7BC20EC29E7BF350B2D. npm test 133/133, mock Chrome empat panel dan HUD 3 resolusi, empat SELECT staging lulus. Next Steps — uji GTA dua akun, jarak kartu, duty, hak admin, Esc setelah restart lokal.

2026-12-27 13:29 WIB · Persiapan empat UI lokal. XAMPP dan tunnel aktif. AMX 2D73F1B8…50B2D, rp_ui 369 entri (7 FFD, 22 blip). MariaDB staging menolak SELECT/UPDATE 1142. open.mp dihentikan saat 0/50. Next Steps — cek mysql.db melalui prompt root, pulihkan izin staging jika sehat lalu verifikasi OAuth dan game.

2026-12-27 13:32 WIB · Uji empat UI lokal. main.amx 2D73F1B8…50B2D, rp_ui 369 entri. mysql.db XAMPP masih corrupt. GRANT per tabel via mysql.tables_priv untuk sampuser@localhost (76 tabel samp_cef_rp_stage2, SELECT/INSERT/UPDATE/DELETE). Empat SELECT MDT lulus. UDP 7777, CEF 7779, OAuth lokal dan HTTPS siap, launcher aktif. Next Steps — uji MAIN dan panel di GTA, tangani mysql.db terpisah dan cek ox_target_rules (1142).

2026-12-27 13:49 WIB · F3 satu klik. ui/src/pages/radial/radial.js mengikuti 32 indeks Pawn (favorit lama tetap berbasis indeks), ui/tests/lifestyle.test.mjs mengunci katalog. server/src/lifestyle/lifestyle_{config,system,radial}.inc preload per sesi dan lepas handsup saat ganti pose. Build UI bersih, Pawn -O1 bersih AMX 3E90E09AC61C46085C8D2EA9EA9DF76256AF47EF45B0712756B4CDC12DEF2750, 134 tes dan 32 klik mock Chrome lulus. Restart lokal kosong, OAuth siap. Next Steps — cek pose pertama dan /stopanim di GTA, mysql.db dan ox_target_rules masih tertunda.

2026-12-28 00:12 WIB · Azure menjalankan ac965ce di play.evostate.my.id:7022. Empat panel CEF dan F3 satu klik. Pawn -O1 bersih, 134 tes lulus, 369 entri CEF. SHA-256 main.amx 36317BD257ED638C344606A756D7EF4B8AC5DA1D2C68C581CA5B546B7F5E7FC7. Backup /opt/evostate/backup/ui-ac965ce/previous.tgz dan SHA256SUMS. Restart saat 0/50, DB nova dan 11 brankas termuat, UDP publik dan OAuth siap. Pemeriksaan path pak sempat memicu rollback otomatis, lalu rilis ulang dan verifikasi berhasil. GitHub origin Repository not found, push dan sync hub deploy tertahan. Next Steps — pulihkan akses origin, push dan sinkronkan hub, lalu uji F3 dan panel di GTA.

2026-12-28 00:29 WIB · Studio karakter lokal melalui wardrobe, registry ped, manifest 14 model, SQL 029 dan tes. Pawn -O1 bersih, creator-test.amx SHA-256 F56B0B710D48D3617C947269A91432119DDAC3B197C170C971773FE6D1B4C7E0. UI 137/137, Chrome mock, MariaDB dan probe open.mp PASS. main.amx, GTA, CEF dan DB live tidak diubah. Next Steps — staging dan QA dua klien, varian aset. Detail docs/character-system/CHARACTER_CREATOR_FINAL_REPORT.md.

2026-12-28 00:42 WIB · Studio QA lokal berjalan di 127.0.0.1:7777, CEF 7779, Artwork 39805. MariaDB 10.11 kontainer WSL lewat 127.0.0.1:39792, 37 migrasi dan fixture Studio_Tester terpasang. Wrapper server/gamemodes/studio-local.pwn build -O1 bersih SHA-256 099DAFC4D4DF15A4CDC9E3964A77A1048F95F2457517181E0726C538BE9183B9. 14/14 model terdaftar. Direktori C:\Users\Pongo\AppData\Local\KIRP-M2-71e41cfd. Next Steps — uji manual GTA dan catat hasil M2.

2026-12-28 00:46 WIB · Launcher lokal offline karena enable_query=false. Query SA-MP diaktifkan pada staging loopback dan balasan UDP info 66 byte terverifikasi. DB staging sempat berhenti ketika WSL idle. Kontainer dijalankan ulang dengan proses WSL pemantau log, lalu open.mp terhubung kembali dan mendaftarkan 14/14 model. Next Steps — buka Ulang Launcher dan uji GTA.

2026-12-28 WIB · Launcher DEV online tetapi tombol Main tetap meminta tiket OAuth. Sediakan Masuk-Studio-Lokal.cmd di direktori staging untuk menjalankan SA-MP ke 127.0.0.1:7777 dengan akun fixture yang sudah ada. Port game dan DB siap. Next step — pengguna membuka shortcut dan menguji GTA.

2026-12-28 00:50 WIB · docs/local-discord.md memuat startup XAMPP, open.mp utama dan tiket Discord via launcher lokal. Sintaks PowerShell valid. Next Steps — lepaskan port 7777 dari Studio QA sebelum uji login utama.

2026-12-28 00:55 WIB · Studio QA 099DAFC4 aktif, UDP 7777 0/4, CEF 7779, DB Studio_Tester terverifikasi, tiga file wardrobe cocok. Next Steps — Masuk-Studio-Lokal.cmd lalu /baju dan Studio.
2026-12-28 01:02 WIB · Salinan Masuk-Studio-Lokal.cmd di Desktop cocok SHA-256 dengan sumber LocalCache Codex. Next Steps — buka dari Desktop untuk QA Studio.

2026-12-28 01:43 WIB · QA parity D:\KIRP-Stage-20261228, work/tools/bake.py, Studio Pawn/CEF dan SQL QA, runtime 127.0.0.1:7787. AMX 4F5C4254…DB32C. 12/12 registrasi, 137 tes UI dan 36 operasi SQL lulus. Sembilan dokumen di docs/character-system termasuk IMPLEMENTATION_REPORT.md. Next Steps — verifikasi GTA dan dua klien terisolasi sebelum lanjut. Bukti saat ini render offline.

2026-12-28 01:56 WIB · Validasi manual siap di D:\KIRP-Stage-20261228, 127.0.0.1:7787. Staging studio.inc, Start-StudioQA.ps1 dan tes diperbarui. AMX 53218BA5…B5991, 12/12 model, 137 tes UI, mock klik dan SQL sementara lulus. Panduan MANUAL_GTA_TESTING_GUIDE.md dan tiga laporan di root staging. Next Steps — developer menguji visual GTA sendiri.

2026-12-28 19:34 WIB · Character Engine Phase 0–1. Audit NVA dan GTA ORI, native/character dan tests/*.md, PROJECT_STATUS, ROADMAP, CHANGELOG. MSVC Win32 Release, CTest 1/1, 2.001 sampel, 47 vertex rahang. OFFLINE ASSET TESTED. Next Steps — adapter RenderWare per ped dan konfirmasi CEF di staging. GTA dan multiplayer belum diuji. jaw_test.exe SHA-256 66811B3071AEB4A2D06542C3A2F2815C942560BE6B4A96354D47375C4D5B1118.

2026-12-29 04:16 WIB · Phase 2–4 staging. Adapter RenderWare/CEF di D:/omp-cef-custom/src/client/core, native/character, UI wardrobe, tools/test-appearance-ui.py dan tests/CHARACTER_ENGINE_PHASE2_4_FINAL_REPORT.md. 14 profil wajah, heritage rahang dan rona atlas. Win32 Release client.dll SHA-256 CE2BC26CCEEF9F31F7CE978A8B817950CE88F5BA3CE90D8C0F226A8421444328. Renderer tidak di-rebuild. CTest 2/2, UI 141/141, Chrome + CPU 3 resolusi. Next Steps — validasi GPU, animasi dan lifecycle di GTA terisolasi yang diizinkan. Multiplayer belum diuji.

**Status Terakhir dan Changelog 2026-12-29 WIB** · Phase 5–6 STAGING READY, 20004. native/character dan omp-cef-custom/src/client/core, wardrobe, Pawn main/face/Studio/HUD, SQL 030, tools dan tests. SHA-256 Phase 5 client.dll 6270B51E5932BA34CCD6DFD23A4AE2F660AE7909900D106CCA8E3A78E1469381 dan Phase 6 client.dll 01D61C970C435E2263626783B5E264D8CC1A3EF304E4F5A7CCC415AE76F2D405. Renderer tidak dibangun ulang. CTest 3/3, npm 144/144, Pawn 20+14, DB 39, aset 6 lulus dan 1 skip. Next Steps — ikuti tests/CHARACTER_ENGINE_PHASE5_6_FINAL_REPORT.md untuk QA GTA terisolasi lalu dua klien. Belum deploy.

2026-12-29 WIB · Checkpoint H, integrasi offline. server/scripts/test-face-network.pwn, tools/test-character-face-pawn.ps1 -NativeReplay dan native/character/appearance_test.cpp. CTest 3/3, 11 paket Pawn ke Win32, enam mesh identik dan lima tombstone. Hash main.amx tetap 4A381BE45217788AB81EF650BE2B364902142CCF3DC03163FFD2DB2B47BD45E1. Paket 404 + 409 entri terverifikasi ulang. Next Steps — QA manual sesuai panduan Phase 5 dan 6.

2026-12-29 16:51 WIB · Phase 5 localhost QA. D:/KIRP-QA/server aktif 127.0.0.1:7777, DB QA schema 029, GTA-A 788 file independen. SHA-256 client.dll 6270B51E5932BA34CCD6DFD23A4AE2F660AE7909900D106CCA8E3A78E1469381 dan Cef.dll server 6B36BBF5B62B2427DBD5AB9C44EFCEFC5D265FC4AB637439B869AA0FDC05BA89. Renderer tidak dibangun ulang. QA Pawn -O1 bersih dan voice dinonaktifkan agar loopback. tools/qa dan tests/PHASE5_LOCALHOST_* memuat tooling, panduan dan rollback. Next Steps — owner membuka launcher QA, login dan menjalankan P5-01–11.

2026-12-29 17:08 WIB · Pemeriksaan artwork Phase 5 di tools/qa/check-phase5-server.ps1 kini kompatibel Windows PowerShell 5.1 dan PowerShell 7. Keduanya lulus health check live termasuk HTTP 401 artwork sebelum sesi GTA. Next Steps — jalankan kembali launcher QA untuk uji manual.

2026-12-29 17:26 WIB · QA Phase 5 login: log mengonfirmasi koneksi dan browser CEF, fixture SQL 1 baris. Guard port snapshot 7787 diperbaiki ke network.port 7777 dengan network.bind dan IP loopback pada salinan D:/KIRP-QA/pawn-build/src/auth/auth_system.inc. Pawn -O1 dan startup lulus. QA AMX SHA-256 8296280CBC1D1226FE2A116D48DC1889B6463D6E1492C4ED062BD4B4ED668B61. Client DLL dan renderer tidak dibangun ulang. Next Steps — reconnect 127.0.0.1:7777 dan verifikasi pemilihan Studio_Tester.

2026-12-29 21:47 WIB · CHARACTER 3D ENGINE CANCELLED. Source dan staging engine dipensiunkan. Studio ped/outfit dan schema 029 dipertahankan. Backup D:/KIRP-Rollback-20261229-175425. Status terperinci di tests/CHARACTER_ENGINE_ROLLBACK_FINAL_REPORT.md.

Validasi rollback selesai. Client Win32 SHA-256 1E1A87DA78339884C53BA7A4B28195D755585ED99E84C459C8DBCAB0F07F78AE, Pawn -O1 bersih, npm 137/137, Chrome 3/3, startup loopback QA tanpa voice. Renderer tidak dibangun. GTA belum diuji.
