# HUD aktif · Tuff Advance

2026-12-25 01:14 WIB · HUD Tuff. ui/src/pages/hud/{tuff,index.html,hud.js,css/style.css}, ui/assets-keep.json, ui/tests/hud_smoke.py dan docs/hud-*.png. Bundle lokal pack dalam iframe, adapter Pawn, Style 11 dan status 6. Build 363 file, 133 tes lulus, Chrome Tuff 1024×768 dan 1920×1080, fallback 1600×900. Restart kosong PID 20304, 362 entri termasuk 5 file Tuff, OAuth siap. Next Steps — uji iframe, editor dan kendaraan pada klien GTA.

Referensi FiveM 01-05-01_trim, menu General 00:10, warna mobil 02:48, pemilih status 05:26 dan editor 06:18. Renderer memakai bundle React yang sudah dikompilasi dalam pack. Adapter vanilla mengganti callback eksternal dengan pesan lokal. Radar dan blip SA-MP, logo EVOSTATE, sumber data Pawn dan font lokal dapat berbeda dari video. Gear, RPM dan odometer belum tersedia. Catatan lama di bawah menjelaskan fallback.

# Audit HUD EVOSTATE · 25 Desember 2026 WIB

[HUD kendaraan](hud-preview.png) · [Pengaturan](hud-settings.png). Keduanya hasil Chromium 1600 × 900 dengan data simulasi dan latar abu-abu.

## Temuan dan port

HUD klasik sebelumnya memakai posisi tengah bawah, ikon generik, dial kecil, perkiraan gigi dan contoh uang/lokasi saat init. Preview lokal D:\resource\[tuff-hud].pack menjadi acuan untuk koordinat, ukuran relatif, SVG, susunan dan kondisi tampilan. Audit mencakup struktur pack, pengaturan Lua yang terbaca, index, bundle React, CSS, font, audio, gambar dan data postal. Tidak membuka isi terenkripsi. Runtime tetap HTML, CSS dan ES Modules. File .gfx, .ytd dan postal GTA V tidak dipasang.

