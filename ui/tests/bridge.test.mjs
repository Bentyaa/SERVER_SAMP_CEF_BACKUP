import test from "node:test";
import assert from "node:assert/strict";
import {
  clearMockState,
  emitCef,
  getMockEmittedEvents,
  isCefRuntime,
  onCef,
  simulateServerEvent,
} from "../src/bridge/cef-bridge.js";

test("cef-bridge bekerja di Mock Mode tanpa window.cef", () => {
  clearMockState();
  assert.equal(isCefRuntime(), false);

  let received = null;
  onCef("auth:result", (ok, msg) => {
    received = { ok, msg };
  });

  const emittedLive = emitCef("auth:login", "Budi_Santoso", "rahasia123");
  assert.equal(emittedLive, false);
  const events = getMockEmittedEvents();
  assert.equal(events.length, 1);
  assert.equal(events[0].eventName, "auth:login");
  assert.deepEqual(events[0].args, ["Budi_Santoso", "rahasia123"]);

  const delivered = simulateServerEvent("auth:result", true, "Berhasil masuk");
  assert.equal(delivered, 1);
  assert.deepEqual(received, { ok: true, msg: "Berhasil masuk" });
});

test("cef-bridge meneruskan ke globalThis.cef saat runtime CEF aktif", () => {
  const calls = [];
  globalThis.cef = {
    on(name, cb) {
      calls.push({ kind: "on", name, cb });
    },
    emit(name, ...args) {
      calls.push({ kind: "emit", name, args });
    },
  };

  try {
    assert.equal(isCefRuntime(), true);
    const handler = () => {};
    onCef("hud:money", handler);
    const ok = emitCef("inv:use", 2);
    assert.equal(ok, true);
    assert.equal(calls.length, 2);
    assert.equal(calls[0].kind, "on");
    assert.equal(calls[0].name, "hud:money");
    assert.deepEqual(calls[1], { kind: "emit", name: "inv:use", args: [2] });
  } finally {
    delete globalThis.cef;
  }
});

test("Chat idle hides the entire wrapper, focus cancels the timer, new messages restart it", async (t) => {
  const {readFileSync} = await import("node:fs");
  const css = readFileSync(new URL("../src/pages/chat/chat.css",import.meta.url),"utf8");
  assert.match(css,/\.chat-wrapper\.faded\s*\{\s*opacity:\s*0;/);
  const classes = new Set();
  const element = {
    style:{},value:"",focus(){},blur(){},addEventListener(){},appendChild(){},append(){},
    classList:{add:x=>classes.add(x),remove:(...xs)=>xs.forEach(x=>classes.delete(x)),toggle(){}},
  };
  const doc = {getElementById:()=>element,createElement:()=>element,querySelectorAll:()=>[]};
  const prev = {requestAnimationFrame:globalThis.requestAnimationFrame,document:globalThis.document,window:globalThis.window,cef:globalThis.cef};
  const events={};
  t.mock.timers.enable({apis:["setTimeout"]});
  try {
    Object.assign(globalThis,{requestAnimationFrame:fn=>fn(),document:doc,window:element,cef:{on:(k,f)=>events[k]=f,emit(){}}});
    await import("../src/pages/chat/chat.js");
    t.mock.timers.tick(14000);
    assert.ok(classes.has("faded"));
    events["chat:push"]("all","default","Test","","message");
    assert.ok(!classes.has("faded"));
    events["chat:focus"](1);
    t.mock.timers.tick(15000);
    assert.ok(!classes.has("faded"));
    events["chat:focus"](0);
    t.mock.timers.tick(14000);
    assert.ok(classes.has("faded"));
  } finally { Object.assign(globalThis,prev); }
});
