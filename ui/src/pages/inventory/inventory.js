/**
 * Inventory, Tanah & Loker UI Controller — Kota Impian Roleplay (Irisan 2 / M2b)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent)
 * - Tata letak 2-kolom terbuka (Hotbar 1–5 + Tas 6–20 di kiri; Tanah / Loker di kanan;
 *   Dock [Pakai | Jumlah (0=Semua) | Berikan] + (i) Pintasan di bawah-tengah)
 * - Interaksi:
 *   * Masukkan jumlah (0 = semua) lalu Drag & Drop untuk pindah/pisah/tukar/buang/loker/pakai/berikan
 *   * Klik kanan (RMB) membuka menu aksi ala folder (Pakai, Berikan, Pisah, Loker, Buang)
 *   * Pintasan: ALT+LMB (pakai cepat), SHIFT+Drag (pisah setengah),
 *     CTRL+LMB (pindah cepat 1 tumpukan), CTRL+SHIFT+LMB (pindah cepat setengah)
 *   * Beri item ke pemain sekitar dengan daftar ID + Nama + Jarak (`inv:nearby_players` -> `inv:give`)
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const MAX_SLOTS = 20;
export const HOTBAR_SLOTS = 5;
export const GROUND_GRID_SLOTS = 15;
export const DEFAULT_MAX_WEIGHT_GRAM = 20000;

// Whitelist eksplisit seluruh ikon terverifikasi di ./images/
export const ICON_URL_MAP = Object.freeze({
  water: "./images/water.png",
  burger: "./images/burger.png",
  medikit: "./images/medikit.png",
  armour: "./images/armour.png",
  sprunk: "./images/sprunk.png",
  burger_chicken: "./images/burger_chicken.png",
  bandage: "./images/bandage.png",
  advancedkit: "./images/advancedkit.png",
  money: "./images/money.png",
  black_money: "./images/black_money.png",
  card_id: "./images/card_id.png",
  driver_license: "./images/driver_license.png",
  healt_license: "./images/healt_license.png",
  hunting_license: "./images/hunting_license.png",
  weed: "./images/weed.png",
  meth: "./images/meth.png",
  cocaine: "./images/cocaine.png",
  scrapmetal: "./images/scrapmetal.png",
  garbage: "./images/garbage.png",
  paperbag: "./images/paperbag.png",
  weapon_wrench: "./images/WEAPON_WRENCH.png",
  phone: "./images/phone.png",
  radio: "./images/radio.png",
  lockpick: "./images/lockpick.png",
  carkey: "./images/carkey.png",
  crushed_stone: "./images/crushed_stone.png",
  furnace_stone: "./images/furnace_stone.png",
  iron_ingot: "./images/iron_ingot.png",
  gold_ingot: "./images/gold_ingot.png",
  wood_log: "./images/wood_log.png",
  wood_plank: "./images/wood_plank.png",
  uranium_ore: "./images/uranium_ore.png",
  uranium: "./images/uranium.png",
  venison: "./images/venison.png",
  deer_pelt: "./images/deer_pelt.png",
});

const DEFAULT_CATALOG = {
  1: { id: 1, code: "water_bottle", name: "Air Mineral", category: "consumable", maxStack: 10, weightGram: 250, iconFile: "water", desc: "Menyegarkan dahaga (+5 HP, +35 Haus, -5 Stres).", droppable: true, storable: true, usable: true },
  2: { id: 2, code: "fried_rice", name: "Nasi Goreng", category: "consumable", maxStack: 10, weightGram: 350, iconFile: "burger", desc: "Makanan hangat mengenyangkan (+10 HP, +40 Lapar, -5 Stres).", droppable: true, storable: true, usable: true },
  3: { id: 3, code: "medkit", name: "Kotak P3K", category: "medical", maxStack: 5, weightGram: 600, iconFile: "medikit", desc: "Memulihkan luka berat (+50 HP).", droppable: true, storable: true, usable: true },
  4: { id: 4, code: "kevlar_vest", name: "Rompi Anti Peluru", category: "armor", maxStack: 2, weightGram: 2500, iconFile: "armour", desc: "Menambah pelindung tubuh (+50 Armor).", droppable: true, storable: true, usable: true },
  5: { id: 5, code: "sprunk_can", name: "Minuman Soda Sprunk", category: "consumable", maxStack: 10, weightGram: 330, iconFile: "sprunk", desc: "Minuman kaleng dingin (+5 HP, +45 Haus, -5 Stres).", droppable: true, storable: true, usable: true },
  6: { id: 6, code: "chicken_burger", name: "Burger Ayam", category: "consumable", maxStack: 10, weightGram: 300, iconFile: "burger_chicken", desc: "Burger renyah cepat saji (+12 HP, +45 Lapar, -5 Stres).", droppable: true, storable: true, usable: true },
  7: { id: 7, code: "bandage", name: "Perban Medis", category: "medical", maxStack: 10, weightGram: 150, iconFile: "bandage", desc: "Pertolongan pertama luka ringan (+20 HP).", droppable: true, storable: true, usable: true },
  8: { id: 8, code: "repair_kit", name: "Kotak Perkakas", category: "tool", maxStack: 3, weightGram: 1500, iconFile: "advancedkit", desc: "Peralatan perbaikan dasar kendaraan.", droppable: true, storable: true, usable: false },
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

export function formatSlotWeight(grams) {
  const safe = Math.max(0, Number(grams) || 0);
  if (safe >= 1000) {
    return `${(safe / 1000).toFixed(2).replace(".", ",")}kg`;
  }
  return `${Math.round(safe)}g`;
}

/**
 * Menentukan jumlah item yang dipindahkan/dipisah/dibuang/diberikan:
 * - shiftHalf = true -> setengah tumpukan (Math.floor(qty / 2), min 1)
 * - rawInput kosong / 0 / <= 0 -> seluruh tumpukan (stackQty)
 * - rawInput > 0 -> dibatasi maksimal stackQty
 */
export function resolveTransferAmount({ rawInput, stackQty, shiftHalf = false }) {
  const maxQty = Math.max(1, Math.floor(Number(stackQty) || 1));
  if (shiftHalf) {
    return Math.max(1, Math.floor(maxQty / 2));
  }
  const parsed = parseInt(String(rawInput ?? "").trim(), 10);
  if (!Number.isInteger(parsed) || parsed <= 0) {
    return maxQty;
  }
  return Math.min(maxQty, parsed);
}

/**
 * Mencari slot kosong pertama pada tas (prioritas slot tas utama 5..19 lalu hotbar 0..4,
 * atau berurutan dari 0..19) untuk aksi Split dari menu klik kanan.
 */
