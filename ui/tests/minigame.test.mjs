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

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

const MG_DIR = path.join(UI_SRC, "pages/minigame");
const HTML = fs.readFileSync(path.join(MG_DIR, "index.html"), "utf8");
const CSS = fs.readFileSync(path.join(MG_DIR, "minigame.css"), "utf8");
const JS = fs.readFileSync(path.join(MG_DIR, "minigame.js"), "utf8");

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
});

test("MG-04 — logika timing_bar: posisi jarum ping-pong 0..100 dan zona emas/perfect", () => {
    assert.equal(computeNeedlePosition(0), 0);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs), 100);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs * 2), 0);
    assert.equal(computeNeedlePosition(TIMING_CONFIG.periodMs * 1.5), 50);

    const a = computeNeedlePosition(TIMING_CONFIG.periodMs * 0.25);
    const b = computeNeedlePosition(TIMING_CONFIG.periodMs * 1.75);
    assert.ok(Math.abs(a - b) < 0.0001, "Posisi jarum harus simetris (ping-pong)");

    for (let ms = 0; ms <= 6000; ms += 37) {
        const pos = computeNeedlePosition(ms);
        assert.ok(pos >= 0 && pos <= 100, `Posisi ${pos} di luar 0..100`);
    }

    const mid = TIMING_CONFIG.perfectFrom + (TIMING_CONFIG.perfectTo - TIMING_CONFIG.perfectFrom) / 2;
    assert.deepEqual(evaluateTiming(mid), { success: true, quality: "perfect" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.perfectFrom), { success: true, quality: "perfect" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.perfectTo), { success: true, quality: "perfect" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodFrom), { success: true, quality: "good" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodTo), { success: true, quality: "good" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodFrom - 1), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(TIMING_CONFIG.goodTo + 1), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(0), { success: false, quality: "miss" });
    assert.deepEqual(evaluateTiming(100), { success: false, quality: "miss" });
});

test("MG-05 — wiring bridge reusable: BROWSER_ID_MINIGAME = 1028, CEF_URL_MINIGAME, event bridge", () => {
    const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
    const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
    const playerData = fs.readFileSync(path.join(REPO_ROOT, "server/src/player/player_data.inc"), "utf8");

    assert.match(cfg, /#define\s+BROWSER_ID_MINIGAME\s+1028/);
    assert.match(cfg, /CEF_URL_MINIGAME\s+"http:\/\/cef\/rp_ui\/pages\/minigame\/index\.html"/);
    assert.match(playerData, /bool:pMinigameOpen/);
    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:ui_ready"'));
    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:close"'));
    assert.ok(bridge.includes('CEF_RegisterEvent("minigame:result"'));
    assert.ok(bridge.includes("CefBridge_OpenMinigame"));
    assert.ok(bridge.includes("CefBridge_CloseMinigame"));
});

test("MG-10 — REGRESI timer: satu basis waktu performance.now(), sisa waktu wajar 8.0s→0.0s", () => {
    assert.equal(/state\.startedAt\s*=\s*Date\.now\(\)/.test(JS_NO_COMMENT), false);
    assert.match(JS_NO_COMMENT, /state\.startedAt\s*=\s*nowMs\(\)/);

    const t = nowMs();
    assert.ok(t >= 0 && t < 1e10);

    const buggyElapsed = 1765283800000 - 566400;
    assert.equal(formatTimeLeft(buggyElapsed), "0.0s");
    assert.equal(computeTimeLeftMs(buggyElapsed), 0);

    assert.equal(formatTimeLeft(0, 8000), "8.0s");
    assert.equal(formatTimeLeft(4000, 8000), "4.0s");
    assert.equal(formatTimeLeft(7999, 8000), "0.0s");
    assert.equal(formatTimeLeft(8000, 8000), "0.0s");
    assert.equal(formatTimeLeft(9500, 8000), "0.0s");
    assert.equal(formatTimeLeft(-500, 8000), "8.0s");
});

test("MG-11 — label tombol aksi: BERJALAN = 'TEKAN / HENTIKAN (SPACE)' dan TIDAK ter-disable", () => {
    assert.equal(ACTION_LABEL_RUNNING, "TEKAN / HENTIKAN (SPACE)");
    assert.equal(ACTION_LABEL_IDLE, "MULAI");
    assert.match(JS_NO_COMMENT, /setText\(els\.actionBtn, ACTION_LABEL_RUNNING\)/);
    assert.match(JS_NO_COMMENT, /els\.actionBtn\.disabled = !isTiming \|\| state\.finished;/);
    assert.ok(HTML.includes(">MULAI<"));
    assert.ok(HTML.includes('id="mgTimeLeft" class="mg-stat-val">0.0s<'));
});

test("MG-15 — panel Disnaker anti-meluber: max-height 84vh, flex column, scroll kolom min-height:0 + transform none", () => {
    const css = fs.readFileSync(path.join(UI_SRC, "pages/job/job.css"), "utf8");
    const clean = css.replace(/\/\*[\s\S]*?\*\//g, "");

    const panel = clean.slice(clean.indexOf(".job-panel {"), clean.indexOf("}", clean.indexOf(".job-panel {")));
    assert.match(panel, /max-height:\s*84vh/);
    assert.match(panel, /display:\s*flex/);
    assert.match(panel, /flex-direction:\s*column/);
    assert.match(panel, /overflow:\s*hidden/);
    assert.match(panel, /transform:\s*none/);

    const grid = clean.slice(clean.indexOf(".job-grid {"), clean.indexOf("}", clean.indexOf(".job-grid {")));
    assert.match(grid, /min-height:\s*0/);
    assert.match(grid, /grid-template-rows:\s*minmax\(0,\s*1fr\)/);
    assert.match(grid, /overflow:\s*hidden/);

    const cards = clean.slice(clean.indexOf(".job-cards-list {"), clean.indexOf("}", clean.indexOf(".job-cards-list {")));
    assert.match(cards, /overflow-y:\s*auto/);
    assert.match(cards, /min-height:\s*0/);
    assert.match(cards, /transform:\s*none/);
});
