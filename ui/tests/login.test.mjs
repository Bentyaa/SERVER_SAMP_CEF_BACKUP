import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import { initDiscord } from "../src/pages/login/login.js";
import { defaults, validateKeys, initPreferences } from "../src/pages/pause/preferences.js";

const read = path => fs.readFileSync(new URL(path, import.meta.url), "utf8");

test("Discord gate has no client identity or password fallback", () => {
  const nodes = { headline: {}, message: {}, instructions: {hidden:true} };
  const sent = [];
  let fail, timeout;
  initDiscord({getElementById:id=>nodes[id]}, {setTimeout:fn=>{timeout=fn;}}, {
    onCef:(name,fn)=>{assert.equal(name,"auth:failed");fail=fn;}, emitCef:(...args)=>sent.push(args)
  });
  assert.deepEqual(sent,[["auth:ui_ready"]]);
  for (const fn of [fail,timeout]) {
    nodes.instructions.hidden=true;
    fn();
    assert.equal(nodes.instructions.hidden,false);
  }
  assert.doesNotMatch(read("../src/pages/login/index.html"), /<form|password|discord_id/i);
  assert.doesNotMatch(read("../../server/src/cef/cef_bridge.inc"), /auth:login|auth:register/);
  const auth = read("../../server/src/auth/auth_system.inc");
  for (const check of ["consumed_at IS NULL","expires_at>UTC_TIMESTAMP()", "cache_affected_rows() != 1","challenge=UNHEX","gSessionEpoch","127.0.0.1"]) assert.ok(auth.includes(check));
});

test("Only active character is selectable and protected spawn contexts override preferences",()=>{
  const pawn=read("../../server/src/character/char_system.inc");
  assert.match(pawn,/c.user_id=%d AND c.archived_at IS NULL/);
  assert.match(pawn,/!knocked && !jailRem && !icJailRem/);
  assert.match(pawn,/spawnChoice < 0 \|\| spawnChoice > 2/);
  assert.equal(read("../src/pages/charselect/index.html").match(/data-spawn=/g).length,3);
  assert.match(read("../src/pages/charselect/charselect.js"),/showView\(state.characters.length \? "list" : "create"\)/);
});

test("Binding validator mirrors Pawn defaults and rejects conflicting/reserved keys",()=>{
  assert.equal(validateKeys(defaults),"");
  assert.equal(defaults[6],18);
  assert.ok(validateKeys(defaults.with(6,2)));
  const pawn = read("../../server/src/cef/evo_keys.inc");
  assert.ok(pawn.includes(defaults.join(",")));
  assert.match(pawn,/i != EK_RADIO && i != EK_BELT/);
  assert.match(read("../../server/src/cef/cef_bridge.inc"),/Evo_Capture\(playerid, hotbarActive\)/);
  for (const key of [113, 90, 115, 117, 65, 27, 199, 0]) assert.ok(validateKeys([key,...defaults.slice(1)]));
  assert.ok(validateKeys(defaults.with(2,118)));
  assert.equal(validateKeys(defaults.with(6,89)),"");
});

test("Device changes stay local, keys persist per account and reset to defaults",()=>{
  const els={}, handlers={}, events=[], cache = new Map();
  const elem = () => ({children:[],classList:{toggle(){}},appendChild(x){this.children.push(x);},addEventListener(k,f){this[k]=f;}});
  const get = id=>els[id]??=elem();
  const win={addEventListener(k,f){this[k]=f;},localStorage:{setItem:(k,v)=>cache.set(k,v), getItem:k=>cache.get(k)}};
  const tab=initPreferences({getElementById:get,createElement:elem},win,{
    onCef:(k,f)=>{handlers[k]=f;},emitCef:(...args)=>events.push(args)
  });
  let timeout;
  win.setTimeout = f => { timeout = f; return 1; };
  win.clearTimeout = () => { timeout = null; };
  tab("display");
  assert.deepEqual(events.pop(),["evo:preferences","{}"]);
  timeout();
  assert.equal(get("applyDevice").disabled,true);
  assert.equal(get("retryDevice").hidden,false);
  assert.match(get("deviceNote").textContent,/IPC/);
  get("retryDevice").onclick();
  assert.deepEqual(events.pop(),["evo:preferences","{}"]);
  handlers["evo:pending"]();
  timeout();
  assert.match(get("deviceNote").textContent,/GTA belum/);
  get("retryDevice").onclick();
  assert.deepEqual(events.pop(),["evo:preferences","{}"]);
  handlers["evo:device"](JSON.stringify({brightness:256,distance:12,sfx:44,music:23,resolution:7,aa:1,modes:[[7,1280,720],[8,1920,1080]]}));
  assert.match(get("deviceNote").textContent,/client.dll aktif/);
  assert.equal(get("applyDevice").disabled,false);
  get("resolution").value=1;
  get("applyDevice").onclick();
  const [name,raw]=events.pop();
  assert.equal(name,"evo:preferences");
  assert.equal(JSON.parse(raw).resolution,8);
  handlers["evo:device"](JSON.stringify({error:"Mode tidak tersedia"}));
  assert.equal(get("applyDevice").disabled,false);
  assert.equal(get("deviceNote").textContent,"Mode tidak tersedia");
  handlers["pause:keys"](5,defaults.join(),1);
  tab("keys");
  assert.equal(get("bindRows").children[6].children[0].textContent,"ALT + RMB");
  get("bindRows").children[0].children[0].click();
  win.keydown({keyCode:89,preventDefault(){},stopImmediatePropagation(){}});
  get("saveKeys").onclick();
  const next=defaults.with(0,89).join();
  assert.deepEqual(events.pop(),["pause:saveKeys",next]);
  handlers["pause:keys"](5,next,1);
  assert.equal(cache.get("evo.keys.5"),next);
  get("resetKeys").onclick();
  get("saveKeys").onclick();
  assert.deepEqual(events.pop(),["pause:saveKeys",defaults.join()]);
});