export function findFirstEmptySlot(itemsMap, maxSlots = MAX_SLOTS) {
  for (let s = HOTBAR_SLOTS; s < maxSlots; s += 1) {
    if (!itemsMap.has(s)) return s;
  }
  for (let s = 0; s < Math.min(HOTBAR_SLOTS, maxSlots); s += 1) {
    if (!itemsMap.has(s)) return s;
  }
  return -1;
}

// Format dari Pawn: "id~code~name~category~maxStack~weightGram~iconFile~desc~droppable~storable[~usable]|..."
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
      usable: parts.length > 10 ? parts[10] !== "0" : true,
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

// Format dari Pawn: "playerId~charId~rpName~distCm|..."
export function parseNearbyPlayersPayload(serialized) {
  const list = [];
  if (!serialized || typeof serialized !== "string") return list;
  for (const entry of serialized.split("|").filter(Boolean)) {
    const parts = entry.split("~");
    if (parts.length < 4) continue;
    const playerId = Number(parts[0]);
    const charId = Number(parts[1]);
    const distCm = Number(parts[parts.length - 1]);
    const name = parts.slice(2, -1).join("~").trim();
    if (Number.isInteger(playerId) && playerId >= 0 && Number.isInteger(charId) && charId > 0 && name) {
      list.push({
        playerId,
        charId,
        name,
        distMeters: Number.isFinite(distCm) && distCm >= 0 ? distCm / 100 : 0,
      });
    }
  }
  return list;
}

