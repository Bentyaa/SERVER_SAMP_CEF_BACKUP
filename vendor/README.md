# Vendor & Katalog Dependensi Eksternal

Setiap binary, arsip rilis, plugin, komponen, compiler, atau library pihak ketiga yang digunakan pada proyek ini dicatat di dokumen ini beserta versi terkunci, URL sumber resmi, lisensi, dan hash **SHA-256** yang dihitung secara lokal setelah unduh.

> **Aturan:** Arsip mentah di `vendor/downloads/` dan binary hasil ekstraksi di `server/` diabaikan oleh Git (`.gitignore`). Tidak ada `gta_sa.exe` atau aset hak cipta Rockstar Games dalam katalog ini.

---

## 1. Arsip Rilis GitHub Terkunci (Server, Compiler, Plugin & ASI Loader)

Semua arsip di bawah ini diunduh pada **2026-11-24** hanya dari URL GitHub resmi yang sudah diverifikasi di `PLAN.md` Bagian 7.

| No | Nama | Versi Terkunci | Nama File Arsip | URL Sumber Resmi | Lisensi | SHA-256 (Arsip — Dihitung Lokal) |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | **open.mp Server (Win x86)** | `v1.6.7.3218` | `open.mp-win-x86.zip` | https://github.com/openmultiplayer/open.mp/releases/download/v1.6.7.3218/open.mp-win-x86.zip | MPL-2.0 | `DB44B6CEDC78E79FA4C7470EC81186AD9E880AD34529AE78FDDFEA70EC603223` |
| 2 | **open.mp Pawn Compiler** | `v3.10.11` | `pawnc-3.10.11-windows.zip` | https://github.com/openmultiplayer/compiler/releases/download/v3.10.11/pawnc-3.10.11-windows.zip | zLib/libpng | `883FBA1B2D0DE5EEF1EA4C4F9E6F50F6250E77159AB378E0658B8F4A3899D5FE` |
| 3 | **open.mp Standard Library (`omp-stdlib`)** | Commit `17c1b0191195cb0b59a820135fbca622c84129dd` | `omp-stdlib-17c1b0191195cb0b59a820135fbca622c84129dd.zip` | https://github.com/openmultiplayer/omp-stdlib/archive/17c1b0191195cb0b59a820135fbca622c84129dd.zip | MPL-2.0 | `54CE732D922835EB4A8982098007BE587192B33D3566888312AD6A6D90C5FDC9` |
| 4 | **omp-cef (Komponen Server x86)** | `v1.4.1` | `cef-omp-v1.4.1-x86.zip` | https://github.com/aurora-mp/omp-cef/releases/download/v1.4.1/cef-omp-v1.4.1-x86.zip | MIT | `5C183423B6D94651C0B5C0719195078F0F322C0311CBCE9DE1366EA4A54DB829` |
| 5 | **CrashDetect** | `v4.22` | `crashdetect-4.22-win32.zip` | https://github.com/Y-Less/samp-plugin-crashdetect/releases/download/v4.22/crashdetect-4.22-win32.zip | BSD-2-Clause | `5189041C99535F1B84D7F8E31328DA443225853C9492DF4E6BE6EBD5C8D82F87` |
| 6 | **SA-MP MySQL (pBlueG)** | `R41-4` | `mysql-R41-4-win32.zip` | https://github.com/pBlueG/SA-MP-MySQL/releases/download/R41-4/mysql-R41-4-win32.zip | BSD-3-Clause | `C6F17EF7E9A7ACCFA6B984810B3334F488169AFAA4646BBC62FC18C5FAA49CE7` |
| 7 | **sscanf2 (Y-Less)** | `v2.13.8` | `sscanf-2.13.8-win32.zip` | https://github.com/Y-Less/sscanf/releases/download/v2.13.8/sscanf-2.13.8-win32.zip | MPL-1.1 | `BB50BA3EA8FC2331A6730215D6FC89BA4E81FE82FFEA3FF5BBC5DBECCFD32530` |
| 8 | **Pawn.CMD (open.mp)** | `3.4.0-omp` | `pawncmd-3.4.0-omp-win32.zip` | https://github.com/katursis/Pawn.CMD/releases/download/3.4.0-omp/pawncmd-3.4.0-omp-win32.zip | MIT | `6B4CD82A452ED01F320357853B7B878A4BCD8E41DDC089A7D8D46B3A8492E3A9` |
| 9 | **samp-bcrypt** | `0.4.1` | `samp-bcrypt-windows-x86.zip` | https://github.com/Sreyas-Sreelal/samp-bcrypt/releases/download/0.4.1/samp-bcrypt-windows-x86.zip | MIT | `673E7511699A8E92452A323D4E35567E2C990C0779E1EF2D20B298940CD031C3` |
| 10 | **Streamer Plugin (Incognito)** | `v2.9.6` | `samp-streamer-plugin-2.9.6.zip` | https://github.com/samp-incognito/samp-streamer-plugin/releases/download/v2.9.6/samp-streamer-plugin-2.9.6.zip | Apache-2.0 | `BF30AB50A8D44E9E0FBF0D02CACF128FC36F147D9711881928716E76288F4700` |
| 11 | **Ultimate ASI Loader (x86, NoPDB)** | `v10.0.5` | `Ultimate-ASI-Loader-NoPDB.zip` | https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.0.5/Ultimate-ASI-Loader-NoPDB.zip | MIT | `2E53D6029936F0BB8BEBBDD456ED7038E8F741EC2725E126ED4C9AD0DD31D96A` |

