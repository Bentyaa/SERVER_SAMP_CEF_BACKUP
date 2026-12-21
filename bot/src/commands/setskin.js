import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const setskinCommand = {
  data: new SlashCommandBuilder()
    .setName('setskin')
    .setDescription('[Staff] Ubah ID skin karakter OFFLINE')
    .addStringOption((o) => o.setName('karakter').setDescription('Nama karakter (Firstname_Lastname)').setRequired(true))
    .addIntegerOption((o) => o.setName('skin').setDescription('ID Skin (0-311, bukan 74)').setRequired(true).setMinValue(0).setMaxValue(311)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminSetSkin({
      charName: interaction.options.getString('karakter', true),
      skinId: interaction.options.getInteger('skin', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`Skin **${res.charName}** diperbarui: \`${res.before}\` -> \`${res.after}\`.`);
  },
};
