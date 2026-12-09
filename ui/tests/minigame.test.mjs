import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
    ACTION_LABEL_IDLE,
    ACTION_LABEL_RUNNING,
    MINIGAME_MODES,
    MODE_LABELS,
    TIMING_CONFIG,
    computeNeedlePosition,
    computeTimeLeftMs,
    evaluateTiming,
    formatTimeLeft,
    nowMs,
} from "../src/pages/minigame/minigame.js";
import { BLIP_TYPES, CITY_LANDMARKS } from "../src/shared/map-data.js";
import { JOB_CATALOG, parseJobStatePayload } from "../src/pages/job/job.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

const MG_DIR = path.join(UI_SRC, "pages/minigame");
const HTML = fs.readFileSync(path.join(MG_DIR, "index.html"), "utf8");
const CSS = fs.readFileSync(path.join(MG_DIR, "minigame.css"), "utf8");
const JS = fs.readFileSync(path.join(MG_DIR, "minigame.js"), "utf8");

// Komentar dibuang sebelum audit statis supaya kata "innerHTML"/"infinite"
// yang muncul pada penjelasan header tidak dianggap pelanggaran.
const HTML_NO_COMMENT = HTML.replace(/<!--[\s\S]*?-->/g, "");
const CSS_NO_COMMENT = CSS.replace(/\/\*[\s\S]*?\*\//g, "");
const JS_NO_COMMENT = JS.replace(/\/\*[\s\S]*?\*\//g, "").replace(/^\s*\/\/.*$/gm, "");

test("MG-01 — struktur halaman minigame: transparan, 1 .glass-card, 0 <select>, 0 backdrop-filter, 0 CSS infinite", () => {
    assert.match(CSS, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
    assert.equal(
        (HTML.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length,
        1,
        "Tepat 1 .glass-card di panel Minigame",
    );
    assert.equal(/backdrop-filter\s*:/i.test(CSS_NO_COMMENT), false, "minigame.css wajib 0 backdrop-filter");
    assert.equal(/<select\b/i.test(HTML_NO_COMMENT), false, "minigame/index.html dilarang memakai <select>");
    assert.equal(
        /animation[^\n;]*\binfinite\b/i.test(CSS_NO_COMMENT),
        false,
        "minigame.css dilarang memakai animasi CSS infinite",
    );
    assert.equal(/window\.confirm\s*\(/.test(JS_NO_COMMENT), false, "minigame.js dilarang memakai window.confirm");
    assert.equal(
        /@keyframes/.test(CSS_NO_COMMENT),
        false,
        "minigame.css tidak boleh memakai @keyframes (indikator pakai requestAnimationFrame)",
    );
});

test("MG-02 — keamanan: 0 innerHTML / 0 insertAdjacentHTML di minigame.js, dan DOM hanya via textContent", () => {
    assert.equal(/\binnerHTML\s*=/.test(JS_NO_COMMENT), false, "minigame.js dilarang memakai innerHTML");
    assert.equal(
        /insertAdjacentHTML/.test(JS_NO_COMMENT),
        false,
        "minigame.js dilarang memakai insertAdjacentHTML",
    );
    assert.ok(JS.includes("textContent"), "minigame.js wajib menulis teks via textContent");
    assert.ok(JS.includes("createElement"), "minigame.js boleh membangun node via createElement");
    assert.ok(
        JS.includes("replaceChildren") || JS.includes("removeChild"),
        "minigame.js boleh membersihkan node via replaceChildren/removeChild",
    );
});

test("MG-03 — fondasi reusable: 4 mode terdaftar (timing_bar, electric_wire, mixer_bar, fishing_tension) + skeleton DOM", () => {
    assert.equal(MINIGAME_MODES.TIMING_BAR, 0);
    assert.equal(MINIGAME_MODES.ELECTRIC_WIRE, 1);
    assert.equal(MINIGAME_MODES.MIXER_BAR, 2);
    assert.equal(MINIGAME_MODES.FISHING_TENSION, 3);

    for (const mode of Object.values(MINIGAME_MODES)) {
        assert.ok(MODE_LABELS[mode], `Mode ${mode} wajib punya label`);
    }

    assert.ok(HTML.includes('id="viewTiming"'), "Harus ada view Timing Bar");
    assert.ok(HTML.includes('id="viewWire"'), "Harus ada skeleton Electric Wire");
    assert.ok(HTML.includes('id="viewMixer"'), "Harus ada skeleton Mixer Bar");
    assert.ok(HTML.includes('id="viewFishing"'), "Harus ada skeleton Fishing Tension");

    // Setiap mode non-timing harus punya area visual tersendiri.
    assert.ok(HTML.includes('id="mgMixerFill"'), "Skeleton Mixer Bar butuh meter");
    assert.ok(HTML.includes('id="mgTensionFill"'), "Skeleton Fishing Tension butuh meter");
    assert.ok(HTML.includes('id="mgWireSlots"'), "Skeleton Electric Wire butuh slot kabel");
});

test("MG-04 — logika timing_bar: posisi jarum ping-pong 0..100 dan zona emas/perfect", () => {
    assert.equal(computeNeedlePosition(0), 0);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs), 100);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs * 2), 0);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs * 1.5), 50);

    // Ping-pong: fase ke-3 sama dengan fase ke-1 (simetris).
    const a = computeNeedlePosition(TIMING_CONFIG.periodMs * 0.25);
    const b = computeNeedlePosition(TIMING_CONFIG.periodMs * 1.75);
    assert.ok(Math.abs(a - b) < 0.0001, "Posisi jarum harus simetris (ping-pong)");

    // Posisi selalu berada di rentang 0..100.
    for (let ms = 0; ms <= 6000; ms += 37) {
        const pos = computeNeedlePosition(ms);
        assert.ok(pos >= 0 && pos <= 100, `Posisi ${pos} di luar 0..100`);
    }

    const mid = TIMING_CONFIG.perfectFrom + (TIMING_CONFIG.perfectTo - TIMING_CONFIG.perfectFrom) / 2;
    assert.deepEqual(evaluateTiming(mid), { success: true, quality: "perfect" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.perfectFrom), { success: true, quality: "perfect" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.perfectTo), { success: true, quality: "perfect" });
    // Batas zona "good": tepat di goodFrom / goodTo masih good.
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodFrom), { success: true, quality: "good" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodTo), { success: true, quality: "good" });
    // Di luar zona good (dan di luar perfect) = miss.
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodFrom - 1), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodTo + 1), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(0), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(100), { success: false, quality: "miss" });
});

