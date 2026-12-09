// ============================================================================
// Fondasi Minigame CEF (BROWSER_ID_MINIGAME = 1028)
// Kota Impian Roleplay — Vanilla ES Module, 0 dependensi npm.
//
// Mode yang didukung (angka ini HARUS sama dengan SIDEJOB_MINIGAME_MODE_* di
// server/src/jobs/job_config.inc):
//   0 = timing_bar        (Fase 3A — Forklift lowering palet)
//   1 = electric_wire     (skeleton Fase 3B)
//   2 = mixer_bar         (skeleton Fase 3C)
//   3 = fishing_tension   (skeleton Fase 3C)
//
// Standar anti-regresi proyek:
//   0 innerHTML / 0 insertAdjacentHTML, 0 <select>, 0 window.confirm,
//   0 animasi CSS infinite (indikator digerakkan requestAnimationFrame).
// ============================================================================

import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";

export const MINIGAME_MODES = Object.freeze({
    TIMING_BAR: 0,
    ELECTRIC_WIRE: 1,
    MIXER_BAR: 2,
    FISHING_TENSION: 3,
});

export const MODE_LABELS = Object.freeze({
    [MINIGAME_MODES.TIMING_BAR]: "TIMING BAR",
    [MINIGAME_MODES.ELECTRIC_WIRE]: "ELECTRIC WIRE",
    [MINIGAME_MODES.MIXER_BAR]: "MIXER BAR",
    [MINIGAME_MODES.FISHING_TENSION]: "FISHING TENSION",
});

export const MODE_SUBTITLES = Object.freeze({
    [MINIGAME_MODES.TIMING_BAR]: "Tekan SPASI atau klik saat indikator berada di zona emas.",
    [MINIGAME_MODES.ELECTRIC_WIRE]: "Hubungkan kabel sesuai urutan warna (Fase 3B).",
    [MINIGAME_MODES.MIXER_BAR]: "Tahan tuang di zonatarget untuk mengaduk (Fase 3C).",
    [MINIGAME_MODES.FISHING_TENSION]: "Jaga ketegangan tali di zona hijau (Fase 3C).",
});

// ---------------------------------------------------------------------------
// Basis waktu TUNGGAL (anti-regresi bug "SISA WAKTU 1796787224.4s")
//
// `requestAnimationFrame` memberikan timestamp pada domain `performance.now()`,
// sedangkan `Date.now()` adalah epoch UNIX (≈1,7e12 ms). Mencampur keduanya
// menghasilkan `elapsed` raksasa. Seluruh perhitungan waktu di modul ini WAJIB
// memakai `nowMs()` sebagai satu-satunya sumber waktu.
// ---------------------------------------------------------------------------

export function nowMs() {
    if (typeof performance !== "undefined" && typeof performance.now === "function") {
        return performance.now();
    }
    return Date.now();
}

/**
 * Sisa waktu (ms) yang sudah dijepit ke rentang `0..durationMs`.
 * Selalu berupa angka wajar (tidak pernah negatif maupun raksasa).
 */
export function computeTimeLeftMs(elapsedMs, durationMs = TIMING_CONFIG.durationMs) {
    const dur = Number.isFinite(durationMs) && durationMs > 0 ? durationMs : 1;
    const elapsed = Number.isFinite(elapsedMs) ? elapsedMs : 0;
    const left = dur - elapsed;
    if (!Number.isFinite(left)) return 0;
    return left < 0 ? 0 : left > dur ? dur : left;
}

/** Format `SISA WAKTU` — mis. 6000 -> "6.0s", 0 -> "0.0s". */
export function formatTimeLeft(elapsedMs, durationMs = TIMING_CONFIG.durationMs) {
    return `${(computeTimeLeftMs(elapsedMs, durationMs) / 1000).toFixed(1)}s`;
}

export const ACTION_LABEL_RUNNING = "TEKAN / HENTIKAN (SPACE)";
export const ACTION_LABEL_IDLE = "MULAI";

// ---------------------------------------------------------------------------
// Konfigurasi timing bar (satu sumber kebenaran, mudah diuji)
// ---------------------------------------------------------------------------

