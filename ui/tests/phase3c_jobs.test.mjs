import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  FISHING_CONFIG,
  MINIGAME_MODES,
  MIXER_CONFIG,
  WIRE_COLORS,
  WIRE_CONFIG,
  createWirePuzzle,
  stepFishingState,
  stepMixerState,
} from "../src/pages/minigame/minigame.js";
import { JOB_CATALOG, parseJobStatePayload } from "../src/pages/job/job.js";
import { BLIP_TYPES, CITY_LANDMARKS } from "../src/shared/map-data.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");

function stripPawnComments(src) {
  return src.replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*$/gm, "");
}

test("P3C-01 — SQL 026_remove_jobs.sql non-destruktif & idempoten: reset hanya 10 job_id dihapus, pertahankan JOB_FARMER=10", () => {
  const sql026 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/026_remove_jobs.sql"), "utf8");
  assert.equal(/^\s*USE\s+/im.test(sql026), false, "026 dilarang memakai USE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql026), false, "026 dilarang memakai DELETE FROM");
  assert.equal(/\bDROP\s+TABLE\b/i.test(sql026), false, "026 dilarang memakai DROP TABLE");
  assert.match(sql026, /UPDATE\s+characters\s+SET\s+job_id\s*=\s*0\s+WHERE\s+job_id\s+IN\s*\(\s*4,\s*5,\s*6,\s*7,\s*8,\s*9,\s*11,\s*12,\s*13,\s*14\s*\)/i);
  assert.equal(/\b10\b/.test(sql026.match(/IN\s*\([^)]+\)/i)[0]), false, "JOB_FARMER = 10 dilarang masuk daftar reset!");
});

