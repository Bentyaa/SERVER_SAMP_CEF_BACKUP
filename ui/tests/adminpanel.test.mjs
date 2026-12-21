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
  LOCKED_VEH_SPAWN_LABEL,
  MAX_GIVEMONEY,
  MAX_SETMONEY,
  REASON_MIN_LEN,
  canActByHierarchy,
  clampPanelBounds,
  computeActionStates,
  createForceCloseHandler,
  filterAndSortPlayers,
  formatDistance,
  formatDurationSec,
  formatUsd,
  renderAuditLogRowElement,
  renderBanRowElement,
  renderItemCatalogChipElement,
  renderNoteRowElement,
  renderPlayerRowElement,
  renderReportChatBubbleElement,
  renderReportRowElement,
  renderWarnRowElement,
  validateAnnouncement,
  validateBanAction,
  validateClearAreaAction,
  validateCoordsInput,
  validateDmMessage,
  validateGiveItemAction,
  validateJailAction,
  validateMoneyAction,
  validateMuteAction,
  validateNoteText,
  validateReason,
  validateSetAdminAction,
  validateSetFactionAction,
  formatFactionLabel,
  validateSpawnVehicleModel,
  validateTicketResolution,
} from "../src/pages/adminpanel/adminpanel.js";
import {
  formatCountdownMmSs,
  renderTicketMessageElement,
  validateTicketChatMsg,
  validateTicketCreate,
} from "../src/pages/ticket/ticket.js";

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

  // Struktur navigasi & 5 sub-tab ala txAdmin (+ Tab Tiket Irisan 5)
  for (const nav of ["players", "dashboard", "main", "bans", "logs", "announce", "reports"]) {
    assert.ok(html.includes(`data-nav="${nav}"`), `Nav tab ${nav} wajib ada`);
  }
  for (const sub of ["actions", "info", "ids", "history", "ban"]) {
    assert.ok(html.includes(`data-subtab="${sub}"`), `Sub-tab ${sub} wajib ada`);
  }

  // Aksi Item & Inventory terbuka (pure-DOM chips, 0 <select>, tombol Give Item & Clear Inv ada)
  assert.ok(html.includes('id="itemCatalogPills"'), "Daftar chip item katalog wajib ada di HTML");
  assert.ok(html.includes('id="itemQtyInput"'), "Input jumlah item wajib ada di HTML");
  assert.ok(html.includes('id="itemReasonInput"'), "Input alasan item wajib ada di HTML");
  assert.ok(html.includes('id="actGiveItemBtn"'), "Tombol Give Item wajib ada di HTML");
  assert.ok(html.includes('id="actClearInvBtn"'), "Tombol Clear Inv wajib ada di HTML");
  // Set Faksi di panel /tx (pure-DOM pills, 0 <select>)
  assert.ok(html.includes('id="setFactionPills"'), "Pilihan chip Set Faksi wajib ada di HTML");
  assert.ok(html.includes('id="setFactionRankPills"'), "Pilihan chip Pangkat Faksi wajib ada di HTML");
  assert.ok(html.includes('id="actSetFactionBtn"'), "Tombol Set Faksi wajib ada di HTML");
  assert.ok(html.includes('id="infoFaction"'), "Info Faksi pemain wajib ada di sub-tab Info");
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

