# Rencana Fase 3A — 4 Sidejob + Fondasi CEF `minigame` (1028)

> Kota Impian Roleplay (SA-MP CEF) — `D:\SERVER_SAMP_CEF`
> Branch: `feat-phase3a-sidejobs-minigame` (dari `main` @ `5f3d4bf`) · **TIDAK commit & push sebelum user uji in-game**
> Revisi: 2026-12-08 · Status: PLAN (menunggu persetujuan)

---

## 1. Keputusan yang Sudah Dikunci (dari brainstorming user)

| Topik | Keputusan |
|---|---|
| Integrasi CEF `minigame` | **Fondasi + 1 integrasi ringan**: hanya **Forklift** memakai `timing_bar` (1 checkpoint "turunkan palet"). Sweeper / Mowing / Trashmaster memakai **Progress Bar HUD** biasa. |
| Mulai/Akhiri shift | **NPC `ox_target` saja** ("Mulai Sidejob …" / "Akhiri Shift"). **Tanpa perintah chat publik baru.** Semua feedback via `Hud_Notify` + tombol **Lacak GPS** di UI Job (Disnaker). |
| Gaya UI `minigame` | Token/tema native repo (3D Glass Navy–Gold–Silver). Panduan DesainPakeAI **tidak bisa di-fetch** (`execute_command` diblokir di mode Architect, butuh API key `dpai_`), jadi implementasi mengikuti token `theme.css`/`components.css` + aturan anti-regresi repo. |

---

## 2. Arsitektur Alur

```mermaid
flowchart TD
    NPC["NPC Foreman (ox_target)<br/>skin unik per sidejob"] -->|side_start_X| START["SideJob_TryStart"]
    NPC -->|side_stop_X| STOP["SideJob_End"]

    START --> VALID["Validasi: shift aktif / cooldown / jarak depot / tx busy"]
    VALID --> SPAWN["Veh_SpawnJobVehicle<br/>+ Furnitur shift"]
    SPAWN --> ROUTE["Minimap_SetJobCheckpoint<br/>rute kuning (channel Job)"]

    ROUTE --> MECH["Mekanika per sidejob"]
    MECH --> FORK["Forklift: attach palet 2912<br/>+ timing_bar CEF 1028 saat menurunkan"]
    MECH --> MOW["Mowing: 107 rumput 14402<br/>+ area dinamis + pagar 970"]
    MECH --> SWEEP["Sweeper: 14 titik rute"]
    MECH --> TRASH["Trashmaster: 25 container"]

    FORK --> PAY["SideJob_End -> Econ_Credit (atomik)"]
    MOW --> PAY
    SWEEP --> PAY
    TRASH --> PAY

    PAY --> CLEAN["Cleanup: objek dinamis, kendaraan,<br/>Minimap_ClearJobCheckpoint (rute kuning)"]
    CLEAN --> CD["Cooldown anti-farm"]
```

**Kanal GPS ganda dijaga:** rute kuning memakai `pJobCpActive`/`pJobCpKind=3`; waypoint ungu pemain (`pWpActive`) tidak pernah ditimpa. `Minimap_ClearJobCheckpoint` baru ditambahkan agar shift bisaDicoba **tidak menimpa waypoint ungu** pemain.

---

## 3. Perubahan per-File

### 3.1 Pawn — Server

