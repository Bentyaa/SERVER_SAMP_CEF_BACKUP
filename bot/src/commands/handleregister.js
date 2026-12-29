import {
  ActionRowBuilder,
  ButtonBuilder,
  ButtonStyle,
  EmbedBuilder,
  SlashCommandBuilder,
} from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const handleregisterCommand = {
  data: new SlashCommandBuilder()
    .setName('handleregister')
    .setDescription('[Staff] Kirim Panel Registrasi & Pengelolaan UCP EVOSTATE Roleplay'),

  async execute(interaction, { config }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff EVOSTATE Roleplay.', ephemeral: true });
      return;
    }

    const embed = new EmbedBuilder()
      .setTitle('Panel UCP — EVOSTATE Roleplay')
      .setColor(0xf0c850)
      .setDescription(
        [
          'Selamat datang di **EVOSTATE Roleplay** (`SA-MP 0.3.DL-R1 + CEF`).',
          'Gunakan tombol di bawah ini untuk mendaftar atau mengelola akun UCP Anda:',
          '',
          '• **Daftar UCP** — Daftarkan akun UCP baru dan dapatkan kode verifikasi 6 digit via DM.',
          '• **Cek UCP / Kirim Ulang Kode** — Lihat status UCP atau kirim ulang kode aktivasi.',
          '• **Reset Sandi** — Buat kode reset sandi sementara (berlaku 15 menit) tanpa menghapus sandi lama sampai dipakai.',
          '• **Ambil Role Warga** — Klaim role warga setelah akun UCP terdaftar.',
        ].join('\n')
      )
      .setFooter({ text: `Server: ${config.samp.host}:${config.samp.port}` });

    const row = new ActionRowBuilder().addComponents(
      new ButtonBuilder().setCustomId('ucp_register').setLabel('Daftar UCP').setStyle(ButtonStyle.Primary),
      new ButtonBuilder().setCustomId('ucp_check').setLabel('Cek / Kirim Kode').setStyle(ButtonStyle.Secondary),
      new ButtonBuilder().setCustomId('ucp_reset').setLabel('Reset Sandi').setStyle(ButtonStyle.Danger),
      new ButtonBuilder().setCustomId('ucp_role').setLabel('Ambil Role Warga').setStyle(ButtonStyle.Success)
    );

    await interaction.reply({ embeds: [embed], components: [row] });
  },
};