test("A-03, A-04, A-14 — hierarki ketat & aksi item (Give Item Lv 2+, Clear Inv Lv 3+) di computeActionStates", () => {
  assert.equal(canActByHierarchy(1, 2, false, false), false);
  assert.equal(canActByHierarchy(2, 2, false, false), false);
  assert.equal(canActByHierarchy(2, 1, false, false), true);
  assert.equal(canActByHierarchy(5, 5, false, true), false);
  assert.equal(canActByHierarchy(5, 5, true, true), true);

  const helperCaps = {
    goto: true, bring: true, spectate: true, freeze: true, healPlayer: true,
    dm: true, warn: true, kick: true, moneyAdjust: false, setAdmin: false, itemPanel: false, clearInv: false,
  };

  // Helper (Lv 1) menargetkan Moderator (Lv 2) -> bring, freeze, warn, kick, item ditolak
  const vsHigher = computeActionStates({
    self: { id: 1, adminLevel: 1, spectating: false },
    target: { id: 2, adminLevel: 2 },
    capabilities: helperCaps,
    reason: "Alasan moderasi cukup panjang",
    dmText: "Pesan DM valid untuk tes",
    selectedItemId: 1,
  });
  assert.equal(vsHigher.bringDisabled, true);
  assert.equal(vsHigher.freezeDisabled, true);
  assert.equal(vsHigher.warnDisabled, true);
  assert.equal(vsHigher.kickDisabled, true);
  assert.equal(vsHigher.moneyDisabled, true);
  assert.equal(vsHigher.setAdminDisabled, true);
  assert.equal(vsHigher.giveItemDisabled, true);
  assert.equal(vsHigher.clearInvDisabled, true);
  assert.equal(vsHigher.itemActionsDisabled, true);

  // Moderator (Lv 2) menargetkan Pemain (Lv 0) -> Give Item aktif, Clear Inv tetap terkunci (Lv 3+)
  const modVsPlayer = computeActionStates({
    self: { id: 2, adminLevel: 2, spectating: false },
    target: { id: 5, adminLevel: 0 },
    capabilities: { ...helperCaps, itemPanel: true, clearInv: false },
    reason: "",
    itemReason: "Kompensasi bug kehilangan item",
    dmText: "",
    selectedItemId: 2,
  });
  assert.equal(modVsPlayer.giveItemDisabled, false);
  assert.equal(modVsPlayer.clearInvDisabled, true);

  // Owner (Lv 5) menargetkan Pemain (Lv 0) & diri sendiri -> Give Item dan Clear Inv aktif
  const ownerVsPlayer = computeActionStates({
    self: { id: 0, adminLevel: 5, spectating: false },
    target: { id: 5, adminLevel: 0 },
    capabilities: { ...helperCaps, moneyAdjust: true, setAdmin: true, itemPanel: true, clearInv: true },
    reason: "Alasan moderasi lengkap dan valid",
    dmText: "Pesan DM resmi dari Owner",
    selectedItemId: 1,
  });
  assert.equal(ownerVsPlayer.warnDisabled, false);
  assert.equal(ownerVsPlayer.kickDisabled, false);
  assert.equal(ownerVsPlayer.moneyDisabled, false);
  assert.equal(ownerVsPlayer.setAdminDisabled, false);
  assert.equal(ownerVsPlayer.giveItemDisabled, false);
  assert.equal(ownerVsPlayer.clearInvDisabled, false);

  const ownerSelf = computeActionStates({
    self: { id: 0, adminLevel: 5, spectating: false },
    target: { id: 0, adminLevel: 5 },
    capabilities: { ...helperCaps, itemPanel: true, clearInv: true },
    itemReason: "Uji coba pemberian item mandiri",
    selectedItemId: 3,
  });
  assert.equal(ownerSelf.giveItemDisabled, false);
  assert.equal(ownerSelf.clearInvDisabled, false);

  // Validasi Give Item & XSS-safe chip renderer
  assert.equal(validateGiveItemAction({ itemId: 0, qty: 1, maxStack: 10, reason: "Alasan valid minimal 10 kar" }).ok, false);
  assert.equal(validateGiveItemAction({ itemId: 1, qty: 11, maxStack: 10, reason: "Alasan valid minimal 10 kar" }).ok, false);
  assert.equal(validateGiveItemAction({ itemId: 1, qty: 2, maxStack: 10, reason: "pendek" }).ok, false);
  assert.equal(validateGiveItemAction({ itemId: 1, qty: 2, maxStack: 10, reason: "Kompensasi uji coba inventory" }).ok, true);

  // Validasi Set Faksi di /tx (Lv 3+, encode fid*10+rank, 0=Warga)
  assert.equal(validateSetFactionAction(9, 1, "Penugasan tidak valid melebihi 8").ok, false);
  assert.equal(validateSetFactionAction(1, 7, "Penugasan pangkat melebihi rank 6").ok, false);
  assert.equal(validateSetFactionAction(1, 6, "pendek").ok, false);
  const sfOk = validateSetFactionAction(1, 6, "Penunjukan Kapolres resmi Kota Impian");
  assert.equal(sfOk.ok, true);
  assert.equal(sfOk.encodedParam, 16);
  const sfClear = validateSetFactionAction(0, 5, "Pelepasan anggota faksi atas permintaan");
  assert.equal(sfClear.ok, true);
  assert.equal(sfClear.encodedParam, 0);
  assert.equal(formatFactionLabel(0, 0), "Warga Sipil");
  assert.ok(formatFactionLabel(2, 4).includes("EMS") && formatFactionLabel(2, 4).includes("Rank 4"));

  const seniorSetFac = computeActionStates({
    self: { id: 1, adminLevel: 3, spectating: false },
    target: { id: 5, adminLevel: 0 },
    capabilities: { ...helperCaps, setFaction: true },
    setFactionReason: "Penempatan resmi ke Kepolisian SAPD",
  });
  assert.equal(seniorSetFac.setFactionDisabled, false);
  const modSetFac = computeActionStates({
    self: { id: 2, adminLevel: 2, spectating: false },
    target: { id: 5, adminLevel: 0 },
    capabilities: { ...helperCaps, setFaction: false },
    setFactionReason: "Penempatan resmi ke Kepolisian SAPD",
  });
  assert.equal(modSetFac.setFactionDisabled, true);

  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(1)">';
  const chipEl = renderItemCatalogChipElement(fakeDoc, { id: 4, name: xss }, true);
  assert.equal(chipEl.textContent, `#4 ${xss}`);
  assert.equal(chipEl.className, "filter-chip is-active");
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

  // Aksi item di server wajib otoritatif via Inv_AdminGrantItem / Inv_AdminClearInventory + cek izin & hierarki
  assert.ok(panel.includes("Inv_AdminGrantItem(") && panel.includes("Inv_AdminClearInventory("), "Server /tx wajib memakai API atomik Inv_AdminGrantItem & Inv_AdminClearInventory");
  assert.ok(panel.includes("ACT_ITEM_PANEL") && panel.includes("ACT_CLEAR_INV"), "Server /tx wajib menegakkan ACT_ITEM_PANEL & ACT_CLEAR_INV");
  assert.ok(panel.includes("ACT_SET_FACTION") && panel.includes("FactionCore_SetMemberFactionPublic"), "Server /tx wajib menegakkan ACT_SET_FACTION dan memanggil FactionCore_SetMemberFactionPublic");
  assert.ok(panel.includes("AdminPanel_SendItemCatalog"), "Server /tx wajib mengirim katalog item DB via admin:item_catalog");
});

