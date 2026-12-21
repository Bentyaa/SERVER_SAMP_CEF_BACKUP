import test from 'node:test';
import assert from 'node:assert/strict';
import { createHash, randomBytes } from 'node:crypto';
import { once } from 'node:events';
import { makeAuth, OWNER_ADMIN_LEVEL, resolveAccount, roleGate, syncOwnerRole } from '../src/oauth.js';
import mysql from 'mysql2/promise';

const random = () => randomBytes(32).toString('hex');
const hash = s => createHash('sha256').update(s).digest('hex');
const discord = '999999999999999901';

async function flow(t, pool) {
  let now = Date.now();
  let allowed=true;
  const service = makeAuth({
    checkRole: async id=>{ assert.equal(id,discord); if (!allowed) throw Error("VERIFY_REQUIRED"); },
    pool, origin:'https://auth.example.test',clientId:'test',clientSecret:'test',now:()=>now,
    fetchImpl:async url => Response.json(url.endsWith('/@me') ? {id:discord} : {access_token:'fixture'}),
  });
  service.listen(0,'127.0.0.1');
  await once(service,'listening');
  t.after(()=>service.close());
  const base = 'http://127.0.0.1:' + service.address().port;
  const post = (route,body) => fetch(base+route,{method:'POST',headers:{'content-type':'application/json'},body:JSON.stringify(body)});
  const get = path => fetch(base+path,{redirect:'manual'});
  const verifier = random();
  const begin = async () => {
    const {url} = await (await post('/begin',{port:50001,proof:hash(verifier)})).json();
    const state = new URL(url).searchParams.get('state');
    const callback = '/callback?code=test&state='+state;
    const response = await get(callback);
    assert.equal(response.status,302);
    assert.equal((await get(callback)).status,403);
    return new URL(response.headers.get('location')).searchParams.get('grant');
  };
  assert.equal((await post('/session',{grant:await begin(),verifier:random()})).status,403);
  const stale = await begin();
  now += 61000;
  assert.equal((await post('/session',{grant:stale,verifier})).status,403);
  allowed=false;
  assert.equal((await post('/session',{grant:await begin(),verifier})).status,403);
  allowed=true;
  const {session} = await (await post('/session',{grant:await begin(),verifier})).json();
  allowed=false;
  for(const path of ['/resume','/ticket']) {
    const denied=await post(path,{session,challenge:random()});
    assert.equal(denied.status,403);
    assert.equal((await denied.json()).error,'VERIFY_REQUIRED');
  }
  allowed=true;
  assert.equal((await post('/resume',{session})).status,200);
  const challenge = random();
  const body = {challenge, session,discord_id:'111111111111111111'};
  const responses = await Promise.all([post('/ticket',body),post('/ticket',body)]);
  assert.deepEqual(responses.map(r=>r.status).sort(),[200,403]);
  const {ticket} = await responses.find(r=>r.ok).json();
  assert.match(ticket,/^[0-9a-f]{64}$/);
  assert.equal((await post('/logout',{session})).status,200);
  assert.equal((await post('/resume',{session})).status,403);
  return {ticket,challenge};
}

test('OAuth state, verifier, expiry, trusted identity and sliding session, logout and concurrent one-use challenge', async t=>{
  let stored, digest, extended=false;
  const pool = {execute: async (sql,params)=>{
    if(sql.startsWith('DELETE FROM auth_sessions WHERE digest')) digest=null;
    if(sql.startsWith('INSERT INTO auth_sessions')) digest=params[0];
    if(sql.startsWith('SELECT s.user_id')) return [params[0]===digest?[{user_id:77,discord_id:discord}]:[]];
    if(sql.startsWith('SELECT 1 FROM bans')) return [[]];
    if(sql.startsWith('UPDATE auth_sessions')) extended=sql.includes('INTERVAL 30 DAY') && params[0]===digest;
    if(sql.startsWith('INSERT INTO evo_tickets')){
      if(stored) throw Error('duplicate');
      stored=params;
    }
    if (sql.startsWith('SELECT')) {
      assert.equal(params[0],discord);
      return [[{id:77,discord_verified:1}]];
    }

    return [{affectedRows:1}];
  }};
  const {ticket,challenge} = await flow(t,pool);
  assert.deepEqual(stored.slice(0,4),[hash(ticket),challenge,77,discord]);
  assert.ok(extended);
  await assert.rejects(resolveAccount({execute:async()=>[[{id:77,discord_verified:0}]]},discord));
});

