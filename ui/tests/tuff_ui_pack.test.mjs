import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { initLoadingScreen } from "../src/pages/loading/loading.js";
import { initPauseMenu, worldToMapPct, mapPctToWorld, CITY_LANDMARKS } from "../src/pages/pause/pause.js";
import { BLIP_CATEGORIES, BLIP_TYPES, formatDistanceMeters } from "../src/shared/map-data.js";
import {
  computeGpsRoute,
  updateRouteProgress,
  getRoadGraphStats,
  parseNativeRoutePayload,
  trimRouteFromPlayer,
} from "../src/shared/gps-router.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createMockElement(tag = "div", initialClasses = []) {
  const classes = new Set(initialClasses);
  const listeners = new Map();
  const attrs = new Map();
  const children = [];
  const styleProps = {};
  const style = new Proxy(styleProps, {
    set(target, prop, val) {
      target[prop] = val;
      return true;
    },
    get(target, prop) {
      if (prop === "setProperty") return (k, v) => { target[k] = v; };
      return target[prop] ?? "";
    },
  });

  const el = {
    tagName: tag.toUpperCase(),
    value: "0",
    src: "",
    alt: "",
    title: "",
    disabled: false,
    muted: false,
    paused: true,
    loop: false,
    volume: 1,
    currentTime: 0,
    duration: 210,
    style,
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
    removeAttribute: (k) => attrs.delete(k),
    appendChild: (c) => {
      children.push(c);
      return c;
    },
    append: (...nodes) => {
      for (const n of nodes) children.push(n);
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
    closest: () => null,
    getBoundingClientRect: () => ({ left: 0, top: 0, width: 600, height: 600 }),
    play: () => {
      el.paused = false;
      return Promise.resolve();
    },
    pause: () => {
      el.paused = true;
    },
    load: () => {},
  };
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

test("TUFF-01 — Gerbang loading offline dan kesiapan server", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/loading/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/loading/css/style.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/loading/loading.js"), "utf8");

  for (const [label, content] of [["html", html], ["css", css], ["js", js]]) {
    assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(content), false, `loading ${label} bebas dependency FiveM`);
    assert.equal(/https?:\/\/(?!cef\/)/i.test(content), false, `loading ${label} wajib 0 link eksternal HTTP/HTTPS`);
  }
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "loading CSS wajib 0 backdrop-filter");
  assert.equal(/\.innerHTML\s*=/.test(js), false, "loading.js wajib 0 innerHTML");
  assert.ok(fs.existsSync(path.join(UI_SRC, "pages/loading/assets/evostate-radio.mp3")));
  assert.match(html, /id="enterCity" hidden disabled/);
  for (const label of ["Updates", "Rules", "Keybinds", "Credits"]) assert.ok(html.includes(label));
  const els = {};
  const doc = { getElementById: id => els[id] ??= createMockElement("div"), querySelectorAll: () => [] };
  let clock = 0, tick;
  const win = { performance: { now: () => clock }, setInterval: fn => { tick = fn; }, clearInterval() {} };
  const bridge = createBridgeMock();
  initLoadingScreen({ doc, win, bridge });
  assert.deepEqual(bridge.emitted, [["loadingscreen:ui_ready"]]);
  const state = (ready, unlock = 0) => bridge.simulateServerEvent("loadingscreen:init", 90000, ready, unlock);
  state(1, 1);
  clock = 89999;
  tick();
  els.bgAudio.dispatch("ended");
  els.bgAudio.dispatch("error");
  els.enterCity.dispatch("click");
  assert.equal(els.enterCity.hidden, true);
  state(0);
  clock = 90000;
  tick();
  assert.equal(els.enterCity.disabled, true);
  assert.ok(bridge.emitted.every(([event]) => event === "loadingscreen:ui_ready"));
  state(1);
  assert.equal(els.enterCity.hidden, true);
  state(1, 1);
  assert.equal(els.enterCity.hidden, false);
  assert.equal(els.progressBar.value, 100);
  els.enterCity.dispatch("click");
  els.enterCity.dispatch("click");
  assert.equal(bridge.emitted.filter(([e]) => e === "loadingscreen:finished").length, 1);
  bridge.simulateServerEvent("loadingscreen:stop");
});

test("Gerbang Pawn, ALT + RMB tanpa senjata dan map transparan", () => {
  const read = file => fs.readFileSync(path.join(UI_SRC, "../../server/src", file), "utf8");
  const cfg = read("core/config.inc");
  assert.match(cfg, /LOADING_SCREEN_DURATION_MS\s+90000/);
  assert.match(cfg, /LOADING_LOCAL_BYPASS\s+0/);
  const pawn = read("cef/cef_bridge.inc");
  assert.ok(pawn.includes('strcmp(ip, "127.0.0.1")'));
  assert.ok(pawn.includes("GetTickCount() - gPlayer[playerid][pLoadingStart] >= Loading_Minimum(playerid)"));
  assert.ok(!pawn.split("public OnCefLoadingFinished")[1].split("stock CefBridge_OpenLogin")[0].includes("OpenLogin"));
  const ox = read("lifestyle/oxtarget_system.inc");
  assert.match(ox, /newkeys & KEY_AIM/);
  assert.match(ox, /newkeys & KEY_WALK/);
  assert.match(ox, /!\(newkeys & KEY_WALK\) && \(oldkeys & KEY_WALK\)/);
  assert.doesNotMatch(ox, /newkeys & KEY_FIRE/);
  assert.match(ox, /ptOptCount\] > 0/);
  assert.match(ox, /AdminNoClip_IsActive/);
  assert.match(read("factions/faction_system.inc"),/CefBridge_IsAnyModalOpen/);
  for (const guard of ["GetPlayerWeapon", "pChatUiFocused", "pPauseMenuOpen", "CEF_IsChatInputOpen"]) assert.ok(ox.includes(guard));
  const css = fs.readFileSync(path.join(UI_SRC, "pages/pause/pause.css"), "utf8");
  assert.match(css, /is-fullscreen \{[^}]*background: transparent/);
  assert.match(css, /is-fullscreen \.tuff-map-stage \{[^}]*background: transparent/);
});

