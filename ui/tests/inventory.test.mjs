import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  canToggleInventory,
  findFirstEmptySlot,
  formatSlotWeight,
  formatWeightKg,
  parseCatalogPayload,
  parseInventoryPayload,
  parseNearbyDropsPayload,
  parseNearbyPlayersPayload,
  resolveIconPath,
  resolveTransferAmount,
  transferEvent,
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
  const inv = parseInventoryPayload("0:1:Air Mineral:3|19:8:Kotak Perkakas:1|50:1:OutOfRange:2|bad");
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

test("audit statis inventory redesign: 0 innerHTML, offline, 0 <select>, context menu, give ID, & pintasan", () => {
  const jsText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/inventory.js"), "utf8");
  const cssText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/inventory.css"), "utf8");
  const htmlText = fs.readFileSync(path.join(__dirname, "../src/pages/inventory/index.html"), "utf8");
  const invPawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/inventory_system.inc"), "utf8");
  const bridgePawn = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");

  assert.equal(/\.innerHTML\s*=/.test(jsText), false, "inventory.js tidak boleh memakai innerHTML");
  assert.match(cssText, /perspective\(1050px\) rotateY\(-?7.5deg\)/);
  assert.doesNotMatch(htmlText + cssText, /https:|devToolbar/);
  assert.equal(/<select\b/i.test(htmlText.replace(/<!--[\s\S]*?-->/g, "")), false, "inventory/index.html tidak boleh memakai <select> native");

  for (const id of [
    "hotbarGrid", "personalGrid", "groundGrid", "amountInput", "btnBottomUse", "btnBottomGive",
    "contextMenu", "giveModalBackdrop", "nearbyPlayersList", "shortcutsModalBackdrop", "deltas",
  ]) {
    assert.ok(htmlText.includes(`id="${id}"`), `ID elemen wajib ada: ${id}`);
  }

  assert.ok(jsText.includes("inv:give") && jsText.includes("inv:nearby_players") && jsText.includes("cef:escape_menu"));
  assert.ok(jsText.includes("Digit1: 0") && jsText.includes("Digit5: 4"), "Pintasan keyboard 1-5 hotbar saat tas terbuka wajib ada");
  assert.ok(bridgePawn.includes('"inv:give"') && bridgePawn.includes('"inv:req_nearby_players"'));
  assert.ok(bridgePawn.includes("0x31") && bridgePawn.includes("0x35") && bridgePawn.includes("CEF_IsChatInputOpen") && bridgePawn.includes("Inv_UseSlot"), "Hotbar 1-5 in-game via OnCefPressKey + guard chat wajib ada");
  assert.ok(invPawn.includes("public Inv_UseSlot") && invPawn.includes("public OnCefInvGive") && invPawn.includes("INV_RS_GIVE") && invPawn.includes("Inv_SendNearbyPlayersToCef"));
});

test("Split and fast transfers preserve slot and stack semantics", () => {
  const bag = {from:"personal",i:44,to:"ground",j:2,item:{count:7},half:true};
  assert.deepEqual(transferEvent(bag),["inv:drop",49,3,2]);
  assert.deepEqual(transferEvent({...bag,storage:true}),["inv:storage_deposit",49,2,3]);
  assert.deepEqual(transferEvent({...bag,to:"hotbar",j:1}),["inv:move",49,1,3]);
  const right = {from:"ground",i:4,to:"personal",j:-1,item:{count:8,dropId:72},rawInput:"2"};
  assert.deepEqual(transferEvent(right),["inv:pickup",72,-1,2]);
  assert.deepEqual(transferEvent({...right,storage:true,j:0}),["inv:storage_withdraw",4,5,2]);
});

