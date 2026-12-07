import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  HOUSE_PRESETS,
  PROP_TYPE_META,
  filterMyProperties,
  formatUsd,
  initPropertyPage,
  renderKeyRowElement,
  renderMyPropertyCardElement,
  renderPresetCardElement,
  validateGuestInput,
  validatePropertyName,
} from "../src/pages/property/property.js";
import { BLIP_CATEGORIES, BLIP_TYPES, CITY_LANDMARKS } from "../src/shared/map-data.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createFakeElement(tag = "div") {
  const classes = new Set();
  const listeners = new Map();
  const attrs = new Map();
  const children = [];

  const el = {
    tagName: tag.toUpperCase(),
    value: "",
    type: "",
    disabled: false,
    children,
    _text: "",
    get textContent() {
      return this._text;
    },
    set textContent(v) {
      this._text = String(v ?? "");
      if (this._text === "") children.length = 0;
    },
    get className() {
      return [...classes].join(" ");
    },
    set className(val) {
      classes.clear();
      for (const token of String(val || "").split(/\s+/).filter(Boolean)) classes.add(token);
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
    getAttribute: (k) => attrs.get(k) ?? null,
    appendChild: (c) => {
      children.push(c);
      return c;
    },
    addEventListener: (ev, fn) => {
      if (!listeners.has(ev)) listeners.set(ev, []);
      listeners.get(ev).push(fn);
    },
    dispatch: (ev, payload = {}) => {
      for (const fn of listeners.get(ev) || []) {
        fn({ preventDefault() {}, stopPropagation() {}, target: el, ...payload });
      }
    },
    querySelectorAll: () => [],
    closest: (sel) => (sel === "[data-filter]" && attrs.has("data-filter") ? el : null),
  };

  Object.defineProperty(el, "innerHTML", {
    get() {
      return "";
    },
    set() {
      throw new Error("XSS VIOLATION: innerHTML dilarang pada halaman properti!");
    },
  });

  return el;
}

function createBridgeMock() {
  const handlers = new Map();
  const emitted = [];
  return {
    emitted,
    isCefRuntime: () => true,
    emitCef: (ev, ...args) => emitted.push([ev, ...args]),
    onCef: (ev, cb) => handlers.set(ev, cb),
    simulateServerEvent: (ev, ...args) => {
      const cb = handlers.get(ev);
      if (cb) cb(...args);
    },
  };
}

test("PROP-01 — Struktur UI CEF property (1024): 0 innerHTML, 0 backdrop-filter, 0 infinite, 0 <select>, 0 confirm", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/property/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/property/property.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/property/property.js"), "utf8");

  const jsNoComments = js.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/\binnerHTML\s*=|\binsertAdjacentHTML\s*\(/i.test(jsNoComments), false, "property.js wajib 0 innerHTML / insertAdjacentHTML");
  assert.equal(/window\.confirm|window\.alert|\bconfirm\s*\(/i.test(jsNoComments), false, "property.js wajib 0 window.confirm/alert");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "property.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(css.replace(/\/\*[\s\S]*?\*\//g, "")), false, "property.css wajib 0 animasi infinite");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "property/index.html wajib 0 <select>");
  assert.ok(html.includes("glass-card glass-card--flat"), "Panel properti wajib memakai .glass-card.glass-card--flat (0 blur aktif)");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);

  for (const [label, content] of [["html", html], ["css", css], ["js", js]]) {
    assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(content), false, `property ${label} bebas FiveM`);
    assert.equal(/https?:\/\/(?!cef\/)/i.test(content), false, `property ${label} wajib 0 link eksternal`);
  }
});

