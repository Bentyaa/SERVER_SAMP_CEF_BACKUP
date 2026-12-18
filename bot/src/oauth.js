import { createServer } from 'node:http';
import { createHash, randomBytes } from 'node:crypto';

const secret = () => randomBytes(32).toString('hex');
const hex = x => typeof x === 'string' && /^[0-9a-f]{64}$/.test(x);
const hash = x => createHash('sha256').update(x).digest('hex');

export async function resolveAccount(pool, id) {
  if (typeof id !== 'string' || !/^\d{15,22}$/.test(id)) throw Error('identity');
  const [rows] = await pool.execute('SELECT id, discord_verified FROM users WHERE discord_id=?', [id]);
  if (rows.length) {
    if (rows[0].discord_verified !== 1) throw Error('review');
    return rows[0].id;
  }
  // Opaque internal name. Unknown passwords are never usable in the gamemode.
  const [result] = await pool.execute(
    'INSERT INTO users(username,password_hash,discord_id,discord_verified,max_chars) VALUES(?,?,?,1,1)',
    ['EV_' + secret().slice(0, 20), '!' + secret(), id]);
  return result.insertId;
}

export function roleGate({ token, guildId, roleId }, request = fetch) {
  if (!token || ![guildId, roleId].every(x => /^\d{15,22}$/.test(x)) || guildId === roleId) throw Error('verify config');
  return async id => {
    if (!/^\d{15,22}$/.test(id)) throw Error('identity');
    // A banned user cannot be a current guild member. No privileged ban-list access required.
    const result = await request('https://discord.com/api/v10/guilds/' + guildId + '/members/' + id, {
      headers: { Authorization: 'Bot ' + token }, redirect: 'error', signal: AbortSignal.timeout(8000),
    });
    if (result.status === 404) throw Error('NOT_MEMBER');
    if (!result.ok) throw Error('DISCORD_UNAVAILABLE');
    const m = await result.json();
    if (m.user?.id !== id || m.user.bot || m.pending || !m.roles?.includes(roleId)) throw Error('VERIFY_REQUIRED');
  };
}

