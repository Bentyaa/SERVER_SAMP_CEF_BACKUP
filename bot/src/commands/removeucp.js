import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const removeucpCommand = {
  data: new SlashCommandBuilder()
    .setName('removeucp')
    .setDescription('[Staff] Hapus akun UCP kosong & OFFLINE (ditolak bila ada karakter/riwayat ban)')
    .addStringOption((o) => o.setName('ucp').setDescription('Username UCP').setRequired(true))
    .addStringOption((o) => o.setName('alasan').setDescription('Alasan penghapusan').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminRemoveUcp({
      username: interaction.options.getString('ucp', true),
      reason: interaction.options.getString('alasan', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`UCP **${res.username}** telah dihapus dan dicatat di \`audit_logs\`.`);
  },
};