test("MG-05 — wiring server: BROWSER_ID_MINIGAME = 1028, CEF_URL_MINIGAME, event bridge, dan validasi ctxId", () => {
    const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
    const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
    const playerData = fs.readFileSync(path.join(REPO_ROOT, "server/src/player/player_data.inc"), "utf8");
    const sidejobs = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc"), "utf8");
    const jobConfig = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");

    assert.match(cfg, /#define\s+BROWSER_ID_MINIGAME\s+1028/);
    assert.match(cfg, /CEF_URL_MINIGAME\s+"http:\/\/cef\/rp_ui\/pages\/minigame\/index\.html"/);
    assert.match(playerData, /bool:pMinigameOpen/);

    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:ui_ready"'), "Event minigame:ui_ready wajib terdaftar");
    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:close"'), "Event minigame:close wajib terdaftar");
    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:result"'), "Event minigame:result wajib terdaftar");
    assert.ok(bridge.includes("CefBridge_OpenMinigame"), "Bridge Open Minigame wajib ada");
    assert.ok(bridge.includes("CefBridge_CloseMinigame"), "Bridge Close Minigame wajib ada");
    assert.ok(
        bridge.includes("CallLocalFunction(\"OnSideJobMinigameResult\""),
        "Bridge harus meneruskan hasil ke validator sidejob",
    );
    assert.ok(bridge.includes("pMinigameOpen"), "pMinigameOpen wajib masuk daftar modal CEF");

    // Mode minigame harus sinkron dengan konstanta server.
    assert.match(jobConfig, /#define\s+SIDEJOB_MINIGAME_MODE_TIMING_BAR\s+0/);
    assert.match(jobConfig, /#define\s+SIDEJOB_MINIGAME_MODE_ELECTRIC_WIRE\s+1/);
    assert.match(jobConfig, /#define\s+SIDEJOB_MINIGAME_MODE_MIXER_BAR\s+2/);
    assert.match(jobConfig, /#define\s+SIDEJOB_MINIGAME_MODE_FISHING_TENSION\s+3/);

    // Validasi ctxId wajib ada di sisi server (anti-abuse).
    assert.ok(sidejobs.includes("SIDEJOB_MINIGAME_CTX_FORK"), "Forklift harus punya ctxId minigame");
    assert.ok(
        sidejobs.includes("ctxId != SIDEJOB_MINIGAME_CTX_FORK"),
        "Server wajib memvalidasi ctxId hasil minigame",
    );
    assert.ok(
        sidejobs.includes("jpSideKind] != SIDEJOB_FORKLIFT"),
        "Server wajib memvalidasi jenis shift pada hasil minigame",
    );
});

test("MG-06 — audit statis Pawn modul sidejobs: 0 mysql_query sinkron, 0 %s, 0 TextDraw, 0 Dialog, 0 marker merah, upah via Econ_Credit", () => {
    const rels = [
        "server/src/jobs/job_sidejobs.inc",
        "server/src/jobs/job_config.inc",
        "server/src/jobs/job_disnaker_pasar.inc",
        "server/src/jobs/job_cef.inc",
        "server/src/jobs/job_system.inc",
    ];

    for (const rel of rels) {
        const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
        const code = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
        assert.equal(/\bmysql_query\s*\(/.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
        assert.equal(/\bSendClientMessage\s*\(/.test(code), false, `${rel} dilarang memakai SendClientMessage mentah`);
        assert.equal(/\bTextDrawShow\b/.test(code), false, `${rel} dilarang memakai TextDraw`);
        assert.equal(/\bShowPlayerDialog\b/.test(code), false, `${rel} dilarang memakai SA-MP Dialog`);
        assert.equal(/\b19605\b/.test(code), false, `${rel} dilarang memakai marker kerucut merah 19605`);
        assert.equal(/\b19606\b/.test(code), false, `${rel} dilarang memakai marker cincin merah 19606`);
        for (const m of code.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
            assert.equal(m[1].includes("%s"), false, `${rel} tidak boleh memakai %s dalam mysql_format`);
        }
    }

    const sidejobs = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc"), "utf8");
    assert.ok(
        sidejobs.includes("Econ_Credit(playerid, ECON_WALLET_CASH, pay"),
        "Upah sidejob wajib dibayar atomik via Econ_Credit",
    );
    assert.ok(sidejobs.includes("OnSideJobPayDone"), "Callback atomic sidejob wajib ada");
    assert.ok(
        sidejobs.includes("Minimap_ClearJobCheckpoint(playerid)"),
        "Rute kuning wajib dibersihkan saat shift berakhir",
    );
    assert.ok(
        sidejobs.includes("Minimap_SetJobCheckpoint(playerid"),
        "Rute kuning (job CP) wajib dipakai, bukan menimpa waypoint manual",
    );
});

test("MG-07 — 4 sidejob di JOB_CATALOG + GPS kode 9..12 + key online baru", () => {
    const keys = JOB_CATALOG.map((j) => j.key);
    for (const key of ["forklift", "mowing", "sweeper", "trashmaster"]) {
        assert.ok(keys.includes(key), `Katalog wajib memuat sidejob ${key}`);
    }

    const gpsCodes = JOB_CATALOG.flatMap((j) => j.gps.map((g) => g.code));
    for (const code of [9, 10, 11, 12]) {
        assert.ok(gpsCodes.includes(code), `Tombol Lacak GPS wajib punya kode ${code}`);
    }

    const parsed = parseJobStatePayload(
        JSON.stringify({
            mode: "disnaker",
            online: { miner: 0, lumber: 0, bus: 0, delivery: 0, forklift: 1, mowing: 2, sweeper: 3, trashmaster: 4 },
        }),
    );
    assert.equal(parsed.online.forklift, 1);
    assert.equal(parsed.online.mowing, 2);
    assert.equal(parsed.online.sweeper, 3);
    assert.equal(parsed.online.trashmaster, 4);
});

test("MG-08 — sinkronisasi peta: 4 BLIP_TYPES sidejob + 4 CITY_LANDMARKS dengan koordinat depot server", () => {
    for (const key of ["forklift", "mowing", "sweeper", "trashmaster"]) {
        assert.ok(BLIP_TYPES[key], `BLIP_TYPES wajib memuat ${key}`);
        assert.equal(BLIP_TYPES[key].category, "jobs", `BLIP ${key} harus kategori jobs`);
        assert.ok(Array.isArray(BLIP_TYPES[key].paths) && BLIP_TYPES[key].paths.length > 0, `BLIP ${key} butuh path SVG`);
    }

    const jobConfig = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
    const expected = [
        { id: "job_side_forklift", x: -1713.0, y: -62.5, macro: "SIDEJOB_FORKLIFT_DEPOT_X", macroY: "SIDEJOB_FORKLIFT_DEPOT_Y" },
        { id: "job_side_mowing", x: 2124.0, y: -1177.0, macro: "SIDEJOB_MOWING_DEPOT_X", macroY: "SIDEJOB_MOWING_DEPOT_Y" },
        { id: "job_side_sweeper", x: 601.5, y: -1512.0, macro: "SIDEJOB_SWEEPER_DEPOT_X", macroY: "SIDEJOB_SWEEPER_DEPOT_Y" },
        { id: "job_side_trashmaster", x: 1048.5, y: -288.5, macro: "SIDEJOB_TRASH_DEPOT_X", macroY: "SIDEJOB_TRASH_DEPOT_Y" },
    ];

    for (const spot of expected) {
        const lm = CITY_LANDMARKS.find((c) => c.id === spot.id);
        assert.ok(lm, `CITY_LANDMARKS wajib memuat ${spot.id}`);
        assert.equal(lm.x, spot.x, `Koordinat X ${spot.id} harus sama dengan server`);
        assert.equal(lm.y, spot.y, `Koordinat Y ${spot.id} harus sama dengan server`);
        assert.ok(lm.desc && lm.desc.length > 10, `Deskripsi ${spot.id} wajib ada`);
        assert.ok(jobConfig.includes(spot.macro), `Konstanta ${spot.macro} wajib ada di job_config.inc`);
        assert.ok(jobConfig.includes(spot.macroY), `Konstanta ${spot.macroY} wajib ada di job_config.inc`);
    }
});

test("MG-09 — NPC foreman sidejob terdaftar di ox_target (2 opsi per model) + dispatch aksi", () => {
    const ox = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/oxtarget_system.inc"), "utf8");
    const jobConfig = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");

    for (const action of [
        "side_start_forklift",
        "side_stop_forklift",
        "side_start_mowing",
        "side_stop_mowing",
        "side_start_sweeper",
        "side_stop_sweeper",
        "side_start_trashmaster",
        "side_stop_trashmaster",
    ]) {
        assert.ok(ox.includes(action), `ox_target wajib mendaftarkan aksi ${action}`);
    }

    for (const macro of [
        "SIDEJOB_SKIN_FORKLIFT",
        "SIDEJOB_SKIN_MOWING",
        "SIDEJOB_SKIN_SWEEPER",
        "SIDEJOB_SKIN_TRASHMASTER",
    ]) {
        assert.ok(jobConfig.includes(`#define ${macro}`), `Konstanta ${macro} wajib ada`);
        assert.ok(ox.includes(macro), `ox_target harus memakai ${macro}`);
    }

    // Maksimal 3 opsi per model pada registry ox_target -> 2 opsi foreman aman.
    assert.match(ox, /#define\s+OXTARGET_MAX_MODEL_OPTS\s+3/);
    // World actor untukeman sidejob wajib didaftarkan.
    assert.ok(ox.includes("SIDEJOB_FORKLIFT_DEPOT_X"), "World actor foreman Forklift wajib ada");
    assert.ok(ox.includes("SIDEJOB_TRASH_DEPOT_X"), "World actor foreman Trashmaster wajib ada");
});

test("MG-10 — REGRESI timer: satu basis waktu performance.now(), sisa waktu wajar 6.0s→0.0s", () => {
    // Basis waktu tunggal: tick() memakai timestamp rAF (performance.now()),
    // sehingga startedAt WAJIB juga performance.now() — bukan Date.now().
    assert.equal(/state\.startedAt\s*=\s*Date\.now\(\)/.test(JS_NO_COMMENT), false,
        "minigame.js dilarang memakai Date.now() untuk startedAt");
    assert.match(JS_NO_COMMENT, /state\.startedAt\s*=\s*nowMs\(\)/,
        "startedAt wajib diisi nowMs() (performance.now)");

    // nowMs() harus berada pada skala performance.now() (bukan epoch UNIX).
    const t = nowMs();
    assert.ok(t >= 0 && t < 1e10, `nowMs() harus skala performance.now, didapat ${t}`);

    // Bug lama: Date.now() - performance.now() ≈ 1.7e12 ms -> "1796787224.4s".
    const buggyElapsed = 1765283800000 - 566400; // simulasi campur domain
    assert.equal(formatTimeLeft(buggyElapsed), "0.0s",
        "Sisa waktu wajib dijepit ke 0.0s, tidak boleh tampil angka raksasa");
    assert.equal(computeTimeLeftMs(buggyElapsed), 0);

    // Hitung mundur normal 8.0s -> 0.0s (durasi fleksibel).
    assert.equal(formatTimeLeft(0, 8000), "8.0s");
    assert.equal(formatTimeLeft(4000, 8000), "4.0s");
    assert.equal(formatTimeLeft(7999, 8000), "0.0s");
    assert.equal(formatTimeLeft(8000, 8000), "0.0s");
    assert.equal(formatTimeLeft(9500, 8000), "0.0s", "Melebihi durasi tetap 0.0s, bukan negatif");
    assert.equal(formatTimeLeft(-500, 8000), "8.0s", "Elapsed negatif dijepit ke durasi penuh");

    // Tidak pernah negatif / NaN / Infinity.
    for (const ms of [-1e9, -1, 0, 1, 5999, 6000, 6001, 1e12, NaN, Infinity]) {
        const left = computeTimeLeftMs(ms);
        assert.ok(Number.isFinite(left) && left >= 0 && left <= TIMING_CONFIG.durationMs,
            `Sisa waktu ${left} harus finit di 0..${TIMING_CONFIG.durationMs} (input ${ms})`);
    }
});

test("MG-11 — label tombol aksi: BERJALAN = 'TEKAN / HENTIKAN (SPACE)' dan TIDAK ter-disable", () => {
    assert.equal(ACTION_LABEL_RUNNING, "TEKAN / HENTIKAN (SPACE)");
    assert.equal(ACTION_LABEL_IDLE, "MULAI");

    // Saat start(): tombol TIDAK di-disable dan label langsung berubah.
    assert.match(JS_NO_COMMENT, /setText\(els\.actionBtn, ACTION_LABEL_RUNNING\)/,
        "start() wajib memasang label aksi tekan/hentikan");
    assert.equal(/els\.actionBtn\.disabled\s*=\s*true;\s*\n\s*if \(typeof requestAnimationFrame/.test(JS_NO_COMMENT),
        false, "start() dilarang men-disable tombol aksi utama");

    // renderMode(): tombol hanya disable saat finished, bukan saat running.
    assert.match(JS_NO_COMMENT, /els\.actionBtn\.disabled = !isTiming \|\| state\.finished;/,
        "Tombol aksi hanya boleh disable saat finished");

    // Label awal di HTML harus MULAI (bukan 'Mulai' lama).
    assert.ok(HTML.includes(">MULAI<"), "index.html wajib memakai label MULAI");
    assert.ok(HTML.includes('id="mgTimeLeft" class="mg-stat-val">0.0s<'),
        "index.html wajib menampilkan SISA WAKTU awal 0.0s (bukan 6.0s usang)");
});

test("MG-12 — alur keluar minigame Forklift 0 stuck: reset state + unfreeze + toast di semua jalur", () => {
    const sidejobs = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc"), "utf8");
    const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");

    // Helper wajib ada.
    for (const fn of [
        "SideJob_EndMinigameSession",
        "SideJob_UnfreezeFromMinigame",
        "SideJob_FreezeForMinigame",
        "SideJob_LockCheckpoint",
        "SideJob_Forklift_KeepDropTarget",
        "SideJob_OnMinigameClosed",
    ]) {
        assert.ok(sidejobs.includes(fn), `Helper ${fn} wajib ada`);
    }

    // Kontrol kendaraan dikembalikan di semua jalur.
    assert.ok(sidejobs.includes("TogglePlayerControllable(playerid, true)"),
        "Kontrol pemain wajib dikembalikan saat minigame ditutup");
    assert.ok(sidejobs.includes("TogglePlayerControllable(playerid, false)"),
        "Kontrol pemain wajib dibekukan saat minigame dibuka");

    // Flag state minigame di-reset.
    for (const flag of ["jpSideCtxId] = 0", "jpSideCpLocked] = false", "jpSideFrozen] = false"]) {
        assert.ok(sidejobs.includes(flag), `Flag ${flag} wajib di-reset`);
    }

    // Jalur ESC / tutup meneruskan ke modul sidejob.
    assert.ok(bridge.includes('CallLocalFunction("SideJob_OnMinigameClosed", "i", playerid)'),
        "CefBridge_CloseMinigame wajib memberi tahu modul sidejob (0 silent close)");

    // Toast gagal/ESC wajib jelas & menyuruh mencoba lagi.
    assert.ok(sidejobs.includes("mundur dan masuk kembali ke titik bongkar"),
        "Toast jalur gagal/ESC wajib menyuruh mundur & masuk kembali");

    // Jalur sukses: lepas palet + tambah progres + lanjut palet berikutnya / cash out.
    assert.ok(sidejobs.includes("SideJob_Forklift_DetachPallet(playerid)"),
        "Jalur berhasil wajib melepas objek palet dari garpu");
    assert.ok(sidejobs.includes("jpSidePalletCount]++"), "Jalur berhasil wajib menambah progres palet");

    // Anti pemicu ganda checkpoint.
    assert.ok(sidejobs.includes("if (gJobPlayer[playerid][jpSideCpLocked]) return true;"),
        "Checkpoint handler wajib menolak pemicu ganda saat sesi aktif");
});

test("MG-13 — cooldown SEMUA sidejob dinonaktifkan (0 detik) + Mowing tanpa checkpoint/waypoint", () => {
    const jobConfig = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
    const sidejobs = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc"), "utf8");
    const worker = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_worker.inc"), "utf8");
    const jobUi = fs.readFileSync(path.join(UI_SRC, "pages/job/job.js"), "utf8");

    // Konstanta cooldown = 0 untuk seluruh sidejob.
    for (const macro of [
        "SIDEJOB_FORKLIFT_COOLDOWN",
        "SIDEJOB_MOWING_COOLDOWN",
        "SIDEJOB_SWEEPER_COOLDOWN",
        "SIDEJOB_TRASH_COOLDOWN",
        "JOB_DELIVERY_COOLDOWN_SEC",
    ]) {
        assert.match(jobConfig, new RegExp(`#define\\s+${macro}\\s+0\\b`), `${macro} wajib 0`);
    }

    // Tidak ada lagi gate cooldown yang memblokir shift.
    assert.equal(sidejobs.includes("Anda harus menunggu %d detik lagi"), false,
        "Pesan cooldown sidejob wajib dihapus");
    assert.ok(sidejobs.includes("gSideJobCooldown[playerid] = 0;"),
        "Sidejob_Stop wajib mengeset cooldown 0");

    // Kurir Paket juga bebas cooldown.
    assert.equal(worker.includes("Tunggu %d detik sebelum memulai shift Kurir Paket"), false,
        "Gate cooldown Kurir Paket wajib dihapus");
    assert.equal(worker.includes("jpDelivCooldownSec] = JOB_DELIVERY_COOLDOWN_SEC"), false,
        "Kurir Paket tidak boleh mengisi cooldown");

    // Teks UI Disnaker tidak boleh menyebut cooldown lagi.
    assert.equal(/cooldown/i.test(jobUi), false, "job.js tidak boleh menyebut cooldown lagi");

    // Mowing: tanpa checkpoint & waypoint selama memangkas rumput.
    const mowStart = sidejobs.indexOf("static stock SideJob_Mowing_SpawnGrass");
    assert.ok(mowStart > 0, "SideJob_Mowing_SpawnGrass wajib ada");
    const mowBlock = sidejobs.slice(mowStart, sidejobs.indexOf("// 12. SWEEPER", mowStart));
    assert.equal(/Minimap_SetJobCheckpoint\(playerid,\s*\n?\s*gSideGrassPos/.test(mowBlock), false,
        "Mowing dilarang memasang checkpoint ke titik rumput");
    assert.ok(mowBlock.includes("Minimap_ClearJobCheckpoint(playerid)"),
        "Mowing wajib membersihkan checkpoint saat shift dimulai");
    assert.ok(sidejobs.includes("SIDEJOB_MOWING_DEPOT_X, SIDEJOB_MOWING_DEPOT_Y, SIDEJOB_MOWING_DEPOT_Z, 5.0"),
        "Titik pengembalian depot hanya dipasang setelah 107/107 selesai");
});

test("MG-14 — 25 titik Trashmaster di jalan raya terbuka (0 objek mapping dalam 22 m) + radius 5–6 m", () => {
    const sidejobs = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_sidejobs.inc"), "utf8");
    const jobConfig = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_config.inc"), "utf8");
    const mapping = fs.readFileSync(path.join(REPO_ROOT, "server/filterscripts/mapping.pwn"), "utf8");

    // Tepat 25 titik.
    const block = sidejobs.slice(sidejobs.indexOf("gSideTrashNodes[SIDEJOB_TRASH_COUNT][3]"));
    const body = block.slice(block.indexOf("{"), block.indexOf("};"));
    const nodes = [...body.matchAll(/\{\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*\}/g)]
        .map((m) => ({ x: +m[1], y: +m[2], z: +m[3] }));
    assert.equal(nodes.length, 25, "Rute Trashmaster wajib tepat 25 titik");

    // Radius checkpoint 5–6 m + konstanta ada.
    assert.match(jobConfig, /#define\s+SIDEJOB_TRASH_CP_RADIUS\s+([56]\.0|5\.[1-9]|6\.0)/);
    assert.ok(sidejobs.includes("SIDEJOB_TRASH_CP_RADIUS"),
        "Checkpoint Trashmaster wajib memakai SIDEJOB_TRASH_CP_RADIUS");

    // Audit spasial: 0 objek mapping (z wajar) dalam radius 22 m setiap titik.
    const objects = [...mapping.matchAll(/Create(?:Dynamic)?Object\(\s*(\d+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)/g)]
        .map((m) => ({ model: +m[1], x: +m[2], y: +m[3], z: +m[4] }))
        .filter((o) => o.z <= 900 && o.z >= -50);
    assert.ok(objects.length > 10000, "mapping.pwn wajib terbaca (audit spasial)");

    const conflicts = [];
    nodes.forEach((t, i) => {
        const hit = objects.find((o) => Math.hypot(o.x - t.x, o.y - t.y) < 22);
        if (hit) conflicts.push(`#${i + 1} (${t.x}, ${t.y}) -> m${hit.model}`);
    });
    assert.deepEqual(conflicts, [],
        `Semua titik wajib di jalan raya terbuka, konflik: ${conflicts.join(" | ")}`);

    // Elevasi Z menapak aspal (bukan di atas gedung / 0.0 placeholder).
    nodes.forEach((t, i) => {
        assert.ok(t.z > 5 && t.z < 90, `Z titik #${i + 1} (${t.z}) harus elevasi jalan nyata`);
    });

    // Titik lama bermasalah (Pasar Modern/warehouse/lorong/gedung) tidak boleh tersisa.
    for (const legacy of [[839.3174, -1214.72], [847.2559, -1189.4375], [1197.4436, -1290.1746]]) {
        const found = nodes.some((t) => Math.abs(t.x - legacy[0]) < 0.01 && Math.abs(t.y - legacy[1]) < 0.01);
        assert.equal(found, false, `Titik lama bermasalah ${legacy.join(",")} wajib diganti`);
    }
});

test("MG-15 — panel Disnaker anti-meluber: max-height 84vh, flex column, scroll kolom min-height:0 + transform none", () => {
    const css = fs.readFileSync(path.join(UI_SRC, "pages/job/job.css"), "utf8");
    const clean = css.replace(/\/\*[\s\S]*?\*\//g, "");

    // Panel utama terkunci di viewport.
    const panel = clean.slice(clean.indexOf(".job-panel {"), clean.indexOf("}", clean.indexOf(".job-panel {")));
    assert.match(panel, /max-height:\s*84vh/, ".job-panel wajib max-height: 84vh");
    assert.match(panel, /display:\s*flex/, ".job-panel wajib display: flex");
    assert.match(panel, /flex-direction:\s*column/, ".job-panel wajib flex-direction: column");
    assert.match(panel, /overflow:\s*hidden/, ".job-panel wajib overflow: hidden");
    assert.match(panel, /transform:\s*none/, ".job-panel wajib transform: none (anti click-drop OSR)");

    // Grid mengisi sisa tinggi.
    const grid = clean.slice(clean.indexOf(".job-grid {"), clean.indexOf("}", clean.indexOf(".job-grid {")));
    assert.match(grid, /min-height:\s*0/, ".job-grid wajib min-height: 0");
    assert.match(grid, /grid-template-rows:\s*minmax\(0,\s*1fr\)/, ".job-grid wajib baris minmax(0,1fr)");
    assert.match(grid, /overflow:\s*hidden/, ".job-grid wajib overflow: hidden");
    assert.equal(/max-height:\s*68vh/.test(grid), false, "Grid tidak boleh lagi memakai max-height 68vh usang");

    // Kolom kiri (8 kartu) scroll internal.
    const listCol = clean.slice(clean.indexOf(".job-list-col {"), clean.indexOf("}", clean.indexOf(".job-list-col {")));
    assert.match(listCol, /min-height:\s*0/, ".job-list-col wajib min-height: 0");
    assert.match(listCol, /transform:\s*none/, ".job-list-col wajib transform: none");

    const cards = clean.slice(clean.indexOf(".job-cards-list {"), clean.indexOf("}", clean.indexOf(".job-cards-list {")));
    assert.match(cards, /overflow-y:\s*auto/, ".job-cards-list wajib overflow-y: auto");
    assert.match(cards, /min-height:\s*0/, ".job-cards-list wajib min-height: 0");
    assert.match(cards, /flex:\s*1 1 auto/, ".job-cards-list wajib flex: 1 1 auto");
    assert.match(cards, /transform:\s*none/, ".job-cards-list wajib transform: none");

    // Kolom detail kanan scroll independen.
    const sideCol = clean.slice(clean.indexOf(".job-side-col {"), clean.indexOf("}", clean.indexOf(".job-side-col {")));
    assert.match(sideCol, /overflow-y:\s*auto/, ".job-side-col wajib overflow-y: auto");
    assert.match(sideCol, /min-height:\s*0/, ".job-side-col wajib min-height: 0");
    assert.match(sideCol, /transform:\s*none/, ".job-side-col wajib transform: none");

    // Banner GPS tidak mendorong kartu terakhir keluar bingkai.
    const feedback = clean.slice(clean.indexOf(".job-feedback {"), clean.indexOf("}", clean.indexOf(".job-feedback {")));
    assert.match(feedback, /flex:\s*0 0 auto/, ".job-feedback wajib flex: 0 0 auto");
});
