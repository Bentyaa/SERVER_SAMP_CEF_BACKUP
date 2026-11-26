import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  clearMockState,
  emitCef,
  getMockEmittedEvents,
  onCef,
  simulateServerEvent,
} from "../src/bridge/cef-bridge.js";
import {
  BAN_DURATION_PRESETS,
  LOCKED_ITEM_LABEL,
  MAX_GIVEMONEY,
  MAX_SETMONEY,
  REASON_MIN_LEN,
  canActByHierarchy,
  computeActionStates,
  createForceCloseHandler,
  filterAndSortPlayers,
  formatDistance,
  formatDurationSec,
  formatUsd,
  renderAuditLogRowElement,
  renderPlayerRowElement,
  validateDmMessage,
  validateMoneyAction,
  validateReason,
  validateSetAdminAction,
} from "../src/pages/adminpanel/adminpanel.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createFakeDocumentRejectingInnerHtml() {
  function makeNode(tag) {
    const attrs = new Map();
    const children = [];
    const node = {
      tagName: tag.toUpperCase(),
      className: "",
      textContent: "",
      type: "",
      children,
      setAttribute(k, v) {
        attrs.set(k, String(v));
      },
      getAttribute(k) {
        return attrs.get(k);
      },
      appendChild(child) {
        children.push(child);
        return child;
      },
    };
    Object.defineProperty(node, "innerHTML", {
      get() {
        return "";
      },
      set() {
        throw new Error("XSS VIOLATION: innerHTML dilarang pada adminpanel!");
      },
    });
    return node;
  }

  return {
    createElement(tag) {
      return makeNode(tag);
    },
  };
}

test("A-19 — struktur UI /tx: 0 innerHTML, maks 1 backdrop-filter, html/body transparan, 5 sub-tab, badge item terkunci", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/adminpanel/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/adminpanel/adminpanel.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/adminpanel/adminpanel.js"), "utf8");

  // 0 innerHTML di adminpanel.js
  assert.equal(/\binnerHTML\s*=/.test(js), false, "adminpanel.js tidak boleh memakai innerHTML");

  // Maksimal 1 backdrop-filter (.tx-panel memakai .glass-card--strong; CSS halaman = 0 backdrop-filter)
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "adminpanel.css harus memiliki 0 backdrop-filter");
  const glassCardCount = (html.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length;
  assert.equal(glassCardCount, 1, "Hanya boleh ada tepat 1 .glass-card aktif di layar /tx");

  // html & body transparan
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);

  // Struktur navigasi & 5 sub-tab ala txAdmin
  for (const nav of ["players", "dashboard", "main", "bans", "logs", "announce"]) {
    assert.ok(html.includes(`data-nav="${nav}"`), `Nav tab ${nav} wajib ada`);
  }
  for (const sub of ["actions", "info", "ids", "history", "ban"]) {
    assert.ok(html.includes(`data-subtab="${sub}"`), `Sub-tab ${sub} wajib ada`);
  }

  // Badge item terkunci & tombol disabled
  assert.ok(html.includes(LOCKED_ITEM_LABEL), "Label item terkunci wajib tampil di HTML");
  assert.match(html, /id="actGiveItemBtn"[^>]*disabled/);
  assert.match(html, /id="actClearInvBtn"[^>]*disabled/);
  // Konfirmasi 2 langkah ada
  assert.ok(html.includes('id="confirmOverlay"'), "Dialog konfirmasi 2 langkah wajib ada");
});

test("A-19 — label durasi ban memakai kata utuh bahasa Indonesia (jam/hari/minggu/Permanen)", () => {
  const labels = BAN_DURATION_PRESETS.map((p) => p.label);
  assert.deepEqual(labels, ["2 jam", "8 jam", "1 hari", "2 hari", "1 minggu", "2 minggu", "Permanen"]);
  for (const lbl of labels) {
    assert.equal(/\b\d+\s*[hwdm]\b/i.test(lbl), false, `Singkatan Inggris dilarang: ${lbl}`);
  }
});

