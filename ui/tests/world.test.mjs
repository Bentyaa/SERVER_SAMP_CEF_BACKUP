import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");

function readRel(relPath) {
  return fs.readFileSync(path.join(REPO_ROOT, relPath), "utf8");
}

test("Langkah 1 — migrasi 004_world_access.sql idempoten, InnoDB utf8mb4, exact row counts & 0 brand HOPE", () => {
  const sql = readRel("server/sql/004_world_access.sql");

  const expectedTables = [
    ["world_doors", 21],
    ["world_gates", 5],
    ["world_buttons", 21],
    ["world_tolls", 10],
    ["world_actors", 7],
    ["world_labels", 23],
    ["world_map_icons", 15],
  ];

  for (const [tbl, expectedRows] of expectedTables) {
    assert.ok(sql.includes(`CREATE TABLE IF NOT EXISTS ${tbl}`), `CREATE TABLE IF NOT EXISTS ${tbl} wajib ada`);
    const insMatch = sql.match(new RegExp(`INSERT INTO ${tbl}[\\s\\S]*?ON DUPLICATE KEY UPDATE`, "i"));
    assert.ok(insMatch, `INSERT ... ON DUPLICATE KEY UPDATE untuk ${tbl} wajib idempoten`);
    const tupleCount = (insMatch[0].match(/^\s*\(\s*\d+,/gm) || []).length;
    assert.equal(tupleCount, expectedRows, `Jumlah baris seed ${tbl} harus tepat ${expectedRows} (ditemukan ${tupleCount})`);
  }

  // Pastikan seluruh tabel memakai InnoDB & utf8mb4_unicode_ci
  const engineMatches = sql.match(/ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci/g) || [];
  assert.equal(engineMatches.length, 7, "Semua 7 tabel world_* wajib ENGINE=InnoDB utf8mb4_unicode_ci");

  // Tidak boleh ada brand HOPE di data INSERT (komentar sumber diperbolehkan)
  const nonCommentSql = sql.replace(/^--.*$/gm, "");
  assert.equal(/\bHOPE\b/i.test(nonCommentSql), false, "Data SQL tidak boleh mengandung brand lama HOPE");
  // Tidak menyentuh 6 tabel terlindungi
  assert.equal(/\bDELETE\s+FROM\b/i.test(nonCommentSql), false, "004_world_access.sql tidak boleh mengandung DELETE");
});

test("Langkah 1 — modul server/src/world/* aman: 0 %s SQL, 0 mysql_query, 0 mutasi uang langsung, 0 SendClientMessage", () => {
  const worldFiles = [
    "server/src/world/world_doors.inc",
    "server/src/world/world_gates_buttons.inc",
    "server/src/world/world_tolls.inc",
    "server/src/world/world_props.inc",
    "server/src/world/world_dokter.inc",
    "server/src/world/world_system.inc",
  ];

  for (const rel of worldFiles) {
    const raw = readRel(rel);
    const codeOnly = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");

    const fmtCalls = codeOnly.match(/mysql_format\s*\([\s\S]*?\);/g) || [];
    for (const call of fmtCalls) {
      assert.equal(call.includes("%s"), false, `%s terlarang di mysql_format pada ${rel}`);
    }
    assert.equal(/\bmysql_query\s*\(/.test(codeOnly), false, `mysql_query sinkron dilarang di ${rel}`);
    assert.equal(/\bgettime\s*\(/.test(codeOnly), false, `gettime() dilarang di ${rel}`);
    assert.equal(/\bSendClientMessage(?:ToAll)?\s*\(/.test(codeOnly), false, `SendClientMessage dilarang di ${rel} (wajib Hud_Notify)`);
    assert.equal(/\bGivePlayerMoney\s*\(/.test(codeOnly), false, `GivePlayerMoney dilarang di ${rel}`);
    assert.equal(/\bResetPlayerMoney\s*\(/.test(codeOnly), false, `ResetPlayerMoney dilarang di ${rel}`);
    assert.equal(/\[pCash\]\s*=/.test(codeOnly), false, `Penulisan langsung pCash dilarang di ${rel}`);
    assert.equal(/\[pBank\]\s*=/.test(codeOnly), false, `Penulisan langsung pBank dilarang di ${rel}`);
  }

  // Pembayaran tol & dokter wajib lewat Econ_Charge
  const tolls = readRel("server/src/world/world_tolls.inc");
  const dokter = readRel("server/src/world/world_dokter.inc");
  const doors = readRel("server/src/world/world_doors.inc");
  const mainPwn = readRel("server/gamemodes/main.pwn");

  assert.ok(tolls.includes("Econ_Charge(") && tolls.includes("OnWorldTollFeeCharged"), "Tol wajib bayar atomik lewat Econ_Charge");
  assert.ok(dokter.includes("Econ_Charge(") && dokter.includes("OnDokterLokalFeeCharged") && dokter.includes("OnDokterDeskHealCharged"), "Dokter Lokal & RS wajib bayar atomik lewat Econ_Charge");
  assert.ok(doors.includes("Streamer_UpdateEx(") && doors.includes("OnWorldDoorStreamUnfreeze"), "Pintu interior kustom wajib memanggil Streamer_UpdateEx + unfreeze aman");

  // Integrasi di main.pwn
  assert.ok(mainPwn.includes('#include "world/world_system.inc"'), "main.pwn wajib include world_system.inc");
  assert.ok(mainPwn.includes("World_InitAll()"), "OnGameModeInit wajib memanggil World_InitAll()");
  assert.ok(mainPwn.includes("World_DestroyAll()"), "OnGameModeExit wajib memanggil World_DestroyAll()");
  assert.ok(mainPwn.includes("World_ResetPlayer(playerid)"), "Connect/Disconnect wajib memanggil World_ResetPlayer");
  assert.ok(mainPwn.includes("public OnPlayerKeyStateChange") && mainPwn.includes("World_OnPlayerKeyStateChange"), "OnPlayerKeyStateChange wajib meneruskan ke World_OnPlayerKeyStateChange");
});
