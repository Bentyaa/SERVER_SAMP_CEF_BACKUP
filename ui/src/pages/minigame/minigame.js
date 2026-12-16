// ============================================================================
// Fondasi Minigame CEF (BROWSER_ID_MINIGAME = 1028) — Fase 3A & Fase 3C
// Kota Impian Roleplay — Vanilla ES Module, 0 dependensi npm.
//
// Mode yang didukung (angka HARUS sama dengan SIDEJOB_MINIGAME_MODE_*):
//   0 = timing_bar        (Fase 3A — Forklift lowering palet)
//   1 = electric_wire     (Fase 3C — Teknisi Listrik 4 pasang kabel)
//   2 = mixer_bar         (Fase 3C — Mixer Beton takaran stabil)
//   3 = fishing_tension   (Fase 3C — Nelayan ketegangan tali pancing)
//
// Standar anti-regresi proyek:
//   0 innerHTML / 0 insertAdjacentHTML, 0 <select>, 0 window.confirm,
//   0 animasi CSS infinite (indikator digerakkan requestAnimationFrame),
//   basis waktu tunggal performance.now() via nowMs().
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
    [MINIGAME_MODES.ELECTRIC_WIRE]: "Hubungkan 4 kabel terminal kiri ke warna yang sama di kanan.",
    [MINIGAME_MODES.MIXER_BAR]: "Tahan SPASI / tombol untuk menjaga adukan beton di zona target.",
    [MINIGAME_MODES.FISHING_TENSION]: "Tahan & lepas SPASI untuk menjaga ketegangan tali di zona hijau.",
});

export function nowMs() {
    if (typeof performance !== "undefined" && typeof performance.now === "function") {
        return performance.now();
    }
    return Date.now();
}

export function computeTimeLeftMs(elapsedMs, durationMs = TIMING_CONFIG.durationMs) {
    const dur = Number.isFinite(durationMs) && durationMs > 0 ? durationMs : 1;
    const elapsed = Number.isFinite(elapsedMs) ? elapsedMs : 0;
    const left = dur - elapsed;
    if (!Number.isFinite(left)) return 0;
    return left < 0 ? 0 : left > dur ? dur : left;
}

export function formatTimeLeft(elapsedMs, durationMs = TIMING_CONFIG.durationMs) {
    return `${(computeTimeLeftMs(elapsedMs, durationMs) / 1000).toFixed(1)}s`;
}

export const ACTION_LABEL_RUNNING = "TEKAN / HENTIKAN (SPACE)";
export const ACTION_LABEL_IDLE = "MULAI";

export const TIMING_CONFIG = Object.freeze({
    durationMs: 6000,
    periodMs: 1800,
    perfectFrom: 44,
    perfectTo: 56,
    goodFrom: 32,
    goodTo: 68,
    needleWidthPct: 4,
});

export const WIRE_COLORS = Object.freeze([
    { key: "red", label: "MERAH", code: "A" },
    { key: "blue", label: "BIRU", code: "B" },
    { key: "gold", label: "KUNING", code: "C" },
    { key: "green", label: "HIJAU", code: "D" },
]);

export const WIRE_CONFIG = Object.freeze({
    durationMs: 18000,
    maxErrors: 3,
});

export const MIXER_CONFIG = Object.freeze({
    durationMs: 14000,
    targetMin: 42,
    targetMax: 68,
    requiredHoldSec: 3.0,
    risePerSec: 48,
    fallPerSec: 34,
});

export const FISHING_CONFIG = Object.freeze({
    durationMs: 16000,
    safeMin: 35,
    safeMax: 72,
    snapThreshold: 96,
    reelRisePerSec: 46,
    slackFallPerSec: 28,
    catchGainPerSec: 34,
    catchLossPerSec: 12,
});

export function computeNeedlePosition(elapsedMs, periodMs = TIMING_CONFIG.periodMs) {
    const safePeriod = periodMs > 0 ? periodMs : 1;
    const phase = elapsedMs % (safePeriod * 2);
    const t = phase <= safePeriod ? phase : safePeriod * 2 - phase;
    return (t / safePeriod) * 100;
}

