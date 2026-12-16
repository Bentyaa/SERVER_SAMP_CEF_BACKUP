import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const setbanknumberCommand = {
  data: new SlashCommandBuilder()
    .setName('setbanknumber')
    .setDescription('[Staff] Ubah nomor rekening 8 digit karakter OFFLINE')
    .addStringOption((o) => o.setName('karakter').setDescription('Nama karakter (Firstname_Lastname)').setRequired(true))
    .addStringOption((o) => o.setName('rekening').setDescription('Nomor rekening baru (tepat 8 digit)').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminSetBankAccount({
      charName: interaction.options.getString('karakter', true),
      bankAccount: interaction.options.getString('rekening', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`Nomor rekening **${res.charName}** diperbarui: \`${res.before}\` -> \`${res.after}\`.`);
  },
};