test("A-09..A-12 — validasi Ban bertingkat, Mute/Jail, Player Notes, & renderer Irisan 3 bebas XSS", () => {
  // Moderator (Lv 2): maks 24 jam (1440 menit), tolak > 24 jam & Permanen
  assert.equal(validateBanAction({ minutes: 1440, reason: "Pelanggaran berat di area kota", maxBanMinutes: 1440, canPermBan: false }).ok, true);
  assert.equal(validateBanAction({ minutes: 1440, reason: "Pelanggaran berat di area kota", maxBanMinutes: 1440, canPermBan: false }).needsTwoStepConfirm, false);
  assert.equal(validateBanAction({ minutes: 2880, reason: "Pelanggaran berat di area kota", maxBanMinutes: 1440, canPermBan: false }).ok, false);
  assert.equal(validateBanAction({ minutes: 0, reason: "Pelanggaran berat di area kota", maxBanMinutes: 1440, canPermBan: false }).ok, false);

  // Senior Admin (Lv 3): maks 14 hari (20160 menit), > 24 jam wajib 2-step confirm, tolak Permanen
  const lv3Ban = validateBanAction({ minutes: 10080, reason: "Pelanggaran berulang berat di kota", maxBanMinutes: 20160, canPermBan: false });
  assert.equal(lv3Ban.ok, true);
  assert.equal(lv3Ban.needsTwoStepConfirm, true);
  assert.equal(validateBanAction({ minutes: 0, reason: "Pelanggaran berulang berat di kota", maxBanMinutes: 20160, canPermBan: false }).ok, false);

  // Head Admin (Lv 4+): Permanen diizinkan + wajib 2-step confirm
  const lv4Perm = validateBanAction({ minutes: 0, reason: "Penggunaan cheat berbahaya terbukti", maxBanMinutes: 2147483647, canPermBan: true });
  assert.equal(lv4Perm.ok, true);
  assert.equal(lv4Perm.needsTwoStepConfirm, true);

  // Mute (Lv 1 maks 60m, Lv 2+ maks 1440m) & Jail (maks 1440m) & Notes (5..250)
  assert.equal(validateMuteAction({ minutes: 61, reason: "Spam chat OOC berulang kali", maxMuteMinutes: 60 }).ok, false);
  assert.equal(validateMuteAction({ minutes: 30, reason: "Spam chat OOC berulang kali", maxMuteMinutes: 60 }).ok, true);
  assert.equal(validateJailAction({ minutes: 1441, reason: "Powergaming berat di area publik" }).ok, false);
  assert.equal(validateJailAction({ minutes: 20, reason: "Powergaming berat di area publik" }).ok, true);
  assert.equal(validateNoteText("abc").ok, false);
  assert.equal(validateNoteText("Sudah ditegur lisan terkait etika RP").ok, true);

  // Renderer Note, Warn, Ban 100% bebas innerHTML & IP null tidak pernah tampil
  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(9)">';
  const noteEl = renderNoteRowElement(fakeDoc, { id: 1, author: xss, note: xss, ts: "26/11 20:10" }, { canRevoke: false });
  assert.equal(noteEl.children[1].textContent, xss);

  const warnEl = renderWarnRowElement(fakeDoc, { id: 5, admin: "Mod", reason: xss, active: false, revokedBy: "Senior", revokeReason: xss, ts: "26/11 20:11" }, { canUnwarn: false });
  assert.equal(warnEl.children[1].textContent, xss);

  const banEl = renderBanRowElement(fakeDoc, { id: 8, username: "uji_ban", ip: null, admin: "Mod", reason: xss, active: true, expires: "Permanen", ts: "26/11 20:12" }, { canUnban: false });
  assert.equal(banEl.children[0].children[0].textContent.includes("IP:"), false);
  assert.equal(banEl.children[1].textContent, xss);
});

test("A-18, A-22a, A-23 — verifikasi statis modul moderasi Irisan 3 (3 titik ban, waktu DB, privasi IP/GPCI)", () => {
  const mod = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_moderation.inc"), "utf8");
  const auth = fs.readFileSync(path.join(REPO_ROOT, "server/src/auth/auth_system.inc"), "utf8");
  const ch = fs.readFileSync(path.join(REPO_ROOT, "server/src/character/char_system.inc"), "utf8");
  const panel = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_panel.inc"), "utf8");

  // 3 titik cek ban: OnPlayerConnect, Auth_Account, OnCharSelectedLoaded
  assert.ok(mod.includes("OnAdminConnectBanChecked"), "Titik cek ban #1 (OnPlayerConnect) wajib ada");
  assert.ok(auth.includes("NOT EXISTS (SELECT 1 FROM bans") && auth.includes("b.user_id=u.id") && auth.includes("b.ip="), "Titik cek ban #2 (auth) wajib ada");
  assert.ok(ch.includes("is_banned"), "Titik cek ban #3 (char load) wajib ada");

  // Waktu DB pada Jail & Mute (DATE_ADD + TIMESTAMPDIFF, tanpa gettime)
  assert.ok(mod.includes("DATE_ADD(NOW(), INTERVAL %d MINUTE)"), "Jail/Mute wajib pakai jam DB DATE_ADD(NOW(), ...)");
  assert.ok(ch.includes("TIMESTAMPDIFF(SECOND, NOW(), c.jail_expires_at)"), "Char load wajib pakai TIMESTAMPDIFF DB untuk jail");
  assert.ok(ch.includes("TIMESTAMPDIFF(SECOND, NOW(), c.mute_expires_at)"), "Char load wajib pakai TIMESTAMPDIFF DB untuk mute");

  // Audit wajib view_identifiers & re-check DB untuk IDs Lv 5
  assert.ok(mod.includes('"view_identifiers"'), "Akses IDs wajib mencatat audit view_identifiers");
  assert.ok(panel.includes("ADMIN_PEND_VIEW_IDS"), "admin:req_player_ids wajib melewati re-check DB async");

  // Command moderasi Irisan 3 lengkap
  for (const cmd of ["jail", "unjail", "ojail", "ajail", "mute", "unmute", "unban", "oban", "banip", "unbanip", "owarn", "unwarn", "awarn", "clearwarn", "getip", "aka", "akaip", "checkakun", "ostats"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(mod), `Command /${cmd} wajib ada di admin_moderation.inc`);
  }
});

