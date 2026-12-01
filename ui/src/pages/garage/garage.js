/**
 * Garage Menu — Kota Impian Roleplay (0 innerHTML, 100% XSS-safe)
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

if (typeof document !== "undefined") {
  const cef = createCefBridge();
  const titleEl = document.getElementById("garageTitle");
  const searchEl = document.getElementById("garageSearch");
  const listEl = document.getElementById("vehicleList");
  const closeBtn = document.getElementById("btnCloseGarage");

  const state = {
    garageName: "GARASI",
    vehicles: []
  };

  function render() {
    if (titleEl) titleEl.textContent = state.garageName || "GARASI";
    if (!listEl) return;
    listEl.textContent = "";

    const q = String(searchEl ? searchEl.value : "").trim().toLowerCase();
    const filtered = state.vehicles.filter((v) => {
      const hay = `${v.plate || ""} ${v.label || ""}`.toLowerCase();
      return !q || hay.includes(q);
    });

    if (filtered.length === 0) {
      const empty = document.createElement("div");
      empty.className = "empty-state";
      empty.textContent = state.vehicles.length === 0
        ? "Tidak ada kendaraan di garasi ini."
        : "Kendaraan tidak ditemukan.";
      listEl.appendChild(empty);
      return;
    }

    filtered.forEach((v) => {
      const card = document.createElement("div");
      card.className = "vehicle-card";

      const info = document.createElement("div");
      info.className = "veh-info";

      const head = document.createElement("div");
      head.className = "veh-header";
      head.textContent = `${v.plate || "-"} - ${v.label || "Kendaraan"}`;

      const stats = document.createElement("div");
      stats.className = "veh-stats";
      stats.textContent = `Fuel: ${Math.round(v.fuel ?? 100)}% - Engine: ${Math.round(v.engine ?? 100)}% - Body: ${Math.round(v.body ?? 100)}%`;

      info.appendChild(head);
      info.appendChild(stats);

      const badge = document.createElement("span");
      badge.className = "veh-badge " + (v.canStore ? "store" : "take");
      badge.textContent = v.canStore ? "Simpan" : "Keluarkan";

      card.appendChild(info);
      card.appendChild(badge);

      card.addEventListener("click", () => {
        if (v.canStore) cef.emit("garage:store", Number(v.id));
        else cef.emit("garage:take", Number(v.id));
      });

      listEl.appendChild(card);
    });
  }

  if (searchEl) searchEl.addEventListener("input", render);
  if (closeBtn) closeBtn.addEventListener("click", () => cef.emit("garage:close"));
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") cef.emit("garage:close");
  });

  cef.on("garage:state", (raw) => {
    try {
      const parsed = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (parsed && typeof parsed === "object") {
        if (parsed.garageName) state.garageName = parsed.garageName;
        if (Array.isArray(parsed.vehicles)) state.vehicles = parsed.vehicles;
        render();
      }
    } catch (_err) {
      // ignore
    }
  });

  render();
  cef.emit("garage:ui_ready");
}