- Kiri bawah memakai status berpersentase, tujuh pilihan bentuk, indikator mikrofon tiga tingkat dan HT. Kedip terbatas enam siklus untuk status kritis, stres mulai 80%, peringatan bensin mulai 20%.
- Kompas di atas, logo dan data pemain di kanan, dial SVG di kanan bawah. Ada empat mode speedometer, animasi masuk/keluar, indikator mesin, lampu, kunci dan sabuk. Mode alternatif GTA VI tetap tersedia.
- /hudsettings memuat tiga tab, editor geser dan skala, reset, visibilitas, warna, ambang, senyap, sembunyikan HUD dan batas animasi radar 30/60/90 FPS. Esc dari editor menyimpan posisi dan menutup langsung. hud:closeSettings memanggil OnCefHudCloseSettings untuk melepas fokus. Duplikat Esc disaring 350 ms.
- Radar memakai shared/map-data.js → shared/blip-mapping.js → shared/blips/*.png (22). Daftar CITY_LANDMARKS publik tidak diperluas. Filter waypoint hanya memengaruhi lapisan tujuan pribadi. Jalur kerja dan data GPS tetap aktif. ResizeObserver menyimpan ukuran lokal. Ring memakai pathLength tanpa mengukur ulang DOM setiap tick.

## Aset dan hasil build

| Sumber | Tujuan |
|---|---|
| D:\barang barang server cef\music dan aset kota\logo dan animasi\EVO_ROLEPLAY_minimalist_emblem_logo_4983378c_2K.jpg | Salinan versi optimasi pages/loading/assets/emblem.jpg ke ui/src/pages/hud/assets/emblem.jpg dan ui/assets-keep.json |
| COLOR PALETTE/COLOR PALETTE.jpg di folder branding | ui/src/pages/hud/css/style.css dan hud.js memakai #090914, #131426, #FF9E7D, #FF6E6B, #D946EF, #22D3EE |
| SVG pack untuk mikrofon, tujuh status, kompas, info dan dial | Inline di ui/src/pages/hud/index.html |
| Aeonik Bold, chime dan lowfuel dari pack | fonts/Aeonik-Bold.otf, assets/chime.ogg dan assets/lowfuel.mp3 di halaman HUD. SHA-256 identik dengan aset lokal yang sudah dibundel |

## Kontrak data

| Event | Data dan batasan |
|---|---|
| hud:update | HP, armor, lapar, haus, stres. Stamina dan oksigen masih konstanta 100, disembunyikan selama bermain kecuali ada nilai di bawah 100 |
| hud:updateInfo | EVOSTATE ROLEPLAY khusus HUD, ID, tunai, bank. Teks undangan Discord tidak ditampilkan |
| hud:updateMeta | Pekerjaan atau fraksi sesuai Pause_FormatJobOrFaction, arah, zona, jalan dan postal lokal |
| hud:telemetry baru dari server/src/hud/hud_system.inc | Jam dan tanggal host server, jumlah koneksi, nama dan ID senjata, total amunisi. Dikirim saat berubah atau sinkronisasi paksa. Jam lokal sebelum paket pertama. Tanpa senjata baris hilang. Tidak ada pemisahan peluru magasin dan cadangan |
| hud:updateVehicle | Dalam kendaraan, km/jam atau konversi mph, bensin, kondisi dari health kendaraan, sabuk, mesin, lampu, kunci. Jarum dan segmen mengikuti rasio kecepatan, teks bawah dial menunjukkan bensin |
| hud:voiceState | Range, label, mute, talking, radioOn dan frekuensi. Mengikuti ketersediaan plugin suara |
| hud:minimapTick, hud:minimapJobCp, hud:minimapWaypoint, hud:minimapCheckpoint, gps:nativeRoute, map:style | Koordinat, arah kamera dan pemain, zoom, checkpoint, tema dan GPS dua kanal |

Tidak ada gear/RPM asli, nitro, odometer, sein kiri/kanan, uang ilegal, pemisahan kondisi bodi dan mesin, atau informasi khusus kendaraan tanpa sabuk di payload HUD. Tidak mengarang angka. Indikator sabuk masih mengikuti boolean server. Tidak ada jaminan kesamaan piksel setiap varian. Perbedaan mencakup data SA-MP, peta, branding, label Indonesia, indikator kendaraan, varian alternatif, editor dan durasi animasi. Tidak mengubah halaman pause/loading/perampokan atau kode native.

## Verifikasi

- server/scripts/build.ps1 -O1 sukses, 0 error dan 0 warning. main.amx SHA-256 8C9F6DF639E110E2468E015EC5E43AC1E14D5F328030B026B64A2FB20A22177A.
- npm run build menyalin 358 file ke ui/dist dan server/scriptfiles/cef/rp_ui. 0 path hilang, 0 peringatan dinamis. npm test 133/133.
- py ui/tests/hud_smoke.py memakai Playwright Python dan Chrome lokal. Lulus pada 1024×768, 1600×900, 1920×1080. Memeriksa aset, 22 decode PNG, status kritis, kendaraan, 4 dial, 7 status, senjata, voice, waypoint, editor dan Esc ganda. Tidak ada request gagal pada jalur yang diuji. Belum diverifikasi dalam GTA atau melalui pengiriman pak jaringan.

## Checklist GTA lokal

- [ ] Muat ulang server lokal saat kosong agar main.amx dan rp_ui.pak baru aktif. Login lewat launcher dan periksa loading hingga spawn.
- [ ] Berjalan, ubah HP, armor, lapar, haus, stres, uang dan senjata. Cocokkan jam, pekerjaan, voice dan HT.
- [ ] Naik/turun mobil, uji mph, sabuk, bensin rendah, lampu, mesin, kunci dan sepeda motor.
- [ ] Periksa kompas, radar bulat/kotak, 22 jenis ikon sesuai lokasi publik, GPS pribadi dan kerja.
- [ ] Ubah posisi di /hudsettings, Esc sekali, cek kontrol bergerak dan mouse. Ulangi lewat pause, minigame perampokan, reconnect dan resolusi lain.

2026-12-25 WIB · Revisi HUD mengikuti rekaman 00:12–01:05. ui/src/pages/hud/{index.html,hud.js,css/style.css}, ui/tests/hud_smoke.py, docs/hud-{preview,settings,picker}.png. Tujuh pratinjau, dialog info dan ambang, kode pos di radar. Build bersih, tes 133/133, Chrome tiga resolusi. Server lokal kosong dimuat ulang PID 13172, paket 22 PNG blip, OAuth lokal dan HTTPS siap. Next Steps — cek /hudsettings dan Esc dalam GTA. Perbedaan visual tersisa pada peta, speedometer, warna dan varian bar.
