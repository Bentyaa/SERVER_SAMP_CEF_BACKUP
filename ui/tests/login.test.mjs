import test from "node:test";
import assert from "node:assert/strict";
import { DB_OFFLINE_HINT, initLoginApp, resolvePlayerHintAfterResult } from "../src/pages/login/login.js";

function createMockElement(initialClasses = []) {
  const classes = new Set(initialClasses);
  const listeners = new Map();
  const attrs = new Map();
  return {
    value: "",
    textContent: "",
    disabled: false,
    required: false,
    get className() {
      return [...classes].join(" ");
    },
    set className(val) {
      classes.clear();
      for (const token of String(val || "").split(/\s+/).filter(Boolean)) {
        classes.add(token);
      }
    },
    classList: {
      add: (...names) => names.forEach((n) => classes.add(n)),
      remove: (...names) => names.forEach((n) => classes.delete(n)),
      toggle: (name, force) => {
        const shouldHave = force === undefined ? !classes.has(name) : Boolean(force);
        if (shouldHave) classes.add(name);
        else classes.delete(name);
      },
      contains: (name) => classes.has(name),
    },
    setAttribute: (k, v) => attrs.set(k, String(v)),
    getAttribute: (k) => attrs.get(k),
    addEventListener: (ev, fn) => {
      if (!listeners.has(ev)) listeners.set(ev, []);
      listeners.get(ev).push(fn);
    },
    dispatch: (ev, payload = {}) => {
      for (const fn of listeners.get(ev) || []) {
        fn({ preventDefault() {}, ...payload });
      }
    },
  };
}

function createLoginHarness() {
  const elements = {
    tabLogin: createMockElement(["active"]),
    tabRegister: createMockElement(),
    authForm: createMockElement(),
    usernameInput: createMockElement(),
    passwordInput: createMockElement(),
    confirmField: createMockElement(["hidden"]),
    confirmInput: createMockElement(),
    submitBtn: createMockElement(),
    statusBox: createMockElement(["status-box", "hidden"]),
    playerHint: createMockElement(),
    serverTitle: createMockElement(),
    mockBanner: createMockElement(["hidden"]),
  };

  const handlers = new Map();
  const emitted = [];

  const bridge = {
    isCefRuntime: () => true,
    emitCef: (eventName, ...args) => emitted.push([eventName, ...args]),
    onCef: (eventName, cb) => handlers.set(eventName, cb),
    simulateServerEvent: (eventName, ...args) => {
      const cb = handlers.get(eventName);
      if (cb) cb(...args);
    },
  };

  const doc = {
    getElementById: (id) => elements[id] || null,
  };

  initLoginApp({ doc, bridge });
  return { elements, bridge, emitted };
}

test("Skenario 1 (DB mati saja): auth:init lalu error DB tidak menampilkan 'Akun ditemukan' bersamaan", () => {
  const { elements, bridge, emitted } = createLoginHarness();
  assert.deepEqual(emitted, [["auth:ui_ready"]]);

  bridge.simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  bridge.simulateServerEvent(
    "auth:result",
    false,
    "Database MySQL belum aktif. Jalankan MySQL dan konfigurasi server/scriptfiles/db.ini."
  );

  assert.equal(elements.statusBox.classList.contains("hidden"), false);
  assert.match(elements.statusBox.textContent, /Database MySQL belum aktif/i);
  assert.equal(elements.playerHint.textContent, DB_OFFLINE_HINT);
  assert.equal(/ditemukan/i.test(elements.playerHint.textContent), false);
});

