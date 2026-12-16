import { Client, Events, GatewayIntentBits } from 'discord.js';
import { assertRuntimeConfig, loadConfig } from './config/env.js';
import { createDbPool, verifyDbConnection } from './db/pool.js';
import { createRepository } from './db/queries.js';
import { handleInteraction } from './interactions/handler.js';
import { startStatusWorker } from './services/statusWorker.js';
import { startLogQueueWorker } from './services/logQueueWorker.js';
import { logger } from './utils/logger.js';

async function main() {
  const config = loadConfig();
  assertRuntimeConfig(config);

  const pool = createDbPool(config.db);
  await verifyDbConnection(pool);
  const repo = createRepository(pool);

  const client = new Client({
    intents: [GatewayIntentBits.Guilds],
  });

  let stopStatus = () => {};
  let stopLogWorker = () => {};

  client.once(Events.ClientReady, (readyClient) => {
    logger.info('Bot', `Login sebagai ${readyClient.user.tag} (${readyClient.guilds.cache.size} server).`);
    stopStatus = startStatusWorker(readyClient, config.samp);
    stopLogWorker = startLogQueueWorker(readyClient, repo, config.logWorker);
  });

  client.on(Events.InteractionCreate, (interaction) => {
    void handleInteraction(interaction, { config, repo, client });
  });

  let shuttingDown = false;
  const shutdown = async (signal) => {
    if (shuttingDown) return;
    shuttingDown = true;
    logger.info('Bot', `Menerima sinyal ${signal}, menutup worker & koneksi DB...`);
    stopStatus();
    stopLogWorker();
    try {
      client.destroy();
    } catch {
      // ignore
    }
    try {
      await pool.end();
    } catch (err) {
      logger.warn('DB', 'Error menutup pool MySQL', err);
    }
    process.exit(0);
  };

  process.on('SIGINT', () => void shutdown('SIGINT'));
  process.on('SIGTERM', () => void shutdown('SIGTERM'));

  await client.login(config.discord.token);
}

main().catch((err) => {
  logger.error('Bot', 'Gagal menjalankan Bot Discord v2', err);
  process.exit(1);
});
