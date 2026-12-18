import { verification, admin } from './verify.js';
import { Client, Events, Partials, GatewayIntentBits, ChannelType, MessageFlags, escapeMarkdown } from 'discord.js';
import { address, statusEmbed, sticky, liveReader } from './status.js';
import { fileURLToPath } from 'node:url';

try { process.loadEnvFile(fileURLToPath(new URL('../.env', import.meta.url))); }
catch (err) { if (err.code !== 'ENOENT') throw err; }
const token = process.env.DISCORD_TOKEN?.trim();
if (!token) throw new Error('Isi DISCORD_TOKEN di .env');
const channelId = process.env.STATUS_CHANNEL_ID;
const delay = Math.max(15000, Number(process.env.STATUS_POLL_INTERVAL_MS) || 30000);
const client = new Client({ intents: [GatewayIntentBits.Guilds, GatewayIntentBits.GuildMembers, GatewayIntentBits.GuildMessageReactions], partials: [Partials.Message, Partials.Channel, Partials.Reaction, Partials.User] });
const verify = verification(client);
const read = liveReader();
const commands = {
  verify: 'Sinkronkan panel verifikasi EVOSTATE',
  status: 'Lihat status EVOSTATE ROLEPLAY',
  ip: 'Lihat alamat server SA-MP',
  players: 'Lihat daftar pemain online',
  ping: 'Cek latensi Discord',
};
const report = err => console.error('EVOSTATE', typeof err?.code === 'number' ? err.code : 'Gateway error');
process.on('uncaughtException', err => { report(err); process.exit(1); });
process.on('unhandledRejection', err => { report(err); process.exit(1); });
process.once('disconnect', () => process.exit(0));
const registered = new Set();
const workers = new Map();

async function setup(guild) {
  if (process.env.DISCORD_GUILD_ID && guild.id !== process.env.DISCORD_GUILD_ID) return;
  if (!guild.available || (channelId && !guild.channels.cache.has(channelId))) return;
  if (!registered.has(guild.id)) {
    const existing = await guild.commands.fetch();
    for (const [name, description] of Object.entries(commands)) {
      const cmd = existing.find(c => c.name === name && c.type === 1);
      if (!cmd || cmd.description !== description || cmd.options.length) {
        await guild.commands.create({ name, description, ...(name === 'verify' ? { defaultMemberPermissions: '8' } : {}) });
      }
    }
    registered.add(guild.id);
  }
  const channel = guild.channels.cache.find(c => c.type === ChannelType.GuildText &&
    (channelId ? c.id === channelId : c.name === 'server-status'));
  if (!channel) return;
  if (!workers.has(channel.id)) workers.set(channel.id, sticky(channel, client.user.id));
  const info = await read();
  await workers.get(channel.id)(statusEmbed(info));
  if (lastOnline !== info.online) {
    console.log(info.online ? 'EVOSTATE status online' : 'EVOSTATE status unavailable');
    lastOnline = info.online;
  }
}

let lastOnline;
let timer;
let closing = false;
async function tick() {
  for (const guild of client.guilds.cache.values()) {
    try { await setup(guild); } catch (err) { report(err); }
  }
  if (!closing) timer = setTimeout(tick, delay);
}
client.once(Events.ClientReady, () => {
  console.log('EVOSTATE ROLEPLAY siap');
  void verify.sync().catch(report);
  void tick();
});
client.on(Events.MessageReactionAdd, (r,u) => void verify.add(r,u).catch(report));
client.on(Events.Error, report);
client.on(Events.GuildDelete, guild => {
  registered.delete(guild.id);
  for (const id of guild.channels.cache.keys()) workers.delete(id);
});
client.on(Events.InteractionCreate, async interaction => {
  if (process.env.DISCORD_GUILD_ID && interaction.guildId !== process.env.DISCORD_GUILD_ID) return;
  if (!interaction.isChatInputCommand() || !Object.hasOwn(commands, interaction.commandName)) return;
  try {
    await interaction.deferReply({ flags: MessageFlags.Ephemeral });
    let content;
    switch (interaction.commandName) {
      case 'verify':
        if (!admin(interaction)) return interaction.editReply('Khusus administrator.');
        await verify.sync();
        return interaction.editReply('Panel verifikasi tersinkron.');
      case 'ip': content = address; break;
      case 'ping': content = 'Discord Gateway: ' + client.ws.ping + ' ms'; break;
      case 'status':
        await interaction.editReply({ embeds: [statusEmbed(await read())] });
        return;
      case 'players': {
        const names = await read('c');
        if (Array.isArray(names)) {
          content = names.length ? 'Pemain online (' + names.length + ')\n' +
            names.map(name => escapeMarkdown(name)).join(', ').slice(0, 1900) : 'Belum ada pemain online.';
        } else {
          const info = await read();
          content = info.online ? info.players + ' pemain online. Daftar nama tidak tersedia.' : 'Server tidak merespons.';
        }
      }
    }
    await interaction.editReply({ content, allowedMentions: { parse: [] } });
  } catch (err) { report(err); }
});
for (const signal of ['SIGTERM', 'SIGINT']) {
  process.once(signal, () => {
    closing = true;
    clearTimeout(timer);
    void client.destroy();
  });
}
client.login(token).catch(err => { report(err); process.exit(1); });
