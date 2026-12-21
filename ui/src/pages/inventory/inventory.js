import { emitCef, isCefRuntime, onCef } from '../../bridge/cef-bridge.js';

import { showItemDelta as delta } from '../../shared/item-delta.js';
import { parseShopItemsPayload, purchaseQuantity } from '../shop/shop.js';

export const MAX_SLOTS = 50;
export const HOTBAR_SLOTS = 5;
export const GROUND_GRID_SLOTS = 50;
export const DEFAULT_MAX_WEIGHT_GRAM = 85000;

// Whitelist eksplisit seluruh ikon terverifikasi di ./images/
export const ICON_URL_MAP = Object.freeze({
  water: './images/water.png',
  burger: './images/burger.png',
  medikit: './images/medikit.png',
  armour: './images/armour.png',
  sprunk: './images/sprunk.png',
  burger_chicken: './images/burger_chicken.png',
  bandage: './images/bandage.png',
  advancedkit: './images/advancedkit.png',
  money: './images/money.png',
  black_money: './images/black_money.png',
  card_id: './images/card_id.png',
  driver_license: './images/driver_license.png',
  healt_license: './images/healt_license.png',
  hunting_license: './images/hunting_license.png',
  weed: './images/weed.png',
  meth: './images/meth.png',
  cocaine: './images/cocaine.png',
  scrapmetal: './images/scrapmetal.png',
  garbage: './images/garbage.png',
  paperbag: './images/paperbag.png',
  weapon_wrench: './images/WEAPON_WRENCH.png',
  phone: './images/phone.png',
  radio: './images/radio.png',
  lockpick: './images/lockpick.png',
  carkey: './images/carkey.png',
  crushed_stone: './images/crushed_stone.png',
  furnace_stone: './images/furnace_stone.png',
  iron_ingot: './images/iron_ingot.png',
  gold_ingot: './images/gold_ingot.png',
  wood_log: './images/wood_log.png',
  wood_plank: './images/wood_plank.png',
  uranium_ore: './images/uranium_ore.png',
  uranium: './images/uranium.png',
  venison: './images/venison.png',
  deer_pelt: './images/deer_pelt.png',
});

export function resolveIconPath(iconFile) {
  const raw = String(iconFile || '')
    .trim()
    .toLowerCase();
  if (!raw || /[\\/:]|\.\./.test(raw)) {
    return '';
  }
  const stem = raw.endsWith('.png') ? raw.slice(0, -4) : raw;
  if (!Object.prototype.hasOwnProperty.call(ICON_URL_MAP, stem)) {
    return '';
  }
  return ICON_URL_MAP[stem];
}

export function formatWeightKg(grams) {
  const safe = Math.max(0, Number(grams) || 0);
  return `${(safe / 1000).toFixed(2).replace('.', ',')} kg`;
}

