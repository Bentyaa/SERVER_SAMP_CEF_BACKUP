import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const SERVER_SRC = path.join(REPO_ROOT, "server", "src");

function readRel(relPath) {
  return fs.readFileSync(path.join(REPO_ROOT, relPath), "utf8");
}

function listIncFiles(dir) {
  const out = [];
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      out.push(...listIncFiles(full));
    } else if (entry.name.endsWith(".inc") || entry.name.endsWith(".pwn")) {
      out.push(full);
    }
  }
  return out;
}

test("Irisan 1 — nol %s di mysql_format pada modul admin, admin_cmds, dan database.inc", () => {
  const targets = [
    "server/src/admin/admin_config.inc",
    "server/src/admin/admin_core.inc",
    "server/src/admin/admin_spectate.inc",
    "server/src/admin/admin_moderation.inc",
    "server/src/admin/admin_world.inc",
    "server/src/admin/admin_noclip.inc",
    "server/src/admin/admin_reports.inc",
    "server/src/admin/admin_tools.inc",
    "server/src/admin/admin_panel.inc",
    "server/src/commands/admin_cmds.inc",
    "server/src/core/database.inc",
    "server/src/auth/auth_system.inc",
    "server/src/character/char_system.inc",
  ];
  for (const rel of targets) {
    const content = readRel(rel);
    const fmtCalls = content.match(/mysql_format\s*\([\s\S]*?\);/g) || [];
    for (const call of fmtCalls) {
      assert.equal(
        call.includes("%s"),
        false,
        `Ditemukan %s terlarang pada mysql_format di ${rel}: ${call}`
      );
    }
  }
});

test("Irisan 1 — nol mysql_query sinkron dan nol gettime() pada modul admin", () => {
  const targets = [
    "server/src/admin/admin_config.inc",
    "server/src/admin/admin_core.inc",
    "server/src/admin/admin_spectate.inc",
    "server/src/admin/admin_moderation.inc",
    "server/src/admin/admin_world.inc",
    "server/src/admin/admin_noclip.inc",
    "server/src/admin/admin_reports.inc",
    "server/src/admin/admin_tools.inc",
    "server/src/admin/admin_panel.inc",
    "server/src/commands/admin_cmds.inc",
  ];
  for (const rel of targets) {
    const codeOnly = readRel(rel).replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\bmysql_query\s*\(/.test(codeOnly), false, `mysql_query sinkron dilarang di ${rel}`);
    assert.equal(/\bgettime\s*\(/.test(codeOnly), false, `gettime() Pawn dilarang di ${rel} (pakai jam DB)`);
  }
});

test("Irisan 1 (A-23) — nol DELETE pada 6 tabel terlindungi dan nol UPDATE audit_logs di seluruh server/src/", () => {
  const files = listIncFiles(SERVER_SRC);
  const forbiddenDelete = /\bDELETE\s+FROM\s+`?(bans|player_warns|player_notes|admin_reports|admin_report_messages|audit_logs)`?\b/i;
  const forbiddenAuditUpdate = /\bUPDATE\s+`?audit_logs`?\b/i;

  for (const fullPath of files) {
    const rel = path.relative(REPO_ROOT, fullPath);
    const content = fs.readFileSync(fullPath, "utf8");
    assert.equal(forbiddenDelete.test(content), false, `DELETE terlarang ditemukan di ${rel}`);
    assert.equal(forbiddenAuditUpdate.test(content), false, `UPDATE audit_logs terlarang ditemukan di ${rel}`);
  }
});

test("Irisan 1 — modul admin tidak menulis cash/bank langsung (wajib lewat Econ_* API)", () => {
  const targets = [
    "server/src/admin/admin_config.inc",
    "server/src/admin/admin_core.inc",
    "server/src/admin/admin_spectate.inc",
    "server/src/admin/admin_moderation.inc",
    "server/src/admin/admin_world.inc",
    "server/src/admin/admin_noclip.inc",
    "server/src/admin/admin_reports.inc",
    "server/src/admin/admin_tools.inc",
    "server/src/admin/admin_panel.inc",
    "server/src/commands/admin_cmds.inc",
  ];
  for (const rel of targets) {
    const content = readRel(rel);
    assert.equal(/\bGivePlayerMoney\s*\(/.test(content), false, `GivePlayerMoney dilarang di ${rel}`);
    assert.equal(/\bResetPlayerMoney\s*\(/.test(content), false, `ResetPlayerMoney dilarang di ${rel}`);
    assert.equal(/\[pCash\]\s*=/.test(content), false, `Penulisan langsung pCash dilarang di ${rel}`);
    assert.equal(/\[pBank\]\s*=/.test(content), false, `Penulisan langsung pBank dilarang di ${rel}`);
  }
  const core = readRel("server/src/admin/admin_core.inc");
  assert.ok(core.includes("Econ_AdminSetCash("), "Harus memanggil Econ_AdminSetCash");
  assert.ok(core.includes("Econ_AdminGiveCash("), "Harus memanggil Econ_AdminGiveCash");
});

test("Irisan 1 — matriks hak aksi terpusat dan 15 command inti + 5 command transisi lengkap", () => {
  const cfg = readRel("server/src/admin/admin_config.inc");
  assert.match(cfg, /#define\s+ADMIN_REASON_MIN_LEN\s+10/);
  assert.match(cfg, /#define\s+ADMIN_BAN_MAX_MIN_LV2\s+1440/);
  assert.match(cfg, /#define\s+ADMIN_BAN_MAX_MIN_LV3\s+20160/);
  assert.match(cfg, /#define\s+ADMIN_MAX_SETMONEY_CAP\s+50000000/);
  assert.match(cfg, /#define\s+ADMIN_MAX_GIVEMONEY_DELTA\s+10000000/);
  assert.match(cfg, /1,\s*\/\/\s*ACT_DM_PLAYER/);
  assert.match(cfg, /5,\s*\/\/\s*ACT_MONEY_ADJUST/);
  assert.match(cfg, /5,\s*\/\/\s*ACT_SET_ADMIN/);
  assert.match(cfg, /2,\s*\/\/\s*ACT_ITEM_PANEL/);
  assert.match(cfg, /3,?\s*\/\/\s*ACT_CLEAR_INV/);
  assert.match(cfg, /3\s*\/\/\s*ACT_SET_FACTION/);

  const cmds = readRel("server/src/commands/admin_cmds.inc");
  const expected15 = [
    "ahelp", "aduty", "a", "admins", "dm",
    "kick", "goto", "gethere", "revive",
    "sethp", "setneeds", "ban",
    "setmoney", "givemoney", "makeadmin",
  ];
  for (const name of expected15) {
    assert.ok(
      new RegExp(`^CMD:${name}\\s*\\(`, "m").test(cmds),
      `Command inti /${name} wajib ada di admin_cmds.inc`
    );
  }
  assert.ok(/alias:dm\("apm"\)/.test(cmds), "Alias /apm untuk /dm wajib ada");

  // Pastikan 5 command transisi M1/ekonomi masih utuh
  const atm = readRel("server/src/economy/atm_system.inc");
  const pd = readRel("server/src/economy/payday_system.inc");
  const inv = readRel("server/src/inventory/inventory_system.inc");
  for (const [src, cmd] of [[atm, "addatm"], [atm, "delatm"], [atm, "gotoatm"], [pd, "paydaynow"], [inv, "beriitem"]]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(src), `Command transisi /${cmd} harus tetap ada`);
  }
});
