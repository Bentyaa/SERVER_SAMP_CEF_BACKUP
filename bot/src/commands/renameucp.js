import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const renameucpCommand = {
  data: new SlashCommandBuilder()
    .setName('renameucp')
    .setDescription('[Staff] Ubah username UCP saat seluruh karakter sedang OFFLINE')
    .addStringOption((o) => o.setName('lama').setDescription('Username UCP lama').setRequired(true))
    .addStringOption((o) => o.setName('baru').setDescription('Username UCP baru (3-24 karakter)').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminRenameUcp({
      oldUsername: interaction.options.getString('lama', true),
      newUsername: interaction.options.getString('baru', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`UCP berhasil diubah: **${res.oldUsername}** -> **${res.newUsername}**.`);
  },
};
