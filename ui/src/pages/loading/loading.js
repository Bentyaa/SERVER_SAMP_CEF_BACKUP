import * as cef from "../../bridge/cef-bridge.js";

const info = {
  updates: "Voice kini tersedia di Pause → Settings.\nTahan ALT dengan tangan kosong, bidik target, lalu klik kanan.",
  rules: "Tetap dalam karakter selama bermain.\nJangan gunakan informasi dari luar permainan untuk keuntungan karakter.",
  keybinds: "ALT + RMB    Interaksi\nM    Ponsel\nF2    Tas atau glovebox\nF3    Emote\nT    Chat\nB / Z    Bicara lokal\nN    Bicara di radio\nEsc    Pause",
  credits: "EVOSTATE ROLEPLAY\nKomunitas dan tim pengembang EVOSTATE\nMusik · Astaga Bercanda",
};
const tips = [
  "Tahan ALT untuk membidik, klik kanan untuk fokus, lalu klik kiri untuk memilih.",
  "Tekan F2 untuk membuka tas atau glovebox kendaraan.",
  "Atur jarak bicara di Pause → Settings → Voice.",
  "Tekan M untuk membuka ponsel.",
];

export function initLoadingScreen({ doc = document, win = window, bridge = cef } = {}) {
  const get = id => doc.getElementById(id);
  const enter = get("enterCity");
  const music = get("bgAudio");
  const tabs = doc.querySelectorAll("[data-tab]");
  for (const tab of tabs) {
    tab.addEventListener("click", () => {
      const open = tab.getAttribute("aria-expanded") !== "true";
      for (const item of tabs) item.setAttribute("aria-expanded", String(open && item === tab));
      get("tabBody").textContent = info[tab.dataset.tab];
      get("tabBody").hidden = !open;
    });
  }

  const volume = () => { music.volume = Number(get("volume").value) / 100; };
  volume();
  get("volume").addEventListener("input", volume);
  const play = () => music.play().catch(() => { get("play").textContent = "▶"; });
  get("play").addEventListener("click", () => music.paused ? play() : music.pause());
  music.addEventListener("play", () => { get("play").textContent = "Ⅱ"; });
  music.addEventListener("pause", () => { get("play").textContent = "▶"; });
  music.addEventListener("error", () => { get("title").textContent = "Musik tidak tersedia"; });

  let start = null;
  let minimum = 90000;
  let ready = false;
  let unlocked = false;
  let pending = false;
  let lastRequest = -Infinity;
  const now = () => win.performance.now();
  const elapsed = () => start === null ? 0 : now() - start;
  const allowed = () => ready && unlocked && elapsed() >= minimum && !pending;

  function render() {
    const ms = elapsed();
    const pct = ready && unlocked && ms >= minimum ? 100 : Math.min(99, Math.floor(ms * 100 / Math.max(1, minimum)));
    get("progressBar").value = pct;
    get("progressPct").textContent = pct + "%";
    get("statusText").textContent = pending ? "Membuka login…"
      : !ready || (!unlocked && ms >= minimum) ? "Menunggu data server…"
      : pct === 100 ? "Kota siap" : "Persiapan masuk · " + Math.ceil((minimum - ms) / 1000) + " dtk";
    get("tip").textContent = tips[Math.floor(ms / 9000) % tips.length];
    enter.hidden = enter.disabled = !allowed();
  }

  function tick() {
    if ((!ready || pending || (!unlocked && elapsed() >= minimum)) && now() - lastRequest >= 3000) {
      lastRequest = now();
      bridge.emitCef("loadingscreen:ui_ready");
    }
    render();
  }

  bridge.onCef("loadingscreen:init", (duration, serverReady, canEnter) => {
    start ??= now();
    minimum = duration === 0 ? 0 : 90000;
    ready = serverReady === 1;
    unlocked = canEnter === 1;
    pending = false;
    render();
  });
  enter.addEventListener("click", () => {
    if (!allowed()) return;
    pending = true;
    lastRequest = now();
    render();
    bridge.emitCef("loadingscreen:finished");
  });
  const timer = win.setInterval(tick, 250);
  bridge.onCef("loadingscreen:stop", () => {
    win.clearInterval(timer);
    music.pause();
  });
  tick();
  play();
}

// Tunggu halaman dan aset visual lokal. Audio opsional tidak mengunci login.
if (typeof window !== "undefined") {
  window.addEventListener("load", () => initLoadingScreen(), { once: true });
}