test("anti-overflow buffer mysql_format — setiap buffer query di auth/char/admin punya ruang cukup", () => {
  const files = [
    "server/src/character/char_system.inc",
    "server/src/auth/auth_system.inc",
    "server/src/admin/admin_core.inc",
    "server/src/admin/admin_moderation.inc",
    "server/src/admin/admin_world.inc",
    "server/src/admin/admin_reports.inc",
    "server/src/admin/admin_tools.inc",
    "server/src/admin/admin_panel.inc",
    "server/src/commands/admin_cmds.inc",
    "server/src/vehicles/veh_core.inc",
    "server/src/vehicles/veh_world_points.inc",
    "server/src/jobs/job_disnaker_pasar.inc",
    "server/src/jobs/job_worker.inc",
    "server/src/factions/faction_core.inc",
    "server/src/factions/faction_services.inc",
    "server/src/factions/faction_crime.inc",
    "server/src/lifestyle/lifestyle_wardrobe.inc",
    "server/src/lifestyle/lifestyle_phone.inc",
  ];
  for (const rel of files) {
    const txt = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const lines = txt.split(/\r?\n/);
    const sizes = new Map();
    for (let i = 0; i < lines.length; i++) {
      for (const dm of lines[i].matchAll(/\b([A-Za-z_]\w*)\[(\d+)\]/g)) {
        sizes.set(`${i}:${dm[1]}`, Number(dm[2]));
      }
    }
    const re = /mysql_format\s*\(\s*\w+\s*,\s*(\w+)\s*,\s*sizeof\s*\(\s*\1\s*\)\s*,([\s\S]*?)\);/g;
    let m;
    while ((m = re.exec(txt)) !== null) {
      const varName = m[1];
      const lineNo = txt.slice(0, m.index).split(/\r?\n/).length;
      let bufSize = -1;
      for (let ln = lineNo - 1; ln >= Math.max(0, lineNo - 120); ln--) {
        if (sizes.has(`${ln}:${varName}`)) {
          bufSize = sizes.get(`${ln}:${varName}`);
          break;
        }
      }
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
      const eCount = (fmtBody.match(/%e/g) || []).length;
      const dCount = (fmtBody.match(/%d/g) || []).length;
      const minRequired = fmtLen + eCount * 48 + dCount * 10 + 32;
      assert.ok(
        bufSize >= minRequired,
        `Buffer mysql_format terlalu sempit di ${rel}:${lineNo} (${varName}[${bufSize}], fmtLen=${fmtLen}, butuh >= ${minRequired})`
      );
    }
  }
});

