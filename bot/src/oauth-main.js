import { makeAuth, roleGate } from './oauth.js';
import { loadConfig } from './config/env.js';
import { createDbPool, verifyDbConnection } from './db/pool.js';

const config = loadConfig();
const pool = createDbPool(config.db);
await verifyDbConnection(pool);
const checkRole = process.env.EVO_AUTH_MAINTENANCE === '1'
  ? Object.assign(async () => { throw Error('DISCORD_UNAVAILABLE'); }, {disabled:true})
  : roleGate({token:config.discord.token, guildId:config.discord.guildId, roleId:process.env.VERIFY_ROLE_ID});
makeAuth({ pool, checkRole, origin: process.env.EVO_AUTH_ORIGIN, clientId: config.discord.clientId,
  clientSecret: process.env.DISCORD_CLIENT_SECRET }).listen(3791, '127.0.0.1');
