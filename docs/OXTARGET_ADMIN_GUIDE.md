# Panduan Admin Lv.5 — `ox_target` Manager & Inspector

Dokumen ini menjelaskan cara menggunakan sistem **in-game `ox_target` Manager & Inspector** pada **EVOSTATE ROLEPLAY** (`server/src/lifestyle/oxtarget_manager.inc` + migrasi `server/sql/028_oxtarget_manager.sql`).

> **Keamanan:** Seluruh perintah dan dialog `ox_target` Manager **wajib** memiliki **`users.role >= 5` (Owner)** dan terverifikasi ulang di sisi server (Pawn). Percobaan akses tanpa izin otomatis ditolak dan dicatat ke `audit_logs` (`admin_sec / auth_denied`).

---

## 1. Alur Kerja Cepat (Inspeksi → Edit → Verifikasi)

1. **Nyalakan Overlay 3D Debug:**
   - `/oxdebug on` (default radius `15.0m`, maksimal `40.0m`, menampilkan hingga **18** label `CreatePlayer3DTextLabel` terdekat hanya di layar Anda).
   - Warna label:
     - **Hijau:** `[BAWAAN]` / `[OVERRIDE]` aktif
     - **Kuning:** `[BELUM]` terdaftar di `ox_target`
     - **Biru:** `[NPC]` layanan bawaan (`world_actors`)
     - **Ungu:** `[CUSTOM]` aturan titik/NPC/model dari DB
     - **Merah:** `[NONAKTIF]`
   - Matikan dengan `/oxdebug off` (seluruh label & timer dibersihkan otomatis saat mati, disconnect, atau server exit).

2. **Inspeksi 1 Target di Depan Kamera:**
   - Arahkan kamera (atau tahan `ALT`) menghadap objek/bangunan/NPC, lalu ketik **`/oxinspect`**.
   - Jika klien mengirim hit terbaru dari **`CWorld::ProcessLineOfSight`**, `/oxinspect` menampilkan **Model ID presisi** termasuk untuk **bangunan statis GTA:SA**.
   - Usia sampel native maksimal **2.500 ms**. Jika sudah kedaluwarsa, gerakkan kamera sedikit sambil menahan ALT lalu ulangi. Jika tidak ada hit native segar, `/oxinspect` memindai objek dinamis streamer (`mapping.pwn`), NPC layanan, dan aturan kustom di depan kamera.
   - Klik tombol **Kelola** untuk langsung mengedit, memindahkan, atau menonaktifkan target tersebut.

3. **Menu Utama Interaktif:**
   - Ketik **`/oxtarget`** untuk membuka menu dialog SA-MP: cari aturan, inspeksi, daftar terdekat, daftar aturan, whitelist action key, tambah model/titik/NPC, toggle `/oxdebug`, reload DB, dan export JSON.

---

## 2. Daftar Lengkap Perintah (Admin Lv.5 / Owner)

### A. Perintah Inspeksi
| Perintah | Fungsi |
| :--- | :--- |
| `/oxdebug [on\|off\|radius]` | Nyalakan/matikan overlay 3D per-player (`5.0`–`40.0m`, maks `18` label terdekat). |
| `/oxnear [radius]` | Tampilkan objek dinamis, NPC, dan aturan kustom terdekat. Radius 2–50 m, default 15 m. |
| `/oxinspect` | Inspeksi 1 objek/bangunan/NPC/kendaraan tepat di depan arah pandang kamera (`Model ID`, `ID`, jarak, status). |
| `/oxlist [mode] [filter]` | Maksimal 15 hasil per pencarian, tanpa navigasi halaman (`mode`: `all`, `builtin`, `custom`, `override`, `disabled`, `model`, `npc`, `point`). |
| `/oxactions [kategori]` | Tampilkan daftar resmi **whitelist `action_key`** yang boleh dipakai. |
| `/oxtp <target_key>` | Teleport ke koordinat target (`custom:pt:*`, `custom:npc:*`, atau `builtin:ped:*`). |

