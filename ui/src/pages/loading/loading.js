/**
 * Loading Screen Controller — Diadaptasi dari Asyrafi Community
 * Kredit asli: Asyrafi Community (github.com/asyrafi-dev)
 * Tanpa audio/CDN eksternal, 100% textContent aman, terhubung ke cef-bridge.js.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

const playerNameEl = document.getElementById("playerName");
const serverAddrEl = document.getElementById("serverAddrBadge");
const welcomePhraseEl = document.getElementById("welcomePhrase");
const statusTextEl = document.getElementById("statusText");
const progressPctEl = document.getElementById("progressPct");
const progressFillEl = document.getElementById("progressFill");
const mockBannerEl = document.getElementById("mockBanner");

const PHRASES = [
  "Mulai petualangan baru Anda di kota.",
  "Menyiapkan data karakter dan lingkungan kota.",
  "Selamat datang di dunia Roleplay Indonesia.",
  "Gunakan /tas untuk membuka inventory dan /hudsettings untuk mengatur HUD.",
];

const STATUS_LABELS = [
  "MENGHUBUNGKAN KE SERVER",
  "MENYIAPKAN ASET ANTARMUKA",
  "MEMUAT DATA KARAKTER",
  "HAMPIR SIAP MASUK KOTA",
];

let progressTimer = null;
let statusIndex = 0;

function setProgress(pct) {
  const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
  progressFillEl.style.width = `${clamped}%`;
  progressPctEl.textContent = `${clamped}%`;
}

function runDuration(durationMs) {
  const total = Math.max(300, Number(durationMs) || 3500);
  const startedAt = Date.now();
  if (progressTimer) clearInterval(progressTimer);
  setProgress(0);

  progressTimer = setInterval(() => {
    const elapsed = Date.now() - startedAt;
    const pct = Math.min(100, (elapsed / total) * 100);
    setProgress(pct);
    if (elapsed >= total) {
      clearInterval(progressTimer);
      progressTimer = null;
      setProgress(100);
      statusTextEl.textContent = "SIAP — MEMBUKA LAYAR MASUK";
    }
  }, 60);
}

// Acak kalimat sambutan menggunakan textContent (aman dari XSS)
welcomePhraseEl.textContent = PHRASES[Math.floor(Math.random() * PHRASES.length)];

// Rotasi teks status loading
setInterval(() => {
  if (progressPctEl.textContent === "100%") return;
  statusIndex = (statusIndex + 1) % STATUS_LABELS.length;
  statusTextEl.textContent = STATUS_LABELS[statusIndex];
}, 1200);

// Listener event Pawn -> JS (kontrak Asyrafi Loading Screen)
onCef("loadingscreen:init", (name, serverAddress) => {
  if (name) playerNameEl.textContent = String(name);
  if (serverAddress) serverAddrEl.textContent = String(serverAddress);
});

onCef("loadingscreen:progress", (pct) => {
  if (progressTimer) {
    clearInterval(progressTimer);
    progressTimer = null;
  }
  setProgress(pct);
});

onCef("loadingscreen:duration", (ms) => {
  runDuration(ms);
});

if (!isCefRuntime()) {
  mockBannerEl.classList.remove("hidden");
  simulateServerEvent("loadingscreen:init", "Budi_Santoso", "127.0.0.1:7777");
  simulateServerEvent("loadingscreen:duration", 3500);
} else {
  emitCef("loadingscreen:ui_ready");
}
