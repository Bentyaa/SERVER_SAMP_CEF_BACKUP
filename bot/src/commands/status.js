import { EmbedBuilder, SlashCommandBuilder } from 'discord.js';
import { querySampServer } from '../services/sampQuery.js';

export const statusCommand = {
  data: new SlashCommandBuilder()
    .setName('status')
    .setDescription('Menampilkan status live server Kota Impian Roleplay'),

  async execute(interaction, { config }) {
    await interaction.deferReply({ ephemeral: false });
    const info = await querySampServer(config.samp.host, config.samp.port);
    const embed = new EmbedBuilder()
      .setTitle('Status Server — Kota Impian Roleplay')
      .setColor(info.online ? 0x22c55e : 0xef4444)
      .addFields(
        { name: 'Alamat', value: `\`${config.samp.host}:${config.samp.port}\``, inline: true },
        { name: 'Status', value: info.online ? (info.passworded ? 'Maintenance (Terkunci)' : 'Online') : 'Offline', inline: true },
        { name: 'Pemain', value: info.online ? `${info.players} / ${info.maxPlayers}` : '0 / 0', inline: true },
        { name: 'Gamemode', value: info.gamemode || '-', inline: true },
        { name: 'Bahasa', value: info.language || 'Indonesia', inline: true }
      )
      .setTimestamp();

    await interaction.editReply({ embeds: [embed] });
  },
};
