/**
 * Warung & Toko CEF Controller — Kota Impian Roleplay (Irisan 2 / M2b)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent)
 * - Pembelian dikirim ke Pawn (`shop:buy`) -> 1 transaksi atomik `Econ_ChargeWithGrant`.
 */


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

export function purchaseQuantity(value) {
  return Number(value) || 1;
}
