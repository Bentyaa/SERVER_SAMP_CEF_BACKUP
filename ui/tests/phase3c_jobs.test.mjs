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

test("P3C-01 — SQL 021_phase3c_db_jobs.sql idempoten, InnoDB/utf8mb4, 0 USE/DELETE, 79 trash, 15 socket, pasar_prices id=28..40", () => {
  const sql021 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/021_phase3c_db_jobs.sql"), "utf8");

  assert.equal(/^\s*USE\s+/im.test(sql021), false, "021 dilarang memakai USE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql021), false, "021 dilarang memakai DELETE FROM");
  assert.equal(/\bDROP\s+TABLE\b/i.test(sql021), false, "021 dilarang memakai DROP TABLE");

  for (const tbl of ["weeds", "lumbung", "trash", "socket"]) {
    assert.ok(new RegExp(`CREATE TABLE IF NOT EXISTS\\s+${tbl}\\b`, "i").test(sql021), `Tabel ${tbl} wajib CREATE TABLE IF NOT EXISTS`);
  }

  // Hitung tepat 79 baris seed trash & 15 baris seed socket
  const trashBlock = sql021.match(/INSERT INTO trash[\s\S]*?ON DUPLICATE KEY UPDATE/i);
  assert.ok(trashBlock, "Seed INSERT INTO trash wajib ada");
  const trashTuples = trashBlock[0].match(/\(\s*\d+\s*,\s*\d+\s*,[^)]+\)/g) || [];
  assert.equal(trashTuples.length, 79, `Tabel trash wajib memuat tepat 79 titik (terbaca ${trashTuples.length})`);

  const socketBlock = sql021.match(/INSERT INTO socket[\s\S]*?ON DUPLICATE KEY UPDATE/i);
  assert.ok(socketBlock, "Seed INSERT INTO socket wajib ada");
  const socketTuples = socketBlock[0].match(/\(\s*\d+\s*,\s*-?\d+\.\d+[^)]+\)/g) || [];
  assert.equal(socketTuples.length, 15, `Tabel socket wajib memuat tepat 15 titik (terbaca ${socketTuples.length})`);

  // Pastikan pasar_prices mulai id=28 dan tidak menimpa id=1..27
  const pasarBlock = sql021.match(/INSERT INTO pasar_prices[\s\S]*?ON DUPLICATE KEY UPDATE/i);
  assert.ok(pasarBlock, "Seed INSERT INTO pasar_prices wajib ada");
  const pasarIds = [...pasarBlock[0].matchAll(/\(\s*(\d+)\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*1\s*\)/g)].map((m) => Number(m[1]));
  assert.ok(pasarIds.length >= 13, "Minimal 13 baris harga pasar baru di 021");
  for (const pid of pasarIds) {
    assert.ok(pid >= 28, `pasar_prices id=${pid} dilarang menimpa id=1..27`);
  }
  assert.ok(sql021.includes("'beton_campuran'"), "Item #111 beton_campuran wajib ada");
});