test('MariaDB clone 025: identity, replay, expiry, archive and key persistence',
  {skip:process.env.EVO_TEST_CLONE !== '1'},async t=>{
    // No TCP or production database options are accepted.
    const db = await mysql.createConnection({socketPath:String.raw`\\.\pipe\EvoTest025`,user:'root',database:'evo025_final'});
    try {
      await db.beginTransaction();
      const [owners]=await db.query('SELECT user_id FROM characters GROUP BY user_id HAVING COUNT(evo_active_owner)<>1');
      assert.equal(owners.length,0);
      const {ticket,challenge}=await flow(t,db);
      const uid=await resolveAccount(db,discord);
      const claim=async nonce=>(await db.execute('UPDATE evo_tickets SET consumed_at=UTC_TIMESTAMP() WHERE digest=UNHEX(?) AND challenge=UNHEX(?) AND consumed_at IS NULL AND expires_at>UTC_TIMESTAMP()', [hash(ticket),nonce]))[0].affectedRows;
      assert.equal(await claim(random()),0);
      assert.equal(await claim(challenge),1);
      assert.equal(await claim(challenge),0);
      await db.execute('UPDATE evo_tickets SET consumed_at=NULL, expires_at=UTC_TIMESTAMP()-INTERVAL 1 SECOND WHERE user_id=?',[uid]);
      assert.equal(await claim(challenge),0);
      await db.execute('UPDATE users SET evo_keys=? WHERE id=?',['77,113,67,66,78,82,2,162,76,74,112,114,84,27',uid]);
      assert.equal((await db.execute('SELECT evo_keys FROM users WHERE id=?',[uid]))[0][0].evo_keys.split(',').length,14);
      await assert.rejects(db.query('UPDATE characters SET archived_at=NULL WHERE archived_at IS NOT NULL LIMIT 1'),{code:'ER_DUP_ENTRY'});
      await assert.rejects(db.execute('INSERT INTO users(username,password_hash,discord_id) VALUES(?,?,?)',['evo_fixture','!',discord]),{code:'ER_DUP_ENTRY'});
    } finally {
      await db.rollback();
      await db.end();
    }
});

test('Discord membership, ban/removal, role and outage fail closed',async()=>{
  const config={token:'fixture',guildId:'111111111111111111',roleId:'222222222222222222'};
  let status=200,roles=[config.roleId];
  const gate=roleGate(config,async()=>Response.json({user:{id:discord},roles},{status}));
  await gate(discord);
  roles=[];
  await assert.rejects(gate(discord),/VERIFY_REQUIRED/);
  status=404;
  await assert.rejects(gate(discord),/NOT_MEMBER/);
  status=503;
  await assert.rejects(gate(discord),/DISCORD_UNAVAILABLE/);
});

test('public root and health report the same database readiness without opening login',async t=>{
  const pool={execute:async sql=>{
    assert.match(sql,/information_schema.tables/);
    return [[{n:2}]];
  }};
  const checkRole=async()=>{ throw Error('unexpected role lookup'); };
  const service=makeAuth({pool,checkRole,origin:'https://auth.example.test',clientId:'test',clientSecret:'test'});
  service.listen(0,'127.0.0.1');
  await once(service,'listening');
  t.after(()=>service.close());
  const base='http://127.0.0.1:'+service.address().port;
  for(const disabled of [false,true]) {
    checkRole.disabled=disabled;
    for(const path of ['/','/health']) {
      const res=await fetch(base+path);
      assert.equal(res.status,200);
      assert.deepEqual(await res.json(),{ok:true,ready:!disabled});
    }
  }
  assert.equal((await fetch(base+'/ticket')).status,503);
});