test("TUFF-02 — Pause Menu & 3 Mod Peta Baru (Postal Dark, Satelit HD, GTA V Atlas): kalibrasi 1:1 & bebas FiveM", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/pause/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/pause/pause.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/pause/pause.js"), "utf8");

  for (const [label, content] of [["html", html], ["css", css], ["js", js]]) {
    assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(content), false, `pause ${label} bebas dependency FiveM`);
    assert.equal(/https?:\/\/(?!cef\/)/i.test(content), false, `pause ${label} wajib 0 link eksternal`);
  }
  assert.equal(/<select\b/i.test(html), false, "pause/index.html wajib 0 <select>");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "pause.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(css.replace(/\/\*[\s\S]*?\*\//g, "")), false, "pause.css wajib 0 animasi infinite");
  assert.equal(/\.innerHTML\s*=/.test(js), false, "pause.js wajib 0 innerHTML");
  assert.ok(css.includes("aspect-ratio: 1 / 1"), "Canvas peta wajib rasio 1:1 agar koordinat presisi");

  for (const mapFile of ["map_postal.jpg", "map_satelit.jpg", "map_atlas.jpg"]) {
    assert.equal(fs.existsSync(path.join(UI_SRC, `pages/pause/maps/${mapFile}`)), true, `Mod peta ${mapFile} wajib ada`);
    assert.ok(js.includes(`./maps/${mapFile}`), `pause.js wajib merujuk ./maps/${mapFile}`);
  }

  const p = worldToMapPct(1481.03, -1772.31);
  const back = mapPctToWorld(p.left, p.top);
  assert.ok(Math.abs(back.x - 1481.0) <= 0.2 && Math.abs(back.y - (-1772.3)) <= 0.2);
  assert.ok(CITY_LANDMARKS.length >= 8);

  const ids = [
    "pauseRoot", "pausePlayerName", "pausePlayerId", "pauseCash", "pauseBank",
    "pauseJob", "pauseLocation", "pauseOnline", "pausePing", "pauseServerInfo",
    "btnResume", "btnMap", "btnSettings", "btnQuit", "mapPanel", "settingsPanel",
    "quitModal", "btnCloseMap", "btnCloseSettings", "btnOpenHudSettings",
    "btnOpenNativeSettings", "btnCancelQuit", "btnConfirmQuit", "mapStage",
    "mapCanvas", "mapImage", "mapLandmarksLayer", "mapPlayerMarker", "mapWaypointMarker",
    "mapCoordsReadout", "landmarkList", "btnZoomIn", "btnZoomOut", "btnZoomReset",
    "btnClearGps", "pauseToast",
    "voiceTab", "generalTab", "generalSettings", "voiceSettings", "voiceStatus", "voiceMute", "voiceMode0", "voiceMode1", "voiceMode2",
  ];
  const elMap = Object.fromEntries(ids.map((id) => [id, createMockElement("div")]));
  elMap.mapPanel.classList.add("hidden");
  elMap.settingsPanel.classList.add("hidden");
  elMap.quitModal.classList.add("hidden");

  const doc = {
    getElementById: (id) => elMap[id] || null,
    createElement: (tag) => createMockElement(tag),
    querySelectorAll: () => [],
  };
  const win = { addEventListener: () => {} };
  const bridge = createBridgeMock();

  const ctrl = initPauseMenu({ doc, win, bridge });
  assert.deepEqual(bridge.emitted[0], ["pause:ui_ready"]);

  bridge.simulateServerEvent("pause:state", JSON.stringify({
    name: "Raka_Pratama", id: 12, cash: 15000, bank: 250000,
    job: "SAPD (Rank 4)", location: "Pershing Square, Los Santos",
    online: 35, maxPlayers: 100, ping: 31, x: 1554.95, y: -1675.66,
    serverAddress: "127.0.0.1:7777",
  }));
  assert.equal(elMap.pausePlayerName.textContent, "Raka_Pratama");
  assert.equal(elMap.pauseCash.textContent, "$15,000");

  elMap.voiceTab.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:voice", -1]);
  bridge.simulateServerEvent("pause:voiceState", 1, 1, 0, 0);
  assert.equal(elMap.voiceMute.disabled, true);
  bridge.simulateServerEvent("pause:voiceState", 2, 0, 0, 1);
  assert.equal(elMap.voiceMute.disabled, false);
  assert.equal(elMap.voiceStatus.textContent, "Sedang bicara");
  elMap.voiceMode2.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:voice", 2]);
  elMap.voiceMute.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:voice", 3]);
  elMap.generalTab.dispatch("click");
  elMap.btnResume.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:resume"]);
  elMap.btnOpenHudSettings.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:open_hud_settings"]);
  elMap.btnOpenNativeSettings.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:native_settings"]);
  elMap.btnQuit.dispatch("click");
  elMap.btnConfirmQuit.dispatch("click");
  assert.deepEqual(bridge.emitted.at(-1), ["pause:quit"]);
  assert.ok(typeof ctrl.placeWaypoint === "function");
});

