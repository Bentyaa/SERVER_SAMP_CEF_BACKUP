import { makeAuth, roleGate } from './oauth.js';
import { loadConfig } from './config/env.js';
import { createDbPool, verifyDbConnection } from './db/pool.js';

const config = loadConfig();
const pool = createDbPool(config.db);
await verifyDbConnection(pool);
const ownerRoleId = (process.env.DISCORD_OWNER_ROLE_ID || process.env.OWNER_ROLE_ID || '').trim();
const ownerAutoRevoke = !['false', '0'].includes((process.env.OWNER_ROLE_AUTO_REVOKE || 'true').trim().toLowerCase());
const checkRole = process.env.EVO_AUTH_MAINTENANCE === '1'
  ? Object.assign(async () => { throw Error('DISCORD_UNAVAILABLE'); }, {disabled:true})
  : roleGate({token:config.discord.token, guildId:config.discord.guildId, roleId:process.env.VERIFY_ROLE_ID, ownerRoleId});
makeAuth({ pool, checkRole, origin: process.env.EVO_AUTH_ORIGIN, clientId: config.discord.clientId,
  clientSecret: process.env.DISCORD_CLIENT_SECRET, ownerAutoRevoke }).listen(3791, '127.0.0.1');
