import test from 'node:test';
import assert from 'node:assert/strict';
import { createHash, randomBytes } from 'node:crypto';
import { once } from 'node:events';
import { makeAuth, resolveAccount, roleGate } from '../src/oauth.js';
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
