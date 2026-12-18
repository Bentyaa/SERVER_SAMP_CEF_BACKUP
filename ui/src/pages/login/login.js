import * as cef from "../../bridge/cef-bridge.js";

export function initDiscord(doc, win, bridge = cef) {
  function showInstructions() {
    doc.getElementById("headline").textContent = "Masuk lewat Launcher";
    doc.getElementById("message").textContent = "Sesi tidak tersedia, kedaluwarsa, atau akses ditolak.";
    doc.getElementById("instructions").hidden = false;
  }
  bridge.onCef("auth:failed", showInstructions);
  win.setTimeout(showInstructions, 18000);
  bridge.emitCef("auth:ui_ready");
}

if (typeof document !== "undefined") initDiscord(document, window);