test('Discord Owner auto-rank: existing, new, regular, manual staff, manual owner, auto-revoke, fail-closed, and anti-spoofing', async t => {
  const guildId = '1564110460700069888';
  const verifyRoleId = '1583338431466184745';
  const ownerRoleId = '1564133160013267024';

  const makeMockDb = (initialUsers = []) => {
    const users = new Map(initialUsers.map(u => [u.id, { ...u }]));
    const sessions = new Map();
    const auditLogs = [];
    const logQueue = [];
    let nextUid = 100;
    const pool = {
      users,
      auditLogs,
      logQueue,
      execute: async (sql, params = []) => {
        if (sql.startsWith('SELECT id, discord_verified FROM users WHERE discord_id=?')) {
          const found = [...users.values()].find(u => u.discord_id === params[0]);
          return [found ? [{ id: found.id, discord_verified: found.discord_verified }] : []];
        }
        if (sql.startsWith('INSERT INTO users(')) {
          const id = nextUid++;
          users.set(id, { id, username: params[0], discord_id: params[2], discord_verified: 1, role: 0 });
          return [{ insertId: id, affectedRows: 1 }];
        }
        if (sql.startsWith('SELECT role FROM users WHERE id=?')) {
          const u = users.get(params[0]);
          return [u ? [{ role: u.role }] : []];
        }
        if (sql.startsWith('UPDATE users SET role=? WHERE id=?')) {
          const u = users.get(params[1]);
          if (u) u.role = params[0];
          return [{ affectedRows: u ? 1 : 0 }];
        }
        if (sql.startsWith('UPDATE users SET role=0 WHERE id=? AND role=?')) {
          const u = users.get(params[0]);
          if (u && u.role === params[1]) {
            u.role = 0;
            return [{ affectedRows: 1 }];
          }
          return [{ affectedRows: 0 }];
        }
        if (sql.startsWith("SELECT action FROM audit_logs WHERE category='discord_owner'")) {
          const list = auditLogs.filter(a => a.target_user_id === params[0]);
          return [list.length ? [{ action: list[list.length - 1].action }] : []];
        }
        if (sql.startsWith("INSERT INTO audit_logs (category, action")) {
          const action = sql.includes("'owner_promote'") ? 'owner_promote' : 'owner_revoke';
          auditLogs.push({ id: auditLogs.length + 1, action, target_user_id: params[0], summary: params[1] });
          return [{ affectedRows: 1 }];
        }
        if (sql.startsWith("INSERT INTO discord_log_queue")) {
          logQueue.push({ body: params[0], user_id: params[1] });
          return [{ affectedRows: 1 }];
        }
        if (sql.startsWith('SELECT 1 FROM bans')) return [[]];
        if (sql.startsWith('DELETE FROM auth_sessions')) return [{ affectedRows: 0 }];
        if (sql.startsWith('INSERT INTO auth_sessions')) {
          sessions.set(params[0], { user_id: params[1], discord_id: params[2] });
          return [{ affectedRows: 1 }];
        }
        if (sql.startsWith('SELECT s.user_id, s.discord_id FROM auth_sessions')) {
          const s = sessions.get(params[0]);
          return [s ? [s] : []];
        }
        if (sql.startsWith('UPDATE auth_sessions')) return [{ affectedRows: 1 }];
        if (sql.startsWith('DELETE FROM evo_tickets')) return [{ affectedRows: 0 }];
        if (sql.startsWith('INSERT INTO evo_tickets')) return [{ affectedRows: 1 }];
        return [{ affectedRows: 1 }];
      },
    };
    return pool;
  };

  // 1. roleGate fail-closed when ownerRoleId is empty or Discord API returns 503
  const gateDisabled = roleGate(
    { token: 'tok', guildId, roleId: verifyRoleId, ownerRoleId: '' },
    async () => Response.json({ user: { id: discord }, roles: [verifyRoleId, ownerRoleId] })
  );
  const resDisabled = await gateDisabled(discord);
  assert.deepEqual(resDisabled, { ownerRoleEnabled: false, isOwner: false });

  const gateOutage = roleGate(
    { token: 'tok', guildId, roleId: verifyRoleId, ownerRoleId },
    async () => new Response('err', { status: 503 })
  );
  await assert.rejects(gateOutage(discord), /DISCORD_UNAVAILABLE/);

  // 2. End-to-end OAuth flow: existing account promoted to Owner (5), then auto-revoked on role removal,
  //    plus new account auto-promoted, plus regular player anti-spoofing, plus manual staff/owner preservation
  const silentLog = { info: () => {} };
  let activeDiscordId = '999999999999999901';
  let activeRoles = [verifyRoleId, ownerRoleId];
  const db = makeMockDb([
    { id: 10, username: 'OldPlayer', discord_id: '999999999999999901', discord_verified: 1, role: 0 },
    { id: 20, username: 'ManualStaff', discord_id: '999999999999999902', discord_verified: 1, role: 3 },
    { id: 30, username: 'ManualOwner', discord_id: '999999999999999903', discord_verified: 1, role: OWNER_ADMIN_LEVEL },
    { id: 40, username: 'RegularGuy', discord_id: '999999999999999904', discord_verified: 1, role: 0 },
  ]);

  const checkRole = roleGate(
    { token: 'tok', guildId, roleId: verifyRoleId, ownerRoleId },
    async () => Response.json({ user: { id: activeDiscordId }, roles: activeRoles })
  );
  const service = makeAuth({
    pool: db,
    checkRole,
    origin: 'https://auth.example.test',
    clientId: 'cid',
    clientSecret: 'csec',
    ownerAutoRevoke: true,
    log: silentLog,
    fetchImpl: async url => Response.json(url.endsWith('/@me') ? { id: activeDiscordId } : { access_token: 't' }),
  });
  service.listen(0, '127.0.0.1');
  await once(service, 'listening');
  t.after(() => service.close());
  const base = 'http://127.0.0.1:' + service.address().port;
  const post = (route, body) => fetch(base + route, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(body) });
  const get = path => fetch(base + path, { redirect: 'manual' });

  const loginAndTicket = async (spoofExtra = {}) => {
    const verifier = random();
    const { url } = await (await post('/begin', { port: 50001, proof: hash(verifier), ...spoofExtra })).json();
    const state = new URL(url).searchParams.get('state');
    const cb = await get('/callback?code=ok&state=' + state);
    const grant = new URL(cb.headers.get('location')).searchParams.get('grant');
    const sessRes = await post('/session', { grant, verifier, ...spoofExtra });
    assert.equal(sessRes.status, 200);
    const { session } = await sessRes.json();
    const tRes = await post('/ticket', { session, challenge: random(), ...spoofExtra });
    assert.equal(tRes.status, 200);
    return { session };
  };

  // (a) Existing account with Owner role -> promoted to role 5 + audit logged
  activeDiscordId = '999999999999999901';
  activeRoles = [verifyRoleId, ownerRoleId];
  const { session: ownerSess } = await loginAndTicket();
  assert.equal(db.users.get(10).role, OWNER_ADMIN_LEVEL);
  assert.equal(db.auditLogs.at(-1).action, 'owner_promote');

  // (b) Role 1564133160013267024 removed from previously auto-promoted Owner -> auto-revoked to 0 on /resume
  activeRoles = [verifyRoleId];
  const resumeRes = await post('/resume', { session: ownerSess });
  assert.equal(resumeRes.status, 200);
  assert.equal(db.users.get(10).role, 0);
  assert.equal(db.auditLogs.at(-1).action, 'owner_revoke');

  // (c) Brand-new account with Owner role -> created & immediately promoted to Owner (5)
  activeDiscordId = '999999999999999999';
  activeRoles = [verifyRoleId, ownerRoleId];
  await loginAndTicket();
  const newUser = [...db.users.values()].find(u => u.discord_id === '999999999999999999');
  assert.ok(newUser);
  assert.equal(newUser.role, OWNER_ADMIN_LEVEL);

  // (d) Regular player without Owner role trying to spoof Owner claims -> stays role 0
  activeDiscordId = '999999999999999904';
  activeRoles = [verifyRoleId];
  await loginAndTicket({ isOwner: true, ownerRoleEnabled: true, role: 5, admin: true });
  assert.equal(db.users.get(40).role, 0);

  // (e) Manual staff below Owner (Lv.3) without Owner role -> stays role 3
  activeDiscordId = '999999999999999902';
  activeRoles = [verifyRoleId];
  await loginAndTicket();
  assert.equal(db.users.get(20).role, 3);

  // (f) Manual Owner (Lv.5 without prior discord_owner/owner_promote audit) without Owner role -> preserved at 5
  activeDiscordId = '999999999999999903';
  activeRoles = [verifyRoleId];
  await loginAndTicket();
  assert.equal(db.users.get(30).role, OWNER_ADMIN_LEVEL);

  // (g) syncOwnerRole with autoRevoke=false does not demote even auto-promoted Owner
  await syncOwnerRole(db, { userId: 10, discordId: '999999999999999901', isOwner: true, autoRevoke: false, log: silentLog });
  assert.equal(db.users.get(10).role, OWNER_ADMIN_LEVEL);
  await syncOwnerRole(db, { userId: 10, discordId: '999999999999999901', isOwner: false, autoRevoke: false, log: silentLog });
  assert.equal(db.users.get(10).role, OWNER_ADMIN_LEVEL);
});