function initInventoryApp() {
  const gridEl = document.getElementById("grid");
  const hotbarEl = document.getElementById("hotbar");
  const groundGridEl = document.getElementById("groundGrid");
  const storageGridEl = document.getElementById("storageGrid");
  const playerBagCard = document.getElementById("playerBagCard");
  const secondaryCard = document.getElementById("secondaryCard");
  const playerNameHeading = document.getElementById("playerNameHeading");
  const slotSummaryEl = document.getElementById("slotSummary");
  const weightSummaryEl = document.getElementById("weightSummary");
  const playerWeightFillEl = document.getElementById("playerWeightFill");
  const secondaryTitleEl = document.getElementById("secondaryTitle");
  const secondarySubEl = document.getElementById("secondarySub");
  const secondaryWeightLabelEl = document.getElementById("secondaryWeightLabel");
  const secondaryWeightSummaryEl = document.getElementById("secondaryWeightSummary");
  const secondaryWeightBarEl = document.getElementById("secondaryWeightBar");
  const secondaryWeightFillEl = document.getElementById("secondaryWeightFill");
  const secondaryTabsEl = document.getElementById("secondaryTabs");
  const tabStorageBtn = document.getElementById("tabStorageBtn");
  const tabMainBtn = document.getElementById("tabMainBtn");

  const inspectorPillEl = document.getElementById("inspectorPill");
  const previewIconEl = document.getElementById("previewIcon");
  const previewPlaceholderEl = document.getElementById("previewPlaceholder");
  const selectedNameEl = document.getElementById("selectedName");
  const selectedMetaEl = document.getElementById("selectedMeta");

  const qtyInputEl = document.getElementById("qtyInput");
  const useBtn = document.getElementById("useBtn");
  const giveBtn = document.getElementById("giveBtn");
  const closeBtn = document.getElementById("closeBtn");
  const shortcutInfoBtn = document.getElementById("shortcutInfoBtn");
  const feedbackEl = document.getElementById("feedback");
  const mockBannerEl = document.getElementById("mockBanner");

  // Context Menu (RMB)
  const ctxMenuEl = document.getElementById("contextMenu");
  const ctxTitleEl = document.getElementById("ctxTitle");
  const ctxSubEl = document.getElementById("ctxSub");
  const ctxDescEl = document.getElementById("ctxDesc");
  const ctxUseBtn = document.getElementById("ctxUseBtn");
  const ctxGiveBtn = document.getElementById("ctxGiveBtn");
  const ctxNearbyBadgeEl = document.getElementById("ctxNearbyBadge");
  const ctxSplitBtn = document.getElementById("ctxSplitBtn");
  const ctxMoveStorageBtn = document.getElementById("ctxMoveStorageBtn");
  const ctxWithdrawBtn = document.getElementById("ctxWithdrawBtn");
  const ctxWithdrawHalfBtn = document.getElementById("ctxWithdrawHalfBtn");
  const ctxPickupBtn = document.getElementById("ctxPickupBtn");
  const ctxDangerDivider = document.getElementById("ctxDangerDivider");
  const dropBtn = document.getElementById("dropBtn");

  // Give Modal
  const giveModalEl = document.getElementById("giveModal");
  const giveItemSummaryEl = document.getElementById("giveItemSummary");
  const giveCloseBtn = document.getElementById("giveCloseBtn");
  const giveQtyInputEl = document.getElementById("giveQtyInput");
  const giveHalfBtn = document.getElementById("giveHalfBtn");
  const giveAllBtn = document.getElementById("giveAllBtn");
  const giveRefreshBtn = document.getElementById("giveRefreshBtn");
  const nearbyPlayersListEl = document.getElementById("nearbyPlayersList");

  // Shortcuts Modal
  const shortcutsModalEl = document.getElementById("shortcutsModal");
  const shortcutsCloseBtn = document.getElementById("shortcutsCloseBtn");

  let catalog = new Map(Object.entries(DEFAULT_CATALOG).map(([k, v]) => [Number(k), v]));
  let itemsBySlot = new Map();
  let nearbyDrops = [];
  let nearbyPlayers = [];
  let selectedSlot = -1;
  let curWeightGram = 0;
  let maxWeightGram = DEFAULT_MAX_WEIGHT_GRAM;
  let isBusy = false;
  let feedbackTimer = null;

  // Storage state
  let activeStorageId = 0;
  let storageLabel = "Loker Penyimpanan";
  let storageMaxSlots = 20;
  let storageCurWeight = 0;
  let storageMaxWeight = 50000;
  let storageItemsBySlot = new Map();
  let activeRightMode = "ground"; // "ground" | "storage"

  // Context menu & Give modal targets
  let ctxTarget = null; // { kind: "inv" | "storage" | "ground", slot?, dropId? }
  let giveSourceSlot = -1;
  let dragState = null; // { source: "inv" | "storage" | "ground", slot?, dropId?, shiftHalf: boolean }

  function getCatalogDef(itemId) {
    return catalog.get(itemId) || DEFAULT_CATALOG[itemId] || null;
  }

  function getIconForItem(itemId) {
    const def = getCatalogDef(itemId);
    return def ? resolveIconPath(def.iconFile) : "";
  }

  function calcFallbackWeight() {
    let total = 0;
    for (const item of itemsBySlot.values()) {
      const def = getCatalogDef(item.itemId);
      if (def) total += item.qty * def.weightGram;
    }
    return total;
  }

  function showFeedback(ok, text) {
    const msg = String(text || "").trim();
    if (feedbackTimer) {
      clearTimeout(feedbackTimer);
      feedbackTimer = null;
    }
    feedbackEl.textContent = msg;
    feedbackEl.classList.remove("is-success", "is-error");
    if (!msg) {
      feedbackEl.classList.add("hidden");
      return;
    }
    feedbackEl.classList.add(ok ? "is-success" : "is-error");
    feedbackEl.classList.remove("hidden");
    feedbackTimer = setTimeout(() => {
      feedbackEl.classList.add("hidden");
    }, 3600);
  }

  function applyWeightBar(fillEl, curW, maxW) {
    const ratio = maxW > 0 ? Math.min(1, Math.max(0, curW / maxW)) : 0;
    fillEl.style.width = `${(ratio * 100).toFixed(1)}%`;
    fillEl.classList.toggle("is-warn", ratio >= 0.7 && ratio < 0.9);
    fillEl.classList.toggle("is-danger", ratio >= 0.9);
  }

  function closeContextMenu() {
    ctxTarget = null;
    ctxMenuEl.classList.add("hidden");
  }

  function closeGiveModal() {
    giveSourceSlot = -1;
    giveModalEl.classList.add("hidden");
  }

  function closeShortcutsModal() {
    shortcutsModalEl.classList.add("hidden");
  }

  function setRightMode(mode) {
    activeRightMode = mode === "storage" && activeStorageId > 0 ? "storage" : "ground";
    const isSt = activeRightMode === "storage";
    tabStorageBtn.classList.toggle("is-active", isSt);
    tabStorageBtn.setAttribute("aria-selected", String(isSt));
    tabMainBtn.classList.toggle("is-active", !isSt);
    tabMainBtn.setAttribute("aria-selected", String(!isSt));
    groundGridEl.classList.toggle("hidden", isSt);
    storageGridEl.classList.toggle("hidden", !isSt);
    secondaryWeightBarEl.classList.toggle("hidden", !isSt);
    renderSecondaryHeader();
  }

  function renderSecondaryHeader() {
    if (activeRightMode === "storage" && activeStorageId > 0) {
      secondaryTitleEl.textContent = storageLabel.toUpperCase();
      secondarySubEl.textContent = "Seret item bolak-balik antara tas dan loker";
      secondaryWeightLabelEl.textContent = "Berat Loker";
      secondaryWeightSummaryEl.textContent = `${formatWeightKg(storageCurWeight)} / ${formatWeightKg(storageMaxWeight)}`;
      applyWeightBar(secondaryWeightFillEl, storageCurWeight, storageMaxWeight);
    } else {
      secondaryTitleEl.textContent = "TANAH / SEKITAR";
      secondarySubEl.textContent = "Seret item ke sini untuk buang, atau seret keluar untuk ambil";
      secondaryWeightLabelEl.textContent = "Item Dekat";
      let dropWeight = 0;
      for (const d of nearbyDrops) {
        const def = getCatalogDef(d.itemId);
        if (def) dropWeight += d.qty * def.weightGram;
      }
      secondaryWeightSummaryEl.textContent = `${nearbyDrops.length} item (${formatSlotWeight(dropWeight)})`;
    }
  }

  function renderInspector() {
    const current = itemsBySlot.get(selectedSlot);
    if (!current) {
      selectedSlot = -1;
      inspectorPillEl.classList.add("hidden");
      previewIconEl.classList.add("hidden");
      previewPlaceholderEl.classList.remove("hidden");
      selectedNameEl.textContent = "Belum Ada Item";
      selectedMetaEl.textContent = "Klik kanan item untuk menu aksi, atau seret untuk memindah/buang.";
      useBtn.disabled = isBusy;
      giveBtn.disabled = isBusy;
      useBtn.classList.add("is-idle");
      giveBtn.classList.add("is-idle");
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
    selectedNameEl.textContent = `${current.name} (x${current.qty})`;
    selectedMetaEl.textContent = `${formatSlotWeight(unitWeight * current.qty)} • ${desc}`;
    inspectorPillEl.classList.remove("hidden");

    useBtn.disabled = isBusy;
    giveBtn.disabled = isBusy;
    useBtn.classList.toggle("is-idle", def ? def.usable === false : false);
    giveBtn.classList.toggle("is-idle", def ? !def.droppable : false);
  }

  function triggerUse(slot) {
    if (isBusy || slot < 0) return;
    const item = itemsBySlot.get(slot);
    if (!item) return;
    const def = getCatalogDef(item.itemId);
    if (def && def.usable === false) {
      showFeedback(false, "Item ini belum dapat dipakai langsung dari tas.");
      return;
    }
    closeContextMenu();
    isBusy = true;
    emitCef("inv:use", slot);
    if (!isCefRuntime()) {
      item.qty -= 1;
      if (item.qty <= 0) itemsBySlot.delete(slot);
      curWeightGram = calcFallbackWeight();
      isBusy = false;
      simulateServerEvent("inv:feedback", true, `Menggunakan ${item.name} (simulasi mock).`);
    }
    render();
  }

  function triggerMove(srcSlot, dstSlot, amount) {
    if (isBusy || srcSlot === dstSlot || srcSlot < 0 || dstSlot < 0) return;
    closeContextMenu();
    isBusy = true;
    emitCef("inv:move", srcSlot, dstSlot, amount);
    if (!isCefRuntime()) {
      const src = itemsBySlot.get(srcSlot);
      const dst = itemsBySlot.get(dstSlot);
      if (src) {
        const qty = Math.min(src.qty, Math.max(1, amount));
        if (!dst) {
          itemsBySlot.set(dstSlot, { ...src, slot: dstSlot, qty });
          src.qty -= qty;
          if (src.qty <= 0) itemsBySlot.delete(srcSlot);
        } else if (dst.itemId === src.itemId) {
          dst.qty += qty;
          src.qty -= qty;
          if (src.qty <= 0) itemsBySlot.delete(srcSlot);
        } else if (qty === src.qty) {
          itemsBySlot.set(dstSlot, { ...src, slot: dstSlot });
          itemsBySlot.set(srcSlot, { ...dst, slot: srcSlot });
        }
        isBusy = false;
        simulateServerEvent("inv:feedback", true, "Slot tas berhasil diperbarui (mock).");
      }
    }
    render();
  }

  function triggerDrop(slot, amount) {
    if (isBusy || slot < 0) return;
    const item = itemsBySlot.get(slot);
    if (!item) return;
    const def = getCatalogDef(item.itemId);
    if (def && !def.droppable) {
      showFeedback(false, "Item ini tidak dapat dibuang ke tanah.");
      return;
    }
    closeContextMenu();
    const dropQty = Math.min(item.qty, Math.max(1, amount));
    isBusy = true;
    emitCef("inv:drop", slot, dropQty);
    if (!isCefRuntime()) {
      item.qty -= dropQty;
      if (item.qty <= 0) itemsBySlot.delete(slot);
      nearbyDrops.unshift({ dropId: Date.now() % 10000, itemId: item.itemId, qty: dropQty, distMeters: 0.4 });
      curWeightGram = calcFallbackWeight();
      isBusy = false;
      simulateServerEvent("inv:feedback", true, `Menjatuhkan ${dropQty}x ${item.name} ke tanah (mock).`);
    }
    render();
  }

  function triggerPickup(dropId) {
    if (isBusy || dropId <= 0) return;
    closeContextMenu();
    isBusy = true;
    emitCef("inv:pickup", dropId);
    if (!isCefRuntime()) {
      const idx = nearbyDrops.findIndex((d) => d.dropId === dropId);
      if (idx >= 0) {
        const d = nearbyDrops.splice(idx, 1)[0];
        const free = findFirstEmptySlot(itemsBySlot, MAX_SLOTS);
        const def = getCatalogDef(d.itemId);
        if (free >= 0) {
          itemsBySlot.set(free, { slot: free, itemId: d.itemId, name: def ? def.name : `Item #${d.itemId}`, qty: d.qty });
        }
        curWeightGram = calcFallbackWeight();
        isBusy = false;
        simulateServerEvent("inv:feedback", true, "Item diambil dari tanah (mock).");
      }
    }
    render();
  }

  function triggerStorageDeposit(invSlot, dstStSlot, amount) {
    if (isBusy || invSlot < 0 || activeStorageId <= 0) return;
    const item = itemsBySlot.get(invSlot);
    if (!item) return;
    const def = getCatalogDef(item.itemId);
    if (def && !def.storable) {
      showFeedback(false, "Item ini tidak dapat disimpan di dalam loker.");
      return;
    }
    closeContextMenu();
    const qty = Math.min(item.qty, Math.max(1, amount));
    isBusy = true;
    emitCef("inv:storage_deposit", invSlot, dstStSlot, qty);
    render();
  }

  function triggerStorageWithdraw(stSlot, dstInvSlot, amount) {
    if (isBusy || stSlot < 0 || activeStorageId <= 0) return;
    const item = storageItemsBySlot.get(stSlot);
    if (!item) return;
    closeContextMenu();
    const qty = Math.min(item.qty, Math.max(1, amount));
    isBusy = true;
    emitCef("inv:storage_withdraw", stSlot, dstInvSlot, qty);
    render();
  }

  function openGiveModalForSlot(slot, shiftHalf = false) {
    const item = itemsBySlot.get(slot);
    if (!item) {
      showFeedback(false, "Pilih item di tas terlebih dahulu untuk diberikan.");
      return;
    }
    const def = getCatalogDef(item.itemId);
    if (def && !def.droppable) {
      showFeedback(false, "Item ini tidak dapat diberikan ke pemain lain.");
      return;
    }
    closeContextMenu();
    giveSourceSlot = slot;
    selectedSlot = slot;

    const initialQty = resolveTransferAmount({
      rawInput: qtyInputEl.value,
      stackQty: item.qty,
      shiftHalf,
    });
    giveQtyInputEl.max = String(item.qty);
    giveQtyInputEl.value = String(initialQty);
    giveItemSummaryEl.textContent = `Item: ${item.name} (tersedia ${item.qty}x) — klik pemain tujuan di bawah`;
    giveModalEl.classList.remove("hidden");

    emitCef("inv:req_nearby_players");
    renderNearbyPlayersList();
  }

  function renderNearbyPlayersList() {
    nearbyPlayersListEl.replaceChildren();
    if (nearbyPlayers.length === 0) {
      const empty = document.createElement("div");
      empty.className = "nearby-empty";
      empty.textContent = "Tidak ada pemain lain dalam jarak 3,0 meter.";
      nearbyPlayersListEl.appendChild(empty);
      return;
    }

    const isCashMode = giveSourceSlot === -999;
    const srcItem = isCashMode ? null : itemsBySlot.get(giveSourceSlot);
    for (const p of nearbyPlayers) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "nearby-player-btn";
      btn.disabled = isBusy || (!isCashMode && !srcItem);

      const left = document.createElement("div");
      left.className = "nearby-player-left";
      const idBadge = document.createElement("span");
      idBadge.className = "player-id-badge";
      idBadge.textContent = `ID ${p.playerId}`;
      const nameSpan = document.createElement("span");
      nameSpan.className = "player-name-text";
      nameSpan.textContent = p.name;
      left.append(idBadge, nameSpan);

      const dist = document.createElement("span");
      dist.className = "player-dist-pill";
      dist.textContent = `${p.distMeters.toFixed(1)} m`;

      btn.append(left, dist);
      btn.addEventListener("click", () => {
        if (isBusy) return;
        if (giveSourceSlot === -999) {
          const cashAmt = parseInt(String(giveQtyInputEl.value || "").trim(), 10);
          if (!Number.isInteger(cashAmt) || cashAmt <= 0 || cashAmt > playerCash) {
            showFeedback(false, "Nominal uang tunai tidak valid atau melebihi saldo cash Anda.");
            return;
          }
          isBusy = true;
          emitCef("inv:give_cash", p.playerId, p.charId, cashAmt);
          closeGiveModal();
          render();
          return;
        }
        if (giveSourceSlot < 0) return;
        const cur = itemsBySlot.get(giveSourceSlot);
        if (!cur) return;
        const amount = resolveTransferAmount({ rawInput: giveQtyInputEl.value, stackQty: cur.qty });
        isBusy = true;
        emitCef("inv:give", giveSourceSlot, p.playerId, p.charId, amount);
        if (!isCefRuntime()) {
          cur.qty -= amount;
          if (cur.qty <= 0) itemsBySlot.delete(giveSourceSlot);
          curWeightGram = calcFallbackWeight();
          isBusy = false;
          simulateServerEvent("inv:feedback", true, `Memberikan ${amount}x ${cur.name} kepada ${p.name} [ID ${p.playerId}] (mock).`);
        }
        closeGiveModal();
        render();
      });

      nearbyPlayersListEl.appendChild(btn);
    }
  }

  function openContextMenu(ev, target) {
    ev.preventDefault();
    ev.stopPropagation();
    ctxTarget = target;

    const isInv = target.kind === "inv";
    const isSt = target.kind === "storage";
    const isGround = target.kind === "ground";

    let itemId = 0;
    let name = "Item";
    let qty = 0;

    if (isInv) {
      const it = itemsBySlot.get(target.slot);
      if (!it) return;
      selectedSlot = target.slot;
      itemId = it.itemId;
      name = it.name;
      qty = it.qty;
    } else if (isSt) {
      const it = storageItemsBySlot.get(target.slot);
      if (!it) return;
      itemId = it.itemId;
      name = it.name;
      qty = it.qty;
    } else if (isGround) {
      const dr = nearbyDrops.find((d) => d.dropId === target.dropId);
      if (!dr) return;
      const defG = getCatalogDef(dr.itemId);
      itemId = dr.itemId;
      name = defG ? defG.name : `Item #${dr.itemId}`;
      qty = dr.qty;
    }

    const def = getCatalogDef(itemId);
    const totalWeight = (def ? def.weightGram : 0) * qty;
    ctxTitleEl.textContent = name;
    ctxSubEl.textContent = `${qty}x • ${formatSlotWeight(totalWeight)}`;
    ctxDescEl.textContent = def && def.desc ? def.desc : "Item inventaris karakter.";

    ctxUseBtn.classList.toggle("hidden", !isInv);
    ctxUseBtn.disabled = isBusy || (def ? def.usable === false : false);

    ctxGiveBtn.classList.toggle("hidden", !isInv);
    ctxGiveBtn.disabled = isBusy || (def ? !def.droppable : false);
    ctxNearbyBadgeEl.textContent = `${nearbyPlayers.length} dekat`;

    const hasEmpty = findFirstEmptySlot(itemsBySlot, MAX_SLOTS) >= 0;
    ctxSplitBtn.classList.toggle("hidden", !isInv);
    ctxSplitBtn.disabled = isBusy || qty < 2 || !hasEmpty;

    const canStore = isInv && activeStorageId > 0;
    ctxMoveStorageBtn.classList.toggle("hidden", !canStore);
    ctxMoveStorageBtn.disabled = isBusy || (def ? !def.storable : false);

    ctxWithdrawBtn.classList.toggle("hidden", !isSt);
    ctxWithdrawBtn.disabled = isBusy;
    ctxWithdrawHalfBtn.classList.toggle("hidden", !isSt || qty < 2);
    ctxWithdrawHalfBtn.disabled = isBusy;

    ctxPickupBtn.classList.toggle("hidden", !isGround);
    ctxPickupBtn.disabled = isBusy;

    ctxDangerDivider.classList.toggle("hidden", !isInv);
    dropBtn.classList.toggle("hidden", !isInv);
    dropBtn.disabled = isBusy || (def ? !def.droppable : false);

    // Posisikan di lokasi kursor lalu clamp agar tidak keluar layar
    ctxMenuEl.classList.remove("hidden");
    const mw = ctxMenuEl.offsetWidth || 236;
    const mh = ctxMenuEl.offsetHeight || 220;
    const maxX = Math.max(8, window.innerWidth - mw - 10);
    const maxY = Math.max(8, window.innerHeight - mh - 10);
    ctxMenuEl.style.left = `${Math.min(maxX, Math.max(8, ev.clientX))}px`;
    ctxMenuEl.style.top = `${Math.min(maxY, Math.max(8, ev.clientY))}px`;

    if (isInv) {
      emitCef("inv:req_nearby_players");
      renderInspector();
    }
  }

  function buildSlotElement({ kind, slotIndex, item, watermarkText = "", distMeters = null }) {
    const btn = document.createElement("button");
    btn.type = "button";
    const isSelected = kind === "inv" && selectedSlot === slotIndex;
    btn.className = `slot${item ? "" : " empty"}${isSelected ? " selected" : ""}`;
    btn.draggable = Boolean(item) && !isBusy;

    if (!item && watermarkText) {
      const wm = document.createElement("span");
      wm.className = "slot-watermark";
      wm.textContent = watermarkText;
      btn.appendChild(wm);
    }

    if (item) {
      if (watermarkText) {
        const hk = document.createElement("span");
        hk.className = "slot-hotkey-badge";
        hk.textContent = watermarkText;
        btn.appendChild(hk);
      }
      const def = getCatalogDef(item.itemId);
      const unitW = def ? def.weightGram : 0;
      const top = document.createElement("div");
      top.className = "slot-top";

      const qtySpan = document.createElement("span");
      qtySpan.className = "slot-qty";
      qtySpan.textContent = `${item.qty}x`;

      const weightSpan = document.createElement("span");
      weightSpan.className = "slot-weight";
      weightSpan.textContent = distMeters !== null ? `${distMeters.toFixed(1)}m` : formatSlotWeight(unitW * item.qty);

      top.append(qtySpan, weightSpan);
      btn.appendChild(top);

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

      const catBar = document.createElement("div");
      const cat = def ? def.category : "consumable";
      catBar.className = `slot-cat-bar${cat === "medical" ? " slot-cat-bar--medical" : cat === "armor" ? " slot-cat-bar--armor" : cat === "tool" ? " slot-cat-bar--tool" : ""}`;
      btn.appendChild(catBar);

      btn.addEventListener("dragstart", (ev) => {
        closeContextMenu();
        dragState = {
          source: kind,
          slot: slotIndex,
          dropId: item.dropId || 0,
          shiftHalf: Boolean(ev.shiftKey),
        };
        btn.classList.add("is-dragging");
        if (ev.dataTransfer) {
          ev.dataTransfer.effectAllowed = "move";
          ev.dataTransfer.setData("text/plain", `${kind}:${kind === "ground" ? item.dropId : slotIndex}`);
        }
      });

      btn.addEventListener("dragend", () => {
        btn.classList.remove("is-dragging");
        dragState = null;
        secondaryCard.classList.remove("is-drop-active");
        playerBagCard.classList.remove("is-drop-active");
      });

      btn.addEventListener("contextmenu", (ev) => {
        if (kind === "ground") {
          openContextMenu(ev, { kind: "ground", dropId: item.dropId });
        } else {
          openContextMenu(ev, { kind, slot: slotIndex });
        }
      });
    }

    // Drag-over & Drop target handling
    btn.addEventListener("dragover", (ev) => {
      ev.preventDefault();
      btn.classList.add("drag-over");
    });

    btn.addEventListener("dragleave", () => {
      btn.classList.remove("drag-over");
    });

    btn.addEventListener("drop", (ev) => {
      ev.preventDefault();
      ev.stopPropagation();
      btn.classList.remove("drag-over");
      secondaryCard.classList.remove("is-drop-active");
      playerBagCard.classList.remove("is-drop-active");
      if (isBusy || !dragState) return;

      const useHalf = dragState.shiftHalf || Boolean(ev.shiftKey);

      if (kind === "inv") {
        if (dragState.source === "inv" && dragState.slot !== slotIndex) {
          const src = itemsBySlot.get(dragState.slot);
          if (!src) return;
          const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: src.qty, shiftHalf: useHalf });
          triggerMove(dragState.slot, slotIndex, qty);
        } else if (dragState.source === "storage") {
          const stItem = storageItemsBySlot.get(dragState.slot);
          if (!stItem) return;
          const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: stItem.qty, shiftHalf: useHalf });
          triggerStorageWithdraw(dragState.slot, slotIndex, qty);
        } else if (dragState.source === "ground" && dragState.dropId > 0) {
          triggerPickup(dragState.dropId);
        }
      } else if (kind === "storage") {
        if (dragState.source === "inv") {
          const src = itemsBySlot.get(dragState.slot);
          if (!src) return;
          const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: src.qty, shiftHalf: useHalf });
          triggerStorageDeposit(dragState.slot, slotIndex, qty);
        }
      } else if (kind === "ground") {
        if (dragState.source === "inv") {
          const src = itemsBySlot.get(dragState.slot);
          if (!src) return;
          const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: src.qty, shiftHalf: useHalf });
          triggerDrop(dragState.slot, qty);
        }
      }
    });

    // Click & Pintasan Keyboard + Mouse (ALT+LMB, CTRL+LMB, CTRL+SHIFT+LMB)
    btn.addEventListener("click", (ev) => {
      closeContextMenu();
      if (!item || isBusy) return;

      if (kind === "inv") {
        if (ev.altKey) {
          selectedSlot = slotIndex;
          triggerUse(slotIndex);
          return;
        }
        if (ev.ctrlKey) {
          const qty = resolveTransferAmount({
            rawInput: qtyInputEl.value,
            stackQty: item.qty,
            shiftHalf: Boolean(ev.shiftKey),
          });
          if (activeRightMode === "storage" && activeStorageId > 0) {
            triggerStorageDeposit(slotIndex, -1, qty);
          } else {
            triggerDrop(slotIndex, qty);
          }
          return;
        }
        selectedSlot = slotIndex;
        render();
      } else if (kind === "storage") {
        if (ev.ctrlKey) {
          const qty = resolveTransferAmount({
            rawInput: qtyInputEl.value,
            stackQty: item.qty,
            shiftHalf: Boolean(ev.shiftKey),
          });
          triggerStorageWithdraw(slotIndex, -1, qty);
        }
      } else if (kind === "ground") {
        if (ev.ctrlKey) {
          triggerPickup(item.dropId);
        }
      }
    });

    if (item && kind === "inv") {
      btn.addEventListener("dblclick", () => {
        if (isBusy) return;
        selectedSlot = slotIndex;
        triggerUse(slotIndex);
      });
    } else if (item && kind === "ground") {
      btn.addEventListener("dblclick", () => {
        if (isBusy) return;
        triggerPickup(item.dropId);
      });
    }

    return btn;
  }

  function renderHotbar() {
    hotbarEl.replaceChildren();
    for (let i = 0; i < HOTBAR_SLOTS; i += 1) {
      const item = itemsBySlot.get(i) || null;
      hotbarEl.appendChild(
        buildSlotElement({ kind: "inv", slotIndex: i, item, watermarkText: String(i + 1) })
      );
    }
  }

  function renderBagGrid() {
    gridEl.replaceChildren();
    for (let i = HOTBAR_SLOTS; i < MAX_SLOTS; i += 1) {
      const item = itemsBySlot.get(i) || null;
      gridEl.appendChild(buildSlotElement({ kind: "inv", slotIndex: i, item }));
    }
  }

  function renderGroundGrid() {
    groundGridEl.replaceChildren();
    const totalSlots = Math.max(GROUND_GRID_SLOTS, Math.ceil(nearbyDrops.length / 5) * 5);
    for (let i = 0; i < totalSlots; i += 1) {
      const drop = nearbyDrops[i];
      if (drop) {
        const def = getCatalogDef(drop.itemId);
        const item = {
          dropId: drop.dropId,
          itemId: drop.itemId,
          name: def ? def.name : `Item #${drop.itemId}`,
          qty: drop.qty,
        };
        groundGridEl.appendChild(
          buildSlotElement({ kind: "ground", slotIndex: i, item, distMeters: drop.distMeters })
        );
      } else {
        groundGridEl.appendChild(buildSlotElement({ kind: "ground", slotIndex: i, item: null }));
      }
    }
  }

  function renderStorageGrid() {
    storageGridEl.replaceChildren();
    for (let s = 0; s < storageMaxSlots; s += 1) {
      const item = storageItemsBySlot.get(s) || null;
      storageGridEl.appendChild(buildSlotElement({ kind: "storage", slotIndex: s, item }));
    }
  }

  function render() {
    slotSummaryEl.textContent = `${itemsBySlot.size} / ${MAX_SLOTS} slot terisi`;
    weightSummaryEl.textContent = `${formatWeightKg(curWeightGram)} / ${formatWeightKg(maxWeightGram)}`;
    applyWeightBar(playerWeightFillEl, curWeightGram, maxWeightGram);

    renderHotbar();
    renderBagGrid();
    renderGroundGrid();
    if (activeStorageId > 0) {
      renderStorageGrid();
    }
    renderSecondaryHeader();
    renderInspector();
    if (!giveModalEl.classList.contains("hidden")) {
      renderNearbyPlayersList();
    }
  }

  // Drop target di seluruh permukaan kartu Tas (untuk ambil dari Tanah / Loker)
  playerBagCard.addEventListener("dragover", (ev) => {
    if (dragState && (dragState.source === "ground" || dragState.source === "storage")) {
      ev.preventDefault();
      playerBagCard.classList.add("is-drop-active");
    }
  });
  playerBagCard.addEventListener("dragleave", (ev) => {
    if (!playerBagCard.contains(ev.relatedTarget)) {
      playerBagCard.classList.remove("is-drop-active");
    }
  });
  playerBagCard.addEventListener("drop", (ev) => {
    ev.preventDefault();
    playerBagCard.classList.remove("is-drop-active");
    if (isBusy || !dragState) return;
    if (dragState.source === "ground" && dragState.dropId > 0) {
      triggerPickup(dragState.dropId);
    } else if (dragState.source === "storage") {
      const stItem = storageItemsBySlot.get(dragState.slot);
      if (!stItem) return;
      const useHalf = dragState.shiftHalf || Boolean(ev.shiftKey);
      const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: stItem.qty, shiftHalf: useHalf });
      triggerStorageWithdraw(dragState.slot, -1, qty);
    }
  });

  // Drop target di seluruh permukaan panel kanan (Tanah / Loker)
  secondaryCard.addEventListener("dragover", (ev) => {
    if (dragState && dragState.source === "inv") {
      ev.preventDefault();
      secondaryCard.classList.add("is-drop-active");
    }
  });
  secondaryCard.addEventListener("dragleave", (ev) => {
    if (!secondaryCard.contains(ev.relatedTarget)) {
      secondaryCard.classList.remove("is-drop-active");
    }
  });
  secondaryCard.addEventListener("drop", (ev) => {
    ev.preventDefault();
    secondaryCard.classList.remove("is-drop-active");
    if (isBusy || !dragState || dragState.source !== "inv") return;
    const src = itemsBySlot.get(dragState.slot);
    if (!src) return;
    const useHalf = dragState.shiftHalf || Boolean(ev.shiftKey);
    const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: src.qty, shiftHalf: useHalf });
    if (activeRightMode === "storage" && activeStorageId > 0) {
      triggerStorageDeposit(dragState.slot, -1, qty);
    } else {
      triggerDrop(dragState.slot, qty);
    }
  });

  // Drop target di tombol Dock: Pakai & Berikan
  useBtn.addEventListener("dragover", (ev) => {
    if (dragState && dragState.source === "inv") {
      ev.preventDefault();
      useBtn.classList.add("drag-over");
    }
  });
  useBtn.addEventListener("dragleave", () => useBtn.classList.remove("drag-over"));
  useBtn.addEventListener("drop", (ev) => {
    ev.preventDefault();
    useBtn.classList.remove("drag-over");
    if (isBusy || !dragState || dragState.source !== "inv") return;
    selectedSlot = dragState.slot;
    triggerUse(dragState.slot);
  });

  giveBtn.addEventListener("dragover", (ev) => {
    if (dragState && dragState.source === "inv") {
      ev.preventDefault();
      giveBtn.classList.add("drag-over");
    }
  });
  giveBtn.addEventListener("dragleave", () => giveBtn.classList.remove("drag-over"));
  giveBtn.addEventListener("drop", (ev) => {
    ev.preventDefault();
    giveBtn.classList.remove("drag-over");
    if (isBusy || !dragState || dragState.source !== "inv") return;
    openGiveModalForSlot(dragState.slot, dragState.shiftHalf || Boolean(ev.shiftKey));
  });

  // Aksi Tombol Dock
  qtyInputEl.addEventListener("focus", () => qtyInputEl.select());
  useBtn.addEventListener("click", () => {
    if (selectedSlot >= 0) triggerUse(selectedSlot);
    else showFeedback(false, "Pilih atau seret item ke tombol Pakai.");
  });
  giveBtn.addEventListener("click", () => {
    if (selectedSlot >= 0) openGiveModalForSlot(selectedSlot, false);
    else showFeedback(false, "Pilih atau seret item ke tombol Berikan.");
  });
  closeBtn.addEventListener("click", () => emitCef("inv:close"));
  shortcutInfoBtn.addEventListener("click", () => {
    closeContextMenu();
    shortcutsModalEl.classList.toggle("hidden");
  });

  // Tab panel kanan (saat loker terbuka)
  tabStorageBtn.addEventListener("click", () => setRightMode("storage"));
  tabMainBtn.addEventListener("click", () => setRightMode("ground"));

  // Aksi Menu Konteks (RMB)
  ctxUseBtn.addEventListener("click", () => {
    if (ctxTarget && ctxTarget.kind === "inv") triggerUse(ctxTarget.slot);
  });
  ctxGiveBtn.addEventListener("click", () => {
    if (ctxTarget && ctxTarget.kind === "inv") openGiveModalForSlot(ctxTarget.slot, false);
  });
  ctxSplitBtn.addEventListener("click", () => {
    if (!ctxTarget || ctxTarget.kind !== "inv") return;
    const item = itemsBySlot.get(ctxTarget.slot);
    if (!item || item.qty < 2) return;
    const dst = findFirstEmptySlot(itemsBySlot, MAX_SLOTS);
    if (dst < 0) {
      showFeedback(false, "Tidak ada slot kosong untuk memisah tumpukan.");
      closeContextMenu();
      return;
    }
    const typed = parseInt(String(qtyInputEl.value || "").trim(), 10);
    const splitQty = Number.isInteger(typed) && typed >= 1 && typed < item.qty
      ? typed
      : Math.max(1, Math.floor(item.qty / 2));
    triggerMove(ctxTarget.slot, dst, splitQty);
  });
  ctxMoveStorageBtn.addEventListener("click", () => {
    if (!ctxTarget || ctxTarget.kind !== "inv" || activeStorageId <= 0) return;
    const item = itemsBySlot.get(ctxTarget.slot);
    if (!item) return;
    const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: item.qty });
    triggerStorageDeposit(ctxTarget.slot, -1, qty);
  });
  ctxWithdrawBtn.addEventListener("click", () => {
    if (!ctxTarget || ctxTarget.kind !== "storage") return;
    const item = storageItemsBySlot.get(ctxTarget.slot);
    if (!item) return;
    const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: item.qty });
    triggerStorageWithdraw(ctxTarget.slot, -1, qty);
  });
  ctxWithdrawHalfBtn.addEventListener("click", () => {
    if (!ctxTarget || ctxTarget.kind !== "storage") return;
    const item = storageItemsBySlot.get(ctxTarget.slot);
    if (!item || item.qty < 2) return;
    triggerStorageWithdraw(ctxTarget.slot, -1, Math.max(1, Math.floor(item.qty / 2)));
  });
  ctxPickupBtn.addEventListener("click", () => {
    if (ctxTarget && ctxTarget.kind === "ground" && ctxTarget.dropId > 0) {
      triggerPickup(ctxTarget.dropId);
    }
  });
  dropBtn.addEventListener("click", () => {
    const slot = ctxTarget && ctxTarget.kind === "inv" ? ctxTarget.slot : selectedSlot;
    if (slot < 0) return;
    const item = itemsBySlot.get(slot);
    if (!item) return;
    const qty = resolveTransferAmount({ rawInput: qtyInputEl.value, stackQty: item.qty });
    triggerDrop(slot, qty);
  });

  // Aksi Modal Berikan & Pintasan
  giveCloseBtn.addEventListener("click", closeGiveModal);
  giveModalEl.addEventListener("click", (ev) => {
    if (ev.target === giveModalEl) closeGiveModal();
  });
  giveHalfBtn.addEventListener("click", () => {
    const item = itemsBySlot.get(giveSourceSlot);
    if (item) giveQtyInputEl.value = String(Math.max(1, Math.floor(item.qty / 2)));
  });
  giveAllBtn.addEventListener("click", () => {
    const item = itemsBySlot.get(giveSourceSlot);
    if (item) giveQtyInputEl.value = String(item.qty);
  });
  giveRefreshBtn.addEventListener("click", () => {
    emitCef("inv:req_nearby_players");
  });

  shortcutsCloseBtn.addEventListener("click", closeShortcutsModal);
  shortcutsModalEl.addEventListener("click", (ev) => {
    if (ev.target === shortcutsModalEl) closeShortcutsModal();
  });

  // Tutup context menu saat klik di luar
  document.addEventListener("click", (ev) => {
    if (!ctxMenuEl.classList.contains("hidden") && !ctxMenuEl.contains(ev.target)) {
      closeContextMenu();
    }
  });
  document.addEventListener("contextmenu", (ev) => {
    if (!ev.target.closest(".slot")) {
      ev.preventDefault();
      closeContextMenu();
    }
  });

  // ESC bertingkat & pintasan tombol 1–5 untuk Hotbar saat tidak mengetik di kolom input
  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      if (!ctxMenuEl.classList.contains("hidden")) {
        closeContextMenu();
        return;
      }
      if (!giveModalEl.classList.contains("hidden")) {
        closeGiveModal();
        return;
      }
      if (!shortcutsModalEl.classList.contains("hidden")) {
        closeShortcutsModal();
        return;
      }
      emitCef("inv:close");
      return;
    }

    if (!e.ctrlKey && !e.altKey && !e.shiftKey && e.key >= "1" && e.key <= "5") {
      const activeTag = document.activeElement ? document.activeElement.tagName : "";
      if (activeTag === "INPUT" || activeTag === "TEXTAREA" || (document.activeElement && document.activeElement.isContentEditable)) {
        return;
      }
      if (!giveModalEl.classList.contains("hidden") || !shortcutsModalEl.classList.contains("hidden")) {
        return;
      }
      const hotbarSlot = Number(e.key) - 1;
      if (itemsBySlot.has(hotbarSlot)) {
        selectedSlot = hotbarSlot;
        triggerUse(hotbarSlot);
      }
    }
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) {
      emitCef("inv:close");
    }
  });

  let playerCash = 0;
  const cashItemAmountEl = document.getElementById("cashItemAmount");
  const giveCashBtnEl = document.getElementById("giveCashBtn");

  function updateCashDisplay() {
    if (cashItemAmountEl) {
      const formatted = Math.max(0, Math.trunc(playerCash)).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
      cashItemAmountEl.textContent = `$${formatted}`;
    }
    if (giveCashBtnEl) {
      giveCashBtnEl.disabled = isBusy || playerCash <= 0;
    }
  }

  if (giveCashBtnEl) {
    giveCashBtnEl.addEventListener("click", () => {
      if (playerCash <= 0) {
        showFeedback(false, "Anda tidak memiliki uang tunai untuk diberikan.");
        return;
      }
      closeContextMenu();
      giveSourceSlot = -999;
      giveQtyInputEl.max = String(playerCash);
      giveQtyInputEl.value = String(Math.min(playerCash, 100));
      giveItemSummaryEl.textContent = `Uang Tunai (Cash: $${playerCash.toLocaleString("id-ID")}) — masukkan nominal lalu klik pemain tujuan`;
      giveModalEl.classList.remove("hidden");
      emitCef("inv:req_nearby_players");
      renderNearbyPlayersList();
    });
  }

  onCef("inv:cash", (cashVal) => {
    playerCash = Math.max(0, Number(cashVal) || 0);
    updateCashDisplay();
  });

  onCef("inv:player_meta", (rpName) => {
    const clean = String(rpName || "").trim();
    if (clean) {
      playerNameHeading.textContent = clean.toUpperCase();
    }
  });

  let catalogChunkAcc = null;
  onCef("inv:catalog", (payload) => {
    const parsed = parseCatalogPayload(String(payload || ""));
    if (parsed.size > 0) {
      catalog = parsed;
      render();
    }
  });

  onCef("inv:catalog_chunk", (isFirst, isLast, payload) => {
    const firstFlag = isFirst === true || isFirst === 1 || isFirst === "true" || isFirst === "1";
    const lastFlag = isLast === true || isLast === 1 || isLast === "true" || isLast === "1";
    if (firstFlag || !catalogChunkAcc) {
      catalogChunkAcc = new Map();
    }
    const parsed = parseCatalogPayload(String(payload || ""));
    for (const [id, def] of parsed.entries()) {
      catalogChunkAcc.set(id, def);
    }
    if (lastFlag && catalogChunkAcc.size > 0) {
      catalog = catalogChunkAcc;
      catalogChunkAcc = null;
      render();
    }
  });

  onCef("inv:sync", (payload, weightGram, maxW) => {
    isBusy = false;
    itemsBySlot = parseInventoryPayload(String(payload || ""), MAX_SLOTS);
    curWeightGram = Number.isFinite(Number(weightGram)) && weightGram !== undefined ? Number(weightGram) : calcFallbackWeight();
    maxWeightGram = Number.isFinite(Number(maxW)) && Number(maxW) > 0 ? Number(maxW) : DEFAULT_MAX_WEIGHT_GRAM;
    if (!itemsBySlot.has(selectedSlot)) selectedSlot = -1;
    render();
  });

  onCef("inv:nearby_drops", (payload) => {
    nearbyDrops = parseNearbyDropsPayload(String(payload || ""));
    renderGroundGrid();
    renderSecondaryHeader();
  });

  onCef("inv:nearby_players", (payload) => {
    nearbyPlayers = parseNearbyPlayersPayload(String(payload || ""));
    ctxNearbyBadgeEl.textContent = `${nearbyPlayers.length} dekat`;
    if (!giveModalEl.classList.contains("hidden")) {
      renderNearbyPlayersList();
    }
  });

  onCef("inv:storage_sync", (storageId, label, maxSlots, curW, maxW, slotsEncoded) => {
    isBusy = false;
    activeStorageId = Number(storageId) || 0;
    if (activeStorageId > 0) {
      storageLabel = String(label || "Loker Penyimpanan");
      storageMaxSlots = Math.min(30, Math.max(1, Number(maxSlots) || 20));
      storageCurWeight = Math.max(0, Number(curW) || 0);
      storageMaxWeight = Math.max(1000, Number(maxW) || 50000);
      storageItemsBySlot = parseInventoryPayload(String(slotsEncoded || ""), storageMaxSlots);
      secondaryTabsEl.classList.remove("hidden");
      setRightMode("storage");
    } else {
      secondaryTabsEl.classList.add("hidden");
      setRightMode("ground");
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
    simulateServerEvent("inv:player_meta", "Bent Cassano", 0);
    simulateServerEvent("inv:sync", "0:1:Air Mineral:4|1:2:Nasi Goreng:2|5:7:Perban Medis:3|7:8:Kotak Perkakas:1", 3650, 20000);
    simulateServerEvent("inv:nearby_drops", "101~5~2~85|102~6~1~140");
    simulateServerEvent("inv:nearby_players", "2~14~Prabu Sapu~115|5~29~Budi Santoso~240");
  } else {
    emitCef("inv:ui_ready");
  }
}

if (typeof document !== "undefined" && document.getElementById("grid")) {
  initInventoryApp();
}