test("A-19 — pencarian (ID/Nama/Akun), pengurutan (ID/Nama/Jarak/Playtime), dan filter chip", () => {
  const sample = [
    { id: 12, charId: 102, name: "Zaki Pratama", account: "zaki_rp", distance: 250, playtimeSec: 3600, adminLevel: 0, duty: false, frozen: true, ko: false },
    { id: 3, charId: 101, name: "Andi Saputra", account: "andi_mod", distance: 15, playtimeSec: 72000, adminLevel: 2, duty: true, frozen: false, ko: false },
    { id: 7, charId: 103, name: "Budi Santoso", account: "budi_99", distance: -1, playtimeSec: 18000, adminLevel: 0, duty: false, frozen: false, ko: true },
  ];

  // Sort default ID
  assert.deepEqual(filterAndSortPlayers(sample, { sortBy: "id" }).map((p) => p.id), [3, 7, 12]);
  // Sort Nama
  assert.deepEqual(filterAndSortPlayers(sample, { sortBy: "name" }).map((p) => p.id), [3, 7, 12]);
  // Sort Jarak terdekat (-1 / beda VW di akhir)
  assert.deepEqual(filterAndSortPlayers(sample, { sortBy: "distance" }).map((p) => p.id), [3, 12, 7]);
  // Sort Playtime tertinggi
  assert.deepEqual(filterAndSortPlayers(sample, { sortBy: "playtime" }).map((p) => p.id), [3, 7, 12]);

  // Search by ID, Nama, Akun
  assert.deepEqual(filterAndSortPlayers(sample, { search: "12" }).map((p) => p.id), [12]);
  assert.deepEqual(filterAndSortPlayers(sample, { search: "budi" }).map((p) => p.id), [7]);
  assert.deepEqual(filterAndSortPlayers(sample, { search: "andi_mod" }).map((p) => p.id), [3]);

  // Filter chips
  assert.deepEqual(filterAndSortPlayers(sample, { filterChip: "admin" }).map((p) => p.id), [3]);
  assert.deepEqual(filterAndSortPlayers(sample, { filterChip: "duty" }).map((p) => p.id), [3]);
  assert.deepEqual(filterAndSortPlayers(sample, { filterChip: "frozen" }).map((p) => p.id), [12]);
  assert.deepEqual(filterAndSortPlayers(sample, { filterChip: "ko" }).map((p) => p.id), [7]);
});

test("A-08 & A-13 — validasi alasan >= 10 karakter, DM 5-160 karakter, cap uang Lv 5, & setadmin 0..4", () => {
  assert.equal(REASON_MIN_LEN, 10);
  assert.equal(validateReason("").ok, false);
  assert.equal(validateReason("         ").ok, false);
  assert.equal(validateReason("spam").ok, false);
  assert.equal(validateReason("123456789").ok, false);
  assert.equal(validateReason("Melanggar aturan roleplay kota").ok, true);

  assert.equal(validateDmMessage("hai").ok, false);
  assert.equal(validateDmMessage("Halo, mohon rapikan RP Anda").ok, true);

  // Give money cap +/-10jt
  assert.equal(validateMoneyAction("givemoney", "0", "Alasan kompensasi valid").ok, false);
  assert.equal(validateMoneyAction("givemoney", String(MAX_GIVEMONEY + 1), "Alasan kompensasi valid").ok, false);
  assert.equal(validateMoneyAction("givemoney", String(-MAX_GIVEMONEY - 1), "Alasan kompensasi valid").ok, false);
  assert.equal(validateMoneyAction("givemoney", "5000", "pendek").ok, false);
  assert.equal(validateMoneyAction("givemoney", "-5000", "Alasan koreksi saldo valid").ok, true);

  // Set money cap 0..50jt
  assert.equal(validateMoneyAction("setmoney", "-1", "Alasan koreksi saldo valid").ok, false);
  assert.equal(validateMoneyAction("setmoney", String(MAX_SETMONEY + 1), "Alasan koreksi saldo valid").ok, false);
  assert.equal(validateMoneyAction("setmoney", "0", "Alasan reset saldo valid").ok, true);
  assert.equal(validateMoneyAction("setmoney", "50000000", "Alasan batas maksimum valid").ok, true);

  // Set admin 0..4 saja (Lv 5 hanya bootstrap root DB)
  assert.equal(validateSetAdminAction("5", "Alasan promosi owner ilegal").ok, false);
  assert.equal(validateSetAdminAction("-1", "Alasan negatif ilegal").ok, false);
  assert.equal(validateSetAdminAction("2", "pendek").ok, false);
  assert.equal(validateSetAdminAction("2", "Promosi Moderator masa percobaan").ok, true);
});