test("SHOP uses stock and sends the exact destination to the cash grant", () => {
  const source = {from:"ground",i:2,to:"personal",j:44,item:{shopItemId:8,stock:-1},shop:true};
  assert.deepEqual(transferEvent({...source,rawInput:"0"}),["shop:buy",8,"1","cash",49]);
  assert.deepEqual(transferEvent({...source,to:"hotbar",j:1,rawInput:"3"}),["shop:buy",8,"3","cash",1]);
  assert.deepEqual(transferEvent({...source,j:-1}),["shop:buy",8,"1","cash",-1]);
  assert.equal(transferEvent({...source,item:{shopItemId:8,stock:0}}),null);
  assert.equal(transferEvent({...source,rawInput:21}),null);
  assert.deepEqual(transferEvent({...source,half:true}),["shop:buy",8,"1","bank",49]);
  assert.equal(transferEvent({...source,from:"hotbar",to:"ground"}),null);
});

test("Rental gates both directions and uses a unique character lease", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT,"server/sql/022_locker_rentals.sql"),"utf8");
  const storage = fs.readFileSync(path.join(REPO_ROOT,"server/src/inventory/storage_system.inc"),"utf8");
  assert.match(sql,/UNIQUE KEY uq_locker_character \(locker_id, character_id\)/);
  assert.equal(storage.match(/r.character_id=%d AND r.locker_id=%d AND r.expires_at>NOW\(\)/g)?.length,2);
  assert.match(storage,/Econ_Charge\(playerid, ECON_WALLET_CASH, days \* LOCKER_DAY_PRICE/);
  assert.match(storage,/inv:rent_offer/);
});

test("sparse ground and right-side split use drop ID or storage slot", () => {
  const [item] = parseNearbyDropsPayload("72~112~11~200~49");
  assert.equal(item.slot,49);
  const move={from:"ground",i:49,to:"ground",j:0,item:{...item,count:item.qty},half:true};
  assert.deepEqual(transferEvent(move),["inv:right_move",0,72,0,112,5]);
  assert.deepEqual(transferEvent({...move,half:false,rawInput:"3",storage:57}),["inv:right_move",57,49,0,112,3]);
  assert.equal(transferEvent({...move,shop:true}),null);
  assert.equal(resolveIconPath("money.png"),"./images/money.png");
});

test("single locker target and fallback",()=>{
  const ox=fs.readFileSync(path.join(REPO_ROOT,"server/src/lifestyle/oxtarget_system.inc"),"utf8");
  assert.doesNotMatch(ox,/open_loker_priv|Buka Loker Pribadi|Sewa Gudang/);
  assert.match(ox,/open_loker_pub", "Open Stash"/);
  const st=fs.readFileSync(path.join(REPO_ROOT,"server/src/inventory/storage_system.inc"),"utf8");
  assert.match(st,/alias:loker.*"gudang"/);
  assert.match(st,/LOCKER - %s/);
});

test("F2 guards focused forms, modal dialogs and vehicle ownership", () => {
  for (const tagName of ["INPUT","SELECT","TEXTAREA"])
    assert.equal(canToggleInventory({tagName},false),false);
  assert.equal(canToggleInventory({isContentEditable:true},false),false);
  assert.equal(canToggleInventory(null,true),false);
  assert.equal(canToggleInventory({tagName:"BODY"},false),true);
  const source = file => fs.readFileSync(path.join(REPO_ROOT,"server/src",file),"utf8");
  const cef=source("cef/cef_bridge.inc");
  const f2=cef.slice(cef.indexOf("key == 0x71"),cef.indexOf("key == 0x75"));
  assert.match(f2,/down && !repeat && modifiers == 0/);
  assert.match(f2,/CEF_IsChatInputOpen[\s\S]*GetPlayerDialogID[\s\S]*CefBridge_IsAnyModalOpen/);
  assert.match(f2,/inv:toggle_request[\s\S]*IsPlayerInAnyVehicle[\s\S]*Veh_OpenGlovebox[\s\S]*Inv_ToggleTasHotkey/);
  assert.match(source("vehicles/veh_core.inc"),/CMD:glovebox[\s\S]*return Veh_OpenGlovebox[\s\S]*Veh_CanUseGlovebox/);
  assert.match(source("inventory/storage_system.inc"),/if \(gloveDbId &&[\s\S]*CefBridge_IsAnyModalOpen/);
});
