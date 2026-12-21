import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtemp, rm, unlink } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Collection } from 'discord.js';
import { sticky, statusEmbed } from '../src/status.js';
import { queryLive, parsePlayers, parseSampInfoPacket } from '../src/services/sampQuery.js';

test('Local first, DNS fallback only on failure, empty list counts as success', async () => {
  const calls = [];
  const result = await queryLive('i', async (host, port) => {
    calls.push([host, port]);
    return { online: host === 'play.novastate.my.id' && port === 7022 };
  });
  assert.ok(result.online);
  assert.deepEqual(calls, [['127.0.0.1', 7022], ['play.novastate.my.id', 7022]]);
  assert.deepEqual(await queryLive('c', async host => { assert.equal(host, '127.0.0.1'); return []; }), []);
});

test('Player list and truncated responses', () => {
  const msg = Buffer.alloc(22);
  msg.write('SAMP');
  msg[10] = 99;
  msg[11] = 1;
  msg[13] = 4;
  msg.write('Adit', 14);
  assert.deepEqual(parsePlayers(msg), ['Adit']);
  assert.equal(parsePlayers(msg.subarray(0, 21)), null);
  msg[10] = 105;
  assert.equal(parseSampInfoPacket(msg), null);
});

test('Sticky edits after restart, lost state or deletion, never resends on API error', async t => {
  const dir = await mkdtemp(join(tmpdir(), 'evostate-'));
  t.after(() => rm(dir, { recursive: true, force: true }));
  const file = join(dir, 'id');
  const history = new Collection();
  let sends = 0, edits = 0;
  const channel = {
    permissionsFor: () => ({ has: () => true }),
    messages: { fetch: async key => typeof key === 'string' ? history.get(key) : history },
    async send(body) {
      const id = String(++sends);
      const msg = { ...body, id, author: { id: 'bot' }, edit: async () => edits++ };
      history.set(id, msg);
      return msg;
    },
  };
  const embed = statusEmbed({ online: false });
  const start = () => sticky(channel, 'bot', file);
  await start()(embed);
  await start()(embed);
  await unlink(file);
  const update = start();
  await update(embed);
  assert.deepEqual([sends, edits], [1, 2]);
  history.get('1').edit = async () => { throw new Error('timeout'); };
  await assert.rejects(update(embed), /timeout/);
  assert.equal(sends, 1);
  history.get('1').edit = async () => { throw Object.assign(new Error('deleted'), { code: 10008 }); };
  history.clear();
  await assert.rejects(update(embed), /deleted/);
  await unlink(file);
  await update(embed);
  assert.equal(sends, 2);
});
