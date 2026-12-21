import { EmbedBuilder, SlashCommandBuilder } from 'discord.js';
import { formatMoney } from '../utils/validators.js';

export const ucpCommand = {
  data: new SlashCommandBuilder()
    .setName('ucp')
    .setDescription('Melihat informasi akun UCP dan karakter milik Anda'),

  async execute(interaction, { repo }) {
    await interaction.deferReply({ ephemeral: true });
    const data = await repo.findUcpByDiscordId(interaction.user.id);
    if (!data) {
      await interaction.editReply('Akun Discord Anda belum tertaut dengan UCP mana pun. Gunakan tombol **Daftar UCP** di panel registrasi.');
      return;
    }

    const { user, characters } = data;
    const charLines =
      characters.length === 0
        ? 'Belum ada karakter dibuat di dalam game.'
        : characters
            .map(
              (c, idx) =>
                `${idx + 1}. **${c.name}** (Lv.${c.level}) — Tunai ${formatMoney(c.cash)} | Bank ${formatMoney(c.bank)} | Rek \`${c.bank_account || '-'}\` | HP \`${c.phone_number || '-'}\` | ${c.is_online ? '🟢 Online' : '⚫ Offline'}`
            )
            .join('\n');

    const embed = new EmbedBuilder()
      .setTitle(`Info UCP — ${user.username}`)
      .setColor(0x38bdf8)
      .addFields(
        { name: 'Status Verifikasi', value: user.discord_verified ? 'Terverifikasi' : 'Menunggu Aktivasi In-Game', inline: true },
        { name: 'Slot Karakter', value: `${characters.length} / ${user.max_chars}`, inline: true },
        { name: 'Daftar Karakter', value: charLines }
      )
      .setTimestamp();

    await interaction.editReply({ embeds: [embed] });
  },
};
