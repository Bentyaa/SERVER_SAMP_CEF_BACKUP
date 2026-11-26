/**
 * Inventory UI Controller (Opsi Inv-A — 100% Vanilla ES Modules, tanpa kode GPL)
 * Ikon item lokal di ./images/ oleh yaroph (free-use).
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

const MAX_SLOTS = 20;

const ITEM_VISUALS = {
  1: { img: "./images/water.png", desc: "Menambah +10 HP saat diminum." },
  2: { img: "./images/burger.png", desc: "Menambah +25 HP saat dimakan." },
  3: { img: "./images/medikit.png", desc: "Memulihkan +50 HP luka berat." },
  4: { img: "./images/armour.png", desc: "Menambah +50 Armor pelindung." },
};

const gridEl = document.getElementById("grid");
const hotbarEl = document.getElementById("hotbar");
const slotSummaryEl = document.getElementById("slotSummary");
const previewIconEl = document.getElementById("previewIcon");
const previewPlaceholderEl = document.getElementById("previewPlaceholder");
const selectedNameEl = document.getElementById("selectedName");
const selectedMetaEl = document.getElementById("selectedMeta");
const qtyInputEl = document.getElementById("qtyInput");
const useBtn = document.getElementById("useBtn");
const dropBtn = document.getElementById("dropBtn");
const closeBtn = document.getElementById("closeBtn");
const feedbackEl = document.getElementById("feedback");
const mockBannerEl = document.getElementById("mockBanner");

let itemsBySlot = new Map();
let selectedSlot = -1;

// Format payload ringan dari Pawn: "slot:itemId:nama:qty|slot:itemId:nama:qty"
function parseInventoryPayload(serialized) {
  const map = new Map();
  if (!serialized || typeof serialized !== "string") return map;
  for (const entry of serialized.split("|").filter(Boolean)) {
    const [slotStr, itemIdStr, name, qtyStr] = entry.split(":");
    const slot = Number(slotStr);
    const itemId = Number(itemIdStr);
    const qty = Number(qtyStr);
    if (Number.isInteger(slot) && slot >= 0 && slot < MAX_SLOTS && qty > 0) {
      map.set(slot, { slot, itemId, name: name || "Item", qty });
    }
  }
  return map;
}

function getIconForItem(itemId) {
  return ITEM_VISUALS[itemId]?.img || "";
}

function getDescForItem(itemId) {
  return ITEM_VISUALS[itemId]?.desc || "Item penyimpanan karakter.";
}

function renderHotbar() {
  hotbarEl.innerHTML = "";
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

function renderSelection() {
  const current = itemsBySlot.get(selectedSlot);
  if (!current) {
    selectedSlot = -1;
    previewIconEl.classList.add("hidden");
    previewPlaceholderEl.classList.remove("hidden");
    selectedNameEl.textContent = "Belum Ada Item";
    selectedMetaEl.textContent = "Pilih salah satu slot di kiri untuk melihat detail & aksi.";
    qtyInputEl.value = "1";
    qtyInputEl.max = "1";
    useBtn.disabled = true;
    dropBtn.disabled = true;
    return;
  }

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

  selectedNameEl.textContent = current.name;
  selectedMetaEl.textContent = `Slot #${current.slot + 1} • Jumlah: x${current.qty}. ${getDescForItem(current.itemId)}`;
  qtyInputEl.max = String(current.qty);
  if (Number(qtyInputEl.value) > current.qty || Number(qtyInputEl.value) < 1) {
    qtyInputEl.value = "1";
  }
  useBtn.disabled = false;
  dropBtn.disabled = false;
}

function render() {
  gridEl.innerHTML = "";
  slotSummaryEl.textContent = `${itemsBySlot.size} / ${MAX_SLOTS} slot terisi`;

  for (let i = 0; i < MAX_SLOTS; i += 1) {
    const item = itemsBySlot.get(i);
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = `slot${item ? "" : " empty"}${selectedSlot === i ? " selected" : ""}`;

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

      btn.addEventListener("click", () => {
        selectedSlot = i;
        render();
      });

      btn.addEventListener("dblclick", () => {
        selectedSlot = i;
        triggerUse(i);
      });
    } else {
      btn.disabled = true;
    }

    gridEl.appendChild(btn);
  }

  renderSelection();
  renderHotbar();
}

function triggerUse(slot) {
  emitCef("inv:use", slot);
  if (!isCefRuntime()) {
    const item = itemsBySlot.get(slot);
    if (!item) return;
    item.qty -= 1;
    if (item.qty <= 0) itemsBySlot.delete(slot);
    simulateServerEvent("inv:feedback", `Menggunakan ${item.name} (simulasi mock).`);
    render();
  }
}

function triggerDrop(slot, amount) {
  emitCef("inv:drop", slot, amount);
  if (!isCefRuntime()) {
    const item = itemsBySlot.get(slot);
    if (!item) return;
    const dropQty = Math.min(item.qty, Math.max(1, amount));
    item.qty -= dropQty;
    if (item.qty <= 0) itemsBySlot.delete(slot);
    simulateServerEvent("inv:feedback", `Membuang ${dropQty}x ${item.name} (simulasi mock).`);
    render();
  }
}

useBtn.addEventListener("click", () => {
  if (selectedSlot < 0) return;
  triggerUse(selectedSlot);
});

dropBtn.addEventListener("click", () => {
  if (selectedSlot < 0) return;
  const amount = Math.max(1, parseInt(qtyInputEl.value, 10) || 1);
  triggerDrop(selectedSlot, amount);
});

closeBtn.addEventListener("click", () => emitCef("inv:close"));

window.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    emitCef("inv:close");
  }
});

onCef("cef:escape_menu", (visible) => {
  if (!visible) {
    emitCef("inv:close");
  }
});

onCef("inv:sync", (payload) => {
  itemsBySlot = parseInventoryPayload(String(payload || ""));
  if (!itemsBySlot.has(selectedSlot)) selectedSlot = -1;
  render();
});

onCef("inv:feedback", (msg) => {
  const text = String(msg || "");
  feedbackEl.textContent = text;
  feedbackEl.classList.toggle("hidden", !text);
});

if (!isCefRuntime()) {
  mockBannerEl.classList.remove("hidden");
  simulateServerEvent("inv:sync", "0:1:Air Mineral:3|1:2:Nasi Goreng:2|2:3:Kotak P3K:1|3:4:Rompi Anti Peluru:1");
} else {
  emitCef("inv:ui_ready");
}
