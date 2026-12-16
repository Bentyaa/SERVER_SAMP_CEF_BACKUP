import test from 'node:test';
import assert from 'node:assert/strict';

import {
  formatMoney,
  generateNumericCode,
  isValidBankAccount,
  isValidCharacterName,
  isValidMoneyAmount,
  isValidPhoneNumber,
  isValidSkinId,
  isValidUsername,
  isValidWallet,
} from '../src/utils/validators.js';
import { isStaffMember } from '../src/utils/permissions.js';
import { commands } from '../src/commands/index.js';
import { createRepository } from '../src/db/queries.js';
import { buildSampInfoPacket, parseSampInfoPacket } from '../src/services/sampQuery.js';
import { parseColorInt, processLogQueueOnce } from '../src/services/logQueueWorker.js';
import { loadConfig } from '../src/config/env.js';

function createMockPool(handler) {
  const executed = [];
  const conn = {
    beginTransaction: async () => {},
    commit: async () => {},
    rollback: async () => {},
    release: () => {},
    execute: async (sql, params = []) => {
      executed.push({ sql, params });
      return handler(sql, params);
    },
  };
  return {
    executed,
    getConnection: async () => conn,
    execute: async (sql, params = []) => {
      executed.push({ sql, params });
      return handler(sql, params);
    },
  };
}

test('BOT-01: validators accept valid RP inputs and reject malformed/SQLi inputs', () => {
  assert.equal(isValidUsername('Budi_01'), true);
  assert.equal(isValidUsername("admin' OR 1=1--"), false);
  assert.equal(isValidCharacterName('Budi_Santoso'), true);
  assert.equal(isValidCharacterName('budi_santoso'), false);
  assert.equal(isValidSkinId(299), true);
  assert.equal(isValidSkinId(74), false);
  assert.equal(isValidSkinId(400), false);
  assert.equal(isValidPhoneNumber('08123456'), true);
  assert.equal(isValidPhoneNumber('abc'), false);
  assert.equal(isValidBankAccount('10000001'), true);
  assert.equal(isValidBankAccount('1234'), false);
  assert.equal(isValidWallet('cash'), true);
  assert.equal(isValidWallet('gold'), false);
  assert.equal(isValidMoneyAmount(50000), true);
  assert.equal(isValidMoneyAmount(-10), false);
  assert.match(generateNumericCode(6), /^\d{6}$/);
  assert.match(formatMoney(25000), /^\$25[.,]000$/);
});

test('BOT-02: staff permissions check Administrator flag and STAFF_ROLE_IDS', () => {
  const adminMember = { permissions: { has: () => true }, roles: { cache: new Set() } };
  const staffMember = { permissions: { has: () => false }, roles: { cache: new Set(['111111111111111111']) } };
  const regularMember = { permissions: { has: () => false }, roles: { cache: new Set(['222222222222222222']) } };

  assert.equal(isStaffMember(adminMember, []), true);
  assert.equal(isStaffMember(staffMember, ['111111111111111111']), true);
  assert.equal(isStaffMember(regularMember, ['111111111111111111']), false);
});

test('BOT-03: all 11 slash commands serialize valid Discord JSON payloads', () => {
  assert.equal(commands.length, 11);
  const names = new Set(commands.map((c) => c.data.toJSON().name));
  for (const expected of [
    'status', 'ucp', 'handleregister', 'verifikasiwarga',
    'setmoney', 'setskin', 'setnumber', 'setbanknumber',
    'renameucp', 'removeic', 'removeucp',
  ]) {
    assert.ok(names.has(expected), `Command hilang: ${expected}`);
  }
});

test('BOT-04: adminSetMoney blocks mutation when character is_online = 1', async () => {
  const pool = createMockPool((sql) => {
    if (sql.includes('SELECT id, user_id, name, cash, bank, is_online')) {
      return [[{ id: 7, user_id: 2, name: 'Budi_Santoso', cash: 5000, bank: 25000, is_online: 1 }]];
    }
    return [[], []];
  });
  const repo = createRepository(pool);
  const res = await repo.adminSetMoney({
    charName: 'Budi_Santoso',
    wallet: 'bank',
    amount: 50000,
    reason: 'Refund bug',
    staffTag: 'Admin#0001',
  });
  assert.equal(res.ok, false);
  assert.match(res.error, /ONLINE/);
  assert.equal(pool.executed.some((e) => e.sql.startsWith('UPDATE characters')), false);
});

