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
    mode: "garage",
    garageName: "GARASI",
    claimFee: 0,
    vehicles: []
  };

  function render() {
    if (titleEl) {
      titleEl.textContent = state.garageName || (state.mode === "impound" ? "LOKET IMPOUND SAPD" : state.mode === "insurance" ? "ASURANSI" : "GARASI");
    }
    if (!listEl) return;
    listEl.textContent = "";

    const isInsurance = state.mode === "insurance";
    const isImpound = state.mode === "impound";
    const q = String(searchEl ? searchEl.value : "").trim().toLowerCase();
    const filtered = state.vehicles
      .filter((v) => {
        const hay = `${v.plate || ""} ${v.label || ""} ${v.garageLocation || ""} ${v.impoundReason || ""}`.toLowerCase();
        return !q || hay.includes(q);
      })
      .sort((a, b) => {
        if (isInsurance) return (b.canClaim ? 1 : 0) - (a.canClaim ? 1 : 0);
        if (isImpound) return Number(a.impoundFee || 0) - Number(b.impoundFee || 0);
        const score = (v) => (v.canStore ? 0 : v.canTake ? 1 : 2);
        return score(a) - score(b);
      });

    if (filtered.length === 0) {
      const empty = document.createElement("div");
      empty.className = "empty-state";
      if (isImpound) {
        empty.textContent = state.vehicles.length === 0
          ? "Tidak ada kendaraan Anda yang sedang disita (Impound SAPD)."
          : "Kendaraan tidak ditemukan.";
      } else if (isInsurance) {
        empty.textContent = state.vehicles.length === 0
          ? "Tidak ada kendaraan di kantor asuransi."
          : "Kendaraan tidak ditemukan.";
      } else {
        empty.textContent = state.vehicles.length === 0
          ? "Tidak ada kendaraan di garasi ini."
          : "Kendaraan tidak ditemukan.";
      }
      listEl.appendChild(empty);
      return;
    }

    filtered.forEach((v) => {
      if (isImpound) {
        const card = document.createElement("div");
        card.className = "vehicle-card insurance-card";

        const info = document.createElement("div");
        info.className = "veh-info";

        const head = document.createElement("div");
        head.className = "veh-header";
        head.textContent = `${v.plate || "-"} - ${v.label || "Kendaraan"}`;

        const fee = Number(v.impoundFee ?? 0);
        const stats = document.createElement("div");
        stats.className = "veh-stats";
        stats.textContent = `Biaya Tebus Impound: $${fee.toLocaleString("id-ID")}`;

        const reasonEl = document.createElement("div");
        reasonEl.className = "veh-location";
        reasonEl.textContent = `Alasan Sita: ${v.impoundReason || "Pelanggaran lalu lintas"}`;

        info.appendChild(head);
        info.appendChild(stats);
        info.appendChild(reasonEl);
        card.appendChild(info);

        const actions = document.createElement("div");
        actions.className = "veh-claim-actions";

        const btnCash = document.createElement("button");
        btnCash.type = "button";
        btnCash.className = "veh-badge take claim-btn";
        btnCash.textContent = "Tebus Tunai";
        btnCash.addEventListener("click", (e) => {
          e.stopPropagation();
          cef.emit("garage:impound_release", Number(v.id), "cash");
        });

        const btnBank = document.createElement("button");
        btnBank.type = "button";
        btnBank.className = "veh-badge claim-bank claim-btn";
        btnBank.textContent = "Tebus Bank";
        btnBank.addEventListener("click", (e) => {
          e.stopPropagation();
          cef.emit("garage:impound_release", Number(v.id), "bank");
        });

        actions.append(btnCash, btnBank);
        card.appendChild(actions);
        listEl.appendChild(card);
        return;
      }

      if (isInsurance) {
        const canClaim = Boolean(v.canClaim);
        const card = document.createElement("div");
        card.className = canClaim ? "vehicle-card insurance-card" : "vehicle-card disabled";

        const info = document.createElement("div");
        info.className = "veh-info";

        const head = document.createElement("div");
        head.className = "veh-header";
        head.textContent = `${v.plate || "-"} - ${v.label || "Kendaraan"}`;

        const fee = Number(v.claimFee ?? state.claimFee ?? 0);
        const slots = Number(v.insSlots ?? 0);
        const stats = document.createElement("div");
        stats.className = "veh-stats";
        stats.textContent = `Biaya Tebus: $${fee.toLocaleString("id-ID")} · Sisa Slot: ${slots}`;

        info.appendChild(head);
        info.appendChild(stats);
        card.appendChild(info);

        if (canClaim) {
          const actions = document.createElement("div");
          actions.className = "veh-claim-actions";

          const btnCash = document.createElement("button");
          btnCash.type = "button";
          btnCash.className = "veh-badge take claim-btn";
          btnCash.textContent = "Tunai";
          btnCash.addEventListener("click", (e) => {
            e.stopPropagation();
            cef.emit("garage:claim", Number(v.id), "cash");
          });

          const btnBank = document.createElement("button");
          btnBank.type = "button";
          btnBank.className = "veh-badge claim-bank claim-btn";
          btnBank.textContent = "Bank";
          btnBank.addEventListener("click", (e) => {
            e.stopPropagation();
            cef.emit("garage:claim", Number(v.id), "bank");
          });

          actions.append(btnCash, btnBank);
          card.appendChild(actions);
        } else {
          const badge = document.createElement("span");
          badge.className = "veh-badge other";
          badge.textContent = "Slot Habis";
          card.appendChild(badge);
        }

        listEl.appendChild(card);
        return;
      }

      const isOther = Boolean(v.inOtherGarage) || (!v.canStore && !v.canTake);
      const card = document.createElement("div");
      card.className = isOther ? "vehicle-card disabled" : "vehicle-card";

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

      if (isOther) {
        const loc = document.createElement("div");
        loc.className = "veh-location";
        loc.textContent = `Tersimpan di: ${v.garageLocation || "Garasi Lain"}`;
        info.appendChild(loc);
      }

      const badge = document.createElement("span");
      if (v.canStore) {
        badge.className = "veh-badge store";
        badge.textContent = "Simpan";
      } else if (v.canTake) {
        badge.className = "veh-badge take";
        badge.textContent = "Keluarkan";
      } else {
        badge.className = "veh-badge other";
        badge.textContent = "Garasi Lain";
      }

      card.appendChild(info);
      card.appendChild(badge);

      if (!isOther) {
        card.addEventListener("click", () => {
          if (v.canStore) cef.emit("garage:store", Number(v.id));
          else if (v.canTake) cef.emit("garage:take", Number(v.id));
        });
      }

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
        state.mode = parsed.mode === "impound" ? "impound" : parsed.mode === "insurance" ? "insurance" : "garage";
        if (parsed.garageName) state.garageName = parsed.garageName;
        if (typeof parsed.claimFee !== "undefined") state.claimFee = Number(parsed.claimFee) || 0;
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
