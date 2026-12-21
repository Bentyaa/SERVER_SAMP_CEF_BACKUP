import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const removeicCommand = {
  data: new SlashCommandBuilder()
    .setName('removeic')
    .setDescription('[Staff] Hapus karakter OFFLINE (ditolak bila online atau punya ledger bank)')
    .addStringOption((o) => o.setName('karakter').setDescription('Nama karakter (Firstname_Lastname)').setRequired(true))
    .addStringOption((o) => o.setName('alasan').setDescription('Alasan penghapusan').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminRemoveCharacter({
      charName: interaction.options.getString('karakter', true),
      reason: interaction.options.getString('alasan', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`Karakter **${res.charName}** telah dihapus dan dicatat di \`audit_logs\`.`);
  },
};