test('BOT-05: adminSetMoney writes parameterized UPDATE + bank_transactions + audit_logs when offline', async () => {
  const pool = createMockPool((sql) => {
    if (sql.includes('SELECT id, user_id, name, cash, bank, is_online')) {
      return [[{ id: 7, user_id: 2, name: 'Budi_Santoso', cash: 5000, bank: 25000, is_online: 0 }]];
    }
    return [{ affectedRows: 1, insertId: 1 }];
  });
  const repo = createRepository(pool);
  const res = await repo.adminSetMoney({
    charName: 'Budi_Santoso',
    wallet: 'bank',
    amount: 40000,
    reason: 'Kompensasi',
    staffTag: 'Admin#0001',
  });
  assert.equal(res.ok, true);
  assert.equal(res.before, 25000);
  assert.equal(res.after, 40000);
  assert.ok(pool.executed.some((e) => e.sql.includes('UPDATE characters SET bank = ?')));
  assert.ok(pool.executed.some((e) => e.sql.includes('INSERT INTO bank_transactions')));
  assert.ok(pool.executed.some((e) => e.sql.includes('INSERT INTO audit_logs')));
});

test('BOT-06: requestPasswordReset sets reset_code + expiry without blanking password_hash', async () => {
  const pool = createMockPool((sql) => {
    if (sql.includes('SELECT id, username FROM users')) {
      return [[{ id: 12, username: 'Budi_UCP' }]];
    }
    return [{ affectedRows: 1 }];
  });
  const repo = createRepository(pool);
  const res = await repo.requestPasswordReset({ discordId: '123456789012345678' });
  assert.equal(res.ok, true);
  assert.match(res.resetCode, /^\d{6}$/);
  const upd = pool.executed.find((e) => e.sql.startsWith('UPDATE users'));
  assert.ok(upd);
  assert.equal(upd.sql.includes('password_hash'), false);
  assert.ok(upd.sql.includes('reset_expires_at'));
});

test('BOT-07: sampQuery builds and parses SA-MP info packet accurately', () => {
  const pkt = buildSampInfoPacket('127.0.0.1', 7022);
  assert.equal(pkt.length, 11);
  assert.equal(pkt.subarray(0, 4).toString('ascii'), 'SAMP');
  assert.equal(pkt[10], 0x69);

  const hostBuf = Buffer.from('Kota Impian RP');
  const gmBuf = Buffer.from('Roleplay ID');
  const langBuf = Buffer.from('Indonesia');
  const reply = Buffer.alloc(11 + 1 + 2 + 2 + 4 + hostBuf.length + 4 + gmBuf.length + 4 + langBuf.length);
  pkt.copy(reply, 0);
  let off = 11;
  reply[off++] = 0;
  reply.writeUInt16LE(42, off); off += 2;
  reply.writeUInt16LE(200, off); off += 2;
  reply.writeUInt32LE(hostBuf.length, off); off += 4; hostBuf.copy(reply, off); off += hostBuf.length;
  reply.writeUInt32LE(gmBuf.length, off); off += 4; gmBuf.copy(reply, off); off += gmBuf.length;
  reply.writeUInt32LE(langBuf.length, off); off += 4; langBuf.copy(reply, off);

  const parsed = parseSampInfoPacket(reply);
  assert.equal(parsed.online, true);
  assert.equal(parsed.players, 42);
  assert.equal(parsed.maxPlayers, 200);
  assert.equal(parsed.hostname, 'Kota Impian RP');
  assert.equal(parsed.gamemode, 'Roleplay ID');
});

test('BOT-08: logQueueWorker sends embed and marks sent, or increments attempts on missing channel', async () => {
  const sentEmbeds = [];
  const markedSent = [];
  const markedFailed = [];
  const fakeClient = {
    channels: {
      fetch: async (id) => ({
        id,
        isTextBased: () => true,
        send: async (payload) => sentEmbeds.push(payload),
      }),
    },
  };
  const fakeRepo = {
    fetchPendingLogQueue: async () => [
      { id: 1, channel_key: 'admin', title: 'Ban', body: 'Player X', color_hex: '#EF4444', attempts: 0 },
      { id: 2, channel_key: 'unknown_key', title: 'X', body: 'Y', color_hex: '#38BDF8', attempts: 4 },
    ],
    markLogSent: async (id) => markedSent.push(id),
    markLogAttemptFailed: async (id, att, msg) => markedFailed.push({ id, att, msg }),
  };

  const sent = await processLogQueueOnce(fakeClient, fakeRepo, {
    batchSize: 10,
    channels: { admin: '999999999999999999', default: '' },
  });
  assert.equal(sent, 1);
  assert.deepEqual(markedSent, [1]);
  assert.equal(markedFailed.length, 1);
  assert.equal(markedFailed[0].id, 2);
  assert.equal(sentEmbeds.length, 1);
  assert.equal(parseColorInt('#EF4444'), 0xef4444);
});

test('BOT-09: loadConfig reads production defaults cleanly without secrets', () => {
  const cfg = loadConfig({});
  assert.equal(cfg.db.database, 's374_samp_cef_rp_full');
  assert.equal(cfg.samp.host, '127.0.0.1');
  assert.equal(cfg.samp.port, 7022);
  assert.equal(cfg.discord.token, '');
});
