# Audit Launcher IME (`D:\GAME\IME-Launcher-1.0.5`) — Read-Only

Dokumen ini adalah hasil audit **read-only** terhadap referensi `D:\GAME\IME-Launcher-1.0.5` (launcher FiveM milik pemilik proyek) untuk memetakan arsitektur, fitur, sistem desain **3D Glass**, aspek keamanan/lisensi, serta rencana migrasi bertahap ke ekosistem **Kota Impian Roleplay** (Launcher Tauri v2 + UI `omp-cef`).

> **Jaminan Read-Only:** Tidak ada file yang diubah, dihapus, ditulis, atau disalin dari `D:\GAME\IME-Launcher-1.0.5` ke repositori ini selama audit.

---

## 1. Identifikasi Teknologi, Struktur Folder & Arsitektur UI

### 1.1 Stack Teknologi IME Launcher
- **Framework Desktop:** **Go `1.26.5` + Wails v2 (`github.com/wailsapp/wails/v2 v2.17.1`, `go-webview2 v1.0.22`)** — *bukan* Electron dan *bukan* Tauri.
- **Konfigurasi Window (`main.go`):** Frameless (`Frameless: true`), ukuran awal `1140×705` (berubah dinamis via `SetHeight`: `630` di tab Cache, `705` di tab lain), `DisableResize: true`, WebView2 Windows Dark theme (`BackgroundColour: #0c0d0e`).
- **Frontend:** **100% Vanilla HTML/CSS/JS** tanpa bundler, tanpa `npm`, tanpa framework JS (`//go:embed all:frontend`).
  - `frontend/index.html` (`12,689 B`, 231 baris)
  - `frontend/style.css` (`67,805 B`, 3.047 baris — sudah di-reskin 3D Glass; catatan ada di `THEME_CHANGES.md`)
  - `frontend/app.js` (`47,078 B`, 1.209 baris — termasuk modul 3D tilt & virtual scroll tabel pemain)
  - `frontend/logo.webp` (`1000×1000`, `115,492 B`)
  - `frontend/banner.gif` (`1865×108`, 159 frame animasi, **`11,249,394 B` / `11.25 MB`**)
  - Font: Google Fonts CDN **`Poppins`** (`400;500;600;700;800`) di `frontend/index.html:7-9` (belum offline).
- **Dependensi Langsung Go (`go.mod`):**
  - `github.com/wailsapp/wails/v2 v2.17.1` (runtime desktop + IPC)
  - `github.com/syndtr/goleveldb v1.0.0` (membaca/menulis Chromium LevelDB FiveM untuk nickname)
  - `golang.org/x/image v0.47.0` & `golang.org/x/sys v0.49.0` (utilitas gambar/ikon & Win32 API)

### 1.2 Struktur Folder Utama (`D:\GAME\IME-Launcher-1.0.5`)
| Lokasi | Isi & Peran |
| --- | --- |
| Root `*.go` (`17` file + `9` `_test.go`) | Backend Go Wails: `main.go`, `app.go`, `config.go`, `status.go`, `update.go`, `notes.go`, `nettest.go`, `players.go`, `metrics.go`, `discord.go`, `cache.go`, `fivemini.go`, `settings.go`, `nickstore.go`, `nickkeep.go`, `keybinds.go`, `imekeybinds.go`, `sim_dev.go`. |
| `frontend/` | Antarmuka aktif yang di-embed ke binary (`index.html`, `style.css`, `app.js`, `logo.webp`, `banner.gif`, + `style.css.bak` arsip lama). |
| `winres/`, `tools/mkico/` | Metadata versi EXE & pembuat ikon Windows (`rsrc_windows_amd64.syso`). |
| `launcher.json` | Dokumen remote version gate & SHA-256 self-update (`enabled`, `minimum_version`, `latest_version`, `force_update`, `maintenance`, `download_url`, `sha256`, `message`). |
| `docs/`, `README.md`, `THEME_CHANGES.md`, `AUDIT_REPORT.md`, `FEATURE_PLAYERS.md` | Dokumentasi, tangkapan layar (`gate.png`, `cache.png`), dan video/GIF tutorial (`~31 MB`). |
| `_backup_theme/`, `_backup_players/`, `imelauncher/`, `build/`, `IMELauncher*.exe*` | Folder backup, salinan versi lama, dan 4 binary hasil kompilasi (`~116 MB` total). |

### 1.3 Daftar Lengkap Halaman/Layar, Komponen, Animasi & Fungsi Backend

