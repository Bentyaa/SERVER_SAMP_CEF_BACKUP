import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import vm from "node:vm";
import { fileURLToPath } from "node:url";
import {
  FACTION_PANEL_PROFILES,
  LOUNGE_18_RECIPES,
  getAllowedTabsForState,
  parseBlacklistPayload,
  parseDlogPayload,
  parseFamilyStatePayload,
  parseMdcListPayload,
} from "../src/pages/faction/faction.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

test("P2C-01 — migrasi SQL 018_phase2c_factions_phone.sql idempoten, InnoDB/utf8mb4, lengkap kolom & tabel, 0 USE, 0 DELETE", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/018_phase2c_factions_phone.sql"), "utf8");
  const requiredCols = [
    "ADD COLUMN IF NOT EXISTS red_money",
    "ADD COLUMN IF NOT EXISTS gopay_balance",
    "ADD COLUMN IF NOT EXISTS has_skck",
    "ADD COLUMN IF NOT EXISTS skck_expires_at",
    "ADD COLUMN IF NOT EXISTS has_sks",
    "ADD COLUMN IF NOT EXISTS sks_expires_at",
    "ADD COLUMN IF NOT EXISTS has_gunlic",
    "ADD COLUMN IF NOT EXISTS gunlic_expires_at",
    "ADD COLUMN IF NOT EXISTS doc_type",
    "ADD COLUMN IF NOT EXISTS status",
    "ADD COLUMN IF NOT EXISTS expires_at",
    "ADD COLUMN IF NOT EXISTS is_blocked",
    "ADD COLUMN IF NOT EXISTS unread_count",
  ];
  for (const col of requiredCols) {
    assert.ok(sql.includes(col), `SQL 018 wajib memuat: ${col}`);
  }
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS mdc_crime_broadcasts"), "Tabel mdc_crime_broadcasts wajib ada");
  assert.match(sql, /ENGINE\s*=\s*InnoDB/i, "Tabel baru wajib ENGINE=InnoDB");
  assert.match(sql, /utf8mb4_unicode_ci/i, "Collation wajib utf8mb4_unicode_ci");
  const sqlNoComments = sql.replace(/--.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/^\s*USE\s+/im.test(sqlNoComments), false, "SQL 018 dilarang memuat statement USE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sqlNoComments), false, "SQL 018 dilarang memuat DELETE FROM");
  assert.equal(/\bHOPE\s+INDO\b/i.test(sql), false, "SQL 018 tidak boleh mengandung teks HOPE INDO");
});

