# EVOSTATE Tahap 2

## Batas rilis

Satu versi permainan memerlukan SQL 025, backend OAuth, launcher Tauri, client.dll Win32, main.amx dan rp_ui yang cocok. Launcher lama tidak dapat memasok tiket. Client lama tidak menangani IPC atau pengaturan perangkat. Jangan campur AMX lama dengan DB yang sudah mengarsipkan karakter karena query lama tidak menyaring arsip.

## Uji lokal dan migrasi

1. Gunakan salinan DB dan hentikan penulis data pada waktu migrasi. Backup tabel, trigger, routine dan event dengan akun backup yang berwenang. Verifikasi restore sebelum melanjutkan. Jangan simpan dump di Git.
2. Periksa versi skema. Dari 022 jalankan 023_cash_lockers.sql dan 024_container_moves.sql sebagai pemilik migrasi sesuai petunjuk masing-masing. Jika sudah 024, langsung gunakan server/sql/025_evostate.sql. Aplikasi game memerlukan SELECT dan UPDATE pada evo_tickets, layanan OAuth memerlukan SELECT dan INSERT users serta INSERT dan DELETE evo_tickets. Batasi izin lain menurut fungsi masing-masing.
3. Periksa akun multi-karakter dan akun yang belum tertaut sebelum membuka pendaftaran. SQL memilih ID terkecil dari karakter aktif per pemilik. Semua karakter lain tetap ada beserta ID dan asetnya. Indeks unik pada kolom virtual evo_active_owner menolak dua karakter aktif, termasuk jika ada permintaan bersamaan. Kebijakan ini juga berlaku bagi admin.
4. Untuk verifikasi lokal otomatis gunakan salinan 025 bernama evo025_final pada MariaDB 10.4 lokal dengan --skip-networking --enable-named-pipe --socket=EvoTest025. Tes mengharapkan setidaknya satu pemilik dengan karakter arsip. Jalankan dari bot dengan EVO_TEST_CLONE=1 dan npm test. Semua perubahan fixture di-rollback. Tanpa opsi ini tes clone dilewati.
5. Uji lokal tanpa OAuth hanya pada salinan offline. Gunakan akun fixture bernama Evo_Local_Test, role 0, discord_id NULL, password_hash berupa penanda tidak valid. Definisikan EVO_LOCAL_TEST hanya pada source wrapper tes yang menyertakan main.pwn dan compile lewat server/scripts/build.ps1 dengan -Source dan -Output yang berbeda dari main.amx. Bypass diperiksa terhadap IP koneksi 127.0.0.1 dan port server 7777. Masuk langsung lewat SA-MP dengan client.dll baru. LOADING_LOCAL_BYPASS adalah opsi waktu terpisah, default 0. Jangan distribusikan AMX tes.

### Rekonsiliasi akun

Jangan menautkan identitas berdasarkan nickname. Staf perlu memeriksa bukti kepemilikan akun lama dan kontrol Discord sebelum mengaktifkan tautan. Cocokkan ID dari sumber tepercaya. Gunakan transaksi dan parameter terikat, simpan bukti persetujuan di audit internal. Jangan ubah role atau aset. Periksa jumlah baris dan rollback jika tidak tepat satu, sudah ada tautan berbeda atau ada konflik indeks.

```sql
SELECT id, role, discord_verified, discord_id IS NULL AS needs_link FROM users;
SELECT user_id, COUNT(*) total, COUNT(evo_active_owner) active_count
FROM characters GROUP BY user_id HAVING COUNT(*) > 1 OR COUNT(evo_active_owner) <> 1;

-- Jalankan hanya setelah verifikasi staf dan pemeriksaan konflik.
START TRANSACTION;
SELECT id FROM users WHERE id=? OR discord_id=? FOR UPDATE;
UPDATE users SET discord_id=?, discord_verified=1, verify_code=NULL
WHERE id=? AND (discord_id IS NULL OR discord_id=?);
-- Periksa hasil sebelum COMMIT. ROLLBACK bila tidak cocok.
```

