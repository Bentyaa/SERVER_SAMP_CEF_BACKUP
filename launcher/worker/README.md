# EVOSTATE launcher-update

PowerShell 7 dari root repo, Node 22+, npm ci di launcher, Rust Windows GNU, Wrangler 4.175.0 dengan sesi login aktif. Kunci Ed25519 Player berada di D:\EVOSTATE-local-backups\signing\player.key pada mesin penerbit. Pertahankan ACL privat dan cadangan aman di luar Git. Jangan membuat kunci pengganti saat merilis versi patch.

```powershell
pwsh -File launcher/scripts/publish-release.ps1
```

Versi patch otomatis naik satu. Untuk mengganti runtime, tambahkan `-RuntimeDir D:\distribusi\runtime` yang berisi 14 file CEF/loader tepercaya sesuai sample-cdn/manifest.json. Direktori default memakai salinan distribusi terakhir di worker/public/runtime/1.4.1.0. Script memperbarui pin dari sumber itu. SampVoice 1.8.0 memakai src-tauri/voice/sampvoice.asi dengan hash tetap. Simpan installer lama 0.1.2 di launcher/release agar tautan lama tetap berfungsi. Direktori release dan worker/public bersifat lokal.

Gunakan `-Version 0.1.4 -StageOnly` untuk membuat kandidat lokal, lalu `-PublishStaged` untuk menguji dan menerbitkan kandidat yang sama. Bila build terhenti, ulangi dengan versi eksplisit agar patch tidak naik dua kali. Setelah verifikasi, commit perubahan versi, pin dan metadata di branch fitur.

- Player membaca release.json dan release.json.sig. Plugin Tauri memeriksa versi dan tanda tangan NSIS. Instalasi senyap meminta restart, lalu sinkronisasi runtime dilakukan saat versi baru dibuka.
- Developer berupa EXE internal terpisah. Kanal Player tidak pernah dipasang. Target loopback melewati manifest.
- Dua endpoint lama launcher-update.json dan manifest.json masih melayani 0.1.2. Pengguna lama memasang 0.1.3 sekali. Manifest lama hanya berisi 14 file, sedangkan release.json menambahkan SampVoice. libcef.dll dan locales berasal dari paket GTA dasar.
- Jalankan `node launcher/worker/verify.mjs` untuk membandingkan respons publik dengan staging. Simpan ID versi Worker sebelumnya untuk rollback. Jangan mengunggah folder game atau workspace langsung.
