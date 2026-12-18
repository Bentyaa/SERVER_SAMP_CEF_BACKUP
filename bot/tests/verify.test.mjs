import { test } from 'node:test';
import assert from 'node:assert/strict';
import { verification, admin } from '../src/verify.js';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

test('verify panel persists id, serializes sync and assigns only the configured reaction', async t => {
  const tmp = await mkdtemp(join(tmpdir(), 'evo-verify-'));
  t.after(() => rm(tmp,{recursive:true,force:true}));
  let sent=0, added=0, fetched=0;
  const role={id:'v', editable:true, permissions:{bitfield:0n}};
  const guild={id:'g',roles:{fetch:async()=>role}, members:{fetch:async()=>({
    user:{bot:false},roles:{cache:new Map(),add:async r=>{assert.equal(r.id,'v');added++;}}
  })}};
  const msg={id:'m',channelId:'c',guild,author:{id:'bot'},edit:async()=>msg,react:async()=>{}};
  const channel={guildId:'g',guild,messages:{fetch:async o=>o.message?msg:{find:()=>undefined,size:0}},
    send:async data=>{sent++;return Object.assign(msg,data);}};
  const create=()=>verification({user:{id:'bot'},channels:{fetch:async()=>channel}},
    {DISCORD_GUILD_ID:'g',VERIFY_ROLE_ID:'v',VERIFY_CHANNEL_ID:'c'},join(tmp,'panel'));
  const a=create();
  await Promise.all([a.sync(),a.sync()]);
  const b=create();
  await b.sync();
  assert.equal(sent,1);
  const reaction={partial:true,fetch:async()=>{fetched++;},message:msg,emoji:{name:'✅'}};
  await b.add({...reaction,emoji:{name:'❌'}},{id:'u'});
  await b.add({...reaction,message:{...msg,id:'other'}},{id:'u'});
  await b.add(reaction,{id:'u'});
  assert.equal(fetched,1);
  assert.equal(added,1);
  assert.equal(admin({}),false);
});
