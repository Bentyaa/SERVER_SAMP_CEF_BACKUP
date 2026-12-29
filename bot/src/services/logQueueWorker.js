import { EmbedBuilder } from 'discord.js';
import { logger } from '../utils/logger.js';

export function parseColorInt(hex) {
  const clean = String(hex || '#38BDF8').replace(/^#/, '');
  const n = Number.parseInt(clean, 16);
  return Number.isFinite(n) ? n : 0x38bdf8;
}

export async function processLogQueueOnce(client, repo, logConfig) {
  const rows = await repo.fetchPendingLogQueue(logConfig.batchSize);
  let sentCount = 0;

  for (const row of rows) {
    const channelId = logConfig.channels[row.channel_key] || logConfig.channels.default;
    if (!channelId) {
      await repo.markLogAttemptFailed(row.id, row.attempts, `Channel tidak dikonfigurasi untuk key '${row.channel_key}'`);
      continue;
    }

    try {
      const channel = await client.channels.fetch(channelId);
      if (!channel || !channel.isTextBased()) {
        await repo.markLogAttemptFailed(row.id, row.attempts, `Channel ${channelId} bukan text channel`);
        continue;
      }

      const embed = new EmbedBuilder()
        .setTitle(String(row.title || 'EVOSTATE Log').slice(0, 256))
        .setDescription(String(row.body || '-').slice(0, 4096))
        .setColor(parseColorInt(row.color_hex))
        .setFooter({ text: `EVOSTATE Roleplay • ${row.channel_key}` })
        .setTimestamp(row.created_at ? new Date(row.created_at) : new Date());

      await channel.send({ embeds: [embed] });
      await repo.markLogSent(row.id);
      sentCount++;
    } catch (err) {
      await repo.markLogAttemptFailed(row.id, row.attempts, err?.message || 'Gagal kirim embed');
      logger.warn('LogWorker', `Gagal memproses antrean #${row.id}`, err);
    }
  }

  return sentCount;
}

export function startLogQueueWorker(client, repo, logConfig) {
  let stopped = false;
  let running = false;

  const tick = async () => {
    if (stopped || running) return;
    running = true;
    try {
      await processLogQueueOnce(client, repo, logConfig);
    } catch (err) {
      logger.warn('LogWorker', 'Error polling discord_log_queue', err);
    } finally {
      running = false;
    }
  };

  const timer = setInterval(tick, logConfig.pollIntervalMs);
  return () => {
    stopped = true;
    clearInterval(timer);
  };
}