#### A. Chrome Global (Selalu Tampil)
1. **Frameless Custom Titlebar (`.titlebar`, `56px`, `--wails-draggable: drag`):**
   - Brand (`logo.webp`, `IME LAUNCHER`), badge versi klik-buka GitHub (`#ver`), tombol tag `NEW` merah untuk update opsional (`#newTag`).
   - Dock navigasi 3 tab (`.tabs`): **Gate**, **Cache**, **Pemain**.
   - Indikator path FiveM (`#fvPath`) + tombol pill **Lokasi FiveM** (`LocateFiveM`, `PickFiveM`).
   - Pill metrik live (`#players`): dot hijau online + jumlah pemain (`GetPlayers` tiap 15 dtk), **Peak 24 jam**, dan **Rank global** (`GetMetrics` tiap 2 mnt).
   - Tombol ikon roda gigi **Pengaturan** (`#btnSettings`) + tombol orb jendela gaya macOS (**Minimize** `#btnMin`, **Tutup** `#btnClose` → `Minimise`, `Quit`).
2. **Hero Banner (`.hero`, `92px`):**
   - Latar `banner.gif` (`contain: layout paint`, **0 `backdrop-filter`**) + lapisan vignette/glaze `::after` + logo & judul server.

#### B. Empat Layar Utama (`<section class="view">`)
| Layar / View | Komponen UI & Interaksi | Fungsi Backend Go (`window.go.main.App`) & Event |
| --- | --- | --- |
| **1. Tab `Gate`** (`#view-gate`) | Toolbar `Cek Jaringan Lagi`; grid 2 kartu gerbang (`.card.gate`, 3D tilt `±5°`) berisi rating (`Sangat Baik`–`Buruk`), 4 kotak metrik recessed (`Ping`, `Jitter`, `Loss`, `Min/Max`), sparkline live 30 batang, tombol `Connect`; panel bawah: **Grafik Pemain 24 jam** (SVG smooth quadratic curve + tooltip hover `#chTip`, tilt `±1.8°`) dan **Kartu Discord** (`.dc`, tilt `±6°`, member & online live) + baris status koneksi. | `GetConfig`, `TestGate` (30 ronde TCP RTT + UDP `getinfo`, push event `net:progress`), `Connect` (cek `FiveM.app` → patch `CitizenFX.ini` → terapkan `keptNick` → `explorer.exe fivem://connect/<host>`, event `connect:status`), `GetPlayers` (`dynamic.json`), `GetMetrics` (`5metrics.dev`), `GetDiscords` (Discord Invite API v10), `OpenURL`. |
| **2. Tab `Cache`** (`#view-cache`) | Panel tunggal `.card.cachecard` (`0` tilt, sheen only): metadata versi/ukuran/tanggal cache, pilih folder simpan & folder FiveM, progress bar recessed (`.bar`/`.fill`), 4 kotak statistik (`Progress`, `Terunduh`, `Kecepatan`, `Estimasi`), tombol `Mulai Download`/`Lanjutkan`, `Jeda`, `Extract ke FiveM`, `Buka Folder`. | `GetCacheInfo` (cek CDN `ferrenza.com`), `GetDownloadState`, `PickDownloadDir`, `StartDownload` (resumable HTTP Range + event `cache:progress`), `PauseDownload`, `ExtractCache` (unduh & jalankan `ImeCache.exe`), `OpenFolder`. |
| **3. Tab `Pemain`** (`#view-players`) | Panel `.card.cachecard.players-card`: header jumlah pemain + timestamp update + tombol `Refresh` (cooldown 3 dtk, ikon spin), input cari debounce 150 ms (ID/nama), tabel **virtual scroll** (`38px`/baris, overscan 8, XSS-safe `createElement`+`textContent`), sorting 3 kolom (`ID`, `Nama`, `Ping`), badge ping (`good`/`warn`/`bad`), skeleton loading, state kosong & error + `Coba lagi`. | `GetOnlinePlayers` (`http://<host>:<port>/players.json`, cache TTL 8 dtk, hapus kode warna `^0-^9` & karakter BiDi, buang field sensitif `identifiers`/`endpoint` di backend). Polling aktif 20 dtk hanya saat tab aktif & window visible. |
| **4. View `Pengaturan`** (`#view-settings`, via tombol gear) | Tiga bagian dalam `.card.cachecard`: (1) **Nickname** (`input`, `Simpan`, `Reset`, `Keep for IME`, `Remove from Keep`), (2) **Global Keybinds** (tabel editable + search + `keyListen` pendengar tombol + toggle `ON`/`OFF` + hapus + `+ Tambah` + `Simpan`/`Muat Ulang`), (3) **IME Keybinds** (tabel `rbind` resource read-only + ubah mapper/tombol + search + `Simpan`/`Muat Ulang`). | `GetNickname`, `SetNickname` (Chromium LevelDB `nui-game-internal`), `KeepNickname`, `RemoveKeptNickname`, `GetKeybinds`, `SaveKeybinds` (`fivem.cfg` + `DisabledBinds`), `GetIMEKeybinds`, `SaveIMEKeybinds` (`rbind` di `fivem.cfg`). |