> **Catatan Paket Klien `omp-cef v1.4.1` (Untuk Staging CDN/Tes Manual In-Game):**  
> Asset klien besar (`client-files-v1.4.1.zip` ~168 MB, `cef.asi`, `client.dll`, `renderer.exe`) tersedia di https://github.com/aurora-mp/omp-cef/releases/tag/v1.4.1 (MIT) dan belum diunduh pada sesi ini; unduh saat menyiapkan folder GTA:SA lokal / folder staging `manifest-tools` untuk Tahap 2 & 4.

---

## 2. Hash SHA-256 Binary Server Hasil Ekstraksi (`server/`)

| File Binary | Lokasi | SHA-256 |
| :--- | :--- | :--- |
| `omp-server.exe` | `server/omp-server.exe` | `26B2C8A76FD1A7CF0177C0446FD425CEBAA3322543E1D0C724A47F8D9A944097` |
| `pawncc.exe` | `server/compiler/pawncc.exe` | `0A33AA5D97B29565FE8517DD9DF8E07FFCEB02ECC2B395566D998A6D2032211D` |
| `Cef.dll` | `server/components/Cef.dll` | `94BDB6221AA454A005563ECC93A18B08C37FAFDC6CF0F17E27EA3AA9C3FC5000` |
| `pawncmd.dll` | `server/components/pawncmd.dll` | `3E2ABAC31DD788A8AE759788D7B522332B0FD1B85BEB58D769FF8FD5AA281F23` |
| `sscanf.dll` | `server/components/sscanf.dll` | `1913B5C1840CF2263C00FA854E7195C436CFBF7517C3F8710D6136CCEA9D90FE` |
| `crashdetect.dll` | `server/plugins/crashdetect.dll` | `443D13E560A2E90DCC6A68E9C2F32E73837274CEC4176A54BE4D2FC8120DF797` |
| `mysql.dll` | `server/plugins/mysql.dll` | `E35BD6D6E2BCAEDCB93C356AF18F375BCAFD76BE00AEA658CFEAE039549077BB` |
| `libmariadb.dll` | `server/libmariadb.dll` | `1E19042E53A2C6166AD08DBFBB18B0DDED2317D6293F0C4D2AEB988C6AE743BA` |
| `log-core.dll` | `server/log-core.dll` | `8E83B2BE3EB458ABE7B2F5CE0464B9BF0FDECF116BCE53789DE49A01F93659A6` |
| `samp_bcrypt.dll` | `server/plugins/samp_bcrypt.dll` | `42FF95D26A586E51EA964E80BC747498DC64F3015D29A1C5A2D790C8906944A5` |
| `streamer.dll` | `server/plugins/streamer.dll` | `07941FE386079FDAE3516B85673A186219C44E277540FB881A54B65410A5E7CC` |

---

## 3. Dependensi Build `launcher/` (Tauri v2 — Hanya `crates.io`, 0 Paket `npm`)

- **`ui/`:** **0 dependensi eksternal** (Vanilla HTML/CSS/ES Modules + built-in Node.js `node:test`).
- **`launcher/frontend/`:** **0 dependensi `npm`** (Vanilla HTML/CSS/ES Modules via `withGlobalTauri: true`, tanpa bundler eksternal).
- **`launcher/src-tauri/`:** Seluruh dependensi transitif dikunci di `launcher/src-tauri/Cargo.lock` (di-commit ke Git). Daftar dependensi langsung (direct crates):

