import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const REPO_ROOT = path.resolve(__dirname, "..", "..");
const UI_SRC = path.resolve(__dirname, "..", "src");

test("UPG-01 — Migrasi 009_ui_upgrade.sql idempoten (phone_ui_style & hud_style), 0 DELETE FROM", () => {
  const sql = fs.readFileSync(path.join(REPO_ROOT, "server/sql/009_ui_upgrade.sql"), "utf8");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS phone_ui_style"), "Kolom phone_ui_style wajib idempoten");
  assert.ok(sql.includes("ADD COLUMN IF NOT EXISTS hud_style"), "Kolom hud_style wajib idempoten");
  assert.equal(/^\s*USE\s+\w+\s*;/im.test(sql), false, "SQL 009 tidak boleh meng-hardcode USE db lain (harus memakai DB aktif samp_cef_rp)");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql), false, "SQL 009 dilarang memuat DELETE FROM");
});

test("UPG-02 — 3 Smartphone UI (phone_default, phone_sky, phone_y): tersedia, Settings switcher phone:switch_ui, 0 .webp ref", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  assert.ok(cfg.includes("CEF_URL_PHONE_DEFAULT"), "config.inc wajib mendefinisikan CEF_URL_PHONE_DEFAULT");
  assert.ok(cfg.includes("CEF_URL_PHONE_SKY"), "config.inc wajib mendefinisikan CEF_URL_PHONE_SKY");
  assert.ok(cfg.includes("CEF_URL_PHONE_Y"), "config.inc wajib mendefinisikan CEF_URL_PHONE_Y");

  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  assert.ok(bridge.includes('CEF_RegisterEvent("phone:switch_ui"'), "cef_bridge.inc wajib mendaftarkan phone:switch_ui");
  assert.ok(bridge.includes("CEF_URL_PHONE_SKY") && bridge.includes("CEF_URL_PHONE_Y"), "CefBridge_OpenPhone wajib memilih URL 3 UI HP");

  const phoneInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/lifestyle_phone.inc"), "utf8");
  assert.ok(phoneInc.includes("public OnCefPhoneSwitchUi"), "lifestyle_phone.inc wajib menangani OnCefPhoneSwitchUi");

  for (const dir of ["phone_default", "phone_sky", "phone_y"]) {
    const htmlPath = path.join(UI_SRC, `pages/${dir}/index.html`);
    const settingsPath = path.join(UI_SRC, `pages/${dir}/js/applications/settings.js`);
    assert.equal(fs.existsSync(htmlPath), true, `${dir}/index.html wajib ada`);
    assert.equal(fs.existsSync(settingsPath), true, `${dir}/js/applications/settings.js wajib ada`);
    const settingsJs = fs.readFileSync(settingsPath, "utf8");
    assert.ok(settingsJs.includes("phone:switch_ui"), `${dir} Settings wajib memiliki switcher phone:switch_ui`);
    assert.ok(settingsJs.includes("data-switch-ui"), `${dir} Settings wajib merender pilihan 3 model UI HP`);
  }

  // YSeries bebas referensi .webp agar lolos omp-cef v1.4.1
  const yState = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/state.js"), "utf8");
  const yMock = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/adapters/mock-adapter.js"), "utf8");
  assert.equal(/\.webp\b/i.test(yState), false, "phone_y/js/state.js tidak boleh merujuk .webp");
  assert.equal(/\.webp\b/i.test(yMock), false, "phone_y/js/adapters/mock-adapter.js tidak boleh merujuk .webp");
});

