/**
 * Inventory & Storage UI Controller — Kota Impian Roleplay (Irisan 2 / M2b)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent)
 * - Katalog dinamis dari server (`inv:catalog`), berat akumulatif, pindah/pisah/tukar slot,
 *   daftar item di sekitar (`inv:nearby_drops` -> `inv:pickup`), dan loker terpadu (`inv:storage_sync`).
 * - Seluruh ID elemen M1 dipertahankan utuh.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const MAX_SLOTS = 20;
export const DEFAULT_MAX_WEIGHT_GRAM = 20000;

// Whitelist eksplisit seluruh 8 ikon terverifikasi di ./images/ (key tanpa ekstensi agar build.mjs hanya memindai path aktual)
export const ICON_URL_MAP = Object.freeze({
  water: "./images/water.png",
  burger: "./images/burger.png",
  medikit: "./images/medikit.png",
  armour: "./images/armour.png",
  sprunk: "./images/sprunk.png",
  burger_chicken: "./images/burger_chicken.png",
  bandage: "./images/bandage.png",
  advancedkit: "./images/advancedkit.png",
});

// Fallback katalog sementara sebelum `inv:catalog` tiba dari DB
const DEFAULT_CATALOG = {
  1: { id: 1, code: "water_bottle", name: "Air Mineral", category: "consumable", maxStack: 10, weightGram: 250, iconFile: "water", desc: "Menyegarkan dahaga (+5 HP, +35 Haus, -5 Stres).", droppable: true, storable: true },
  2: { id: 2, code: "fried_rice", name: "Nasi Goreng", category: "consumable", maxStack: 10, weightGram: 350, iconFile: "burger", desc: "Makanan hangat mengenyangkan (+10 HP, +40 Lapar, -5 Stres).", droppable: true, storable: true },
  3: { id: 3, code: "medkit", name: "Kotak P3K", category: "medical", maxStack: 5, weightGram: 600, iconFile: "medikit", desc: "Memulihkan luka berat (+50 HP).", droppable: true, storable: true },
  4: { id: 4, code: "kevlar_vest", name: "Rompi Anti Peluru", category: "armor", maxStack: 2, weightGram: 2500, iconFile: "armour", desc: "Menambah pelindung tubuh (+50 Armor).", droppable: true, storable: true },
  5: { id: 5, code: "sprunk_can", name: "Minuman Soda Sprunk", category: "consumable", maxStack: 10, weightGram: 330, iconFile: "sprunk", desc: "Minuman kaleng dingin (+5 HP, +45 Haus, -5 Stres).", droppable: true, storable: true },
  6: { id: 6, code: "chicken_burger", name: "Burger Ayam", category: "consumable", maxStack: 10, weightGram: 300, iconFile: "burger_chicken", desc: "Burger renyah cepat saji (+12 HP, +45 Lapar, -5 Stres).", droppable: true, storable: true },
  7: { id: 7, code: "bandage", name: "Perban Medis", category: "medical", maxStack: 10, weightGram: 150, iconFile: "bandage", desc: "Pertolongan pertama luka ringan (+20 HP).", droppable: true, storable: true },
  8: { id: 8, code: "repair_kit", name: "Kotak Perkakas", category: "tool", maxStack: 3, weightGram: 1500, iconFile: "advancedkit", desc: "Peralatan perbaikan dasar kendaraan.", droppable: true, storable: true },
};

export function resolveIconPath(iconFile) {
  const raw = String(iconFile || "").trim().toLowerCase();
  if (!raw || /[\\/:]|\.\./.test(raw)) {
    return "";
  }
  const stem = raw.endsWith(".png") ? raw.slice(0, -4) : raw;
  if (!Object.prototype.hasOwnProperty.call(ICON_URL_MAP, stem)) {
    return "";
  }
  return ICON_URL_MAP[stem];
}

export function formatWeightKg(grams) {
  const safe = Math.max(0, Number(grams) || 0);
  return `${(safe / 1000).toFixed(2).replace(".", ",")} kg`;
}

// Format dari Pawn: "id~code~name~category~maxStack~weightGram~iconFile~desc~droppable~storable|..."
export function parseCatalogPayload(serialized) {
  const map = new Map();
  if (!serialized || typeof serialized !== "string") return map;
  for (const raw of serialized.split("|").filter(Boolean)) {
    const parts = raw.split("~");
    if (parts.length < 8) continue;
    const id = Number(parts[0]);
    const maxStack = Number(parts[4]);
    const weightGram = Number(parts[5]);
    if (!Number.isInteger(id) || id <= 0) continue;
    map.set(id, {
      id,
      code: String(parts[1] || ""),
      name: String(parts[2] || "Item"),
      category: String(parts[3] || "misc"),
      maxStack: Number.isInteger(maxStack) && maxStack > 0 ? maxStack : 1,
      weightGram: Number.isInteger(weightGram) && weightGram >= 0 ? weightGram : 0,
      iconFile: String(parts[6] || ""),
      desc: String(parts[7] || ""),
      droppable: parts.length > 8 ? parts[8] !== "0" : true,
      storable: parts.length > 9 ? parts[9] !== "0" : true,
    });
  }
  return map;
}

// Format dari Pawn: "slot:itemId:nama:qty|..."
export function parseInventoryPayload(serialized, maxSlots = MAX_SLOTS) {
  const map = new Map();
  if (!serialized || typeof serialized !== "string") return map;
  for (const entry of serialized.split("|").filter(Boolean)) {
    const parts = entry.split(":");
    if (parts.length < 4) continue;
    const slot = Number(parts[0]);
    const itemId = Number(parts[1]);
    const qty = Number(parts[parts.length - 1]);
    const name = parts.slice(2, -1).join(":");
    if (Number.isInteger(slot) && slot >= 0 && slot < maxSlots && Number.isInteger(itemId) && itemId > 0 && Number.isInteger(qty) && qty > 0) {
      map.set(slot, { slot, itemId, name: name || "Item", qty });
    }
  }
  return map;
}

// Format dari Pawn: "dropId~itemId~qty~distCm|..."
export function parseNearbyDropsPayload(serialized) {
  const list = [];
  if (!serialized || typeof serialized !== "string") return list;
  for (const entry of serialized.split("|").filter(Boolean)) {
    const [dropIdStr, itemIdStr, qtyStr, distCmStr] = entry.split("~");
    const dropId = Number(dropIdStr);
    const itemId = Number(itemIdStr);
    const qty = Number(qtyStr);
    const distCm = Number(distCmStr);
    if (Number.isInteger(dropId) && dropId > 0 && Number.isInteger(itemId) && itemId > 0 && Number.isInteger(qty) && qty > 0) {
      list.push({
        dropId,
        itemId,
        qty,
        distMeters: Number.isFinite(distCm) && distCm >= 0 ? distCm / 100 : 0,
      });
    }
  }
  return list;
}

function initInventoryApp() {
  const gridEl = document.getElementById("grid");
  const hotbarEl = document.getElementById("hotbar");
  const slotSummaryEl = document.getElementById("slotSummary");
  const weightSummaryEl = document.getElementById("weightSummary");
  const previewIconEl = document.getElementById("previewIcon");
  const previewPlaceholderEl = document.getElementById("previewPlaceholder");
  const selectedNameEl = document.getElementById("selectedName");
  const selectedMetaEl = document.getElementById("selectedMeta");
  const qtyInputEl = document.getElementById("qtyInput");
  const useBtn = document.getElementById("useBtn");
  const moveModeBtn = document.getElementById("moveModeBtn");
  const dropBtn = document.getElementById("dropBtn");
  const storageDepositBtn = document.getElementById("storageDepositBtn");
  const closeBtn = document.getElementById("closeBtn");
  const feedbackEl = document.getElementById("feedback");
  const mockBannerEl = document.getElementById("mockBanner");
  const moveHintBadge = document.getElementById("moveHintBadge");
  const tabMainBtn = document.getElementById("tabMainBtn");
  const tabStorageBtn = document.getElementById("tabStorageBtn");
  const detailTabPanel = document.getElementById("detailTabPanel");
  const storagePanel = document.getElementById("storagePanel");
  const storageLabelEl = document.getElementById("storageLabel");
  const storageWeightSummaryEl = document.getElementById("storageWeightSummary");
  const storageGridEl = document.getElementById("storageGrid");
  const storageWithdrawBtn = document.getElementById("storageWithdrawBtn");
  const nearbyListEl = document.getElementById("nearbyList");

  let catalog = new Map(Object.entries(DEFAULT_CATALOG).map(([k, v]) => [Number(k), v]));
  let itemsBySlot = new Map();
  let nearbyDrops = [];
  let selectedSlot = -1;
  let moveSourceSlot = -1;
  let curWeightGram = 0;
  let maxWeightGram = DEFAULT_MAX_WEIGHT_GRAM;
  let isBusy = false;

  // State Storage / Loker
  let activeStorageId = 0;
  let storageMaxSlots = 20;
  let storageCurWeight = 0;
  let storageMaxWeight = 50000;
  let storageItemsBySlot = new Map();
  let selectedStorageSlot = -1;
  let activeSideTab = "main";

  function getCatalogDef(itemId) {
    return catalog.get(itemId) || DEFAULT_CATALOG[itemId] || null;
  }

  function getIconForItem(itemId) {
    const def = getCatalogDef(itemId);
    return def ? resolveIconPath(def.iconFile) : "";
  }

  function showFeedback(ok, text) {
    const msg = String(text || "");
    feedbackEl.textContent = msg;
    feedbackEl.classList.remove("is-success", "is-error");
    if (!msg) {
      feedbackEl.classList.add("hidden");
      return;
    }
    feedbackEl.classList.add(ok ? "is-success" : "is-error");
    feedbackEl.classList.remove("hidden");
  }

  function setSideTab(tab) {
    activeSideTab = tab === "storage" && activeStorageId > 0 ? "storage" : "main";
    const isSt = activeSideTab === "storage";
    tabMainBtn.classList.toggle("is-active", !isSt);
    tabMainBtn.setAttribute("aria-selected", String(!isSt));
    tabStorageBtn.classList.toggle("is-active", isSt);
    tabStorageBtn.setAttribute("aria-selected", String(isSt));
    detailTabPanel.classList.toggle("hidden", isSt);
    storagePanel.classList.toggle("hidden", !isSt);
  }

  function calcFallbackWeight() {
    let total = 0;
    for (const item of itemsBySlot.values()) {
      const def = getCatalogDef(item.itemId);
      if (def) total += item.qty * def.weightGram;
    }
    return total;
  }

  function renderHotbar() {
    hotbarEl.replaceChildren();
    for (let i = 0; i < 5; i += 1) {
      const item = itemsBySlot.get(i);
      const pill = document.createElement("div");
      pill.className = "hotbar-pill";

      const num = document.createElement("span");
      num.textContent = `[${i + 1}]`;
      pill.appendChild(num);

      if (item) {
        const iconPath = getIconForItem(item.itemId);
        if (iconPath) {
          const img = document.createElement("img");
          img.src = iconPath;
          img.alt = item.name;
          pill.appendChild(img);
        }
        const label = document.createElement("strong");
        label.textContent = `${item.name} (${item.qty})`;
        pill.appendChild(label);
      } else {
        const empty = document.createElement("span");
        empty.textContent = "Kosong";
        pill.appendChild(empty);
      }

      hotbarEl.appendChild(pill);
    }
  }

  function renderNearbyDrops() {
    nearbyListEl.replaceChildren();
    if (nearbyDrops.length === 0) {
      const empty = document.createElement("div");
      empty.className = "nearby-empty";
      empty.textContent = "Tidak ada item jatuh di sekitar.";
      nearbyListEl.appendChild(empty);
      return;
    }

    for (const drop of nearbyDrops) {
      const def = getCatalogDef(drop.itemId);
      const name = def ? def.name : `Item #${drop.itemId}`;
      const row = document.createElement("div");
      row.className = "nearby-row";

      const info = document.createElement("span");
      info.className = "nearby-info";
      info.textContent = `${name} x${drop.qty} (${drop.distMeters.toFixed(1)}m)`;

      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "ki-btn ki-btn--primary ki-btn--sm";
      btn.textContent = "Ambil";
      btn.disabled = isBusy;
      btn.addEventListener("click", () => {
        if (isBusy) return;
        isBusy = true;
        emitCef("inv:pickup", drop.dropId);
        render();
      });

      row.append(info, btn);
      nearbyListEl.appendChild(row);
    }
  }

  function renderStorageGrid() {
    storageGridEl.replaceChildren();
    storageWeightSummaryEl.textContent = `Berat Loker: ${formatWeightKg(storageCurWeight)} / ${formatWeightKg(storageMaxWeight)}`;

    for (let s = 0; s < storageMaxSlots; s += 1) {
      const item = storageItemsBySlot.get(s);
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = `slot${item ? "" : " empty"}${selectedStorageSlot === s ? " selected" : ""}`;

      const top = document.createElement("div");
      top.className = "slot-top";
      const numSpan = document.createElement("span");
      numSpan.className = "slot-num";
      numSpan.textContent = String(s + 1);
      const qtySpan = document.createElement("span");
      qtySpan.className = "slot-qty";
      qtySpan.textContent = item ? `x${item.qty}` : "";
      top.append(numSpan, qtySpan);
      btn.appendChild(top);

      if (item) {
        const iconPath = getIconForItem(item.itemId);
        if (iconPath) {
          const img = document.createElement("img");
          img.className = "slot-img";
          img.src = iconPath;
          img.alt = item.name;
          btn.appendChild(img);
        }
        const label = document.createElement("div");
        label.className = "slot-label";
        label.textContent = item.name;
        btn.appendChild(label);

        btn.addEventListener("click", () => {
          selectedStorageSlot = s;
          render();
        });
      } else {
        btn.disabled = true;
      }

      storageGridEl.appendChild(btn);
    }

    const chosenSt = storageItemsBySlot.get(selectedStorageSlot);
    storageWithdrawBtn.disabled = isBusy || !chosenSt;
  }

  function renderSelection() {
    const current = itemsBySlot.get(selectedSlot);
    if (!current) {
      selectedSlot = -1;
      moveSourceSlot = -1;
      previewIconEl.classList.add("hidden");
      previewPlaceholderEl.classList.remove("hidden");
      selectedNameEl.textContent = "Belum Ada Item";
      selectedMetaEl.textContent = "Pilih salah satu slot di kiri untuk melihat detail & aksi.";
      qtyInputEl.value = "1";
      qtyInputEl.max = "1";
      useBtn.disabled = true;
      moveModeBtn.disabled = true;
      dropBtn.disabled = true;
      storageDepositBtn.disabled = true;
      moveHintBadge.classList.add("hidden");
      return;
    }

    const def = getCatalogDef(current.itemId);
    const iconPath = getIconForItem(current.itemId);
    if (iconPath) {
      previewIconEl.src = iconPath;
      previewIconEl.alt = current.name;
      previewIconEl.classList.remove("hidden");
      previewPlaceholderEl.classList.add("hidden");
    } else {
      previewIconEl.classList.add("hidden");
      previewPlaceholderEl.classList.remove("hidden");
    }

    const unitWeight = def ? def.weightGram : 0;
    const desc = def && def.desc ? def.desc : "Item penyimpanan karakter.";
    selectedNameEl.textContent = current.name;
    selectedMetaEl.textContent = `Slot #${current.slot + 1} • x${current.qty} (${unitWeight * current.qty}g). ${desc}`;

    qtyInputEl.max = String(current.qty);
    if (Number(qtyInputEl.value) > current.qty || Number(qtyInputEl.value) < 1) {
      qtyInputEl.value = "1";
    }

    useBtn.disabled = isBusy;
    moveModeBtn.disabled = isBusy;
    moveModeBtn.textContent = moveSourceSlot === selectedSlot ? "Batal Pindah" : "Pindah / Pisah";
    dropBtn.disabled = isBusy || (def ? !def.droppable : false);

    const hasStorage = activeStorageId > 0;
    storageDepositBtn.classList.toggle("hidden", !hasStorage);
    storageDepositBtn.disabled = isBusy || !hasStorage || (def ? !def.storable : false);
    moveHintBadge.classList.toggle("hidden", moveSourceSlot < 0);
  }

  function sendMove(srcSlot, dstSlot, amount) {
    if (isBusy || srcSlot === dstSlot || srcSlot < 0 || dstSlot < 0) return;
    isBusy = true;
    moveSourceSlot = -1;
    emitCef("inv:move", srcSlot, dstSlot, amount);
    render();
  }

  function render() {
    gridEl.replaceChildren();
    slotSummaryEl.textContent = `${itemsBySlot.size} / ${MAX_SLOTS} slot terisi`;
    weightSummaryEl.textContent = `Berat: ${formatWeightKg(curWeightGram)} / ${formatWeightKg(maxWeightGram)}`;

    for (let i = 0; i < MAX_SLOTS; i += 1) {
      const item = itemsBySlot.get(i);
      const isMoveMode = moveSourceSlot >= 0 && moveSourceSlot !== i;
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = `slot${item ? "" : " empty"}${selectedSlot === i ? " selected" : ""}${isMoveMode ? " move-target" : ""}`;
      btn.draggable = Boolean(item) && !isBusy;

      const top = document.createElement("div");
      top.className = "slot-top";
      const numSpan = document.createElement("span");
      numSpan.className = "slot-num";
      numSpan.textContent = String(i + 1);
      const qtySpan = document.createElement("span");
      qtySpan.className = "slot-qty";
      qtySpan.textContent = item ? `x${item.qty}` : "";
      top.append(numSpan, qtySpan);
      btn.appendChild(top);

      if (item) {
        const iconPath = getIconForItem(item.itemId);
        if (iconPath) {
          const img = document.createElement("img");
          img.className = "slot-img";
          img.src = iconPath;
          img.alt = item.name;
          btn.appendChild(img);
        }

        const label = document.createElement("div");
        label.className = "slot-label";
        label.textContent = item.name;
        btn.appendChild(label);

        btn.addEventListener("dragstart", (ev) => {
          if (ev.dataTransfer) {
            ev.dataTransfer.setData("text/plain", String(i));
          }
        });

        btn.addEventListener("dblclick", () => {
          if (isBusy) return;
          selectedSlot = i;
          triggerUse(i);
        });
      }

      btn.addEventListener("dragover", (ev) => {
        ev.preventDefault();
      });

      btn.addEventListener("drop", (ev) => {
        ev.preventDefault();
        if (isBusy || !ev.dataTransfer) return;
        const src = Number(ev.dataTransfer.getData("text/plain"));
        if (!Number.isInteger(src) || src < 0 || src >= MAX_SLOTS || src === i) return;
        const srcItem = itemsBySlot.get(src);
        if (!srcItem) return;
        const qty = src === selectedSlot ? Math.min(srcItem.qty, Math.max(1, parseInt(qtyInputEl.value, 10) || srcItem.qty)) : srcItem.qty;
        sendMove(src, i, qty);
      });

      btn.addEventListener("click", () => {
        if (moveSourceSlot >= 0 && moveSourceSlot !== i) {
          const srcItem = itemsBySlot.get(moveSourceSlot);
          if (srcItem) {
            const amount = Math.min(srcItem.qty, Math.max(1, parseInt(qtyInputEl.value, 10) || srcItem.qty));
            sendMove(moveSourceSlot, i, amount);
            return;
          }
        }
        if (item) {
          selectedSlot = i;
          render();
        }
      });

      if (!item && !isMoveMode) {
        btn.disabled = true;
      }

      gridEl.appendChild(btn);
    }

    renderSelection();
    renderHotbar();
    renderNearbyDrops();
    if (activeStorageId > 0) {
      renderStorageGrid();
    }
  }

  function triggerUse(slot) {
    if (isBusy) return;
    isBusy = true;
    emitCef("inv:use", slot);
    if (!isCefRuntime()) {
      const item = itemsBySlot.get(slot);
      if (item) {
        item.qty -= 1;
        if (item.qty <= 0) itemsBySlot.delete(slot);
        curWeightGram = calcFallbackWeight();
        simulateServerEvent("inv:feedback", true, `Menggunakan ${item.name} (simulasi mock).`);
      }
      isBusy = false;
    }
    render();
  }

  function triggerDrop(slot, amount) {
    if (isBusy) return;
    isBusy = true;
    emitCef("inv:drop", slot, amount);
    if (!isCefRuntime()) {
      const item = itemsBySlot.get(slot);
      if (item) {
        const dropQty = Math.min(item.qty, Math.max(1, amount));
        item.qty -= dropQty;
        if (item.qty <= 0) itemsBySlot.delete(slot);
        curWeightGram = calcFallbackWeight();
        simulateServerEvent("inv:feedback", true, `Menjatuhkan ${dropQty}x ${item.name} (simulasi mock).`);
      }
      isBusy = false;
    }
    render();
  }

  tabMainBtn.addEventListener("click", () => setSideTab("main"));
  tabStorageBtn.addEventListener("click", () => setSideTab("storage"));

  useBtn.addEventListener("click", () => {
    if (selectedSlot < 0) return;
    triggerUse(selectedSlot);
  });

  moveModeBtn.addEventListener("click", () => {
    if (selectedSlot < 0 || isBusy) return;
    moveSourceSlot = moveSourceSlot === selectedSlot ? -1 : selectedSlot;
    render();
  });

  dropBtn.addEventListener("click", () => {
    if (selectedSlot < 0) return;
    const amount = Math.max(1, parseInt(qtyInputEl.value, 10) || 1);
    triggerDrop(selectedSlot, amount);
  });

  storageDepositBtn.addEventListener("click", () => {
    if (selectedSlot < 0 || activeStorageId <= 0 || isBusy) return;
    const amount = Math.max(1, parseInt(qtyInputEl.value, 10) || 1);
    isBusy = true;
    emitCef("inv:storage_deposit", selectedSlot, -1, amount);
    render();
  });

  storageWithdrawBtn.addEventListener("click", () => {
    if (selectedStorageSlot < 0 || activeStorageId <= 0 || isBusy) return;
    const chosen = storageItemsBySlot.get(selectedStorageSlot);
    if (!chosen) return;
    const amount = Math.min(chosen.qty, Math.max(1, parseInt(qtyInputEl.value, 10) || 1));
    isBusy = true;
    emitCef("inv:storage_withdraw", selectedStorageSlot, -1, amount);
    render();
  });

  closeBtn.addEventListener("click", () => emitCef("inv:close"));

  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      if (moveSourceSlot >= 0) {
        moveSourceSlot = -1;
        render();
        return;
      }
      emitCef("inv:close");
    }
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) {
      emitCef("inv:close");
    }
  });

  onCef("inv:catalog", (payload) => {
    const parsed = parseCatalogPayload(String(payload || ""));
    if (parsed.size > 0) {
      catalog = parsed;
      render();
    }
  });

  onCef("inv:sync", (payload, weightGram, maxW) => {
    isBusy = false;
    moveSourceSlot = -1;
    itemsBySlot = parseInventoryPayload(String(payload || ""), MAX_SLOTS);
    curWeightGram = Number.isFinite(Number(weightGram)) && weightGram !== undefined ? Number(weightGram) : calcFallbackWeight();
    maxWeightGram = Number.isFinite(Number(maxW)) && Number(maxW) > 0 ? Number(maxW) : DEFAULT_MAX_WEIGHT_GRAM;
    if (!itemsBySlot.has(selectedSlot)) selectedSlot = -1;
    render();
  });

  onCef("inv:nearby_drops", (payload) => {
    nearbyDrops = parseNearbyDropsPayload(String(payload || ""));
    renderNearbyDrops();
  });

  onCef("inv:storage_sync", (storageId, label, maxSlots, curW, maxW, slotsEncoded) => {
    isBusy = false;
    activeStorageId = Number(storageId) || 0;
    if (activeStorageId > 0) {
      storageLabelEl.textContent = String(label || "Loker Penyimpanan");
      storageMaxSlots = Math.min(30, Math.max(1, Number(maxSlots) || 20));
      storageCurWeight = Math.max(0, Number(curW) || 0);
      storageMaxWeight = Math.max(1000, Number(maxW) || 50000);
      storageItemsBySlot = parseInventoryPayload(String(slotsEncoded || ""), storageMaxSlots);
      if (!storageItemsBySlot.has(selectedStorageSlot)) selectedStorageSlot = -1;
      tabStorageBtn.classList.remove("hidden");
      setSideTab("storage");
    } else {
      tabStorageBtn.classList.add("hidden");
      setSideTab("main");
    }
    render();
  });

  onCef("inv:feedback", (okOrMsg, maybeMsg) => {
    isBusy = false;
    if (typeof okOrMsg === "boolean") {
      showFeedback(okOrMsg, String(maybeMsg || ""));
    } else {
      showFeedback(true, String(okOrMsg || ""));
    }
    render();
  });

  if (!isCefRuntime()) {
    mockBannerEl.classList.remove("hidden");
    simulateServerEvent("inv:sync", "0:1:Air Mineral:3|1:2:Nasi Goreng:2|2:7:Perban Medis:2|3:8:Kotak Perkakas:1", 3250, 20000);
    simulateServerEvent("inv:nearby_drops", "101~5~2~85");
  } else {
    emitCef("inv:ui_ready");
  }
}

if (typeof document !== "undefined" && document.getElementById("grid")) {
  initInventoryApp();
}