test("Irisan 4 — validasi Tab Main & Pengumuman, kunci Spawn Vehicle/NoClip, & audit statis admin_world.inc", () => {
  // Validasi Pengumuman (5..180 kar, jenis whitelist)
  assert.equal(validateAnnouncement("info", "hai").ok, false);
  assert.equal(validateAnnouncement("invalid_kind", "Server akan restart 10 menit lagi").ok, false);
  assert.equal(validateAnnouncement("warning", "x".repeat(181)).ok, false);
  assert.equal(validateAnnouncement("maintenance", "Perawatan server dimulai dalam 15 menit.").ok, true);

  // Validasi Teleport Koordinat
  assert.equal(validateCoordsInput("abc", "0", "10").ok, false);
  assert.equal(validateCoordsInput("9999", "0", "10").ok, false);
  assert.equal(validateCoordsInput("1481.2", "-1769.1", "18.8").ok, true);

  // Validasi Clear Area (5..100m, alasan >= 10 kar)
  assert.equal(validateClearAreaAction("2", "Alasan pembersihan kendaraan kosong").ok, false);
  assert.equal(validateClearAreaAction("150", "Alasan pembersihan kendaraan kosong").ok, false);
  assert.equal(validateClearAreaAction("50", "pendek").ok, false);
  assert.equal(validateClearAreaAction("50", "Membersihkan kendaraan terbengkalai di LSPD").ok, true);

  // HTML Tab Main: Spawn Vehicle kini aktif (Lv 2+, pure-DOM chips + input model 400..611, 0 <select>)
  const html = fs.readFileSync(path.join(UI_SRC, "pages/adminpanel/index.html"), "utf8");
  assert.ok(html.includes('id="mainVehPresetPills"'), "Chip preset kendaraan Tab Main wajib ada");
  assert.ok(html.includes('id="mainVehModelInput"'), "Input model kendaraan Tab Main wajib ada");
  assert.ok(html.includes('id="mainVehSpawnBtn"'), "Tombol Spawn Vehicle Tab Main wajib ada");
  assert.equal(/id="mainVehSpawnBtn"[^>]*disabled/.test(html), false, "Tombol Spawn Vehicle tidak boleh lagi terkunci permanen");
  assert.equal(validateSpawnVehicleModel("399").ok, false);
  assert.equal(validateSpawnVehicleModel("612").ok, false);
  assert.equal(validateSpawnVehicleModel("560").ok, true);
  assert.ok(html.includes('id="mainModeNoclipBtn"'), "Tombol NoClip wajib ada di Tab Main");
  assert.ok(html.includes('id="mainClearAreaBtn"'), "Tombol Clear Area wajib ada di Tab Main");
  assert.ok(html.includes('id="annSendBtn"'), "Tombol Kirim Pengumuman wajib ada di Tab Pengumuman");

  // Verifikasi statis modul dunia Irisan 4 & unlock Spawn Vehicle M3
  const world = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_world.inc"), "utf8");
  const core = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_core.inc"), "utf8");
  const panel = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_panel.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");
  const rpChat = fs.readFileSync(path.join(REPO_ROOT, "server/src/commands/rp_chat.inc"), "utf8");

  assert.ok(mainPwn.includes("AdminWorld_OnClickMap"), "OnPlayerClickMap wajib memanggil AdminWorld_OnClickMap");
  assert.ok(mainPwn.includes("OnPlayerTakeDamage") && mainPwn.includes("asGodMode"), "OnPlayerTakeDamage wajib menjaga HP saat asGodMode aktif");
  assert.ok(mainPwn.includes("AdminWorld_Tick"), "OnHudTick wajib memanggil AdminWorld_Tick");
  assert.ok(world.includes("ADMIN_PEND_HEAL_ALL") && core.includes("ADMIN_PEND_HEAL_ALL"), "Heal All wajib melewati re-check DB async");
  assert.ok(world.includes("IsPlayerInVehicle"), "Clear Area wajib memeriksa kendaraan berpenghuni");
  assert.equal(/\bDestroyDynamicObject\s*\(/.test(world), false, "Clear Area tidak boleh menghapus objek dunia");
  assert.ok(panel.includes("AdminWorld_VehicleSpawn(") && world.includes("AdminWorld_VehicleSpawn("), "Aksi veh_spawn wajib melalui AdminWorld_VehicleSpawn + audit");
  assert.ok(rpChat.includes("gAdminOocDisabled"), "/togooc wajib diterapkan pada CMD:o");

  const expectedWorldCmds = [
    "gotoco", "gotols", "gotosf", "sendto", "sendtoplayer",
    "afix", "dveh", "healall", "ann", "annp",
    "ntag", "settime", "setweather", "togooc", "clearallchat",
  ];
  for (const cmd of expectedWorldCmds) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(world), `Command /${cmd} wajib ada di admin_world.inc`);
  }
});

test("Irisan 5 — NoClip terisolasi, Tiket Report/Ask (0 DELETE & XSS-safe), & seluruh utilitas lanjutan", () => {
  // Validasi resolusi tiket (5..220 kar) & renderer tiket bebas innerHTML
  assert.equal(validateTicketResolution("ok").ok, false);
  assert.equal(validateTicketResolution("x".repeat(221)).ok, false);
  assert.equal(validateTicketResolution("Sudah ditangani di lokasi LSPD.").ok, true);

  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(5)">';
  const row = renderReportRowElement(fakeDoc, {
    id: 42,
    kind: "report",
    reporterName: xss,
    reporterOnlineId: 4,
    targetName: xss,
    message: xss,
    status: "open",
    handledBy: "",
    resolution: "",
    ts: "27/11 00:05",
    closedTs: "",
  });
  assert.equal(row.children[1].textContent, xss);

  // Verifikasi statis NoClip terisolasi & nol debug command
  const noclip = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_noclip.inc"), "utf8");
  const noclipCode = noclip.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.ok(noclipCode.includes("pAdminNoClip"), "NoClip wajib memakai flag terpisah pAdminNoClip");
  assert.equal(/\[pLoggedIn\]\s*=/.test(noclipCode), false, "admin_noclip tidak boleh mengubah pLoggedIn");
  assert.equal(/\[pSpawned\]\s*=/.test(noclipCode), false, "admin_noclip tidak boleh mengubah pSpawned");
  assert.equal(/\[pCharSelectOpen\]\s*=/.test(noclipCode), false, "admin_noclip tidak boleh mengubah pCharSelectOpen");
  assert.equal(/CMD:camerapos/i.test(noclip), false, "Command debug /camerapos* dilarang");
  assert.ok(/^CMD:noclip\s*\(/m.test(noclip), "Command /noclip wajib ada");

  // Verifikasi statis admin_reports.inc (8 command & 0 DELETE)
  const reports = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_reports.inc"), "utf8");
  for (const cmd of ["report", "ask", "reports", "asks", "ar", "ans", "clearreports", "clearask"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(reports), `Command /${cmd} wajib ada di admin_reports.inc`);
  }
  assert.ok(reports.includes("status = 'dismissed'"), "Soft-dismiss tiket wajib memakai UPDATE status='dismissed'");

  // Verifikasi statis admin_tools.inc (16 command, via Econ_AdminSetBank, tanpa SendRconCommand gmx)
  const tools = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_tools.inc"), "utf8");
  const core = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_core.inc"), "utf8");
  const econApi = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_api.inc"), "utf8");
  for (const cmd of [
    "id", "fixes", "near", "slap",
    "setint", "setvw", "setarmour", "setskin",
    "ahide", "stafflist", "changegender",
    "setlevel", "achangename", "schedulemt",
    "setbankmoney", "aresign",
  ]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(tools), `Command /${cmd} wajib ada di admin_tools.inc`);
  }
  const toolsCode = tools.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/\bSendRconCommand\s*\(/i.test(toolsCode), false, "/schedulemt tidak boleh memanggil SendRconCommand(gmx)");
  assert.ok(core.includes("Econ_AdminSetBank(") && econApi.includes("Econ_AdminSetBank("), "/setbankmoney wajib lewat Econ_AdminSetBank");
  for (const pend of ["ADMIN_PEND_SETBANKMONEY", "ADMIN_PEND_SETLEVEL", "ADMIN_PEND_CHANGENAME", "ADMIN_PEND_SCHEDULEMT", "ADMIN_PEND_DEMOTE_OFF"]) {
    assert.ok(tools.includes(pend) && core.includes(pend), `${pend} wajib melewati re-check DB async`);
  }
});

