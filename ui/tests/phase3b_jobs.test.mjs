import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { JOB_CATALOG, parseJobStatePayload } from "../src/pages/job/job.js";
import { BLIP_TYPES, CITY_LANDMARKS } from "../src/shared/map-data.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");

function stripPawnComments(src) {
  return src.replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*$/gm, "");
}

test("P3B-01 — SQL 020_phase3b_main_jobs.sql idempoten, 0 USE/DELETE, 15 item & tarif pasar_prices sinkron 1:1 dengan 015", () => {
  const sql015 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/015_items_catalog_expansion.sql"), "utf8");
  const sql020 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/020_phase3b_main_jobs.sql"), "utf8");

  assert.equal(/^\s*USE\s+/im.test(sql020), false, "020 dilarang memakai perintah USE");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql020), false, "020 dilarang memakai DELETE FROM");
  assert.equal(/\bDROP\s+TABLE\b/i.test(sql020), false, "020 dilarang memakai DROP TABLE");
  assert.ok(/ON DUPLICATE KEY UPDATE/i.test(sql020), "020 wajib idempoten dengan ON DUPLICATE KEY UPDATE");

  const expectedItems = [
    [56, "tandan_sawit"],
    [57, "minyak_sawit"],
    [59, "ayam_hidup"],
    [60, "ayam_potong"],
    [61, "ayam_kemas"],
    [62, "bulu_ayam"],
    [63, "susu_fresh"],
    [64, "susu_murni"],
    [65, "susu_olahan"],
    [74, "pure_oil"],
    [75, "petrol"],
    [76, "gas_tabung"],
    [77, "benang"],
    [78, "kain"],
    [79, "pakaian_jadi"],
  ];

  for (const [id, code] of expectedItems) {
    const re = new RegExp(`\\(\\s*${id}\\s*,\\s*'${code}'`);
    assert.ok(re.test(sql015), `Item #${id} (${code}) harus sesuai katalog 015_items_catalog_expansion.sql`);
    assert.ok(re.test(sql020), `Item #${id} (${code}) wajib dijamin di 020_phase3b_main_jobs.sql`);
  }

  // Pastikan seluruh produk utama terdaftar di pasar_prices dengan pasar_type kios yang benar
  const expectedPasarPairs = [
    [4, 60], [4, 61], [4, 62], // Pasar Ayam Kemas (#4)
    [5, 56], [5, 57],          // Pasar Hasil Daur (#2) -> Sawit
    [1, 63], [1, 64], [1, 65], // Pasar Susu Olahan (#5)
    [8, 74], [8, 75], [8, 76], // Pasar Gas Kota (#7)
    [7, 77], [7, 78], [7, 79], // Pasar Pakaian (#1)
  ];
  for (const [pType, itemId] of expectedPasarPairs) {
    const pairRe = new RegExp(`\\(\\s*\\d+\\s*,\\s*${pType}\\s*,\\s*${itemId}\\s*,\\s*\\d+\\s*,\\s*1\\s*\\)`);
    assert.ok(pairRe.test(sql020), `Pasangan pasar_prices (pasar_type=${pType}, item_id=${itemId}) wajib ada di 020`);
  }
});

