import {
  ActionRowBuilder,
  ModalBuilder,
  TextInputBuilder,
  TextInputStyle,
} from 'discord.js';
import { commandMap } from '../commands/index.js';
import { logger } from '../utils/logger.js';

async function assignCitizenRole(interaction, citizenRoleId) {
  if (!citizenRoleId) {
    return { ok: false, reason: 'CITIZEN_ROLE_ID belum dikonfigurasi di .env.' };
  }
  const member = interaction.member;
  if (!member?.roles?.add) {
    return { ok: false, reason: 'Tidak bisa mengakses role member di konteks ini.' };
  }
  if (member.roles.cache?.has(citizenRoleId)) {
    return { ok: true, alreadyHad: true };
  }
  await member.roles.add(citizenRoleId, 'Verifikasi Warga Kota Impian RP');
  return { ok: true, alreadyHad: false };
}

async function handleButton(interaction, ctx) {
  const { config, repo } = ctx;
  const id = interaction.customId;

  if (id === 'ucp_register') {
    const modal = new ModalBuilder()
      .setCustomId('modal_ucp_register')
      .setTitle('Daftar Akun UCP — Kota Impian RP');

    const usernameInput = new TextInputBuilder()
      .setCustomId('ucp_username')
      .setLabel('Username UCP (3-24 huruf/angka/_)')
      .setPlaceholder('contoh: Budi_Santoso')
      .setStyle(TextInputStyle.Short)
      .setMinLength(3)
      .setMaxLength(24)
      .setRequired(true);

    modal.addComponents(new ActionRowBuilder().addComponents(usernameInput));
    await interaction.showModal(modal);
    return;
  }

  if (id === 'ucp_check') {
    await interaction.deferReply({ ephemeral: true });
    const res = await repo.resendVerifyCode({ discordId: interaction.user.id });
    if (!res.ok) {
      await interaction.editReply(res.error);
      return;
    }
    if (res.alreadyVerified) {
      await interaction.editReply(`Akun UCP **${res.username}** sudah terverifikasi. Gunakan perintah \`/ucp\` untuk melihat daftar karakter.`);
      return;
    }
    let dmOk = true;
    try {
      await interaction.user.send(
        `Halo **${res.username}**! Kode verifikasi UCP Kota Impian RP Anda: \`${res.verifyCode}\`.\nGunakan kode ini saat aktivasi akun di dalam game.`
      );
    } catch {
      dmOk = false;
    }
    await interaction.editReply(
      dmOk
        ? `Kode verifikasi untuk UCP **${res.username}** telah dikirim ulang ke DM Discord Anda.`
        : `UCP: **${res.username}** | Kode Verifikasi: \`${res.verifyCode}\` (DM Anda tertutup, harap jaga kerahasiaan kode ini).`
    );
    return;
  }

  if (id === 'ucp_reset') {
    await interaction.deferReply({ ephemeral: true });
    const res = await repo.requestPasswordReset({ discordId: interaction.user.id });
    if (!res.ok) {
      await interaction.editReply(res.error);
      return;
    }
    let dmOk = true;
    try {
      await interaction.user.send(
        `Permintaan Reset Sandi UCP **${res.username}** (Kota Impian RP).\nKode Reset: \`${res.resetCode}\` (berlaku **${res.expiresMinutes} menit**).\nSandi lama Anda tetap aktif hingga kode ini digunakan di dalam game.`
      );
    } catch {
      dmOk = false;
    }
    await interaction.editReply(
      dmOk
        ? `Kode reset sandi untuk UCP **${res.username}** telah dikirim via DM (berlaku ${res.expiresMinutes} menit).`
        : `Kode reset sandi UCP **${res.username}**: \`${res.resetCode}\` (berlaku ${res.expiresMinutes} menit; DM Anda tertutup).`
    );
    return;
  }

  if (id === 'ucp_role') {
    await interaction.deferReply({ ephemeral: true });
    const data = await repo.findUcpByDiscordId(interaction.user.id);
    if (!data) {
      await interaction.editReply('Anda harus mendaftar UCP terlebih dahulu sebelum mengambil Role Warga.');
      return;
    }
    const roleRes = await assignCitizenRole(interaction, config.discord.citizenRoleId);
    if (!roleRes.ok) {
      await interaction.editReply(`Gagal memberikan role: ${roleRes.reason}`);
      return;
    }
    await interaction.editReply(
      roleRes.alreadyHad
        ? `Anda sudah memiliki Role Warga (UCP: **${data.user.username}**).`
        : `Role Warga berhasil diberikan untuk UCP **${data.user.username}**!`
    );
    return;
  }

  if (id === 'verif_warga') {
    await interaction.deferReply({ ephemeral: true });
    const roleRes = await assignCitizenRole(interaction, config.discord.citizenRoleId);
    if (!roleRes.ok) {
      await interaction.editReply(`Gagal verifikasi: ${roleRes.reason}`);
      return;
    }
    await interaction.editReply(
      roleRes.alreadyHad ? 'Anda sudah terverifikasi sebagai Warga Kota Impian RP.' : 'Verifikasi berhasil! Selamat datang di Kota Impian RP.'
    );
  }
}

async function handleModal(interaction, ctx) {
  const { config, repo } = ctx;
  if (interaction.customId !== 'modal_ucp_register') return;

  await interaction.deferReply({ ephemeral: true });
  const username = interaction.fields.getTextInputValue('ucp_username');
  const res = await repo.registerUcp({ discordId: interaction.user.id, username });
  if (!res.ok) {
    await interaction.editReply(`Pendaftaran ditolak: ${res.error}`);
    return;
  }

  let dmOk = true;
  try {
    await interaction.user.send(
      [
        `Selamat datang di **Kota Impian Roleplay**!`,
        `• Username UCP: **${res.username}**`,
        `• Kode Verifikasi: \`${res.verifyCode}\``,
        `• Alamat Server: \`${config.samp.host}:${config.samp.port}\``,
        '',
        'Simpan kode ini untuk aktivasi akun di dalam game.',
      ].join('\n')
    );
  } catch {
    dmOk = false;
  }

  if (config.discord.citizenRoleId) {
    try {
      await assignCitizenRole(interaction, config.discord.citizenRoleId);
    } catch {
      // Role opsional saat register, tidak menggagalkan registrasi UCP
    }
  }

  await interaction.editReply(
    dmOk
      ? `UCP **${res.username}** berhasil didaftarkan! Kode verifikasi 6 digit sudah dikirim ke DM Discord Anda.`
      : `UCP **${res.username}** berhasil didaftarkan! Kode verifikasi Anda: \`${res.verifyCode}\` (DM tertutup — simpan kode ini baik-baik).`
  );
}

export async function handleInteraction(interaction, ctx) {
  try {
    if (interaction.isChatInputCommand()) {
      const cmd = commandMap.get(interaction.commandName);
      if (!cmd) return;
      await cmd.execute(interaction, ctx);
      return;
    }
    if (interaction.isButton()) {
      await handleButton(interaction, ctx);
      return;
    }
    if (interaction.isModalSubmit()) {
      await handleModal(interaction, ctx);
    }
  } catch (err) {
    logger.error('Interaction', `Error memproses interaksi (${interaction.id})`, err);
    const msg = 'Terjadi kesalahan internal saat memproses permintaan Anda. Silakan coba lagi.';
    try {
      if (interaction.deferred || interaction.replied) {
        await interaction.editReply(msg);
      } else {
        await interaction.reply({ content: msg, ephemeral: true });
      }
    } catch {
      // ignore follow-up error
    }
  }
}