#### C. Modal / Overlay Status & Self-Updater (`.ov` + `.ov-card`)
- **Version Gate Fail-Closed:** `status.go` membaca `launcher.json` tiap 10 menit (retry 20 dtk jika offline). Setiap fungsi backend mengecek `a.allowed()` — bila `blocked`, UI maupun backend terkunci.
- **6 State Berwarna (`--tone-rgb`):** `checking`, `update` (opsional, hanya memunculkan tag `NEW`), `force` (wajib update), `maintenance`, `disabled`, `offline`.
- **Catatan Rilis & Self-Update:** `GetReleaseNotes` mengambil body release GitHub (dirender aman via DOM node tanpa `innerHTML`), `StartUpdate` mengunduh EXE baru, memverifikasi **SHA-256**, mengganti executable, lalu restart otomatis (event `update:progress`).

#### D. Animasi & Interaksi CSS/JS di IME
- **4 `@keyframes`:** `ovFade` (scrim modal `200ms`), `ovCardIn` (masuk modal 3D `translate3d + scale`, `240ms`), `ovspin` (ikon loading/refresh), `plSkelPulse` (denyut skeleton baris tabel).
- **Interaksi:** 3D pointer tilt via `requestAnimationFrame` + snapshot `getBoundingClientRect()` saat masuk kartu (anti-jitter, nonaktif di sentuh & `prefers-reduced-motion`), diagonal specular glint `::before` pada tombol & tab, tekan tombol `95ms` (`translateY(1.5px) scale(.97)`), rotasi halus ikon `.gear` (`35°`/`60°`).

---

## 2. Pemetaan Fitur IME ke Launcher Saat Ini (Tauri v2)

### Baseline Fitur Launcher Tauri v2 Saat Ini (Wajib Dipertahankan 100%)
Launcher di `launcher/` (Rust 2021 + Tauri v2, 9 direct crates, 0 `npm`, 4 unit/integration test Rust lulus) saat ini memiliki:
1. `load_config` / `save_config` (`config.rs`) — simpan `gta_path`, `nickname`, `server_host`, `server_port`, `manifest_url`, `news_url`.
2. `detect_gta_folder`, `pick_gta_folder`, `validate_gta_folder` (`gta.rs`) — deteksi Registry `HKCU\Software\SAMP\gta_sa_exe` + path umum, cek `gta_sa.exe`, `samp.exe`, `samp.dll` + SHA-256.
3. `query_server_status` (`query.rs`) — query UDP protokol SA-MP (`SAMP` opcode `i`: online, players, max_players, hostname, gamemode, ping_ms).
4. `fetch_news` (`news.rs`) — berita & pengumuman server.
5. `sync_client_files` (`updater.rs`) — auto-updater runtime CEF (`dinput8.dll`, `cef.asi`, `cef/*`) dengan staging atomik, retry 3x, verifikasi ukuran & **SHA-256**, anti path-traversal, dan **larangan tegas file Rockstar/SA-MP** (`gta_sa.exe`, `samp.exe`, `samp.dll`).
6. `launch_game` (`gta.rs`) — **Metode A** (validasi nickname 3–24 char, tulis `PlayerName` & `gta_sa_exe` ke `HKCU\Software\SAMP`, jalankan `samp.exe <host>:<port>` tanpa DLL injector).

### Matriks Pemetaan Fitur