export function formatSlotWeight(grams) {
  const safe = Math.max(0, Number(grams) || 0);
  if (safe >= 1000) {
    return `${(safe / 1000).toFixed(2).replace('.', ',')}kg`;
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
  const parsed = parseInt(String(rawInput ?? '').trim(), 10);
  if (!Number.isInteger(parsed) || parsed <= 0) {
    return maxQty;
  }
  return Math.min(maxQty, parsed);
}

/**
 * Mencari slot kosong pertama pada tas (prioritas slot tas utama 5..49 lalu hotbar 0..4,
 * atau berurutan dari 0..49) untuk aksi Split dari menu klik kanan.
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
  if (!serialized || typeof serialized !== 'string') return map;
  for (const raw of serialized.split('|').filter(Boolean)) {
    const parts = raw.split('~');
    if (parts.length < 8) continue;
    const id = Number(parts[0]);
    const maxStack = Number(parts[4]);
    const weightGram = Number(parts[5]);
    if (!Number.isInteger(id) || id <= 0) continue;
    map.set(id, {
      id,
      code: String(parts[1] || ''),
      name: String(parts[2] || 'Item'),
      category: String(parts[3] || 'misc'),
      maxStack: Number.isInteger(maxStack) && maxStack > 0 ? maxStack : 1,
      weightGram: Number.isInteger(weightGram) && weightGram >= 0 ? weightGram : 0,
      iconFile: String(parts[6] || ''),
      desc: String(parts[7] || ''),
      droppable: parts.length > 8 ? parts[8] !== '0' : true,
      storable: parts.length > 9 ? parts[9] !== '0' : true,
      usable: parts.length > 10 ? parts[10] !== '0' : true,
    });
  }
  return map;
}

// Format dari Pawn: "slot:itemId:nama:qty|..."
export function parseInventoryPayload(serialized, maxSlots = MAX_SLOTS) {
  const map = new Map();
  if (!serialized || typeof serialized !== 'string') return map;
  for (const entry of serialized.split('|').filter(Boolean)) {
    const parts = entry.split(':');
    if (parts.length < 4) continue;
    const slot = Number(parts[0]);
    const itemId = Number(parts[1]);
    const qty = Number(parts[parts.length - 1]);
    const name = parts.slice(2, -1).join(':');
    if (
      Number.isInteger(slot) &&
      slot >= 0 &&
      slot < maxSlots &&
      Number.isInteger(itemId) &&
      itemId > 0 &&
      Number.isInteger(qty) &&
      qty > 0
    ) {
      map.set(slot, { slot, itemId, name: name || 'Item', qty });
    }
  }
  return map;
}

// Format dari Pawn: "dropId~itemId~qty~distCm|..."
export function parseNearbyDropsPayload(serialized) {
  const list = [];
  if (!serialized || typeof serialized !== 'string') return list;
  for (const entry of serialized.split('|').filter(Boolean)) {
    const [dropIdStr, itemIdStr, qtyStr, distCmStr, pos] = entry.split('~');
    const dropId = Number(dropIdStr);
    const itemId = Number(itemIdStr);
    const qty = Number(qtyStr);
    const distCm = Number(distCmStr);
    if (
      Number.isInteger(dropId) &&
      dropId > 0 &&
      Number.isInteger(itemId) &&
      itemId > 0 &&
      Number.isInteger(qty) &&
      qty > 0
    ) {
      list.push({
        dropId,
        itemId,
        qty,
        ...(pos != null && Number.isInteger(+pos) && +pos >= 0 && +pos < 50 ? { slot: +pos } : {}),
        distMeters: Number.isFinite(distCm) && distCm >= 0 ? distCm / 100 : 0,
      });
    }
  }
  return list;
}

// Format dari Pawn: "playerId~charId~rpName~distCm|..."
export function parseNearbyPlayersPayload(serialized) {
  const list = [];
  if (!serialized || typeof serialized !== 'string') return list;
  for (const entry of serialized.split('|').filter(Boolean)) {
    const parts = entry.split('~');
    if (parts.length < 4) continue;
    const playerId = Number(parts[0]);
    const charId = Number(parts[1]);
    const distCm = Number(parts[parts.length - 1]);
    const name = parts.slice(2, -1).join('~').trim();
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

const slot = (container, index) => (index < 0 ? -1 : index + (container === 'personal' ? 5 : 0));

// Personal slots follow the five hotbar slots in character_inventory.
// -1 requests server-side stack/slot selection for Ctrl-click.
export function transferEvent({ from, i, to, j, item, half, rawInput, shop, storage }) {
  if (!item || (from === to && i === j)) return null;
  const n = resolveTransferAmount({ rawInput, stackQty: item.count, shiftHalf: half });
  const src = slot(from, i),
    dst = slot(to, j);
  if (from === 'ground') {
    if (to === 'ground')
      return shop ? null : ['inv:right_move', Number(storage) || 0, storage ? i : item.dropId, j, item.itemId, n];
    if (shop) {
      const qty = purchaseQuantity(rawInput);
      if (!Number.isInteger(qty) || qty < 1 || qty > 20 || (item.stock >= 0 && qty > item.stock)) return null;
      return ['shop:buy', item.shopItemId, String(qty), half ? 'bank' : 'cash', dst];
    }
    return storage ? ['inv:storage_withdraw', i, dst, n] : ['inv:pickup', item.dropId, dst, n];
  }
  if (to === 'ground') {
    if (shop) return null;
    return storage ? ['inv:storage_deposit', src, j, n] : ['inv:drop', src, n, j];
  }
  return ['inv:move', src, dst, n];
}

export function canToggleInventory(active, blocked) {
  return !blocked && !active?.isContentEditable && !['INPUT', 'TEXTAREA', 'SELECT'].includes(active?.tagName);
}

export function initInventoryApp() {
  const shop = location.hash === '#shop';
  const inventoryState = {
    playerName: '',
    maxPersonalWeight: 85.0,
    maxGroundWeight: 85.0,
    hotbar: Array(5).fill(null),
    personal: Array(45).fill(null), // 5 kolom x 9 baris
    ground: Array(50).fill(null), // 5 kolom x 10 baris
    selectedSlot: null,
    contextTarget: null,
    pendingGive: null,
    nearbyPlayers: [],
  };

  let dragSource = null;

  // DOM Element References
  const hotbarGridEl = document.getElementById('hotbarGrid');
  const personalGridEl = document.getElementById('personalGrid');
  const groundGridEl = document.getElementById('groundGrid');
  const personalWeightTextEl = document.getElementById('personalWeightText');
  const personalWeightBarEl = document.getElementById('personalWeightBar');
  const groundWeightTextEl = document.getElementById('groundWeightText');
  const amountInputEl = document.getElementById('amountInput');
  const btnBottomUseEl = document.getElementById('btnBottomUse');
  const btnBottomGiveEl = document.getElementById('btnBottomGive');
  const btnShortcutInfoEl = document.getElementById('btnShortcutInfo');
  const shortcutsModalBackdropEl = document.getElementById('shortcutsModalBackdrop');
  const contextMenuEl = document.getElementById('contextMenu');
  const itemTooltipEl = document.getElementById('itemTooltip');
  const giveModalBackdropEl = document.getElementById('giveModalBackdrop');
  const nearbyPlayersListEl = document.getElementById('nearbyPlayersList');
  const giveItemSummaryEl = document.getElementById('giveItemSummary');
  const closeGiveModalBtnEl = document.getElementById('closeGiveModalBtn');
  const nuiToastEl = document.getElementById('nuiToast');

  let toastTimeout = null;

  /**
   * Show non-blocking notification toast
   */
  function showToast(message) {
    if (!nuiToastEl) return;
    nuiToastEl.textContent = message;
    nuiToastEl.classList.add('show');
    clearTimeout(toastTimeout);
    toastTimeout = setTimeout(() => {
      nuiToastEl.classList.remove('show');
    }, 2400);
  }
  function formatItemWeight(totalKg) {
    if (totalKg < 1) {
      return `${Math.round(totalKg * 1000)}g`;
    }
    return `${totalKg.toFixed(2).replace(/\.00$/, '')}kg`;
  }

  /**
   * Show / Position / Hide Item Hover Tooltip
   */
  function showItemTooltip(item, clientX, clientY) {
    if (!item || contextMenuEl.classList.contains('active') || dragSource) {
      hideItemTooltip();
      return;
    }

    const unitWeight = formatItemWeight(item.weight || 0);
    const totalWeight = formatItemWeight((item.weight || 0) * (item.count || 1));
    const durability = typeof item.durability === 'number' ? item.durability : 100;
    const description = item.description || 'Barang bawaan standar di dalam inventory.';

    itemTooltipEl.replaceChildren();
    const header = add(itemTooltipEl, 'tooltip-header');
    add(header, 'tooltip-title', item.label);
    add(header, 'tooltip-weight', totalWeight);
    add(itemTooltipEl, 'tooltip-desc', description);
    const meta = add(itemTooltipEl, 'tooltip-meta');
    for (const [label, value] of [
      ['Jumlah:', item.count + 'x'],
      ['Berat Satuan:', unitWeight],
      ['Kondisi:', durability + '%'],
      ['Serial:', item.serial],
    ]) {
      if (!value) continue;
      const row = add(meta, 'tooltip-meta-row');
      add(row, 'tooltip-meta-label', label);
      add(row, '', value);
    }
    itemTooltipEl.classList.add('visible');
    positionItemTooltip(clientX, clientY);
  }

  function positionItemTooltip(clientX, clientY) {
    const rect = itemTooltipEl.getBoundingClientRect();
    const offset = 14;
    let left = clientX + offset;
    let top = clientY + offset;

    if (left + rect.width > window.innerWidth - 10) {
      left = clientX - rect.width - offset;
    }
    if (top + rect.height > window.innerHeight - 10) {
      top = clientY - rect.height - offset;
    }

    itemTooltipEl.style.left = `${Math.max(8, left)}px`;
    itemTooltipEl.style.top = `${Math.max(8, top)}px`;
  }

  function hideItemTooltip() {
    itemTooltipEl.classList.remove('visible');
  }

  /**
   * Recalculate and render Personal & Ground total weights
   */
  function updateWeightDisplays() {
    let personalTotal = 0;
    inventoryState.hotbar.forEach((item) => {
      if (item) personalTotal += (item.weight || 0) * (item.count || 1);
    });
    inventoryState.personal.forEach((item) => {
      if (item) personalTotal += (item.weight || 0) * (item.count || 1);
    });

    let groundTotal = 0;
    inventoryState.ground.forEach((item) => {
      if (item) groundTotal += (item.weight || 0) * (item.count || 1);
    });

    if (inventoryState.weightGram != null) personalTotal = inventoryState.weightGram / 1000;
    personalWeightTextEl.textContent = `${personalTotal.toFixed(2)} / ${inventoryState.maxPersonalWeight} KG`;
    groundWeightTextEl.textContent = `${groundTotal.toFixed(2)} / ${inventoryState.maxGroundWeight} KG`;

    const pct = Math.min(100, (personalTotal / inventoryState.maxPersonalWeight) * 100);
    personalWeightBarEl.style.width = `${pct}%`;
  }

  /**
   * Create an interactive inventory slot element (with Drag & Drop, Right-Click, Shortcuts)
   */
  function createSlotElement(container, index, item) {
    const slotEl = document.createElement('div');
    slotEl.className = 'inv-slot';
    slotEl.dataset.container = container;
    slotEl.dataset.index = index;

    if (
      inventoryState.selectedSlot &&
      inventoryState.selectedSlot.container === container &&
      inventoryState.selectedSlot.index === index
    ) {
      slotEl.classList.add('selected-slot');
    }

    if (item) {
      slotEl.classList.add('has-item');
      slotEl.draggable = true;

      const totalWeight = (item.weight || 0) * (item.count || 1);
      const durability = typeof item.durability === 'number' ? item.durability : 100;
      const barColor = item.barColor || (durability > 50 ? '#eab308' : '#ef4444');

      const top = add(slotEl, 'slot-top');
      if (item.shopItemId) {
        add(top, '', '$' + item.price);
        if (item.stock === 0) {
          slotEl.classList.add('sold-out');
          add(top, '', 'HABIS');
        }
      } else {
        add(top, '', item.count + 'x');
        add(top, 'slot-weight', formatItemWeight(totalWeight));
      }
      icon(add(slotEl, 'slot-item-visual'), item);
      const bottom = add(slotEl, 'slot-bottom');
      add(bottom, 'slot-label', item.label);
      const fill = add(add(bottom, 'slot-durability-bar'), 'slot-durability-fill');
      fill.style.width = durability + '%';
      fill.style.background = barColor;
      // Drag Start
      slotEl.addEventListener('dragstart', (e) => {
        hideContextMenu();
        hideItemTooltip();
        dragSource = { container, index, half: e.shiftKey, itemId: item.itemId };
        if (e.dataTransfer) {
          e.dataTransfer.effectAllowed = 'move';
          e.dataTransfer.setData('text/plain', `${container}:${index}`);
        }
        setTimeout(() => {
          slotEl.style.opacity = '0.5';
        }, 0);
      });

      // Hover Tooltip Events
      slotEl.addEventListener('mouseenter', (e) => {
        showItemTooltip(item, e.clientX, e.clientY);
      });

      slotEl.addEventListener('mousemove', (e) => {
        if (itemTooltipEl.classList.contains('visible')) {
          positionItemTooltip(e.clientX, e.clientY);
        }
      });

      slotEl.addEventListener('mouseleave', () => {
        hideItemTooltip();
      });

      // Drag End
      slotEl.addEventListener('dragend', () => {
        slotEl.style.opacity = '1';
        dragSource = null;
        document.querySelectorAll('.inv-slot.drag-over').forEach((el) => el.classList.remove('drag-over'));
      });

      // Left Click & Modifier Shortcuts (ALT+LMB, CTRL+LMB, CTRL+SHIFT+LMB)
      slotEl.addEventListener('click', (e) => {
        e.stopPropagation();
        hideContextMenu();
        inventoryState.selectedSlot = { container, index };

        if (e.altKey) {
          renderInventory();
          executeItemAction('use', { container, index });
          return;
        }

        if (e.ctrlKey && e.shiftKey) {
          fastMoveItem(container, index, true);
          return;
        }

        if (e.ctrlKey) {
          fastMoveItem(container, index, false);
          return;
        }

        renderInventory();
      });

      // Right-Click Context Menu (USE, GIVE, DROP)
      slotEl.addEventListener('contextmenu', (e) => {
        e.preventDefault();
        e.stopPropagation();
        hideItemTooltip();
        inventoryState.selectedSlot = { container, index };
        if (container === 'ground') return;
        inventoryState.contextTarget = { container, index };
        renderInventory();
        openContextMenu(e.clientX, e.clientY, item);
      });
    } else {
      // Empty Hotbar Slot Watermark Number (1-5)
      if (container === 'hotbar') {
        add(slotEl, 'hotbar-slot-number', index + 1);
      }

      slotEl.addEventListener('click', () => {
        hideContextMenu();
        inventoryState.selectedSlot = null;
        renderInventory();
      });
    }

    // Drop Target Handlers (Every slot accepts drops)
    slotEl.addEventListener('dragover', (e) => {
      e.preventDefault();
      slotEl.classList.add('drag-over');
    });

    slotEl.addEventListener('dragleave', () => {
      slotEl.classList.remove('drag-over');
    });

    slotEl.addEventListener('drop', (e) => {
      e.preventDefault();
      slotEl.classList.remove('drag-over');
      if (!dragSource) return;
      const from = { ...dragSource };
      dragSource = null;
      if (inventoryState[from.container][from.index]?.itemId === from.itemId)
        handleSlotDrop(from.container, from.index, container, index, e.shiftKey || from.half);
    });

    return slotEl;
  }

  /**
   * Render all inventory grids (Hotbar, Personal, Ground) and weights
   */
  function renderInventory() {
    hideItemTooltip();
    hotbarGridEl.replaceChildren();
    inventoryState.hotbar.forEach((item, idx) => {
      hotbarGridEl.appendChild(createSlotElement('hotbar', idx, item));
    });

    personalGridEl.replaceChildren();
    inventoryState.personal.forEach((item, idx) => {
      personalGridEl.appendChild(createSlotElement('personal', idx, item));
    });

    groundGridEl.replaceChildren();
    inventoryState.ground.forEach((item, idx) => {
      groundGridEl.appendChild(createSlotElement('ground', idx, item));
    });

    updateWeightDisplays();
  }

  /**
   * Context Menu Helpers (Right-Click)
   */
  function openContextMenu(clientX, clientY, item) {
    const weaponOnlyItems = contextMenuEl.querySelectorAll('.weapon-only');
    weaponOnlyItems.forEach((el) => {
      el.style.display = item.type === 'weapon' ? 'block' : 'none';
    });

    contextMenuEl.classList.add('active');
    const menuRect = contextMenuEl.getBoundingClientRect();
    const posX = Math.min(clientX, window.innerWidth - menuRect.width - 10);
    const posY = Math.min(clientY, window.innerHeight - menuRect.height - 10);
    contextMenuEl.style.left = `${Math.max(8, posX)}px`;
    contextMenuEl.style.top = `${Math.max(8, posY)}px`;
  }

  function hideContextMenu() {
    contextMenuEl.classList.remove('active');
    inventoryState.contextTarget = null;
  }

  contextMenuEl.querySelectorAll('.context-item').forEach((btn) => {
    btn.addEventListener('click', (e) => {
      e.stopPropagation();
      const action = btn.dataset.action;
      const target = inventoryState.contextTarget;
      hideContextMenu();
      if (target) {
        executeItemAction(action, target);
      }
    });
  });

  document.addEventListener('click', () => {
    hideContextMenu();
  });
  function openGiveModal(target, item, requestedQty) {
    inventoryState.pendingGive = { target, item, count: requestedQty };
    giveItemSummaryEl.textContent = `${requestedQty}x ${item.label}`;
    nearbyPlayersListEl.replaceChildren();

    const players = Array.isArray(inventoryState.nearbyPlayers) ? inventoryState.nearbyPlayers : [];
    if (players.length === 0) {
      add(nearbyPlayersListEl, 'empty', 'Tidak ada pemain di sekitar Anda.');
    } else {
      players.forEach((player) => {
        const btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'nearby-player-btn';

        const group = add(btn, 'player-info');
        add(group, 'player-id-badge', 'ID: ' + player.playerId);
        add(group, 'player-name', player.name);
        add(btn, 'distance', player.distMeters.toFixed(1) + 'm');

        btn.addEventListener('click', () => confirmGiveToPlayer(player));
        nearbyPlayersListEl.appendChild(btn);
      });
    }

    giveModalBackdropEl.classList.add('active');
  }

  function closeGiveModal() {
    giveModalBackdropEl.classList.remove('active');
    inventoryState.pendingGive = null;
  }
  closeGiveModalBtnEl.addEventListener('click', closeGiveModal);
  giveModalBackdropEl.addEventListener('click', (e) => {
    if (e.target === giveModalBackdropEl) closeGiveModal();
  });
  btnBottomUseEl.addEventListener('click', () => {
    if (!inventoryState.selectedSlot) {
      showToast('Pilih item terlebih dahulu.');
      return;
    }
    executeItemAction('use', inventoryState.selectedSlot);
  });

  if (!shop) btnBottomGiveEl.title = 'Shift + Give untuk memberi uang sejumlah Amount';
  btnBottomGiveEl.addEventListener('click', (e) => {
    if (e.shiftKey && !shop) {
      const n = Number(amountInputEl.value);
      if (!Number.isInteger(n) || n <= 0 || n > cash)
        return showToast('Pilih item atau isi Amount untuk memberi uang tunai.');
      openGiveModal(null, { label: 'MONEY' }, n);
      emitCef('inv:req_nearby_players');
      return;
    }
    if (!inventoryState.selectedSlot) {
      showToast('Pilih item terlebih dahulu.');
      return;
    }
    executeItemAction('give', inventoryState.selectedSlot);
  });

  // Enable dragging an item directly onto the bottom "Use" or "Give" buttons
  [
    { el: btnBottomUseEl, action: 'use' },
    { el: btnBottomGiveEl, action: 'give' },
  ].forEach(({ el, action }) => {
    el.addEventListener('dragover', (e) => {
      e.preventDefault();
      el.classList.add('drag-target-hover');
    });
    el.addEventListener('dragleave', () => {
      el.classList.remove('drag-target-hover');
    });
    el.addEventListener('drop', (e) => {
      e.preventDefault();
      el.classList.remove('drag-target-hover');
      if (!dragSource) return;
      const sourceTarget = { container: dragSource.container, index: dragSource.index };
      dragSource = null;
      executeItemAction(action, sourceTarget);
    });
  });

  // Info Button ("i") -> Open/Close Inventory Shortcuts Modal (Screenshot 2026-11-27 055626.png)
  function toggleShortcutsModal(forceState) {
    const shouldOpen =
      typeof forceState === 'boolean' ? forceState : !shortcutsModalBackdropEl.classList.contains('active');

    shortcutsModalBackdropEl.classList.toggle('active', shouldOpen);
    btnShortcutInfoEl.classList.toggle('active', shouldOpen);
  }

  btnShortcutInfoEl.addEventListener('click', (e) => {
    e.stopPropagation();
    hideContextMenu();
    toggleShortcutsModal();
  });

  shortcutsModalBackdropEl.addEventListener('click', (e) => {
    if (e.target === shortcutsModalBackdropEl) {
      toggleShortcutsModal(false);
    }
  });

  // Mouse wheel scroll on amount input to quickly adjust drop/give quantity
  amountInputEl.addEventListener('wheel', (e) => {
    e.preventDefault();
    let current = parseInt(amountInputEl.value, 10) || 0;
    if (e.deltaY < 0) {
      current += 1;
    } else {
      current = Math.max(0, current - 1);
    }
    amountInputEl.value = current;
  });
  document.addEventListener('keydown', (e) => {
    if (rent.open || e.repeat) return;
    if (e.key === 'Escape') {
      if (giveModalBackdropEl.classList.contains('active')) {
        closeGiveModal();
        return;
      }
      if (shortcutsModalBackdropEl.classList.contains('active')) {
        toggleShortcutsModal(false);
        return;
      }
      hideContextMenu();
      emitCef(shop ? 'shop:close' : 'inv:close');
      return;
    }

    // Hotbar Quick-Use (Keys 1 - 5 / Numpad 1 - 5)
    const activeTag = document.activeElement ? document.activeElement.tagName : '';
    const isTypingInput =
      activeTag === 'INPUT' ||
      activeTag === 'TEXTAREA' ||
      (document.activeElement && document.activeElement.isContentEditable);
    if (
      isTypingInput ||
      shortcutsModalBackdropEl.classList.contains('active') ||
      giveModalBackdropEl.classList.contains('active')
    ) {
      return;
    }

    const keyMap = {
      Digit1: 0,
      Numpad1: 0,
      Digit2: 1,
      Numpad2: 1,
      Digit3: 2,
      Numpad3: 2,
      Digit4: 3,
      Numpad4: 3,
      Digit5: 4,
      Numpad5: 4,
    };

    if (Object.prototype.hasOwnProperty.call(keyMap, e.code)) {
      e.preventDefault();
      hideContextMenu();
      triggerHotbarSlot(keyMap[e.code]);
    }
  });

  const state = inventoryState;
  let catalog = new Map(),
    storage = false,
    totals,
    cash;
  function add(parent, cls, text, tag = 'div') {
    const el = document.createElement(tag);
    el.className = cls;
    if (text != null) el.textContent = text;
    parent.append(el);
    return el;
  }
  function icon(parent, item) {
    if (!item.image) return add(parent, '', item.label[0]);
    const img = add(parent, '', null, 'img');
    img.draggable = false;
    img.src = item.image;
    img.alt = item.label;
  }
  function view(row) {
    const def = catalog.get(row.itemId);
    return {
      ...row,
      label: def?.name || row.name || 'Item',
      image: resolveIconPath(def?.iconFile),
      weight: (def?.weightGram || 0) / 1000,
      description: def?.desc,
      count: row.qty,
      type: def?.category,
    };
  }

  const quantity = (item, half) =>
    resolveTransferAmount({ rawInput: amountInputEl.value, stackQty: item.count, shiftHalf: half });
  function handleSlotDrop(from, i, to, j, half) {
    const event = transferEvent({
      from,
      i,
      to,
      j,
      item: state[from][i],
      half,
      shop,
      storage,
      rawInput: amountInputEl.value,
    });
    if (event) emitCef(...event);
    else if (shop && from === 'ground' && to !== 'ground') showToast('Periksa stok dan jumlah (1-20).');
  }
  function fastMoveItem(from, i, half) {
    handleSlotDrop(from, i, from === 'ground' ? 'personal' : 'ground', -1, half);
  }
  function triggerHotbarSlot(index) {
    executeItemAction('use', { container: 'hotbar', index });
  }
  function executeItemAction(action, target) {
    const { container, index } = target;
    const item = state[container][index];
    if (!item) return;
    if (container === 'ground') return;
    const src = slot(container, index);
    if (action === 'use') emitCef('inv:use', src);
    else if (action === 'drop') emitCef('inv:drop', src, quantity(item), -1);
    else if (action === 'give') {
      openGiveModal(target, item, quantity(item));
      emitCef('inv:req_nearby_players');
    } else showToast('Data senjata tidak tersedia.');
  }
  function confirmGiveToPlayer(player) {
    const { target, count, item } = state.pendingGive;
    if (!target) emitCef('inv:give_cash', player.playerId, player.charId, count);
    else if (state[target.container][target.index]?.itemId === item.itemId)
      emitCef('inv:give', slot(target.container, target.index), player.playerId, player.charId, count);
    closeGiveModal();
  }
  const rent = document.getElementById('rentDialog');
  const form = rent.querySelector('form');
  const days = document.getElementById('rentDays');
  const price = document.getElementById('rentPrice');
  const question = document.getElementById('rentQuestion');
  const rentError = document.getElementById('rentError');
  let offer, bankBalance;
  const pendingProducts = [];
  onCef('shop:chunk', (payload) => pendingProducts.push(...parseShopItemsPayload(payload)));
  onCef('inv:rent_offer', (name, rate, limit, id) => {
    offer = { rate, id };
    rentError.hidden = true;
    rent.querySelector('h2').textContent = 'RENT LOCKER - ' + name;
    days.max = limit;
    days.value = 1;
    form.querySelector('fieldset').hidden = false;
    question.hidden = true;
    days.oninput = () => (price.textContent = '$' + rate + ' / 24h  •  $' + rate * Number(days.value));
    days.oninput();
    document.getElementById('inventoryRoot').style.display = 'none';
    if (!rent.open) rent.showModal();
  });
  rent.oncancel = () => emitCef('inv:close');
  document.getElementById('cancelRent').onclick = rent.oncancel;
  form.onsubmit = (e) => {
    e.preventDefault();
    if (question.hidden) {
      offer.days = Number(days.value);
      rent.querySelector('h2').textContent = 'LOCKER';
      question.textContent =
        'Are you sure you want to rent this locker for $' +
        offer.rate * offer.days +
        ' for ' +
        offer.days +
        ' day(s)?';
      question.hidden = false;
      form.querySelector('fieldset').hidden = true;
    } else {
      if (offer.pending) return;
      rentError.hidden = true;
      offer.pending = true;
      emitCef('inv:rent', offer.id, offer.days);
    }
  };
  onCef('shop:result', (ok, message) => showToast(message));
  onCef('shop:state', (name, type, balance, bank, weight, max, payload) => {
    document.getElementById('secondaryTitle').textContent = 'SHOP';
    document.getElementById('secondarySubtitle').textContent = 'Items available for sale';
    document.body.classList.add('shopping');
    document.querySelector('#playerNameTitle + .panel-subtitle').textContent = 'PERSONAL INVENTORY';
    document.getElementById('secondarySubtitle').title =
      'Shift + drag / Ctrl + Shift + klik untuk bayar via bank';
    if (bankBalance != null && Number(bank) < bankBalance)
      delta({ label: 'Money', image: ICON_URL_MAP.money }, Number(bank) - bankBalance);
    bankBalance = Number(bank);
    const products = pendingProducts.splice(0).concat(parseShopItemsPayload(payload));
    state.ground = Array(Math.max(50, products.length)).fill(null);
    products.forEach((row, i) => (state.ground[i] = view({ ...row, qty: 1 })));
    renderInventory();
  });

  onCef('inv:nearby_players', (payload) => {
    state.nearbyPlayers = parseNearbyPlayersPayload(payload);
    const give = state.pendingGive;
    if (give) openGiveModal(give.target, give.item, give.count);
  });
  onCef('inv:player_meta', (name) => (document.getElementById('playerNameTitle').textContent = name));
  const truth = (x) => ['true', '1'].includes(String(x));
  onCef('cef:escape_menu', (visible) => {
    if (truth(visible)) emitCef(shop ? 'shop:close' : 'inv:close');
  });
  onCef('inv:feedback', (ok, msg) => {
    if (rent.open && !truth(ok)) {
      offer.pending = false;
      rentError.hidden = false;
      rentError.textContent = msg ?? ok;
    } else showToast(msg ?? ok);
  });
  onCef('inv:toggle_request', () => {
    const blocked = shop || dragSource || rent.open || giveModalBackdropEl.classList.contains('active') ||
      shortcutsModalBackdropEl.classList.contains('active') || contextMenuEl.classList.contains('active');
    if (canToggleInventory(document.activeElement, blocked)) emitCef('inv:close');
  });
  onCef('inv:cash', (value) => {
    cash = Number(value);
  });
  onCef('inv:catalog', (payload) => {
    catalog = parseCatalogPayload(payload);
  });
  onCef('inv:catalog_chunk', (first, last, payload) => {
    if (truth(first)) catalog.clear();
    for (const [id, item] of parseCatalogPayload(payload)) catalog.set(id, item);
  });
  onCef('inv:sync', (payload, weight, max) => {
    state.weightGram = weight;
    state.maxPersonalWeight = (Number(max) || DEFAULT_MAX_WEIGHT_GRAM) / 1000;
    hideContextMenu();
    state.selectedSlot = null;
    state.hotbar.fill(null);
    state.personal.fill(null);
    const next = new Map();
    for (const [i, row] of parseInventoryPayload(payload)) {
      const item = view(row);
      if (i < 5) state.hotbar[i] = item;
      else state.personal[i - 5] = item;
      next.set(row.itemId, { item, n: (next.get(row.itemId)?.n || 0) + row.qty });
    }
    if (totals)
      for (const [id, { item }] of new Map([...totals, ...next])) {
        const change = (next.get(id)?.n || 0) - (totals.get(id)?.n || 0);
        if (change) delta(item, change);
      }
    totals = next;
    renderInventory();
  });
  onCef('inv:nearby_drops', (payload) => {
    if (storage || shop || dragSource) return;
    state.ground.fill(null);
    parseNearbyDropsPayload(payload)
      .slice(0, 50)
      .forEach((row) => {
        const i = row.slot != null && !state.ground[row.slot] ? row.slot : state.ground.indexOf(null);
        if (i >= 0) state.ground[i] = view(row);
      });
    renderInventory();
  });
  onCef('inv:storage_sync', (id, label, size, weight, max, payload) => {
    if (rent.open) {
      rent.close();
      document.getElementById('inventoryRoot').style.display = '';
      showToast('Locker rented for $' + offer.days * offer.rate);
    }
    storage = Number(id) || 0;
    document.getElementById('secondaryTitle').textContent = storage ? label : 'GROUND';
    state.maxGroundWeight = storage ? Number(max) / 1000 : 85;
    state.ground = Array(storage ? Number(size) : 50).fill(null);
    if (storage)
      for (const [i, row] of parseInventoryPayload(payload, state.ground.length)) state.ground[i] = view(row);
    renderInventory();
  });
  renderInventory();
  if (isCefRuntime()) emitCef(shop ? 'shop:ui_ready' : 'inv:ui_ready');
}

if (typeof document !== 'undefined') initInventoryApp();
