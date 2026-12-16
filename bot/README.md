# EVOSTATE ROLEPLAY

Mode status berjalan dengan Node.js 22 LTS dan discord.js v14. Dari folder bot, gunakan `npm ci --omit=dev` pada instalasi baru. Isi `DISCORD_TOKEN` di `.env` dan jalankan `npm start` atau gunakan unit systemd evostate-bot di Azure. Jangan kirim token melalui chat.

Undang aplikasi dengan scope bot dan applications.commands. Sediakan satu kanal teks #server-status dengan izin View Channel, Read Message History, Send Messages dan Embed Links. STATUS_CHANNEL_ID opsional membatasi bot ke satu kanal dan guild. Tanpa ID, bot mencari nama kanal di setiap guild. Perintah /status, /ip, /players dan /ping didaftarkan otomatis per guild. Mode status tidak memerlukan database.

Kueri UDP mencoba 127.0.0.1:7022 lalu play.novastate.my.id:7022 (Azure 70.153.25.19:7022). Setiap 30 detik bot mengedit pesan miliknya. Simpan file .status-<channel>.id di direktori bot. Jika hilang, bot mencari penanda pada riwayat. Gunakan satu proses per token.

Di Azure, DISCORD_GUILD_ID dan STATUS_CHANNEL_ID membatasi mode status ke guild dan kanal EVOSTATE. src/index.js menjalankan src/gateway.js dan mencoba kembali setelah 5 detik hingga 5 menit jika proses Gateway keluar. Setelah reboot, periksa unit dengan `systemctl status evostate-bot`. Jangan menjalankan deploy-commands untuk mode status karena skrip tersebut mengganti daftar perintah dengan perintah UCP.

## Mode lama Kota Impian Roleplay — Bot Discord UCP v2

Bot Discord berbasis **Node.js ESM (`discord.js` v14)** dan **`mysql2/promise`** dengan 100% *parameterized queries* (`?`), proteksi anti-*data race* (`characters.is_online = 0`), pencatatan `audit_logs` & `bank_transactions`, *live presence* via SA-MP UDP Query, serta *worker* asinkron `discord_log_queue`.

## Instalasi & Konfigurasi
1. Masuk ke folder `bot/` dan pasang dependensi:
   ```bash
   cd bot
   npm install
   ```
2. Salin `.env.example` menjadi `.env` lalu isi kredensial (jangan pernah commit `.env`!):
   ```bash
   cp .env.example .env
   ```
3. Daftarkan 11 slash commands ke Discord:
   ```bash
   npm run deploy-commands
   ```
4. Jalankan bot:
   ```bash
   npm run ucp
   ```

## Daftar Slash Commands (11)
- Publik: `/status`, `/ucp`
- Panel Staff: `/handleregister` (4 tombol: Daftar UCP, Cek/Kirim Kode, Reset Sandi, Ambil Role Warga), `/verifikasiwarga`
- Admin DB Offline (`is_online = 0` wajib): `/setmoney`, `/setskin`, `/setnumber`, `/setbanknumber`, `/renameucp`, `/removeic`, `/removeucp`

## Verifikasi Otomatis
```bash
npm run check
npm test
```