Untuk mengganti pilihan aktif, kunci semua karakter pemilik lewat SELECT FOR UPDATE. Arsipkan baris aktif, lalu pulihkan satu ID milik user yang sama dengan archived_at=NULL. Pastikan hanya satu aktif sebelum commit. Jika Discord sudah membuat akun baru, hentikan proses otomatis dan rekonsiliasi manual tanpa menghapus akun. Login Discord yang belum dikenali membuat akun kosong. Login dengan tautan lama yang belum terverifikasi ditolak.

## OAuth dan launcher

- Daftarkan callback HTTPS pada aplikasi Discord di path /callback. Set EVO_AUTH_ORIGIN ke origin tanpa slash akhir pada backend dan saat **build launcher**. Jika origin tidak tersedia, launcher menolak login. Gunakan DISCORD_CLIENT_ID dan DISCORD_CLIENT_SECRET hanya di backend bersama konfigurasi DB_* bot. Jangan taruh secret di launcher, Worker statis, frontend, log atau Git.
- Jalankan npm run oauth di bot secara terpisah dari npm start. Proxy HTTPS meneruskan /begin, /callback, /session, /resume, /logout, /health, /ticket ke 127.0.0.1:3791. Batasi jumlah permintaan dan ukuran body. Jangan log query callback, body, atau header otorisasi. Jalankan satu instance karena state sementara disimpan dalam memori.
- Browser sistem menjalankan Authorization Code scope identify. State OAuth 180 detik, grant loopback 60 detik terikat SHA-256 verifier acak launcher. Sesi berlaku 30 hari dan diperpanjang oleh /resume saat Main. Launcher menyimpan sesi terenkripsi DPAPI. DB hanya menyimpan digest. /logout mencabut sesi. OAuth memerlukan SELECT, UPDATE, INSERT dan DELETE pada auth_sessions serta SELECT bans. Setelah gerbang loading, Pawn membuat challenge. Named pipe lokal memeriksa path proses GTA dan menolak klien remote. Launcher menukar sesi dan challenge dengan tiket 256 bit berumur 45 detik. DB menerima hash tiket. Pawn melakukan UPDATE bersyarat satu kali, memeriksa ban akun/IP dan sesi ganda. Biarkan launcher terbuka sampai masuk karakter.
- Command UCP tidak tersedia melalui registry atau handler baru. Hentikan proses UCP lama dan tinjau command Discord yang sudah terdaftar secara terpisah. Tidak ada registrasi command eksternal saat build atau test.

## Verifikasi Discord

Atur DISCORD_GUILD_ID, VERIFY_CHANNEL_ID, VERIFY_ROLE_ID dan VERIFY_EMOJI (default ✅). Bot perlu Guild Members Intent, Guild Message Reactions, Manage Roles dan akses baca, riwayat, kirim, embed serta reaksi pada #verify. Role tujuan harus tanpa izin tambahan dan di bawah bot. Gunakan /verify sebagai administrator untuk menyinkronkan panel. Bot mencari ID panel tersimpan atau footer lama sebelum membuat pesan baru.

EVO_AUTH_MAINTENANCE=1 menutup semua rute kecuali /health. Lepas hanya setelah migrasi 025, tautan pemilik dan panel siap. Pastikan ready=true, uji ulang login, /resume, tiket dan pencabutan. Periksa keanggotaan aktif dan role Discord pada setiap penerbitan. Akun yang keluar atau diban tidak memiliki membership aktif.

## Pemeriksaan GTA

