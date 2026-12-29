import { ActivityType } from 'discord.js';
import { querySampServer } from './sampQuery.js';
import { logger } from '../utils/logger.js';

export function startStatusWorker(client, sampConfig) {
  let stopped = false;

  const tick = async () => {
    if (stopped || !client.user) return;
    try {
      const info = await querySampServer(sampConfig.host, sampConfig.port);
      if (!info.online) {
        client.user.setPresence({
          status: 'dnd',
          activities: [{ name: 'Server Offline | EVOSTATE Roleplay', type: ActivityType.Watching }],
        });
      } else if (info.passworded) {
        client.user.setPresence({
          status: 'idle',
          activities: [{ name: 'Maintenance | EVOSTATE Roleplay', type: ActivityType.Watching }],
        });
      } else {
        client.user.setPresence({
          status: info.players > 0 ? 'online' : 'idle',
          activities: [
            {
              name: `${info.players}/${info.maxPlayers} Warga | EVOSTATE Roleplay`,
              type: ActivityType.Playing,
            },
          ],
        });
      }
    } catch (err) {
      logger.warn('StatusWorker', 'Gagal memperbarui presence SA-MP', err);
    }
  };

  tick();
  const timer = setInterval(tick, sampConfig.pollIntervalMs);
  return () => {
    stopped = true;
    clearInterval(timer);
  };
}