test("Revisi 10 Poin — Ticket Panel, 3-Zone HUD, Durasi Menit+Detik, 0 <select>, Drag/Resize, Slot 1 Karakter, Disconnect Marker, ESC", () => {
  // Poin #1: Panel Tiket khusus player (BROWSER_ID_TICKET=1009, 1 .glass-card, 0 backdrop-filter di CSS, 0 innerHTML, 0 <select>)
  const tkHtml = fs.readFileSync(path.join(UI_SRC, "pages/ticket/index.html"), "utf8");
  const tkCss = fs.readFileSync(path.join(UI_SRC, "pages/ticket/ticket.css"), "utf8");
  const tkJs = fs.readFileSync(path.join(UI_SRC, "pages/ticket/ticket.js"), "utf8");
  assert.equal(/\binnerHTML\s*=/.test(tkJs), false, "ticket.js dilarang memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(tkCss), false, "ticket.css harus memiliki 0 backdrop-filter");
  assert.equal(/<select\b/i.test(tkHtml.replace(/<!--[\s\S]*?-->/g, "")), false, "ticket/index.html tidak boleh memakai <select> native");
  assert.equal((tkHtml.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length, 1, "Tepat 1 .glass-card di Panel Tiket");
  assert.match(tkCss, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);

  assert.equal(validateTicketCreate("report", "abc", "Pelanggaran berat di kota").ok, false);
  assert.equal(validateTicketCreate("report", "12", "pendek").ok, false);
  assert.equal(validateTicketCreate("report", "12", "Pemain menabrak kendaraan saya berulang kali").ok, true);
  assert.equal(validateTicketCreate("ask", "", "Bagaimana cara kerja sistem ATM di kota ini?").ok, true);
  assert.equal(validateTicketChatMsg("   ").ok, false);
  assert.equal(validateTicketChatMsg("Halo admin, lokasi saya di LSPD").ok, true);
  assert.equal(formatCountdownMmSs(600), "10:00");
  assert.equal(formatCountdownMmSs(65), "01:05");

  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(7)">';
  const tkMsgEl = renderTicketMessageElement(fakeDoc, { sender: xss, isAdmin: true, message: xss, ts: "03:30" });
  assert.equal(tkMsgEl.children[1].textContent, xss);
  const admMsgEl = renderReportChatBubbleElement(fakeDoc, { sender: xss, isAdmin: false, message: xss, ts: "03:31" });
  assert.equal(admMsgEl.children[1].textContent, xss);

  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const reports = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_reports.inc"), "utf8");
  assert.match(cfg, /#define\s+BROWSER_ID_TICKET\s+1009/);
  assert.match(cfg, /CEF_URL_TICKET\s+"http:\/\/cef\/rp_ui\/pages\/ticket\/index\.html"/);
  assert.ok(/^CMD:tiket\s*\(/m.test(reports), "Command /tiket wajib ada");
  assert.ok(reports.includes("AdminReports_CheckTimeoutTick"), "Auto-timeout tiket 10 menit wajib ada");
  assert.ok(reports.includes("admin_report_messages"), "Chat tiket 2 arah wajib tersimpan di admin_report_messages");

  // Poin #2: 3-Zone HUD (Tengah-Kanan toast, Atas-Tengah banner +suara pengumuman / hening Admin DM)
  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudCss = fs.readFileSync(path.join(UI_SRC, "pages/hud/css/style.css"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");
  const world = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_world.inc"), "utf8");
  const cmds = fs.readFileSync(path.join(REPO_ROOT, "server/src/commands/admin_cmds.inc"), "utf8");
  const panelPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_panel.inc"), "utf8");
  assert.ok(hudHtml.includes('id="hud-banner-stack"'), "HUD wajib memiliki hud-banner-stack");
  assert.equal(/backdrop-filter\s*:/i.test(hudCss), false, "HUD CSS wajib 0 backdrop-filter");
  assert.match(hudCss, /\.hud-toast-stack\s*\{[^}]*top:\s*50%/i);
  assert.match(hudCss, /\.hud-banner-stack\s*\{[^}]*left:\s*50%/i);
  assert.ok(hudJs.includes("hud:banner") && hudJs.includes("playAnnouncementChime"), "hud.js wajib menangani hud:banner & suara pengumuman");
  assert.ok(world.includes("Hud_SendBanner(p, toastTone, titleText, cleanMsg, 8000, true)"), "Pengumuman global wajib pakai Hud_SendBanner dengan suara");
  assert.ok(cmds.includes('Hud_SendBanner(targetid, "dm", bannerTitle, cleanMsg, 7500, false)'), "CMD:dm wajib pakai Hud_SendBanner hening");
  assert.ok(panelPawn.includes('Hud_SendBanner(targetid, "dm", bannerTitle, cleanMsg, 7500, false)'), "Admin_DoPanelDm wajib pakai Hud_SendBanner hening");

  // Poin #3: Durasi kustom Menit + Detik untuk Mute & Jail (DATE_ADD INTERVAL %d SECOND)
  assert.equal(validateMuteAction({ minutes: 0, seconds: 9, reason: "Spam chat berulang di kota", maxMuteSeconds: 3600 }).ok, false);
  const muteSecOk = validateMuteAction({ minutes: 0, seconds: 45, reason: "Spam chat berulang di kota", maxMuteSeconds: 3600 });
  assert.equal(muteSecOk.ok, true);
  assert.equal(muteSecOk.totalSeconds, 45);
  const jailComboOk = validateJailAction({ minutes: 2, seconds: 30, reason: "Powergaming berat di area publik" });
  assert.equal(jailComboOk.ok, true);
  assert.equal(jailComboOk.totalSeconds, 150);
  const modPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_moderation.inc"), "utf8");
  assert.ok(modPawn.includes("DATE_ADD(NOW(), INTERVAL %d SECOND)"), "Mute/Jail wajib memakai DATE_ADD INTERVAL %d SECOND");
  assert.ok(modPawn.includes("AdminMod_ParseDurationSeconds"), "Parser durasi menit+detik wajib ada");

  // Poin #4, #6, #7: 0 <select> native di /tx + Set Level Admin lokal + Sort Players + Filter Tiket
  const txHtml = fs.readFileSync(path.join(UI_SRC, "pages/adminpanel/index.html"), "utf8");
  assert.equal(/<select\b/i.test(txHtml.replace(/<!--[\s\S]*?-->/g, "")), false, "adminpanel/index.html wajib memiliki 0 <select> native");
  for (const reqId of ["playerSortChips", "setAdminLevelPills", "setAdminReasonInput", "reportsKindPills", "reportsStatusPills", "reportChatPane", "txDragHandle", "panelResizeHandle", "resetLayoutBtn"]) {
    assert.ok(txHtml.includes(`id="${reqId}"`), `Elemen #${reqId} wajib ada di /tx`);
  }
  const setAdminLocalOk = computeActionStates({
    self: { id: 0, adminLevel: 5, spectating: false },
    target: { id: 4, adminLevel: 0 },
    capabilities: { setAdmin: true },
    reason: "",
    setAdminReason: "Promosi menjadi Helper aktif",
    dmText: "",
  });
  assert.equal(setAdminLocalOk.setAdminDisabled, false, "Set Level Admin harus bisa aktif lewat alasan lokal di blok Set Level");

  // Poin #5: Drag & Resize clampPanelBounds dengan batas aman viewport
  const tooSmall = clampPanelBounds({ x: -100, y: -50, width: 200, height: 100, viewportWidth: 1920, viewportHeight: 1080 });
  assert.deepEqual(tooSmall, { x: 8, y: 8, width: 820, height: 500 });
  const tooBig = clampPanelBounds({ x: 3000, y: 2000, width: 5000, height: 4000, viewportWidth: 1366, viewportHeight: 768 });
  assert.equal(tooBig.width, 1350);
  assert.equal(tooBig.height, 752);
  assert.equal(tooBig.x, 8);
  assert.equal(tooBig.y, 8);

  // Poin #8: Pemain biasa maks 1 karakter & /gantikarakter diblokir kecuali diizinkan (/setcharslot)
  const authPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/auth/auth_system.inc"), "utf8");
  const charPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/character/char_system.inc"), "utf8");
  const toolsPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_tools.inc"), "utf8");
  assert.match(cfg, /#define\s+DEFAULT_PLAYER_MAX_CHARS\s+1/);
  assert.ok(authPawn.includes("DEFAULT_PLAYER_MAX_CHARS"), "Registrasi akun baru wajib memakai DEFAULT_PLAYER_MAX_CHARS");
  assert.ok(charPawn.includes("pMaxChars] <= 1"), "/gantikarakter wajib memblokir pemain biasa 1 slot");
  assert.ok(/^CMD:setcharslot\s*\(/m.test(toolsPawn), "Command /setcharslot wajib ada");

  // Poin #9: Penanda 3D Text disconnect / timeout / crash di lokasi terakhir
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");
  assert.ok(world.includes("AdminWorld_SpawnDisconnectMarker") && world.includes("OnAdminDisconnectMarkerExpire"), "Modul disconnect marker wajib ada");
  assert.ok(mainPwn.includes("AdminWorld_SpawnDisconnectMarker(playerid, reason)"), "OnPlayerDisconnect wajib memanggil AdminWorld_SpawnDisconnectMarker");

  // Poin #10: ESC menutup semua modal CEF & mengembalikan CEF_ESCAPE_MENU_GTA saat semua tertutup
  const bridgePawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  assert.ok(bridgePawn.includes("CefBridge_SyncEscapeCapture") && bridgePawn.includes("CEF_ESCAPE_MENU_CUSTOM") && bridgePawn.includes("CEF_ESCAPE_MENU_GTA"), "Sync mode ESC wajib ada");
  assert.ok(bridgePawn.includes("public OnCefPressKey") && bridgePawn.includes("0x1B"), "OnCefPressKey 0x1B wajib menangani ESC");
  for (const jsRel of ["pages/adminpanel/adminpanel.js", "pages/ticket/ticket.js", "pages/bank/bank.js", "pages/inventory/inventory.js", "pages/credits/credits.js", "pages/hud/hud.js"]) {
    const src = fs.readFileSync(path.join(UI_SRC, jsRel), "utf8");
    assert.ok(src.includes("cef:escape_menu"), `${jsRel} wajib mendengarkan cef:escape_menu`);
  }
});

test("Revisi Audit Alert Menyeluruh — 0 kebocoran SendClientMessage notifikasi pada ekonomi, needs, auth, dan modul admin", () => {
  const zeroScmFiles = [
    "server/src/economy/economy_api.inc",
    "server/src/economy/economy_db.inc",
    "server/src/economy/bank_system.inc",
    "server/src/economy/payday_system.inc",
    "server/src/inventory/inv_config.inc",
    "server/src/inventory/inv_core.inc",
    "server/src/inventory/drop_system.inc",
    "server/src/inventory/inventory_system.inc",
    "server/src/inventory/shop_system.inc",
    "server/src/inventory/storage_system.inc",
    "server/src/player/needs_system.inc",
    "server/src/auth/auth_system.inc",
    "server/src/admin/admin_panel.inc",
    "server/src/admin/admin_spectate.inc",
    "server/src/admin/admin_noclip.inc",
    "server/src/world/world_doors.inc",
    "server/src/world/world_gates_buttons.inc",
    "server/src/world/world_tolls.inc",
    "server/src/world/world_props.inc",
    "server/src/world/world_dokter.inc",
    "server/src/world/world_system.inc",
    "server/src/vehicles/veh_config.inc",
    "server/src/vehicles/veh_core.inc",
    "server/src/vehicles/veh_world_points.inc",
    "server/src/vehicles/veh_cef.inc",
    "server/src/vehicles/veh_system.inc",
    "server/src/jobs/job_config.inc",
    "server/src/jobs/job_disnaker_pasar.inc",
    "server/src/jobs/job_worker.inc",
    "server/src/jobs/job_cef.inc",
    "server/src/jobs/job_system.inc",
    "server/src/factions/faction_config.inc",
    "server/src/factions/faction_core.inc",
    "server/src/factions/faction_services.inc",
    "server/src/factions/faction_crime.inc",
    "server/src/factions/faction_cef.inc",
    "server/src/factions/faction_system.inc",
  ];

  for (const rel of zeroScmFiles) {
    const src = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8")
      .replace(/\/\/.*$/gm, "")
      .replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(
      /\bSendClientMessage(?:ToAll)?\s*\(/.test(src),
      false,
      `${rel} tidak boleh memakai SendClientMessage untuk notifikasi (wajib Hud_Notify / Hud_SendToast)`
    );
  }

  // admin_core.inc hanya boleh punya tepat 1 SendClientMessage (Admin_SendStaffMessage untuk chat /a)
  const coreSrc = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_core.inc"), "utf8")
    .replace(/\/\/.*$/gm, "")
    .replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal((coreSrc.match(/\bSendClientMessage(?:ToAll)?\s*\(/g) || []).length, 1, "admin_core.inc hanya boleh punya 1 SendClientMessage (chat staff /a)");

  // admin_world.inc hanya boleh punya tepat 1 SendClientMessageToAll (baris kosong /clearallchat)
  const worldSrc = fs.readFileSync(path.join(REPO_ROOT, "server/src/admin/admin_world.inc"), "utf8")
    .replace(/\/\/.*$/gm, "")
    .replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal((worldSrc.match(/\bSendClientMessage(?:ToAll)?\s*\(/g) || []).length, 1, "admin_world.inc hanya boleh punya 1 SendClientMessageToAll (/clearallchat)");

  // economy_api.inc wajib mengirim Hud_Notify ke admin pada givemoney/setmoney/setbankmoney
  const econApiSrc = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_api.inc"), "utf8");
  assert.ok(econApiSrc.includes('Hud_Notify(adminid, "success", "Ekonomi Admin"'), "Admin givemoney/setmoney/setbankmoney wajib memakai Hud_Notify");
  assert.ok(econApiSrc.includes('Hud_SendToast(liveTarget, "info", "Penyesuaian Admin"'), "Penerima givemoney/setmoney/setbankmoney wajib memakai Hud_SendToast");
});
