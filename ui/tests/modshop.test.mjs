import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  bindOrbit,
  MODSHOP_ACC_PRESETS,
  MODSHOP_COLORS,
  MODSHOP_NEONS,
  MODSHOP_STEP_PRESETS,
  STICKER_COLORS,
  STICKER_FONTS,
  STICKER_FONT_SIZES,
  filterComponentsByCategory,
  formatUsd,
  getComponentCategories,
  getStepValues,
  initModshopPage,
  renderInstalledObjectCard,
  validateStickerText,
} from "../src/pages/modshop/modshop.js";
import { CITY_LANDMARKS } from "../src/shared/map-data.js";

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
    title: "",
    disabled: false,
    style: {},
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
  };

  Object.defineProperty(el, "innerHTML", {
    get() {
      return "";
    },
    set() {
      throw new Error("XSS VIOLATION: innerHTML dilarang pada halaman Modshop!");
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

test("MOD-01 — Struktur UI CEF modshop (1025), garage impound, & vehicle sell_offer: 0 innerHTML, 0 backdrop-filter, 0 infinite, 0 <select>, 0 confirm", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/modshop/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/modshop/modshop.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/modshop/modshop.js"), "utf8");
  const garageJs = fs.readFileSync(path.join(UI_SRC, "pages/garage/garage.js"), "utf8");
  const vehicleJs = fs.readFileSync(path.join(UI_SRC, "pages/vehicle/vehicle.js"), "utf8");

  for (const [label, src] of [["modshop.js", js], ["garage.js", garageJs], ["vehicle.js", vehicleJs]]) {
    const clean = src.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\binnerHTML\s*=|\binsertAdjacentHTML\s*\(/i.test(clean), false, `${label} wajib 0 innerHTML`);
    assert.equal(/window\.confirm|window\.alert|\bconfirm\s*\(/i.test(clean), false, `${label} wajib 0 window.confirm/alert`);
    assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(src), false, `${label} bebas FiveM`);
    assert.equal(/https?:\/\/(?!cef\/)/i.test(src), false, `${label} wajib 0 link eksternal`);
  }

  assert.equal(/backdrop-filter\s*:/i.test(css), false, "modshop.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(css.replace(/\/\*[\s\S]*?\*\//g, "")), false, "modshop.css wajib 0 animasi infinite");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "modshop/index.html wajib 0 <select>");
  assert.ok(html.includes("glass-card glass-card--flat"), "Panel Modshop wajib memakai .glass-card.glass-card--flat");
  assert.ok(html.includes("msObjSubTabInstalled") && html.includes("msObjSubTabSticker") && html.includes("msObjSubTabPresets"),
    "Tab Aksesoris wajib memiliki 3 sub-tab (Terpasang & Edit, Stiker Teks, Preset 3D)");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
  assert.match(css, /\.ms-panel\s*\{[^}]*transform:\s*none/i, "Panel scrollable Modshop wajib transform: none");
  assert.match(css, /transform:\s*scale\(0\.985\)/i, "Tombol :active wajib memakai scale(0.985)");

  assert.ok(garageJs.includes('"impound"') && garageJs.includes('"garage:impound_release"'));
  assert.ok(vehicleJs.includes('"sell_offer"') && vehicleJs.includes('"veh:sell_offer_resp"'));
});

test("MOD-02 — Helper Modshop, Step Presisi (Halus/Sedang/Cepat), Font Stiker, & kartu 6-Axis pure-DOM tahan XSS", () => {
  assert.equal(formatUsd(2500), "$2.500");
  assert.equal(formatUsd(10000), "$10.000");
  assert.equal(MODSHOP_COLORS.length, 16);
  assert.equal(MODSHOP_NEONS.length, 6);
  assert.equal(MODSHOP_ACC_PRESETS.length, 8);
  assert.ok(STICKER_COLORS.length >= 6);
  assert.ok(STICKER_FONTS.includes("Arial") && STICKER_FONTS.includes("Impact") && STICKER_FONTS.includes("Verdana") && STICKER_FONTS.includes("Tahoma"));
  assert.ok(STICKER_FONT_SIZES.length >= 4);

  assert.deepEqual(getStepValues("fine"), MODSHOP_STEP_PRESETS.fine);
  assert.equal(getStepValues("fine").pos, 0.01);
  assert.equal(getStepValues("fine").rot, 1);
  assert.equal(getStepValues("medium").pos, 0.05);
  assert.equal(getStepValues("medium").rot, 5);
  assert.equal(getStepValues("fast").pos, 0.15);
  assert.equal(getStepValues("fast").rot, 15);

  assert.equal(validateStickerText("   ").ok, false);
  assert.equal(validateStickerText("A|B").ok, false);
  assert.equal(validateStickerText("x".repeat(33)).ok, false);
  assert.equal(validateStickerText("KOTA IMPIAN").ok, true);

  const comps = [
    { cat: "Spoiler", id: 1138, name: "Spoiler Alien" },
    { cat: "Spoiler", id: 1139, name: "Spoiler X-Flow" },
    { cat: "Velg", id: 1082, name: "Velg Import" },
  ];
  assert.deepEqual(getComponentCategories(comps), ["Spoiler", "Velg"]);
  assert.equal(filterComponentsByCategory(comps, "Spoiler").length, 2);
  assert.equal(filterComponentsByCategory(comps, "all").length, 3);

  const fakeDoc = { createElement: (t) => createFakeElement(t) };
  const xss = '<img src=x onerror="alert(1)"><script>pwn()</script>';
  const actions = [];
  const card = renderInstalledObjectCard(
    fakeDoc,
    { id: 9, type: 2, visible: true, x: 1.05, y: 0.0, z: 0.08, rx: 10, ry: -5, rz: 45, text: xss },
    {
      stepKey: "fine",
      onNudge: (id, ax, d) => actions.push(["nudge", id, ax, d]),
      onReset: (id) => actions.push(["reset", id]),
      onSave: (id) => actions.push(["save", id]),
    }
  );
  assert.equal(card.children[0].children[0].textContent, `Stiker: ${xss}`);
  // Grid 6-Axis penuh: 12 tombol (X-/X+, Y-/Y+, Z-/Z+, RX-/RX+, RY-/RY+, RZ-/RZ+)
  const grid = card.children[2];
  assert.equal(grid.children.length, 12, "Kartu transform 6-Axis wajib memiliki tepat 12 tombol (X/Y/Z + RX/RY/RZ)");
  assert.deepEqual(
    grid.children.map((b) => b.textContent),
    ["X-", "X+", "Y-", "Y+", "Z-", "Z+", "RX-", "RX+", "RY-", "RY+", "RZ-", "RZ+"]
  );
  // Uji klik X+, RX+, RY-, RZ+ dengan step Halus (0.01 / 1.0), plus Reset & Simpan
  grid.children[1].dispatch("click");  // X+
  grid.children[7].dispatch("click");  // RX+
  grid.children[8].dispatch("click");  // RY-
  grid.children[11].dispatch("click"); // RZ+
  card.children[3].children[0].dispatch("click"); // Reset Posisi
  card.children[3].children[1].dispatch("click"); // Simpan
  assert.deepEqual(actions, [
    ["nudge", 9, "x", "0.01"],
    ["nudge", 9, "rx", "1.0"],
    ["nudge", 9, "ry", "-1.0"],
    ["nudge", 9, "rz", "1.0"],
    ["reset", 9],
    ["save", 9],
  ]);
});

test("MOD-03 — Interaksi controller CEF Modshop (1025): 3 sub-tab Aksesoris, 6-Axis + step, edit stiker langsung, auto-select, Paintjob 2-klik, & ESC", () => {
  const ids = [
    "mockBanner", "msVehTitle", "msVehSub", "msPlateBadge", "msDiscountBadge",
    "msCashVal", "msBankVal", "btnMsWalletCash", "btnMsWalletBank", "btnCloseModshop",
    "msFeedback", "msTabComp", "msTabPaint", "msTabNeon", "msTabUpg", "msTabObj",
    "msPanelComp", "msPanelPaint", "msPanelNeon", "msPanelUpg", "msPanelObj",
    "msCompCatChips", "msCompList", "btnMsRevertPreview", "msColorPriceTag",
    "btnColorSlot1", "btnColorSlot2", "lblColor1", "lblColor2", "inputColorId",
    "msColorSwatches", "btnBuyColor", "msPjPriceTag", "msPjNote", "msPjGrid",
    "msNeonPriceTag", "msNeonNote", "msNeonList", "msEnginePriceTag", "btnBuyEngineUpg",
    "msBodyPriceTag", "btnBuyBodyUpg",
    "msObjSubTabInstalled", "msObjSubTabSticker", "msObjSubTabPresets",
    "msObjSubInstalled", "msObjSubSticker", "msObjSubPresets",
    "msObjCountBadge", "msPresetSlotHint", "msInstalledObjTabs",
    "msStepBar", "btnStepFine", "btnStepMed", "btnStepFast",
    "msInstalledObjList", "msEditStickerCard", "inputEditStickerText",
    "msEditStickerColors", "msEditStickerFonts", "msEditStickerSizes",
    "btnEditStickerBold", "btnSaveEditSticker",
    "msStickerPriceTag", "inputStickerText", "msStickerColors",
    "msStickerFonts", "msStickerSizes", "btnStickerBold", "btnBuySticker",
    "msAccPresetsList",
  ];
  const elMap = Object.fromEntries(ids.map((id) => [id, createFakeElement("div")]));
  const camBtnLeft = createFakeElement("button");
  camBtnLeft.setAttribute("data-cam", "left");
  const docListeners = new Map();
  const doc = {
    getElementById: (id) => elMap[id] || null,
    createElement: (tag) => createFakeElement(tag),
    createTextNode: (txt) => ({ textContent: String(txt) }),
    querySelectorAll: (sel) => (sel === "button[data-cam]" ? [camBtnLeft] : []),
    addEventListener: (ev, fn) => {
      if (!docListeners.has(ev)) docListeners.set(ev, []);
      docListeners.get(ev).push(fn);
    },
  };
  const bridge = createBridgeMock();
  const ctrl = initModshopPage({ doc, win: {}, bridge });

  assert.deepEqual(bridge.emitted[0], ["modshop:ui_ready"]);

  bridge.simulateServerEvent("modshop:state", JSON.stringify({
    vehDbId: 12, model: 560, name: "Sultan", plate: "KI 560 RP",
    cash: 5000, bank: 40000, isMech: true, discountPct: 30,
    color1: 79, color2: 1, paintjob: 3, supportsPaintjob: true,
    neonColor: 0, supportsNeon: true, engineUpgrade: 0, bodyUpgrade: 1, maxObjects: 6,
    prices: { color: 280, paintjob: 840, neon: 1750, engine: 7000, body: 5250, sticker: 1750 },
  }));
  bridge.simulateServerEvent("modshop:components", JSON.stringify([
    { cat: "Spoiler", slot: 0, id: 1138, name: "Spoiler Alien", price: 1050, installed: false },
    { cat: "Velg", slot: 15, id: 1082, name: "Velg Import", price: 1260, installed: true },
  ]));
  bridge.simulateServerEvent("modshop:objects", JSON.stringify([
    { id: 44, model: 18661, type: 2, visible: true, color: -1, x: 1.05, y: 0.0, z: 0.08, rx: 0, ry: 0, rz: 0, text: "DRIFT KING", font: "Arial", fontSize: 32, bold: true },
  ]));

  assert.equal(elMap.msVehTitle.textContent, "Sultan (#560)");
  assert.equal(elMap.msDiscountBadge.classList.contains("hidden"), false);
  assert.equal(elMap.btnBuyBodyUpg.disabled, true);

  // Ganti metode bayar ke Bank & uji Paintjob 2-klik
  elMap.btnMsWalletBank.dispatch("click");
  elMap.msPjGrid.children[0].dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:preview", "paintjob", 0, 0]);
  elMap.msPjGrid.children[0].dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:buy", "paintjob", 0, 0, "bank"]);

  // Pindah ke sub-tab Stiker Teks -> pilih font Impact, ukuran 42, Bold OFF -> beli stiker baru
  elMap.msTabObj.dispatch("click");
  elMap.msObjSubTabSticker.dispatch("click");
  assert.equal(elMap.msObjSubSticker.classList.contains("hidden"), false);
  assert.equal(elMap.msObjSubInstalled.classList.contains("hidden"), true);

  elMap.msStickerFonts.children[1].dispatch("click"); // Impact
  elMap.msStickerSizes.children[3].dispatch("click"); // 42px
  elMap.btnStickerBold.dispatch("click");             // toggle Bold -> OFF
  elMap.inputStickerText.value = "KOTA IMPIAN";
  elMap.btnBuySticker.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "add_sticker", 0, "KOTA IMPIAN|-1|42|bank|Impact|0"]);

  // Server memasang objek baru #55 -> auto-switch ke Terpasang & Edit & langsung terseleksi
  bridge.simulateServerEvent("modshop:objects", JSON.stringify([
    { id: 44, model: 18661, type: 2, visible: true, color: -1, x: 1.05, y: 0.0, z: 0.08, rx: 0, ry: 0, rz: 0, text: "DRIFT KING", font: "Arial", fontSize: 32, bold: true },
    { id: 55, model: 18661, type: 2, visible: true, color: -1, x: 1.05, y: 0.0, z: 0.08, rx: 0, ry: 0, rz: 0, text: "KOTA IMPIAN", font: "Impact", fontSize: 42, bold: false },
  ]));
  bridge.simulateServerEvent("modshop:select_obj", 55);
  assert.equal(elMap.msObjSubInstalled.classList.contains("hidden"), false, "Setelah pasang baru wajib auto-pindah ke sub-tab Terpasang & Edit");
  assert.equal(ctrl.state.selectedObjId, 55, "Item yang baru dipasang wajib otomatis terpilih");
  assert.equal(elMap.msEditStickerCard.classList.contains("hidden"), false, "Editor gaya stiker langsung tampil untuk stiker terpilih");

  // Ganti presisi step ke Cepat (0.15m / 15°) & nudge RX+ pada #55
  elMap.btnStepFast.dispatch("click");
  const objCard = elMap.msInstalledObjList.children[0];
  objCard.children[2].children[7].dispatch("click"); // RX+
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "nudge", 55, "rx|15.0"]);

  // Reset & Simpan posisi #55
  objCard.children[3].children[0].dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "reset", 55, ""]);
  objCard.children[3].children[1].dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "save", 55, ""]);

  // Edit langsung teks, font, ukuran, & bold stiker #55 tanpa hapus/beli ulang
  elMap.inputEditStickerText.value = "GARUDA JDM";
  elMap.msEditStickerFonts.children[2].dispatch("click"); // Verdana
  elMap.msEditStickerSizes.children[1].dispatch("click"); // 24px
  elMap.btnEditStickerBold.dispatch("click");             // toggle -> ON
  elMap.btnSaveEditSticker.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "edit_sticker", 55, "GARUDA JDM|-1|Verdana|24|1"]);

  // Konfirmasi 2-klik hapus #55
  const cardNow = elMap.msInstalledObjList.children[0];
  const delBtn = cardNow.children[0].children[1].children[1];
  const beforeDel = bridge.emitted.length;
  delBtn.dispatch("click");
  assert.equal(bridge.emitted.length, beforeDel);
  elMap.msInstalledObjList.children[0].children[0].children[1].children[1].dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:obj_action", "delete", 55, ""]);

  // Kamera 3D & ESC
  camBtnLeft.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:camera", "left"]);
  for (const fn of docListeners.get("keydown") || []) fn({ key: "Escape" });
  assert.deepEqual(bridge.emitted.at(-1), ["modshop:close"]);
});