| Kategori | Fitur di IME Launcher | Pemetaan ke Launcher Kota Impian (Tauri v2) |
| --- | --- | --- |
| **(a) Pindah Apa Adanya (Hanya UI / Pola Interaksi)** | Custom frameless titlebar + tab dock 3D + tombol orb window | Terapkan di `launcher/frontend/` dengan `decorations: false` di `tauri.conf.json`, `data-tauri-drag-region`, serta API Tauri Window `minimize()`/`close()`. |
| **(a) Pindah Apa Adanya** | Hero banner compact (`92px`) + vignette glaze | Pakai pola frame & overlay `.hero`, tetapi ganti `banner.gif` (11,2 MB) dengan `bg-splash.webp` (`62,8 KB`) + `logo-512.webp` (`30,3 KB`). |
| **(a) Pindah Apa Adanya** | Sistem komponen 3D Glass (bevel kiri-atas, shadow 3 lapis, recessed wells, sheen sweep tombol, tilt anti-jitter, scrollbar kaca, modal `.ov-card`) | Serap teknik CSS/JS-nya ke `ui/src/shared/{theme.css,components.css,glass-tilt.js}` lalu sinkronkan satu arah ke `launcher/frontend/`. |
| **(a) Pindah Apa Adanya** | UI tabel virtual scroll (`Pemain Online`: search debounce, sort 3 kolom, skeleton, empty/error state) | Pindahkan pola UI & XSS-safe DOM builder-nya apa adanya untuk tab `Pemain` (sumber data diadaptasi ke SA-MP). |
| **(a) Pindah Apa Adanya** | Kartu Discord komunitas (`.dc`) | Bisa dipertahankan sebagai tautan opsional ke Discord resmi **Kota Impian Roleplay** (tanpa link IME). |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | Tab **Gate** (`TestGate` TCP/UDP `getinfo` + tombol `Connect` `fivem://`) | Adaptasi menjadi tab **Beranda / Server**: kartu server `Kota Impian Roleplay` (bisa 1 utama atau multi-mirror IP:Port), ukur ping/jitter/loss memakai **SA-MP UDP Query (`i` / `p`)** di `query.rs`, dan tombol **Main Sekarang** menjalankan **auto-sync `sync_client_files` + `launch_game` Metode A** (`HKCU\Software\SAMP` + `samp.exe <host>:<port>`). |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | Header `Lokasi FiveM` + `.fvpath` | Ubah menjadi **`Lokasi GTA:SA`** yang terhubung ke `detect_gta_folder`, `pick_gta_folder`, dan `validate_gta_folder` (status hijau jika `gta_sa.exe` + `samp.exe` + `samp.dll` valid, emas/peringatan jika belum). |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | Tab **Cache** (download 30 GB `ImeCache.exe`) | Adaptasi menjadi tab **File Klien / Update CEF**: memakai `sync_client_files` (`updater.rs`) yang sudah teruji untuk verifikasi & unduh `dinput8.dll`, `cef.asi`, `cef/*` ber-SHA-256 (tambahkan Tauri event progres per file + tombol `Cek & Perbaiki File` + `Buka Folder GTA:SA`). |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | Tab **Pemain Online** (`players.json` FiveM) | Adaptasi sumber data ke **SA-MP UDP Query opcode `d`** (detailed player list: ID, nama, score, ping) di `query.rs`. *Catatan protokol SA-MP/open.mp:* query UDP `c`/`d` otomatis tidak merespons bila pemain > 100; untuk > 100 pemain di masa depan perlu endpoint HTTP opsional dari server sendiri. |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | View **Pengaturan** (Nickname LevelDB) | Adaptasi bagian Nickname memakai `is_valid_nickname` (3–24 char) + simpan ke `LauncherConfig` & tulis ke `HKCU\Software\SAMP\PlayerName` saat launch; tambahkan form `server_host`, `server_port`, dan `manifest_url` dari launcher saat ini agar tidak ada fitur yang hilang. |
| **(b) Adaptasi ke SA-MP / `omp-cef`** | Version Gate & Self-Update (`launcher.json` + GitHub Release Notes) | Opsional diadaptasi ke Rust Tauri v2 memakai repo/URL sendiri. **Perubahan wajib:** untuk fase dev/lokal (`127.0.0.1`), sediakan mode *fail-open* saat tidak dikonfigurasi agar launcher tidak terkunci saat offline/LAN. |
| **(b) Pertahankan Fitur Existing yang Tidak Ada di IME** | *(Tidak ada di IME)* **Berita & Pembaruan Server (`fetch_news`)** | Tempatkan kartu `Berita & Pembaruan Server` di panel bawah tab Beranda (menggantikan posisi Grafik 24 jam 5metrics sampai statistik historis sendiri tersedia). |
| **(c) Khusus FiveM — Buang / Ganti** | `CitizenFX.ini` (`fivemini.go`: `PoolSizesIncrease`, `DefaultBuild`, `SavedBuildNumber`) | **Buang** — khusus klien FiveM, tidak relevan untuk GTA:SA / SA-MP `0.3.DL-R1`. |
| **(c) Khusus FiveM — Buang / Ganti** | `Global Keybinds` & `IME Keybinds` (`fivem.cfg`, `rbind`, `keybinds.go`, `imekeybinds.go`) | **Buang** — GTA:SA/SA-MP tidak memakai `fivem.cfg` maupun perintah `rbind`. (Bila kelak ingin pengaturan tombol in-game, tangani via `/hudsettings` atau profil keybind CEF sendiri.) |
| **(c) Khusus FiveM — Buang / Ganti** | LevelDB `nui-game-internal` (`nickstore.go`, `goleveldb`) & `Keep for IME` (`nickkeep.go`) | **Buang** — diganti `HKCU\Software\SAMP\PlayerName` via `winreg` (Metode A). |
| **(c) Khusus FiveM — Buang / Ganti** | Statistik `5metrics.dev` (`metrics.go`) | **Buang** — layanan khusus FiveM. Ganti slot panel bawahnya dengan **Berita Server (`fetch_news`)** + info gamemode/versi dari query SA-MP. |
| **(c) Khusus FiveM — Buang / Ganti** | Download 30 GB `cdn.ferrenza.com` & `ImeCache.exe` (`cache.go`) | **Buang** — diganti auto-updater runtime `omp-cef` SHA-256 (`updater.rs`). |

---