| Crate | Versi Terkunci (`Cargo.lock`) | Sumber | Lisensi Umum | Kegunaan |
| :--- | :--- | :--- | :--- | :--- |
| `tauri` | `2.12.7` | https://crates.io/crates/tauri | Apache-2.0 / MIT | Framework desktop WebView2 Tauri v2 |
| `tauri-build` | `2.7.6` | https://crates.io/crates/tauri-build | Apache-2.0 / MIT | Build script resmi Tauri v2 |
| `tauri-plugin-dialog` | `2.8.4` | https://crates.io/crates/tauri-plugin-dialog | Apache-2.0 / MIT | Dialog pemilih folder GTA:SA native Windows |
| `serde` | `1.0.229` | https://crates.io/crates/serde | Apache-2.0 / MIT | Serialisasi/deserialisasi struct konfigurasi & manifest |
| `serde_json` | `1.0.154` | https://crates.io/crates/serde_json | Apache-2.0 / MIT | Parser JSON (`config.json`, `manifest.json`, `news.json`) |
| `sha2` | `0.10.9` | https://crates.io/crates/sha2 | Apache-2.0 / MIT | Kalkulasi hash SHA-256 (RustCrypto) |
| `hex` | `0.4.3` | https://crates.io/crates/hex | Apache-2.0 / MIT | Encoding hex SHA-256 |
| `reqwest` | `0.12.28` (`rustls-tls`, `json`, `blocking`) | https://crates.io/crates/reqwest | Apache-2.0 / MIT | Pengunduh manifest, file runtime CEF, dan berita |
| `winreg` | `0.55.0` | https://crates.io/crates/winreg | MIT | Baca/tulis Windows Registry `HKCU\Software\SAMP` (deteksi GTA:SA & Metode A launch) |

### Catatan Pemilihan Versi `sscanf`
- **Versi Terkunci:** `v2.13.8` (`2023-01-05`).
- **Alasan:** Tag dan GitHub Release terakhir di `Y-Less/sscanf` dengan binary precompiled resmi (termasuk open.mp component `components/sscanf.dll`). Versi `2.15.1` di `README.md` `master` tidak memiliki tag/release resmi.

---

## 4. Aset UI CEF Adaptasi & Kredit Pihak Ketiga (`ui/src/pages/`)

Folder sumber mentah disalin ke `vendor/friend_assets/` (diabaikan oleh Git di `.gitignore`). **Tidak ada** kode Pawn, binary `.exe`/`.dll`/`.asi`, audio `.mp3`, atau `user_data/` dari paket tersebut yang disalin ke proyek utama.

| Komponen UI | Sumber & Pembuat | Aset yang Dipakai di `ui/` | Syarat Kredit / Lisensi | Status Izin |
| :--- | :--- | :--- | :--- | :--- |
| **Custom HUD (`ui/src/pages/hud/`)** | `GAMEMODE-AS-HUD` — **ASYRAFI STUDIOS (`asyrafi-dev`)** (`discord.gg/mxaUt5dePH`) | HTML/CSS/JS adaptasi Vanilla, 11 font lokal `.woff2` (termasuk FontAwesome Free), `assets/logo.png` | Wajib mempertahankan kredit **ASYRAFI STUDIOS / ASYRAFI HUD**; dilarang menjual kembali atau mengklaim buatan sendiri. Kredit ditampilkan di komentar kode & halaman `/credits`. | **Diizinkan oleh pemilik** *(chat Discord, bukti tersedia pada pemilik proyek)* |
| **Loading Screen (`ui/src/pages/loading/`)** | `GAMEMODE-AS-LOADINGSCREEN` — **Asyrafi Community (`asyrafi-dev`)** (`discord.gg/mxaUt5dePH`) | Adaptasi desain/layout Vanilla + 2 gambar lokal (`background.png`, `person1.png`); **tanpa** audio `.mp3` & tanpa CDN Google Fonts | Mencantumkan kredit **Asyrafi Community** (dipertahankan di komentar kode & halaman `/credits`). | **Diizinkan oleh pemilik** *(chat Discord, bukti tersedia pada pemilik proyek)* |
| **Ikon Item Inventory (`ui/src/pages/inventory/images/`)** | Ikon item oleh **`yaroph`** (`images/readme.md`) — *Opsi Inv-A: kode UI Inventory ditulis ulang 100% Vanilla ES Modules tanpa kode GPL-3.0 `ox_inventory`* | Hanya 4 ikon PNG (`water.png`, `burger.png`, `medikit.png`, `armour.png`) + `images/readme.md` | Atribusi **`yaroph`** (*free-use*, dicantumkan di `images/readme.md`, UI inventory, dan halaman `/credits`). | Free-use dengan atribusi |

