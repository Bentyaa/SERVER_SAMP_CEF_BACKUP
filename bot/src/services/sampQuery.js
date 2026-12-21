import { lookup } from 'node:dns/promises';
import { isIPv4 } from 'node:net';
import dgram from 'node:dgram';

export function buildSampInfoPacket(ip, port) {
  const octets = String(ip).split('.').map((n) => Number.parseInt(n, 10));
  if (octets.length !== 4 || octets.some((n) => !Number.isInteger(n) || n < 0 || n > 255)) {
    throw new Error(`IPv4 tidak valid untuk SA-MP query: ${ip}`);
  }
  const buf = Buffer.alloc(11);
  buf.write('SAMP', 0, 'ascii');
  buf[4] = octets[0];
  buf[5] = octets[1];
  buf[6] = octets[2];
  buf[7] = octets[3];
  buf.writeUInt16LE(port & 0xffff, 8);
  buf.write('i', 10, 'ascii');
  return buf;
}

export function parseSampInfoPacket(msg) {
  if (!Buffer.isBuffer(msg) || msg.length < 18) return null;
  if (msg.subarray(0, 4).toString('ascii') !== 'SAMP' || msg[10] !== 0x69) {
    return null;
  }
  let offset = 11;
  const passworded = msg[offset] !== 0;
  offset += 1;
  const players = msg.readUInt16LE(offset);
  offset += 2;
  const maxPlayers = msg.readUInt16LE(offset);
  offset += 2;

  const readStr = () => {
    if (offset + 4 > msg.length) return null;
    const len = msg.readUInt32LE(offset);
    offset += 4;
    if (len > 256 || offset + len > msg.length) return null;
    const s = msg.subarray(offset, offset + len).toString('utf8');
    offset += len;
    return s;
  };

  const hostname = readStr();
  const gamemode = readStr();
  const language = readStr();

  if ([hostname, gamemode, language].includes(null)) return null;
  return {
    online: true,
    passworded,
    players,
    maxPlayers,
    hostname,
    gamemode,
    language,
  };
}


export const publicHost = 'play.novastate.my.id';
export const publicPort = 7022;

export function parsePlayers(msg) {
  if (msg.length < 13 || msg.toString('ascii', 0, 4) !== 'SAMP' || msg[10] !== 99) return null;
  const names = [];
  let offset = 13;
  const count = msg.readUInt16LE(11);
  for (let i = 0; i < count; i++) {
    if (offset >= msg.length) return null;
    const length = msg[offset++];
    if (offset + length + 4 > msg.length) return null;
    names.push(msg.toString('utf8', offset, offset + length));
    offset += length + 4;
  }
  return names;
}

export function querySampServer(host, port, timeoutMs = 2000, opcode = 'i') {
  return new Promise(resolve => {
    const socket = dgram.createSocket('udp4');
    let done = false;
    function finish(value = { online: false }) {
      if (done) return;
      done = true;
      clearTimeout(timer);
      socket.close();
      resolve(value);
    }
    const timer = setTimeout(finish, timeoutMs);
    socket.on('error', () => finish());
    socket.on('message', msg => {
      const result = opcode === 'c' ? parsePlayers(msg) : parseSampInfoPacket(msg);
      if (result) finish(result);
    });
    async function send() {
      const ip = isIPv4(host) ? host : (await lookup(host, { family: 4 })).address;
      if (done) return;
      const request = buildSampInfoPacket(ip, port);
      request[10] = opcode.charCodeAt(0);
      socket.connect(port, ip, () => {
        if (!done) socket.send(request);
      });
    }
    send().catch(() => finish());
  });
}

export async function queryLive(opcode = 'i', query = querySampServer) {
  const local = await query('127.0.0.1', 7022, 1600, opcode);
  if (local.online || Array.isArray(local)) return local;
  return query(publicHost, publicPort, 2600, opcode);
}