test("PROP-02 — Helper validasi, 6 preset rumah, dan renderer pure-DOM tahan XSS", () => {
  assert.equal(formatUsd(10000), "$10.000");
  assert.equal(formatUsd(1250000), "$1.250.000");
  assert.equal(HOUSE_PRESETS.length, 6);
  assert.equal(Object.keys(PROP_TYPE_META).length, 4);

  assert.equal(validatePropertyName("ab").ok, false);
  assert.equal(validatePropertyName("x".repeat(49)).ok, false);
  assert.equal(validatePropertyName("Villa Vinewood #1").ok, true);

  assert.equal(validateGuestInput("   ").ok, false);
  assert.equal(validateGuestInput("12").ok, true);
  assert.equal(validateGuestInput("Budi_Santoso").ok, true);

  const sampleList = [
    { type: "house", id: 1, name: "Rumah A" },
    { type: "rusun", id: 2, name: "Rusun East LS #2" },
    { type: "gudang", id: 1, name: "Gudang Willowfield" },
    { type: "garage", id: 1, name: "Garasi Pribadi #1" },
  ];
  assert.equal(filterMyProperties(sampleList, "all").length, 4);
  assert.equal(filterMyProperties(sampleList, "rusun").length, 1);
  assert.equal(filterMyProperties(sampleList, "gudang")[0].name, "Gudang Willowfield");

  const fakeDoc = { createElement: (t) => createFakeElement(t) };
  const xss = '<img src=x onerror="alert(1)"><script>pwn()</script>';

  const keyRow = renderKeyRowElement(fakeDoc, { charId: 77, name: xss }, { canRevoke: true });
  assert.equal(keyRow.children[0].children[0].textContent, xss);

  const cardEl = renderMyPropertyCardElement(fakeDoc, {
    type: "house",
    id: 9,
    name: xss,
    role: "owner",
    locked: true,
    price: 50000,
    rentText: "Permanen",
  });
  assert.equal(cardEl.children[1].textContent, xss);

  const presetEl = renderPresetCardElement(fakeDoc, HOUSE_PRESETS[2], { isCurrent: true });
  assert.equal(presetEl.classList.contains("is-current"), true);
  assert.equal(presetEl.children[1].disabled, true);
});

