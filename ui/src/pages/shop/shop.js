/**
 * Warung & Toko CEF Controller — Kota Impian Roleplay (Irisan 2 / M2b)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent)
 * - Pembelian dikirim ke Pawn (`shop:buy`) -> 1 transaksi atomik `Econ_ChargeWithGrant`.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const SHOP_MAX_QTY = 20;

// Whitelist eksplisit 8 ikon terverifikasi relatif ke ../inventory/images/ (0 dynamic path warning)
export const SHOP_ICON_URL_MAP = Object.freeze({
  water: "../inventory/images/water.png",
  burger: "../inventory/images/burger.png",
  medikit: "../inventory/images/medikit.png",
  armour: "../inventory/images/armour.png",
  sprunk: "../inventory/images/sprunk.png",
  burger_chicken: "../inventory/images/burger_chicken.png",
  bandage: "../inventory/images/bandage.png",
  advancedkit: "../inventory/images/advancedkit.png",
});

export function resolveShopIconPath(iconFile) {
  const raw = String(iconFile || "").trim().toLowerCase();
  if (!raw || /[\\/:]|\.\./.test(raw)) {
    return "";
  }
  const stem = raw.endsWith(".png") ? raw.slice(0, -4) : raw;
  if (!Object.prototype.hasOwnProperty.call(SHOP_ICON_URL_MAP, stem)) {
    return "";
  }
  return SHOP_ICON_URL_MAP[stem];
}

export function formatUsd(amount) {
  const num = Math.max(0, Math.trunc(Number(amount) || 0));
  return `$${num.toLocaleString("id-ID")}`;
}

export function formatWeightKg(grams) {
  const safe = Math.max(0, Number(grams) || 0);
  return `${(safe / 1000).toFixed(2).replace(".", ",")} kg`;
}

// Format dari Pawn: "shopItemId~itemId~name~price~stock~weightGram~iconFile~desc|..."
export function parseShopItemsPayload(serialized) {
  const items = [];
  if (!serialized || typeof serialized !== "string") return items;
  for (const raw of serialized.split("|").filter(Boolean)) {
    const parts = raw.split("~");
    if (parts.length < 8) continue;
    const shopItemId = Number(parts[0]);
    const itemId = Number(parts[1]);
    const price = Number(parts[3]);
    const stock = Number(parts[4]);
    const weightGram = Number(parts[5]);
    if (!Number.isInteger(shopItemId) || shopItemId <= 0) continue;
    if (!Number.isInteger(itemId) || itemId <= 0) continue;
    if (!Number.isInteger(price) || price <= 0) continue;
    items.push({
      shopItemId,
      itemId,
      name: String(parts[2] || "Item"),
      price,
      stock: Number.isInteger(stock) ? stock : -1,
      weightGram: Number.isInteger(weightGram) && weightGram >= 0 ? weightGram : 0,
      iconFile: String(parts[6] || ""),
      desc: String(parts[7] || ""),
    });
  }
  return items;
}

export function computeShopBuyState({ item, qty, walletMode, cash, bank, curWeight, maxWeight, isBusy }) {
  if (!item) {
    return { canBuy: false, totalPrice: 0, addedWeight: 0, overweight: false, reason: "Pilih produk dulu" };
  }
  const safeQty = Math.trunc(Number(qty) || 0);
  if (safeQty < 1 || safeQty > SHOP_MAX_QTY) {
    return { canBuy: false, totalPrice: 0, addedWeight: 0, overweight: false, reason: "Jumlah 1–20" };
  }
  const totalPrice = item.price * safeQty;
  const addedWeight = item.weightGram * safeQty;
  const overweight = curWeight + addedWeight > maxWeight;
  const outOfStock = item.stock !== -1 && item.stock < safeQty;
  const balance = walletMode === "bank" ? bank : cash;
  const insufficientBalance = balance < totalPrice;

  if (isBusy) {
    return { canBuy: false, totalPrice, addedWeight, overweight, reason: "Memproses..." };
  }
  if (outOfStock) {
    return { canBuy: false, totalPrice, addedWeight, overweight, reason: "Stok Tidak Cukup" };
  }
  if (overweight) {
    return { canBuy: false, totalPrice, addedWeight, overweight, reason: "Tas Terlalu Berat" };
  }
  if (insufficientBalance) {
    return { canBuy: false, totalPrice, addedWeight, overweight, reason: "Saldo Tidak Cukup" };
  }
  return { canBuy: true, totalPrice, addedWeight, overweight: false, reason: "" };
}

function initShopApp() {
  const titleEl = document.getElementById("shopTitle");
  const subtitleEl = document.getElementById("shopSubtitle");
  const cashEl = document.getElementById("shopCashValue");
  const bankEl = document.getElementById("shopBankValue");
  const weightEl = document.getElementById("shopWeightPill");
  const walletCashBtn = document.getElementById("walletCashBtn");
  const walletBankBtn = document.getElementById("walletBankBtn");
  const feedbackEl = document.getElementById("shopFeedback");
  const gridEl = document.getElementById("shopGrid");
  const cartIconEl = document.getElementById("cartIcon");
  const cartPlaceholderEl = document.getElementById("cartPlaceholder");
  const cartItemNameEl = document.getElementById("cartItemName");
  const cartItemDescEl = document.getElementById("cartItemDesc");
  const cartUnitPriceEl = document.getElementById("cartUnitPrice");
  const cartStockTextEl = document.getElementById("cartStockText");
  const cartWeightDeltaEl = document.getElementById("cartWeightDelta");
  const qtyMinusBtn = document.getElementById("qtyMinusBtn");
  const qtyInputEl = document.getElementById("shopQtyInput");
  const qtyPlusBtn = document.getElementById("qtyPlusBtn");
  const cartTotalPriceEl = document.getElementById("cartTotalPrice");
  const buyBtn = document.getElementById("shopBuyBtn");
  const closeBtn = document.getElementById("shopCloseBtn");
  const mockBannerEl = document.getElementById("mockBanner");

  let shopItems = [];
  let selectedShopItemId = 0;
  let walletMode = "cash";
  let cash = 0;
  let bank = 0;
  let curWeight = 0;
  let maxWeight = 20000;
  let qty = 1;
  let isBusy = false;

  function showFeedback(ok, message) {
    const msg = String(message || "");
    feedbackEl.textContent = msg;
    feedbackEl.classList.remove("is-success", "is-error");
    if (!msg) {
      feedbackEl.classList.add("hidden");
      return;
    }
    feedbackEl.classList.add(ok ? "is-success" : "is-error");
    feedbackEl.classList.remove("hidden");
  }

  function getSelectedItem() {
    return shopItems.find((x) => x.shopItemId === selectedShopItemId) || null;
  }

  function setWallet(mode) {
    walletMode = mode === "bank" ? "bank" : "cash";
    const isBank = walletMode === "bank";
    walletCashBtn.classList.toggle("is-active", !isBank);
    walletCashBtn.setAttribute("aria-checked", String(!isBank));
    walletBankBtn.classList.toggle("is-active", isBank);
    walletBankBtn.setAttribute("aria-checked", String(isBank));
    renderCart();
  }

  function renderCart() {
    const item = getSelectedItem();
    if (!item) {
      cartIconEl.classList.add("hidden");
      cartPlaceholderEl.classList.remove("hidden");
      cartItemNameEl.textContent = "Belum Pilih Produk";
      cartItemDescEl.textContent = "Pilih salah satu produk di kiri untuk mengatur jumlah pembelian.";
      cartUnitPriceEl.textContent = "$0";
      cartStockTextEl.textContent = "-";
      cartWeightDeltaEl.textContent = "+0g";
      cartWeightDeltaEl.classList.remove("is-danger");
      cartTotalPriceEl.textContent = "$0";
      qtyMinusBtn.disabled = true;
      qtyPlusBtn.disabled = true;
      qtyInputEl.disabled = true;
      buyBtn.disabled = true;
      buyBtn.textContent = "Beli Sekarang";
      return;
    }

    const maxAllowed = item.stock === -1 ? SHOP_MAX_QTY : Math.max(1, Math.min(SHOP_MAX_QTY, item.stock));
    qty = Math.min(maxAllowed, Math.max(1, qty));
    qtyInputEl.value = String(qty);
    qtyInputEl.max = String(maxAllowed);
    qtyInputEl.disabled = isBusy;
    qtyMinusBtn.disabled = isBusy || qty <= 1;
    qtyPlusBtn.disabled = isBusy || qty >= maxAllowed;

    const iconPath = resolveShopIconPath(item.iconFile);
    if (iconPath) {
      cartIconEl.src = iconPath;
      cartIconEl.alt = item.name;
      cartIconEl.classList.remove("hidden");
      cartPlaceholderEl.classList.add("hidden");
    } else {
      cartIconEl.classList.add("hidden");
      cartPlaceholderEl.classList.remove("hidden");
    }

    cartItemNameEl.textContent = item.name;
    cartItemDescEl.textContent = item.desc || "Produk tersedia di warung.";
    cartUnitPriceEl.textContent = formatUsd(item.price);
    cartStockTextEl.textContent = item.stock === -1 ? "Tak Terbatas" : `${item.stock} unit`;

    const state = computeShopBuyState({ item, qty, walletMode, cash, bank, curWeight, maxWeight, isBusy });
    cartWeightDeltaEl.textContent = `+${state.addedWeight}g (${state.overweight ? "Terlalu Berat" : "Muat"})`;
    cartWeightDeltaEl.classList.toggle("is-danger", state.overweight);
    cartTotalPriceEl.textContent = formatUsd(state.totalPrice);
    buyBtn.disabled = !state.canBuy;
    buyBtn.textContent = state.canBuy
      ? `Beli (${formatUsd(state.totalPrice)} · ${walletMode === "bank" ? "Bank" : "Tunai"})`
      : state.reason || "Tidak Tersedia";
  }

  function renderGrid() {
    gridEl.replaceChildren();
    if (shopItems.length === 0) {
      const empty = document.createElement("div");
      empty.className = "shop-empty";
      empty.textContent = "Belum ada produk di warung ini.";
      gridEl.appendChild(empty);
      return;
    }

    for (const item of shopItems) {
      const isOos = item.stock === 0;
      const card = document.createElement("button");
      card.type = "button";
      card.className = `product-card${selectedShopItemId === item.shopItemId ? " is-selected" : ""}${isOos ? " is-oos" : ""}`;

      const top = document.createElement("div");
      top.className = "product-top";

      const iconWrap = document.createElement("div");
      iconWrap.className = "product-icon-wrap";
      const iconPath = resolveShopIconPath(item.iconFile);
      if (iconPath) {
        const img = document.createElement("img");
        img.src = iconPath;
        img.alt = item.name;
        iconWrap.appendChild(img);
      }

      const titleCol = document.createElement("div");
      const nameEl = document.createElement("div");
      nameEl.className = "product-title";
      nameEl.textContent = item.name;
      const metaEl = document.createElement("div");
      metaEl.className = "product-meta";
      metaEl.textContent = `${item.weightGram}g / unit`;
      titleCol.append(nameEl, metaEl);
      top.append(iconWrap, titleCol);

      const descEl = document.createElement("p");
      descEl.className = "product-desc";
      descEl.textContent = item.desc;

      const footer = document.createElement("div");
      footer.className = "product-footer";
      const priceEl = document.createElement("span");
      priceEl.className = "product-price";
      priceEl.textContent = formatUsd(item.price);
      const stockEl = document.createElement("span");
      stockEl.className = "product-stock";
      stockEl.textContent = item.stock === -1 ? "Stok: ∞" : `Stok: ${item.stock}`;
      footer.append(priceEl, stockEl);

      card.append(top, descEl, footer);
      card.addEventListener("click", () => {
        selectedShopItemId = item.shopItemId;
        qty = 1;
        renderGrid();
        renderCart();
      });

      gridEl.appendChild(card);
    }
  }

  walletCashBtn.addEventListener("click", () => setWallet("cash"));
  walletBankBtn.addEventListener("click", () => setWallet("bank"));

  qtyMinusBtn.addEventListener("click", () => {
    qty = Math.max(1, qty - 1);
    renderCart();
  });

  qtyPlusBtn.addEventListener("click", () => {
    qty = Math.min(SHOP_MAX_QTY, qty + 1);
    renderCart();
  });

  qtyInputEl.addEventListener("input", () => {
    const parsed = parseInt(qtyInputEl.value, 10);
    if (Number.isInteger(parsed) && parsed >= 1) {
      qty = Math.min(SHOP_MAX_QTY, parsed);
      renderCart();
    }
  });

  buyBtn.addEventListener("click", () => {
    const item = getSelectedItem();
    if (!item || isBusy) return;
    const state = computeShopBuyState({ item, qty, walletMode, cash, bank, curWeight, maxWeight, isBusy });
    if (!state.canBuy) return;

    isBusy = true;
    showFeedback(true, "Memproses pembelian atomik...");
    renderCart();
    emitCef("shop:buy", item.shopItemId, String(qty), walletMode);

    if (!isCefRuntime()) {
      setTimeout(() => {
        if (walletMode === "bank") bank -= state.totalPrice;
        else cash -= state.totalPrice;
        curWeight += state.addedWeight;
        if (item.stock > 0) item.stock -= qty;
        isBusy = false;
        cashEl.textContent = formatUsd(cash);
        bankEl.textContent = formatUsd(bank);
        weightEl.textContent = `Kapasitas Tas: ${formatWeightKg(curWeight)} / ${formatWeightKg(maxWeight)}`;
        simulateServerEvent("shop:result", true, `Berhasil membeli ${qty}x ${item.name} (simulasi mock).`);
        renderGrid();
        renderCart();
      }, 250);
    }
  });

  closeBtn.addEventListener("click", () => emitCef("shop:close"));

  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      emitCef("shop:close");
    }
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) {
      emitCef("shop:close");
    }
  });

  onCef("shop:state", (label, shopType, cashVal, bankVal, curW, maxW, itemsEncoded) => {
    titleEl.textContent = String(label || "WARUNG KOTA IMPIAN").toUpperCase();
    subtitleEl.textContent = `Tipe: ${String(shopType || "warung")} · 1 transaksi atomik via API Ekonomi`;
    cash = Math.max(0, Number(cashVal) || 0);
    bank = Math.max(0, Number(bankVal) || 0);
    curWeight = Math.max(0, Number(curW) || 0);
    maxWeight = Math.max(1000, Number(maxW) || 20000);
    shopItems = parseShopItemsPayload(String(itemsEncoded || ""));
    if (!shopItems.some((x) => x.shopItemId === selectedShopItemId)) {
      selectedShopItemId = shopItems.length > 0 ? shopItems[0].shopItemId : 0;
    }

    cashEl.textContent = formatUsd(cash);
    bankEl.textContent = formatUsd(bank);
    weightEl.textContent = `Kapasitas Tas: ${formatWeightKg(curWeight)} / ${formatWeightKg(maxWeight)}`;
    renderGrid();
    renderCart();
  });

  onCef("shop:result", (ok, message) => {
    isBusy = false;
    showFeedback(Boolean(ok), String(message || ""));
    renderCart();
  });

  if (!isCefRuntime()) {
    mockBannerEl.classList.remove("hidden");
    simulateServerEvent(
      "shop:state",
      "Warung 24/7 Unity Station",
      "warung",
      5000,
      25000,
      2500,
      20000,
      "1~1~Air Mineral~25~-1~250~water~Menyegarkan dahaga (+5 HP, +35 Haus).|" +
      "2~2~Nasi Goreng~45~-1~350~burger~Makanan hangat (+10 HP, +40 Lapar).|" +
      "3~5~Minuman Soda Sprunk~35~-1~330~sprunk~Minuman dingin (+5 HP, +45 Haus).|" +
      "4~6~Burger Ayam~55~-1~300~burger_chicken~Burger renyah (+12 HP, +45 Lapar).|" +
      "5~7~Perban Medis~75~-1~150~bandage~Pertolongan pertama (+20 HP).|" +
      "6~8~Kotak Perkakas~350~5~1500~advancedkit~Peralatan perbaikan dasar."
    );
  } else {
    emitCef("shop:ui_ready");
  }
}

if (typeof document !== "undefined" && document.getElementById("shopGrid")) {
  initShopApp();
}
