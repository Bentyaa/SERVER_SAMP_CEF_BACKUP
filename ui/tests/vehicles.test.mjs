import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  RENTAL_OPTIONS,
  VEHICLE_COLOR_PRESETS,
  filterCatalog,
  formatUsd,
  renderCatalogCardElement,
  renderOwnedCardElement,
} from "../src/pages/vehicle/vehicle.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function readRel(relPath) {
  return fs.readFileSync(path.join(REPO_ROOT, relPath), "utf8");
}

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
        throw new Error("XSS VIOLATION: innerHTML dilarang pada UI Kendaraan!");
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

test("Langkah 2 — migrasi 005_vehicles.sql idempoten, InnoDB utf8mb4, exact row counts, 0 HOPE & 0 DELETE", () => {
  const sql = readRel("server/sql/005_vehicles.sql");
  assert.ok(sql.includes("CREATE TABLE IF NOT EXISTS vehicles"), "Tabel vehicles wajib ada");

  const expectedSeeds = [
    ["vehicle_catalog", 62],
    ["public_garages", 36],
    ["fuel_stations", 17],
    ["vehicle_rentals", 1],
    ["insurance_offices", 2],
  ];

  for (const [tbl, expectedRows] of expectedSeeds) {
    assert.ok(sql.includes(`CREATE TABLE IF NOT EXISTS ${tbl}`), `CREATE TABLE IF NOT EXISTS ${tbl} wajib ada`);
    const insMatch = sql.match(new RegExp(`INSERT INTO ${tbl}[\\s\\S]*?ON DUPLICATE KEY UPDATE`, "i"));
    assert.ok(insMatch, `INSERT ... ON DUPLICATE KEY UPDATE untuk ${tbl} wajib idempoten`);
    const tupleCount = (insMatch[0].match(/^\s*\(\s*\d+,/gm) || []).length;
    assert.equal(tupleCount, expectedRows, `Jumlah baris seed ${tbl} harus tepat ${expectedRows} (ditemukan ${tupleCount})`);
  }

  const engineMatches = sql.match(/ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci/g) || [];
  assert.equal(engineMatches.length, 6, "Seluruh 6 tabel di 005_vehicles.sql wajib ENGINE=InnoDB utf8mb4_unicode_ci");

  const nonCommentSql = sql.replace(/^--.*$/gm, "");
  assert.equal(/\bHOPE\b/i.test(nonCommentSql), false, "Data SQL tidak boleh mengandung brand lama HOPE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(nonCommentSql), false, "005_vehicles.sql tidak boleh mengandung DELETE");
});

test("Langkah 2 — backend server/src/vehicles/* aman: 0 %s SQL, 0 mysql_query, 0 gettime(), 0 SendClientMessage, uang via Econ_*", () => {
  const vehFiles = [
    "server/src/vehicles/veh_config.inc",
    "server/src/vehicles/veh_core.inc",
    "server/src/vehicles/veh_world_points.inc",
    "server/src/vehicles/veh_cef.inc",
    "server/src/vehicles/veh_system.inc",
  ];

  for (const rel of vehFiles) {
    const raw = readRel(rel);
    const codeOnly = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");

    const fmtCalls = codeOnly.match(/mysql_format\s*\([\s\S]*?\);/g) || [];
    for (const call of fmtCalls) {
      assert.equal(call.includes("%s"), false, `%s terlarang di mysql_format pada ${rel}`);
    }
    assert.equal(/\bmysql_query\s*\(/.test(codeOnly), false, `mysql_query sinkron dilarang di ${rel}`);
    assert.equal(/\bgettime\s*\(/.test(codeOnly), false, `gettime() dilarang di ${rel}`);
    assert.equal(/\bSendClientMessage(?:ToAll)?\s*\(/.test(codeOnly), false, `SendClientMessage dilarang di ${rel}`);
    assert.equal(/\bGivePlayerMoney\s*\(/.test(codeOnly), false, `GivePlayerMoney dilarang di ${rel}`);
    assert.equal(/\bResetPlayerMoney\s*\(/.test(codeOnly), false, `ResetPlayerMoney dilarang di ${rel}`);
    assert.equal(/\[pCash\]\s*=/.test(codeOnly), false, `Penulisan langsung pCash dilarang di ${rel}`);
    assert.equal(/\[pBank\]\s*=/.test(codeOnly), false, `Penulisan langsung pBank dilarang di ${rel}`);
  }

  const worldPts = readRel("server/src/vehicles/veh_world_points.inc");
  const core = readRel("server/src/vehicles/veh_core.inc");
  const sys = readRel("server/src/vehicles/veh_system.inc");
  const mainPwn = readRel("server/gamemodes/main.pwn");
  const hud = readRel("server/src/hud/hud_system.inc");
  const storage = readRel("server/src/inventory/storage_system.inc");
  const inv = readRel("server/src/inventory/inventory_system.inc");
  const cfg = readRel("server/src/core/config.inc");

  // Semua pembayaran showroom, SPBU, rental, & asuransi via Econ_Charge/Econ_Credit + soft-sell 0 DELETE
  assert.ok(worldPts.includes("Econ_Charge(") && worldPts.includes("Econ_Credit("), "Showroom/SPBU/Rental/Asuransi wajib via Econ_Charge & Econ_Credit");
  assert.ok(worldPts.includes("sold_at=NOW()"), "Jual kendaraan wajib soft-sell (sold_at=NOW()), 0 DELETE");
  assert.equal(/\bDELETE\s+FROM\s+vehicles\b/i.test(worldPts), false, "Dilarang DELETE FROM vehicles");

  // Integrasi HUD Speedometer live (8 arg termasuk engineOn/lightsOn/locked), Bagasi, Repair Kit, Left Ctrl, & Chunking <4KB
  assert.match(cfg, /#define\s+BROWSER_ID_VEHICLE\s+1010/);
  assert.match(cfg, /CEF_URL_VEHICLE\s+"http:\/\/cef\/rp_ui\/pages\/vehicle\/index\.html"/);
  assert.ok(
    hud.includes("Veh_GetFuelPct(vehId)") &&
      hud.includes("Veh_HasSeatbelt(playerid)") &&
      hud.includes("Veh_IsEngineOn(vehId)") &&
      hud.includes("Veh_AreLightsOn(vehId)") &&
      hud.includes("Veh_IsLocked(vehId)"),
    "HUD Speedometer wajib mengirim BBM, seatbelt, mesin, lampu, & kunci nyata"
  );
  assert.ok(storage.includes("Storage_OpenVehicleTrunk") && storage.includes("'vehicle'"), "Bagasi wajib memakai storages owner_type='vehicle'");
  assert.ok(inv.includes("Veh_CanUseRepairKit") && inv.includes("Veh_ApplyRepairKit"), "Item repair_kit wajib terintegrasi dengan perbaikan kendaraan");
  assert.ok(mainPwn.includes("ManualVehicleEngineAndLights()"), "main.pwn wajib mengaktifkan ManualVehicleEngineAndLights()");
  assert.ok(mainPwn.includes("Veh_InitAll()") && mainPwn.includes("Veh_DestroyAll()") && mainPwn.includes("public OnVehicleDeath"), "Hook siklus hidup kendaraan wajib lengkap di main.pwn");

  // Showroom catalog dikirim chunked (<= 16 item/chunk, jauh di bawah batas 4096 byte omp-cef)
  const vehCef = readRel("server/src/vehicles/veh_cef.inc");
  const bridge = readRel("server/src/cef/cef_bridge.inc");
  assert.ok(vehCef.includes("veh:catalog_chunk") && vehCef.includes("Veh_SendShowroomCatalogChunks"), "Katalog Showroom wajib di-chunk via veh:catalog_chunk (< 4096 byte)");
  assert.ok(worldPts.includes("gActiveVehCount") && worldPts.includes("gActiveVehIds"), "Tick BBM/Rental wajib iterasi O(aktif) via gActiveVehIds");
  assert.equal(sys.includes("KEY_SUBMISSION"), false, "Keybind tombol 2 (KEY_SUBMISSION) tidak boleh lagi digunakan untuk mesin");
  assert.ok(bridge.includes("0xA2") && bridge.includes("Veh_ToggleEngine(playerid)"), "Keybind mesin wajib menggunakan CTRL Kiri (VK_LCONTROL 0xA2)");

  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  for (const indId of ["veh-ind-engine", "veh-ind-lights", "veh-ind-lock", "veh-ind-seatbelt"]) {
    assert.ok(hudHtml.includes(`id="${indId}"`), `Indikator HUD kendaraan #${indId} wajib ada`);
  }

  for (const cmd of ["en", "lampu", "sl", "seatbelt", "park", "bagasi", "gpsoff"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(core), `Command /${cmd} wajib ada di veh_core.inc`);
  }
  for (const cmd of ["myv", "showroom", "garasi", "isibensin", "rental", "asuransi", "veh", "gotogarasi", "gotoshowroom", "gotospbu", "gotorental", "gotoasuransi", "vehstats"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(sys), `Command /${cmd} wajib ada di veh_system.inc`);
  }
});

test("Langkah 2 — UI Kendaraan CEF: 0 innerHTML, 0 <select>, 1 .glass-card, 0 backdrop-filter di CSS, ESC & XSS-safe", () => {
  const html = fs.readFileSync(path.join(UI_SRC, "pages/vehicle/index.html"), "utf8");
  const css = fs.readFileSync(path.join(UI_SRC, "pages/vehicle/vehicle.css"), "utf8");
  const js = fs.readFileSync(path.join(UI_SRC, "pages/vehicle/vehicle.js"), "utf8");

  assert.equal(/\binnerHTML\s*=/.test(js), false, "vehicle.js dilarang memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(css), false, "vehicle.css harus memiliki 0 backdrop-filter");
  assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, "vehicle/index.html dilarang memakai <select> native");
  assert.equal((html.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length, 1, "Tepat 1 .glass-card pada Panel Kendaraan");
  assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
  assert.ok(js.includes("cef:escape_menu"), "vehicle.js wajib menangani cef:escape_menu");

  assert.equal(VEHICLE_COLOR_PRESETS.length, 10);
  assert.equal(RENTAL_OPTIONS.length, 3);
  assert.equal(formatUsd(27500), "$27.500");

  const sampleCat = [
    { id: 4, model: 462, name: "Faggio", cat: "motor", price: 700, trunkSlots: 6, trunkKg: 10 },
    { id: 62, model: 560, name: "Sultan", cat: "luxury", price: 27500, trunkSlots: 20, trunkKg: 40 },
  ];
  assert.equal(filterCatalog(sampleCat, { category: "motor" }).length, 1);
  assert.equal(filterCatalog(sampleCat, { search: "560" })[0].name, "Sultan");

  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(1)">';
  const catCard = renderCatalogCardElement(fakeDoc, { id: 1, model: 560, name: xss, cat: "luxury", price: 27500, trunkSlots: 20, trunkKg: 40 }, true);
  assert.equal(catCard.children[0].children[0].children[0].textContent, xss);
  const ownedCard = renderOwnedCardElement(fakeDoc, { id: 9, name: xss, plate: "EVO-0009", location: xss, status: "active", fuel: 80, hpPct: 95, locked: true }, false);
  assert.equal(ownedCard.children[0].children[0].children[0].textContent, xss);
});
