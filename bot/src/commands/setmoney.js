import { SlashCommandBuilder } from 'discord.js';
import { isStaffMember } from '../utils/permissions.js';
import { formatMoney } from '../utils/validators.js';

export const setmoneyCommand = {
  data: new SlashCommandBuilder()
    .setName('setmoney')
    .setDescription('[Staff] Ubah saldo tunai/bank karakter OFFLINE (tercatat di ledger & audit)')
    .addStringOption((o) => o.setName('karakter').setDescription('Nama karakter (Firstname_Lastname)').setRequired(true))
    .addStringOption((o) =>
      o
        .setName('dompet')
        .setDescription('Pilih dompet')
        .setRequired(true)
        .addChoices({ name: 'Tunai (Cash)', value: 'cash' }, { name: 'Bank', value: 'bank' })
    )
    .addIntegerOption((o) => o.setName('nominal').setDescription('Saldo akhir (0..1000000000)').setRequired(true).setMinValue(0))
    .addStringOption((o) => o.setName('alasan').setDescription('Alasan penyesuaian').setRequired(true)),

  async execute(interaction, { config, repo }) {
    if (!isStaffMember(interaction.member, config.discord.staffRoleIds)) {
      await interaction.reply({ content: 'Perintah ini khusus Staff.', ephemeral: true });
      return;
    }
    await interaction.deferReply({ ephemeral: true });

    const res = await repo.adminSetMoney({
      charName: interaction.options.getString('karakter', true),
      wallet: interaction.options.getString('dompet', true),
      amount: interaction.options.getInteger('nominal', true),
      reason: interaction.options.getString('alasan', true),
      staffTag: interaction.user.tag,
    });

    if (!res.ok) {
      await interaction.editReply(`Gagal: ${res.error}`);
      return;
    }
    await interaction.editReply(
      `Berhasil mengubah **${res.wallet}** milik **${res.charName}**: ${formatMoney(res.before)} -> **${formatMoney(res.after)}** (tercatat di \`bank_transactions\` & \`audit_logs\`).`
    );
  },
};
