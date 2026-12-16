import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';

export const setnumberCommand = {
  data: new SlashCommandBuilder()
    .setName('setnumber')
    .setDescription('[Staff] Ubah nomor HP karakter OFFLINE')
    .addStringOption((o) => o.setName('karakter').setDescription('Nama karakter (Firstname_Lastname)').setRequired(true))
    .addStringOption((o) => o.setName('nomor').setDescription('Nomor HP baru (4-14 digit)').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminSetPhoneNumber({
      charName: interaction.options.getString('karakter', true),
      phoneNumber: interaction.options.getString('nomor', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(`Nomor HP **${res.charName}** diperbarui: \`${res.before}\` -> \`${res.after}\`.`);
  },
};
