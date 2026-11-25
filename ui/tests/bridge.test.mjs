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
