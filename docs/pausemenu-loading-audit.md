# Audit Pause Menu dan Loading Screen EVOSTATE ROLEPLAY

24 Desember 2026 WIB · Build lokal. [Pause](pause-loading/pause.png) · [Peta](pause-loading/map.png) · [Konfirmasi](pause-loading/quit.png) · [Loading](pause-loading/loading.png). Tangkapan Chromium 1600×900 dengan data mock. Latar transparan pause terlihat abu-abu di luar GTA.

## Acuan dan pemetaan

Dua pack D:\resource berisi halaman dist, bundel React dan CSS, aset, konfigurasi dan skrip Lua. Audit mencakup inventaris folder, settings, strings, config.json, markup hasil render Chromium, SVG, CSS dan listener NUI. Berkas escrow tidak diperlukan. Tidak ada runtime React, pemanggilan NUI, font daring atau koneksi eksternal dari kedua halaman baru. reference.css di setiap halaman berasal dari stylesheet pack, tanpa impor eksternal. HTML, media.js, loading.js dan pause.js menggunakan DOM dan ES Modules.

| Acuan | Port CEF dan perbedaan |
| --- | --- |
| tuff-pausemenu/nui/dist | Vignette dan pulse 620 ms, padding 3.12vw, judul 4.44vh, baris identitas, tombol 26.04vw, hover geser 300 ms, transisi 260/320/340/360 ms, tombol sosial dan LMB/Esc, dialog konfirmasi dua tombol. Warna EVOSTATE, teks Indonesia. |
| pause:state | Pause_PushState mengirim nama RP, ID, cash, bank, job atau faksi, lokasi, online/kapasitas, ping, alamat, koordinat, gaya peta, rute kerja dan waypoint. time HH:mm dari gettime saat snapshot. Nomor, ping dan jam tambahan. Tidak ada avatar akun atau jabatan terpisah. Logo menggantikan avatar. |
| Peta dan pengaturan | Panel CEF dalam menu menggantikan peta native referensi. Postal, satelit, atlas, legenda, fullscreen, GPS dan ikon memakai shared/blip-mapping.js. 22 PNG terkemas, visibilitas mengikuti kategori lokasi. HUD, native settings, voice dan preferensi lama dipertahankan. |
| Fokus | Esc menutup konfirmasi, kartu informasi, fullscreen, panel, lalu resume. Tombol Esc dan cef:escape_menu berbagi debounce. Resume mengirim satu pause:resume setelah animasi 260 ms. pause:quit hanya setelah konfirmasi. Pawn menutup browser, melepas fokus dan sinkronisasi Esc. Pulse CSS menggantikan kamera GTA V. |
| tuff-loading/dist | Padding 2vw, kartu 450px × 60vh pada desktop, profil kiri atas, navigasi kanan, empat tab, galeri dengan pratinjau, mode sembunyikan UI 500 ms, playlist 700 ms, seek, volume, mute, putar/jeda, sebelumnya/berikutnya, spinner 3 detik, bar bawah 1.5vh. Penyesuaian posisi pada layar kecil. |
| loadingscreen:init | Pertahankan tiga argumen pertama durasi, kesiapan, izin. Tambah nickname sebelum login, jumlah pemain, kapasitas dan ping. Default — jika belum ada data. Status koneksi dari sesi, logo menggantikan avatar. Persentase berdasarkan timer dengan batas 99% sampai izin Pawn. Tidak mengklaim persentase byte unduhan. |
| Gerbang login | loadingscreen:ui_ready, batas normal 90 detik, tombol MASUK SEKARANG, fade 300 ms, loadingscreen:finished sekali, validasi ulang server. Jika ditolak UI pulih. Stop/pagehide menghentikan audio/video, interval, listener dan URL Blob. Media gagal tidak menahan gerbang. |

Konten Updates, Events, Galeri, Keybinds dan Rules/Credits bersifat lokal. Tidak ada feed acara, daftar staf, avatar Discord atau URL YouTube/TikTok kota dari Pawn. Rules menggantikan Website. Tombol sosial menampilkan banner, undangan Discord dan alamat server di dalam UI. Tidak ada navigasi eksternal. Durasi transisi dan ukuran mengikuti referensi pada desktop, bukan klaim kesamaan piksel untuk font, lokalisasi, breakpoint, kamera atau layar tambahan SA-MP.

## Aset

