import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  JOB_CATALOG,
  computeSellTotal,
  formatUsd,
  parseJobStatePayload,
  renderJobCardElement,
  renderPasarBagRowElement,
  validateSellAmount,
} from "../src/pages/job/job.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createFakeDocRejectingInnerHtml() {
  function makeNode(tag) {
    const children = [];
    const node = {
      tagName: tag.toUpperCase(),
      className: "",
      textContent: "",
      type: "",
      children,
      append(...nodes) {
        children.push(...nodes);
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
        throw new Error("XSS VIOLATION: innerHTML dilarang di pages/job!");
      },
    });
    return node;
  }
  return { createElement: (tag) => makeNode(tag) };
}

test("M4-01 — struktur SQL 006_jobs_pasar.sql idempoten, 8 Pasar exact GM-HOPE, 6 item kerja (9..14), 0 DELETE, 0 HOPE", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/006_jobs_pasar.sql"), "utf8");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS job_id"), "Kolom characters.job_id wajib idempoten");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS job_exp"), "Kolom characters.job_exp wajib idempoten");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS has_ktp"), "Kolom characters.has_ktp wajib idempoten");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS pasar_points"), "Tabel pasar_points wajib ada");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS pasar_prices"), "Tabel pasar_prices wajib ada");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql), false, "Migrasi 006 tidak boleh memuat DELETE FROM");
  assert.equal(/\bHOPE\s+INDO\b/i.test(sql), false, "Nama server lama tidak boleh tersisa di SQL");

  // Verifikasi tepat 8 titik Pasar exact GM-HOPE-3.0
  for (const coord of [
    "848.2660, -1210.2900",
    "829.0550, -1211.2800",
    "830.4180, -1196.4800",
    "834.4920, -1187.6400",
    "850.7960, -1187.6400",
    "863.1860, -1209.6700",
    "1929.9400, -1776.3300",
    "850.8890, -1200.9100",
  ]) {
    assert.ok(sql.includes(coord), `Koordinat Pasar exact ${coord} wajib ada di 006_jobs_pasar.sql`);
  }

  // Verifikasi 6 item kerja (ID 9..14) dan item 1..8 tidak diubah
  for (const code of ["'batu_kotor'", "'batu_bersih'", "'bijih_besi'", "'bijih_emas'", "'kayu_log'", "'kayu_kemas'"]) {
    assert.ok(sql.includes(code), `Item kerja ${code} wajib ada di 006_jobs_pasar.sql`);
  }
  assert.equal(/'water_bottle'|'fried_rice'|'medkit'|'repair_kit'/.test(sql), false, "Migrasi 006 tidak boleh menyentuh item 1..8");
});

