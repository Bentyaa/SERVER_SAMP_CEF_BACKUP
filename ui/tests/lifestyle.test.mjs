import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  PHONE_GPS_DESTINATIONS,
  parsePhoneState,
  renderPhonePostCard,
  validatePhonePost,
} from "../src/pages/phone/phone.js";
import {
  SKIN_CATALOG,
  TOY_CATALOG,
  isValidSkinId,
  renderSkinCardElement,
} from "../src/pages/wardrobe/wardrobe.js";
import {
  RADIAL_EMOTES,
  filterEmotes,
  renderEmoteButtonElement,
} from "../src/pages/radial/radial.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

function createFakeDocRejectingInnerHtml() {
  function makeNode(tag) {
    const attrs = new Map();
    const children = [];
    const node = {
      tagName: tag.toUpperCase(),
      className: "",
      textContent: "",
      type: "",
      disabled: false,
      children,
      setAttribute(k, v) {
        attrs.set(k, String(v));
      },
      getAttribute(k) {
        return attrs.get(k);
      },
      append(...nodes) {
        children.push(...nodes);
      },
      appendChild(child) {
        children.push(child);
        return child;
      },
      addEventListener() {},
    };
    Object.defineProperty(node, "innerHTML", {
      get() {
        return "";
      },
      set() {
        throw new Error("XSS VIOLATION: innerHTML dilarang pada modul M7!");
      },
    });
    return node;
  }
  return { createElement: (tag) => makeNode(tag) };
}

test("M7-01 — migrasi 008_lifestyle.sql idempoten, 6 Toko Baju + 3 Toko Aksesoris, 0 DELETE, 0 HOPE, 14 Custom Skin 0.3.DL", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/008_lifestyle.sql"), "utf8");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS phone_number"), "Kolom characters.phone_number wajib idempoten");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS hide_weapons"), "Kolom characters.hide_weapons wajib idempoten");
  for (const tbl of ["clothing_shops", "character_wardrobe", "character_toys", "phone_contacts", "phone_messages", "phone_posts"]) {
    assert.ok(sql.includes(`CREATE TABLE IF NOT EXISTS ${tbl}`), `Tabel ${tbl} wajib ada`);
  }
  assert.ok(sql.includes("Toko Baju Bandara LS") && sql.includes("Toko Aksesoris & Fashion LV"), "9 lokasi Toko Baju/Aksesoris wajib ada");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql), false, "Migrasi 008 dilarang memuat DELETE FROM");
  assert.equal(/\bHOPE\s+INDO\b/i.test(sql), false, "Nama server lama tidak boleh tersisa di SQL 008");

  const artCfg = fs.readFileSync(path.join(REPO_ROOT, "server/models/artconfig.txt"), "utf8");
  assert.doesNotMatch(artCfg, /20002|20008/);
  assert.equal((artCfg.match(/AddCharModel\(/g) || []).length, 14, "artconfig.txt wajib mendaftarkan 14 custom skin 0.3.DL");
});

test("M7-02 — struktur 3 halaman CEF (phone, wardrobe, radial): transparan, tepat 1 .glass-card, 0 backdrop-filter di CSS, 0 innerHTML, 0 <select>, ESC", () => {
  for (const page of ["phone", "wardrobe", "radial"]) {
    const html = fs.readFileSync(path.join(UI_SRC, `pages/${page}/index.html`), "utf8");
    const css = fs.readFileSync(path.join(UI_SRC, `pages/${page}/${page}.css`), "utf8");
    const js = fs.readFileSync(path.join(UI_SRC, `pages/${page}/${page}.js`), "utf8");

    assert.equal(/\binnerHTML\s*=/.test(js), false, `${page}.js dilarang memakai innerHTML`);
    assert.equal(/backdrop-filter\s*:/i.test(css), false, `${page}.css wajib 0 backdrop-filter`);
    assert.equal(/<select\b/i.test(html.replace(/<!--[\s\S]*?-->/g, "")), false, `${page}/index.html dilarang memakai <select>`);
    assert.equal((html.match(/class="[^"]*\bglass-card\b[^"]*"/g) || []).length, 1, `Tepat 1 .glass-card pada pages/${page}`);
    assert.match(css, /html,\s*body\s*\{[^}]*background:\s*transparent\s*!important/i);
    assert.ok(js.includes("cef:escape_menu"), `${page}.js wajib menangani cef:escape_menu`);
  }
});