## 3. Ekstraksi Tema IME vs `theme.css` Kota Impian (Perbandingan Berdampingan)

### 3.1 Ekstraksi Token Nyata dari `D:\GAME\IME-Launcher-1.0.5\frontend\style.css`
- **Palet Warna:**
  - Dasar / Permukaan: `--bg: #0c0d0e`, `--surface-th: #141516`, `--panel: #161718`, `--panel2: #1f2022` (arang gelap netral hangat).
  - Netral & Teks: `--white: #ffffff`, `--text: #dcd9d4` (`12.75:1` di atas `#161718` — AAA), `--text-ro: #d9d9d9`, `--stone: #ada194` (`7.10:1` — AAA), `--muted: rgba(173,161,148,.78)`, `--line: rgba(173,161,148,.24)`, `--ink-on-amber: #1a120f`.
  - Aksen Utama (Merah Ruby/Crimson): `--maroon: #561918`, `--ruby`/`--red: #971c1e`, `--red2: #c33235`.
  - Aksen Sekunder & Semantik: `--amber`/`--warn: #c69a5f` (`7.00:1` — AA+), `--good: #8fa386` (sage green), `--bad: #d14548`, `--discord: #4752c4` / `#5865f2` / `#6975f5`, `--light-close: #ff5f57`, `--light-min: #febc2e`.
- **Tipografi & Lisensi:**
  - `'Poppins', 'Inter', 'Segoe UI', system-ui, -apple-system, sans-serif` (saat ini via Google Fonts CDN); monospaced `Consolas, monospace`.
  - Lisensi `Poppins`: **SIL Open Font License 1.1** (aman di-bundle lokal jika dipilih).
- **Border Radius:** `3px` (sparkline), `4px` (inline code), `7px` (tooltip/wbtn), `8px` (tab/input tabel/badge), `9px` (tombol kecil/gear), `10px` (tombol/input/metrik), `11px` (tab dock/Discord card), `12px` (`.card`), `16px` (`.ov-card` modal), `99px` / `50%` (pill & orb).
- **Blur & Glass Surfaces:**
  - `--glass-blur-sm: blur(10px) saturate(125%)` (`.titlebar`, `.dc`)
  - `--glass-blur-md: blur(14px) saturate(135%)` (`.card`)
  - `--glass-blur-lg: blur(18px) saturate(145%)` (`.ov-card`)
  - Gradien kaca diagonal `165deg` (`--panel2` 74% → `--panel` 60% → `--bg` 74%) + bevel 4 sisi arah cahaya kiri-atas (`--border-top: rgba(255,255,255,.20)`, `--border-left: rgba(173,161,148,.32)`, `--border-bottom: rgba(0,0,0,.55)`).
- **Bayangan & Efek 3D:**
  - `--shadow-card` / `--shadow-card-hover` / `--shadow-modal`: 3 inset highlight/shade + 3 outer elevation shadow.
  - `--shadow-recessed`: 3 inset shadow + rim bawah tipis untuk input, tab dock, kotak metrik, dan track progress bar.
  - `--shadow-btn` / `--shadow-btn-hover` / `--shadow-btn-active`: tombol terasa timbul dan masuk ke dalam saat ditekan (`95ms`, `scale(.97)`).
- **Motion:** `--ease-smooth: cubic-bezier(.2, .8, .2, 1)`, `--dur-press: 95ms`, `--dur-ui: 190ms`, `--dur-hover: 230ms`.

### 3.2 Perbandingan Berdampingan: Tema IME vs `ui/src/shared/theme.css` (Kota Impian)