test("P3B-02 — Audit statis Pawn Fase 3B-1: #pragma dynamic 65536, 0 anti-pattern, Ekonomi Atomik & Dual-Channel GPS", () => {
  const mainPwn = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8"));
  assert.match(mainPwn, /#pragma\s+dynamic\s+65536\b/, "main.pwn wajib memasang #pragma dynamic 65536");

  const cfgRaw = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
  for (const [macro, val] of [
    ["JOB_BUTCHER", 4],
    ["JOB_SAWIT", 5],
    ["JOB_OILMAN", 6],
    ["JOB_HAULING", 7],
    ["JOB_TAILOR", 8],
    ["JOB_MILKER", 9],
  ]) {
    assert.match(cfgRaw, new RegExp(`#define\\s+${macro}\\s+${val}\\b`), `${macro} wajib bernilai ${val}`);
  }
  const maxIdMatch = cfgRaw.match(/#define\s+JOB_MAX_ID\s+(\d+)/);
  assert.ok(maxIdMatch && Number(maxIdMatch[1]) >= 9, "JOB_MAX_ID wajib >= 9");

  const batchRaw = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_main_batch1.inc"), "utf8");
  const batchCode = stripPawnComments(batchRaw);

  assert.equal(/\bmysql_query\s*\(/.test(batchCode), false, "Dilarang memakai mysql_query sinkron");
  assert.equal(/\bgettime\s*\(/.test(batchCode), false, "Dilarang memakai gettime()");
  assert.equal(/\bSendClientMessage(?:ToAll)?\s*\(/.test(batchCode), false, "Dilarang memakai SendClientMessage mentah");
  assert.equal(/\bShowPlayerDialog\s*\(/.test(batchCode), false, "Dilarang memakai ShowPlayerDialog");
  assert.equal(/\b(?:TextDrawCreate|CreatePlayerTextDraw)\s*\(/.test(batchCode), false, "Dilarang memakai TextDraw legacy");
  assert.equal(/\[pCash\]\s*[+\-]?=/.test(batchCode), false, "Dilarang mutasi langsung pCash");
  assert.equal(/\[pBank\]\s*[+\-]?=/.test(batchCode), false, "Dilarang mutasi langsung pBank");
  assert.equal(/\b(?:19605|19606|1317)\b/.test(batchCode), false, "Dilarang memakai marker kerucut/silinder merah 19605/19606/1317");
  assert.equal(/\bSetPlayerCheckpoint\s*\(/.test(batchCode), false, "Wajib memakai Minimap_SetJobCheckpoint, bukan SetPlayerCheckpoint mentah");

  for (const m of batchCode.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
    assert.equal(m[1].includes("%s"), false, "Dilarang memakai %s di mysql_format");
  }

  assert.ok(batchCode.includes("Econ_Credit("), "Hauling wajib membayar upah lewat Econ_Credit atomik");
  assert.ok(batchCode.includes("IsTrailerAttachedToVehicle("), "Hauling wajib memvalidasi trailer tergandeng");
  assert.ok(batchCode.includes("Minimap_SetJobCheckpoint(") && batchCode.includes("Minimap_ClearJobCheckpoint("),
    "Hauling wajib memakai Dual-Channel GPS kuning");
  assert.ok(batchCode.includes("ProgressBar_Start("), "Pekerjaan produksi wajib memakai Progress Bar CEF universal");
});

test("P3B-03 — Integrasi ox_target Fase 3B-1: kuota aktor >= 64, <= 3 opsi/model, seluruh 17 aksi terdaftar", () => {
  const oxRaw = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
  const oxCode = stripPawnComments(oxRaw);

  const actorCapMatch = oxCode.match(/#define\s+OXTARGET_MAX_WORLD_ACTORS\s+(\d+)/);
  assert.ok(actorCapMatch && Number(actorCapMatch[1]) >= 64, "OXTARGET_MAX_WORLD_ACTORS wajib >= 64");

  const modelCapMatch = oxCode.match(/#define\s+OXTARGET_MAX_MODELS\s+(\d+)/);
  assert.ok(modelCapMatch && Number(modelCapMatch[1]) >= 200, "OXTARGET_MAX_MODELS wajib >= 200");

  // Mandor Hauling maksimal 3 opsi pada JOB_HAULING_NPC_SKIN
  const haulModelOpts = oxCode.match(/OxTarget_AddModel\s*\(\s*JOB_HAULING_NPC_SKIN\b/g) || [];
  assert.equal(haulModelOpts.length, 3, "JOB_HAULING_NPC_SKIN wajib memiliki tepat 3 opsi ox_target");
  assert.ok(oxCode.includes("OxTarget_AddWorldActor(JOB_HAULING_NPC_SKIN"), "Aktor Mandor Kargo wajib di-spawn di dunia");

  const requiredActions = [
    "butcher_catch", "butcher_cut", "butcher_pack",
    "sawit_harvest", "sawit_proc",
    "oil_pump", "oil_refine", "oil_mix",
    "haul_start_fuel", "haul_start_cargo", "haul_cancel",
    "tailor_spin", "tailor_weave", "tailor_sew",
    "milker_milk", "milker_pasteur", "milker_pack",
  ];
  for (const act of requiredActions) {
    assert.ok(oxCode.includes(`"${act}"`), `Aksi ox_target "${act}" wajib terdaftar di oxtarget_system.inc`);
  }
});

test("P3B-04 — Validasi spasial Hauling terhadap mapping.pwn: Spawn, Dermaga Bongkar, & 6 Titik Muat bebas objek penghalang", () => {
  const mappingText = fs.readFileSync(path.join(REPO_ROOT, "server/filterscripts/mapping.pwn"), "utf8");
  const batchCode = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_main_batch1.inc"), "utf8"));
  const cfgCode = stripPawnComments(fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8"));

  const objRe = /Create(?:Dynamic)?Object\s*\(\s*(\d+)\s*,\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)\s*,\s*(-?\d+(?:\.\d+)?)/g;
  const objs = [];
  let m;
  while ((m = objRe.exec(mappingText)) !== null) {
    objs.push({
      model: Number(m[1]),
      x: Number(m[2]),
      y: Number(m[3]),
      z: Number(m[4]),
    });
  }
  assert.ok(objs.length > 50000, "mapping.pwn harus termuat penuh (>50.000 objek)");

  // Ekstrak 6 titik rute Hauling langsung dari gHaulRoutes di job_main_batch1.inc
  const routeRe = /\{\s*[12]\s*,\s*\d+\s*,\s*(-?\d+\.\d+)\s*,\s*(-?\d+\.\d+)\s*,\s*(-?\d+\.\d+)\s*,\s*"([^"]+)"\s*\}/g;
  const haulChecks = [];
  while ((m = routeRe.exec(batchCode)) !== null) {
    haulChecks.push({ name: m[4], x: Number(m[1]), y: Number(m[2]), z: Number(m[3]), minClear: 10.0 });
  }
  assert.equal(haulChecks.length, 6, "Harus ada tepat 6 rute Hauling di gHaulRoutes");

  // Tambahkan titik Spawn Roadtrain dan titik Dermaga Bongkar SF dari job_config.inc
  const spawnX = Number(cfgCode.match(/#define\s+JOB_HAULING_SPAWN_X\s+(-?\d+\.\d+)/)[1]);
  const spawnY = Number(cfgCode.match(/#define\s+JOB_HAULING_SPAWN_Y\s+(-?\d+\.\d+)/)[1]);
  const spawnZ = Number(cfgCode.match(/#define\s+JOB_HAULING_SPAWN_Z\s+(-?\d+\.\d+)/)[1]);
  const retX = Number(cfgCode.match(/#define\s+JOB_HAULING_RETURN_X\s+(-?\d+\.\d+)/)[1]);
  const retY = Number(cfgCode.match(/#define\s+JOB_HAULING_RETURN_Y\s+(-?\d+\.\d+)/)[1]);
  const retZ = Number(cfgCode.match(/#define\s+JOB_HAULING_RETURN_Z\s+(-?\d+\.\d+)/)[1]);
  haulChecks.push({ name: "Spawn Roadtrain SF", x: spawnX, y: spawnY, z: spawnZ, minClear: 12.0 });
  haulChecks.push({ name: "Dermaga Bongkar SF", x: retX, y: retY, z: retZ, minClear: 12.0 });

  for (const pt of haulChecks) {
    const blocking = objs.filter(
      (o) => Math.hypot(o.x - pt.x, o.y - pt.y) < pt.minClear && Math.abs(o.z - pt.z) < 6.0
    );
    assert.equal(
      blocking.length,
      0,
      `Titik Hauling "${pt.name}" (${pt.x}, ${pt.y}, ${pt.z}) menabrak objek mapping.pwn dalam radius ${pt.minClear}m`
    );
  }
});

test("P3B-05 — Sinkronisasi UI Disnaker (JOB_CATALOG, GPS 13..26, online keys) & Peta Kota (BLIP_TYPES + CITY_LANDMARKS)", () => {
  const disnakerPawn = stripPawnComments(
    fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_disnaker_pasar.inc"), "utf8")
  );
  const jobCss = fs.readFileSync(path.join(REPO_ROOT, "ui/src/pages/job/job.css"), "utf8");

  assert.match(jobCss, /\.job-panel\s*\{[\s\S]*?max-height:\s*84vh/i, ".job-panel wajib menjaga batas max-height: 84vh");
  assert.match(jobCss, /\.job-panel\s*\{[\s\S]*?transform:\s*none/i, ".job-panel wajib menjaga transform: none (anti click-drop OSR)");
  assert.equal(/animation[^;]*infinite/i.test(jobCss), false, "job.css wajib 0 animasi CSS infinite");

  const mainJobs3B = [
    { id: 4, key: "butcher" },
    { id: 5, key: "sawit" },
    { id: 6, key: "oilman" },
    { id: 7, key: "hauling" },
    { id: 8, key: "tailor" },
    { id: 9, key: "milker" },
  ];

  for (const expected of mainJobs3B) {
    const entry = JOB_CATALOG.find((j) => j.id === expected.id);
    assert.ok(entry, `Profesi ID ${expected.id} (${expected.key}) wajib ada di JOB_CATALOG`);
    assert.equal(entry.key, expected.key);
    assert.equal(entry.selectable, true, `Profesi utama ${expected.key} wajib selectable: true`);
    assert.ok(entry.gps.length >= 1, `Profesi ${expected.key} wajib memiliki tombol GPS`);
    for (const g of entry.gps) {
      assert.ok(
        new RegExp(`case\\s+${g.code}\\s*:`).test(disnakerPawn),
        `Kode GPS ${g.code} (${g.label}) wajib ditangani di Job_SetGpsTarget`
      );
    }
    assert.ok(BLIP_TYPES[expected.key], `BLIP_TYPES.${expected.key} wajib terdaftar di map-data.js`);
    assert.equal(BLIP_TYPES[expected.key].category, "jobs");
  }

  const state = parseJobStatePayload(JSON.stringify({
    mode: "disnaker",
    jobId: 7,
    jobName: "Truk Kargo",
    online: { butcher: 3, sawit: 2, oilman: 4, hauling: 6, tailor: 1, milker: 5 },
  }));
  assert.equal(state.jobId, 7);
  assert.equal(state.online.butcher, 3);
  assert.equal(state.online.sawit, 2);
  assert.equal(state.online.oilman, 4);
  assert.equal(state.online.hauling, 6);
  assert.equal(state.online.tailor, 1);
  assert.equal(state.online.milker, 5);

  const requiredLandmarkIds = [
    "job_ayam_farm",
    "job_ayam_pabrik",
    "job_sawit",
    "job_oilman_sumur",
    "job_oilman_suling",
    "job_oilman_gas",
    "job_kargo",
    "job_tailor",
    "job_susu",
  ];
  for (const lmId of requiredLandmarkIds) {
    assert.ok(CITY_LANDMARKS.some((l) => l.id === lmId), `Landmark ${lmId} wajib terdaftar di CITY_LANDMARKS`);
  }
});
