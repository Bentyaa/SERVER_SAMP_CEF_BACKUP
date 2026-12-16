import { readFile, writeFile } from 'node:fs/promises';
import { PermissionFlagsBits as P } from 'discord.js';
import { publicHost, publicPort, queryLive } from './services/sampQuery.js';

export const address = publicHost + ':' + publicPort;
const title = 'EVOSTATE ROLEPLAY';
const marker = 'EVOSTATE | Server Status';

export function statusEmbed(info) {
  const state = !info.online ? 'Tidak merespons' : info.passworded ? 'Terkunci' : 'Online';
  return {
    title,
    color: !info.online ? 0xe05252 : info.passworded ? 0xe5ad37 : 0x29b785,
    fields: [
      { name: 'Status', value: state, inline: true },
      { name: 'Pemain', value: info.online ? info.players + ' / ' + info.maxPlayers : '-', inline: true },
      { name: 'Alamat SA-MP', value: '`' + address + '`' },
    ],
    footer: { text: marker },
    timestamp: new Date().toISOString(),
  };
}

export function sticky(channel, botId, file = new URL('../.status-' + channel.id + '.id', import.meta.url)) {
  let message;
  const own = m => m.author.id === botId && m.embeds[0]?.footer?.text === marker;
  async function recover() {
    let id;
    try { id = await readFile(file, 'utf8'); }
    catch (err) { if (err.code !== 'ENOENT') throw err; }
    if (id) {
      try {
        const saved = await channel.messages.fetch(id);
        if (own(saved)) return saved;
      } catch (err) { if (err.code !== 10008) throw err; }
    }
    // Recover after a lost state file or an interrupted send.
    let before;
    for (;;) {
      const page = await channel.messages.fetch({ limit: 100, before, cache: false });
      const found = page.find(own);
      if (found || page.size < 100) return found;
      before = page.last().id;
    }
  }
  return async embed => {
    if (!channel.permissionsFor(botId)?.has([P.ViewChannel, P.ReadMessageHistory, P.SendMessages, P.EmbedLinks])) {
      throw new Error('Periksa izin #server-status');
    }
    const body = { embeds: [embed] };
    if (!message) {
      message = await recover();
      if (!message) {
        message = await channel.send(body);
        await writeFile(file, message.id);
        return;
      }
      await writeFile(file, message.id);
    }
    try { await message.edit(body); }
    catch (err) {
      if (err.code === 10008) message = undefined;
      throw err;
    }
  };
}

export function liveReader() {
  const cache = new Map();
  return (opcode = 'i') => {
    const entry = cache.get(opcode);
    if (entry && Date.now() < entry.until) return entry.request;
    const request = queryLive(opcode);
    cache.set(opcode, { request, until: Date.now() + 5000 });
    return request;
  };
}