test("MOD-04 — Audit Statis Pawn Fase 2B Kendaraan: live PlayerObject 0-delay, 6-Axis + edit_sticker, kamera anti-tembok, 0 %s SQL, & wiring", () => {
  const pawnFiles = [
    "server/src/vehicles/veh_modshop.inc",
    "server/src/vehicles/speedcam.inc",
    "server/src/vehicles/veh_advanced.inc",
    "server/src/vehicles/carsteal.inc",
  ];

  for (const rel of pawnFiles) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");

    assert.equal(/\bmysql_query\s*\(/i.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\bgettime\s*\(/i.test(code), false, `${rel} dilarang memakai gettime()`);
    assert.equal(/\bSendClientMessage\s*\(/i.test(code), false, `${rel} wajib 0 SendClientMessage`);
    assert.equal(/\bGivePlayerMoney\s*\(/i.test(code), false, `${rel} dilarang memakai GivePlayerMoney`);
    assert.equal(/\[pCash\]\s*[+\-]?=(?!=)|\[pBank\]\s*[+\-]?=(?!=)/.test(code), false, `${rel} dilarang mutasi pCash/pBank langsung`);
    assert.equal(/\b19605\b|\b19606\b/.test(code), false, `${rel} wajib 0 marker kerucut merah 19605/19606`);
    assert.equal(/\bShowPlayerDialog\s*\(/i.test(code), false, `${rel} wajib 0 ShowPlayerDialog`);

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
      assert.equal(/%s/.test(fmtBody), false, `${rel}:${lineNo} dilarang memakai %s di mysql_format`);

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

  const modInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/veh_modshop.inc"), "utf8");
  const spdInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/speedcam.inc"), "utf8");
  const advInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/veh_advanced.inc"), "utf8");
  const csInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/carsteal.inc"), "utf8");

  // Verifikasi 4 perbaikan besar Modshop:
  // 1. Live PlayerObject 0-delay pada mobil diam & 0 spawn CreateDynamicObject di (0,0,-50)
  assert.ok(modInc.includes("CreatePlayerObject(") && modInc.includes("AttachPlayerObjectToVehicle(") && modInc.includes("SetPlayerObjectMaterialText(") && modInc.includes("Streamer_Update("),
    "veh_modshop.inc wajib memakai live PlayerObject + Streamer_Update untuk refresh 0-delay pada mobil diam");
  assert.equal(/CreateDynamicObject\([^;]*0\.0,\s*0\.0,\s*-50\.0/.test(modInc), false,
    "veh_modshop.inc dilarang spawn CreateDynamicObject di (0,0,-50) yang jauh dari posisi kendaraan");
  // 2. Kontrol 6-Axis + reset + save + edit_sticker + persistensi rot_x/rot_y/rot_z penuh
  assert.ok(modInc.includes('"rx"') && modInc.includes('"ry"') && modInc.includes('"rz"') && modInc.includes('"reset"') && modInc.includes('"save"') && modInc.includes('"edit_sticker"'));
  assert.ok(modInc.includes("rot_x=%f, rot_y=%f, rot_z=%f"), "rot_x, rot_y, rot_z wajib tersimpan penuh ke vehicle_objects");
  // 3. Kamera anti-tembok garasi Modshop LS (ray-to-AABB clamping)
  assert.ok(modInc.includes("1099.85") && modInc.includes("1108.65") && modInc.includes("-1252.65") && modInc.includes("-1240.80"),
    "Modshop_UpdateCamera wajib memiliki batas dinding garasi Modshop LS Bay 1 & Bay 2");

  assert.ok(modInc.includes("Econ_Charge(") && modInc.includes("VEHICLE_PANEL_STATUS:0"));
  assert.ok(spdInc.includes("Billing_CreateSystemBill(") && spdInc.includes("PLAYER_STATE_DRIVER"));
  assert.ok(advInc.includes("Econ_Charge(") && advInc.includes("Econ_Credit(") && advInc.includes("plate_expires_at"));
  assert.ok(csInc.includes("Econ_Credit(") && csInc.includes("Minimap_SetJobCheckpoint(") && csInc.includes("FactionCore_AddDispatch911("));

  for (const [src, cmds] of [
    [modInc, ["modif", "tow", "untow", "gotomodshop"]],
    [spdInc, ["speedmenu", "gotospeedcam", "togspeedtrap"]],
    [advInc, ["sellveh", "impound", "tebusimpound", "giveplate", "eject", "windows", "createpv", "deletepv", "setfuel", "gotoimpound"]],
    [csInc, ["carsteal", "csinfo", "gotocarsteal"]],
  ]) {
    for (const cmd of cmds) {
      assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(src), `Perintah /${cmd} wajib tersedia`);
    }
  }

  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const econDb = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_db.inc"), "utf8");
  const ox = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_MODSHOP\s+1025/);
  assert.match(cfg, /CEF_URL_MODSHOP\s+"http:\/\/cef\/rp_ui\/pages\/modshop\/index\.html"/);
  assert.ok(bridge.includes("CefBridge_OpenModshop") && bridge.includes("Modshop_OnSessionClosed"));
  assert.ok(bridge.includes('"veh:sell_offer_resp"') && bridge.includes('"garage:impound_release"'));
  assert.ok(econDb.includes("Modshop_OnEconDbErrorRecovery") && econDb.includes("VehAdv_OnEconDbErrorRecovery"));
  assert.ok(ox.includes('"veh_modshop"') && ox.includes('"veh_impound"') && ox.includes('"veh_cs_lockpick"') && ox.includes('"veh_sell_hint"'));
  assert.ok(
    mainPwn.includes('#include "vehicles/veh_modshop.inc"') &&
    mainPwn.includes('#include "vehicles/speedcam.inc"') &&
    mainPwn.includes('#include "vehicles/veh_advanced.inc"') &&
    mainPwn.includes('#include "vehicles/carsteal.inc"') &&
    mainPwn.includes("SpeedCam_CheckPlayer(i)") &&
    mainPwn.includes("VehMod_OnVehicleDamageStatus(vehicleid, playerid)")
  );
});

test("MOD-05 — Sinkronisasi map-data.js: Modshop LS, Impound SAPD (subCluster), & Lokasi Kriminal Car Steal disembunyikan dari peta publik", () => {
  const modshopLs = CITY_LANDMARKS.find((l) => l.id === "modshop_ls");
  const impound = CITY_LANDMARKS.find((l) => l.id === "impound_sapd");
  const craftBench = CITY_LANDMARKS.find((l) => l.id === "crafting_bengkel");

  assert.ok(modshopLs && modshopLs.type === "bengkel" && Math.abs(modshopLs.x - 1098.81) < 1 && Math.abs(modshopLs.y - (-1246.36)) < 1);
  assert.ok(impound && impound.type === "sapd" && impound.subCluster === true, "Impound SAPD wajib subCluster: true di halaman SAPD");
  assert.ok(craftBench && craftBench.subCluster === true, "Meja Crafting Bengkel wajib subCluster: true di kompleks Bengkel");

  assert.equal(
    CITY_LANDMARKS.some((l) => /car\s*steal|chop\s*shop|curanmor/i.test(`${l.id} ${l.name} ${l.desc}`)),
    false,
    "Lokasi kriminal rahasia Car Steal / Chop-Shop dilarang tampil di peta publik"
  );
  assert.equal(
    CITY_LANDMARKS.some((l) => /craft/i.test(`${l.id} ${l.name}`) && l.id !== "crafting_bengkel"),
    false,
    "Meja Crafting rahasia (Doherty / Tierra Robada) dilarang tampil di peta publik"
  );
});

test('Orbit batches held left mouse movements and stops on exit', async () => {
  const events = {}, sent = [];
  bindOrbit({addEventListener:(key,fn)=>events[key]=fn},msg=>sent.push(msg));
  events.mousedown({button:2});
  events.mouseup();
  events.mousedown({button:0,clientX:10,clientY:20});
  events.mousemove({buttons:1,clientX:12,clientY:18});
  events.mousemove({buttons:1,clientX:19,clientY:22});
  events.mouseleave();
  events.mousemove({buttons:1,clientX:30,clientY:50});
  assert.deepEqual(sent,[]);
  await new Promise(resolve=>setTimeout(resolve,55));
  assert.deepEqual(sent,['drag|9|2|0']);
});

test("pan follows window until release", async()=>{
  const win={},view={},sent=[];
  bindOrbit({ownerDocument:{defaultView:{addEventListener:(k,f)=>win[k]=f}},addEventListener:(k,f)=>view[k]=f},m=>sent.push(m));
  view.mousedown({button:2,clientX:50,clientY:45});
  win.mousemove({buttons:2,clientX:23,clientY:15});
  win.mouseup();
  win.mousemove({buttons:2,clientX:30,clientY:22});
  await new Promise(r=>setTimeout(r,35));
  assert.deepEqual(sent,["pan|-27|-30|0"]);
});