export const TIMING_CONFIG = Object.freeze({
    durationMs: 6000,
    periodMs: 1800,
    perfectFrom: 44,
    perfectTo: 56,
    goodFrom: 32,
    goodTo: 68,
    needleWidthPct: 4,
});

/**
 * Menghitung posisi indikator (0..100) pada waktu tertentu.
 * Indikator bergerak bolak-balik (ping-pong) dengan periode `periodMs`.
 */
export function computeNeedlePosition(elapsedMs, periodMs = TIMING_CONFIG.periodMs) {
    const safePeriod = periodMs > 0 ? periodMs : 1;
    const phase = elapsedMs % (safePeriod * 2);
    const t = phase <= safePeriod ? phase : safePeriod * 2 - phase;
    return (t / safePeriod) * 100;
}

/**
 * Menilai hasil tekanan berdasarkan posisi indikator.
 * Mengembalikan { success, quality } dengan quality: "perfect" | "good" | "miss".
 */
export function evaluateTiming(position, cfg = TIMING_CONFIG) {
    if (position >= cfg.perfectFrom && position <= cfg.perfectTo) {
        return { success: true, quality: "perfect" };
    }
    if (position >= cfg.goodFrom && position <= cfg.goodTo) {
        return { success: true, quality: "good" };
    }
    return { success: false, quality: "miss" };
}

// ---------------------------------------------------------------------------
// Utilitas DOM (tanpa innerHTML)
// ---------------------------------------------------------------------------

function setText(node, value) {
    if (node) node.textContent = String(value);
}

function toggleHidden(node, hidden) {
    if (!node) return;
    node.classList.toggle("hidden", Boolean(hidden));
}

function setFeedback(els, text, tone = "info") {
    if (!els.feedback) return;
    setText(els.feedback, text);
    els.feedback.classList.remove("is-success", "is-error", "is-warning");
    if (tone === "success") els.feedback.classList.add("is-success");
    else if (tone === "error") els.feedback.classList.add("is-error");
    else if (tone === "warning") els.feedback.classList.add("is-warning");
    toggleHidden(els.feedback, !text);
}

// ---------------------------------------------------------------------------
// Inisialisasi halaman
// ---------------------------------------------------------------------------