### B. Perintah Manajemen & Edit Live (Tanpa Compile Ulang)
| Perintah | Contoh |
| :--- | :--- |
| `/oxtarget` | Buka menu utama dialog interaktif. |
| `/oxaddmodel <model_id\|v:model_id> <action_key> <radius> <label>` | `/oxaddmodel 1215 open_shop 3.5 Warung Sudut` |
| `/oxaddpoint <action_key> <radius> <label>` | `/oxaddpoint open_atm 3.5 ATM Khusus` |
| `/oxaddnpc <skin_id> <action_key> <radius> <label>` | `/oxaddnpc 171 open_rental 4.0 Sewa Cepat` |
| `/oxsetlabel <target_key> <label baru>` | `/oxsetlabel builtin:model:2942 Mesin ATM Baru` |
| `/oxsetradius <target_key> <1.0-10.0>` | `/oxsetradius builtin:model:2942 4.5` |
| `/oxsetoffset <target_key> <ox> <oy> <oz>` | Setiap sumbu ±5 m. Khusus titik, NPC, dan aturan DB bertipe `object` kustom karena tipe lain tidak memakai offset. |
| `/oxsetaction <target_key> <action_key> [param]` | `/oxsetaction custom:pt:1 open_shop` |
| `/oxseticon <target_key> <icon>` | `/oxseticon builtin:model:2942 bank` |
| `/oxmove <target_key>` | Pindahkan titik, NPC, atau koordinat aturan DB bertipe `object`. CLI tidak membuat aturan `object` dan perintah ini tidak memindahkan objek streamer di `mapping.pwn`. |
| `/oxtoggle <target_key>` | Aktifkan/nonaktifkan target tanpa menghapusnya. |
| `/oxreset <builtin_target_key>` | Hapus override DB untuk target bawaan agar kembali ke default Pawn. |
| `/oxdel <custom_target_key>` | Hapus aturan `custom:*` (ditolak untuk `builtin:*`). |
| `/oxreload` | Muat ulang cache DB `ox_target_rules` ke RAM & spawn ulang NPC kustom. |
| `/oxexport [json\|sql]` | Ekspor seluruh aturan tersimpan, aktif maupun nonaktif, ke `server/scriptfiles/oxtarget_export_<waktu>_<urutan>.json\|.sql`. Default JSON, menu hanya menawarkan JSON. |

---

Aksi entitas kendaraan hanya tersedia untuk aturan model kendaraan yang memakai kendaraan terpilih. Aksi yang membutuhkan pemain dan aksi properti tetap memakai konteks bawaan. `farm_harvest` memerlukan indeks slot tanaman. `craft_open` menerima indeks meja opsional.

## 3. Format `target_key` Stabil

- **`builtin:model:<modelId>`** — Override model objek bawaan (contoh: `builtin:model:2942` untuk ATM).
- **`builtin:ped:<skinId>`** — Override NPC/ped bawaan (contoh: `builtin:ped:171` untuk Rental).
- **`builtin:zone:<zoneCode>`** — Override zona non-fisik bawaan (contoh: `builtin:zone:1` Bank, `builtin:zone:59` Lumbung Tani).
- **`custom:model:<modelId>`** — Aturan model objek kustom.
- **`custom:veh:<modelId>`** — Opsi tambahan untuk model kendaraan `400`–`611` (tidak menghapus opsi kunci/pintu/bagasi bawaan).
- **`custom:pt:<seq>`** — Titik koordinat kustom.
- **`custom:npc:<seq>`** — NPC kustom (otomatis di-spawn sebagai dynamic actor saat aktif).

---

## 4. Daftar Ikon Offline yang Valid (`/oxseticon`)

Sinkron 1-ke-1 dengan `ICON_GLYPHS` pada `ui/src/pages/oxtarget/oxtarget.js`:
`person`, `cash`, `medical`, `heart`, `car`, `door`, `lock`, `trunk`, `bank`, `shop`, `docs`, `bag`, `wrench`, `badge`, `carry`, `music`, `default`.

---

## 5. Keterbatasan Teknis Objek Statis & Mapping

- **Objek Dinamis (`CreateDynamicObject` / `mapping.pwn`):** Terbaca penuh oleh `/oxdebug`, `/oxnear`, dan `/oxinspect` lengkap dengan `objectid`, `Model ID`, koordinat, VW, dan Interior.
- **Bangunan Default GTA:SA / `CreateObject` Statis:** Tidak terdaftar di slot streamer server. Gunakan **`/oxinspect`** sambil menahan **`ALT`** menghadap bangunan tersebut agar `client.dll` (`CWorld::ProcessLineOfSight`) mengirimkan **`Model ID`** yang tepat, lalu daftarkan lewat `/oxaddmodel` atau `/oxaddpoint`.
- **Job aktif** mencakup Penambang #1, Tukang Kayu #2, Supir Bus #3, Petani #10, dan Kurir Paket. Bus mulai/batal via `/mulaibus` dan `/batalbus`. Whitelist job ox_target memuat aksi tambang, kayu, tani, dan kurir. Ke-14 job yang dihapus tetap nonaktif.
- **Perilaku Default:** Selama tabel `ox_target_rules` kosong, seluruh **72 model** dan **6 NPC layanan** bawaan berjalan **100% identik** tanpa perubahan.
- **Audit Perubahan:** Setiap perintah tambah, ubah, toggle, reset, hapus, dan reload dicatat ke tabel **`ox_target_audit`** (`before_summary` & `after_summary`).

> Hasil ekspor diabaikan Git. JSON menyimpan `created_at` dan `updated_at` sebagai detik Unix. SQL memuat semua kolom dan ID asli untuk pemulihan ke tabel kosong. Uji impor di database sementara.
