import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  FACTION_PANEL_PROFILES,
  formatShiftDuration,
  formatUsd,
  getFactionPanelProfile,
  parseFactionLogsPayload,
  parseFactionStatePayload,
  renderDutyLogRow,
  renderFactionMemberRow,
  validateDutyReport,
  validateVaultAmount,
} from "../src/pages/faction/faction.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createFakeDocRejectingInnerHtml() {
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
      append(...nodes) {
        children.push(...nodes);
      },
      appendChild(child) {
        children.push(child);
        return child;
      },
      addEventListener() {},
    };
    Object.defineProperty(node, "innerHTML", {
      get() {
        return "";
      },
      set() {
        throw new Error("XSS VIOLATION: innerHTML dilarang di pages/faction!");
      },
    });
    return node;
  }
  return { createElement: (tag) => makeNode(tag) };
}

test("M6-01 — migrasi 007_factions_crime.sql idempoten, 8 faksi, brankas terpadu storages, 11 rob, 24 ladang, 31 uranium, 22 hunt, 0 DELETE, 0 HOPE", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/007_factions_crime.sql"), "utf8");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS faction_id"), "Kolom characters.faction_id wajib idempoten");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS ic_jail_expires_at"), "Kolom characters.ic_jail_expires_at (DATETIME DB) wajib ada");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS factions"), "Tabel factions wajib ada");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS criminal_records"), "Tabel criminal_records wajib ada");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS faction_duty_logs"), "Tabel faction_duty_logs wajib ada");
  assert.ok(sql.includes("('faction', 1, 'Brankas SAPD'") && sql.includes("('faction', 8, 'Brankas Sindikat'"), "Seluruh 8 brankas faksi wajib menyatu di storages");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql), false, "Migrasi 007 dilarang memuat DELETE FROM");
  assert.equal(/\bHOPE\s+INDO\b/i.test(sql), false, "Nama server lama tidak boleh tersisa di SQL 007");
  assert.equal(/'water_bottle'|'batu_kotor'|'kayu_kemas'/.test(sql), false, "Migrasi 007 tidak boleh mengubah item 1..14");

  for (const tbl of ["robbery_points", "ladang_points", "uranium_points", "hunting_points"]) {
    assert.ok(sql.includes(`CREATE TABLE IF NOT EXISTS ${tbl}`), `Tabel ${tbl} wajib ada`);
  }
  for (const code of ["'kanabis_mentah'", "'kanabis_olah'", "'uranium_mentah'", "'uranium_olah'", "'daging_rusa'", "'kulit_rusa'", "'komponen_bengkel'"]) {
    assert.ok(sql.includes(code), `Item ${code} wajib di-seed di 007_factions_crime.sql`);
  }
});