Sumber relatif terhadap D:\barang barang server cef\music dan aset kota. Tujuan relatif terhadap ui/src/pages/loading/assets.

| Berkas | Tujuan dan fungsi |
| --- | --- |
| video background loading screen masuk kota/hypr-kinetic-astaga-bercanda-16x9.mp4 | city.webm, VP9 1280×720 24 fps, 166 detik, muted loop. Video sumber memang menampilkan tipografi terminal. |
| music/Astaga Bercanda.mp3 | astaga_bercanda.mp3, SHA-256 identik, putar otomatis 5% jika diizinkan. Satu lagu, prev/next kembali ke awal. |
| logo dan animasi/EVO_ROLEPLAY_minimalist_emblem_logo_4983378c_2K.jpg | emblem.jpg, identitas di kedua halaman dan sampul musik |
| logo dan animasi/EVO_ROLEPLAY_minimalist_emblem_logo_4983378c_2K.jpg_31281295.jpg | banner.jpg, dipotong ke strip horizontal untuk kartu berita dan info pause |
| logo dan animasi/Gemini_Generated_Image_t0gzbat0gzbat0gz.jpeg | poster.jpg, fallback video, berita dan galeri |
| logo dan animasi/Animating_EVO_ROLEPLAY_shield_logo_d81f3c81_1080p.mp4 | intro0.webm, pratinjau galeri |
| logo dan animasi/Membuat_animasi_logo_pohon_bergerak_949b2171_1080p.mp4 | intro1.webm, pratinjau galeri |
| COLOR PALETTE/COLOR PALETTE.jpg | palette.jpg dan warna #090914, #131426, #FF9E7D, #FF6E6B, #D946EF, #7C3AED, #22D3EE |
| Font referensi Geist | ui/src/assets/fonts/geist.woff2, Latin variable dari @fontsource-variable/geist 5.3.1 dan OFL-Geist.txt |

ui/assets-keep.json mencatat gambar, font, MP3 dan loadingVideo. Pengemas omp-cef lokal hanya menerima ekstensi tertentu dan maksimal 20 MiB per file. ui/scripts/build.mjs membuat modul .webm.js berisi base64 untuk masing-masing video. media.js mengimpor modul sesuai kebutuhan, membuat Blob video/webm dan mencabut URL saat ditutup. Tidak perlu rebuild C++. Konsekuensinya ukuran paket dan memori decoding naik.

## Verifikasi

- npm run build 357 file, 0 referensi hilang, 0 peringatan dinamis. Uji komponen Cef.dll pada open.mp loopback terisolasi menghasilkan rp_ui.pak 29.71 MiB, 356 entri termasuk semua video, musik, Geist dan 22 blip. LICENSE tanpa ekstensi dari robbery tidak dikemas.
- npm test 133/133, termasuk byte video hasil konversi, penolakan video invalid, shutdown dan pemetaan Pawn. Pawn via server/scripts/build.ps1 -O1, 0 error, 0 warning. main.amx SHA-256 174D3722B22596C729A622422E3AD2992C6DAD9FCD5DA6031A5837BB5C6FDDA6.
- Chromium HTTP lokal, mock bridge. Tidak ada respons 4xx/5xx atau exception JS. Video dan dua animasi berjalan, kontrol audio, navigasi, hide/show, login, map dan Esc diperiksa. Ukuran loading diuji 800×600 sampai 1920×1080. Belum diuji di GTA. MariaDB lokal tidak tersedia saat pemeriksaan. Tidak ada deploy Azure.

## Checklist GTA

- [ ] Jalankan MariaDB, OAuth lokal, tunnel dan server dengan AMX dan resource hasil build yang sama. Masuk via launcher, periksa poster, video, lagu, mute, volume, seek, daftar putar dan galeri.
- [ ] Sembunyikan/tampilkan UI. Pastikan gerbang 90 detik menunggu validasi server. Klik masuk sekali, pastikan suara, video, overlay dan kursor loading hilang.
- [ ] Buka pause via Esc dan /pause. Bandingkan identitas, uang, pekerjaan, lokasi, jam, ping. Periksa fokus mouse dan pengaturan HUD, voice, native.
- [ ] Uji ketiga peta, legenda ikon, zoom, rute kerja dan waypoint. Esc bertahap sampai game kembali menerima input.
- [ ] Buka dialog keluar, batalkan lewat Esc, lalu uji konfirmasi disconnect pada akun tes.
