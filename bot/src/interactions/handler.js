import { commandMap } from '../commands/index.js';
import { logger } from '../utils/logger.js';

export async function handleInteraction(interaction, ctx) {
  try {
    if (interaction.isChatInputCommand()) {
      const cmd = commandMap.get(interaction.commandName);
      if (!cmd) return;
      await cmd.execute(interaction, ctx);
      return;
    }
    if (interaction.isButton() || interaction.isModalSubmit()) {
      await interaction.reply({ content: "Gunakan Login Discord di Launcher EVOSTATE.", ephemeral: true });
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