test("P3C-02 — Audit statis Pawn Petani (JOB_FARMER = 10) utuh & 14 job dihapus bersih", () => {
  const mainPwn = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8"));
  assert.match(mainPwn, /#pragma\s+dynamic\s+65536\b/);
  assert.equal(mainPwn.includes("SideJob_OnPlayerLeaveDynamicArea"), false);

  const cfgRaw = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
  assert.match(cfgRaw, /#define\s+JOB_FARMER\s+10\b/, "ID JOB_FARMER wajib tetap 10 (tidak bergeser)");
  assert.ok(cfgRaw.includes("Job_IsSelectable(jobId)"), "Helper Job_IsSelectable wajib ada");

  const dbJobsCode = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_db_minigames.inc"), "utf8"));
  assert.equal(/\bmysql_query\s*\(/.test(dbJobsCode), false);
  assert.equal(/\bgettime\s*\(/.test(dbJobsCode), false);
  assert.equal(/\bSendClientMessage(?:ToAll)?\s*\(/.test(dbJobsCode), false);
  assert.equal(/\bShowPlayerDialog\s*\(/.test(dbJobsCode), false);
  assert.equal(/\[pCash\]\s*[+\-]?=/.test(dbJobsCode), false);
  assert.equal(/\[pBank\]\s*[+\-]?=/.test(dbJobsCode), false);
  for (const m of dbJobsCode.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
    assert.equal(m[1].includes("%s"), false, "Dilarang memakai %s dalam mysql_format");
  }

  // Petani wajib utuh
  for (const cmd of ["tanam", "gotopetani", "gotolumbung"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(dbJobsCode), `Command Petani /${cmd} wajib tetap ada`);
  }
  // 4 job 3C dihapus tidak boleh ada lagi di job_db_minigames.inc
  for (const removedCmd of ["mancing", "listrikgrup", "listrikinvite", "listrikterima", "listrikkeluar", "gotonelayan", "gotorecycler", "gotomixer", "gotolistrik"]) {
    assert.equal(new RegExp(`^CMD:${removedCmd}\\s*\\(`, "m").test(dbJobsCode), false, `Command /${removedCmd} wajib sudah dihapus`);
  }
  assert.equal(fs.existsSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc")), false, "job_sidejobs.inc wajib dihapus");
  assert.equal(fs.existsSync(path.join(REPO_ROOT, "server/src/jobs/job_main_batch1.inc")), false, "job_main_batch1.inc wajib dihapus");
});

test("P3C-03 — Logika fondasi reusable Mini-Game CEF (1028): electric_wire, mixer_bar, & fishing_tension", () => {
  const puzzle = createWirePuzzle(() => 0.42);
  assert.equal(puzzle.left.length, WIRE_COLORS.length);
  assert.equal(puzzle.right.length, WIRE_COLORS.length);
  assert.equal(WIRE_CONFIG.maxErrors, 3);
  assert.equal(MINIGAME_MODES.ELECTRIC_WIRE, 1);

  let mx = { level: 50, holdSec: 0, inZone: true, completed: false };
  for (let i = 0; i < 40; i += 1) {
    const hold = mx.level < 55;
    mx = stepMixerState(mx.level, mx.holdSec, hold, 0.1);
  }
  assert.equal(mx.completed, true);
  assert.ok(mx.level >= MIXER_CONFIG.targetMin - 10 && mx.level <= MIXER_CONFIG.targetMax + 10);

  const snapped = stepFishingState(95, 20, true, 0, 0.15);
  assert.equal(snapped.snapped, true);
  assert.ok(FISHING_CONFIG.safeMin < FISHING_CONFIG.safeMax);

  let fish = { tension: 52, progress: 0, inZone: true, snapped: false, caught: false };
  for (let i = 0; i < 45; i += 1) {
    const reel = fish.tension < 54;
    fish = stepFishingState(fish.tension, fish.progress, reel, i * 100, 0.1);
    if (fish.caught) break;
  }
  assert.equal(fish.caught, true);
});

test("P3C-04 — Petani (ID 10) tetap aktif di Disnaker & Peta; tepat 14 job dihapus dari JOB_CATALOG, BLIP_TYPES, & CITY_LANDMARKS", () => {
  const disnakerPawn = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_disnaker_pasar.inc"), "utf8"));

  // Petani wajib tetap ada dan terhubung ke GPS & Peta
  const farmer = JOB_CATALOG.find((x) => x.id === 10);
  assert.ok(farmer, "Profesi Petani (ID 10) wajib tetap ada di JOB_CATALOG");
  assert.equal(farmer.key, "farmer");
  assert.equal(farmer.selectable, true);
  for (const g of farmer.gps) {
    assert.ok(new RegExp(`case\\s+${g.code}\\s*:`).test(disnakerPawn), `Kode GPS Petani ${g.code} wajib ada`);
  }
  assert.ok(BLIP_TYPES.farmer, "BLIP_TYPES.farmer wajib tetap terdaftar");
  assert.ok(CITY_LANDMARKS.some((l) => l.id === "job_petani_bibit"));
  assert.ok(CITY_LANDMARKS.some((l) => l.id === "job_petani_lumbung"));

  // 14 job yang dihapus wajib absen dari UI & Peta
  const removedKeys = [
    "butcher", "sawit", "oilman", "hauling", "tailor", "milker",
    "fisher", "recycler", "mixer", "electric",
    "forklift", "mowing", "sweeper", "trashmaster",
  ];
  for (const k of removedKeys) {
    assert.equal(JOB_CATALOG.some((j) => j.key === k), false, `JOB_CATALOG tidak boleh lagi memuat ${k}`);
    assert.equal(Boolean(BLIP_TYPES[k]), false, `BLIP_TYPES tidak boleh lagi memuat ${k}`);
  }
  const removedLandmarks = [
    "job_side_forklift", "job_side_mowing", "job_side_sweeper", "job_side_trashmaster",
    "job_ayam_farm", "job_ayam_pabrik", "job_sawit",
    "job_oilman_sumur", "job_oilman_suling", "job_oilman_gas",
    "job_kargo", "job_tailor", "job_susu",
    "job_nelayan", "job_recycler", "job_mixer", "job_listrik",
    "pasar_gas",
  ];
  for (const lmId of removedLandmarks) {
    assert.equal(CITY_LANDMARKS.some((l) => l.id === lmId), false, `CITY_LANDMARKS tidak boleh lagi memuat ${lmId}`);
  }

  // Verifikasi SQL 027_cleanup_removed_jobs.sql idempoten & menyimpan backup rollback
  const sql027 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/027_cleanup_removed_jobs.sql"), "utf8");
  assert.equal(/^\s*USE\s+/im.test(sql027), false, "027 dilarang memakai USE");
  assert.equal(/^\s*DROP\s+TABLE\b/im.test(sql027), false, "027 dilarang memakai DROP TABLE");
  assert.ok(sql027.includes("DELETE FROM world_labels WHERE id IN (17, 18, 19, 20);"));
  assert.ok(sql027.includes("DELETE FROM world_doors WHERE id = 6 AND name = 'Recycler';"));
  assert.ok(sql027.includes("UPDATE pasar_points SET active = 0 WHERE id IN (1, 2, 7, 8);"));
  assert.ok(sql027.includes("Pasar Pangan & Hasil Tani"));
  assert.ok(sql027.includes("INSERT IGNORE INTO world_labels"), "027 wajib menyimpan backup rollback world_labels");
  assert.ok(sql027.includes("INSERT IGNORE INTO world_doors"), "027 wajib menyimpan backup rollback world_doors");

  const parsed = parseJobStatePayload(JSON.stringify({
    mode: "disnaker",
    jobId: 10,
    jobName: "Petani",
    online: { miner: 1, lumber: 2, bus: 1, farmer: 5, delivery: 3 },
  }));
  assert.equal(parsed.jobId, 10);
  assert.equal(parsed.online.farmer, 5);
});