---

## 5. Referensi Gamemode Lama (`vendor/old_gamemode/` — Diabaikan oleh Git)

Salinan referensi dari `GM-HOPE-3.0` (`database/`, `gamemodes/` tanpa `.git`/`password.txt`, dan `filterscripts/`) disimpan hanya untuk audit di `vendor/old_gamemode/` (diabaikan oleh Git).

- **Dilarang digunakan:** `filterscripts/mapping.pwn` (Author: `1NS`), 3 file `.amx` tanpa `.pwn` (`AC_Black_Diamond.amx`, `blinkersbutton.amx`, `Buttons.amx`), `player_slot.inc` (`NaS`), `vehiclemod/` (`Revelt`), dan `jobs/sawit/functions_sawit.inc` (`Exjie`).
- **Status file Althaf Abraham (`althafstore.online` — gratis, boleh dimodifikasi, kredit tidak wajib; bukti izin tersedia pada pemilik proyek):**
  - Nomor 11 (`utils_textdraws.inc`) hanya referensi; nomor 4, 5, 9 ditunda; nomor 12 dikecualikan.
  - **Belum ada file Althaf yang diadaptasi pada Fase M1** (menunggu isian daftar nomor pasti dari pemilik sebelum adaptasi pada fase lanjutan; seluruh kode Fase M1 ditulis ulang bersih untuk `open.mp` + `omp-cef`).

---

## 6. Font Lokal Offline Tema `Kota Impian Roleplay` (`ui/src/assets/fonts/`)

Seluruh font dibundel lokal dalam format `.woff2` (subset Latin, header `wOF2` terverifikasi, tanpa CDN). Lisensi disimpan di `ui/src/assets/fonts/OFL-Barlow-Condensed.txt` dan `ui/src/assets/fonts/OFL-Inter.txt`.

| File Lokal | Font & Bobot | Versi Terkunci | URL Sumber Resmi | Lisensi | Ukuran | SHA-256 (Dihitung Lokal) |
| :--- | :--- | :--- | :--- | :--- | ---: | :--- |
| `barlow-condensed-700-latin.woff2` | **Barlow Condensed** Bold (700) | `@fontsource/barlow-condensed@5.3.0` | https://cdn.jsdelivr.net/npm/@fontsource/barlow-condensed@5.3.0/files/barlow-condensed-latin-700-normal.woff2 | SIL OFL 1.1 | 21,9 KB | `3787A5A419171630E6890CFA47C4DA067474D005CD0FF8DC11EC090FDC3EE2B8` |
| `barlow-condensed-800-latin.woff2` | **Barlow Condensed** ExtraBold (800) | `@fontsource/barlow-condensed@5.3.0` | https://cdn.jsdelivr.net/npm/@fontsource/barlow-condensed@5.3.0/files/barlow-condensed-latin-800-normal.woff2 | SIL OFL 1.1 | 21,9 KB | `2515494E8CC2CA07C86EA78766CFA104B796AA6ED5D66821C01D51DBB0B52BCE` |
| `inter-latin-variable.woff2` | **Inter** Variable (400–800, Latin) | Dipindahkan dari `ui/src/pages/hud/fonts/font-6.woff2` | https://github.com/rsms/inter (lisensi: https://raw.githubusercontent.com/rsms/inter/master/LICENSE.txt) | SIL OFL 1.1 | 47,1 KB | `3100E775E8616CD2611BEECFA23A4263D7037586789B43F035236A2E6FBD4C62` |

> **Verifikasi Dukungan Browser Runtime:** Catatan rilis resmi `aurora-mp/omp-cef v1.4.1` (commit `87fc74e`, 2026-11-23) menggunakan **CEF `158.0.3` (Chromium `158.0.8127.18`)**, dan Launcher Tauri v2 berjalan pada **WebView2 `158.x`**. Keduanya mendukung penuh **WOFF2**, **WebP**, dan **`backdrop-filter`** secara native; fallback PNG dan fallback tanpa blur (`@supports not (backdrop-filter: blur(1px))`) tetap disediakan di CSS.
