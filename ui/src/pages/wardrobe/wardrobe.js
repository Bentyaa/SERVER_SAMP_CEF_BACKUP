/**
 * Wardrobe, 14 Custom Skin 0.3.DL & Aksesoris/Toys Controller — EVOSTATE Roleplay (BROWSER_ID_WARDROBE = 1014)
 * - 100% Vanilla ES Modules, 0 innerHTML, 0 <select> native.
 */
import { mountStudio } from "./studio.js";
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const SKIN_CATALOG = Object.freeze([
  // 14 Custom Skin 0.3.DL (server/models/)
  { id: 20001, cat: "custom", label: "Polisi Taktis 0.3.DL" },
  { id: 20003, cat: "custom", label: "Gangster Kota 0.3.DL" },
  { id: 20004, cat: "custom", label: "Fashion Kustom #01" },
  { id: 20005, cat: "custom", label: "Fashion Kustom #02" },
  { id: 20006, cat: "custom", label: "Fashion Kustom #03" },
  { id: 20007, cat: "custom", label: "Fashion Kustom #05" },
  { id: 20009, cat: "custom", label: "Fashion Kustom #07" },
  { id: 20010, cat: "custom", label: "Fashion Kustom #08" },
  { id: 20011, cat: "custom", label: "Fashion Kustom #09" },
  { id: 20012, cat: "custom", label: "Fashion Kustom #10" },
  { id: 20013, cat: "custom", label: "Fashion Kustom #11" },
  { id: 20014, cat: "custom", label: "Fashion Kustom #12" },
  { id: 20015, cat: "custom", label: "Fashion Kustom #13" },
  { id: 20016, cat: "custom", label: "Fashion Kustom #14" },
  // Kasual & Street GTA SA
  { id: 299, cat: "kasual", label: "Jaket Kulit Klasik" },
  { id: 21, cat: "kasual", label: "Kasual Street Pria" },
  { id: 23, cat: "kasual", label: "Skater Hoodie" },
  { id: 29, cat: "kasual", label: "Hoodie Hitam Urban" },
  { id: 46, cat: "kasual", label: "Kemeja Putih Santai" },
  { id: 101, cat: "kasual", label: "Jaket Denim Muda" },
  { id: 170, cat: "kasual", label: "Kaos Kerah Kota" },
  { id: 250, cat: "kasual", label: "Kaos Santai Modern" },
  // Formal & Bisnis
  { id: 147, cat: "formal", label: "Jas Eksekutif" },
  { id: 186, cat: "formal", label: "Setelan Bisnis Asia" },
  { id: 187, cat: "formal", label: "Direktur Jas Abu" },
  { id: 240, cat: "formal", label: "Kemeja Dasi Rapi" },
  { id: 294, cat: "formal", label: "Jas Hitam Kacamata" },
  { id: 295, cat: "formal", label: "Setelan Pejabat" },
  // Wanita
  { id: 12, cat: "wanita", label: "Gaun Kasual Elegan" },
  { id: 40, cat: "wanita", label: "Busana Kota Modern" },
  { id: 56, cat: "wanita", label: "Kasual Muda Wanita" },
  { id: 91, cat: "wanita", label: "Formal Eksekutif Wanita" },
  { id: 141, cat: "wanita", label: "Kantor Profesional" },
  { id: 192, cat: "wanita", label: "Gaya Street Wanita" },
  { id: 211, cat: "wanita", label: "Staf Pelayanan" },
  { id: 233, cat: "wanita", label: "Jaket Santai Wanita" },
]);

export const TOY_CATALOG = Object.freeze([
  { id: 1, label: "Helm Motor Balap", bone: "Kepala" },
  { id: 2, label: "Topi Kupluk Hitam", bone: "Kepala" },
  { id: 3, label: "Topi Snapback Street", bone: "Kepala" },
  { id: 4, label: "Topi Petugas Polisi", bone: "Kepala" },
  { id: 5, label: "Kacamata Hitam Aviator", bone: "Wajah" },
  { id: 6, label: "Kacamata Gaya Klasik", bone: "Wajah" },
  { id: 7, label: "Masker Bandana Hitam", bone: "Wajah" },
  { id: 8, label: "Headset Audio Pro", bone: "Kepala" },
  { id: 9, label: "Tas Ransel Petualang", bone: "Punggung" },
  { id: 10, label: "Jam Tangan Emas", bone: "Tangan Kanan" },
  { id: 11, label: "Gitar Punggung Akustik", bone: "Punggung" },
  { id: 12, label: "Tas Ransel Sekolah", bone: "Punggung" },
]);