| Aspek | Tema IME (`IME-Launcher-1.0.5`) | Tema Saat Ini (`ui/src/shared/theme.css`) | Catatan Kecocokan / Konflik |
| --- | --- | --- | --- |
| **Warna Dasar** | Charcoal `#0c0d0e` / `#161718` / `#1f2022` | Navy malam `#05102d` / `#11162e` / `#151c37` / `#1e2446` | Logo Kota Impian memakai emblem **navy `#05102d`**. Di atas `#161718` kontras body emblem hanya `1.05:1` (terbantu outline emas `#b2893a`), sedangkan di atas navy Kota Impian atmosfernya menyatu dengan `background-source.jpg`. |
| **Aksen Utama** | Merah Crimson (`#971c1e` / `#c33235` / `#561918`) | Emas 3D (`#e7c48b` / `#ba965f` / `#987446` / `#6b4f26`) | **Konflik utama:** Merah ruby tidak ada sama sekali di logo/artwork Kota Impian dan memberi kesan branding IME. Selain itu, `#c33235` (`3.27:1`) & `#971c1e` (`2.14:1`) di bawah WCAG AA untuk teks kecil di atas `#161718` (hanya aman sebagai latar tombol berteks `#ffffff` = `8.40:1`). |
| **Aksen Emas/Amber** | `--amber: #c69a5f` (`7.00:1`) | `--ki-gold-mid: #ba965f` (`6.81:1`), `--ki-gold-bright: #e7c48b` (`11.32:1`) | **Sangat serasi!** Hampir identik secara tonal. |
| **Teks Utama & Sekunder** | Warm off-white `#dcd9d4` & warm stone `#ada194` | Cool silver `#dadfef` & `#a9aebd` / `#a0a5af` | Keduanya lolos WCAG AAA (`> 12:1` teks utama, `> 7:1` sekunder). Perak kebiruan lebih selaras dengan huruf 3D logo Kota Impian. |
| **Tipografi** | `Poppins` (via Google Fonts CDN — perlu lokal jika dipakai) | `Barlow Condensed` (heading) + `Inter` (body) — sudah 100% lokal WOFF2 | `Barlow Condensed` lebih selaras dengan gaya condensed huruf `"KOTA IMPIAN"` pada logo; `Inter` setara keterbacaannya dengan `Poppins` untuk UI padat. |
| **Teknik 3D Glass** | Bevel 4 sisi kiri-atas, 3-layer outer+inset shadows, **recessed glass wells**, sheen sweep `::before` pada tombol, snapshot `getBoundingClientRect` anti-jitter, `will-change` hanya saat `:hover`. | Border gradien `mask-composite`, 2-layer shadow, bevel 3D tombol via solid bottom lip, cursor radial glow `::after`. | **Sangat saling melengkapi!** Teknik kedalaman, bevel 4 sisi, recessed well, sheen tombol, dan anti-jitter milik IME secara teknis lebih halus dan taktil, serta bisa langsung dipakai dengan palet apa pun. |

### 3.3 Tiga Opsi Keputusan Palet untuk Disetujui Pemilik
1. **Opsi A *(Direkomendasikan)* — Arsitektur 3D Glass & Layout IME + Palet Navy-Emas Kota Impian:**
   Mengadopsi seluruh keunggulan craft 3D Glass IME (bevel 4 sisi kiri-atas, 3-layer shadows, recessed wells, sheen tombol, animasi kurva smooth, layout launcher IME) sambil mempertahankan **palet Navy-Emas-Perak** dari logo & artwork Kota Impian (`#05102d`–`#1e2446`, `#e7c48b`/`#ba965f`, `#dadfef`) dan font lokal `Barlow Condensed` + `Inter`. Identitas visual 100% milik Kota Impian tanpa konflik logo.
2. **Opsi B — Palet IME Penuh (Charcoal `#0c0d0e`/`#161718` + Aksen Merah Ruby `#971c1e`/`#c33235` + Warm Stone `#ada194`):**
   Memindahkan nuansa warna IME secara penuh ke Launcher dan seluruh UI CEF. Konsekuensi: logo navy-emas Kota Impian akan kontras suhu dengan aksen merah ruby; perlu diputuskan apakah tombol primary tetap merah ruby atau digeser ke amber `#c69a5f`.
3. **Opsi C — Hibrida Charcoal-Emas (Dasar Charcoal Netral IME `#0c0d0e`/`#161718` + Aksen Utama Emas Kota Impian `#e7c48b`/`#ba965f`):**
   Mengambil netralitas kaca gelap-arang IME tanpa merah ruby, dipadukan dengan emas logo Kota Impian sebagai aksen utama (seluruh unsur merah diganti emas).

---

## 4. Audit Keamanan, Rahasia, Lisensi & Daftar Larangan Salin

### 4.1 Hasil Pemindaian Rahasia / Kredensial di `D:\GAME\IME-Launcher-1.0.5`
- **File kredensial (`.env`, `.key`, `.pem`, `.pfx`, `.crt`, `.ini`):** **Tidak ditemukan (0 file)**.
- **Pemindaian pola rahasia (`api_key`, `secret`, `token`, `password`, `webhook`, `bearer`, `ghp_`, `AIza`, dll.):** **Tidak ditemukan rahasia/kredensial nyata.** Seluruh 14 kecocokan kata `token`/`secret` yang muncul telah diverifikasi sebagai false positive non-rahasia:
  - `THEME_CHANGES.md` (4 baris) & `FEATURE_PLAYERS.md` (1 baris): istilah *"design token"*.
  - `keybinds.go` (4 baris) & `imekeybinds.go` (2 baris): variabel regex `reBindToken` untuk validasi nama tombol FiveM.
  - `players_test.go` (2 baris): string uji unit mock untuk membuktikan filter privasi membuang field `identifiers` (tidak ada rahasia sungguhan).