test("P3C-02 — Audit statis Pawn Fase 3C: #pragma dynamic 65536, 0 anti-pattern, Ekonomi Atomik, Grup Listrik & Minigame Bridge", () => {
  const mainPwn = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8"));
  assert.match(mainPwn, /#pragma\s+dynamic\s+65536\b/);

  const cfgRaw = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
  for (const [macro, val] of [
    ["JOB_FARMER", 10],
    ["JOB_FISHERMAN", 11],
    ["JOB_RECYCLER", 12],
    ["JOB_MIXER", 13],
    ["JOB_ELECTRICIAN", 14],
    ["JOB_MAX_ID", 14],
  ]) {
    assert.match(cfgRaw, new RegExp(`#define\\s+${macro}\\s+${val}\\b`), `${macro} wajib bernilai ${val}`);
  }

  const dbJobsCode = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_db_minigames.inc"), "utf8"));
  assert.equal(/\bmysql_query\s*\(/.test(dbJobsCode), false, "Dilarang memakai mysql_query sinkron");
  assert.equal(/\bgettime\s*\(/.test(dbJobsCode), false, "Dilarang memakai gettime()");
  assert.equal(/\bSendClientMessage(?:ToAll)?\s*\(/.test(dbJobsCode), false, "Dilarang memakai SendClientMessage");
  assert.equal(/\bShowPlayerDialog\s*\(/.test(dbJobsCode), false, "Dilarang memakai ShowPlayerDialog");
  assert.equal(/\b(?:TextDrawCreate|CreatePlayerTextDraw)\s*\(/.test(dbJobsCode), false, "Dilarang memakai TextDraw");
  assert.equal(/\[pCash\]\s*[+\-]?=/.test(dbJobsCode), false, "Dilarang mutasi pCash langsung");
  assert.equal(/\[pBank\]\s*[+\-]?=/.test(dbJobsCode), false, "Dilarang mutasi pBank langsung");
  assert.equal(/\b(?:19605|19606|1317)\b/.test(dbJobsCode), false, "Dilarang memakai marker merah 19605/19606/1317");
  for (const m of dbJobsCode.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
    assert.equal(m[1].includes("%s"), false, "Dilarang memakai %s dalam mysql_format");
  }

  // Pastikan sistem grup Teknisi Listrik & 5 teleport admin tersedia
  for (const cmd of ["tanam", "mancing", "listrikgrup", "listrikinvite", "listrikterima", "listrikkeluar", "gotopetani", "gotonelayan", "gotorecycler", "gotomixer", "gotolistrik"]) {
    assert.ok(new RegExp(`^CMD:${cmd}\\s*\\(`, "m").test(dbJobsCode), `Command /${cmd} wajib ada di job_db_minigames.inc`);
  }

  const bridge = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8"));
  assert.ok(bridge.includes('CallLocalFunction("OnJob3CMinigameResult"'), "cef_bridge.inc wajib meneruskan minigame:result ke Fase 3C");
  assert.ok(bridge.includes('CallLocalFunction("Job3C_OnMinigameClosed"'), "cef_bridge.inc wajib meneruskan penutupan minigame ke Fase 3C (anti-stuck)");
});

test("P3C-03 — Logika 3 mode Mini-Game CEF (1028): electric_wire, mixer_bar, & fishing_tension", () => {
  // 1. Electric Wire
  const puzzle = createWirePuzzle(() => 0.42);
  assert.equal(puzzle.left.length, WIRE_COLORS.length);
  assert.equal(puzzle.right.length, WIRE_COLORS.length);
  assert.equal(WIRE_CONFIG.maxErrors, 3);
  assert.equal(MINIGAME_MODES.ELECTRIC_WIRE, 1);

  // 2. Mixer Bar: menahan tuang menaikkan level & menambah holdSec di dalam zona target
  let mx = { level: 50, holdSec: 0, inZone: true, completed: false };
  for (let i = 0; i < 40; i += 1) {
    const hold = mx.level < 55;
    mx = stepMixerState(mx.level, mx.holdSec, hold, 0.1);
  }
  assert.equal(mx.completed, true, "Mixer bar harus selesai setelah >= 3.0 detik stabil di zona target");
  assert.ok(mx.level >= MIXER_CONFIG.targetMin - 10 && mx.level <= MIXER_CONFIG.targetMax + 10);

  // 3. Fishing Tension: menarik di zona hijau menambah progress hingga 100%, terlalu kencang -> snapped
  const snapped = stepFishingState(95, 20, true, 0, 0.15);
  assert.equal(snapped.snapped, true, "Ketegangan >= snapThreshold wajib memutus tali");
  assert.ok(FISHING_CONFIG.safeMin < FISHING_CONFIG.safeMax);

  let fish = { tension: 52, progress: 0, inZone: true, snapped: false, caught: false };
  for (let i = 0; i < 45; i += 1) {
    const reel = fish.tension < 54;
    fish = stepFishingState(fish.tension, fish.progress, reel, i * 100, 0.1);
    if (fish.caught) break;
  }
  assert.equal(fish.caught, true, "Fishing tension di zona hijau harus mencapai 100% tangkapan");
});

test("P3C-04 — Sinkronisasi Disnaker (JOB_CATALOG 20 entri, GPS 27..33, online keys) & Peta Kota (map-data.js)", () => {
  const disnakerPawn = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_disnaker_pasar.inc"), "utf8"));

  const jobs3c = [
    { id: 10, key: "farmer" },
    { id: 11, key: "fisher" },
    { id: 12, key: "recycler" },
    { id: 13, key: "mixer" },
    { id: 14, key: "electric" },
  ];

  for (const j of jobs3c) {
    const entry = JOB_CATALOG.find((x) => x.id === j.id);
    assert.ok(entry, `Profesi ID ${j.id} (${j.key}) wajib ada di JOB_CATALOG`);
    assert.equal(entry.key, j.key);
    assert.equal(entry.selectable, true);
    for (const g of entry.gps) {
      assert.ok(new RegExp(`case\\s+${g.code}\\s*:`).test(disnakerPawn), `Kode GPS ${g.code} wajib ada di Job_SetGpsTarget`);
    }
    assert.ok(BLIP_TYPES[j.key], `BLIP_TYPES.${j.key} wajib terdaftar di map-data.js`);
    assert.equal(BLIP_TYPES[j.key].category, "jobs");
  }

  const parsed = parseJobStatePayload(JSON.stringify({
    mode: "disnaker",
    jobId: 14,
    jobName: "Teknisi Listrik",
    online: { farmer: 2, fisher: 3, recycler: 1, mixer: 4, electric: 6 },
  }));
  assert.equal(parsed.online.farmer, 2);
  assert.equal(parsed.online.fisher, 3);
  assert.equal(parsed.online.recycler, 1);
  assert.equal(parsed.online.mixer, 4);
  assert.equal(parsed.online.electric, 6);

  for (const lmId of ["job_petani_bibit", "job_petani_lumbung", "job_nelayan", "job_recycler", "job_mixer", "job_listrik"]) {
    assert.ok(CITY_LANDMARKS.some((l) => l.id === lmId), `Landmark ${lmId} wajib terdaftar di CITY_LANDMARKS`);
  }
});