const SKIN_CATEGORIES = [
  { key: "custom", label: "Custom 0.3.DL (16)" },
  { key: "kasual", label: "Kasual & Street" },
  { key: "formal", label: "Formal & Bisnis" },
  { key: "wanita", label: "Wanita" },
];

export function formatUsd(amount) {
  const num = Math.trunc(Number(amount) || 0);
  return `$${Math.abs(num).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".")}`;
}

export function isValidSkinId(rawId) {
  const id = Number.parseInt(String(rawId ?? ""), 10);
  if (!Number.isInteger(id)) return false;
  if (id >= 1 && id <= 299 && id !== 74) return true;
  return SKIN_CATALOG.some(s => s.cat === "custom" && s.id === id);
}

export function renderSkinCardElement(doc, skin, { currentSkin, nearShop, ownedMode, onAction }) {
  const card = doc.createElement("div");
  const isCustom = skin.id >= 20000;
  card.className = `skin-card${isCustom ? " is-custom" : ""}${skin.id === currentSkin ? " is-current" : ""}`;
  card.setAttribute("role", "listitem");

  const tag = doc.createElement("span");
  tag.className = "skin-id-tag";
  tag.textContent = isCustom ? `0.3.DL CUSTOM · #${skin.id}` : `SKIN #${skin.id}`;

  const name = doc.createElement("span");
  name.className = "skin-name";
  name.textContent = String(skin.label || `Skin #${skin.id}`);

  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = ownedMode ? "ki-btn ki-btn--secondary ki-btn--sm" : "ki-btn ki-btn--primary ki-btn--sm";
  if (skin.id === currentSkin) {
    btn.textContent = "Sedang Dipakai";
    btn.disabled = true;
  } else if (ownedMode) {
    btn.textContent = "Pakai (Gratis)";
  } else {
    btn.textContent = nearShop ? "Beli & Pakai ($150)" : "Harus di Toko Baju";
    btn.disabled = !nearShop;
  }
  btn.addEventListener("click", () => onAction && onAction(skin));
  card.append(tag, name, btn);
  return card;
}