export function initMinigamePage({ doc = document, bridge = { emitCef, onCef, isCefRuntime } } = {}) {
    const els = {
        modeBadge: doc.getElementById("mgModeBadge"),
        ctxBadge: doc.getElementById("mgCtxBadge"),
        title: doc.getElementById("mgTitle"),
        subtitle: doc.getElementById("mgSubtitle"),
        feedback: doc.getElementById("mgFeedback"),
        footerHint: doc.getElementById("mgFooterHint"),
        closeBtn: doc.getElementById("btnCloseMinigame"),
        actionBtn: doc.getElementById("mgActionBtn"),
        track: doc.getElementById("mgTrack"),
        needle: doc.getElementById("mgNeedle"),
        zoneGood: doc.getElementById("mgZoneGood"),
        zonePerfect: doc.getElementById("mgZonePerfect"),
        zoneGood2: doc.getElementById("mgZoneGood2"),
        timeLeft: doc.getElementById("mgTimeLeft"),
        attempts: doc.getElementById("mgAttempts"),
        resultText: doc.getElementById("mgResultText"),
        timingHint: doc.getElementById("mgTimingHint"),
        views: {
            [MINIGAME_MODES.TIMING_BAR]: doc.getElementById("viewTiming"),
            [MINIGAME_MODES.ELECTRIC_WIRE]: doc.getElementById("viewWire"),
            [MINIGAME_MODES.MIXER_BAR]: doc.getElementById("viewMixer"),
            [MINIGAME_MODES.FISHING_TENSION]: doc.getElementById("viewFishing"),
        },
        wireSlots: doc.getElementById("mgWireSlots"),
        mixerFill: doc.getElementById("mgMixerFill"),
        tensionFill: doc.getElementById("mgTensionFill"),
    };

    const state = {
        mode: MINIGAME_MODES.TIMING_BAR,
        ctxId: 0,
        running: false,
        finished: false,
        startedAt: 0,
        rafId: 0,
        attempts: 0,
        needlePos: 0,
    };

    function applyZoneLayout() {
        const cfg = TIMING_CONFIG;
        if (els.zoneGood) {
            els.zoneGood.style.left = `${cfg.goodFrom}%`;
            els.zoneGood.style.width = `${cfg.goodTo - cfg.goodFrom}%`;
        }
        if (els.zonePerfect) {
            els.zonePerfect.style.left = `${cfg.perfectFrom}%`;
            els.zonePerfect.style.width = `${cfg.perfectTo - cfg.perfectFrom}%`;
        }
        if (els.zoneGood2) {
            els.zoneGood2.style.left = `${cfg.goodFrom}%`;
            els.zoneGood2.style.width = `${cfg.goodTo - cfg.goodFrom}%`;
        }
    }

    function renderMode() {
        const label = MODE_LABELS[state.mode] || "MINIGAME";
        setText(els.modeBadge, label);
        setText(els.ctxBadge, `CTX ${state.ctxId}`);
        setText(els.title, label);
        setText(els.subtitle, MODE_SUBTITLES[state.mode] || "");
        setText(els.footerHint, "Tekan ESC untuk menutup · Hasil divalidasi ulang di sisi server");

        for (const [key, view] of Object.entries(els.views)) {
            toggleHidden(view, Number(key) !== state.mode);
        }

        const isTiming = state.mode === MINIGAME_MODES.TIMING_BAR;
        toggleHidden(els.actionBtn, !isTiming);
        if (els.actionBtn) {
            // Saat BERJALAN tombol tetap AKTIF dan berlabel aksi tekan/hentikan,
            // bukan tombol "MULAI" yang ter-disable.
            els.actionBtn.disabled = !isTiming || state.finished;
            setText(els.actionBtn, state.running ? ACTION_LABEL_RUNNING : ACTION_LABEL_IDLE);
        }
    }

    function renderNeedle(position) {
        state.needlePos = position;
        if (els.needle) {
            els.needle.style.transform = `translateX(${position * 10}px)`;
        }
        if (els.track) {
            els.track.setAttribute("aria-valuenow", String(Math.round(position)));
        }
    }

    function renderStats(elapsedMs) {
        setText(els.timeLeft, formatTimeLeft(elapsedMs));
        setText(els.attempts, state.attempts);
    }

    function stopLoop() {
        if (state.rafId) {
            if (typeof cancelAnimationFrame === "function") cancelAnimationFrame(state.rafId);
            state.rafId = 0;
        }
    }

    function tick(now) {
        if (!state.running) return;
        // `now` berasal dari requestAnimationFrame (domain performance.now()),
        // sama persis dengan `state.startedAt` yang diisi `nowMs()`.
        const elapsed = Math.max(0, now - state.startedAt);
        const position = computeNeedlePosition(elapsed);
        renderNeedle(position);
        renderStats(elapsed);

        if (elapsed >= TIMING_CONFIG.durationMs) {
            finish(false, "miss", 0);
            return;
        }

        if (typeof requestAnimationFrame === "function") {
            state.rafId = requestAnimationFrame(tick);
        }
    }

    function start() {
        if (state.mode !== MINIGAME_MODES.TIMING_BAR) return;
        if (state.running || state.finished) return;
        state.running = true;
        state.finished = false;
        state.attempts = 0;
        // WAJIB `nowMs()` (performance.now) — bukan Date.now() — agar selaras
        // dengan timestamp requestAnimationFrame di tick().
        state.startedAt = nowMs();
        setFeedback(els, "Indikator berjalan. Tekan SPACE / klik saat berada di zona emas.", "info");
        setText(els.resultText, "BERJALAN");
        renderStats(0);
        if (els.actionBtn) {
            els.actionBtn.disabled = false;
            setText(els.actionBtn, ACTION_LABEL_RUNNING);
        }
        if (typeof requestAnimationFrame === "function") {
            state.rafId = requestAnimationFrame(tick);
        }
    }

    function finish(success, quality, value) {
        if (!state.running && state.finished) return;
        state.running = false;
        state.finished = true;
        stopLoop();

        const resultLabel = success ? (quality === "perfect" ? "TEPAT" : "BERHASIL") : "GAGAL";
        setText(els.resultText, resultLabel);
        setFeedback(
            els,
            success
                ? "Waktu tepat. Hasil dikirim ke server."
                : "Terlalu jauh dari zona emas. Hasil dikirim ke server.",
            success ? "success" : "error",
        );
        if (els.actionBtn) {
            els.actionBtn.disabled = true;
            setText(els.actionBtn, ACTION_LABEL_IDLE);
        }

        bridge.emitCef("minigame:result", state.mode, state.ctxId, success ? 1 : 0, Number(value) || 0);
    }

    function press() {
        if (!state.running) return;
        state.attempts += 1;
        const verdict = evaluateTiming(state.needlePos);
        renderStats(Math.max(0, nowMs() - state.startedAt));
        finish(verdict.success, verdict.quality, state.needlePos);
    }

    function onKeyDown(event) {
        if (!event) return;
        const key = event.key;
        if (key === " " || key === "Spacebar" || key === "Enter") {
            if (event.preventDefault) event.preventDefault();
            if (state.running) press();
            else if (!state.finished) start();
        }
    }

    // Klik pada track: mulai bila belum berjalan, tekan bila sedang berjalan.
    function onTrackClick() {
        if (state.running) press();
        else if (!state.finished) start();
    }

    function onActionClick() {
        if (state.running) press();
        else if (!state.finished) start();
    }

    function closePanel() {
        bridge.emitCef("minigame:close");
    }

    function setMode(mode, ctxId) {
        const numeric = Number(mode);
        state.mode = Object.values(MINIGAME_MODES).includes(numeric)
            ? numeric
            : MINIGAME_MODES.TIMING_BAR;
        state.ctxId = Number(ctxId) || 0;
        state.running = false;
        state.finished = false;
        state.attempts = 0;
        state.startedAt = 0;
        stopLoop();
        renderMode();
        renderNeedle(0);
        renderStats(0);
        setFeedback(els, "", "info");
        setText(els.resultText, "MENUNGGU");
    }

    function buildWireSkeleton() {
        if (!els.wireSlots) return;
        while (els.wireSlots.firstChild) els.wireSlots.removeChild(els.wireSlots.firstChild);
        for (let i = 0; i < 5; i += 1) {
            const slot = doc.createElement("div");
            slot.className = "mg-wire-slot";
            slot.setAttribute("aria-hidden", "true");
            els.wireSlots.appendChild(slot);
        }
    }

    applyZoneLayout();
    buildWireSkeleton();
    renderMode();
    renderNeedle(0);
    renderStats(0);

    if (els.closeBtn) els.closeBtn.addEventListener("click", closePanel);
    // Tombol aksi utama: mulai saat idle, tekan/hentikan saat berjalan.
    if (els.actionBtn) els.actionBtn.addEventListener("click", onActionClick);
    if (els.track) els.track.addEventListener("click", onTrackClick);
    if (doc.addEventListener) doc.addEventListener("keydown", onKeyDown);

    bridge.onCef("minigame:init", (payload) => {
        if (typeof payload === "string") {
            try {
                const parsed = JSON.parse(payload);
                setMode(parsed.mode, parsed.ctxId);
                return;
            } catch {
                setMode(MINIGAME_MODES.TIMING_BAR, 0);
                return;
            }
        }
        setMode(MINIGAME_MODES.TIMING_BAR, 0);
    });

    bridge.onCef("minigame:ready", () => {
        if (!state.finished) start();
    });

    if (bridge.isCefRuntime && bridge.isCefRuntime()) {
        bridge.emitCef("minigame:ui_ready");
    }

    return { setMode, start, press, closePanel, state };
}

// Auto-boot saat dimuat sebagai modul di dalam browser CEF.
if (typeof document !== "undefined") {
    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", () => {
            initMinigamePage();
        });
    } else {
        initMinigamePage();
    }
}
