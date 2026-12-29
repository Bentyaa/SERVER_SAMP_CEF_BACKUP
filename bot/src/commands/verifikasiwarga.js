import {
  ActionRowBuilder,
  ButtonBuilder,
  ButtonStyle,
  EmbedBuilder,
  SlashCommandBuilder,
} from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const verifikasiwargaCommand = {
  data: new SlashCommandBuilder()
    .setName('verifikasiwarga')
    .setDescription('[Staff] Kirim panel tombol Verifikasi Role Warga'),

  async execute(interaction, { config }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff EVOSTATE Roleplay.', ephemeral: true });
      return;
    }

    const embed = new EmbedBuilder()
      .setTitle('Verifikasi Warga — EVOSTATE Roleplay')
      .setColor(0x22c55e)
      .setDescription('Tekan tombol di bawah untuk mendapatkan role **Warga** dan mengakses kanal komunitas EVOSTATE Roleplay.');

    const row = new ActionRowBuilder().addComponents(
      new ButtonBuilder().setCustomId('verif_warga').setLabel('Verifikasi Warga').setStyle(ButtonStyle.Success)
    );

    await interaction.reply({ embeds: [embed], components: [row] });
  },
};