test("PROP-03 — Interaksi controller CEF: Detail Rumah, Kunci Tamu, 2-Klik Jual, Sewa Rusun (Bank), MyList GPS, & ESC", () => {
  const ids = [
    "mockBanner", "propTypeBadge", "propLockBadge", "propTitle", "propSubtitle",
    "propCashVal", "propBankVal", "btnSwitchMyList", "btnCloseProp", "propFeedback",
    "viewDetail", "viewMyList", "tabBtnOverview", "tabBtnKeys", "tabBtnSettings",
    "tabPanelOverview", "tabPanelKeys", "tabPanelSettings", "detOwnerVal", "detPriceLabel",
    "detPriceVal", "detRentVal", "detCapLabel", "detCapVal", "walletPickerBox",
    "walletPickerHint", "btnWalletCash", "btnWalletBank", "detPrimaryActions", "keysFormCard",
    "inputKeyTarget", "btnAddKey", "keysCountBadge", "keysList", "setStorageTitle",
    "setStorageDesc", "btnSettingsOpenStorage", "renameSection", "inputPropName",
    "btnSavePropName", "interiorSection", "interiorFeeDesc", "btnRenovCash", "btnRenovBank",
    "interiorPresetsGrid", "dangerSection", "dangerTitle", "dangerDesc", "btnDangerAction",
    "myListFilterPills", "myListCountBadge", "myPropertiesGrid",
  ];
  const elMap = Object.fromEntries(ids.map((id) => [id, createFakeElement("div")]));
  const docListeners = new Map();
  const doc = {
    getElementById: (id) => elMap[id] || null,
    createElement: (tag) => createFakeElement(tag),
    addEventListener: (ev, fn) => {
      if (!docListeners.has(ev)) docListeners.set(ev, []);
      docListeners.get(ev).push(fn);
    },
  };
  const win = {};
  const bridge = createBridgeMock();

  const ctrl = initPropertyPage({ doc, win, bridge });
  assert.deepEqual(bridge.emitted[0], ["prop:ui_ready"]);

  // 1. State Detail Rumah (pemilik berada di dalam interior)
  bridge.simulateServerEvent("prop:state", JSON.stringify({
    mode: "detail",
    cash: 15000,
    bank: 250000,
    renovFee: 2500,
    detail: {
      type: "house",
      id: 3,
      name: "Rumah Vinewood",
      owned: true,
      ownerName: "Andi_Wijaya",
      isOwner: true,
      hasKey: false,
      locked: false,
      isInside: true,
      isNear: true,
      price: 100000,
      sellRefund: 50000,
      rentRemSec: 0,
      rentText: "Kepemilikan Permanen",
      vaultSlots: 25,
      vaultKg: 150,
      garageUsed: 0,
      garageMax: 0,
      housePreset: 3,
      x: 1200.0,
      y: -900.0,
      z: 42.0,
      keys: [{ charId: 55, name: "Rina_Putri" }],
    },
    myProperties: [],
  }));

  assert.equal(elMap.propTitle.textContent, "Rumah Vinewood");
  assert.equal(elMap.tabBtnKeys.classList.contains("hidden"), false, "Tab Kunci wajib aktif untuk Rumah");
  assert.equal(elMap.keysCountBadge.textContent, "1 / 5");
  assert.equal(elMap.interiorPresetsGrid.children.length, 6, "6 kartu preset interior wajib ter-render");

  // Tambah kunci tamu
  elMap.inputKeyTarget.value = "7";
  elMap.btnAddKey.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:key_add", 3, "7"]);

  // Ubah nama properti
  elMap.inputPropName.value = "Villa Impian";
  elMap.btnSavePropName.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:set_name", "house", 3, "Villa Impian"]);

  // Konfirmasi 2-klik Jual Rumah (klik pertama hanya arm, klik kedua emit sell)
  const countBeforeSell = bridge.emitted.length;
  elMap.btnDangerAction.dispatch("click");
  assert.equal(bridge.emitted.length, countBeforeSell, "Klik pertama tombol Jual tidak boleh langsung mengirim event sell");
  elMap.btnDangerAction.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:action", "sell", "house", 3, ""]);

  // 2. State Detail Rusun tersedia -> pilih Bank -> Sewa
  bridge.simulateServerEvent("prop:state", JSON.stringify({
    mode: "detail",
    cash: 2000,
    bank: 50000,
    renovFee: 2500,
    detail: {
      type: "rusun",
      id: 2,
      name: "Rusun East LS #2",
      owned: false,
      ownerName: "",
      isOwner: false,
      hasKey: false,
      locked: true,
      isInside: false,
      isNear: true,
      price: 10000,
      sellRefund: 0,
      rentRemSec: 0,
      rentText: "30 Hari / Periode",
      vaultSlots: 20,
      vaultKg: 80,
      garageUsed: 0,
      garageMax: 0,
      housePreset: 0,
      x: 2223.94,
      y: -1180.60,
      z: 25.89,
      keys: [],
    },
    myProperties: [],
  }));
  assert.equal(elMap.tabBtnKeys.classList.contains("hidden"), true, "Tab Kunci wajib tersembunyi untuk Rusun");
  assert.equal(
    elMap.detPrimaryActions.children.some((b) => /Masuk/i.test(b.textContent)),
    false,
    "Rusun belum disewa tidak boleh menampilkan tombol Masuk Rusun"
  );
  elMap.btnWalletBank.dispatch("click");
  const rentBtn = elMap.detPrimaryActions.children[0];
  rentBtn.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:action", "buy", "rusun", 2, "bank"]);

  // 2b. State Detail Gudang disewa oleh pemain (akses langsung di gerbang luar tanpa interior)
  assert.equal(PROP_TYPE_META.gudang.hasInterior, false, "Gudang tidak memiliki interior");
  assert.equal(PROP_TYPE_META.gudang.hasLock, false, "Gudang tidak memiliki kunci pintu");
  bridge.simulateServerEvent("prop:state", JSON.stringify({
    mode: "detail",
    cash: 2000,
    bank: 40000,
    renovFee: 2500,
    detail: {
      type: "gudang",
      id: 1,
      name: "Gudang Willowfield",
      owned: true,
      ownerName: "Bent_Cassano",
      isOwner: true,
      hasKey: false,
      locked: false,
      isInside: false,
      isNear: true,
      price: 10000,
      sellRefund: 0,
      rentRemSec: 86400 * 29,
      rentText: "29 hari 0 jam",
      vaultSlots: 30,
      vaultKg: 300,
      garageUsed: 0,
      garageMax: 0,
      housePreset: 0,
      x: 2075.63,
      y: -2033.33,
      z: 13.55,
      keys: [],
    },
    myProperties: [],
  }));
  assert.equal(elMap.propLockBadge.textContent, "DISEWA");
  assert.equal(elMap.btnSettingsOpenStorage.disabled, false, "Buka Gudang aktif langsung di gerbang luar");
  const openGudangBtn = elMap.detPrimaryActions.children.find((b) => /Buka Gudang/i.test(b.textContent));
  assert.ok(openGudangBtn, "Tombol Buka Gudang wajib tersedia langsung di gerbang luar untuk penyewa");
  openGudangBtn.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:action", "open_vault", "gudang", 1, ""]);
  assert.equal(
    elMap.detPrimaryActions.children.some((b) => /Masuk|Kunci/i.test(b.textContent)),
    false,
    "Gudang tidak boleh menampilkan tombol Masuk interior maupun Kunci Pintu"
  );

  // 3. State Mode Properti Saya (/properti) + Pasang GPS
  bridge.simulateServerEvent("prop:state", JSON.stringify({
    mode: "mylist",
    cash: 5000,
    bank: 40000,
    detail: null,
    myProperties: [
      { type: "gudang", id: 1, name: "Gudang Willowfield", role: "tenant", locked: false, price: 10000, rentText: "29 hari 23 jam", x: 2075.63, y: -2033.33, z: 13.55 },
    ],
  }));
  assert.equal(elMap.viewMyList.classList.contains("hidden"), false);
  assert.equal(elMap.myPropertiesGrid.children.length, 1);
  const firstCard = elMap.myPropertiesGrid.children[0];
  const btnGps = firstCard.children[3].children[0];
  btnGps.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["prop:action", "gps", "gudang", 1, ""]);

  // 4. ESC menutup panel
  for (const fn of docListeners.get("keydown") || []) {
    fn({ key: "Escape" });
  }
  assert.deepEqual(bridge.emitted.at(-1), ["prop:close"]);
  assert.ok(ctrl);
});

