# Panduan Lengkap Fitur Menu In-Game txAdmin (`/tx`)

Menu In-Game **txAdmin** adalah antarmuka cepat yang memungkinkan admin dan moderator mengelola pemain, kendaraan, serta kondisi server secara langsung dari dalam game FiveM tanpa harus berpindah ke panel web.

Untuk membuka menu ini, ketik perintah `/tx` di kolom *chat* atau tekan tombol *keybind* yang telah diatur pada pengaturan **Settings > Key Bindings > FiveM** di dalam game.

---

## 1. Tab Main (Kontrol Utama)

Tab **Main** berisi fitur-fitur operasional harian untuk karakter admin, kendaraan, teleportasi, dan pengumuman server.

### A. Player Mode (Mode Karakter)
Mengubah status atau kemampuan karakter admin secara instan:
*   **Normal:** Mengembalikan karakter ke kondisi normal (mematikan mode *NoClip*, *God Mode*, atau *Super Jump*).
*   **NoClip:** Memungkinkan admin terbang menembus dinding dan objek, sekaligus membuat karakter tidak terlihat (*invisible*) oleh pemain lain untuk keperluan pemantauan (*spectating* secara bebas).
*   **God Mode:** Membuat karakter kebal dari segala bentuk *damage* (tembakan, ledakan, jatuh, tenggelam, dll.).
*   **Super Jump:** Meningkatkan tinggi lompatan dan kecepatan lari karakter secara drastis.

### B. Teleport
Memindahkan posisi karakter dengan cepat:
*   **Teleport to Waypoint:** Berpindah langsung ke titik penanda (*waypoint*) yang dipasang di peta (*map*).
*   **Teleport to Coords:** Berpindah ke koordinat spesifik (`X, Y, Z`) yang dimasukkan secara manual.
*   **Teleport Back:** Kembali ke lokasi terakhir sebelum admin melakukan teleportasi.

### C. Vehicle (Manajemen Kendaraan)
*   **Spawn Vehicle:** Memunculkan kendaraan berdasarkan nama modelnya (contoh: `adder`, `sultanrs`, `police`).
*   **Fix Vehicle:** Memperbaiki seluruh kerusakan fisik dan mesin kendaraan yang sedang dikendarai secara instan.
*   **Delete Vehicle:** Menghapus kendaraan yang sedang dikendarai atau kendaraan terdekat di depan admin.
*   **Boost Vehicle:** Memberikan dorongan kecepatan tambahan pada kendaraan yang sedang digunakan.

### D. Heal (Pemulihan)
*   **Heal Self:** Memulihkan darah (*health*) dan membersihkan luka pada karakter admin sendiri.
*   **Heal All Players:** Memulihkan darah seluruh pemain yang sedang *online* di dalam server secara bersamaan.

### E. Server & World Tools
*   **Send Announcement:** Mengirimkan pesan pengumuman (*broadcast*) yang muncul di layar seluruh pemain di dalam server.
*   **Clear Area:** Menghapus entitas (kendaraan kosong, NPC/ped, atau objek *prop*) dalam radius tertentu di sekitar posisi admin untuk mengatasi *lag* atau *trolling*.
*   **Toggle Player IDs:** Menampilkan atau menyembunyikan informasi melayang (Server ID, nama pemain, dan status) di atas kepala pemain di sekitar admin.
*   **Copy Coords:** Menyalin koordinat karakter saat ini (format `vec3` atau `vec4` beserta arah *heading*) langsung ke *clipboard* untuk keperluan *development* atau pemasangan *script*.

---

## 2. Tab Players (Manajemen Pemain)

Tab **Players** menampilkan daftar seluruh pemain yang sedang aktif di dalam server. Menu ini dilengkapi fitur **Search** (pencarian berdasarkan nama atau ID) serta **Sort** (urutkan berdasarkan ID, Nama, Jarak terdekat, atau *Playtime*).

Ketika Anda memilih salah satu pemain, akan muncul beberapa sub-tab aksi:

### A. Actions (Aksi Cepat)
*   **Go To:** Teleportasi karakter admin langsung ke lokasi pemain tersebut.
*   **Bring:** Menarik/memindahkan pemain tersebut langsung ke lokasi admin.
*   **Spectate:** Memantau layar dan pergerakan pemain secara diam-diam tanpa diketahui oleh pemain yang bersangkutan.
*   **Freeze / Unfreeze:** Membekukan pergerakan pemain (dan kendaraannya) agar tidak bisa bergerak, atau melepaskannya kembali.
*   **Heal:** Memulihkan darah pemain tersebut.
*   **DM (Direct Message):** Mengirim pesan pribadi langsung ke layar pemain tersebut.
*   **Warn:** Memberikan peringatan resmi (*warning*) yang tampil penuh di layar pemain beserta alasannya (otomatis tercatat di riwayat database txAdmin).
*   **Kick:** Mengeluarkan pemain dari server secara paksa beserta pesan alasannya.

### B. Info
Menampilkan ringkasan profil pemain, meliputi:
*   Total waktu bermain (*Playtime*) dan durasi sesi saat ini.
*   Tanggal pertama kali bergabung (*Join Date*).
*   **Player Notes:** Catatan internal khusus admin mengenai pemain tersebut.

### C. IDs
Menampilkan seluruh *identifier* unik milik pemain (seperti `license`, `discord`, `steam`, `fivem`, dan `xbl`) yang dapat disalin dengan mudah untuk keperluan pelaporan atau *whitelist*.

### D. History
Menampilkan seluruh riwayat pelanggaran (*Warn* dan *Ban*) yang pernah diterima pemain tersebut sebelumnya.

### E. Ban
Formulir untuk memblokir pemain secara langsung dari dalam game dengan opsi:
*   **Reason:** Alasan pemblokiran.
*   **Duration:** Pilihan durasi (2 jam, 8 jam, 1 hari, 2 hari, 1 minggu, 2 minggu, *Permanent*, atau durasi kustom).

---

## 3. Kontrol Navigasi & Keybind Umum

Secara bawaan, navigasi menu `/tx` menggunakan tombol keyboard berikut:

| Tombol | Fungsi |
| :--- | :--- |
| **Panah Atas / Bawah** | Berpindah antar opsi menu |
| **Panah Kiri / Kanan** | Mengubah nilai pilihan (seperti Mode Karakter atau Radius) |
| **Enter** | Memilih atau mengeksekusi opsi |
| **Tab** | Berpindah antar tab (**Main** / **Players**) |
| **Backspace / Esc** | Kembali ke menu sebelumnya atau menutup menu |

> **Catatan:** Anda juga dapat mengatur *shortcut keybind* khusus di pengaturan FiveM untuk aksi cepat tanpa perlu membuka menu utama, seperti tombol instan untuk **Toggle NoClip**, **Toggle Player IDs**, dan **Open txAdmin Menu**.

---

## Catatan Hak Akses (Permissions)
Tidak semua fitur di atas akan muncul untuk setiap staf. Ketersediaan tombol di menu `/tx` bergantung pada hak akses (*permissions*) yang diberikan kepada akun admin masing-masing melalui menu **Admin Manager** di Panel Web txAdmin.