test("P2C-02 — audit statis Pawn Fase 2C (Multi-Gang, 8 Faksi, MDC, Blacklist, Lounge 18 Resep, Smartphone & Ekonomi Atomik)", () => {
  const pawnFiles = [
    "server/src/factions/family_system.inc",
    "server/src/factions/faction_phase2c.inc",
    "server/src/lifestyle/lifestyle_phone.inc",
    "server/src/lifestyle/doc_system.inc",
  ];
  for (const rel of pawnFiles) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\bmysql_query\s*\(/.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\bgettime\s*\(/.test(code), false, `${rel} dilarang memakai gettime()`);
    assert.equal(/\[pCash\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pCash langsung`);
    assert.equal(/\[pBank\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pBank langsung`);
    assert.equal(/\bSendClientMessage\s*\(/.test(code), false, `${rel} dilarang memakai SendClientMessage mentah`);
    assert.equal(/\b1960[56]\b/.test(code), false, `${rel} dilarang memakai marker kerucut merah 19605/19606`);
    assert.equal(/\bHOPE\s+INDO\b/i.test(code), false, `${rel} tidak boleh mengandung HOPE INDO`);
    for (const m of code.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
      assert.equal(m[1].includes("%s"), false, `${rel} tidak boleh memakai %s dalam mysql_format`);
    }

    // Anti-overflow buffer check (rumus sama dengan adminpanel.test.mjs)
    const lines = raw.split(/\r?\n/);
    const sizes = new Map();
    for (let i = 0; i < lines.length; i++) {
      for (const dm of lines[i].matchAll(/\b([A-Za-z_]\w*)\[(\d+)\]/g)) {
        sizes.set(`${i}:${dm[1]}`, Number(dm[2]));
      }
    }
    const fmtRe = /mysql_format\s*\(\s*\w+\s*,\s*(\w+)\s*,\s*sizeof\s*\(\s*\1\s*\)\s*,([\s\S]*?)\);/g;
    let fm;
    while ((fm = fmtRe.exec(raw)) !== null) {
      const varName = fm[1];
      const lineNo = raw.slice(0, fm.index).split(/\r?\n/).length;
      let bufSize = -1;
      for (let ln = lineNo - 1; ln >= Math.max(0, lineNo - 120); ln--) {
        if (sizes.has(`${ln}:${varName}`)) {
          bufSize = sizes.get(`${ln}:${varName}`);
          break;
        }
      }
      const body = fm[2];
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

  const famSrc = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/family_system.inc"), "utf8");
  assert.match(famSrc, /#define\s+FAMILY_VW_OFFSET\s+4000/);
  assert.ok(
    famSrc.includes("REDMONEY_WASH_X") &&
      famSrc.includes("INV_ITEM_RED_MONEY") &&
      famSrc.includes("Inv_JobConsumeItem") &&
      famSrc.includes("OnFamilyRedWashItemConsumed") &&
      famSrc.includes("Econ_Credit"),
    "Cuci uang RedMoney wajib konsumsi item fisik #110 (INV_ITEM_RED_MONEY) secara atomik lalu kredit 85% via Econ_Credit"
  );
  assert.ok(famSrc.includes("Family_MatchSurfaceHit"), "Pintu/Brankas/Garasi Gang wajib memakai direct 3D surface raycast");

  const fac2c = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_phase2c.inc"), "utf8");
  assert.match(fac2c, /#define\s+FAC2C_LOUNGE_RECIPE_COUNT\s+18/);
  assert.ok(fac2c.includes("FacP2C_TryInviteWithBlacklistCheck"), "Auto-block blacklist saat /invite wajib ada");
  assert.ok(fac2c.includes("CMD:taser") && fac2c.includes("CMD:togsiren") && fac2c.includes("CMD:melt"), "Perintah SAPD Fase 2C wajib ada");
  assert.ok(fac2c.includes("CMD:tandu") && fac2c.includes("CMD:dlog") && fac2c.includes("CMD:makesks"), "Perintah EMS Fase 2C wajib ada");
  assert.ok(fac2c.includes("CMD:ubahnamaktp") && fac2c.includes("CMD:makekta") && fac2c.includes("CMD:takektp"), "Perintah Pemerintah Fase 2C wajib ada");
  assert.ok(fac2c.includes("CMD:blacklist") && fac2c.includes("CMD:unblacklist"), "Perintah Blacklist Faksi wajib ada");

  const econApi = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/economy_api.inc"), "utf8");
  for (const fn of ["Econ_TransferBank", "Econ_GopayTopUp", "Econ_GopayPay", "Econ_RedMoneyWash", "Econ_AdjustRedMoney"]) {
    assert.ok(econApi.includes(fn), `API ekonomi atomik ${fn} wajib tersedia di economy_api.inc`);
  }

  const vehCfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/vehicles/veh_config.inc"), "utf8");
  assert.match(vehCfg, /#define\s+VEH_FAMILY_GARAGE_ID_OFFSET\s+20000/);

  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const phoneEvents = [
    "phone:bank_req_history",
    "phone:bank_transfer",
    "phone:garage_req",
    "phone:veh_gps",
    "phone:gopay_topup",
    "phone:ride_req",
    "phone:ride_order",
    "phone:ride_driver_act",
    "phone:contact_block",
    "phone:airdrop_toggle",
    "phone:airdrop_send",
    "phone:airdrop_resp",
  ];
  for (const ev of phoneEvents) {
    assert.ok(bridge.includes(`"${ev}"`), `Event CEF ${ev} wajib terdaftar di cef_bridge.inc`);
  }
});

test("P2C-03 — UI CEF faction (1012) & documents (1018): 18 resep Lounge, parser MDC/Dlog/Blacklist/Family, anti-regresi CSS/DOM", () => {
  assert.equal(Array.isArray(LOUNGE_18_RECIPES), true);
  assert.equal(LOUNGE_18_RECIPES.length, 18, "Pedagang Lounge wajib memiliki tepat 18 resep");

  const famParsed = parseFamilyStatePayload(JSON.stringify({
    inFamily: true,
    myRedMoney: 12500,
    myCash: 4200,
    myFamily: { id: 3, name: "Geng Barat", tag: "GBR", rank: 6, vault: 50000 },
    members: [{ name: "Budi", rank: 6, online: true }],
    directory: [{ id: 3, name: "Geng Barat", tag: "GBR", online: 1 }],
  }));
  assert.equal(famParsed.inFamily, true);
  assert.equal(famParsed.myRedMoney, 12500);
  assert.equal(famParsed.myFamily.tag, "GBR");
  assert.equal(parseFamilyStatePayload("bad-json"), null);

  const mdcParsed = parseMdcListPayload(JSON.stringify({
    items: [
      { id: 1, target: "Alex", reason: "Perampokan" },
      { id: 2, target: "Rudi", reason: "Kabur Razia" },
    ],
  }));
  assert.equal(mdcParsed.length, 2);
  assert.equal(mdcParsed[0].target, "Alex");

  const dlogParsed = parseDlogPayload(JSON.stringify({
    targetName: "Budi",
    logs: [{ weapon: 24, bodypart: 3, amount: 45, ts: "12:00" }],
  }));
  assert.equal(dlogParsed.targetName, "Budi");
  assert.equal(dlogParsed.logs.length, 1);

  const blkParsed = parseBlacklistPayload(JSON.stringify({
    items: [{ id: 1, charName: "Rudi", reason: "Pelanggaran berat" }],
  }));
  assert.equal(blkParsed.length, 1);

  const facCss = fs.readFileSync(path.join(UI_SRC, "pages/faction/faction.css"), "utf8");
  const facJs = fs.readFileSync(path.join(UI_SRC, "pages/faction/faction.js"), "utf8");
  assert.match(facCss, /transform:\s*none/i, "faction.css wajib memiliki transform: none pada panel/scroll");
  assert.match(facCss, /scale\(0\.985\)/, "faction.css wajib memakai scale(0.985) pada :active");
  assert.equal(/\bwindow\.confirm\s*\(/.test(facJs), false, "faction.js dilarang memakai window.confirm");

  const docCss = fs.readFileSync(path.join(UI_SRC, "pages/documents/documents.css"), "utf8");
  const docJs = fs.readFileSync(path.join(UI_SRC, "pages/documents/documents.js"), "utf8");
  assert.equal(/backdrop-filter\s*:/i.test(docCss), false, "documents.css wajib memiliki 0 backdrop-filter");
  assert.equal(/\binnerHTML\s*=/.test(docJs), false, "documents.js dilarang memakai innerHTML");
  assert.equal(/\bwindow\.confirm\s*\(/.test(docJs), false, "documents.js dilarang memakai window.confirm");
  for (const label of ["SKCK", "SKS", "LISENSI SENJATA", "KTA"]) {
    assert.ok(docJs.includes(label), `documents.js wajib mendukung badge resmi ${label}`);
  }
});

test("P2C-04 — Full parity 3 tema Smartphone native (phone_default, phone_sky, phone_y) & shared phone-p2c.{css,js}", () => {
  const p2cCss = fs.readFileSync(path.join(UI_SRC, "shared/phone-p2c.css"), "utf8");
  const p2cJs = fs.readFileSync(path.join(UI_SRC, "shared/phone-p2c.js"), "utf8");

  const p2cCssClean = p2cCss.replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/backdrop-filter\s*:/i.test(p2cCssClean), false, "phone-p2c.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(p2cCssClean), false, "phone-p2c.css wajib 0 animasi infinite");
  assert.match(p2cCss, /transform:\s*none/i, "phone-p2c.css wajib transform: none pada app/scroll");
  assert.match(p2cCss, /scale\(0\.985\)/, "phone-p2c.css wajib scale(0.985) pada :active");
  assert.equal(/\.p2c-dock\b/.test(p2cCssClean), false, "Bar melayang generik .p2c-dock wajib dihapus dari phone-p2c.css");
  assert.equal(/\.p2c-drawer\b/.test(p2cCssClean), false, "Drawer generik .p2c-drawer wajib dihapus dari phone-p2c.css");
  assert.equal(/\bp2c-dock\b|\bp2c-drawer\b/.test(p2cJs), false, "Bar melayang/drawer generik wajib dihapus dari phone-p2c.js");
  for (const themeAttr of ['data-p2c-theme="ios"', 'data-p2c-theme="sky"', 'data-p2c-theme="y"']) {
    assert.ok(p2cCss.includes(themeAttr), `phone-p2c.css wajib mendefinisikan skin native ${themeAttr}`);
  }

  assert.equal(/\binnerHTML\b/.test(p2cJs), false, "phone-p2c.js dilarang memakai innerHTML");
  assert.equal(/<select\b/i.test(p2cJs), false, "phone-p2c.js dilarang memakai <select>");
  assert.equal(/\bwindow\.(?:confirm|alert|prompt)\s*\(/.test(p2cJs), false, "phone-p2c.js dilarang memakai dialog browser native");
  assert.equal(/\.on\s*\(\s*['"]phone:state['"]/.test(p2cJs), false, "phone-p2c.js dilarang menimpa listener phone:state adapter utama");

  const themeFiles = [
    {
      theme: "ios",
      html: "pages/phone_default/index.html",
      adapter: "pages/phone_default/js/adapters/sampCefAdapter.js",
      catalog: "pages/phone_default/js/applications/homescreen.js",
      banking: "pages/phone_default/js/applications/banking.js",
    },
    {
      theme: "sky",
      html: "pages/phone_sky/index.html",
      adapter: "pages/phone_sky/js/adapters/sampCefAdapter.js",
      catalog: "pages/phone_sky/js/state.js",
      banking: "pages/phone_sky/js/applications/banking.js",
    },
    {
      theme: "y",
      html: "pages/phone_y/index.html",
      adapter: "pages/phone_y/js/adapters/cef-adapter.js",
      catalog: "pages/phone_y/js/services/icons.js",
      banking: "pages/phone_y/js/applications/banking.js",
    },
  ];
  for (const tf of themeFiles) {
    const html = fs.readFileSync(path.join(UI_SRC, tf.html), "utf8");
    const adapter = fs.readFileSync(path.join(UI_SRC, tf.adapter), "utf8");
    const catalog = fs.readFileSync(path.join(UI_SRC, tf.catalog), "utf8");
    const banking = fs.readFileSync(path.join(UI_SRC, tf.banking), "utf8");
    assert.ok(html.includes("../../shared/phone-p2c.css"), `${tf.html} wajib memuat shared/phone-p2c.css`);
    assert.ok(html.includes("../../shared/phone-p2c.js"), `${tf.html} wajib memuat shared/phone-p2c.js`);
    assert.ok(
      html.indexOf("../../shared/phone-p2c.js") < html.indexOf("applications/banking.js"),
      `${tf.html} wajib memuat shared/phone-p2c.js sebelum applications/banking.js`
    );
    assert.ok(adapter.includes("KotaPhoneP2C") && adapter.includes("onServerState"), `${tf.adapter} wajib meneruskan phone:state ke KotaPhoneP2C`);
    assert.ok(adapter.includes("onFeedback"), `${tf.adapter} wajib meneruskan phone:feedback ke KotaPhoneP2C`);
    for (const appLabel of ["Garasi", "Ojek & GoPay", "Airdrop", "Kontak+"]) {
      assert.ok(catalog.includes(appLabel), `${tf.catalog} wajib memuat ikon Home Screen native '${appLabel}'`);
    }
    assert.ok(banking.includes("renderNativeApp"), `${tf.banking} wajib merender app lewat KotaPhoneP2C.renderNativeApp`);
    assert.ok(banking.includes(`'${tf.theme}'`), `${tf.banking} wajib memakai skin native '${tf.theme}'`);
    assert.ok(banking.includes("mountAirdropHost"), `${tf.banking} wajib mendaftarkan host banner Airdrop native`);
  }

  // Evaluasi logic murni phone-p2c.js dalam vm sandbox terisolasi
  const sandbox = { window: {}, console };
  sandbox.window = sandbox;
  sandbox.globalThis = sandbox;
  vm.runInNewContext(p2cJs, sandbox);
  const api = sandbox.KotaPhoneP2C;
  assert.ok(api, "window.KotaPhoneP2C wajib terpasang");
  assert.equal(typeof api.renderNativeApp, "function");
  assert.equal(typeof api.unmountNativeApp, "function");
  assert.equal(typeof api.mountAirdropHost, "function");
  assert.equal(typeof api.onStateChange, "function");

  assert.equal(api.formatMoney(1500000), "$1.500.000");
  assert.equal(api.formatMoney(-2500), "-$2.500");
  assert.equal(api.formatTxLabel("gopay_topup"), "Top-Up GoPay");
  assert.equal(api.formatVehicleStatus("impound").text, "Impound");

  assert.equal(api.validateTransferForm("", "500").ok, false);
  assert.equal(api.validateTransferForm("10002345", "5").ok, false);
  assert.deepEqual({ ...api.validateTransferForm("10002345", "2500") }, { ok: true, target: "10002345", amount: 2500 });
  assert.equal(api.validateGopayAmount("50").ok, false);
  assert.deepEqual({ ...api.validateGopayAmount("500") }, { ok: true, amount: 500 });

  const rideVal = { ...api.validateRideOrder("taksi", "gopay", "300", "Jemput depan RS") };
  assert.deepEqual(rideVal, { ok: true, svcType: "taksi", payMethod: "gopay", fareEst: 300, note: "Jemput depan RS" });

  api.onServerState({
    name: "Nadia Putri",
    phone: "555-7788",
    bank: 45000,
    gopay: 1200,
    cash: 800,
    bankAcc: "10008899",
    airdrop: true,
    totalUnread: 3,
    contacts: [{ name: "Budi", number: "555-1111", online: true, blocked: false, unread: 3 }],
  });
  assert.equal(api.computeUnreadTotal(api.getState().server), 3);
  assert.equal(api.getState().server.airdrop, true);

  api.handleBankHistory(JSON.stringify({ bank: 44000, gopay: 2200, acc: "10008899", items: [{ type: "gopay_topup", amount: -1000, bal: 44000 }] }));
  assert.equal(api.getState().bankHistory.length, 1);

  api.handleGarageList(JSON.stringify({ vehicles: [{ id: 12, name: "Sultan", plate: "EVO-7788", fuel: 88, status: "garage", loc: "Garasi Kota", ins: 2 }] }));
  assert.equal(api.getState().vehicles.length, 1);

  api.handleRideState(JSON.stringify({ gopay: 2200, cash: 800, isDriver: true, driverRole: "gojek", gojekOnline: 2, transOnline: 1, orders: [{ id: 5, caller: "Rina", note: "Ke Bandara", dist: 120, pay: "gopay", fare: 250, claimed: false, mine: false }] }));
  assert.equal(api.getState().ride.isDriver, true);
  assert.equal(api.getState().ride.orders.length, 1);

  api.handleAirdropIncoming(JSON.stringify({ sender: "Rina", phone: "555-3322", kind: "gps" }));
  assert.equal(api.getState().airdropIncoming.kind, "gps");
});

test("P2C-05 — Pemisahan ketat Boss Panel Faksi (/faksi) vs Panel Gang (/myfam) + filter tab per factionId & anti-bypass server", () => {
  // Mode family murni: HANYA tab family, meskipun pemain anggota Bengkel + Admin
  assert.deepEqual(
    getAllowedTabsForState({ panelMode: "family", factionId: 4, isAdmin: true }),
    ["family"]
  );
  // Mode dlog admin: HANYA tab dlog
  assert.deepEqual(
    getAllowedTabsForState({ panelMode: "dlog", factionId: 4, isAdmin: true }),
    ["dlog"]
  );
  // Bengkel (ID 4) + Admin di /faksi: TIDAK boleh bocor tab mdc, dlog, atau family
  assert.deepEqual(
    getAllowedTabsForState({ panelMode: "faction", factionId: 4, isAdmin: true }),
    ["ops", "duty", "roster", "blacklist"]
  );
  // SAPD (ID 1): dapat mdc, TIDAK dapat dlog/family
  assert.deepEqual(
    getAllowedTabsForState({ panelMode: "faction", factionId: 1, isAdmin: false }),
    ["ops", "mdc", "duty", "roster", "blacklist"]
  );
  // EMS (ID 2): dapat dlog, TIDAK dapat mdc/family
  assert.deepEqual(
    getAllowedTabsForState({ panelMode: "faction", factionId: 2, isAdmin: false }),
    ["ops", "dlog", "duty", "roster", "blacklist"]
  );
  // Pemerintah (3), Pedagang (5), Gojek (6), Trans (7), Sindikat (8): 0 bocor tab faksi lain / family
  for (const fid of [3, 5, 6, 7, 8]) {
    assert.deepEqual(
      getAllowedTabsForState({ panelMode: "faction", factionId: fid, isAdmin: true }),
      ["ops", "duty", "roster", "blacklist"],
      `Faksi ID ${fid} dilarang menampilkan tab mdc/dlog/family`
    );
  }
  // Tidak ada duplikasi label tab pada Bengkel
  assert.notEqual(FACTION_PANEL_PROFILES[4].opsTabLabel, FACTION_PANEL_PROFILES[4].rosterTabLabel);
  assert.equal(FACTION_PANEL_PROFILES[4].opsTabLabel, "Workshop & Servis");
  assert.equal(FACTION_PANEL_PROFILES[4].rosterTabLabel, "Personel & Kas");

  const facCss = fs.readFileSync(path.join(UI_SRC, "pages/faction/faction.css"), "utf8");
  assert.match(facCss, /\.fac-tab\.hidden[\s\S]*display:\s*none\s*!important/i, "faction.css wajib menyembunyikan .fac-tab.hidden dengan display: none !important");

  const facCef = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_cef.inc"), "utf8");
  assert.ok(facCef.includes("gFactionUiMode") && facCef.includes("panelMode"), "faction_cef.inc wajib melacak gFactionUiMode & mengirim panelMode");
  assert.ok(facCef.includes("FacP2C_HandleCefAction(playerid, gFactionUiMode[playerid]"), "faction_cef.inc wajib meneruskan gFactionUiMode ke FacP2C_HandleCefAction");

  const fac2c = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_phase2c.inc"), "utf8");
  for (const act of ["doc_skck_issue", "doc_gunlic_issue", "doc_sks_issue", "doc_kta_issue", "doc_ktp_rename"]) {
    assert.ok(fac2c.includes(`"${act}"`), `faction_phase2c.inc wajib mendukung handler surat resmi ${act}`);
  }
});

test("P2C-06 — Migrasi RedMoney ke item fisik #110 (019_redmoney_item.sql, black_money.png, stack 10.000.000, /geledah & /melt)", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/019_redmoney_item.sql"), "utf8");
  assert.ok(sql.includes("MODIFY COLUMN max_stack INT UNSIGNED"), "SQL 019 wajib melebarkan items.max_stack ke INT UNSIGNED");
  assert.ok(sql.includes("MODIFY COLUMN quantity INT UNSIGNED"), "SQL 019 wajib melebarkan quantity inventory/storage/drop ke INT UNSIGNED");
  assert.ok(sql.includes("'red_money'") && sql.includes("'Uang Kotor (RedMoney)'") && sql.includes("10000000") && sql.includes("'black_money.png'"), "SQL 019 wajib mendaftarkan item fisik #110 red_money dengan ikon black_money.png");
  const sqlNoComments = sql.replace(/--.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
  assert.equal(/^\s*USE\s+/im.test(sqlNoComments), false, "SQL 019 dilarang memuat USE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sqlNoComments), false, "SQL 019 dilarang memuat DELETE FROM");

  const iconPath = path.join(UI_SRC, "pages/inventory/images/black_money.png");
  assert.equal(fs.existsSync(iconPath), true, "Ikon pages/inventory/images/black_money.png wajib tersedia di disk");
  const keepJson = fs.readFileSync(path.join(REPO_ROOT, "ui/assets-keep.json"), "utf8");
  assert.ok(keepJson.includes("pages/inventory/images/black_money.png"), "assets-keep.json wajib menjaga black_money.png ikut ter-bundle");

  const invCfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/inv_config.inc"), "utf8");
  assert.match(invCfg, /#define\s+INV_MAX_SLOT_QTY\s+1000000000\b/);
  assert.match(invCfg, /#define\s+INV_ITEM_RED_MONEY\s+110/);

  const invHtml = fs.readFileSync(path.join(UI_SRC, "pages/inventory/index.html"), "utf8");
  assert.ok(invHtml.includes('max="1000000000"'), "Inventory HTML wajib mengizinkan input qty hingga 1000000000");

  const facSvc = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_services.inc"), "utf8");
  assert.ok(facSvc.includes("INV_ITEM_RED_MONEY"), "/geledah SAPD wajib mendeteksi item fisik INV_ITEM_RED_MONEY");

  const fac2c = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_phase2c.inc"), "utf8");
  assert.ok(fac2c.includes("INV_ITEM_RED_MONEY") && fac2c.includes(",110)"), "/melt SAPD wajib menyertakan item fisik #110");
});