test("M7-03 — logika Smartphone, Wardrobe (14 Custom Skin 0.3.DL + 12 Toys), Radial (32 Emotes) & renderer bebas XSS", () => {
  const fakeDoc = createFakeDocRejectingInnerHtml();
  const xss = '<img src=x onerror="alert(7)">';

  // Smartphone
  assert.equal(PHONE_GPS_DESTINATIONS.length, 8);
  assert.equal(validatePhonePost("abc").ok, false);
  assert.equal(validatePhonePost("Dijual Sultan mulus full modif").ok, true);
  const ps = parsePhoneState(JSON.stringify({ name: "Bent", phone: "555-1001", cash: 5000, bank: 20000, ktp: true }));
  assert.equal(ps.phone, "555-1001");
  const postEl = renderPhonePostCard(fakeDoc, { author: xss, number: "555-1001", content: xss, ts: "22:00" }, () => {});
  assert.equal(postEl.children[1].textContent, xss);

  // Wardrobe & Toys
  assert.equal(SKIN_CATALOG.filter((s) => s.cat === "custom").length, 14, "Wajib ada 14 custom skin 0.3.DL");
  assert.equal(TOY_CATALOG.length, 12, "Wajib ada 12 preset aksesoris");
  assert.equal(isValidSkinId(20001), true);
  for (const id of [20002, 20008]) {
    assert.equal(isValidSkinId(id), false);
  }
  assert.equal(isValidSkinId(20016), true);
  assert.equal(isValidSkinId(74), false);
  assert.equal(isValidSkinId(99999), false);
  const skinEl = renderSkinCardElement(fakeDoc, { id: 20001, label: xss }, { currentSkin: 299, nearShop: true, ownedMode: false });
  assert.equal(skinEl.children[1].textContent, xss);

  // Radial & Emotes
  assert.equal(RADIAL_EMOTES.length, 32, "Wajib ada 32 emote RP");
  assert.ok(filterEmotes("all", "duduk").length >= 2);
  assert.equal(filterEmotes("rp", "handsup").length, 1);
  const emEl = renderEmoteButtonElement(fakeDoc, { idx: 0, cmd: "lambai", label: xss });
  assert.equal(emEl.children[0].textContent, xss);
});

test("M7-04 — verifikasi statis Pawn modul lifestyle: 0 %s SQL, 0 mysql_query, 0 gettime(), 0 mutasi pCash/pBank, 0 HOPE, BROWSER_ID 1013..1015", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");

  assert.match(cfg, /#define\s+BROWSER_ID_PHONE\s+1013/);
  assert.match(cfg, /#define\s+BROWSER_ID_WARDROBE\s+1014/);
  assert.match(cfg, /#define\s+BROWSER_ID_RADIAL\s+1015/);
  assert.ok(bridge.includes("CefBridge_OpenPhone") && bridge.includes("CefBridge_OpenWardrobe") && bridge.includes("CefBridge_OpenRadial"));
  assert.ok(mainPwn.includes('#include "lifestyle/lifestyle_system.inc"'));
  assert.ok(mainPwn.includes("OnPlayerEditAttachedObject"));

  const files = [
    "server/src/lifestyle/lifestyle_config.inc",
    "server/src/lifestyle/lifestyle_wardrobe.inc",
    "server/src/lifestyle/lifestyle_phone.inc",
    "server/src/lifestyle/lifestyle_radial.inc",
    "server/src/lifestyle/lifestyle_system.inc",
  ];
  for (const rel of files) {
    const raw = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    const code = raw.replace(/\/\/.*$/gm, "").replace(/\/\*[\s\S]*?\*\//g, "");
    assert.equal(/\bmysql_query\s*\(/.test(code), false, `${rel} dilarang memakai mysql_query sinkron`);
    assert.equal(/\bgettime\s*\(/.test(code), false, `${rel} dilarang memakai gettime()`);
    assert.equal(/\[pCash\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pCash langsung`);
    assert.equal(/\[pBank\]\s*[+\-]?=/.test(code), false, `${rel} dilarang memutasi pBank langsung`);
    assert.equal(/\bHOPE\s+INDO\b/i.test(code), false, `${rel} tidak boleh mengandung HOPE INDO`);
    for (const m of code.matchAll(/mysql_format\s*\(([\s\S]*?)\);/g)) {
      assert.equal(m[1].includes("%s"), false, `${rel} tidak boleh memakai %s dalam mysql_format`);
    }
  }
});

test("Pilihan emote F3 sama dengan indeks, perintah dan label Pawn", () => {
  const source = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/lifestyle_config.inc"), "utf8");
  const defs = source.split("gEmoteDefs")[1].split("};")[0];
  const expected = [...defs.matchAll(/\{\s*"([^"]+)",\s*"([^"]+)"/g)]
    .map(([, cmd, label], idx) => ({ idx, cmd, label }));
  assert.deepEqual(RADIAL_EMOTES, expected);
});
