import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  computeShopBuyState,
  purchaseQuantity,
  formatUsd,
  parseShopItemsPayload,
  resolveShopIconPath,
} from "../src/pages/shop/shop.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));

test("parseShopItemsPayload mengurai katalog produk warung dan menolak entri invalid", () => {
  const items = parseShopItemsPayload(
    "1~1~Air Mineral~25~-1~250~water.png~Segar|" +
    "6~8~Kotak Perkakas~350~5~1500~advancedkit.png~Alat|" +
    "0~1~Invalid~25~-1~250~water.png~Bad"
  );
  assert.equal(items.length, 2);
  assert.equal(items[0].price, 25);
  assert.equal(items[1].stock, 5);
  assert.equal(resolveShopIconPath("advancedkit.png"), "../inventory/images/advancedkit.png");
  assert.equal(resolveShopIconPath("repair_kit.png"), "");
});

test("computeShopBuyState memvalidasi saldo, stok, bobot akumulatif, dan batas qty", () => {
  const item = { shopItemId: 6, itemId: 8, name: "Kotak Perkakas", price: 350, stock: 2, weightGram: 1500 };

  // Valid tunai
  const okCash = computeShopBuyState({ item, qty: 2, walletMode: "cash", cash: 1000, bank: 0, curWeight: 10000, maxWeight: 20000, isBusy: false });
  assert.equal(okCash.canBuy, true);
  assert.equal(okCash.totalPrice, 700);

  // Saldo kurang
  const lowBal = computeShopBuyState({ item, qty: 2, walletMode: "cash", cash: 500, bank: 10000, curWeight: 0, maxWeight: 20000, isBusy: false });
  assert.equal(lowBal.canBuy, false);
  assert.match(lowBal.reason, /Saldo/i);

  // Stok kurang (qty 3 > stock 2)
  const oos = computeShopBuyState({ item, qty: 3, walletMode: "bank", cash: 0, bank: 5000, curWeight: 0, maxWeight: 20000, isBusy: false });
  assert.equal(oos.canBuy, false);
  assert.match(oos.reason, /Stok/i);

  // Berat melebihi 20 kg
  const heavy = computeShopBuyState({ item, qty: 2, walletMode: "bank", cash: 0, bank: 5000, curWeight: 18000, maxWeight: 20000, isBusy: false });
  assert.equal(heavy.canBuy, false);
  assert.equal(heavy.overweight, true);

  // Qty 0 / > 20 ditolak
  assert.equal(computeShopBuyState({ item, qty: 0, walletMode: "cash", cash: 9999, bank: 0, curWeight: 0, maxWeight: 20000, isBusy: false }).canBuy, false);
  assert.equal(computeShopBuyState({ item, qty: 21, walletMode: "cash", cash: 9999, bank: 0, curWeight: 0, maxWeight: 20000, isBusy: false }).canBuy, false);
  assert.equal(formatUsd(25000), "$25.000");
});

test("audit statis shop: 0 innerHTML & 0 backdrop-filter di shop.css (hanya 1 blur dari .glass-card--strong)", () => {
  const jsText = fs.readFileSync(path.join(__dirname, "../src/pages/shop/shop.js"), "utf8");
  const cssText = fs.readFileSync(path.join(__dirname, "../src/pages/shop/shop.css"), "utf8");
  assert.equal(/\.innerHTML\s*=/.test(jsText), false, "shop.js tidak boleh memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(cssText), false, "shop.css tidak boleh menambah backdrop-filter di kartu");
});

test("Amount blank or zero purchases exactly one", () => {
  for (const n of ["",0,"0",undefined]) assert.equal(purchaseQuantity(n),1);
  assert.equal(purchaseQuantity("12"),12);
});