- Uji tangan kosong, aim senjata, chat, radio HT, mute, PTT, binding alternatif, ESC, inventory, crouch, reconnect serta konflik tombol. Validasi mencakup 14 aksi EVOSTATE dan tombol yang dicadangkan. Mod pihak ketiga bisa memakai tombol yang sama. Cache lokal hanya menyimpan profil dan draf, DB menentukan mapping yang aktif.
- Periksa brightness, jarak pandang, volume SFX/musik dan HUD. Uji mode video setelah restart. Serializer native menyimpan pengaturan dengan backup pertama gta_sa.set.pre-evostate di GTA San Andreas User Files. Jika perlu pulihkan backup saat game ditutup. Uji dengan executable GTA SA 1.0 US yang didukung dan mod grafis target.
- Periksa karakter kosong, karakter aktif, pemilihan lokasi, pembatasan jail/interior/knockdown, tiket salah, expired, replay, dan koneksi ulang. Uji game dengan dan tanpa SampVoice.

## Paket rilis dan rollback

- Build launcher dengan versi baru setelah origin dipastikan. Siapkan installer NSIS, SHA-256 dan ukuran. Perbarui client.dll di sumber distribusi runtime, manifest, metadata launcher_update dan server-info yang dipublikasikan melalui launcher/worker. Verifikasi ulang hash sebelum publikasi. Worker statis tidak menyimpan secret OAuth.
- Distribusikan server/gamemodes/main.amx dan seluruh server/scriptfiles/cef/rp_ui dari build yang sama. Regenerasi pak dan manifest CEF saat startup. Tidak ada perubahan format protokol dasar pada Cef.so, Cef.dll atau renderer.exe.
- Sebelum membuka akses, uji semua komponen sebagai satu paket. Bila perlu rollback, tutup akses, hentikan penerbit tiket, pulihkan snapshot yang cocok bersama versi lama server dan launcher. Rekonsiliasi mutasi setelah snapshot terlebih dahulu. Jangan membuang karakter atau menimpa transaksi yang lebih baru.
## Login Discord untuk server lokal

Gunakan `EVOSTATE-Local-0.1.3.exe` dengan target `127.0.0.1:7777`. Build lokal menggunakan origin HTTPS `https://auth-stage.novastate.my.id` dan menyimpan sesi Discord staging terpisah dari sesi live.

1. Pada aplikasi Discord khusus staging, daftarkan `https://auth-stage.novastate.my.id/callback` di OAuth2 → Redirects. Aplikasi ini memakai scope `identify`. Pemeriksaan role Verified dan Owner dilakukan oleh backend dengan bot guild yang sudah ada.
2. Untuk penggunaan harian setelah MySQL XAMPP dan open.mp lokal aktif, klik dua kali `EVOSTATE-Local.cmd`. Skrip mengecek port game, menjalankan OAuth dan tunnel jika perlu, lalu membuka launcher saat HTTPS siap. Secret diminta di PowerShell jika backend mati. Pemeriksaan tanpa perubahan memakai `pwsh -File tools/open-local-launcher.ps1 -CheckOnly`. Untuk menjalankan manual, mulai dengan `pwsh -File tools/start-local-oauth.ps1` dari workspace. Masukkan Application ID dan Client Secret staging melalui prompt lokal. Skrip mengambil koneksi DB dari `server/scriptfiles/db.ini` dan memulai backend pada `127.0.0.1:3791`.
3. Jalankan connector Cloudflare Tunnel `evostate-local-oauth` dengan `cf tunnels run evostate-local-oauth` (cf CLI 1.3+). Pastikan endpoint staging `/health` mengembalikan `ready: true`.
4. Buka Launcher lokal, klik Main, dan selesaikan login Discord di browser. Biarkan Launcher terbuka saat GTA memuat. Setelah login berhasil, akun tanpa karakter aktif melihat formulir **Buat Karakter**. Karakter staging tersimpan di `samp_cef_rp_stage2`.

Untuk membangun ulang launcher lokal, set `EVO_AUTH_ORIGIN=https://auth-stage.novastate.my.id` di lingkungan proses build dan gunakan `cargo build --release --manifest-path launcher/src-tauri/Cargo.toml --features dev-tools`. Backend dan open.mp harus memakai schema yang sama.