export function evaluateTiming(position, cfg = TIMING_CONFIG) {
    if (position >= cfg.perfectFrom && position <= cfg.perfectTo) {
        return { success: true, quality: "perfect" };
    }
    if (position >= cfg.goodFrom && position <= cfg.goodTo) {
        return { success: true, quality: "good" };
    }
    return { success: false, quality: "miss" };
}

export function createWirePuzzle(rng = Math.random) {
    const left = [...WIRE_COLORS];
    const right = [...WIRE_COLORS];
    for (let i = right.length - 1; i > 0; i -= 1) {
        const j = Math.floor(rng() * (i + 1));
        [right[i], right[j]] = [right[j], right[i]];
    }
    return { left, right };
}

export function stepMixerState(level, holdSec, holding, dtSec, cfg = MIXER_CONFIG) {
    const dt = Math.max(0, Math.min(0.2, Number(dtSec) || 0));
    const delta = (holding ? cfg.risePerSec : -cfg.fallPerSec) * dt;
    const nextLevel = Math.max(0, Math.min(100, (Number(level) || 0) + delta));
    const inZone = nextLevel >= cfg.targetMin && nextLevel <= cfg.targetMax;
    const nextHold = inZone
        ? Math.min(cfg.requiredHoldSec, (Number(holdSec) || 0) + dt)
        : Math.max(0, (Number(holdSec) || 0) - dt * 0.35);
    return { level: nextLevel, holdSec: nextHold, inZone, completed: nextHold >= cfg.requiredHoldSec };
}

