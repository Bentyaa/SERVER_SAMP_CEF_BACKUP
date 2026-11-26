import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  findFirstEmptySlot,
  formatSlotWeight,
  formatWeightKg,
  parseCatalogPayload,
  parseInventoryPayload,
  parseNearbyDropsPayload,
  parseNearbyPlayersPayload,
  resolveIconPath,
  resolveTransferAmount,
} from "../src/pages/inventory/inventory.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");

test("parseCatalogPayload mengurai 8 item katalog dinamis (termasuk flag usable)", () => {
  const payload =
    "1~water_bottle~Air Mineral~consumable~10~250~water.png~Segar~1~1~1|" +
    "5~sprunk_can~Minuman Soda Sprunk~consumable~10~330~sprunk.png~Dingin~1~1~1|" +
    "8~repair_kit~Kotak Perkakas~tool~3~1500~advancedkit.png~Perkakas~1~0~0";
  const cat = parseCatalogPayload(payload);
  assert.equal(cat.size, 3);
  assert.equal(cat.get(1).weightGram, 250);
  assert.equal(cat.get(1).usable, true);
  assert.equal(cat.get(5).iconFile, "sprunk.png");
  assert.equal(cat.get(8).storable, false);
  assert.equal(cat.get(8).usable, false);
});

test("resolveIconPath menerapkan whitelist ketat untuk 8 ikon valid dan menolak traversal/asing", () => {
  assert.equal(resolveIconPath("water.png"), "./images/water.png");
  assert.equal(resolveIconPath("sprunk.png"), "./images/sprunk.png");
  assert.equal(resolveIconPath("burger_chicken.png"), "./images/burger_chicken.png");
  assert.equal(resolveIconPath("bandage.png"), "./images/bandage.png");
  assert.equal(resolveIconPath("advancedkit.png"), "./images/advancedkit.png");
  // Ikon tidak terdaftar / traversal / XSS ditolak
  assert.equal(resolveIconPath("coffee.png"), "");
  assert.equal(resolveIconPath("../secret.png"), "");
  assert.equal(resolveIconPath("javascript:alert(1)"), "");
});

test("parseInventoryPayload, parseNearbyDropsPayload & parseNearbyPlayersPayload mengabaikan entri rusak", () => {
  const inv = parseInventoryPayload("0:1:Air Mineral:3|19:8:Kotak Perkakas:1|25:1:OutOfRange:2|bad");
  assert.equal(inv.size, 2);
  assert.equal(inv.get(0).qty, 3);
  assert.equal(inv.get(19).itemId, 8);

  const drops = parseNearbyDropsPayload("12~5~2~145|0~1~1~50|broken");
  assert.equal(drops.length, 1);
  assert.equal(drops[0].dropId, 12);
  assert.equal(drops[0].distMeters, 1.45);
  assert.equal(formatWeightKg(3250), "3,25 kg");
  assert.equal(formatSlotWeight(450), "450g");
  assert.equal(formatSlotWeight(1500), "1,50kg");

  const players = parseNearbyPlayersPayload("3~14~Prabu Sapu~115|7~22~Budi Santoso~240|-1~5~Invalid~100|bad");
  assert.equal(players.length, 2);
  assert.equal(players[0].playerId, 3);
  assert.equal(players[0].charId, 14);
  assert.equal(players[0].name, "Prabu Sapu");
  assert.equal(players[0].distMeters, 1.15);
});

test("resolveTransferAmount & findFirstEmptySlot menangani 0=semua, split kustom, dan SHIFT setengah", () => {
  // 0 atau kosong berarti seluruh tumpukan
  assert.equal(resolveTransferAmount({ rawInput: "0", stackQty: 5 }), 5);
  assert.equal(resolveTransferAmount({ rawInput: "", stackQty: 5 }), 5);
  // Jumlah kustom dibatasi maks stack
  assert.equal(resolveTransferAmount({ rawInput: "2", stackQty: 5 }), 2);
  assert.equal(resolveTransferAmount({ rawInput: "99", stackQty: 5 }), 5);
  // SHIFT+Drag membagi setengah (minimal 1)
  assert.equal(resolveTransferAmount({ rawInput: "0", stackQty: 5, shiftHalf: true }), 2);
  assert.equal(resolveTransferAmount({ rawInput: "4", stackQty: 6, shiftHalf: true }), 3);
  assert.equal(resolveTransferAmount({ rawInput: "0", stackQty: 1, shiftHalf: true }), 1);

  const slots = new Map([[0, {}], [5, {}], [6, {}]]);
  assert.equal(findFirstEmptySlot(slots, 20), 7);
});

test("audit statis inventory redesign: 0 innerHTML, 0 backdrop-filter, 0 <select>, context menu, give ID, & pintasan", () => {
  const jsText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/inventory.js"), "utf8");
  const cssText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/inventory.css"), "utf8");
  const htmlText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/index.html"), "utf8");
  const invPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/inventory_system.inc"), "utf8");
  const bridgePawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");

  assert.equal(/\.innerHTML\s*=/.test(jsText), false, "inventory.js tidak boleh memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(cssText), false, "inventory.css tidak boleh menambah backdrop-filter");
  assert.equal(/<select\b/i.test(htmlText.replace(/<!--[\s\S]*?-->/g, "")), false, "inventory/index.html tidak boleh memakai <select> native");

  for (const id of [
    "mockBanner", "slotSummary", "closeBtn", "feedback", "grid",
    "previewIcon", "previewPlaceholder", "selectedName", "selectedMeta",
    "qtyInput", "useBtn", "dropBtn", "hotbar",
    "groundGrid", "storageGrid", "giveBtn", "shortcutInfoBtn",
    "contextMenu", "giveModal", "nearbyPlayersList", "shortcutsModal",
  ]) {
    assert.ok(htmlText.includes(`id="${id}"`), `ID elemen wajib ada: ${id}`);
  }

  assert.ok(jsText.includes("inv:give") && jsText.includes("inv:nearby_players") && jsText.includes("cef:escape_menu"));
  assert.ok(jsText.includes("e.key >= \"1\" && e.key <= \"5\""), "Pintasan keyboard 1-5 hotbar saat tas terbuka wajib ada");
  assert.ok(bridgePawn.includes('"inv:give"') && bridgePawn.includes('"inv:req_nearby_players"'));
  assert.ok(bridgePawn.includes("0x31") && bridgePawn.includes("0x35") && bridgePawn.includes("CEF_IsChatInputOpen") && bridgePawn.includes("Inv_UseSlot"), "Hotbar 1-5 in-game via OnCefPressKey + guard chat wajib ada");
  assert.ok(invPawn.includes("public Inv_UseSlot") && invPawn.includes("public OnCefInvGive") && invPawn.includes("INV_RS_GIVE") && invPawn.includes("Inv_SendNearbyPlayersToCef"));
});