test("TUFF-03 — Full Tuff HUD + Tuff /hudsettings + Editor Mode menggantikan Default lama; GTA VI HUD 100% utuh", () => {
  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudCss = fs.readFileSync(path.join(UI_SRC, "pages/hud/css/style.css"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");

  // Default lama ASYRAFI sudah dihapus total
  assert.equal(/asyrafi/i.test(hudHtml), false, "hud/index.html tidak boleh memuat sisa HUD ASYRAFI lama");
  assert.equal(/asyrafi/i.test(hudJs), false, "hud.js tidak boleh memuat sisa kode HUD ASYRAFI lama");
  assert.equal(/<select\b/i.test(hudHtml), false, "hud/index.html wajib 0 <select>");
  assert.equal(/\.innerHTML\s*=/.test(hudJs), false, "hud.js wajib 0 innerHTML");

  // Full Tuff HUD + 4 Speedometers + 6 Status Styles + 3 Tabs Settings + Editor Mode + Nearest Postal
  for (const id of [
    "tuff-hud-root", "tuff-player-info", "tuff-compass", "tuff-postal-val",
    "tuff-status-group", "tuff-vehicle-group", "tuff-speedo-1", "tuff-speedo-2",
    "tuff-speedo-3", "tuff-speedo-4", "tuff-editor-bar", "tuff-editor-grid",
    "btnOpenEditor", "tab-general", "tab-speedometer", "tab-status",
  ]) {
    assert.ok(hudHtml.includes(`id="${id}"`), `hud/index.html wajib memiliki komponen Tuff #${id}`);
  }
  assert.ok(hudCss.includes("Aeonik-Bold.otf"), "HUD CSS wajib memuat font lokal Aeonik-Bold.otf");
  assert.ok(hudJs.includes("'hud:updateMeta'") && hudJs.includes("'pause:esc_pressed'"));

  // GTA VI HUD 100% utuh & terisolasi oleh body.hud-style-gta6
  for (const g6Id of ["gta6-sprite", "gta6-hud-root", "g6-server-name", "g6-status", "g6-vehicle", "g6-speed"]) {
    assert.ok(hudHtml.includes(`id="${g6Id}"`), `GTA VI HUD #${g6Id} wajib tetap utuh`);
  }
  assert.ok(hudHtml.includes('data-hud-style="classic"') && hudHtml.includes('data-hud-style="gta6"'));
  assert.ok(hudCss.includes("body.hud-style-gta6 #tuff-hud-root"), "Mode GTA VI wajib menyembunyikan seluruh Tuff HUD");
  assert.ok(hudCss.includes(".gta6-hud") && hudCss.includes(".g6-corner") && hudCss.includes(".g6-vehicle"));

  // Kinerja ketat & bebas FiveM
  assert.equal(/backdrop-filter\s*:/i.test(hudCss), false, "HUD CSS wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(hudCss.replace(/\/\*[\s\S]*?\*\//g, "")), false, "HUD CSS wajib 0 animasi infinite");
  assert.equal(/nui:\/\/|cfx-nui|GetParentResourceName|invokeNative/i.test(hudJs), false, "hud.js bebas dependency FiveM");
});

test("TUFF-04 — Backend Pawn: loadingscreen:finished, Pause Menu, Postal, dan 0 marker kerucut merah 19605/19606", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const pauseInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/pause_system.inc"), "utf8");
  const oxTarget = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.ok(cfg.includes("LOADING_SCREEN_FALLBACK_MS") && cfg.includes("BROWSER_ID_PAUSE"));
  assert.ok(bridge.includes('"loadingscreen:finished"') && bridge.includes("OnCefLoadingClientFinished"),
    "cef_bridge.inc wajib menangani loadingscreen:finished setelah konfirmasi pemain");
  assert.ok(pauseInc.includes("Pause_ComputePostal") && pauseInc.includes("ChatUi_ExecuteQuit(playerid"));
  assert.ok(mainPwn.includes('#include "hud/pause_system.inc"'));

  // 0 sisa marker kerucut/cincin merah 19605 / 19606
  assert.equal(/\b19605\b|\b19606\b/.test(oxTarget.replace(/\/\/[^\n]*/g, "")), false,
    "oxtarget_system.inc wajib bebas dari objek marker kerucut/cincin 19605 & 19606");
  assert.equal(oxTarget.includes("OxTarget_AddRingMarker"), false,
    "OxTarget_AddRingMarker wajib sudah dihapus total");
  assert.ok(oxTarget.includes("OxTarget_AddWorldActor"), "NPC layanan fisik tetap dipertahankan");
});

test("TUFF-05 — CEF Minimap FiveM: reuse 3 peta HD, bentuk kotak/bulat, sinkron 2-arah Pause Menu & GTA VI HUD", () => {
  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudCss = fs.readFileSync(path.join(UI_SRC, "pages/hud/css/style.css"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");
  const pauseJs = fs.readFileSync(path.join(UI_SRC, "pages/pause/pause.js"), "utf8");

  // Elemen CEF Minimap wajib ada & berada di luar #tuff-hud-root agar tampil di mode GTA VI juga
  for (const id of [
    "tuff-minimap-wrap", "mm-frame", "mm-viewport", "mm-world", "mm-image",
    "mm-landmarks", "mm-checkpoint", "mm-player-arrow", "mm-north-badge",
    "mm-edge-arrow", "mm-target-dist",
  ]) {
    assert.ok(hudHtml.includes(`id="${id}"`), `hud/index.html wajib memiliki elemen CEF Minimap #${id}`);
  }
  const tuffRootEndIdx = hudHtml.indexOf("<!-- Banner Stack");
  const minimapIdx = hudHtml.indexOf('id="tuff-minimap-wrap"');
  const tuffRootCloseBeforeMinimap = hudHtml.lastIndexOf("</div>", minimapIdx);
  assert.ok(minimapIdx > 0 && minimapIdx < tuffRootEndIdx && tuffRootCloseBeforeMinimap > hudHtml.indexOf('id="tuff-vehicle-group"'),
    "#tuff-minimap-wrap wajib menjadi sibling di luar #tuff-hud-root");

  // Reuse 3 peta HD dari ../pause/maps/ (0 duplikasi di rp_ui.pak)
  for (const mapFile of ["map_postal.jpg", "map_satelit.jpg", "map_atlas.jpg"]) {
    assert.ok(hudJs.includes(`../pause/maps/${mapFile}`), `hud.js wajib reuse ../pause/maps/${mapFile}`);
  }
  assert.equal(fs.existsSync(path.join(UI_SRC, "pages/hud/maps")), false, "Tidak boleh ada folder maps duplikat di pages/hud/");

  // Kontrol /hudsettings: Map Visibility + Bentuk (Kotak/Bulat) + Tema Peta (3 mod)
  assert.ok(hudHtml.includes('data-seg="mapMode"') && hudHtml.includes('data-seg="mapShape"') && hudHtml.includes('data-seg="mapStyle"'));

  // Event & sinkronisasi 2-arah (client.dll stream + Pawn checkpoint + Tema Peta + localStorage)
  assert.ok(hudJs.includes("'hud:minimapTick'") && hudJs.includes("'hud:minimapCheckpoint'") && hudJs.includes("'map:style'"));
  assert.ok(hudJs.includes("'map:setStyle'") && hudJs.includes("MAP_STYLE_STORAGE_KEY"));
  assert.ok(pauseJs.includes('"map:setStyle"') && pauseJs.includes('"map:style"') && pauseJs.includes('"pause:checkpoint"'));
  assert.ok(hudCss.includes("body.hud-style-gta6 .tuff-minimap-wrap"), "Minimap wajib terkunci rapi di slot kiri-bawah GTA VI HUD");
});

test("TUFF-06 — Backend Pawn Minimap: radar native OFF, ALS hook Checkpoint/RaceCP, & sinkronisasi map:setStyle", () => {
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const hudInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/hud_system.inc"), "utf8");
  const pauseInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/pause_system.inc"), "utf8");

  assert.ok(bridge.includes('CEF_ToggleHudComponent(playerid, HUD_COMPONENT_RADAR, false);'),
    "CefBridge_OpenHud wajib mematikan radar native GTA:SA");
  assert.ok(bridge.includes('"map:setStyle"') && bridge.includes("OnCefMapSetStyle"),
    "cef_bridge.inc wajib mendaftarkan event map:setStyle");

  for (const sym of [
    "Hud_EmitMinimapCheckpoint",
    "Hud_EmitMinimapJobCp",
    "Hud_EmitMinimapWaypoint",
    "Hud_EmitMapStyle",
    "Minimap_SetManualWaypoint",
    "Minimap_ClearManualWaypoint",
    "Minimap_SetJobCheckpoint",
    "Minimap_SetPlayerCheckpoint",
    "Minimap_DisablePlayerCheckpoint",
    "Minimap_SetPlayerRaceCP",
    "Minimap_DisablePlayerRaceCP",
    "hud:minimapJobCp",
    "hud:minimapWaypoint",
  ]) {
    assert.ok(hudInc.includes(sym), `hud_system.inc wajib memiliki ${sym}`);
  }
  assert.ok(pauseInc.includes('\\"mapStyle\\"') && pauseInc.includes('\\"jobCpActive\\"') && pauseInc.includes('\\"wpActive\\"'),
    "Pause_PushState wajib menyertakan mapStyle & kedua kanal jobCpActive + wpActive");
});

test("TUFF-07 — Audit & Perapian Loker: objek fisik 19918 grounded, relokasi ke bekas gudang, bebas #0", () => {
  const storageInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/storage_system.inc"), "utf8");
  const oxTarget = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const sql003b = fs.readFileSync(path.join(REPO_ROOT, "server/sql/003b_inventory_storage_shop.sql"), "utf8");
  const sql013 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/013_fix_locker_positions.sql"), "utf8");

  assert.ok(storageInc.includes("STORAGE_LOCKER_OBJECT_MODEL 19918"), "Loker wajib memakai objek fisik lemari logam 19918");
  assert.ok(storageInc.includes("CreateDynamicObject(") && storageInc.includes("z - 0.98"),
    "Objek fisik loker wajib menapak di lantai (z - 0.98)");
  const migration = fs.readFileSync(path.join(REPO_ROOT, "server/sql/023_cash_lockers.sql"),"utf8");
  assert.match(migration,/g.pos_x,g.pos_y,g.pos_z,g.ext_interior,g.ext_vw FROM gudangs/);
  assert.doesNotMatch(storageInc,/needsRelocate|Loker Bersama Balai Kota/);
  assert.ok(storageInc.includes("displayId = (dbId > 0) ? dbId : (idx + 1)"),
    "Label loker wajib mencegah [LOKER #0]");
  assert.ok(oxTarget.includes("OxTarget_AddModel(19918,"), "ox_target wajib mendaftarkan model fisik 19918");
  assert.equal(sql003b.includes("1484.2000"), false, "Seed 003b tidak boleh lagi memakai koordinat melayang 1484.2");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql013), false, "Migrasi 013 wajib idempoten & bebas DELETE");
});

test("TUFF-08 — Blip GTA V Ter-Audit, Info Card 1-Klik, GPS 2-Klik, & Fullscreen Interactive Map", () => {
  const pauseHtml = fs.readFileSync(path.join(UI_SRC, "pages/pause/index.html"), "utf8");
  const pauseCss = fs.readFileSync(path.join(UI_SRC, "pages/pause/pause.css"), "utf8");
  const hudCss = fs.readFileSync(path.join(UI_SRC, "pages/hud/css/style.css"), "utf8");
  const mapDataJs = fs.readFileSync(path.join(UI_SRC, "shared/map-data.js"), "utf8");
  const roadGraphJs = fs.readFileSync(path.join(UI_SRC, "shared/road-graph-data.js"), "utf8");

  // 17 jenis ikon blip GTA V (ATM dihapus dari peta/minimap/Legend agar bersih) & 55+ lokasi kota ter-audit
  for (const key of [
    "gov", "bank", "sapd", "ems", "bengkel", "showroom", "garage",
    "insurance", "spbu", "clothing", "shop", "pasar", "airport", "bus", "kurir", "miner", "lumber",
  ]) {
    assert.ok(BLIP_TYPES[key] && Array.isArray(BLIP_TYPES[key].paths) && BLIP_TYPES[key].paths.length > 0,
      `Tipe blip GTA V '${key}' wajib memiliki ikon SVG vektor`);
  }
  assert.equal(BLIP_TYPES.atm, undefined, "Tipe blip ATM wajib dihapus dari peta/minimap/Legend");
  assert.equal(CITY_LANDMARKS.some((lm) => lm.type === "atm" || /^atm_/i.test(lm.id)), false,
    "Seluruh lokasi ikon ATM wajib dihapus dari CITY_LANDMARKS");
  assert.equal(fs.existsSync(path.join(REPO_ROOT, "server/src/economy/atm_system.inc")), true,
    "Sistem mesin ATM fisik & ox_target di server Pawn wajib tetap utuh");
  assert.ok(CITY_LANDMARKS.length >= 55, "CITY_LANDMARKS wajib memuat seluruh lokasi penting Kota Impian ter-audit");
  assert.equal(CITY_LANDMARKS.some((lm) => lm.id === "ems_all_saints"), false, "Lokasi fiktif ems_all_saints wajib dihapus");
  const rsBaru = CITY_LANDMARKS.find((lm) => lm.id === "ems_rs_baru");
  assert.ok(rsBaru && Math.abs(rsBaru.x - 325.70) < 0.05 && Math.abs(rsBaru.y - (-1515.11)) < 0.05,
    "Koordinat Rumah Sakit wajib presisi 1:1 dengan world_dokter.inc (325.70, -1515.11)");
  assert.ok(CITY_LANDMARKS.every((lm) => typeof lm.desc === "string" && lm.desc.trim().length >= 10),
    "Setiap lokasi wajib memiliki deskripsi singkat untuk kartu info 1-klik");
  assert.ok(BLIP_CATEGORIES.length >= 5, "Legend wajib memiliki kategori filter");
  assert.equal(/\.innerHTML\s*=/.test(mapDataJs), false, "map-data.js wajib 0 innerHTML");
  assert.equal(/\.innerHTML\s*=|https?:\/\//i.test(roadGraphJs), false, "road-graph-data.js wajib 0 innerHTML & 0 URL eksternal");
  assert.equal(formatDistanceMeters(450), "450m");
  assert.equal(formatDistanceMeters(1500), "1.5 km");

  // Fullscreen Map, Info Card 1-klik, & ESC hierarchy test
  assert.ok(pauseHtml.includes('id="mapPreviewHint"') && pauseHtml.includes('id="btnExpandMap"') && pauseHtml.includes('id="btnExitFullscreen"'));
  assert.ok(pauseHtml.includes('id="mapRouteSvg"') && pauseHtml.includes('id="legendCategories"') && pauseHtml.includes('id="mapInfoCard"'));
  assert.ok(pauseCss.includes(".tuff-panel.is-fullscreen") && pauseCss.includes(".tuff-map-info-card") && pauseCss.includes("#a855f7"));
  assert.ok(hudCss.includes(".tuff-mm-blip") && hudCss.includes("#a855f7"));

  const ids = [
    "pauseRoot", "pausePlayerName", "pausePlayerId", "pauseCash", "pauseBank",
    "pauseJob", "pauseLocation", "pauseOnline", "pausePing", "pauseServerInfo",
    "btnResume", "btnMap", "btnSettings", "btnQuit", "mapPanel", "settingsPanel",
    "quitModal", "btnCloseMap", "btnExpandMap", "btnExitFullscreen", "btnCloseSettings",
    "btnOpenHudSettings", "btnOpenNativeSettings", "btnCancelQuit", "btnConfirmQuit",
    "mapStage", "mapCanvas", "mapImage", "mapRouteSvg", "mapRouteOutline", "mapRouteLine",
    "mapRouteBadge", "mapLandmarksLayer", "mapPlayerMarker", "mapWaypointMarker",
    "mapInfoCard", "mapInfoIcon", "mapInfoTitle", "mapInfoCategory", "mapInfoMeta",
    "mapInfoDesc", "btnInfoClose", "btnInfoSetGps",
    "mapPreviewHint", "mapFullscreenHints", "mapCoordsReadout", "legendCategories",
    "legendCount", "landmarkList", "btnZoomIn", "btnZoomOut", "btnZoomReset",
    "btnClearGps", "pauseToast",
  ];
  const elMap = Object.fromEntries(ids.map((id) => [id, createMockElement("div")]));
  elMap.mapPanel.classList.add("hidden");
  elMap.settingsPanel.classList.add("hidden");
  elMap.quitModal.classList.add("hidden");
  elMap.mapInfoCard.classList.add("hidden");

  const doc = {
    getElementById: (id) => elMap[id] || null,
    createElement: (tag) => createMockElement(tag),
    createElementNS: (_ns, tag) => createMockElement(tag),
    querySelectorAll: () => [],
  };
  const win = { addEventListener: () => {} };
  const bridge = createBridgeMock();

  const ctrl = initPauseMenu({ doc, win, bridge });
  elMap.btnMap.dispatch("click");
  assert.equal(elMap.mapPanel.classList.contains("is-fullscreen"), false);

  // Klik pratinjau peta membuka Fullscreen Map tanpa memasang GPS
  elMap.mapStage.dispatch("click", { clientX: 300, clientY: 300 });
  assert.equal(elMap.mapPanel.classList.contains("is-fullscreen"), true);
  assert.equal(elMap.mapPreviewHint.classList.contains("hidden"), true);
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 0,
    "Membuka Fullscreen Map tidak boleh otomatis memasang GPS");

  // 1-Klik pada ikon blip (Showroom, jauh dari posisi awal): tampilkan kartu info lokasi, JANGAN pasang GPS
  const targetBlip = elMap.mapLandmarksLayer.children.find((el) => /Showroom/i.test(el.title || ""))
    || elMap.mapLandmarksLayer.children[3];
  assert.ok(targetBlip, "Blip peta wajib ter-render di mapLandmarksLayer");
  targetBlip.dispatch("click");
  assert.equal(elMap.mapInfoCard.classList.contains("hidden"), false, "1-klik blip wajib membuka Info Card");
  assert.equal(targetBlip.classList.contains("is-selected"), true, "Blip terpilih wajib disorot .is-selected");
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 0,
    "1-klik pada ikon peta TIDAK boleh langsung memasang GPS");

  // 1-Klik pada area kosong peta di Fullscreen: tutup Info Card, JANGAN pasang GPS
  elMap.mapStage.dispatch("click", { clientX: 350, clientY: 350 });
  assert.equal(elMap.mapInfoCard.classList.contains("hidden"), true);
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 0,
    "1-klik pada area peta TIDAK boleh langsung memasang GPS");

  // 1-Klik pada item Legend: fokus + buka Info Card, JANGAN pasang GPS
  const firstLegendItem = elMap.landmarkList.children.find((el) => el.tagName === "BUTTON");
  assert.ok(firstLegendItem, "Item Legend wajib ter-render");
  firstLegendItem.dispatch("click");
  assert.equal(elMap.mapInfoCard.classList.contains("hidden"), false, "1-klik Legend wajib membuka Info Card");
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 0,
    "1-klik pada item Legend TIDAK boleh langsung memasang GPS");

  // 2-Klik pada ikon blip: barulah pasang GPS & rute ungu SVG multi-segmen
  targetBlip.dispatch("dblclick");
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 1,
    "2-klik pada ikon peta wajib memasang Waypoint GPS");
  assert.equal(elMap.mapRouteSvg.classList.contains("hidden"), false);
  assert.ok((elMap.mapRouteLine.getAttribute("points") || "").split(" ").length >= 10,
    "Rute GPS Pershing Square -> Showroom wajib memiliki banyak belokan jalan raya");

  // 2-Klik pada titik sembarang di Fullscreen map stage: pasang GPS baru
  elMap.mapStage.dispatch("dblclick", { clientX: 420, clientY: 240 });
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 2,
    "2-klik pada titik peta wajib memasang Waypoint GPS");

  // 2-Klik pada item Legend: pasang GPS ke lokasi Legend
  firstLegendItem.dispatch("dblclick");
  assert.equal(bridge.emitted.filter(([ev]) => ev === "pause:set_waypoint").length, 3,
    "2-klik pada item Legend wajib memasang Waypoint GPS");

  // ESC pertama keluar dari Fullscreen kembali ke Pause Menu (TIDAK memanggil pause:resume)
  const emittedBeforeEsc = bridge.emitted.length;
  ctrl.handleEscapeAction();
  assert.equal(elMap.mapPanel.classList.contains("is-fullscreen"), false);
  assert.equal(bridge.emitted.length, emittedBeforeEsc, "ESC dari fullscreen tidak boleh langsung menutup Pause Menu");
});