| File | Perubahan |
|---|---|
| `server/src/hud/hud_system.inc` | **Tambah** `Minimap_ClearJobCheckpoint(playerid)`: matikan CP fisik + reset `pJobCpActive`/`pJobCpKind` + `Hud_EmitMinimapJobCp`, **tanpa** menyentuh `pWpActive` (waypoint ungu). |
| `server/src/jobs/job_config.inc` | Konstanta 4 sidejob (enum `E_SIDEJOB_KIND`, model kendaraan, warna, plat, gaji, cooldown, jumlah target, radius CP, `#define SIDEJOB_SKIN_*`); field baru di `E_JOB_PLAYER` (`jpSideActive`, `jpSideKind`, `jpSideVehId`, `jpSideStep`, `jpSideCarry`, `jpSideExitSec`, `jpSideCooldownSec`, `jpSideTimer`, `jpSidePalletCount`, `jpSideGrassCount`, `jpSideRouteIdx`, `jpSideProgress`, `jpSideCtxId`, `jpSideSeq`); handle streamer 4 depot; helper `Job_CountOnlineSideJob(kind)`. |
| `server/src/jobs/job_sidejobs.inc` **(BARU)** | Inti seluruh sidejob: data koordinat (107 rumput, 14 rute sweeper, 25 container, titik forklift), `SideJob_InitAll/DestroyAll`, `SideJob_TryStart`, `SideJob_Stop`, `SideJob_End`, `SideJob_CancelAll`, `SideJob_OnSecondTick`, `SideJob_OnPlayerStateChange`, `SideJob_OnEnterCheckpoint`, `SideJob_OnPlayerLeaveDynamicArea` (mowing), `SideJob_OpenMinigame` (forklift), `OnSideJobPayDone`, `SideJob_GetDepot(kind)`. |
| `server/src/jobs/job_system.inc` | `#include "jobs/job_sidejobs.inc"` (terakhir, setelah `job_cef.inc`); `SideJob_InitAll()` di `Job_InitAll`; `SideJob_DestroyAll()` di `Job_DestroyAll`; `SideJob_OnPlayerStateChange` di `Job_OnPlayerStateChange`. |
| `server/src/jobs/job_worker.inc` | `SideJob_CancelAll` di `JobWorker_CancelAll`; reset field sidejob di `JobWorker_ResetPlayer`; `SideJob_OnSecondTick()` di `Job_OnSecondTick`. |
| `server/src/jobs/job_disnaker_pasar.inc` | 4 depot: 3D Text Label + Pickup `1239` + Map Icon di `JobWorld_SpawnStaticJobPoints`, destruksi di `JobWorld_DestroyAll`; `Job_SetGpsTarget` kode **9–12** (Forklift/Mowing/Sweeper/Trashmaster). |
| `server/src/jobs/job_cef.inc` | Payload `job:state` menambah `online.forklift/mowing/sweeper/trashmaster` + blok `sidejobs[]` (gaji, cooldown, target, koordinat-display). **Buffer `payload` dinaikkan 3200 → 4096** agar JSON tidak terpotong. |
| `server/src/lifestyle/oxtarget_system.inc` | Registrasi **8 opsi model PED** (4 skin foreman × 2 opsi: `side_start_X` & `side_stop_X`) di `OxTarget_RegisterDefaultModels`; dispatch baru di `OnTargetSelect`. |
| `server/src/core/config.inc` | `CEF_URL_MINIGAME` + `#define BROWSER_ID_MINIGAME 1028`. |
| `server/src/player/player_data.inc` | `bool:pMinigameOpen`. |
| `server/src/cef/cef_bridge.inc` | Event `minigame:ui_ready`, `minigame:close`, `minigame:result`; `CefBridge_OpenMinigame(playerid, mode, ctxId)` / `CefBridge_CloseMinigame(playerid)`; `pMinigameOpen` masuk `CefBridge_IsAnyModalOpen` + 2 daftar modal lain; branch ESC di `OnCefPressKey` (setelah Crafting). |
| `server/gamemodes/main.pwn` | `CefBridge_CloseMinigame` di `OnPlayerDisconnect`; **callback baru** `OnPlayerLeaveDynamicArea` → `SideJob_OnPlayerLeaveDynamicArea` (deteksi rumput terpotong Mowing). |

**Urutan include aman:** `jobs/job_system.inc` (baris 45) → `lifestyle/oxtarget_system.inc` (baris 57). Semua fungsi `SideJob_*` terdefinisi sebelum `oxtarget_system.inc` ⇒ **tanpa forward baru**. Sebaliknya `job_sidejobs.inc` berada **setelah** `job_cef.inc` ⇒ `Job_SendUiFeedback` & `Job_SendUiState` tersedia.

### 3.2 UI — CEF

