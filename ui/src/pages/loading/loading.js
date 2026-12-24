import * as cef from "../../bridge/cef-bridge.js";
import { mountMedia } from "./media.js";

export function initLoadingScreen({ doc = document, win = window, bridge = cef } = {}) {
  const get = (id) => doc.getElementById(id);
  const enter = get("enterCity"),
    music = get("bgAudio");
  let start = null,
    minimum = 90000,
    lastRequest = -Infinity;
  let ready = false,
    unlocked = false,
    pending = false,
    stopped = false;
  const now = () => win.performance.now();
  const elapsed = () => (start === null ? 0 : now() - start);
  const allowed = () => !stopped && ready && unlocked && elapsed() >= minimum && !pending;
  const media = doc.body ? mountMedia(doc, win) : null;

  function render() {
    const ms = elapsed();
    const pct = ready && unlocked && ms >= minimum ? 100 : Math.min(99, Math.floor((ms * 100) / Math.max(1, minimum)));
    const bar = get("progressBar");
    bar.value = pct;
    if (bar.style) bar.style.width = pct + "%";
    bar.setAttribute?.("aria-valuenow", String(pct));
    get("progressPct").textContent = pct + "%";
    get("statusText").textContent = pending
      ? "Membuka login…"
      : !ready || (!unlocked && ms >= minimum)
        ? "Menunggu data server…"
        : pct === 100
          ? "Kota siap"
          : "Persiapan masuk · " + Math.ceil((minimum - ms) / 1000) + " dtk";
    enter.hidden = enter.disabled = !allowed();
  }

  function tick() {
    if (stopped) return;
    if ((!ready || pending || (!unlocked && elapsed() >= minimum)) && now() - lastRequest >= 3000) {
      lastRequest = now();
      bridge.emitCef("loadingscreen:ui_ready");
    }
    render();
  }

  bridge.onCef("loadingscreen:init", (duration, serverReady, canEnter, name, count, capacity, ping) => {
    if (stopped) return;
    start ??= now();
    minimum = duration === 0 ? 0 : 90000;
    ready = serverReady === 1;
    unlocked = canEnter === 1;
    if (pending) media?.restore();
    pending = false;
    if (name) get("identity").textContent = String(name);
    if (Number.isFinite(count) && capacity > 0) get("online").textContent = count + " / " + capacity;
    if (Number.isFinite(ping)) get("ping").textContent = Math.max(0, ping) + " ms";
    render();
  });
  enter.addEventListener("click", () => {
    if (!allowed()) return;
    pending = true;
    lastRequest = now();
    render();
    const finish = () => {
      if (pending && !stopped) bridge.emitCef("loadingscreen:finished");
    };
    if (media) media.fade(finish);
    else finish();
  });
  const timer = win.setInterval(tick, 250);
  function stop() {
    if (stopped) return;
    stopped = true;
    win.clearInterval(timer);
    media?.stop();
    music.pause();
    enter.disabled = true;
  }
  win.addEventListener?.("pagehide", stop, { once: true });
  bridge.onCef("loadingscreen:stop", stop);
  tick();
}

if (typeof window !== "undefined") initLoadingScreen();
