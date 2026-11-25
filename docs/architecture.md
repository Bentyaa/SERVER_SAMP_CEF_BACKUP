# Arsitektur Proyek — open.mp + omp-cef v1.4.1 + Tauri v2 Launcher

## 1. Gambaran Umum Alur Sistem

```text
+--------------------------------+
|   Tauri v2 Launcher (Windows)  |
|  - Deteksi folder GTA:SA       |
|  - Sync runtime CEF klien      |
|    via manifest.json + SHA-256 |
|  - UDP Server Query & Berita   |
|  - Launch samp.exe <ip:port>   |
+---------------+----------------+
                | Metode A (HKCU\Software\SAMP + samp.exe)
                v
+--------------------------------+          UDP 7777 (SA-MP/open.mp)          +--------------------------------+
|    GTA:SA 1.0 US + SA-MP       | <========================================> |     open.mp Server v1.6.7      |
|       0.3.DL-R1 (x86)          |                                            |  - Gamemode Pawn (main.amx)    |
|  - Ultimate ASI Loader         |          UDP 7779 (server_port + 2)        |  - Component: Cef.dll (v1.4.1) |
|  - cef.asi + cef/client.dll    | <========================================> |  - Component: sscanf, Pawn.CMD |
|  - cef/renderer.exe + libcef   |    AES-256 .pak sync + JSON/Typed Events   |  - Plugins: MySQL, bcrypt,     |
+---------------+----------------+                                            |    CrashDetect, Streamer       |
                | Renders http://cef/rp_ui/...                                +---------------+----------------+
                v                                                                             |
+--------------------------------+                                                            v
|   Vanilla ES Modules UI (ui/)  |                                            +--------------------------------+
|  - Login/Register, HUD, Inv    |                                            |      MySQL / MariaDB Lokal     |
+--------------------------------+                                            +--------------------------------+
```

## 2. Dasar Keputusan Skema UI CEF (Opsi A — Native `omp-cef v1.4.1`)

Keputusan memilih **Opsi A** (manifest launcher hanya menyinkronkan runtime klien CEF/ASI, sedangkan aset UI dibangun ke `server/scriptfiles/cef/<resource>/` dan dimuat lewat `http://cef/<resource>/...`) didasarkan langsung pada dokumentasi dan kode sumber resmi `aurora-mp/omp-cef` tag **`v1.4.1`**:

1. **Wiki `Resources-and-http-cef.md`** (`https://github.com/aurora-mp/omp-cef/wiki/Resources-and-http-cef`):
   - Format URL yang benar adalah `http://cef/<resource_name>/<path>`.
   - Format URL `file:///...`, `cef://...`, dan path absolut `/...` dinyatakan **Incorrect** (tidak didukung untuk resource terkemas).
   - Direktori resource server berada di `scriptfiles/cef/<resource_name>/` dan didaftarkan lewat `CEF_AddResource("<resource_name>")` pada `OnGameModeInit`.
   - Path aset frontend wajib **relatif** (`./...`).
2. **Wiki `Installation-Server-side.md`** (`https://github.com/aurora-mp/omp-cef/wiki/Installation-Server-side`):
   - Kanal jaringan CEF menggunakan **UDP `server_port + 2`** (untuk port server `7777`, port CEF adalah **UDP `7779`**).
3. **Kode Sumber `src/server/omp/component.cpp` (`v1.4.1`)**:
   - Konfigurasi di `server/config.json` membaca `cef.debug`, `cef.master_resource_key` (wajib panjang **16, 24, atau 32 byte** untuk enkripsi AES-128/192/256), `cef.resources_loader_mode` (`"cef"`, `"samp_dialog"`, atau `"none"`), dan `cef.resources_loader_dialog_id`.
   - Karena `cef.master_resource_key` bersifat rahasia, `server/config.json` di-ignore oleh Git dan hanya `server/config.example.json` yang disimpan di repositori.
4. **Kode Sumber `src/server/common/resource_manager.cpp` & `src/client/core/system/resource_manager.cpp` (`v1.4.1`)**:
   - Server mengemas & mengenkripsi file `.html/.css/.js/.json/.xml/.svg` menjadi `.pak`.
   - Klien `omp-cef` secara otomatis memverifikasi hash & menyimpan cache `.pak` lokal di `Documents\GTA San Andreas User Files\cef\cache\<ip>_<port>\`, lalu mendekripsinya ke in-memory VFS.
5. **Header Resmi `server/include/cef.inc` (`v1.4.1`) & Wiki `JS-API.md`**:
   - Komunikasi Pawn -> JS memakai `CEF_EmitEvent(playerid, browserid, "event", CEF_STR(...), CEF_INT(...), ...)` yang diterima di JS via `window.cef.on("event", (...args) => ...)`.
   - Komunikasi JS -> Pawn memakai `window.cef.emit("event", ...args)` yang didaftarkan di Pawn via `CEF_RegisterEvent("event", "CallbackName", Argument_String, ...)` dengan signature callback **wajib diawali `(playerid, browserid, ...)`**.

## 3. Batasan Keamanan & Kredensial
- **Server-Authoritative:** Seluruh validasi login/register, saldo uang, posisi spawn, dan transaksi inventory dieksekusi & diverifikasi di sisi Pawn. Event dari JavaScript dianggap input tidak tepercaya.
- **Tanpa Kredensial di Git:** `server/config.json`, `.env`, dan `server/scriptfiles/db.ini` diabaikan Git (`.gitignore`). Hanya template `.example` yang di-commit.
- **Tanpa Aset Hak Cipta Rockstar Games:** Manifest launcher (`docs/manifest-spec.md`) menerapkan whitelist ketat hanya untuk file runtime CEF & ASI Loader milik proyek.