test("A-03, A-04, A-14 — hierarki ketat & tombol item selalu terkunci di computeActionStates", () => {
  assert.equal(canActByHierarchy(1, 2, false, false), false);
  assert.equal(canActByHierarchy(2, 2, false, false), false);
  assert.equal(canActByHierarchy(2, 1, false, false), true);
  assert.equal(canActByHierarchy(5, 5, false, true), false);

  const helperCaps = {
    goto: true, bring: true, spectate: true, freeze: true, healPlayer: true,
    dm: true, warn: true, kick: true, moneyAdjust: false, setAdmin: false, itemPanel: false,
  };

  // Helper (Lv 1) menargetkan Moderator (Lv 2) -> bring, freeze, warn, kick ditolak
  const vsHigher = computeActionStates({
    self: { id: 1, adminLevel: 1, spectating: false },
    target: { id: 2, adminLevel: 2 },
    capabilities: helperCaps,
    reason: "Alasan moderasi cukup panjang",
    dmText: "Pesan DM valid untuk tes",
  });
  assert.equal(vsHigher.bringDisabled, true);
  assert.equal(vsHigher.freezeDisabled, true);
  assert.equal(vsHigher.warnDisabled, true);
  assert.equal(vsHigher.kickDisabled, true);
  assert.equal(vsHigher.moneyDisabled, true);
  assert.equal(vsHigher.setAdminDisabled, true);
  assert.equal(vsHigher.itemActionsDisabled, true);

  // Owner (Lv 5) menargetkan Pemain (Lv 0) dengan alasan valid -> semua aktif KECUALI item
  const ownerVsPlayer = computeActionStates({
    self: { id: 0, adminLevel: 5, spectating: false },
    target: { id: 5, adminLevel: 0 },
    capabilities: { ...helperCaps, moneyAdjust: true, setAdmin: true },
    reason: "Alasan moderasi lengkap dan valid",
    dmText: "Pesan DM resmi dari Owner",
  });
  assert.equal(ownerVsPlayer.warnDisabled, false);
  assert.equal(ownerVsPlayer.kickDisabled, false);
  assert.equal(ownerVsPlayer.moneyDisabled, false);
  assert.equal(ownerVsPlayer.setAdminDisabled, false);
  assert.equal(ownerVsPlayer.itemActionsDisabled, true);
});

test("A-16 — renderer baris pemain & log audit tahan XSS (0 innerHTML, literal textContent)", () => {
  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(1)"><script>pwn()</script>';

  const pRow = renderPlayerRowElement(fakeDoc, {
    id: 9,
    charId: 99,
    name: xss,
    account: xss,
    distance: 42,
    playtimeSec: 7200,
    ping: 35,
    adminLevel: 0,
    duty: false,
    frozen: true,
    ko: false,
    spectating: false,
  });
  assert.equal(pRow.children[1].children[0].textContent, xss);

  const lRow = renderAuditLogRowElement(fakeDoc, {
    id: 1,
    category: "admin_sec",
    action: "auth_denied",
    summary: xss,
    ts: "26/11 19:00",
  });
  assert.equal(lRow.children[2].textContent, xss);

  assert.equal(formatUsd(1250000), "$1.250.000");
  assert.equal(formatDurationSec(3660), "1j 1m");
  assert.equal(formatDistance(-1), "Beda VW/Int");
});

test("A-06 & A-07 — handler admin:force_close & bridge event admin:* berjalan di Mock Mode", () => {
  clearMockState();
  const closedReasons = [];
  onCef("admin:force_close", createForceCloseHandler({ onClose: (r) => closedReasons.push(r) }));

  const delivered = simulateServerEvent("admin:force_close", "Level admin Anda berubah; panel ditutup otomatis.");
  assert.equal(delivered, 1);
  assert.deepEqual(closedReasons, ["Level admin Anda berubah; panel ditutup otomatis."]);

  emitCef("admin:player_action", "warn", 3, 14, 0, "Melanggar aturan roleplay di area publik");
  const emitted = getMockEmittedEvents();
  assert.equal(emitted.length, 1);
  assert.equal(emitted[0].eventName, "admin:player_action");
  assert.deepEqual(emitted[0].args, ["warn", 3, 14, 0, "Melanggar aturan roleplay di area publik"]);
});

test("A-21 & keamanan Pawn Irisan 2 — spectate terisolasi, BROWSER_ID_ADMIN=1008, dan tidak menyentuh inventory", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const spec = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_spectate.inc"), "utf8");
  const panel = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_panel.inc"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_ADMIN\s+1008/);
  assert.match(cfg, /CEF_URL_ADMIN\s+"http:\/\/cef\/rp_ui\/pages\/adminpanel\/index\.html"/);

  // admin_spectate.inc TIDAK boleh menulis pLoggedIn, pSpawned, atau pCharSelectOpen
  const specCode = spec.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/\[pLoggedIn\]\s*=/.test(specCode), false, "admin_spectate tidak boleh mengubah pLoggedIn");
  assert.equal(/\[pSpawned\]\s*=/.test(specCode), false, "admin_spectate tidak boleh mengubah pSpawned");
  assert.equal(/\[pCharSelectOpen\]\s*=/.test(specCode), false, "admin_spectate tidak boleh mengubah pCharSelectOpen");
  assert.ok(specCode.includes("pAdminSpectating"), "Harus memakai flag terpisah pAdminSpectating");

  // Perintah /tx (alias /ap, /admin) + /spec + /freeze + /unfreeze + /warn ada di admin_panel.inc
  for (const cmd of ["tx", "spec", "freeze", "unfreeze", "warn"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(panel), `Command /${cmd} wajib ada di admin_panel.inc`);
  }
  assert.ok(/alias:tx\("ap",\s*"admin"\)/.test(panel), "Alias /ap dan /admin untuk /tx wajib ada");

  // Server menolak event item palsu
  assert.ok(panel.includes("Menunggu inventory terverifikasi"), "Server harus menolak aksi item palsu");
});