### 4.2 Daftar Hal yang TIDAK Boleh Disalin ke Proyek Ini
1. **Identitas & Aset Milik Server IME:** `frontend/logo.webp`, `frontend/banner.gif` (`11.25 MB`), teks `"IME Roleplay"` / `"IME LAUNCHER"`, `docs/gate.png`, `docs/cache.png`, `docs/tutorial.gif`, `docs/*.mp4`, `winres/*`, `rsrc_windows_amd64.syso`.
2. **URL Internal, Domain Server, CDN & Repo IME:**
   - `main.imeroleplay.com`, `inter.imeroleplay.com`, `imeroleplay.com` (`app.go`, `config.go`)
   - `cdn.ferrenza.com` (`config.go`, `cache.go`)
   - `5metrics.dev/server/zrvmg4` (`config.go`, `metrics.go`)
   - `discord.gg/imeroleplay`, `discord.gg/motionime` (`config.go`)
   - `github.com/irhagram/IME-Launcher`, `raw.githubusercontent.com/irhagram/IME-Launcher/main/launcher.json`, `api.github.com/repos/irhagram/IME-Launcher/releases`, dan `launcher.json` (hash SHA-256 EXE milik IME).
3. **Referensi CDN Eksternal:** Google Fonts `<link href="https://fonts.googleapis.com/...">` (`frontend/index.html:7-9`). Semua font harus lokal offline.
4. **Binary, Arsip Backup & Kode Go Wails:** `IMELauncher.exe`, `IMELauncher.exe.bak`, `IMELauncher-test.exe`, `IMELauncher-test.exe~`, `imelauncher/` (versi lama), `_backup_theme/`, `_backup_players/`, `build/`, `go.mod`, `go.sum`, serta file `*.go`.

### 4.3 Pemeriksaan Lisensi Aset & Pihak Ketiga
- **Lisensi Repo IME (`D:\GAME\IME-Launcher-1.0.5\LICENSE`):** **GNU General Public License v3.0 (GPLv3)**.
  - Karena IME Launcher adalah karya pemilik proyek sendiri (pemegang hak cipta), pemilik bebas memindahkan/melisensikan ulang pola desain dan kode miliknya sendiri ke proyek ini — dengan syarat **tidak ada potongan kode dari kontributor pihak ketiga GPLv3** di dalamnya.
  - Tidak ada modul Go pihak ketiga yang disalin karena launcher kita tetap memakai **Rust + Tauri v2** (9 crate MIT/Apache-2.0 di `Cargo.lock`).
- **Font:**
  - `Poppins` (dipakai IME): **SIL OFL 1.1** (bebas di-bundle lokal jika dipilih, wajib simpan `OFL.txt` + catat SHA-256 di `vendor/README.md`).
  - `Barlow Condensed` & `Inter` (dipakai proyek ini): sudah lokal WOFF2 dengan **SIL OFL 1.1** dan SHA-256 tercatat di `vendor/README.md`.
- **Aset Visual IME (`logo.webp`, `banner.gif`):** Hak cipta branding IME Roleplay — **tidak disalin**; seluruh branding memakai aset resmi `Kota Impian Roleplay` di `ui/src/assets/brand/`.

---

## 5. Rencana Migrasi Bertahap & Penerapan ke UI In-Game

Seluruh penerapan diarahkan melalui **Single Source of Truth** di `ui/src/shared/{theme.css,components.css,glass-tilt.js}` dan disinkronkan satu arah ke `launcher/frontend/` lewat `ui/scripts/sync-tokens.mjs`, sehingga **0 perubahan ID elemen, JS halaman, maupun `cef-bridge.js`**.

### Fase 1 — Penyelarasan Sistem 3D Glass di `ui/src/shared/` (Tanpa Mengubah ID/JS/Bridge)
1. Tetapkan palet pilihan pemilik (**Opsi A / B / C**) ke variabel `:root` di `ui/src/shared/theme.css` (tambahkan triplet `*-rgb` ala IME untuk kontrol transparansi kaca & glow).
2. Tingkatkan `ui/src/shared/components.css` dengan detail 3D Glass dari IME:
   - Bevel border 4 sisi arah cahaya kiri-atas (`--ki-border-top/left/right/bottom`).
   - 3-layer elevation shadow (`--ki-shadow-glass-*`) + gaya **recessed glass well** (`--ki-shadow-recessed`) untuk input, tab dock, kotak metrik, dan progress track.
   - Diagonal specular glint `::before` pada `.ki-btn` & `.ki-tab` dan rasa tekan `95ms` (`scale(.97)`).
   - `will-change: transform` hanya aktif saat `:hover` (bukan permanen pada elemen idle).
3. Tingkatkan `ui/src/shared/glass-tilt.js` dengan pola anti-jitter dari IME: snapshot `getBoundingClientRect()` saat pointer masuk kartu, abaikan `pointerType === "touch"`, listener `{ passive: true }`, dan reset aman saat `blur`/`pointercancel`.
4. Otomatis berlaku ke semua 6 halaman CEF (`loading`, `login`, `charselect`, `hud`, `inventory`, `credits`) lewat token `theme.css` + `components.css` — **hanya penyesuaian CSS ringan bila diperlukan, tanpa mengubah ID/JS/bridge**, dan aturan transparansi halaman in-game (`hud`, `inventory`, `credits`) tetap terjaga penuh.

