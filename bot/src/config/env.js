import 'dotenv/config';

function parseCsvIds(raw) {
  if (!raw || typeof raw !== 'string') return [];
  return raw
    .split(',')
    .map((s) => s.trim())
    .filter((s) => /^\d{15,22}$/.test(s));
}

function parsePositiveInt(raw, fallback) {
  const n = Number.parseInt(String(raw ?? ''), 10);
  return Number.isFinite(n) && n > 0 ? n : fallback;
}

export function loadConfig(env = process.env) {
  return {
    discord: {
      token: (env.DISCORD_TOKEN || '').trim(),
      clientId: (env.DISCORD_CLIENT_ID || '').trim(),
      guildId: (env.DISCORD_GUILD_ID || '').trim(),
      staffRoleIds: parseCsvIds(env.STAFF_ROLE_IDS),
      citizenRoleId: (env.CITIZEN_ROLE_ID || '').trim(),
    },
    db: {
      host: (env.DB_HOST || '127.0.0.1').trim(),
      port: parsePositiveInt(env.DB_PORT, 3306),
      user: (env.DB_USER || 'sampuser').trim(),
      password: env.DB_PASSWORD ?? '',
      database: (env.DB_NAME || 's374_samp_cef_rp_full').trim(),
      connectionLimit: parsePositiveInt(env.DB_POOL_LIMIT, 10),
    },
    samp: {
      host: (env.SAMP_HOST || '127.0.0.1').trim(),
      port: parsePositiveInt(env.SAMP_PORT, 7022),
      pollIntervalMs: Math.max(10_000, parsePositiveInt(env.STATUS_POLL_INTERVAL_MS, 30_000)),
    },
    logWorker: {
      pollIntervalMs: Math.max(2_000, parsePositiveInt(env.LOG_POLL_INTERVAL_MS, 4_000)),
      batchSize: Math.min(25, parsePositiveInt(env.LOG_BATCH_SIZE, 10)),
      channels: {
        default: (env.LOG_CHANNEL_DEFAULT || '').trim(),
        join: (env.LOG_CHANNEL_JOIN || '').trim(),
        leave: (env.LOG_CHANNEL_LEAVE || '').trim(),
        admin: (env.LOG_CHANNEL_ADMIN || '').trim(),
        ban: (env.LOG_CHANNEL_BAN || '').trim(),
        economy: (env.LOG_CHANNEL_ECONOMY || '').trim(),
        anticheat: (env.LOG_CHANNEL_ANTICHEAT || '').trim(),
        voice: (env.LOG_CHANNEL_VOICE || '').trim(),
      },
    },
  };
}

export function assertRuntimeConfig(cfg) {
  const missing = [];
  if (!cfg.discord.token) missing.push('DISCORD_TOKEN');
  if (!cfg.discord.clientId) missing.push('DISCORD_CLIENT_ID');
  if (!cfg.db.host) missing.push('DB_HOST');
  if (!cfg.db.user) missing.push('DB_USER');
  if (!cfg.db.database) missing.push('DB_NAME');
  if (missing.length > 0) {
    throw new Error(`Konfigurasi .env tidak lengkap: ${missing.join(', ')}`);
  }
}