test("M4-02 — struktur CEF UI pages/job: transparan, 1 .glass-card, 0 backdrop-filter di CSS, 0 innerHTML, 0 <select>, ESC handler", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/job/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/job/job.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/job/job.js"), "utf8");

  assert.equal(/\binnerHTML\s*=/.test(js), false, "job.js dilarang memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "job.css wajib memiliki 0 backdrop-filter");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "job/index.html dilarang memakai <select>");
  assert.equal((html.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length, 1, "Tepat 1 .glass-card di panel Job/Pasar");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
  assert.ok(js.includes("cef:escape_menu"), "job.js wajib menangani cef:escape_menu");
});

test("M4-03 — logika parser, validasi jual Pasar, perhitungan pendapatan, dan renderer bebas XSS", () => {
  // 5 entri awal + 4 sidejob Fase 3A + 6 pekerjaan utama Fase 3B-1
  // + 5 pekerjaan DB & mini-game Fase 3C = 20 entri.
  assert.equal(JOB_CATALOG.length, 20);
  assert.equal(formatUsd(1500), "$1.500");
  assert.equal(formatUsd(0), "$0");

  assert.equal(validateSellAmount("0", 5).ok, false);
  assert.equal(validateSellAmount("-3", 5).ok, false);
  assert.equal(validateSellAmount("6", 5).ok, false);
  assert.deepEqual(validateSellAmount("4", 5), { ok: true, qty: 4, error: "" });
  assert.equal(computeSellTotal(4, 165), 660);

  const parsed = parseJobStatePayload(JSON.stringify({
    mode: "pasar",
    title: "PASAR KOTA",
    cash: 2000,
    bank: 9000,
    jobId: 1,
    jobName: "Penambang",
    jobExp: 12,
    hasKtp: true,
    ktpPrice: 1500,
    online: {
      miner: 2, lumber: 1, bus: 0, butcher: 4, sawit: 2, oilman: 3, hauling: 5, tailor: 1, milker: 2,
      delivery: 1, forklift: 3, mowing: 0, sweeper: 1, trashmaster: 2,
    },
    pasar: { id: 3, type: 2, name: "Pasar Hasil Tambang" },
    prices: [{ itemId: 11, name: "Besi Olahan", price: 140 }],
    bag: [{ slot: 2, itemId: 11, name: "Besi Olahan", qty: 5, price: 140 }],
  }));
  assert.equal(parsed.mode, "pasar");
  assert.equal(parsed.hasKtp, true);
  assert.equal(parsed.bag.length, 1);
  assert.equal(parsed.online.forklift, 3);
  assert.equal(parsed.online.butcher, 4);
  assert.equal(parsed.online.hauling, 5);
  assert.equal(parsed.online.milker, 2);
  assert.equal(parsed.online.trashmaster, 2);
  assert.equal(parsed.online.sweeper, 1);
  assert.equal(parsed.online.mowing, 0);
  assert.equal(parseJobStatePayload("{broken json"), null);

  const fakeDoc = createFakeDocRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(1)">';
  const card = renderJobCardElement(fakeDoc, { ...JOB_CATALOG[0], name: xss, summary: xss }, {
    isSelected: true,
    isCurrentJob: true,
    onlineCount: 3,
  });
  assert.equal(card.children[0].children[0].textContent, xss);
  assert.equal(card.children[1].textContent, xss);

  const bagRow = renderPasarBagRowElement(fakeDoc, { slot: 0, name: xss, qty: 3, price: 140 }, { isSelected: false });
  assert.equal(bagRow.children[0].children[0].textContent, `${xss} (x3)`);
});

test("M4-04 — verifikasi statis Pawn modul jobs: 0 %s SQL, 0 mysql_query sinkron, 0 pCash/pBank langsung, 0 HOPE, BROWSER_ID_JOB=1011", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_JOB\s+1011/);
  assert.match(cfg, /CEF_URL_JOB\s+"http:\/\/cef\/rp_ui\/pages\/job\/index\.html"/);
  assert.ok(bridge.includes("CefBridge_OpenJob") && bridge.includes("CefBridge_CloseJob"), "Bridge Job wajib terdaftar");
  assert.ok(mainPwn.includes('#include "jobs/job_system.inc"'), "main.pwn wajib menyertakan jobs/job_system.inc");
  assert.ok(mainPwn.includes("OnPlayerEnterCheckpoint") && mainPwn.includes("OnPlayerEnterRaceCheckpoint"), "Callback checkpoint wajib terpasang di main.pwn");

  const jobFiles = [
    "server/src/jobs/job_config.inc",
    "server/src/jobs/job_disnaker_pasar.inc",
    "server/src/jobs/job_worker.inc",
    "server/src/jobs/job_cef.inc",
    "server/src/jobs/job_sidejobs.inc",
    "server/src/jobs/job_main_batch1.inc",
    "server/src/jobs/job_db_minigames.inc",
    "server/src/jobs/job_system.inc",
  ];
  for (const rel of jobFiles) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\bmysql_query\s*\(/.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\[pCash\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pCash langsung`);
    assert.equal(/\[pBank\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pBank langsung`);
    assert.equal(/\bHOPE\s+INDO\b/i.test(code), false, `${rel} tidak boleh mengandung teks HOPE INDO`);
    for (const m of code.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
      assert.equal(m[1].includes("%s"), false, `${rel} tidak boleh memakai %s dalam mysql_format`);
    }
  }

  // Pastikan seluruh perintah inti dan teleport admin ada di job_system.inc
  const sys = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_system.inc"), "utf8");
  for (const cmd of [
    "disnaker", "pasar", "pekerjaan",
    "tambang", "cuci", "lebur", "tebang", "kemaskayu",
    "mulaibus", "batalbus", "mulaikurir", "batalkurir",
    "gotodisnaker", "gotopasar", "gototambang", "gotocuci", "gotolebur", "gotokayu", "gotobus", "gotokurir", "jobstats",
  ]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(sys), `Command /${cmd} wajib ada di job_system.inc`);
  }
});