export function stepFishingState(tension, progress, holding, elapsedMs, dtSec, cfg = FISHING_CONFIG) {
    const dt = Math.max(0, Math.min(0.2, Number(dtSec) || 0));
    const fishPull = Math.sin((Number(elapsedMs) || 0) / 420) * 14 + Math.cos((Number(elapsedMs) || 0) / 890) * 8;
    const control = holding ? cfg.reelRisePerSec : -cfg.slackFallPerSec;
    const nextTension = Math.max(0, Math.min(100, (Number(tension) || 0) + (control + fishPull) * dt));
    const inZone = nextTension >= cfg.safeMin && nextTension <= cfg.safeMax;
    const nextProgress = inZone
        ? Math.min(100, (Number(progress) || 0) + cfg.catchGainPerSec * dt)
        : Math.max(0, (Number(progress) || 0) - cfg.catchLossPerSec * dt);
    const snapped = nextTension >= cfg.snapThreshold;
    return { tension: nextTension, progress: nextProgress, inZone, snapped, caught: nextProgress >= 100 };
}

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
        views: {
            [MINIGAME_MODES.TIMING_BAR]: doc.getElementById("viewTiming"),
            [MINIGAME_MODES.ELECTRIC_WIRE]: doc.getElementById("viewWire"),
            [MINIGAME_MODES.MIXER_BAR]: doc.getElementById("viewMixer"),
            [MINIGAME_MODES.FISHING_TENSION]: doc.getElementById("viewFishing"),
        },
        wireSlots: doc.getElementById("mgWireSlots"),
        wireTime: doc.getElementById("mgWireTime"),
        wireMatched: doc.getElementById("mgWireMatched"),
        wireErrors: doc.getElementById("mgWireErrors"),
        mixerFill: doc.getElementById("mgMixerFill"),
        mixerTime: doc.getElementById("mgMixerTime"),
        mixerHold: doc.getElementById("mgMixerHold"),
        mixerStatus: doc.getElementById("mgMixerStatus"),
        tensionFill: doc.getElementById("mgTensionFill"),
        fishProgressFill: doc.getElementById("mgFishProgressFill"),
        fishTime: doc.getElementById("mgFishTime"),
        fishProgress: doc.getElementById("mgFishProgress"),
        fishTensionVal: doc.getElementById("mgFishTensionVal"),
    };

    const state = {
        mode: MINIGAME_MODES.TIMING_BAR,
        ctxId: 0,
        running: false,
        finished: false,
        startedAt: 0,
        lastTickAt: 0,
        rafId: 0,
        attempts: 0,
        needlePos: 0,
        holding: false,
        wireSelectedLeft: null,
        wireConnected: new Set(),
        wireErrors: 0,
        wirePuzzle: createWirePuzzle(),
        mixerLevel: 18,
        mixerHoldSec: 0,
        fishTension: 50,
        fishProgress: 0,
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

    function getActiveActionLabel() {
        if (!state.running) return ACTION_LABEL_IDLE;
        if (state.mode === MINIGAME_MODES.MIXER_BAR) return "TAHAN TUANG (SPACE)";
        if (state.mode === MINIGAME_MODES.FISHING_TENSION) return "TARIK JORAN (SPACE)";
        return ACTION_LABEL_RUNNING;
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

        const isTiming = state.mode !== MINIGAME_MODES.ELECTRIC_WIRE;
        toggleHidden(els.actionBtn, !isTiming);
        if (els.actionBtn) {
            els.actionBtn.disabled = !isTiming || state.finished;
            setText(els.actionBtn, getActiveActionLabel());
        }
    }

    function renderNeedle(position) {
        state.needlePos = position;
        if (els.needle) els.needle.style.transform = `translateX(${position * 10}px)`;
        if (els.track) els.track.setAttribute("aria-valuenow", String(Math.round(position)));
    }

    function renderWireBoard() {
        if (!els.wireSlots) return;
        els.wireSlots.replaceChildren();

        const leftCol = doc.createElement("div");
        leftCol.className = "mg-wire-col";
        const leftHdr = doc.createElement("span");
        leftHdr.className = "mg-wire-col-lbl";
        leftHdr.textContent = "TERMINAL KIRI (SUMBER)";
        leftCol.appendChild(leftHdr);

        for (const wire of state.wirePuzzle.left) {
            const btn = doc.createElement("button");
            btn.type = "button";
            const connected = state.wireConnected.has(wire.key);
            btn.className = `mg-wire-btn mg-wire-btn--${wire.key}${state.wireSelectedLeft === wire.key ? " is-selected" : ""}${connected ? " is-connected" : ""}`;
            btn.disabled = connected || state.finished;
            const lbl = doc.createElement("span");
            lbl.textContent = `${wire.code} · ${wire.label}`;
            const st = doc.createElement("span");
            st.textContent = connected ? "OK" : "○";
            btn.append(lbl, st);
            btn.addEventListener("click", () => {
                if (!state.running || state.finished || connected) return;
                state.wireSelectedLeft = wire.key;
                setFeedback(els, `Kabel ${wire.label} dipilih. Klik terminal kanan ${wire.label}.`, "info");
                renderWireBoard();
            });
            leftCol.appendChild(btn);
        }

        const rightCol = doc.createElement("div");
        rightCol.className = "mg-wire-col";
        const rightHdr = doc.createElement("span");
        rightHdr.className = "mg-wire-col-lbl";
        rightHdr.textContent = "TERMINAL KANAN (TUJUAN)";
        rightCol.appendChild(rightHdr);

        for (const wire of state.wirePuzzle.right) {
            const btn = doc.createElement("button");
            btn.type = "button";
            const connected = state.wireConnected.has(wire.key);
            btn.className = `mg-wire-btn mg-wire-btn--${wire.key}${connected ? " is-connected" : ""}`;
            btn.disabled = connected || state.finished;
            const lbl = doc.createElement("span");
            lbl.textContent = wire.label;
            const st = doc.createElement("span");
            st.textContent = connected ? "TERSAMBUNG" : "●";
            btn.append(lbl, st);
            btn.addEventListener("click", () => {
                if (!state.running || state.finished || connected) return;
                if (!state.wireSelectedLeft) {
                    setFeedback(els, "Pilih terminal kiri terlebih dahulu.", "warning");
                    return;
                }
                if (state.wireSelectedLeft === wire.key) {
                    state.wireConnected.add(wire.key);
                    state.wireSelectedLeft = null;
                    setText(els.wireMatched, `${state.wireConnected.size} / ${WIRE_COLORS.length}`);
                    setFeedback(els, `Kabel ${wire.label} tersambung rapi!`, "success");
                    renderWireBoard();
                    if (state.wireConnected.size >= WIRE_COLORS.length) {
                        const elapsed = Math.max(0, nowMs() - state.startedAt);
                        const score = Math.round((computeTimeLeftMs(elapsed, WIRE_CONFIG.durationMs) / WIRE_CONFIG.durationMs) * 100);
                        finish(true, "perfect", score);
                    }
                } else {
                    state.wireErrors += 1;
                    state.wireSelectedLeft = null;
                    setText(els.wireErrors, `${state.wireErrors} / ${WIRE_CONFIG.maxErrors}`);
                    setFeedback(els, "Korsleting! Warna kabel tidak cocok.", "error");
                    renderWireBoard();
                    if (state.wireErrors >= WIRE_CONFIG.maxErrors) {
                        finish(false, "miss", 0);
                    }
                }
            });
            rightCol.appendChild(btn);
        }

        els.wireSlots.append(leftCol, rightCol);
    }

    function renderStats(elapsedMs) {
        if (state.mode === MINIGAME_MODES.TIMING_BAR) {
            setText(els.timeLeft, formatTimeLeft(elapsedMs, TIMING_CONFIG.durationMs));
            setText(els.attempts, state.attempts);
        } else if (state.mode === MINIGAME_MODES.ELECTRIC_WIRE) {
            setText(els.wireTime, formatTimeLeft(elapsedMs, WIRE_CONFIG.durationMs));
            setText(els.wireMatched, `${state.wireConnected.size} / ${WIRE_COLORS.length}`);
            setText(els.wireErrors, `${state.wireErrors} / ${WIRE_CONFIG.maxErrors}`);
        } else if (state.mode === MINIGAME_MODES.MIXER_BAR) {
            setText(els.mixerTime, formatTimeLeft(elapsedMs, MIXER_CONFIG.durationMs));
            setText(els.mixerHold, `${state.mixerHoldSec.toFixed(1)} / ${MIXER_CONFIG.requiredHoldSec.toFixed(1)}s`);
            setText(els.mixerStatus, `${Math.round(state.mixerLevel)}%`);
            if (els.mixerFill) els.mixerFill.style.width = `${state.mixerLevel.toFixed(1)}%`;
        } else if (state.mode === MINIGAME_MODES.FISHING_TENSION) {
            setText(els.fishTime, formatTimeLeft(elapsedMs, FISHING_CONFIG.durationMs));
            setText(els.fishProgress, `${Math.round(state.fishProgress)}%`);
            setText(els.fishTensionVal, `${Math.round(state.fishTension)}%`);
            if (els.tensionFill) els.tensionFill.style.width = `${state.fishTension.toFixed(1)}%`;
            if (els.fishProgressFill) els.fishProgressFill.style.width = `${state.fishProgress.toFixed(1)}%`;
        }
    }

    function stopLoop() {
        if (state.rafId) {
            if (typeof cancelAnimationFrame === "function") cancelAnimationFrame(state.rafId);
            state.rafId = 0;
        }
    }

    function finish(success, quality, value) {
        if (!state.running && state.finished) return;
        state.running = false;
        state.finished = true;
        state.holding = false;
        stopLoop();

        const resultLabel = success ? (quality === "perfect" ? "TEPAT" : "BERHASIL") : "GAGAL";
        setText(els.resultText, resultLabel);
        setFeedback(
            els,
            success ? "Berhasil! Hasil dikirim ke server." : "Gagal menyelesaikan mini-game. Hasil dikirim ke server.",
            success ? "success" : "error",
        );
        if (els.actionBtn) {
            els.actionBtn.disabled = true;
            setText(els.actionBtn, ACTION_LABEL_IDLE);
        }
        bridge.emitCef("minigame:result", state.mode, state.ctxId, success ? 1 : 0, Number(value) || 0);
    }

    function tick(now) {
        if (!state.running) return;
        const elapsed = Math.max(0, now - state.startedAt);
        const dtSec = Math.max(0, (now - state.lastTickAt) / 1000);
        state.lastTickAt = now;

        if (state.mode === MINIGAME_MODES.TIMING_BAR) {
            renderNeedle(computeNeedlePosition(elapsed));
            renderStats(elapsed);
            if (elapsed >= TIMING_CONFIG.durationMs) {
                finish(false, "miss", 0);
                return;
            }
        } else if (state.mode === MINIGAME_MODES.ELECTRIC_WIRE) {
            renderStats(elapsed);
            if (elapsed >= WIRE_CONFIG.durationMs) {
                finish(false, "miss", 0);
                return;
            }
        } else if (state.mode === MINIGAME_MODES.MIXER_BAR) {
            const res = stepMixerState(state.mixerLevel, state.mixerHoldSec, state.holding, dtSec);
            state.mixerLevel = res.level;
            state.mixerHoldSec = res.holdSec;
            renderStats(elapsed);
            if (res.completed) {
                const score = Math.round((computeTimeLeftMs(elapsed, MIXER_CONFIG.durationMs) / MIXER_CONFIG.durationMs) * 100);
                finish(true, "perfect", score);
                return;
            }
            if (elapsed >= MIXER_CONFIG.durationMs) {
                finish(false, "miss", 0);
                return;
            }
        } else if (state.mode === MINIGAME_MODES.FISHING_TENSION) {
            const res = stepFishingState(state.fishTension, state.fishProgress, state.holding, elapsed, dtSec);
            state.fishTension = res.tension;
            state.fishProgress = res.progress;
            renderStats(elapsed);
            if (res.snapped) {
                finish(false, "miss", 0);
                return;
            }
            if (res.caught) {
                const qualityScore = Math.min(100, Math.max(60, Math.round(70 + (computeTimeLeftMs(elapsed, FISHING_CONFIG.durationMs) / FISHING_CONFIG.durationMs) * 30)));
                finish(true, "perfect", qualityScore);
                return;
            }
            if (elapsed >= FISHING_CONFIG.durationMs) {
                finish(false, "miss", 0);
                return;
            }
        }

        if (typeof requestAnimationFrame === "function") {
            state.rafId = requestAnimationFrame(tick);
        }
    }

    function start() {
        if (state.running || state.finished) return;
        state.running = true;
        state.finished = false;
        state.attempts = 0;
        state.holding = false;
        state.startedAt = nowMs();
        state.lastTickAt = state.startedAt;
        state.wireSelectedLeft = null;
        state.wireConnected = new Set();
        state.wireErrors = 0;
        state.wirePuzzle = createWirePuzzle();
        state.mixerLevel = 18;
        state.mixerHoldSec = 0;
        state.fishTension = 50;
        state.fishProgress = 0;

        if (state.mode === MINIGAME_MODES.ELECTRIC_WIRE) {
            renderWireBoard();
            setFeedback(els, "Hubungkan 4 kabel sesuai warna sebelum waktu habis.", "info");
        } else if (state.mode === MINIGAME_MODES.MIXER_BAR) {
            setFeedback(els, "Tahan SPASI / tombol agar adukan beton stabil di zona target.", "info");
        } else if (state.mode === MINIGAME_MODES.FISHING_TENSION) {
            setFeedback(els, "Tahan & lepas SPASI untuk menarik ikan di zona hijau!", "info");
        } else {
            setFeedback(els, "Indikator berjalan. Tekan SPACE / klik saat berada di zona emas.", "info");
        }

        setText(els.resultText, "BERJALAN");
        renderMode();
        if (els.actionBtn && state.mode === MINIGAME_MODES.TIMING_BAR) {
            els.actionBtn.disabled = false;
            setText(els.actionBtn, ACTION_LABEL_RUNNING);
        }
        renderStats(0);

        if (typeof requestAnimationFrame === "function") {
            state.rafId = requestAnimationFrame(tick);
        }
    }

    function press() {
        if (!state.running || state.mode !== MINIGAME_MODES.TIMING_BAR) return;
        state.attempts += 1;
        const verdict = evaluateTiming(state.needlePos);
        renderStats(Math.max(0, nowMs() - state.startedAt));
        finish(verdict.success, verdict.quality, state.needlePos);
    }

    function closePanel() {
        state.running = false;
        state.holding = false;
        stopLoop();
        bridge.emitCef("minigame:close");
    }

    function onKeyDown(event) {
        if (!event) return;
        const key = event.key;
        if (key === "Escape") {
            if (event.preventDefault) event.preventDefault();
            closePanel();
            return;
        }
        if (key === " " || key === "Spacebar" || key === "Enter") {
            if (event.preventDefault) event.preventDefault();
            if (state.mode === MINIGAME_MODES.MIXER_BAR || state.mode === MINIGAME_MODES.FISHING_TENSION) {
                if (!state.running && !state.finished) start();
                state.holding = true;
            } else if (state.mode === MINIGAME_MODES.TIMING_BAR) {
                if (state.running) press();
                else if (!state.finished) start();
            }
        }
    }

    function onKeyUp(event) {
        if (!event) return;
        const key = event.key;
        if (key === " " || key === "Spacebar" || key === "Enter") {
            state.holding = false;
        }
    }

    function onTrackClick() {
        if (state.mode !== MINIGAME_MODES.TIMING_BAR) return;
        if (state.running) press();
        else if (!state.finished) start();
    }

    function onActionClick() {
        if (state.mode === MINIGAME_MODES.TIMING_BAR) {
            if (state.running) press();
            else if (!state.finished) start();
        } else if (!state.running && !state.finished) {
            start();
        }
    }

    function setMode(mode, ctxId) {
        const numeric = Number(mode);
        state.mode = Object.values(MINIGAME_MODES).includes(numeric)
            ? numeric
            : MINIGAME_MODES.TIMING_BAR;
        state.ctxId = Number(ctxId) || 0;
        state.running = false;
        state.finished = false;
        state.holding = false;
        state.attempts = 0;
        state.startedAt = 0;
        state.wireSelectedLeft = null;
        state.wireConnected = new Set();
        state.wireErrors = 0;
        state.wirePuzzle = createWirePuzzle();
        state.mixerLevel = 18;
        state.mixerHoldSec = 0;
        state.fishTension = 50;
        state.fishProgress = 0;
        stopLoop();
        renderMode();
        if (state.mode === MINIGAME_MODES.ELECTRIC_WIRE) renderWireBoard();
        renderNeedle(0);
        renderStats(0);
        setFeedback(els, "", "info");
        setText(els.resultText, "MENUNGGU");
    }

    applyZoneLayout();
    renderWireBoard();
    renderMode();
    renderNeedle(0);
    renderStats(0);

    if (els.closeBtn) els.closeBtn.addEventListener("click", closePanel);
    if (els.actionBtn) {
        els.actionBtn.addEventListener("click", onActionClick);
        els.actionBtn.addEventListener("pointerdown", () => {
            if (state.mode === MINIGAME_MODES.MIXER_BAR || state.mode === MINIGAME_MODES.FISHING_TENSION) {
                if (!state.running && !state.finished) start();
                state.holding = true;
            }
        });
        els.actionBtn.addEventListener("pointerup", () => { state.holding = false; });
        els.actionBtn.addEventListener("pointerleave", () => { state.holding = false; });
    }
    if (els.track) els.track.addEventListener("click", onTrackClick);
    if (doc.addEventListener) {
        doc.addEventListener("keydown", onKeyDown);
        doc.addEventListener("keyup", onKeyUp);
    }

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

if (typeof document !== "undefined") {
    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", () => {
            initMinigamePage();
        });
    } else {
        initMinigamePage();
    }
}