### Fase 2 — Migrasi UI Launcher Tauri v2 (`launcher/frontend/` & `tauri.conf.json`)
1. Jalankan `node ui/scripts/sync-tokens.mjs` untuk menyinkronkan `shared/`, `assets/fonts/`, dan `assets/brand/` (WebP + PNG) ke `launcher/frontend/`.
2. Bangun ulang `launcher/frontend/{index.html,styles.css,main.js}` mengikuti tata letak 3D Glass IME:
   - Frameless titlebar (`decorations: false` + `data-tauri-drag-region`) dengan logo Kota Impian, versi, tab **Beranda**, **Update CEF**, **Pemain**, indikator **Lokasi GTA:SA**, pill status online/ping, tombol **Pengaturan**, dan orb minimize/tutup.
   - Hero banner ringkas memakai `bg-splash.webp` + `logo-512.webp` (0 `backdrop-filter`, bukan GIF 11 MB).
   - Tab **Beranda**: kartu server + metrik ping/jitter/loss + tombol **Main Sekarang** (Metode A) + panel **Berita Server (`fetch_news`)** + kartu Discord Kota Impian (opsional).
   - Tab **Update CEF**: antarmuka verifikasi & auto-update `sync_client_files` (`dinput8.dll`, `cef.asi`, `cef/*` SHA-256) dengan progress bar recessed & tombol `Buka Folder GTA:SA`.
   - Tab **Pemain**: tabel virtual scroll XSS-safe dengan search, sort, dan skeleton.
   - View **Pengaturan**: Nickname (`HKCU\Software\SAMP\PlayerName`), IP/Port server, Manifest URL, Deteksi/Pilih folder GTA:SA, dan Simpan.

### Fase 3 — Adaptasi Backend Rust Tauri v2 (`launcher/src-tauri/src/`)
1. Tambahkan command opsional di `query.rs`: probe ping/jitter/loss SA-MP UDP (ringkas, mis. 10–15 sampel) dan query daftar pemain SA-MP opcode `d` (`<= 100` pemain, dengan fallback ramah jika kosong/>100).
2. Tambahkan emit progres per file di `updater.rs` serta command `open_folder` / `open_url` (validasi ketat hanya `https://` untuk URL) sambil mempertahankan 100% 4 unit/integration test Rust yang sudah ada + menambahkan test baru.

### Fase 4 — Dokumentasi, Verifikasi & Pembersihan
1. Buat `docs/DESIGN.md` (termasuk aturan kontras `--ki-purple-night` atau aturan kontras palet terpilih).
2. Jalankan `node ui/scripts/build.mjs`, `node --test`, `cargo test`, uji manual in-game + launcher, lalu bersihkan aset UI lama di commit terpisah setelah lolos uji.

---

## 6. Dampak ke Ukuran `rp_ui.pak` & Kinerja CEF

| Aspek | Kondisi Saat Ini (`9fa65e8`) | Estimasi Setelah Migrasi Tema IME |
| --- | --- | --- |
| **Ukuran `rp_ui.pak`** | `1,279,599 B` (`1.22 MiB`, `45` file) | **Opsi A/C (pakai Barlow Condensed + Inter):** `~1.23 MiB` (`+4–8 KB` CSS saja).<br>**Jika tambah Poppins lokal (4 weight Latin WOFF2):** `~1.27 MiB` (`+35–45 KB`). `banner.gif` (`11.25 MB`) **tidak pernah masuk**. |
| **Batas `backdrop-filter` CEF** | `loading`: 2 · `login`: 1 · `charselect`: 1 · `inventory`: 1 (20 slot = 0) · `credits`: 1 · `hud`: 0 | **Tetap sama persis** (maks <= 2 per layar, `hud` = 0, slot inventory = 0, zero stacking). |
| **Transparansi Halaman In-Game** | `hud`, `inventory`, `credits` 100% transparan (`html`, `body`, backdrop tanpa gambar/overlay) | **Tetap 100% transparan** — hanya panel kaca utama yang tampil di atas dunia GTA:SA. |
| **Animasi & FPS** | Hanya `transform` & `opacity`; `hud` = 0 animasi infinite; `prefers-reduced-motion` + fallback tanpa blur aktif | **Lebih efisien:** `will-change: transform` dibatasi hanya saat `:hover` dan `glass-tilt.js` memakai snapshot `getBoundingClientRect` (zero layout thrashing saat hover). |
| **Launcher WebView2** | `backdrop-filter`: 0 | Maks `<= 3` elemen non-stacking (`.titlebar`, kartu aktif, atau modal status), 0 `backdrop-filter` di atas hero banner, 0 GIF 11 MB. |
