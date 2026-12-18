import { readFile, writeFile } from 'node:fs/promises';
import { PermissionFlagsBits as P } from 'discord.js';

export function verification(client, env = process.env, file = new URL('../.verify-' + env.VERIFY_CHANNEL_ID + '.id', import.meta.url)) {
  const { DISCORD_GUILD_ID: guildId, VERIFY_ROLE_ID: roleId, VERIFY_CHANNEL_ID: channelId } = env;
  const emoji = env.VERIFY_EMOJI || '✅';
  const marker = 'EVOSTATE • Verifikasi';
  let panel, running;
  async function publish() {
    const channel = await client.channels.fetch(channelId);
    if (channel.guildId !== guildId) throw Error('guild');
    const role = await channel.guild.roles.fetch(roleId);
    if (!role?.editable || role.managed || role.permissions.bitfield !== 0n || role.id === guildId) throw Error('role');
    const own = m => m?.author.id === client.user.id && m.embeds[0]?.footer?.text === marker;
    let id;
    try { id = (await readFile(file, 'utf8')).trim(); }
    catch (e) { if (e.code !== 'ENOENT') throw e; }
    let msg;
    if (id) {
      try { msg = await channel.messages.fetch({ message: id, force: true }); }
      catch (e) { if (e.code !== 10008) throw e; }
    }
    if (!own(msg)) {
      let before;
      do {
        const page = await channel.messages.fetch({ limit: 100, before });
        msg = page.find(own);
        if (msg || page.size < 100) break;
        before = page.last().id;
      } while (before);
    }
    const data = { embeds: [{ title: 'Verifikasi EVOSTATE ROLEPLAY',
      description: 'Klik reaksi ' + emoji + ' di bawah untuk mendapatkan akses bermain. Lalu tekan Main di Launcher.',
      footer: { text: marker }, color: 0x38b993 }] };
    msg = msg ? await msg.edit(data) : await channel.send(data);
    panel = msg.id;
    await writeFile(file, panel);
    await msg.react(emoji);
    return msg;
  }
  const sync = () => running ??= publish().finally(() => { running = undefined; });
  async function add(reaction, user) {
    if (reaction.message.channelId !== channelId || reaction.emoji.name !== emoji || reaction.emoji.id || user.bot) return;
    if (!panel) await sync();
    if (reaction.message.id !== panel) return;
    if (reaction.partial) await reaction.fetch();
    const guild = reaction.message.guild;
    if (guild?.id !== guildId) return;
    const member = await guild.members.fetch({ user: user.id, force: true });
    if (member.user.bot || member.pending || member.roles.cache.has(roleId)) return;
    const role = await guild.roles.fetch(roleId, { force: true });
    if (!role?.editable || role.managed || role.permissions.bitfield !== 0n || role.id === guildId) throw Error('role');
    await member.roles.add(role, 'Verifikasi EVOSTATE');
  }
  return { sync, add };
}

export function admin(interaction) {
  return interaction.memberPermissions?.has(P.Administrator) === true;
}