function initWardrobeApp() {
  const els = {
    curSkinVal: document.getElementById("curSkinVal"),
    cashVal: document.getElementById("cashVal"),
    nearShopBadge: document.getElementById("nearShopBadge"),
    toggleWeapBtn: document.getElementById("toggleWeapBtn"),
    closeBtn: document.getElementById("closeBtn"),
    feedback: document.getElementById("feedbackBanner"),
    skinCategoryPills: document.getElementById("skinCategoryPills"),
    customSkinInput: document.getElementById("customSkinInput"),
    buyCustomSkinBtn: document.getElementById("buyCustomSkinBtn"),
    skinCatalogGrid: document.getElementById("skinCatalogGrid"),
    ownedSkinsGrid: document.getElementById("ownedSkinsGrid"),
    toySlotsList: document.getElementById("toySlotsList"),
    targetSlotPills: document.getElementById("targetSlotPills"),
    toyCatalogGrid: document.getElementById("toyCatalogGrid"),
  };

  let state = { currentSkin: 299, cash: 0, nearShop: false, hideWeapons: false, ownedSkins: [], toys: [] };
  let activeCat = "custom";
  let targetSlot = 0;
  let fbTimer = null;

  const studio = mountStudio(() => state, SKIN_CATALOG);
  function showFeedback(ok, text) {
    studio.feedback(ok, text);
    if (fbTimer) clearTimeout(fbTimer);
    const msg = String(text || "").trim();
    els.feedback.textContent = msg;
    els.feedback.classList.remove("is-ok", "is-err");
    if (!msg) {
      els.feedback.classList.add("hidden");
      return;
    }
    els.feedback.classList.add(ok ? "is-ok" : "is-err");
    els.feedback.classList.remove("hidden");
    fbTimer = setTimeout(() => els.feedback.classList.add("hidden"), 4500);
  }

  function renderAll() {
    els.curSkinVal.textContent = `#${state.currentSkin}`;
    els.cashVal.textContent = formatUsd(state.cash);
    els.nearShopBadge.textContent = state.nearShop ? "Di Toko Baju · Beli Aktif" : "Mode Lemari & Fashion";
    els.nearShopBadge.className = `status-badge ${state.nearShop ? "is-ok" : "is-warn"}`;
    els.toggleWeapBtn.textContent = state.hideWeapons ? "Senjata Badan: Sembunyi" : "Senjata Badan: Tampil";
    els.buyCustomSkinBtn.disabled = !state.nearShop;

    // Category pills
    els.skinCategoryPills.replaceChildren();
    for (const c of SKIN_CATEGORIES) {
      const chip = document.createElement("button");
      chip.type = "button";
      chip.className = c.key === activeCat ? "wd-chip is-active" : "wd-chip";
      chip.textContent = c.label;
      chip.addEventListener("click", () => {
        activeCat = c.key;
        renderAll();
      });
      els.skinCategoryPills.appendChild(chip);
    }

    // Catalog grid
    els.skinCatalogGrid.replaceChildren();
    for (const s of SKIN_CATALOG.filter((x) => x.cat === activeCat && x.id !== 20001)) {
      els.skinCatalogGrid.appendChild(renderSkinCardElement(document, s, {
        currentSkin: state.currentSkin,
        nearShop: state.nearShop,
        ownedMode: false,
        onAction: (sk) => emitCef("wardrobe:buy_skin", sk.id, sk.label),
      }));
    }

    // Owned skins
    els.ownedSkinsGrid.replaceChildren();
    if (!state.ownedSkins.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Lemari masih kosong. Kunjungi Toko Baju (/gotobaju) untuk membeli pakaian pertama Anda.";
      els.ownedSkinsGrid.appendChild(emp);
    } else {
      for (const o of state.ownedSkins) {
        els.ownedSkinsGrid.appendChild(renderSkinCardElement(document, { id: o.skinId, label: o.label }, {
          currentSkin: state.currentSkin,
          nearShop: true,
          ownedMode: true,
          onAction: (sk) => emitCef("wardrobe:wear_skin", sk.id),
        }));
      }
    }

    // Toy slots (0..3)
    els.toySlotsList.replaceChildren();
    for (let s = 0; s < 4; s++) {
      const t = state.toys.find((x) => x.slot === s) || { slot: s, model: 0, attached: false, label: "" };
      const card = document.createElement("div");
      card.className = "slot-card";
      card.setAttribute("role", "listitem");
      const top = document.createElement("div");
      top.className = "slot-top";
      const nm = document.createElement("strong");
      nm.textContent = t.model > 0 ? `Slot #${s + 1} · ${t.label || `Objek ${t.model}`}` : `Slot #${s + 1} · Kosong`;
      const st = document.createElement("span");
      st.className = `status-badge ${t.model > 0 && t.attached ? "is-ok" : "is-warn"}`;
      st.textContent = t.model > 0 ? (t.attached ? "TERPASANG" : "DILEPAS") : "KOSONG";
      top.append(nm, st);

      const acts = document.createElement("div");
      acts.className = "slot-actions";
      const togB = document.createElement("button");
      togB.type = "button";
      togB.className = "mini-btn";
      togB.textContent = t.attached ? "Lepas" : "Pasang";
      togB.disabled = t.model <= 0;
      togB.addEventListener("click", () => emitCef("wardrobe:toggle_toy", s));

      const editB = document.createElement("button");
      editB.type = "button";
      editB.className = "mini-btn";
      editB.textContent = "Edit Posisi 3D";
      editB.disabled = t.model <= 0;
      editB.addEventListener("click", () => emitCef("wardrobe:edit_toy", s));

      const rmB = document.createElement("button");
      rmB.type = "button";
      rmB.className = "mini-btn is-danger";
      rmB.textContent = "Hapus";
      rmB.disabled = t.model <= 0;
      rmB.addEventListener("click", () => emitCef("wardrobe:remove_toy", s));
      acts.append(togB, editB, rmB);
      card.append(top, acts);
      els.toySlotsList.appendChild(card);
    }

    // Target slot pills
    els.targetSlotPills.replaceChildren();
    for (let s = 0; s < 4; s++) {
      const chip = document.createElement("button");
      chip.type = "button";
      chip.className = s === targetSlot ? "wd-chip is-active" : "wd-chip";
      chip.textContent = `Slot ${s + 1}`;
      chip.addEventListener("click", () => {
        targetSlot = s;
        renderAll();
      });
      els.targetSlotPills.appendChild(chip);
    }

    // Toy catalog
    els.toyCatalogGrid.replaceChildren();
    for (const item of TOY_CATALOG) {
      if (item.id === 4) continue;
      const card = document.createElement("div");
      card.className = "skin-card";
      card.setAttribute("role", "listitem");
      const tag = document.createElement("span");
      tag.className = "skin-id-tag";
      tag.textContent = `POSISI: ${item.bone.toUpperCase()}`;
      const nm = document.createElement("span");
      nm.className = "skin-name";
      nm.textContent = item.label;
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "ki-btn ki-btn--primary ki-btn--sm";
      btn.textContent = `Pasang ke Slot ${targetSlot + 1} ($250)`;
      btn.addEventListener("click", () => emitCef("wardrobe:buy_toy", item.id, targetSlot));
      card.append(tag, nm, btn);
      els.toyCatalogGrid.appendChild(card);
    }
  }

  document.querySelectorAll(".wd-tab").forEach((t) => {
    t.addEventListener("click", () => {
      const key = t.dataset.tab;
      document.querySelectorAll(".wd-tab").forEach((b) => b.classList.toggle("is-active", b === t));
      document.querySelectorAll(".wd-view").forEach((v) => v.classList.toggle("is-active", v.id === `tab-${key}`));
    });
  });

  const closeWd = () => {
    studio.close();
    emitCef("wardrobe:close");
  };
  els.closeBtn.addEventListener("click", closeWd);
  els.toggleWeapBtn.addEventListener("click", () => emitCef("wardrobe:toggle_weapons"));
  els.buyCustomSkinBtn.addEventListener("click", () => {
    const sid = Number.parseInt(els.customSkinInput.value, 10);
    if (!isValidSkinId(sid)) return showFeedback(false, "ID Skin tidak valid (1..299 kecuali 74, atau skin kustom aktif).");
    emitCef("wardrobe:buy_skin", sid, `Skin #${sid}`);
  });

  onCef("wardrobe:state", (raw) => {
    try {
      const d = JSON.parse(raw);
      if (!d) return;
      state = {
        currentSkin: Number(d.currentSkin) || 299,
        cash: Number(d.cash) || 0,
        nearShop: Boolean(d.nearShop),
        hideWeapons: Boolean(d.hideWeapons),
        ownedSkins: Array.isArray(d.ownedSkins) ? d.ownedSkins : [],
        toys: Array.isArray(d.toys) ? d.toys : [],
      };
      renderAll();
      studio.refresh();
    } catch {}
  });
  onCef("wardrobe:feedback", (ok, msg) => showFeedback(Boolean(ok), String(msg || "")));
  onCef("cef:escape_menu", closeWd);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      closeWd();
    }
  });

  emitCef("wardrobe:ui_ready");
  if (!isCefRuntime()) {
    simulateServerEvent("wardrobe:state", JSON.stringify({
      currentSkin: 20001, cash: 5000, nearShop: true, hideWeapons: false,
      ownedSkins: [{ skinId: 299, label: "Pakaian Awal" }, { skinId: 20001, label: "Polisi Taktis 0.3.DL" }],
      toys: [{ slot: 0, model: 19006, attached: true, label: "Kacamata Hitam Aviator" }],
    }));
  }
}

if (typeof document !== "undefined") {
  initWardrobeApp();
}