test("PROP-04 — Audit Statis Pawn Properti: 0 %s SQL, buffer aman, 0 gettime/mysql_query/SCM, Econ_*, isolasi VW, ox_target & ESC", () => {
  const propFiles = [
    "server/src/properties/prop_config.inc",
    "server/src/properties/prop_house.inc",
    "server/src/properties/prop_rusun.inc",
    "server/src/properties/prop_gudang.inc",
    "server/src/properties/prop_garage.inc",
    "server/src/properties/prop_core.inc",
    "server/src/properties/prop_cef.inc",
    "server/src/properties/prop_cmds.inc",
    "server/src/properties/prop_system.inc",
  ];

  for (const rel of propFiles) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");

    assert.equal(/\bmysql_query\s*\(/i.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\bgettime\s*\(/i.test(code), false, `${rel} dilarang memakai gettime()`);
    assert.equal(/\bSendClientMessage\s*\(/i.test(code), false, `${rel} wajib 0 SendClientMessage (pakai Hud_Notify)`);
    assert.equal(/\bGivePlayerMoney\s*\(/i.test(code), false, `${rel} dilarang memakai GivePlayerMoney langsung`);
    assert.equal(/\[pCash\]\s*[+\-]?=(?!=)|\[pBank\]\s*[+\-]?=(?!=)/.test(code), false, `${rel} dilarang mutasi pCash/pBank langsung`);
    assert.equal(/\b19605\b|\b19606\b/.test(code), false, `${rel} wajib 0 marker kerucut merah 19605/19606`);
    assert.equal(/\bShowPlayerDialog\s*\(/i.test(code), false, `${rel} wajib 0 ShowPlayerDialog`);

    // Cek 0 %s di mysql_format dan ukuran buffer memadai
    const lines = raw.split(/\r?\n/);
    const sizes = new Map();
    for (let i = 0; i < lines.length; i++) {
      for (const dm of lines[i].matchAll(/\b([A-Za-z_]\w*)\[(\d+)\]/g)) {
        sizes.set(`${i}:${dm[1]}`, Number(dm[2]));
      }
    }
    const re = /mysql_format\s*\(\s*\w+\s*,\s*(\w+)\s*,\s*sizeof\s*\(\s*\1\s*\)\s*,([\s\S]*?)\);/g;
    let m;
    while ((m = re.exec(raw)) !== null) {
      const varName = m[1];
      const lineNo = raw.slice(0, m.index).split(/\r?\n/).length;
      const body = m[2];
      let fmtLen = 0;
      let idx = 0;
      while (idx < body.length) {
        while (idx < body.length && /[\s\\]/.test(body[idx])) idx++;
        if (body[idx] !== '"') break;
        idx++;
        while (idx < body.length && body[idx] !== '"') {
          if (body[idx] === "\\") idx++;
          fmtLen++;
          idx++;
        }
        if (body[idx] === '"') idx++;
      }
      const fmtBody = body.slice(0, idx);
      assert.equal(/%s/.test(fmtBody), false, `${rel}:${lineNo} dilarang memakai %s di mysql_format (gunakan %e)`);

      let bufSize = -1;
      for (let ln = lineNo - 1; ln >= Math.max(0, lineNo - 220); ln--) {
        if (sizes.has(`${ln}:${varName}`)) {
          bufSize = sizes.get(`${ln}:${varName}`);
          break;
        }
      }
      const eCount = (fmtBody.match(/%e/g) || []).length;
      const dCount = (fmtBody.match(/%d/g) || []).length;
      const minRequired = fmtLen + eCount * 48 + dCount * 10 + 32;
      assert.ok(bufSize >= minRequired, `Buffer mysql_format sempit di ${rel}:${lineNo} (${varName}[${bufSize}], butuh >= ${minRequired})`);
    }
  }

  // Namespace VW & Konstanta
  const propCfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_config.inc"), "utf8");
  assert.match(propCfg, /#define\s+PROP_VW_RUSUN_BASE\s+2000/);
  assert.match(propCfg, /#define\s+PROP_VW_HOUSE_BASE\s+3000/);
  assert.match(propCfg, /#define\s+PROP_VW_GUDANG_BASE\s+5000/);
  assert.match(propCfg, /#define\s+PROP_PRIV_GARAGE_ID_OFFSET\s+10000/);

  // Transaksi ekonomi atomik
  const houseInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_house.inc"), "utf8");
  const rusunInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_rusun.inc"), "utf8");
  const gudangInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_gudang.inc"), "utf8");
  const garageInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_garage.inc"), "utf8");
  assert.ok(houseInc.includes("Econ_Charge(") && houseInc.includes("Econ_Credit("));
  assert.ok(rusunInc.includes("Econ_Charge("));
  assert.ok(gudangInc.includes("Econ_Charge("));
  assert.ok(garageInc.includes("Econ_Charge(") && garageInc.includes("Econ_Credit(") && garageInc.includes("VehCef_OpenPrivateGarage("));

  // Perintah pemain & admin lengkap
  const cmdsInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_cmds.inc"), "utf8");
  for (const cmd of [
    "properti", "kunciprop", "customint",
    "addhouse", "edithouse", "deletehouse", "gotohouse",
    "addrusun", "editrusun", "gotorusun",
    "addgudang", "editgudang", "gotogudang",
    "addgarage", "editgarage", "gotopgarage",
  ]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(cmdsInc), `Command /${cmd} wajib ada di prop_cmds.inc`);
  }

  // Wiring ke config, cef_bridge (proteksi ESC), storage, vehicle, world_doors, oxtarget, helptext, main.pwn
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const storage = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/storage_system.inc"), "utf8");
  const vehCef = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/veh_cef.inc"), "utf8");
  const doors = fs.readFileSync(path.join(REPO_ROOT, "server/src/world/world_doors.inc"), "utf8");
  const ox = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const help = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/hud_helptext.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_PROPERTY\s+1024/);
  assert.match(cfg, /CEF_URL_PROPERTY\s+"http:\/\/cef\/rp_ui\/pages\/property\/index\.html"/);
  assert.ok(bridge.includes("CefBridge_OpenProperty") && bridge.includes("CefBridge_CloseProperty"));
  assert.ok(bridge.includes('"prop:action"') && bridge.includes("pLastModalCloseTick"));
  assert.ok(storage.includes("Storage_OpenPropertyVault") && storage.includes("Prop_IsNearOpenVault"));
  assert.ok(vehCef.includes("VehCef_OpenPrivateGarage") && vehCef.includes("VehWorld_TakeFromPrivateGarage"));
  assert.ok(doors.includes("Prop_TryDoorInteract"));
  assert.ok(ox.includes("Prop_MatchSurfaceHit") && ox.includes("Prop_GetTargetAccessState") && ox.includes("Prop_HandleOxTargetAction"));
  assert.ok(help.includes("pPropertyOpen") && help.includes("PROP_VW_RUSUN_BASE"));
  assert.ok(mainPwn.includes('#include "properties/prop_system.inc"') && mainPwn.includes("Prop_InitAll()"));

  // Penyesuaian pasca uji coba in-game (4 poin):
  // 1. Rusun, Rumah, & Gudang: 0 objek tambahan (CreateDynamicObject 2886/19918/2332)
  assert.equal(/CreateDynamicObject\s*\(/.test(rusunInc), false, "prop_rusun.inc wajib 0 CreateDynamicObject tambahan");
  assert.equal(/CreateDynamicObject\s*\(/.test(houseInc), false, "prop_house.inc wajib 0 CreateDynamicObject tambahan");
  assert.equal(/CreateDynamicObject\s*\(/.test(gudangInc), false, "prop_gudang.inc wajib 0 CreateDynamicObject tambahan");
  // Aturan akses ketat Rusun & Rumah (tanpa admin bypass saat belum disewa/dimiliki atau terkunci)
  const rusunEnterMatch = rusunInc.match(/stock\s+bool:PropRusun_Enter[\s\S]*?return true;\s*\}/);
  assert.ok(rusunEnterMatch && !rusunEnterMatch[0].includes("Econ_HasAdminLevel"), "PropRusun_Enter wajib blokir ketat tanpa admin bypass");
  const houseEnterMatch = houseInc.match(/stock\s+bool:PropHouse_Enter[\s\S]*?return true;\s*\}/);
  assert.ok(houseEnterMatch && !houseEnterMatch[0].includes("Econ_HasAdminLevel"), "PropHouse_Enter wajib blokir ketat tanpa admin bypass");

  // 2. Gudang: akses langsung di gerbang luar (0 PropGudang_Enter/Exit/ToggleLock, zone 36 ox_target)
  assert.equal(/PropGudang_Enter|PropGudang_Exit|PropGudang_ToggleLock/.test(gudangInc), false, "Gudang tidak boleh punya teleport interior / kunci pintu");
  assert.ok(ox.includes("case 36:") && ox.includes('"Sewa Gudang"') && ox.includes('"Buka Gudang"') && ox.includes('"Kelola Sewa Gudang"') && ox.includes('"Info Gudang"'));

  // 3. /properti HANYA membuka PropCef_OpenMyList (tidak pernah membuka detail properti sekitar)
  const cmdPropMatch = cmdsInc.match(/CMD:properti\s*\([\s\S]*?\n\}/);
  assert.ok(cmdPropMatch && cmdPropMatch[0].includes("PropCef_OpenMyList") && !cmdPropMatch[0].includes("PropCef_OpenDetail"),
    "CMD:properti dilarang membuka PropCef_OpenDetail untuk properti sekitar");

  // 4. PropCef_SendFeedback selalu mengirim prop:feedback DAN Hud_Notify + recovery DB + Help Text bersih
  const propCefInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/properties/prop_cef.inc"), "utf8");
  const fbMatch = propCefInc.match(/public\s+PropCef_SendFeedback[\s\S]*?return 1;\s*\}/);
  assert.ok(fbMatch && fbMatch[0].includes('"prop:feedback"') && fbMatch[0].includes("Hud_Notify(") && !/\belse\b/.test(fbMatch[0]),
    "PropCef_SendFeedback wajib selalu mengirim Hud_Notify toast selain prop:feedback");
  const econDbInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_db.inc"), "utf8");
  assert.ok(econDbInc.includes("Prop_OnEconDbErrorRecovery"), "economy_db.inc wajib memanggil Prop_OnEconDbErrorRecovery");
  assert.ok(help.includes("bidik Pintu Rusun") && help.includes("bidik Gerbang Gudang") && help.includes("bidik Lemari Brankas"),
    "hud_helptext.inc wajib memakai petunjuk bidik Pintu/Gerbang/Lemari (bukan Keypad)");
  assert.equal(/bidik Keypad Unit Rusun|bidik Keypad Gudang|bidik Keypad Rumah/.test(help), false, "hud_helptext.inc bebas teks Keypad untuk Rusun/Rumah/Gudang");
});

test("PROP-05 — Sinkronisasi map-data.js: Kompleks Rusun East LS, 2 Gudang Sewa, & bebas tumpang tindih Garasi Timur", () => {
  assert.ok(BLIP_TYPES.rusun && BLIP_TYPES.rusun.paths.length > 0, "BLIP_TYPES.rusun wajib memiliki ikon SVG");
  assert.ok(BLIP_TYPES.gudang && BLIP_TYPES.gudang.paths.length > 0, "BLIP_TYPES.gudang wajib memiliki ikon SVG");
  assert.equal(BLIP_TYPES.atm, undefined, "ATM tetap tidak boleh muncul di peta");
  assert.ok(BLIP_CATEGORIES.some((c) => c.key === "property"), "Kategori Properti wajib ada di Legend");

  const rusun = CITY_LANDMARKS.find((l) => l.id === "rusun_east_ls");
  const gdWillow = CITY_LANDMARKS.find((l) => l.id === "gudang_willowfield");
  const gdFc = CITY_LANDMARKS.find((l) => l.id === "gudang_fort_carson");
  const garasiTimur = CITY_LANDMARKS.find((l) => l.id === "garasi_timur");

  assert.ok(rusun && rusun.type === "rusun" && Math.abs(rusun.x - 2221.0) < 1 && Math.abs(rusun.y - (-1177.5)) < 1);
  assert.ok(gdWillow && gdWillow.type === "gudang" && Math.abs(gdWillow.x - 2075.63) < 0.1 && Math.abs(gdWillow.y - (-2033.33)) < 0.1);
  assert.ok(gdFc && gdFc.type === "gudang" && Math.abs(gdFc.x - (-134.59)) < 0.1 && Math.abs(gdFc.y - 1116.69) < 0.1);
  assert.equal(garasiTimur?.subCluster, true, "Garasi Umum Timur wajib subCluster: true agar tidak menumpuk dengan Kompleks Rusun East LS");
});