test("UPG-03 — HUD Klasik tetap default + GTA VI HUD Style + GF-UI Alert, Progress Bar & Left Help Text (0 backdrop-filter, 0 infinite)", () => {
  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudCss = fs.readFileSync(path.join(UI_SRC, "pages/hud/css/style.css"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");

  // Default tetap classic
  assert.match(hudJs, /hudStyle:\s*'classic'/, "HUD default wajib tetap classic");
  assert.ok(hudHtml.includes('id="gta6-hud-root"'), "HUD wajib menyertakan layer GTA VI");
  assert.ok(hudHtml.includes('data-hud-style="gta6"'), "/hudsettings wajib memiliki pilihan GTA VI Style");
  assert.ok(hudHtml.includes('id="gf-progress"'), "HUD wajib menyertakan GF-UI Progress Bar");
  assert.ok(hudHtml.includes('id="gf-textui"'), "HUD wajib menyertakan GF-UI Left Help Text");

  // Posisi alert tetap (Banner Top-Center, Toast Center-Right) & bergaya GF-UI
  assert.match(hudCss, /\.hud-banner-stack\s*\{[^}]*top:\s*18px;[^}]*left:\s*50%;/s);
  assert.match(hudCss, /\.hud-toast-stack\s*\{[^}]*top:\s*50%;[^}]*right:\s*20px;/s);
  assert.ok(hudCss.includes(".gf-toast-bar") && hudCss.includes(".gf-toast-icon"), "Alert wajib memakai style GF-UI");
  assert.ok(hudCss.includes(".gf-textui-left"), "Help text wajib diposisikan di sisi kiri (.gf-textui-left)");

  // Kinerja CEF ketat: 0 backdrop-filter & 0 infinite animation
  assert.equal(/backdrop-filter\s*:/i.test(hudCss), false, "HUD CSS wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(hudCss.replace(/\/\*[\s\S]*?\*\//g, "")), false, "HUD CSS wajib 0 animasi infinite");

  // Bridge event HUD lengkap
  for (const ev of ["hud:setStyle", "hud:progressStart", "hud:progressEnd", "hud:helpText"]) {
    assert.ok(hudJs.includes(`'${ev}'`), `hud.js wajib mendengarkan event ${ev}`);
  }
});

test("UPG-04 — Server Pawn: Progress Bar, Proximity Left Help Text, & 3D Bubble /me /do /oocl terpasang rapi", () => {
  const hudInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/hud_system.inc"), "utf8");
  const helpInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/hud/hud_helptext.inc"), "utf8");
  const rpChat = fs.readFileSync(path.join(REPO_ROOT, "server/src/commands/rp_chat.inc"), "utf8");
  const mainPwn = fs.readFileSync(path.join(REPO_ROOT, "server/gamemodes/main.pwn"), "utf8");
  const invSys = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/inventory_system.inc"), "utf8");
  const jobWorker = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_worker.inc"), "utf8");
  const crimeInc = fs.readFileSync(path.join(REPO_ROOT, "server/src/factions/faction_crime.inc"), "utf8");

  assert.ok(hudInc.includes("public Hud_StartProgress") && hudInc.includes("public Hud_ShowHelpText"));
  assert.ok(helpInc.includes("stock HudHelp_CheckPlayer"));
  assert.ok(mainPwn.includes('#include "hud/hud_helptext.inc"') && mainPwn.includes("HudHelp_CheckPlayer(i)"));
  assert.ok(invSys.includes("Hud_StartProgress("), "Makan/minum/item wajib menampilkan progress bar");
  assert.ok(jobWorker.includes("Hud_StartProgress("), "Menambang/tebang/bus wajib menampilkan progress bar");
  assert.ok(crimeInc.includes("Hud_StartProgress("), "Aktivitas kriminal/berburu wajib menampilkan progress bar");

  // 3D character bubble untuk /me, /do, /oocl
  assert.ok(rpChat.includes('alias:b("oocl")'), "Command /oocl wajib tersedia");
  assert.ok(rpChat.includes("RpChat_ShowCharacterBubble(playerid, \"me\""), "/me wajib tampil di karakter");
  assert.ok(rpChat.includes("RpChat_ShowCharacterBubble(playerid, \"do\""), "/do wajib tampil di karakter");
  assert.ok(rpChat.includes("RpChat_ShowCharacterBubble(playerid, \"oocl\""), "/oocl wajib tampil di karakter");
  assert.ok(mainPwn.includes("RpChat_Init()") && mainPwn.includes("RpChat_OnPlayerDisconnect(playerid)"));

  // Penanda 3D Text lokasi bebas instruksi "Tekan ALT" (dipindah ke Help Text kiri)
  for (const rel of [
    "server/src/vehicles/veh_world_points.inc",
    "server/src/jobs/job_disnaker_pasar.inc",
    "server/src/factions/faction_core.inc",
    "server/src/factions/faction_crime.inc",
    "server/src/lifestyle/lifestyle_wardrobe.inc",
  ]) {
    const content = fs.readFileSync(path.join(REPO_ROOT, rel), "utf8");
    assert.equal(/Tekan ALT/i.test(content), false, `${rel} tidak boleh memuat 'Tekan ALT' pada penanda 3D Text (dipindah ke GF-UI Help Text)`);
  }
});

test("REV-01 — 3 UI Smartphone memiliki 8 aplikasi & fungsi identik (Telepon, Pesan, M-Banking, Pengaturan, Kicau & Iklan, Layanan Kota, Maps GPS, Kalkulator)", () => {
  const defHome = fs.readFileSync(path.join(UI_SRC, "pages/phone_default/js/applications/homescreen.js"), "utf8");
  const defAdp = fs.readFileSync(path.join(UI_SRC, "pages/phone_default/js/adapters/sampCefAdapter.js"), "utf8");
  const skyState = fs.readFileSync(path.join(UI_SRC, "pages/phone_sky/js/state.js"), "utf8");
  const skyAdp = fs.readFileSync(path.join(UI_SRC, "pages/phone_sky/js/adapters/sampCefAdapter.js"), "utf8");
  const yIcons = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/services/icons.js"), "utf8");
  const yAdp = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/adapters/cef-adapter.js"), "utf8");

  for (const label of ["Telepon", "Pesan", "M-Banking", "Pengaturan", "Kicau & Iklan", "Layanan Kota", "Maps GPS", "Kalkulator"]) {
    assert.ok(defHome.includes(label), `phone_default wajib memuat aplikasi '${label}'`);
    assert.ok(skyState.includes(label), `phone_sky wajib memuat aplikasi '${label}'`);
    assert.ok(yIcons.includes(label), `phone_y wajib memuat aplikasi '${label}'`);
  }
  for (const adp of [defAdp, skyAdp, yAdp]) {
    assert.ok(adp.includes("phone:posts") && adp.includes("phone:create_post") && adp.includes("phone:service_call") && adp.includes("phone:gps"),
      "Semua adapter smartphone wajib terhubung ke event Kicau/Iklan, Layanan Kota, & Maps GPS");
  }
  // Regresi SMS iPhone 14 Pro Max Default (items/from) & Y-Series Titanium (phone:messageSend + thread)
  assert.ok(defAdp.includes("items: []") && defAdp.includes("from: isMe ? 'me' : 'them'"),
    "phone_default adapter wajib memakai struktur thread items[] & from agar SMS bisa dikirim");
  assert.ok(yAdp.includes("action === 'phone:messageSend'") && yAdp.includes("thread: threadObj"),
    "phone_y adapter wajib menangani phone:messageSend & mengembalikan thread");
});

test("REV-02 — World2D CEF RP Bubble (/me, /do, /oocl) tampil untuk diri sendiri & sekitar, 0 backdrop-filter, 0 innerHTML", () => {
  const cfg = fs.readFileSync(path.join(REPO_ROOT, "server/src/core/config.inc"), "utf8");
  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const rpChat = fs.readFileSync(path.join(REPO_ROOT, "server/src/commands/rp_chat.inc"), "utf8");
  const bHtml = fs.readFileSync(path.join(UI_SRC, "pages/rpbubble/index.html"), "utf8");
  const bCss = fs.readFileSync(path.join(UI_SRC, "pages/rpbubble/rpbubble.css"), "utf8");
  const bJs = fs.readFileSync(path.join(UI_SRC, "pages/rpbubble/rpbubble.js"), "utf8");

  assert.ok(cfg.includes("CEF_URL_RPBUBBLE") && cfg.includes("BROWSER_ID_RPBUBBLE_BASE"));
  assert.ok(bridge.includes('CEF_RegisterEvent("rpbubble:ready"') && bridge.includes('CEF_RegisterEvent("rpbubble:shown"') && bridge.includes("RpChat_OnCefBrowserCreated"));
  assert.ok(rpChat.includes("CEF_CreateWorld2DBrowser") && rpChat.includes("CEF_SetWorld2DBrowserPos") && rpChat.includes("viewer == speaker") && rpChat.includes("gRpBubbleViewerAck") && rpChat.includes("OnCefRpBubbleShown"));
  assert.ok(bHtml.includes('id="bubblePrefix"') && bHtml.includes('id="bubbleText"'));
  assert.equal(/backdrop-filter\s*:/i.test(bCss), false, "rpbubble.css wajib 0 backdrop-filter");
  assert.equal(/\binfinite\b/i.test(bCss.replace(/\/\*[\s\S]*?\*\//g, "")), false, "rpbubble.css wajib 0 animasi infinite");
  assert.equal(/\.innerHTML\s*=/.test(bJs), false, "rpbubble.js wajib 0 innerHTML");
  assert.ok(bJs.includes("rpbubble:ready") && bJs.includes("rpbubble:set") && bJs.includes("rpbubble:shown") && bJs.includes("visibilitychange"));
});

test("REV-03 — Pemisahan Keybind (F1/F2/F3/M/3/L), Kartu Identitas Fisik (010 SQL + Tas + HUD), & Panel Kelola Kendaraan khusus di kendaraan", async () => {
  const sql10 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/010_revisi_ui_cards.sql"), "utf8");
  assert.equal(/^\s*USE\s+\w+\s*;/im.test(sql10), false, "SQL 010 tidak boleh meng-hardcode USE db");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql10), false, "SQL 010 dilarang memuat DELETE FROM");
  for (const code of ["card_ktp", "card_sim", "card_bpjs", "card_hunt"]) {
    assert.ok(sql10.includes(code), `SQL 010 wajib mendaftarkan item kartu fisik ${code}`);
  }

  const bridge = fs.readFileSync(path.join(REPO_ROOT, "server/src/cef/cef_bridge.inc"), "utf8");
  const lifeSys = fs.readFileSync(path.join(REPO_ROOT, "server/src/lifestyle/lifestyle_system.inc"), "utf8");
  assert.equal(lifeSys.includes("KEY_NO"), false, "Radial Menu tidak boleh lagi terikat tombol N (KEY_NO)");
  for (const vk of ["0x70", "0x71", "0x72", "0x4D", "0x4B", "0x4C"]) {
    assert.ok(bridge.includes(vk), `cef_bridge.inc wajib menangani pintasan ${vk}`);
  }
  assert.ok(bridge.includes("Radial_ToggleHotkey(playerid, 0)") && bridge.includes("Radial_ToggleHotkey(playerid, 1)"));
  assert.ok(bridge.includes("Inv_ToggleTasHotkey") && bridge.includes("Phone_ToggleHotkey") && bridge.includes("Wardrobe_ToggleHotkey") && bridge.includes("Veh_ToggleLockHotkey"));

  const hudHtml = fs.readFileSync(path.join(UI_SRC, "pages/hud/index.html"), "utf8");
  const hudJs = fs.readFileSync(path.join(UI_SRC, "pages/hud/hud.js"), "utf8");
  assert.ok(hudHtml.includes('id="ki-idcard"') && hudJs.includes("'hud:idCard'"));

  const invSys = fs.readFileSync(path.join(REPO_ROOT, "server/src/inventory/inventory_system.inc"), "utf8");
  assert.ok(invSys.includes("Inv_ShowIdentityCard") && invSys.includes("INV_ITEM_CARD_KTP") && invSys.includes("INV_ITEM_CARD_HUNT"));

  // Menu Kelola Kendaraan hanya muncul saat di dalam kendaraan; HP/Tas/Wardrobe/Identitas sudah dipisah dari Radial
  const { buildRadialActionItems } = await import("../src/pages/radial/radial.js");
  const onFoot = buildRadialActionItems({ inVehicle: false, hasFaction: true, hideWeapons: false });
  const inVeh = buildRadialActionItems({ inVehicle: true, hasFaction: true, hideWeapons: false });
  assert.equal(onFoot.some((a) => a.id === "open_vehctrl"), false, "Kelola Kendaraan tidak boleh muncul saat berjalan kaki");
  assert.equal(inVeh.some((a) => a.id === "open_vehctrl"), true, "Kelola Kendaraan wajib muncul saat berada di dalam kendaraan");
  for (const removed of ["open_phone", "open_inv", "open_wardrobe", "show_id", "stop_anim", "call_911", "open_hud_settings", "toggle_weapons", "open_job"]) {
    assert.equal(onFoot.some((a) => a.id === removed), false, `Item ${removed} wajib sudah dipisah/dihapus dari Radial Menu`);
  }
  assert.equal(onFoot.some((a) => a.id === "open_faction"), true, "Panel Duty Fraksi wajib tampil untuk anggota faksi");
});

test("REV-04 — Penambang: batu tambang bebas pemicu ALT langsung & memakai Otot Mata tanpa spam notifikasi", () => {
  const jobWorker = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_worker.inc"), "utf8");
  const jobSys = fs.readFileSync(path.join(REPO_ROOT, "server/src/jobs/job_system.inc"), "utf8");
  assert.ok(jobWorker.includes("JobMiner_TryMine(playerid, bool:silentIfOutside = false)"), "JobMiner_TryMine wajib memiliki flag silentIfOutside");
  assert.equal(/KEY_WALK/.test(jobSys), false, "Job_OnKeyStateChange tidak boleh memicu ALT langsung pada batu tambang (pindah ke ox_target)");
  assert.ok(jobSys.includes("Job_MinerWashHotkey"), "Cuci batu wajib menggunakan tombol E pada area polygon sungai");
});

test("REV-05 — Ketiga UI HP bebas data dummy (kontak, SMS, riwayat, transaksi, notifikasi)", () => {
  const defFallback = fs.readFileSync(path.join(UI_SRC, "pages/phone_default/js/adapters/mockDataFallback.js"), "utf8");
  const skyFallback = fs.readFileSync(path.join(UI_SRC, "pages/phone_sky/js/services/mockDataFallback.js"), "utf8");
  const yState = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/state.js"), "utf8");
  const yMock = fs.readFileSync(path.join(UI_SRC, "pages/phone_y/js/adapters/mock-adapter.js"), "utf8");

  for (const dummy of ["Jack Sun", "Pablo Mechanic", "GRIT DSGN", "Dr. Sarah Vance", "Carlos Cab", "LS-4820-0332"]) {
    assert.equal(defFallback.includes(dummy), false, `phone_default tidak boleh memuat dummy '${dummy}'`);
  }
  for (const dummy of ["Daren Pratama", "Raka Wijaya", "Nadia Kusuma", "Bima Santoso", "Vino Mahendra", "LS-4820-9914"]) {
    assert.equal(skyFallback.includes(dummy), false, `phone_sky tidak boleh memuat dummy '${dummy}'`);
  }
  for (const dummy of ["5550194821", "Midnight City Drive", "LS Mobile 5G"]) {
    assert.equal(yState.includes(dummy), false, `phone_y state.js tidak boleh memuat dummy '${dummy}'`);
  }
  for (const dummy of ["Maze Bank", "5550100001"]) {
    assert.equal(yMock.includes(dummy), false, `phone_y mock-adapter.js tidak boleh memuat dummy '${dummy}'`);
  }
});

test("REV-06 — Paket 6 UI FiveM (Radial, Kelola Kendaraan, Garasi, Dokumen, Billing, Bank/ATM) & SQL 011 bersih", () => {
  const sql11 = fs.readFileSync(path.join(REPO_ROOT, "server/sql/011_documents_billing.sql"), "utf8");
  assert.equal(/^\s*USE\s+\w+\s*;/im.test(sql11), false, "SQL 011 tidak boleh meng-hardcode USE db");
  assert.equal(/\bDELETE\s+FROM\b/i.test(sql11), false, "SQL 011 dilarang memuat DELETE FROM");
  for (const tbl of ["player_documents", "player_document_copies", "player_bills"]) {
    assert.ok(sql11.includes(tbl), `SQL 011 wajib mendefinisikan tabel ${tbl}`);
  }

  for (const page of ["radial", "vehctrl", "garage", "documents", "billing", "bank"]) {
    const html = fs.readFileSync(path.join(UI_SRC, `pages/${page}/index.html`), "utf8");
    const css = fs.readFileSync(path.join(UI_SRC, `pages/${page}/${page}.css`), "utf8");
    const js = fs.readFileSync(path.join(UI_SRC, `pages/${page}/${page}.js`), "utf8");
    assert.equal(/<select\b/i.test(html), false, `${page}/index.html wajib 0 <select>`);
    assert.equal(/backdrop-filter\s*:/i.test(css), false, `${page}/${page}.css wajib 0 backdrop-filter`);
    assert.equal(/\.innerHTML\s*=/.test(js), false, `${page}/${page}.js wajib 0 innerHTML`);
  }

  const bankSys = fs.readFileSync(path.join(REPO_ROOT, "server/src/economy/bank_system.inc"), "utf8");
  assert.ok(bankSys.includes("gBankAccessMode") && bankSys.includes("Atm_IsPlayerNearBankBranch") && bankSys.includes('bank:mode'),
    "bank_system.inc wajib memisahkan akses Kantor Bank vs ATM (setor tunai hanya di Kantor Bank)");
});
