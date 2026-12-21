import { REST, Routes } from 'discord.js';
import { loadConfig } from './config/env.js';
import { commands } from './commands/index.js';
import { logger } from './utils/logger.js';

async function main() {
  const config = loadConfig();
  if (!config.discord.token || !config.discord.clientId) {
    throw new Error('DISCORD_TOKEN dan DISCORD_CLIENT_ID wajib diisi di .env untuk registrasi slash command.');
  }

  const body = commands.map((c) => c.data.toJSON());
  const rest = new REST({ version: '10' }).setToken(config.discord.token);

  if (config.discord.guildId) {
    logger.info('Deploy', `Mendaftarkan ${body.length} slash command ke Guild ${config.discord.guildId}...`);
    await rest.put(Routes.applicationGuildCommands(config.discord.clientId, config.discord.guildId), { body });
    logger.info('Deploy', 'Registrasi slash command Guild selesai.');
  } else {
    logger.info('Deploy', `Mendaftarkan ${body.length} slash command secara Global...`);
    await rest.put(Routes.applicationCommands(config.discord.clientId), { body });
    logger.info('Deploy', 'Registrasi slash command Global selesai.');
  }
}

main().catch((err) => {
  logger.error('Deploy', 'Gagal mendaftarkan slash command', err);
  process.exit(1);
});
