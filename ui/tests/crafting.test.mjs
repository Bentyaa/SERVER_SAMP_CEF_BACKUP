import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  CRAFT_BENCH_CATEGORIES,
  CRAFT_CATEGORIES,
  filterRecipes,
  formatWeightKg,
  getCategoriesForBench,
  initCraftingPage,
  renderIngredientRowElement,
  renderRecipeCardElement,
} from "../src/pages/crafting/crafting.js";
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
    closest: (sel) => (sel === "button[data-cat]" && attrs.has("data-cat") ? el : null),
  };

  Object.defineProperty(el, "innerHTML", {
    get() {
      return "";
    },
    set() {
      throw new Error("XSS VIOLATION: innerHTML dilarang pada halaman Crafting!");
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

test("CRAFT-01 — Struktur UI CEF crafting (1026): 0 innerHTML, 0 backdrop-filter, 0 infinite, 0 <select>, 0 confirm, transform: none", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/crafting/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/crafting/crafting.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/crafting/crafting.js"), "utf8");

  const jsNoComments = js.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/\binnerHTML\s*=|\binsertAdjacentHTML\s*\(/i.test(jsNoComments), false, "crafting.js wajib 0 innerHTML");
  assert.equal(/window\.confirm|window\.alert|\bconfirm\s*\(/i.test(jsNoComments), false, "crafting.js wajib 0 window.confirm/alert");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "crafting.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(css.replace(/\/\*[\s\S]*?\*\//g, "")), false, "crafting.css wajib 0 animasi infinite");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "crafting/index.html wajib 0 <select>");
  assert.ok(html.includes("glass-card glass-card--flat"), "Panel Crafting wajib memakai .glass-card.glass-card--flat");
  assert.equal(/data-cat="(armor|criminal|ammo)"/i.test(html), false, "index.html tidak boleh hardcode tab ilegal (harus dinamis sesuai tipe meja)");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
  assert.match(css, /\.cr-panel\s*\{[^}]*transform:\s*none/i, "Panel scrollable Crafting wajib transform: none");
  assert.match(css, /transform:\s*scale\(0\.985\)/i, "Tombol :active wajib memakai scale(0.985)");

  for (const [label, content] of [["html", html], ["css", css], ["js", js]]) {
    assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(content), false, `crafting ${label} bebas FiveM`);
    assert.equal(/https?:\/\/(?!cef\/)/i.test(content), false, `crafting ${label} wajib 0 link eksternal`);
  }
});

test("CRAFT-02 — Pemisahan kategori Bengkel vs Ilegal, helper filter, dan renderer pure-DOM tahan XSS", () => {
  assert.equal(formatWeightKg(2500), "2,50 kg");
  assert.equal(formatWeightKg(20000), "20,00 kg");
  assert.equal(Object.keys(CRAFT_CATEGORIES).length, 6);

  const mechCats = getCategoriesForBench("mechanic").map((c) => c.key);
  const illCats = getCategoriesForBench("illegal").map((c) => c.key);
  assert.deepEqual(mechCats, ["all", "mechanic", "utility"]);
  assert.deepEqual(illCats, ["all", "armor", "criminal", "ammo"]);
  assert.equal(CRAFT_BENCH_CATEGORIES.mechanic.some((c) => ["armor", "criminal", "ammo"].includes(c.key)), false);
  assert.equal(CRAFT_BENCH_CATEGORIES.illegal.some((c) => ["mechanic", "utility"].includes(c.key)), false);

  const sample = [
    { id: 10, cat: "mechanic", name: "Kotak Perkakas", desc: "Servis mobil", ingredients: [{ name: "Komponen Bengkel" }] },
    { id: 4, cat: "criminal", name: "Kunci T (Lockpick)", desc: "Bobol mobil", ingredients: [{ name: "Batangan Baja" }] },
  ];
  assert.equal(filterRecipes(sample, { category: "all" }).length, 2);
  assert.equal(filterRecipes(sample, { category: "mechanic" }).length, 1);
  assert.equal(filterRecipes(sample, { search: "komponen bengkel" }).length, 1);

  const fakeDoc = { createElement: (t) => createFakeElement(t) };
  const xss = '<img src=x onerror="alert(1)"><script>pwn()</script>';
  const card = renderRecipeCardElement(fakeDoc, { id: 10, cat: "mechanic", name: xss, canCraft: true, durationMs: 6000, qty: 1 }, true);
  assert.equal(card.children[0].children[0].textContent, xss);
  assert.equal(card.classList.contains("is-selected"), true);

  const ingOk = renderIngredientRowElement(fakeDoc, { itemId: 21, name: xss, req: 5, have: 8 });
  assert.equal(ingOk.children[0].textContent, xss);
  assert.equal(ingOk.classList.contains("is-ok"), true);

  const ingLack = renderIngredientRowElement(fakeDoc, { itemId: 85, name: "Tembaga", req: 4, have: 1 });
  assert.equal(ingLack.classList.contains("is-lack"), true);
});

test("CRAFT-03 — Interaksi controller CEF Crafting (1026): isolasi Meja Bengkel vs Meja Ilegal SF, filter dinamis, emit craft:start, & ESC", () => {
  const ids = [
    "mockBanner", "crHeader", "crBenchBadge", "crTitle", "crSubtitle", "crBagBadge", "btnCloseCraft",
    "crFeedback", "crCatChips", "crSearchInput", "crRecipeList",
    "crDetailCat", "crDetailTime", "crDetailName", "crDetailDesc",
    "crDetailQty", "crDetailWeight", "crDetailStack", "crIngList",
    "crStatusHint", "btnStartCraft",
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
  const bridge = createBridgeMock();
  const ctrl = initCraftingPage({ doc, bridge });

  assert.deepEqual(bridge.emitted[0], ["craft:ui_ready"]);

  // 1. Sesi Meja Bengkel Kota (LEGAL / MECHANIC)
  bridge.simulateServerEvent("craft:state", JSON.stringify({
    benchType: "mechanic",
    benchBadge: "MEJA BENGKEL · LEGAL",
    benchName: "Meja Kerja Bengkel Kota",
    benchTitle: "MEJA KERJA BENGKEL — KHUSUS PERALATAN MEKANIK",
    benchSub: "Khusus perkakas otomotif & utilitas legal.",
    weightGram: 3500,
    maxWeightGram: 20000,
    usedSlots: 5,
    maxSlots: 20,
  }));
  bridge.simulateServerEvent("craft:recipes_chunk", 1, 1, JSON.stringify([
    {
      id: 10, cat: "mechanic", outItemId: 8, name: "Kotak Perkakas", qty: 1,
      durationMs: 6000, outWeight: 1500, maxStack: 3, desc: "Perkakas darurat",
      canCraft: true, weightOk: true,
      ingredients: [{ itemId: 21, name: "Komponen Bengkel", req: 5, have: 8 }],
    },
    {
      // Uji pertahanan berlapis: bahkan bila resep ilegal terselip di payload, UI bengkel tetap memfilter keluar!
      id: 1, cat: "armor", outItemId: 4, name: "Rompi Anti Peluru", qty: 1,
      durationMs: 8000, outWeight: 2500, maxStack: 2, desc: "Ilegal",
      canCraft: true, weightOk: true,
      ingredients: [{ itemId: 89, name: "Plat Besi", req: 4, have: 6 }],
    },
  ]));

  assert.equal(elMap.crTitle.textContent, "MEJA KERJA BENGKEL — KHUSUS PERALATAN MEKANIK");
  assert.equal(elMap.crBenchBadge.classList.contains("cr-badge--gold"), true);
  assert.equal(elMap.crBenchBadge.classList.contains("cr-badge--illegal"), false);
  const mechChipKeys = elMap.crCatChips.children.map((b) => b.getAttribute("data-cat"));
  assert.deepEqual(mechChipKeys, ["all", "mechanic", "utility"], "Meja Bengkel dilarang menampilkan tab armor/criminal/ammo");
  assert.equal(elMap.crRecipeList.children.length, 1, "Resep ilegal wajib terfilter keluar pada Meja Bengkel");
  assert.equal(elMap.crDetailName.textContent, "Kotak Perkakas");
  assert.equal(elMap.btnStartCraft.disabled, false);

  elMap.btnStartCraft.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["craft:start", 10]);

  // 2. Sesi Meja Rakitan Ilegal San Fierro (ILLEGAL)
  bridge.simulateServerEvent("craft:state", JSON.stringify({
    benchType: "illegal",
    benchBadge: "MEJA RAKITAN · ILEGAL",
    benchName: "Meja Rakitan Ilegal SF",
    benchTitle: "MEJA RAKITAN ILEGAL — SAN FIERRO",
    benchSub: "Khusus rompi balistik, magasin amunisi, & kunci T.",
    weightGram: 2500,
    maxWeightGram: 20000,
    usedSlots: 4,
    maxSlots: 20,
  }));
  bridge.simulateServerEvent("craft:recipes_chunk", 1, 1, JSON.stringify([
    {
      id: 1, cat: "armor", outItemId: 4, name: "Rompi Anti Peluru", qty: 1,
      durationMs: 8000, outWeight: 2500, maxStack: 2, desc: "Rompi balistik",
      canCraft: true, weightOk: true,
      ingredients: [{ itemId: 89, name: "Plat Besi", req: 4, have: 6 }],
    },
    {
      id: 3, cat: "criminal", outItemId: 93, name: "Hacking Card", qty: 1,
      durationMs: 10000, outWeight: 100, maxStack: 5, desc: "Kartu peretas",
      canCraft: false, weightOk: true,
      ingredients: [{ itemId: 85, name: "Logam Tembaga", req: 4, have: 1 }],
    },
  ]));

  assert.equal(elMap.crBenchBadge.classList.contains("cr-badge--illegal"), true);
  const illChipKeys = elMap.crCatChips.children.map((b) => b.getAttribute("data-cat"));
  assert.deepEqual(illChipKeys, ["all", "armor", "criminal", "ammo"], "Meja Ilegal SF dilarang menampilkan tab mekanik");
  assert.equal(elMap.crRecipeList.children.length, 2);

  // Klik chip Kriminal (index 2) -> hanya tampil Hacking Card (bahan kurang -> tombol nonaktif)
  elMap.crCatChips.children[2].dispatch("click");
  assert.equal(elMap.crRecipeList.children.length, 1);
  assert.equal(elMap.crDetailName.textContent, "Hacking Card");
  assert.equal(elMap.btnStartCraft.disabled, true);

  // ESC menutup modal
  for (const fn of docListeners.get("keydown") || []) fn({ key: "Escape" });
  assert.deepEqual(bridge.emitted.at(-1), ["craft:close"]);
  assert.ok(ctrl);
});

test("CRAFT-04 — Audit Statis Pawn Crafting: Pemisahan Ketat Bengkel (9 legal) vs Ilegal SF/TR (8 ilegal), Anti-Bypass, SQL 1..109, & Peta Publik", () => {
  const craftInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/crafting_system.inc"), "utf8");
  const code = craftInc.replace(/\/\/[^\n]*/g, "").replace(/\/\*[\s\S]*?\*\//g, "");

  assert.equal(/\bmysql_query\s*\(/i.test(code), false, "crafting_system.inc wajib 0 mysql_query sinkron");
  assert.equal(/\bgettime\s*\(/i.test(code), false, "crafting_system.inc wajib 0 gettime()");
  assert.equal(/\bSendClientMessage\s*\(/i.test(code), false, "crafting_system.inc wajib 0 SendClientMessage");
  assert.equal(/\b19605\b|\b19606\b/.test(code), false, "crafting_system.inc wajib 0 kerucut merah 19605/19606");
  assert.equal(/\bShowPlayerDialog\s*\(/i.test(code), false, "crafting_system.inc wajib 0 ShowPlayerDialog");
  assert.equal(/mysql_format\s*\([^;]*%s/.test(code), false, "crafting_system.inc wajib 0 %s di mysql_format");

  // Verifikasi tipe meja & validasi anti-bypass di server Pawn
  assert.match(craftInc, /#define\s+CRAFT_BENCH_MECHANIC\s+1/);
  assert.match(craftInc, /#define\s+CRAFT_BENCH_ILLEGAL\s+2/);
  assert.ok(craftInc.includes("Craft_IsRecipeAllowedAtBench("), "Wajib ada validasi server-side Craft_IsRecipeAllowedAtBench");
  assert.ok(craftInc.includes("gCraftRecipes[r][crBenchType] != benchType"), "Craft_SendState wajib menyaring resep berdasarkan tipe meja aktif");
  assert.ok(craftInc.includes("Econ_GetTxHandle()") && craftInc.includes("START TRANSACTION;") && craftInc.includes("COMMIT;"));
  assert.ok(craftInc.includes("ProgressBar_Start(") && craftInc.includes("CMD:crafting(") && craftInc.includes("CMD:gotocrafting("));

  // Verifikasi Bengkel Kota memakai objek fisik eksisting (cbSpawnObj = false, cbPublicMap = true, tipe CRAFT_BENCH_MECHANIC)
  assert.match(craftInc, /CRAFT_BENCH_MECHANIC,\s*"Meja Kerja Bengkel Kota"[\s\S]*?-55\.5920,\s*999\.4310,\s*20\.2014,\s*0\.0,\s*false,\s*true/);
  assert.match(craftInc, /CRAFT_BENCH_ILLEGAL,\s*"Meja Rakitan Ilegal SF"[\s\S]*?-2140\.4128,\s*-244\.7229,\s*36\.5156,\s*90\.0,\s*true,\s*false/);

  // Validasi katalog SQL 1..109 & pemisahan ketat 0 kebocoran item ilegal di bengkel
  const sql015 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/015_items_catalog_expansion.sql"), "utf8");
  const validIds = new Set();
  for (let i = 1; i <= 27; i++) validIds.add(i);
  for (const m of sql015.matchAll(/^\s*\(\s*(\d+)\s*,\s*'/gm)) validIds.add(Number(m[1]));

  const forbiddenAtMechanic = new Set([4, 93, 94, 95, 97, 98, 99, 104]); // Kevlar, Hacking Card, Kunci T, Linggis, 3 Magasin, Masker
  const forbiddenAtIllegal = new Set([8, 21, 26, 68, 92, 96, 101, 103, 105]); // Perkakas bengkel & utilitas legal

  const recMatches = [
    ...craftInc.matchAll(
      /\{\s*(\d+)\s*,\s*(CRAFT_BENCH_MECHANIC|CRAFT_BENCH_ILLEGAL)\s*,\s*"(mechanic|utility|armor|criminal|ammo)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*\{\s*([\d,\s]+)\}\s*,\s*\{\s*([\d,\s]+)\}/g
    ),
  ];
  assert.equal(recMatches.length, 17, "Wajib ada tepat 17 resep (9 mekanik/legal + 8 ilegal)");

  let mechCount = 0;
  let illegalCount = 0;
  for (const rm of recMatches) {
    const recId = Number(rm[1]);
    const benchConst = rm[2];
    const cat = rm[3];
    const outId = Number(rm[4]);
    const ingCount = Number(rm[7]);
    const ingIds = rm[8].split(",").map((s) => Number(s.trim()));

    assert.ok(validIds.has(outId), `Resep #${recId} output item #${outId} tidak ada di katalog SQL`);
    for (let k = 0; k < ingCount; k++) {
      assert.ok(validIds.has(ingIds[k]), `Resep #${recId} bahan #${ingIds[k]} tidak ada di katalog SQL`);
    }

    if (benchConst === "CRAFT_BENCH_MECHANIC") {
      mechCount++;
      assert.ok(cat === "mechanic" || cat === "utility", `Resep Bengkel #${recId} wajib kategori mechanic/utility`);
      assert.equal(forbiddenAtMechanic.has(outId), false, `PELANGGARAN: Item ilegal/armor/amunisi #${outId} tidak boleh ada di Meja Bengkel!`);
    } else {
      illegalCount++;
      assert.ok(cat === "armor" || cat === "criminal" || cat === "ammo", `Resep Ilegal #${recId} wajib kategori armor/criminal/ammo`);
      assert.equal(forbiddenAtIllegal.has(outId), false, `PELANGGARAN: Item bengkel/legal #${outId} tidak boleh dicampur ke Meja Ilegal!`);
    }
  }
  assert.equal(mechCount, 9, "Meja Bengkel wajib memiliki 9 resep legal/mekanik");
  assert.equal(illegalCount, 8, "Meja Ilegal SF/TR wajib memiliki 8 resep ilegal/armor/amunisi");

  // Peta publik: hanya Meja Crafting Bengkel yang tampil, Meja Ilegal SF/TR tetap dirahasiakan
  const craftLandmarks = CITY_LANDMARKS.filter((l) => /craft/i.test(`${l.id} ${l.name}`));
  assert.equal(craftLandmarks.length, 1, "Hanya 1 lokasi Crafting (Bengkel Legal) yang boleh tampil di peta publik");
  assert.equal(craftLandmarks[0].id, "crafting_bengkel");

  // Wiring inti
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const econDb = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_db.inc"), "utf8");
  const ox = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_CRAFTING\s+1026/);
  assert.match(cfg, /CEF_URL_CRAFTING\s+"http:\/\/cef\/rp_ui\/pages\/crafting\/index\.html"/);
  assert.ok(bridge.includes("CefBridge_OpenCrafting") && bridge.includes('"craft:start"'));
  assert.ok(econDb.includes("Craft_OnEconDbErrorRecovery"));
  assert.ok(ox.includes("CRAFT_WORKBENCH_MODEL") && ox.includes("case 38:") && ox.includes("CRAFT_BENCH_MECHANIC"));
  assert.ok(mainPwn.includes('#include "inventory/crafting_system.inc"') && mainPwn.includes("Craft_InitAll()"));
});