test("TUFF-09 — A* GPS Road Router Asli GTA:SA (NODES*.DAT): belokan jalan dalam kota, lintas kota, & re-route", () => {
  const stats = getRoadGraphStats();
  assert.ok(stats.nodeCount >= 3500 && stats.edgeCount >= 4000,
    "Graf jalan San Andreas asli wajib memiliki ribuan simpul & ruas persimpangan");

  // 1. Dalam kota Los Santos: Pershing Square -> Showroom Kendaraan wajib mengikuti jalan raya (bukan potong diagonal gedung)
  const lsUrban = computeGpsRoute(1480.42, -1803.13, 397.75, -1329.15);
  assert.ok(lsUrban.points.length >= 15,
    "Rute dalam kota LS wajib memiliki banyak titik belokan mengikuti jalan raya asli");
  assert.ok(lsUrban.distanceMeters > 1250 && lsUrban.distanceMeters < 2400);

  // 2. Pershing Square (LS) -> Kantor Bank (LV): rute jalan raya multi-segmen
  const lsToLv = computeGpsRoute(1480.42, -1803.13, 2185.46, 920.43);
  assert.ok(lsToLv.points.length >= 25, "Rute LS -> LV wajib mengikuti jaringan jalan raya asli");
  assert.ok(lsToLv.distanceMeters > 3000 && lsToLv.distanceMeters < 6500);

  // 3. Bandara LS -> San Fierro Downtown
  const lsToSf = computeGpsRoute(1698.49, -2329.69, -2031.73, 479.04);
  assert.ok(lsToSf.points.length >= 40);
  assert.ok(lsToSf.distanceMeters > 4500 && lsToSf.distanceMeters < 10000);

  // 4. Tujuan off-road (di dalam area Tambang/Hutan): tersambung mulus sampai titik akhir
  const offRoad = computeGpsRoute(1480.42, -1803.13, -491.70, -47.82);
  const lastPt = offRoad.points[offRoad.points.length - 1];
  assert.ok(Math.hypot(lastPt.x - (-491.70), lastPt.y - (-47.82)) < 2.5);

  // 5. Trim progres & re-route otomatis bila menyimpang > 55m
  const midPt = lsToLv.points[Math.floor(lsToLv.points.length / 2)];
  const trimmed = updateRouteProgress(lsToLv, midPt.x, midPt.y, 2185.46, 920.43);
  assert.ok(trimmed.distanceMeters < lsToLv.distanceMeters, "Jarak rute wajib berkurang saat pemain maju di jalur");

  const rerouted = updateRouteProgress(lsToLv, -400, -1000, 2185.46, 920.43);
  assert.ok(rerouted.points.length >= 15 && Math.hypot(rerouted.points[0].x - (-400), rerouted.points[0].y - (-1000)) < 1);
});