test("M6-02 — struktur CEF UI pages/faction: transparan, 1 .glass-card, 0 backdrop-filter di CSS, 0 innerHTML, 0 <select>, ESC handler", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/faction/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/faction/faction.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/faction/faction.js"), "utf8");

  assert.equal(/\binnerHTML\s*=/.test(js), false, "faction.js dilarang memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "faction.css wajib memiliki 0 backdrop-filter");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "faction/index.html dilarang memakai <select>");
  assert.equal((html.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length, 1, "Tepat 1 .glass-card di Panel Faksi");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
  assert.ok(js.includes("cef:escape_menu"), "faction.js wajib menangani cef:escape_menu");
});

test("M6-03 — parser, validasi kas faksi, dan renderer anggota bebas XSS", () => {
  assert.equal(formatUsd(500000), "$500.000");
  assert.equal(validateVaultAmount("50", 10000).ok, false);
  assert.equal(validateVaultAmount("15000", 10000).ok, false);
  assert.deepEqual(validateVaultAmount("2500", 10000), { ok: true, amount: 2500, error: "" });

  const parsed = parseFactionStatePayload(JSON.stringify({
    factionId: 1, name: "Kepolisian Kota Impian", tag: "SAPD", vault: 500000,
    selfPid: 0, rank: 6, rankName: "Kapolres", duty: true, canManage: true,
    cash: 5000, bank: 20000, onlineTotal: 1, onlineDuty: 1,
    members: [{ pid: 0, name: "Bent Cassano", rank: 6, rankName: "Kapolres", duty: true }],
  }));
  assert.equal(parsed.factionId, 1);
  assert.equal(parsed.canManage, true);
  assert.equal(parseFactionStatePayload("invalid"), null);

  const fakeDoc = createFakeDocRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(1)">';
  const row = renderFactionMemberRow(fakeDoc, { pid: 5, name: xss, rank: 2, rankName: xss, duty: false }, {
    canManage: true, selfPid: 0, selfRank: 6, onAction: () => {},
  });
  assert.equal(row.children[0].children[0].textContent, `[ID 5] ${xss}`);
  assert.equal(row.children[0].children[1].textContent, `Rank 2 · ${xss}`);

  // Verifikasi 7 panel Goodside + 1 Sindikat memiliki profil tema, judul, tab, dan kategori laporan yang berbeda-beda
  const titles = new Set();
  const themes = new Set();
  const opsTabs = new Set();
  for (let fid = 1; fid <= 8; fid++) {
    const prof = getFactionPanelProfile(fid);
    assert.equal(prof.id, fid);
    titles.add(prof.panelTitle);
    themes.add(prof.theme);
    opsTabs.add(prof.opsTabLabel);
    assert.ok(prof.reportCategories.length >= 4, `Faksi #${fid} wajib memiliki minimal 4 kategori laporan`);
  }
  assert.equal(Object.keys(FACTION_PANEL_PROFILES).length, 8);
  assert.equal(titles.size, 8, "Setiap faksi (1..8) wajib memiliki judul panel berbeda");
  assert.equal(themes.size, 8, "Setiap faksi (1..8) wajib memiliki tema warna berbeda");
  assert.equal(opsTabs.size, 8, "Setiap faksi (1..8) wajib memiliki tab mekanik berbeda");

  assert.equal(formatShiftDuration(3665), "01:01:05");
  assert.equal(validateDutyReport("Patroli", "ok").ok, false);
  assert.equal(validateDutyReport("Patroli Kota", "Patroli pusat kota aman kondusif").ok, true);
  assert.equal(parseFactionLogsPayload(JSON.stringify({ logs: [{ name: "A", type: "report", summary: "B", ts: "27/11 21:00" }] })).length, 1);

  const logEl = renderDutyLogRow(fakeDoc, { name: xss, type: "report", summary: xss, ts: "27/11 21:00" });
  assert.equal(logEl.children[0].children[1].textContent, xss);
});

test("M6-04 — verifikasi statis Pawn modul factions: 0 %s SQL, 0 mysql_query, 0 gettime() DB, 0 pCash/pBank langsung, 0 HOPE, BROWSER_ID_FACTION=1012", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");
  const svc = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_services.inc"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_FACTION\s+1012/);
  assert.match(cfg, /CEF_URL_FACTION\s+"http:\/\/cef\/rp_ui\/pages\/faction\/index\.html"/);
  assert.ok(bridge.includes("CefBridge_OpenFaction") && bridge.includes("CefBridge_CloseFaction"), "Bridge Faksi wajib terdaftar");
  assert.ok(mainPwn.includes('#include "factions/faction_system.inc"'), "main.pwn wajib menyertakan factions/faction_system.inc");
  assert.ok(svc.includes("DATE_ADD(NOW(), INTERVAL %d MINUTE)"), "Penjara IC wajib memakai jam DB DATE_ADD(NOW(), ...)");

  const facFiles = [
    "server/src/factions/faction_config.inc",
    "server/src/factions/faction_core.inc",
    "server/src/factions/faction_services.inc",
    "server/src/factions/faction_crime.inc",
    "server/src/factions/faction_cef.inc",
    "server/src/factions/faction_system.inc",
  ];
  for (const rel of facFiles) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\bmysql_query\s*\(/.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\bgettime\s*\(/.test(code), false, `${rel} dilarang memakai gettime()`);
    assert.equal(/\[pCash\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pCash langsung`);
    assert.equal(/\[pBank\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pBank langsung`);
    assert.equal(/\bHOPE\s+INDO\b/i.test(code), false, `${rel} tidak boleh mengandung teks HOPE INDO`);
    for (const m of code.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
      assert.equal(m[1].includes("%s"), false, `${rel} tidak boleh memakai %s dalam mysql_format`);
    }
  }
});