test("Skenario 2 (DB hidup saja): init bersih, error sandi, ketik ulang bersihkan status, lalu sukses", () => {
  const { elements, bridge, emitted } = createLoginHarness();

  bridge.simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  assert.equal(elements.statusBox.classList.contains("hidden"), true);
  assert.equal(elements.statusBox.textContent, "");
  assert.match(elements.playerHint.textContent, /Akun Budi_Santoso ditemukan/i);

  elements.passwordInput.value = "salah123";
  elements.authForm.dispatch("submit");
  assert.deepEqual(emitted.at(-1), ["auth:login", "Budi_Santoso", "salah123"]);
  assert.equal(elements.submitBtn.disabled, true);

  bridge.simulateServerEvent("auth:result", false, "Kata sandi salah.");
  assert.equal(elements.submitBtn.disabled, false);
  assert.equal(elements.statusBox.classList.contains("hidden"), false);
  assert.equal(elements.statusBox.textContent, "Kata sandi salah.");
  assert.match(elements.playerHint.textContent, /Akun Budi_Santoso ditemukan/i);

  // Mengetik ulang di input sandi membersihkan pesan error lama
  elements.passwordInput.value = "benar123";
  elements.passwordInput.dispatch("input");
  assert.equal(elements.statusBox.classList.contains("hidden"), true);
  assert.equal(elements.statusBox.textContent, "");

  elements.authForm.dispatch("submit");
  bridge.simulateServerEvent("auth:result", true, "Selamat datang kembali!");
  assert.equal(elements.statusBox.classList.contains("hidden"), false);
  assert.equal(elements.statusBox.textContent, "Selamat datang kembali!");
  assert.equal(elements.playerHint.textContent, "Autentikasi berhasil. Memuat daftar karakter...");
  assert.equal(elements.passwordInput.value, "");
});

test("Skenario 3 (DB mati lalu hidup): pesan error DB lama di statusBox & playerHint dibersihkan", () => {
  const { elements, bridge } = createLoginHarness();

  // Fase 1: DB mati
  bridge.simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  bridge.simulateServerEvent(
    "auth:result",
    false,
    "Database MySQL belum aktif. Jalankan MySQL dan konfigurasi server/scriptfiles/db.ini."
  );
  assert.equal(elements.statusBox.classList.contains("hidden"), false);
  assert.equal(elements.playerHint.textContent, DB_OFFLINE_HINT);

  // Fase 2a: DB hidup kembali dan server mengirim auth:init baru -> pesan lama bersih total
  bridge.simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  assert.equal(elements.statusBox.classList.contains("hidden"), true);
  assert.equal(elements.statusBox.textContent, "");
  assert.match(elements.playerHint.textContent, /Akun Budi_Santoso ditemukan/i);
  assert.equal(/belum aktif/i.test(elements.playerHint.textContent), false);

  // Fase 2b: DB sempat mati lagi, lalu hidup tanpa auth:init ulang dan merespons error non-DB
  bridge.simulateServerEvent("auth:result", false, "Database MySQL belum aktif.");
  assert.equal(elements.playerHint.textContent, DB_OFFLINE_HINT);

  bridge.simulateServerEvent("auth:result", false, "Kata sandi salah.");
  assert.equal(elements.statusBox.textContent, "Kata sandi salah.");
  assert.match(elements.playerHint.textContent, /Akun Budi_Santoso ditemukan/i);
  assert.equal(/belum aktif/i.test(elements.playerHint.textContent), false);
});

test("resolvePlayerHintAfterResult pure helper tetap menangani seluruh transisi", () => {
  const initHint = "Akun Budi_Santoso ditemukan. Silakan masukkan kata sandi Anda.";
  assert.equal(
    resolvePlayerHintAfterResult(false, "Database MySQL belum aktif.", initHint, initHint),
    DB_OFFLINE_HINT
  );
  assert.equal(
    resolvePlayerHintAfterResult(false, "Kata sandi salah.", DB_OFFLINE_HINT, initHint),
    initHint
  );
  assert.equal(
    resolvePlayerHintAfterResult(true, "Berhasil masuk!", DB_OFFLINE_HINT, initHint),
    "Autentikasi berhasil. Memuat daftar karakter..."
  );
});