export function makeAuth({ pool, checkRole, origin, clientId, clientSecret, fetchImpl = fetch, now = Date.now }) {
  if (typeof checkRole !== "function" || !clientId || !clientSecret || !/^https:\/\/[a-z0-9.-]+$/.test(origin)) throw Error('Konfigurasi OAuth belum lengkap');
  const redirect_uri = origin + '/callback';
  const pending = new Map();
  function issue(data, ttl) {
    const key = secret();
    pending.set(hash(key), { ...data, expires: now() + ttl });
    return key;
  }
  function consume(key, stage) {
    if (!hex(key)) throw Error('invalid');
    const item = pending.get(hash(key));
    if (!item || item.stage !== stage || item.expires <= now()) throw Error('expired');
    pending.delete(hash(key));
    return item;
  }
  async function discord(url, options) {
    const response = await fetchImpl('https://discord.com/api/v10/' + url, {
      ...options, redirect: 'error', signal: AbortSignal.timeout(10000),
    });
    if (!response.ok) throw Error('Discord');
    return response.json();
  }
  return createServer({requestTimeout:15000,headersTimeout:10000},async (req, res) => {
    res.setHeader('Cache-Control', 'no-store');
    res.setHeader('Referrer-Policy', 'no-referrer');
    res.setHeader('X-Content-Type-Options', 'nosniff');
    const reply = value => {
      res.setHeader('Content-Type', 'application/json');
      res.end(JSON.stringify(value));
    };
    try {
      for (const [key, item] of pending) if (item.expires <= now()) pending.delete(key);
      const url = new URL(req.url, origin);
      if (req.method === 'GET' && (url.pathname === '/' || url.pathname === '/health')) {
        const [tables] = await pool.execute("SELECT COUNT(*) AS n FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('auth_sessions','evo_tickets')");
        return reply({ ok: true, ready: tables[0].n === 2 && !checkRole.disabled });
      }
      if (checkRole.disabled) {
        res.statusCode = 503;
        return reply({ error: 'DISCORD_UNAVAILABLE' });
      }
      if (req.method === 'GET' && url.pathname === '/callback') {
        const { port, proof } = consume(url.searchParams.get('state'), 'oauth');
        const code = url.searchParams.get('code');
        if (!code) throw Error('denied');
        const token = await discord('oauth2/token', {
          method: 'POST', body: new URLSearchParams({
            client_id: clientId, client_secret: clientSecret, grant_type: 'authorization_code', code, redirect_uri,
          }),
        });
        const user = await discord('users/@me', { headers: { Authorization: 'Bearer ' + token.access_token } });
        const grant = issue({ stage: 'grant', proof, id: user.id }, 60000);
        res.writeHead(302, { Location: 'http://127.0.0.1:' + port + '/complete?grant=' + grant });
        return res.end();
      }
      if (req.method !== 'POST' || !req.headers['content-type']?.startsWith('application/json')) throw Error('request');
      let text = '';
      for await (const chunk of req) {
        text += chunk;
        if (text.length > 2048) throw Error('body');
      }
      const body = JSON.parse(text);
      if (url.pathname === '/begin') {
        if (pending.size >= 1024 || !hex(body.proof) || !Number.isInteger(body.port) || body.port < 1024 || body.port > 65535) throw Error('begin');
        const state = issue({ stage: 'oauth', port: body.port, proof: body.proof }, 180000);
        const params = new URLSearchParams({ client_id: clientId, response_type: 'code', redirect_uri, scope: 'identify', state });
        return reply({ url: 'https://discord.com/oauth2/authorize?' + params });
      }
      if (url.pathname === '/session') {
        const grant = consume(body.grant, 'grant');
        if (!hex(body.verifier) || hash(body.verifier) !== grant.proof) throw Error('proof');
        await checkRole(grant.id);
        const uid = await resolveAccount(pool, grant.id);
        const [blocked] = await pool.execute('SELECT 1 FROM bans WHERE user_id=? AND active=1 AND (expires_at IS NULL OR expires_at>NOW()) LIMIT 1',[uid]);
        if (blocked.length) throw Error('BANNED');
        const session = secret();
        await pool.execute('DELETE FROM auth_sessions WHERE expires_at<=UTC_TIMESTAMP(6) LIMIT 100');
        await pool.execute('INSERT INTO auth_sessions(digest,user_id,discord_id,expires_at) VALUES(UNHEX(?),?,?,UTC_TIMESTAMP(6)+INTERVAL 30 DAY)',[hash(session),uid,grant.id]);
        return reply({ session });
      }
      if (!hex(body.session)) throw Error('SESSION_INVALID');
      const digest = hash(body.session);
      if (url.pathname === '/logout') {
        await pool.execute('DELETE FROM auth_sessions WHERE digest=UNHEX(?)',[digest]);
        return reply({ ok: true });
      }
      if (url.pathname === '/resume' || (url.pathname === '/ticket' && hex(body.challenge))) {
        const [rows] = await pool.execute(
          'SELECT s.user_id, s.discord_id FROM auth_sessions s JOIN users u ON u.id=s.user_id AND BINARY u.discord_id=BINARY s.discord_id AND u.discord_verified=1 WHERE s.digest=UNHEX(?) AND s.expires_at>UTC_TIMESTAMP(6)', [digest]);
        if (!rows.length) throw Error('SESSION_INVALID');
        const { user_id: uid, discord_id: discord } = rows[0];
        await checkRole(discord);
        const [bans] = await pool.execute('SELECT 1 FROM bans WHERE user_id=? AND active=1 AND (expires_at IS NULL OR expires_at>NOW()) LIMIT 1',[uid]);
        if (bans.length) throw Error('BANNED');
        if (url.pathname === '/resume') {
          const [update] = await pool.execute('UPDATE auth_sessions SET expires_at=UTC_TIMESTAMP(6)+INTERVAL 30 DAY WHERE digest=UNHEX(?) AND expires_at>UTC_TIMESTAMP(6)',[digest]);
          if (!update.affectedRows) throw Error('SESSION_INVALID');
          return reply({ ok: true });
        }
        const ticket = secret();
        await pool.execute('DELETE FROM evo_tickets WHERE expires_at < UTC_TIMESTAMP() - INTERVAL 1 DAY LIMIT 100');
        const [written] = await pool.execute(
          'INSERT INTO evo_tickets(digest,challenge,user_id,expires_at) SELECT UNHEX(?),UNHEX(?),id,UTC_TIMESTAMP()+INTERVAL 45 SECOND FROM users WHERE id=? AND discord_id=? AND discord_verified=1 AND EXISTS (SELECT 1 FROM auth_sessions WHERE digest=UNHEX(?) AND user_id=users.id AND expires_at>UTC_TIMESTAMP(6))',
          [hash(ticket), body.challenge, uid, discord, digest]);
        if (written.affectedRows !== 1) throw Error('identity changed');
        return reply({ ticket });
      }
      throw Error('route');
    } catch (err) {
      const code = ['VERIFY_REQUIRED','NOT_MEMBER','DISCORD_UNAVAILABLE','BANNED','SESSION_INVALID','review'].includes(err.message) ? err.message : 'DENIED';
      res.statusCode = code === 'DISCORD_UNAVAILABLE' ? 503 : 403;
      reply({ error: code });
    }
  });
}