| File | Perubahan |
|---|---|
| `ui/src/pages/minigame/index.html` **(BARU)** | Shell modal `role="dialog" aria-modal="true"`, 1 `.glass-card`, link `theme.css` + `components.css` + `minigame.css`, `script type="module"`. |
| `ui/src/pages/minigame/minigame.css` **(BARU)** | Tema 3D Glass Navy–Gold–Silver; **0 `backdrop-filter`**, **0 animasi `infinite`**, `transform: none` pada panel scroll, `html, body { background: transparent !important }`. |
| `ui/src/pages/minigame/minigame.js` **(BARU)** | `MINIGAME_MODES` (timing_bar aktif; electric_wire/mixer_bar/fishing_tension skeleton). Indikator digerakkan `requestAnimationFrame` (bukan CSS animation). **0 `innerHTML`/`insertAdjacentHTML`, 0 `<select>`, 0 `window.confirm`**. `SPACE`/klik = hit; `ESC` → emit `cef:escape_menu`; hasil → `emitCef("minigame:result", ...)`. |
| `ui/src/shared/map-data.js` | 4 `BLIP_TYPES` baru kategori `jobs` (`forklift`, `mowing`, `sweeper`, `trashmaster`) + 4 `CITY_LANDMARKS` deskripsi Indonesia (titik koordinat = koordinat depot server 1:1). |
| `ui/src/pages/job/job.js` | 4 entri `JOB_CATALOG` sidejob (`selectable: false`, `gps` kode 9–12); `parseJobStatePayload` menambah key online + blok `sidejobs`; label tombol sidejob rama. |
| `ui/package.json` | Daftarkan `tests/minigame.test.mjs` pada script `test`. |

### 3.3 Test

| File | Perubahan |
|---|---|
| `ui/tests/minigame.test.mjs` **(BARU)** | 0 `innerHTML`/`insertAdjacentHTML`, 0 `backdrop-filter`, 0 CSS `infinite`, 0 `<select>`, 0 `window.confirm`; wiring `BROWSER_ID_MINIGAME = 1028` + `CEF_URL_MINIGAME`; logika `timing_bar` (pure function, deterministik); validasi 4 blip + 4 landmark baru di `map-data.js`; audit statis Pawn `job_sidejobs.inc` (0 `mysql_query`, 0 `gettime`, 0 `SendClientMessage`, 0 `%s` di `mysql_format`, 0 marker 19605/19606, 0 `pCash`/`pBank` langsung). |
| `ui/tests/jobs.test.mjs` | `JOB_CATALOG.length` **5 → 9** (4 sidejob baru). |

---

## 4. Mekanika per Sidejob (angka final)

| Sidejob | Model | Plat | Target | Gaji | Cooldown |
|---|---|---|---|---|---|
| **Forklift** | `530` | `FORKLIFT` | 6 palet (objek `2912`), 1 titik ambil + 3 titik antar | `$1.550` / shift | 1800 s |
| **Mowing** | `572` | `MOWING` | 107 rumput (`14402`) + pagar (`970`) | `$12`/rumpun + bonus `$300` saat 100% (maks `$1.584`) | 1800 s |
| **Sweeper** | `574` | `SWEEPER` | 14 titik rute (−1 kembali depot) | `$80`/titik + bonus `$100` (maks `$1.140`) | 1800 s |
| **Trashmaster** | `408` | `TRASHMASTER` | 25 container → buang di TPA | `$2.000` / shift | 2700 s |

**Forklift (integrasi CEF):** palet diambil di titik load (attach `2912` ke kendaraan), diantar ke 3 titik drop. Saat tiba di titik drop **dengan palet terpasang**, server membuka `minigame` `1028` mode `timing_bar` → pemain menekan `SPACE`/klik saat indikator di zona hijau-emas. Hasil `minigame:result` divalidasi server (session + mode + ctx) → sukses = palet dilepas di titik drop & counter naik; gagal = notifikasi + boleh coba lagi. **Fallback:** bila CEF tidak siap, aksi turun memakai `Hud_StartProgress` 2,5 detik (tidak pernah*buntu*).

**Mowing:** 107 objek rumput dibuat per pemain (`CreateDynamicObject` + `CreateDynamicSphere` area radius 1,8 m khusus pemain). Saat pemain keluar dari area → rumput hancur + efek + counter naik (`OnPlayerLeaveDynamicArea`). Pagar `970` + papan `{Verona Mower}` dibuat/di-destroy per shift. Progres 0→100% ditampilkan lewat `Hud_StartProgress`.

**Sweeper:** 14 titik rute; tiap titik = `Minimap_SetJobCheckpoint` (rute kuning) + `Hud_Notify` progres; kembali ke depot = cash out.

**Trashmaster:** 25 titik container aktif per shift (checkpoint + map icon), container diangkut (objek `1264`), dibuang di titik TPA, lalu kembali depot untuk cash out.