test("TUFF-10 — Dual-Channel Native GTA:SA GPS (Kuning Pekerjaan & Ungu Waypoint Independen)", () => {
  // 1. Parser payload 1-string gps:nativeRoute (OK, FALLBACK, CLEAR per-kanal, invalid)
  const parsedOk = parseNativeRoutePayload("OK|waypoint|397.8|-1329.2|1420|1480.4,-1803.1;1200.0,-1650.0;750.5,-1420.0;397.8,-1329.2");
  assert.ok(parsedOk && parsedOk.status === "ok" && parsedOk.source === "native");
  assert.equal(parsedOk.mode, "waypoint");
  assert.equal(parsedOk.channel, "waypoint");
  assert.equal(parsedOk.distanceMeters, 1420);
  assert.equal(parsedOk.points.length, 4);

  const parsedJob = parseNativeRoutePayload("OK|race|85.4|-298.3|1385|1480.4,-1803.1;1100.0,-1600.0;600.0,-1400.0;85.4,-298.3");
  assert.ok(parsedJob && parsedJob.status === "ok" && parsedJob.channel === "job");

  const parsedClearWp = parseNativeRoutePayload("CLEAR|waypoint");
  assert.ok(parsedClearWp && parsedClearWp.status === "clear" && parsedClearWp.channel === "waypoint");
  const parsedClearJob = parseNativeRoutePayload("CLEAR|job");
  assert.ok(parsedClearJob && parsedClearJob.status === "clear" && parsedClearJob.channel === "job");
  const parsedClearAll = parseNativeRoutePayload("CLEAR");
  assert.ok(parsedClearAll && parsedClearAll.status === "clear" && parsedClearAll.channel === "all");

  const parsedFb = parseNativeRoutePayload("FALLBACK|race|200.0|-400.0");
  assert.ok(parsedFb && parsedFb.status === "fallback" && parsedFb.channel === "job");
  assert.equal(parseNativeRoutePayload("INVALID_PAYLOAD"), null);

  // 2. trimRouteFromPlayer memotong rute di belakang pemain tanpa menghapus sumber native
  const trimmed = trimRouteFromPlayer(parsedOk, 1000.0, -1550.0);
  assert.ok(trimmed && trimmed.source === "native" && trimmed.points.length >= 2);
  assert.ok(trimmed.distanceMeters < parsedOk.distanceMeters, "Jarak rute native wajib berkurang saat pemain maju");

  // 3. Dual-channel simultan di Pause Menu: Rute Kerja Kuning + Waypoint Manual Ungu tidak saling menimpa
  const ids = [
    "pauseRoot", "pausePlayerName", "pausePlayerId", "pauseCash", "pauseBank",
    "pauseJob", "pauseLocation", "pauseOnline", "pausePing", "pauseServerInfo",
    "btnResume", "btnMap", "btnSettings", "btnQuit", "mapPanel", "settingsPanel",
    "quitModal", "btnCloseMap", "btnExpandMap", "btnExitFullscreen", "btnCloseSettings",
    "btnOpenHudSettings", "btnOpenNativeSettings", "btnCancelQuit", "btnConfirmQuit",
    "mapStage", "mapCanvas", "mapImage", "mapRouteSvg",
    "mapJobRouteOutline", "mapJobRouteLine", "mapJobRouteBadge", "mapJobMarker",
    "mapRouteOutline", "mapRouteLine", "mapRouteBadge",
    "mapLandmarksLayer", "mapPlayerMarker", "mapWaypointMarker",
    "mapInfoCard", "mapInfoIcon", "mapInfoTitle", "mapInfoCategory", "mapInfoMeta",
    "mapInfoDesc", "btnInfoClose", "btnInfoSetGps",
    "mapPreviewHint", "mapFullscreenHints", "mapCoordsReadout", "legendCategories",
    "legendCount", "landmarkList", "btnZoomIn", "btnZoomOut", "btnZoomReset",
    "btnClearGps", "pauseToast",
  ];
  const elMap = Object.fromEntries(ids.map((id) => [id, createMockElement("div")]));
  elMap.mapJobRouteBadge.classList.add("hidden");
  elMap.mapJobMarker.classList.add("hidden");
  elMap.mapRouteBadge.classList.add("hidden");
  elMap.mapWaypointMarker.classList.add("hidden");
  const doc = {
    getElementById: (id) => elMap[id] || null,
    createElement: (tag) => createMockElement(tag),
    createElementNS: (_ns, tag) => createMockElement(tag),
    querySelectorAll: () => [],
  };
  const win = { addEventListener: () => {} };
  const bridge = createBridgeMock();

  const ctrl = initPauseMenu({ doc, win, bridge });

  // A. Aktifkan Rute Pekerjaan (Supir Bus — kanal kuning)
  bridge.simulateServerEvent("pause:jobCp", "1|85.44|-298.28|2|1.50");
  bridge.simulateServerEvent(
    "gps:nativeRoute",
    "OK|race|85.44|-298.28|1385|1480.4,-1803.1;1100.0,-1600.0;600.0,-1400.0;85.44,-298.28"
  );
  assert.equal((elMap.mapJobRouteLine.getAttribute("points") || "").split(" ").length, 4,
    "Kanal Job wajib merender rute native kuning di #mapJobRouteLine");
  assert.equal(elMap.mapJobMarker.classList.contains("hidden"), false, "Pin kuning pekerjaan wajib tampil");
  assert.ok(elMap.mapJobRouteBadge.textContent.includes("Rute Kerja") && elMap.mapJobRouteBadge.textContent.includes("1.4 km"));

  // B. Pasang Waypoint Biasa (ungu) SAAT Bus masih aktif -> KEDUANYA tampil bersamaan!
  ctrl.placeWaypoint(397.8, -1329.2, "Showroom Kendaraan");
  bridge.simulateServerEvent(
    "gps:nativeRoute",
    "OK|waypoint|397.8|-1329.2|1420|1480.4,-1803.1;1200.0,-1650.0;750.5,-1420.0;397.8,-1329.2"
  );
  assert.equal((elMap.mapJobRouteLine.getAttribute("points") || "").split(" ").length, 4,
    "Memasang Waypoint ungu TIDAK BOLEH menghapus Rute Kerja kuning");
  assert.equal((elMap.mapRouteLine.getAttribute("points") || "").split(" ").length, 4,
    "Rute Waypoint ungu wajib tampil bersamaan di #mapRouteLine");
  assert.equal(elMap.mapJobRouteBadge.classList.contains("hidden"), false);
  assert.equal(elMap.mapRouteBadge.classList.contains("hidden"), false);

  // C. Hapus GPS Biasa (Klik Kanan / Tombol Hapus GPS) -> HANYA menghapus kanal ungu, kanal kuning TETAP UTUH!
  ctrl.clearWaypoint();
  assert.ok(bridge.emitted.some(([ev, ch]) => ev === "gps:clearTarget" && ch === "waypoint"),
    "clearWaypoint wajib mengirim gps:clearTarget khusus kanal 'waypoint'");
  assert.equal(elMap.mapRouteLine.getAttribute("points"), "");
  assert.equal(elMap.mapWaypointMarker.classList.contains("hidden"), true);
  assert.equal((elMap.mapJobRouteLine.getAttribute("points") || "").split(" ").length, 4,
    "Menghapus GPS biasa TIDAK BOLEH menghilangkan Rute Pekerjaan kuning");
  assert.equal(elMap.mapJobMarker.classList.contains("hidden"), false);

  // D. Selesai Pekerjaan -> Kanal kuning bersih otomatis
  bridge.simulateServerEvent("pause:jobCp", "0|0.00|0.00|0|0.00");
  assert.equal(elMap.mapJobRouteLine.getAttribute("points"), "");
  assert.equal(elMap.mapJobMarker.classList.contains("hidden"), true);

  // 4. Verifikasi kabel Pawn (anti-timpa CP fisik pekerjaan), HUD dual-layer, & modul C++ dual-channel
  const hudInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/hud_system.inc"), "utf8");
  const pauseInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/pause_system.inc"), "utf8");
  const workerInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_worker.inc"), "utf8");
  assert.ok(hudInc.includes("if (!gPlayer[playerid][pJobCpActive])"),
    "Minimap_SetManualWaypoint wajib melindungi checkpoint fisik SA-MP saat pJobCpActive aktif");
  assert.ok(hudInc.includes("Minimap_SetJobCheckpoint") && hudInc.includes("pJobCpKind] = 3"),
    "hud_system.inc wajib menyimpan pJobCpKind=3 terpisah dari slot pWpActive");
  assert.ok(pauseInc.includes('\\"jobCpActive\\"') && pauseInc.includes('\\"wpActive\\"'),
    "Pause_PushState wajib mengirim kedua slot jobCpActive dan wpActive");
  assert.ok(workerInc.includes("Minimap_SetJobCheckpoint(") && workerInc.includes("SetPlayerRaceCheckpoint("));

  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");
  assert.ok(hudHtml.includes('id="mm-job-route-line"') && hudHtml.includes('id="mm-route-line"'));
  assert.ok(hudHtml.includes('id="mm-job-checkpoint"') && hudHtml.includes('id="mm-job-edge-arrow"') && hudHtml.includes('id="mm-job-dist"'));
  assert.ok(hudJs.includes("onCef('hud:minimapJobCp'") && hudJs.includes("onCef('hud:minimapWaypoint'") && hudJs.includes("onCef('gps:nativeRoute'"));

  const nativeGpsCpp = "D:/omp-cef-custom/src/client/core/browser/native_gps.cpp";
  if (fs.existsSync(nativeGpsCpp)) {
    const cpp = fs.readFileSync(nativeGpsCpp, "utf8");
    assert.ok(cpp.includes("0x96F050") && cpp.includes("0x4515D0"), "native_gps.cpp wajib memakai ThePaths 0x96F050 & DoPathSearch 0x4515D0");
    assert.ok(cpp.includes("NativeGpsChannel::Job") && cpp.includes("NativeGpsChannel::Waypoint"),
      "native_gps.cpp wajib memisahkan kanal Job dan Waypoint secara independen");
    assert.ok(cpp.includes("__try") && cpp.includes("__except"), "native_gps.cpp wajib dibungkus SEH guard");
    assert.ok(cpp.includes("m_nPedFlags.bInVehicle"), "native_gps.cpp wajib mengecek bInVehicle (anti-regresi)");
  }
});

test("Loading maps Pawn identity safely and ignores events after shutdown", () => {
  const els = {};
  const doc = { getElementById: id => els[id] ??= createMockElement() };
  const win = { performance: { now: () => 0 }, setInterval: () => 1, clearInterval() {} };
  const bridge = createBridgeMock();
  initLoadingScreen({doc, win, bridge});
  bridge.simulateServerEvent("loadingscreen:init", 0, 1, 1, "Bent", 7, 50, 16);
  assert.equal(els.identity.textContent, "Bent");
  assert.equal(els.online.textContent, "7 / 50");
  assert.equal(els.ping.textContent, "16 ms");
  assert.equal(els.progressBar.style.width, "100%");
  els.bgAudio.paused = false;
  bridge.simulateServerEvent("loadingscreen:stop");
  bridge.simulateServerEvent("loadingscreen:init", 0, 1, 1, "Other", 9, 50, 2);
  els.enterCity.dispatch("click");
  assert.equal(els.identity.textContent, "Bent");
  assert.equal(els.bgAudio.paused, true);
  assert.ok(els.enterCity.disabled);
  assert.deepEqual(bridge.emitted, [["loadingscreen:ui_ready"]]);
});