**Kebersihan shift (wajib, 0 sisa):** objek dinamis + area + kendaraan dihancurkan, `Minimap_ClearJobCheckpoint` dipanggil, state di-reset. Trigger: selesai, keluar kendaraan > 60 detik, disconnect, mati, atau `/batal*` internal.

**Hak mengendarai:** hanya pekerja shift yang boleh menyetir kendaraan shift (divalidasi di `OnPlayerStateChange` → `PLAYER_STATE_DRIVER`; memicu `Hud_Notify` penolakan). Tidak ada callback `OnPlayerEnterVehicle` di `main.pwn`, jadimezkanisme ini memakai `OnPlayerStateChange` yang memang sudah ada.

---

## 5. Invarian Anti-Regresi (WAJIB dijaga)

- **Pawn:** 0 YSI, 0 easyDialog, 0 `mysql_query` sinkron, 0 `%s` di `mysql_format`, 0 `gettime()`, 0 `SendClientMessage` mentah, 0 TextDraw, 0 SA-MP Dialog, 0 marker merah `19605`/`19606`.
- **Ekonomi:** seluruh upah sidejob via `Econ_Credit` (Tunai) — tidak ada mutasi `pCash`/`pBank` langsung. Callback `OnSideJobPayDone` mengonfirmasi ke pemain lewat `Hud_Notify`.
- **Feedback:** **0 silent return** — setiap mulai shift, ambil/antar palet, progres, selesai, batal, maupun penolakan (cooldown / jarak /加人) selalu punya `Hud_Notify`.
- **Compile:** `server\scripts\build.ps1` wajib flag **`-O1`** (dilarang `-O2`), target **0 error & 0 warning**.
- **UI:** Vanilla HTML/CSS/ES Modules, 0 dependensi npm, 0 `innerHTML`, 0 `backdrop-filter`, 0 CSS `infinite`, 0 `<select>`, 0 `window.confirm`, `transform: none` pada kontainer scroll.
- **GPS:** rute kuning (job) & ungu (waypoint manual) tetap dua channel independen.

---

## 6. Urutan Eksekusi & Verifikasi

1. **GIT-PREP** — `git checkout main`, verifikasi HEAD `5f3d4bf`, `git checkout -b feat-phase3a-sidejobs-minigame` (tanpa commit).
2. **HUD** — `Minimap_ClearJobCheckpoint`.
3. **CONFIG** — `job_config.inc` (konstanta + enum + state + handle).
4. **CORE** — `job_sidejobs.inc` (data + lifecycle + ekonomi).
5. **MEKANIK** — Forklift / Mowing / Sweeper / Trashmaster.
6. **INTEGRASI PAWN** — `job_system`, `job_worker`, `job_disnaker_pasar`, `job_cef`, `oxtarget_system`, `main.pwn`.
7. **CEF BRIDGE** — `config.inc`, `player_data.inc`, `cef_bridge.inc`.
8. **UI MINIGAME** — `index.html`, `minigame.css`, `minigame.js`.
9. **UI MAP** — `map-data.js` (blip + landmark).
10. **UI JOB** — `job.js` (4 entri sidejob + Lacak GPS).
11. **UI TEST** — `minigame.test.mjs` + `package.json` + update `jobs.test.mjs` (5→9).
12. **VERIFIKASI** — `server\scripts\build.ps1` (0/0) → `npm run build` di `ui/` (0 path hilang, 0 warning) → `npm test` (100% PASS).
13. **DOKUMENTASI** — `PROJECT_CONTEXT.md` per `.agent/rules/context-sync.md` (Status Terakhir, Changelog bertanggal `2026-12-08`, Daftar Fitur, Next Steps). **TIDAK commit & push** sebelum user uji in-game.

---

## 7. Di Luar Ruang Lingkup (Fase 3A)

- Sidejob lain dari GM lama: `mixer`, `electrican`, `fisherman`, `oilman`, `sawit`, `hauling`, `RicycleJob`, `chicken factory`, `farmer`, `tailor`, `milker`.
- Integrasi CEF `minigame` untuk Sweeper/Mowing/Trashmaster (hanya progress bar HUD) —enie diperluas di Fase 3B/3C.
- Perintah chat publik untuk sidejob (ditolak atas permintaan user; hanya NPC `ox_target`).
- Pengubahan `client.dll` / `renderer.exe` (tidak ada kebutuhan C++ pada fase ini).
