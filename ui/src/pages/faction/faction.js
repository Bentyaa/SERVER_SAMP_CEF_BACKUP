/**
 * Panel Duty & Operasional Per-Faksi — EVOSTATE Roleplay (BROWSER_ID_FACTION = 1012)
 * - 7 Panel Resmi Goodside yang berbeda total (SAPD, EMS, Pemerintah, Bengkel, Pedagang, Gojek, Trans) + Panel Sindikat.
 * - Setiap faksi memiliki tema, tab, mekanik lapangan, kategori laporan, & buku log duty persisten (`faction_duty_logs`).
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent), 0 <select> native.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const FACTION_PANEL_PROFILES = Object.freeze({
  1: Object.freeze({
    id: 1,
    theme: "theme-sapd",
    emblem: "POLDA · MDC",
    panelTitle: "TERMINAL MDC & PATROLI SAPD",
    opsTabLabel: "Patroli 911 & Lapangan",
    dutyTabLabel: "Laporan Patroli",
    rosterTabLabel: "Personel & Kas",
    blacklistTabLabel: "Surat & Blacklist",
    reportTitle: "LAPORAN SHIFT PATROLI SAPD",
    reportHint: "Laporkan hasil patroli, razia, tilang, atau penangkapan selama shift.",
    reportCategories: ["Patroli Kota", "Tilang & Razia", "Penangkapan", "Pengawalan"],
    commands: "/duty · /brankas · /fveh · /r · /taser · /togsiren · /flare · /callsign · /cone · /roadblock · /spike · /melt · /trace · /makeskck · /makegunlic · /blacklist",
    gpsButtons: [
      { code: 1, label: "GPS Polda (Duty)" },
      { code: 2, label: "GPS Brankas SAPD" },
      { code: 3, label: "GPS Garasi Patroli" },
      { code: 4, label: "GPS Penjara Federal" },
    ],
  }),
  2: Object.freeze({
    id: 2,
    theme: "theme-ems",
    emblem: "IGD · EMS",
    panelTitle: "SISTEM MEDIS & IGD RUMAH SAKIT",
    opsTabLabel: "Tindakan IGD & Radar KO",
    dutyTabLabel: "Laporan Medis",
    rosterTabLabel: "Tenaga Medis & Kas",
    blacklistTabLabel: "Surat & Blacklist",
    reportTitle: "LAPORAN SHIFT MEDIS & IGD",
    reportHint: "Catat penanganan evakuasi darurat, pasien IGD, dan penerbitan BPJS.",
    reportCategories: ["Evakuasi Darurat", "Rawat IGD", "Penerbitan BPJS", "Siaga Ambulans"],
    commands: "/duty · /brankas · /fveh · /r · /tolong [id] · /obati [id] · /buatbpjs [id] · /tandu [id|load|drop] · /makesks [id] · /dlog [id] · /blacklist",
    gpsButtons: [
      { code: 1, label: "GPS RS (Duty)" },
      { code: 2, label: "GPS Brankas Medis" },
      { code: 3, label: "GPS Garasi Ambulans" },
    ],
  }),
  3: Object.freeze({
    id: 3,
    theme: "theme-pemerintah",
    emblem: "BALAI KOTA",
    panelTitle: "PORTAL APARATUR PEMERINTAH KOTA",
    opsTabLabel: "Loket Layanan & Siaran",
    dutyTabLabel: "Laporan Aparatur",
    rosterTabLabel: "Pegawai & Kas Negara",
    blacklistTabLabel: "Surat & Blacklist",
    reportTitle: "LAPORAN PELAYANAN APARATUR",
    reportHint: "Dokumentasikan pelayanan dokumen kependudukan, izin berburu, dan pengumuman kota.",
    reportCategories: ["Pelayanan KTP", "Izin Berburu", "Pengumuman Kota", "Rapat & Regulasi"],
    commands: "/duty · /brankas · /fveh · /r · /buatktp [id] · /takektp [id] · /ubahnamaktp [id] [Nama_Baru] · /makekta [id] · /buatizinburu [id] · /blacklist",
    gpsButtons: [
      { code: 1, label: "GPS Balai Kota (Duty)" },
      { code: 2, label: "GPS Brankas Negara" },
      { code: 3, label: "GPS Garasi Dinas" },
    ],
  }),
  4: Object.freeze({
    id: 4,
    theme: "theme-bengkel",
    emblem: "WORKSHOP",
    panelTitle: "MEJA WORKSHOP MEKANIK KOTA",
    opsTabLabel: "Workshop & Servis",
    dutyTabLabel: "Laporan Servis",
    rosterTabLabel: "Personel & Kas",
    blacklistTabLabel: "Blacklist Faksi",
    reportTitle: "LAPORAN SHIFT WORKSHOP BENGKEL",
    reportHint: "Catat perbaikan mesin, repaint bodi, servis panggilan, dan stok komponen.",
    reportCategories: ["Servis Mesin", "Repaint & Modif", "Servis Panggilan", "Restok Komponen"],
    commands: "/duty · /brankas · /fveh · /r · /repair · /repaint [c1] [c2] · /belikomponen [qty]",
    gpsButtons: [
      { code: 1, label: "GPS Bengkel (Duty)" },
      { code: 2, label: "GPS Brankas Bengkel" },
      { code: 3, label: "GPS Garasi Tow" },
      { code: 5, label: "GPS Toko Komponen" },
    ],
  }),
  5: Object.freeze({
    id: 5,
    theme: "theme-pedagang",
    emblem: "RESTO & LOUNGE",
    panelTitle: "DAPUR & KASIR RESTORAN PEDAGANG",
    opsTabLabel: "Dapur & 18 Resep Lounge",
    dutyTabLabel: "Laporan Penjualan",
    rosterTabLabel: "Personel & Kas",
    blacklistTabLabel: "Blacklist Faksi",
    reportTitle: "LAPORAN SHIFT KULINER & PENJUALAN",
    reportHint: "Rekap hidangan yang diracik, pesanan pelanggan, dan layanan katering kota.",
    reportCategories: ["Racik Hidangan", "Layanan Kasir", "Katering Event", "Stok Dapur"],
    commands: "/duty · /brankas · /fveh · /r · /invite [id]",
    gpsButtons: [
      { code: 1, label: "GPS Dapur & Duty" },
      { code: 2, label: "GPS Brankas Resto" },
      { code: 3, label: "GPS Garasi Antar" },
    ],
  }),
  6: Object.freeze({
    id: 6,
    theme: "theme-gojek",
    emblem: "DRIVER APP",
    panelTitle: "APLIKASI DRIVER GOJEK KOTA IMPIAN",
    opsTabLabel: "Radar Order & Argo",
    dutyTabLabel: "Laporan Driver",
    rosterTabLabel: "Mitra & Kas",
    reportTitle: "LAPORAN SHIFT DRIVER GOJEK",
    reportHint: "Catat order antar penumpang, pengantaran barang, dan kondisi pangkalan.",
    reportCategories: ["Antar Penumpang", "Antar Barang", "Order Selesai", "Siaga Pangkalan"],
    commands: "/duty · /brankas · /fveh · /r · (Warga pesan via /gojek)",
    gpsButtons: [
      { code: 1, label: "GPS Basecamp (Duty)" },
      { code: 2, label: "GPS Brankas Basecamp" },
      { code: 3, label: "GPS Garasi Motor" },
    ],
  }),
  7: Object.freeze({
    id: 7,
    theme: "theme-trans",
    emblem: "DISPATCH TAKSI",
    panelTitle: "PUSAT DISPATCH TAKSI TRANS KOTA",
    opsTabLabel: "Dispatch & Argo Taksi",
    dutyTabLabel: "Laporan Armada",
    rosterTabLabel: "Pengemudi & Kas",
    reportTitle: "LAPORAN SHIFT ARMADA TRANS",
    reportHint: "Rekap perjalanan taksi dalam kota, jemputan terminal, dan tarif argo.",
    reportCategories: ["Trip Dalam Kota", "Jemput Terminal", "Order Taksi", "Siaga Pool"],
    commands: "/duty · /brankas · /fveh · /r · (Warga pesan via /taksi)",
    gpsButtons: [
      { code: 1, label: "GPS Pool Taksi (Duty)" },
      { code: 2, label: "GPS Brankas Pool" },
      { code: 3, label: "GPS Garasi Armada" },
    ],
  }),
  8: Object.freeze({
    id: 8,
    theme: "theme-families",
    emblem: "SINDIKAT",
    panelTitle: "MARKAS OPERASI SINDIKAT KOTA",
    opsTabLabel: "Wilayah & GPS Operasi",
    dutyTabLabel: "Catatan Operasi",
    rosterTabLabel: "Anggota & Kas",
    reportTitle: "CATATAN OPERASI SINDIKAT",
    reportHint: "Catat pergerakan logistik, kontrol wilayah, dan hasil operasi lapangan.",
    reportCategories: ["Operasi Wilayah", "Distribusi Logistik", "Pengumpulan Dana", "Pantauan Lapangan"],
    commands: "/duty · /brankas · /fveh · /r · /rampok · /panen · /olahkanabis · /ambiluranium · /olahuranium · /jualgelap",
    gpsButtons: [
      { code: 1, label: "GPS Markas (Duty)" },
      { code: 2, label: "GPS Brankas Sindikat" },
      { code: 3, label: "GPS Garasi Markas" },
      { code: 6, label: "GPS Olah Kanabis" },
      { code: 7, label: "GPS Mixer Uranium" },
      { code: 8, label: "GPS Pasar Gelap" },
    ],
  }),
});

export const BENGKEL_PAINT_SWATCHES = Object.freeze([
  { id: 1, label: "Putih", hex: "#f8fafc" },
  { id: 0, label: "Hitam", hex: "#111827" },
  { id: 3, label: "Merah", hex: "#dc2626" },
  { id: 79, label: "Biru", hex: "#2563eb" },
  { id: 6, label: "Kuning", hex: "#facc15" },
  { id: 86, label: "Hijau", hex: "#16a34a" },
  { id: 8, label: "Perak", hex: "#94a3b8" },
  { id: 65, label: "Emas", hex: "#d97706" },
  { id: 149, label: "Ungu", hex: "#9333ea" },
  { id: 158, label: "Oranye", hex: "#ea580c" },
]);

export const PEDAGANG_MENU_ITEMS = Object.freeze([
  { id: 2, name: "Nasi Goreng", desc: "+38 Lapar · Biaya bahan $15", tag: "MAKANAN" },
  { id: 6, name: "Burger Ayam", desc: "+32 Lapar · Biaya bahan $15", tag: "MAKANAN" },
  { id: 1, name: "Air Mineral", desc: "+40 Haus · Biaya bahan $15", tag: "MINUMAN" },
  { id: 5, name: "Soda Sprunk", desc: "+30 Haus · Biaya bahan $15", tag: "MINUMAN" },
]);

export const LOUNGE_18_RECIPES = Object.freeze([
  { idx: 0, itemId: 2, name: "Nasi Goreng", cat: "makanan", ing: "Beras, Garam, Sambal" },
  { idx: 1, itemId: 33, name: "Bakso Hangat", cat: "makanan", ing: "Ayam Potong, Sambal, Garam" },
  { idx: 2, itemId: 35, name: "Nasi Pecel", cat: "makanan", ing: "Beras, Sambal, Garam" },
  { idx: 3, itemId: 34, name: "Bubur Pedas", cat: "makanan", ing: "Beras, Sambal, Cabai" },
  { idx: 4, itemId: 64, name: "Susu Murni", cat: "minuman", ing: "Gula, Susu Segar" },
  { idx: 5, itemId: 42, name: "Kopi Susu", cat: "minuman", ing: "Gula, Air Mineral" },
  { idx: 6, itemId: 41, name: "Choco Matcha", cat: "minuman", ing: "Gula, Susu Murni" },
  { idx: 7, itemId: 39, name: "Es Teh Manis", cat: "minuman", ing: "Gula, Air Mineral" },
  { idx: 8, itemId: 36, name: "Nasi Uduk", cat: "makanan", ing: "Beras, Garam, Ayam Potong" },
  { idx: 9, itemId: 37, name: "Kebab A5 Spesial", cat: "makanan", ing: "Daging Rusa, Sambal, Garam" },
  { idx: 10, itemId: 38, name: "Tahu Bulat", cat: "makanan", ing: "Garam, Minyak Sawit" },
  { idx: 11, itemId: 6, name: "Burger Ayam", cat: "makanan", ing: "Ayam Potong, Sambal, Garam" },
  { idx: 12, itemId: 40, name: "Es Teh Jeruk", cat: "minuman", ing: "Gula, Air Mineral" },
  { idx: 13, itemId: 43, name: "Jus Apel Segar", cat: "minuman", ing: "Gula, Air Mineral, Susu Murni" },
  { idx: 14, itemId: 44, name: "Bir Dingin", cat: "minuman", ing: "Beras, Gula, Air Mineral" },
  { idx: 15, itemId: 46, name: "Anggur Merah (Wine)", cat: "minuman", ing: "Gula, Air Mineral" },
  { idx: 16, itemId: 45, name: "Vodka", cat: "minuman", ing: "Beras, Gula, Air, Garam Kristal" },
  { idx: 17, itemId: 47, name: "Tequila", cat: "minuman", ing: "Gula, Garam, Air Mineral" },
]);

export function getFactionPanelProfile(factionId) {
  return FACTION_PANEL_PROFILES[Number(factionId)] || FACTION_PANEL_PROFILES[1];
}

export function getAllowedTabsForState(st) {
  if (!st || typeof st !== "object") return ["family"];
  const mode = String(st.panelMode || (st.factionId >= 1 && st.factionId <= 8 ? "faction" : "family")).toLowerCase();
  if (mode === "family") return ["family"];
  if (mode === "dlog") return ["dlog"];
  const fid = Number(st.factionId) || 0;
  if (fid < 1 || fid > 8) return ["family"];
  if (fid === 1) return ["ops", "mdc", "duty", "roster", "blacklist"];
  if (fid === 2) return ["ops", "dlog", "duty", "roster", "blacklist"];
  return ["ops", "duty", "roster", "blacklist"];
}

export function formatUsd(amount) {
  const num = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(num);
  const formatted = abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${num < 0 ? "-" : ""}$${formatted}`;
}

export function formatShiftDuration(totalSec) {
  const sec = Math.max(0, Math.trunc(Number(totalSec) || 0));
  const h = Math.floor(sec / 3600);
  const m = Math.floor((sec % 3600) / 60);
  const s = sec % 60;
  return `${String(h).padStart(2, "0")}:${String(m).padStart(2, "0")}:${String(s).padStart(2, "0")}`;
}

export function validateVaultAmount(rawVal, maxAllowed = 5000000) {
  const parsed = Number.parseInt(String(rawVal ?? "").trim(), 10);
  if (!Number.isInteger(parsed) || parsed < 100) {
    return { ok: false, amount: 0, error: "Minimal nominal kas faksi adalah $100." };
  }
  if (parsed > maxAllowed) {
    return { ok: false, amount: 0, error: `Nominal melebihi batas (${formatUsd(maxAllowed)}).` };
  }
  return { ok: true, amount: parsed, error: "" };
}

export function validateDutyReport(category, rawNote) {
  const cleanNote = String(rawNote ?? "").replace(/[\u0000-\u001F\u007F]/g, " ").replace(/\s+/g, " ").trim();
  const cleanCat = String(category ?? "Laporan").replace(/[\u0000-\u001F\u007F]/g, " ").trim() || "Laporan";
  if (cleanNote.length < 5) {
    return { ok: false, category: cleanCat, note: cleanNote, error: "Catatan laporan kegiatan wajib minimal 5 karakter." };
  }
  if (cleanNote.length > 140) {
    return { ok: false, category: cleanCat, note: cleanNote.slice(0, 140), error: "Catatan laporan maksimal 140 karakter." };
  }
  return { ok: true, category: cleanCat, note: cleanNote, error: "" };
}

export function parseFactionStatePayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const p = JSON.parse(rawJson);
    if (!p || typeof p !== "object") return null;
    return {
      panelMode: String(p.panelMode || (Number(p.factionId) >= 1 && Number(p.factionId) <= 8 ? "faction" : "family")),
      factionId: Number(p.factionId) || 0,
      name: String(p.name || "Faksi EVOSTATE"),
      tag: String(p.tag || "FAKSI"),
      color: String(p.color || "#38BDF8"),
      vault: Number(p.vault) || 0,
      selfPid: Number(p.selfPid) ?? -1,
      rank: Number(p.rank) || 0,
      rankName: String(p.rankName || "Anggota"),
      duty: Boolean(p.duty),
      dutySec: Math.max(0, Number(p.dutySec) || 0),
      shiftActions: Math.max(0, Number(p.shiftActions) || 0),
      canManage: Boolean(p.canManage),
      nearDuty: Boolean(p.nearDuty),
      inBay: Boolean(p.inBay),
      compCount: Math.max(0, Number(p.compCount) || 0),
      cash: Number(p.cash) || 0,
      bank: Number(p.bank) || 0,
      redMoney: Number(p.redMoney) || 0,
      onlineTotal: Number(p.onlineTotal) || 0,
      onlineDuty: Number(p.onlineDuty) || 0,
      initialTab: String(p.initialTab || "ops"),
      isAdmin: Boolean(p.isAdmin),
      inFamily: Boolean(p.inFamily),
      familyId: Number(p.familyId) || 0,
      members: Array.isArray(p.members) ? p.members : [],
      nearby: Array.isArray(p.nearby) ? p.nearby : [],
      extra: p.extra && typeof p.extra === "object" ? p.extra : {},
    };
  } catch {
    return null;
  }
}

export function parseFamilyStatePayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const p = JSON.parse(rawJson);
    if (!p || typeof p !== "object") return null;
    return {
      inFamily: Boolean(p.inFamily),
      myRedMoney: Number(p.myRedMoney) || 0,
      myCash: Number(p.myCash) || 0,
      myFamily: p.myFamily && typeof p.myFamily === "object" ? p.myFamily : null,
      members: Array.isArray(p.members) ? p.members : [],
      directory: Array.isArray(p.directory) ? p.directory : [],
    };
  } catch {
    return null;
  }
}

export function parseMdcListPayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return [];
  try {
    const p = JSON.parse(rawJson);
    return Array.isArray(p?.items) ? p.items : [];
  } catch {
    return [];
  }
}

export function parseDlogPayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const p = JSON.parse(rawJson);
    if (!p || typeof p !== "object") return null;
    return {
      targetPid: Number(p.targetPid) ?? -1,
      targetName: String(p.targetName || "Warga"),
      hp: Number(p.hp) || 0,
      ap: Number(p.ap) || 0,
      ko: Boolean(p.ko),
      logs: Array.isArray(p.logs) ? p.logs : [],
    };
  } catch {
    return null;
  }
}

export function parseBlacklistPayload(rawJson) {
  return parseMdcListPayload(rawJson);
}

export function parseFactionLogsPayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return [];
  try {
    const p = JSON.parse(rawJson);
    return Array.isArray(p?.logs) ? p.logs : [];
  } catch {
    return [];
  }
}

export function renderFactionMemberRow(doc, member, { canManage, selfPid, selfRank, onAction }) {
  const row = doc.createElement("div");
  row.className = "member-row";
  row.setAttribute("role", "listitem");

  const info = doc.createElement("div");
  info.className = "member-info";

  const nameEl = doc.createElement("span");
  nameEl.className = "member-name";
  nameEl.textContent = `[ID ${member.pid}] ${member.name}`;

  const metaEl = doc.createElement("span");
  metaEl.className = "member-meta";
  metaEl.textContent = `Rank ${member.rank} · ${member.rankName}`;
  info.append(nameEl, metaEl);

  const actions = doc.createElement("div");
  actions.className = "member-actions";

  const badge = doc.createElement("span");
  badge.className = `status-badge ${member.duty ? "is-ok" : "is-warn"}`;
  badge.textContent = member.duty ? "ON DUTY" : "OFF";
  actions.appendChild(badge);

  if (canManage && member.pid !== selfPid && member.rank < selfRank) {
    if (member.rank + 1 < selfRank) {
      const pBtn = doc.createElement("button");
      pBtn.type = "button";
      pBtn.className = "mini-btn";
      pBtn.textContent = "Naik";
      if (onAction) pBtn.addEventListener("click", () => onAction("promote", member.pid));
      actions.appendChild(pBtn);
    }
    if (member.rank > 1) {
      const dBtn = doc.createElement("button");
      dBtn.type = "button";
      dBtn.className = "mini-btn";
      dBtn.textContent = "Turun";
      if (onAction) dBtn.addEventListener("click", () => onAction("demote", member.pid));
      actions.appendChild(dBtn);
    }
    const kBtn = doc.createElement("button");
    kBtn.type = "button";
    kBtn.className = "mini-btn is-danger";
    kBtn.textContent = "Kick";
    if (onAction) kBtn.addEventListener("click", () => onAction("kick", member.pid));
    actions.appendChild(kBtn);
  }

  row.append(info, actions);
  return row;
}

export function renderDutyLogRow(doc, log) {
  const row = doc.createElement("div");
  row.className = "log-row";
  row.setAttribute("role", "listitem");

  const info = doc.createElement("div");
  info.className = "item-card-main";

  const title = doc.createElement("span");
  title.className = "item-card-title";
  title.textContent = `${log.name || "Anggota"} · ${log.ts || "--/-- --:--"}`;

  const sub = doc.createElement("span");
  sub.className = "item-card-sub";
  sub.textContent = String(log.summary || "-");
  info.append(title, sub);

  const badge = doc.createElement("span");
  const t = String(log.type || "report");
  const typeMap = {
    duty_start: { cls: "status-badge is-ok", txt: "SHIFT MULAI" },
    duty_end: { cls: "status-badge is-warn", txt: "SHIFT SELESAI" },
    service: { cls: "status-badge is-info", txt: "LAYANAN" },
    report: { cls: "status-badge is-info", txt: "LAPORAN" },
  };
  const cfg = typeMap[t] || typeMap.report;
  badge.className = cfg.cls;
  badge.textContent = cfg.txt;

  row.append(info, badge);
  return row;
}

function initFactionApp() {
  const els = {
    panel: document.getElementById("facPanel"),
    emblemBadge: document.getElementById("facEmblemBadge"),
    title: document.getElementById("facTitle"),
    subtitle: document.getElementById("facSubtitle"),
    vaultVal: document.getElementById("facVaultVal"),
    vaultPill: document.getElementById("facVaultVal")?.closest(".fac-pill") || null,
    shiftStrip: document.querySelector(".fac-shift-strip"),
    facTabsNav: document.querySelector(".fac-tabs"),
    sideVaultVal: document.getElementById("sideVaultVal"),
    selfCashVal: document.getElementById("selfCashVal"),
    dutyPill: document.getElementById("facDutyPill"),
    shiftTimerVal: document.getElementById("shiftTimerVal"),
    shiftActionsVal: document.getElementById("shiftActionsVal"),
    onlineSummary: document.getElementById("onlineSummary"),
    nearDutyHint: document.getElementById("nearDutyHint"),
    toggleDutyBtn: document.getElementById("toggleDutyBtn"),
    refreshBtn: document.getElementById("refreshBtn"),
    closeBtn: document.getElementById("closeBtn"),
    feedback: document.getElementById("feedbackBanner"),
    tabBtnOps: document.getElementById("tabBtnOps"),
    tabBtnMdc: document.getElementById("tabBtnMdc"),
    tabBtnDlog: document.getElementById("tabBtnDlog"),
    tabBtnDuty: document.getElementById("tabBtnDuty"),
    tabBtnRoster: document.getElementById("tabBtnRoster"),
    tabBtnBlacklist: document.getElementById("tabBtnBlacklist"),
    tabBtnFamily: document.getElementById("tabBtnFamily"),
    viewOps: document.getElementById("viewOps"),
    viewMdc: document.getElementById("viewMdc"),
    viewDlog: document.getElementById("viewDlog"),
    viewDuty: document.getElementById("viewDuty"),
    viewRoster: document.getElementById("viewRoster"),
    viewBlacklist: document.getElementById("viewBlacklist"),
    viewFamily: document.getElementById("viewFamily"),
    workspace: document.getElementById("factionWorkspace"),
    mdcWorkspace: document.getElementById("mdcWorkspace"),
    dlogWorkspace: document.getElementById("dlogWorkspace"),
    blacklistWorkspace: document.getElementById("blacklistWorkspace"),
    familyWorkspace: document.getElementById("familyWorkspace"),
    reportCardTitle: document.getElementById("reportCardTitle"),
    reportCardHint: document.getElementById("reportCardHint"),
    reportCategoryPills: document.getElementById("reportCategoryPills"),
    reportNoteInput: document.getElementById("reportNoteInput"),
    submitReportBtn: document.getElementById("submitReportBtn"),
    logsHeading: document.getElementById("logsHeading"),
    logsCountBadge: document.getElementById("logsCountBadge"),
    dutyLogsList: document.getElementById("dutyLogsList"),
    rosterHeading: document.getElementById("rosterHeading"),
    rosterRankHint: document.getElementById("rosterRankHint"),
    membersList: document.getElementById("membersList"),
    vaultAmountInput: document.getElementById("vaultAmountInput"),
    vaultDepBtn: document.getElementById("vaultDepBtn"),
    vaultWdBtn: document.getElementById("vaultWdBtn"),
    commandsHint: document.getElementById("facCommandsHint"),
  };

  let state = null;
  let dutyLogs = [];
  let familyState = null;
  let mdcWarrants = [];
  let mdcCharges = [];
  let mdcBulletins = [];
  let mdcBroadcasts = [];
  let mdcSubTab = "warrants";
  let dlogState = null;
  let blacklistItems = [];
  let loungeCatFilter = "all";
  let didApplyInitialTab = false;
  let lastPanelMode = "";
  let activeTab = "ops";
  let selectedReportCat = "";
  let selectedNearbyPid = -1;
  let paintColor1 = 1;
  let paintColor2 = 0;
  let liveDutySec = 0;
  let feedbackTimer = null;

  function showFeedback(ok, text) {
    const msg = String(text || "").trim();
    if (feedbackTimer) {
      clearTimeout(feedbackTimer);
      feedbackTimer = null;
    }
    els.feedback.textContent = msg;
    els.feedback.classList.remove("is-ok", "is-err");
    if (!msg) {
      els.feedback.classList.add("hidden");
      return;
    }
    els.feedback.classList.add(ok ? "is-ok" : "is-err");
    els.feedback.classList.remove("hidden");
    feedbackTimer = setTimeout(() => els.feedback.classList.add("hidden"), 4800);
  }

  const terminal = document.getElementById("mdt");
  const openMdt = document.getElementById("openMdt");
  const searchForm = document.getElementById("mdtSearch");
  const query = searchForm.querySelector("input");
  const results = document.getElementById("mdtRows");
  const summary = document.getElementById("mdtSummary");
  const recordName = document.getElementById("mdtName");
  const recordDetail = document.getElementById("mdtDetail");
  let section = 0;
  let request = 0;
  let deadline;
  let pendingSearch;
  let lastSearch = -Infinity;
  function clearRecords() {
    clearTimeout(pendingSearch);
    clearTimeout(deadline);
    request++;
    results.replaceChildren();
    recordName.textContent = "";
    recordDetail.textContent = "";
  }
  function allowedSections() {
    if (!state?.duty || state.panelMode !== "faction") return [];
    return state.factionId === 1 ? [0,1,2] : state.factionId === 2 ? [0,3] : [];
  }
  function searchMdt() {
    if (!terminal.open || !allowedSections().includes(section)) return;
    clearRecords();
    summary.textContent = "Mencari…";
    const send = () => {
      if (!terminal.open || !allowedSections().includes(section)) return;
      lastSearch = performance.now();
      deadline = setTimeout(() => {
        summary.textContent = "Permintaan belum dijawab. Coba lagi.";
      }, 5000);
      emitAction("mdt_search", section, request, query.value.trim());
    };
    const delay = 700 - (performance.now() - lastSearch);
    if (delay > 0) pendingSearch = setTimeout(send, delay);
    else send();
  }
  function selectSection(next) {
    if (!allowedSections().includes(next)) return;
    section = next;
    for (const button of terminal.querySelectorAll("[data-section]")) {
      const key = Number(button.dataset.section);
      button.hidden = !allowedSections().includes(key);
      button.setAttribute("aria-pressed", String(key === section));
    }
    query.placeholder = section === 1 ? "Nama pemilik atau pelat" : "Cari nama warga";
    searchMdt();
  }
  terminal.querySelectorAll("[data-section]").forEach(button => {
    button.onclick = () => selectSection(Number(button.dataset.section));
  });
  openMdt.onclick = () => {
    if (!allowedSections().length) return;
    document.getElementById("mdtTitle").textContent =
      state.factionId === 1 ? "POLICE MOBILE DATA TERMINAL" : "EMS MOBILE DATA TERMINAL";
    terminal.showModal();
    query.value = "";
    selectSection(0);
    query.focus();
  };
  searchForm.onsubmit = event => { event.preventDefault(); searchMdt(); };
  document.getElementById("mdtExit").onclick = () => terminal.close();
  terminal.onclose = clearRecords;
  function acceptResult(id, key) {
    return terminal.open && id === request && key === section && allowedSections().includes(key);
  }
  onCef("mdt:row", (id, key, title, detail) => {
    if (!acceptResult(id, key)) return;
    const row = document.createElement("button");
    row.textContent = title || "—";
    row.onclick = () => {
      results.querySelector("[aria-pressed=true]")?.removeAttribute("aria-pressed");
      row.setAttribute("aria-pressed", "true");
      recordName.textContent = row.textContent;
      recordDetail.textContent = detail || "—";
    };
    results.appendChild(row);
    if (results.children.length === 1) row.click();
  });
  onCef("mdt:done", (id, key, count) => {
    if (!acceptResult(id, key)) return;
    clearTimeout(deadline);
    summary.textContent = count ? String(count) + " hasil · Maksimal 15" : "Data tidak ditemukan";
  });

  function requestClose() {
    if (terminal.open) {
      terminal.close();
      return;
    }
    emitCef("faction:close");
  }

  function emitAction(action, targetParam = 0, numParam = 0, textParam = "") {
    emitCef("faction:action", String(action), Number(targetParam) || 0, Number(numParam) || 0, String(textParam || ""));
  }

  function switchTab(nextTab) {
    const allowed = state ? getAllowedTabsForState(state) : ["ops", "family"];
    const safeTab = allowed.includes(nextTab) ? nextTab : allowed[0];
    activeTab = safeTab;
    const tabs = [
      [els.tabBtnOps, els.viewOps, "ops"],
      [els.tabBtnMdc, els.viewMdc, "mdc"],
      [els.tabBtnDlog, els.viewDlog, "dlog"],
      [els.tabBtnDuty, els.viewDuty, "duty"],
      [els.tabBtnRoster, els.viewRoster, "roster"],
      [els.tabBtnBlacklist, els.viewBlacklist, "blacklist"],
      [els.tabBtnFamily, els.viewFamily, "family"],
    ];
    for (const [btn, view, key] of tabs) {
      if (!btn || !view) continue;
      const isAct = key === activeTab;
      btn.classList.toggle("is-active", isAct);
      btn.setAttribute("aria-selected", isAct ? "true" : "false");
      view.classList.toggle("is-active", isAct);
    }
    if (safeTab === "duty") emitCef("faction:req_logs");
    if (safeTab === "mdc") emitAction("mdc_refresh");
    if (safeTab === "blacklist") emitAction("bl_refresh");
    if (safeTab === "family") emitAction("fam_refresh");
  }

  function buildCard(kicker, descText) {
    const card = document.createElement("div");
    card.className = "ki-well side-card";
    const k = document.createElement("div");
    k.className = "side-kicker";
    k.textContent = kicker;
    card.appendChild(k);
    if (descText) {
      const p = document.createElement("p");
      p.className = "side-desc";
      p.textContent = descText;
      card.appendChild(p);
    }
    return card;
  }

  function buildGpsCard(profile) {
    const card = buildCard("NAVIGASI GPS MARKAS & LOKASI KERJA", "Klik tombol di bawah untuk mengarahkan penanda radar.");
    const grid = document.createElement("div");
    grid.className = "btn-grid-2";
    for (const g of profile.gpsButtons) {
      const b = document.createElement("button");
      b.type = "button";
      b.className = "ki-btn ki-btn--ghost ki-btn--sm";
      b.textContent = g.label;
      b.addEventListener("click", () => emitCef("faction:gps", g.code));
      grid.appendChild(b);
    }
    card.appendChild(grid);
    return card;
  }

  function getSelectedNearby() {
    if (!state || !state.nearby.length) return null;
    const found = state.nearby.find((n) => n.pid === selectedNearbyPid);
    if (found) return found;
    selectedNearbyPid = state.nearby[0].pid;
    return state.nearby[0];
  }

  function buildNearbyPicker(labelBuilder) {
    const wrap = document.createElement("div");
    wrap.className = "pill-group";
    if (!state.nearby.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Tidak ada warga lain dalam radius 8 meter. Dekati warga lalu klik Muat Ulang.";
      wrap.appendChild(emp);
      return wrap;
    }
    const sel = getSelectedNearby();
    for (const n of state.nearby) {
      const chip = document.createElement("button");
      chip.type = "button";
      chip.className = sel && sel.pid === n.pid ? "fac-chip is-active" : "fac-chip";
      chip.textContent = labelBuilder ? labelBuilder(n) : `[#${n.pid}] ${n.name} (${n.dist}m)`;
      chip.addEventListener("click", () => {
        selectedNearbyPid = n.pid;
        renderWorkspace();
      });
      wrap.appendChild(chip);
    }
    return wrap;
  }

  function buildServiceBillCard({ title, hint, presets, defaultDesc, btnLabel }) {
    const card = buildCard(
      title,
      "Masukkan ID Pelanggan (bisa jarak jauh), metode pembayaran, dan batas waktu sebelum saldo otomatis terpotong."
    );

    const targetIdInput = document.createElement("input");
    targetIdInput.type = "number";
    targetIdInput.className = "ki-input";
    targetIdInput.min = "0";
    targetIdInput.max = "999";
    targetIdInput.placeholder = "ID Pelanggan (cth: 1)";

    if (state.nearby.length) {
      const quickWrap = document.createElement("div");
      quickWrap.className = "pill-group";
      for (const n of state.nearby) {
        const chip = document.createElement("button");
        chip.type = "button";
        chip.className = "fac-chip";
        chip.textContent = `[#${n.pid}] ${n.name} (${n.dist}m)`;
        chip.addEventListener("click", () => {
          targetIdInput.value = String(n.pid);
        });
        quickWrap.appendChild(chip);
      }
      card.appendChild(quickWrap);
    }

    let selectedMethod = "Bank";
    const methodRow = document.createElement("div");
    methodRow.className = "bill-method-row";
    const methodLabel = document.createElement("span");
    methodLabel.className = "bill-field-label";
    methodLabel.textContent = "Metode:";
    methodRow.appendChild(methodLabel);

    const methodBtns = [];
    for (const m of [
      { key: "Bank", label: "Bank" },
      { key: "Cash", label: "Tunai" },
      { key: "Auto", label: "Otomatis" },
    ]) {
      const b = document.createElement("button");
      b.type = "button";
      b.className = `fac-chip${m.key === selectedMethod ? " is-selected" : ""}`;
      b.textContent = m.label;
      b.addEventListener("click", () => {
        selectedMethod = m.key;
        for (const item of methodBtns) {
          item.el.classList.toggle("is-selected", item.key === selectedMethod);
        }
      });
      methodBtns.push({ key: m.key, el: b });
      methodRow.appendChild(b);
    }

    const dueGrid = document.createElement("div");
    dueGrid.className = "bill-due-grid";
    const makeDueField = (lbl, defVal, maxVal) => {
      const wrap = document.createElement("div");
      wrap.className = "bill-due-item";
      const sp = document.createElement("span");
      sp.className = "bill-field-label";
      sp.textContent = lbl;
      const inp = document.createElement("input");
      inp.type = "number";
      inp.className = "ki-input";
      inp.min = "0";
      inp.max = String(maxVal);
      inp.value = String(defVal);
      wrap.append(sp, inp);
      return { wrap, inp };
    };
    const fDays = makeDueField("Hari", 0, 30);
    const fHours = makeDueField("Jam", 0, 23);
    const fMins = makeDueField("Menit", 30, 59);
    dueGrid.append(fDays.wrap, fHours.wrap, fMins.wrap);

    const amountInput = document.createElement("input");
    amountInput.type = "number";
    amountInput.className = "ki-input input-sm";
    amountInput.min = "25";
    amountInput.max = "500000";
    amountInput.value = String(presets[0] || 150);

    const descInput = document.createElement("input");
    descInput.type = "text";
    descInput.className = "ki-input";
    descInput.maxLength = 64;
    descInput.placeholder = `Keterangan (${defaultDesc})...`;

    const presetRow = document.createElement("div");
    presetRow.className = "pill-group";
    for (const val of presets) {
      const p = document.createElement("button");
      p.type = "button";
      p.className = "fac-chip";
      p.textContent = formatUsd(val);
      p.addEventListener("click", () => {
        amountInput.value = String(val);
      });
      presetRow.appendChild(p);
    }

    const idAmtRow = document.createElement("div");
    idAmtRow.className = "inline-row";
    idAmtRow.append(targetIdInput, amountInput);

    const billBtn = document.createElement("button");
    billBtn.type = "button";
    billBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
    billBtn.textContent = btnLabel || "Kirim Tagihan Billing";
    billBtn.disabled = !state.duty;
    billBtn.addEventListener("click", () => {
      const pid = Number.parseInt(targetIdInput.value, 10);
      if (!Number.isInteger(pid) || pid < 0 || pid > 999) {
        return showFeedback(false, "Masukkan ID Pelanggan yang valid (0-999).");
      }
      const amt = Number.parseInt(amountInput.value, 10);
      if (!Number.isInteger(amt) || amt < 25 || amt > 500000) {
        return showFeedback(false, "Nominal tagihan harus antara $25 hingga $500.000.");
      }
      const d = Math.max(0, Math.min(30, Number.parseInt(fDays.inp.value, 10) || 0));
      const h = Math.max(0, Math.min(23, Number.parseInt(fHours.inp.value, 10) || 0));
      const m = Math.max(0, Math.min(59, Number.parseInt(fMins.inp.value, 10) || 0));
      const cleanDesc = (descInput.value.trim() || defaultDesc).replace(/\|/g, "-");
      const payload = `${selectedMethod}|${d}|${h}|${m}|${cleanDesc}`;
      emitAction("service_bill", pid, amt, payload);
    });

    card.append(idAmtRow, presetRow, methodRow, dueGrid, descInput, billBtn);
    return card;
  }

  // =========================================================================
  // 8 RUANG MEKANIK BERBEDA UNTUK TIAP FAKSI (1..8)
  // =========================================================================
  function renderWorkspace() {
    if (!state) return;
    const profile = getFactionPanelProfile(state.factionId);
    els.workspace.replaceChildren();

    const leftCol = document.createElement("div");
    leftCol.className = "fac-col";
    const rightCol = document.createElement("div");
    rightCol.className = "fac-side";

    // ----- 1. SAPD: TERMINAL MDC & PANGGILAN 911 -----
    if (state.factionId === 1) {
      const callCard = buildCard("PAPAN PANGGILAN DARURAT 911 AKTIF", "Panggilan /911 warga tampil otomatis di sini. Klik GPS TKP untuk menuju lokasi.");
      const calls = Array.isArray(state.extra.calls) ? state.extra.calls : [];
      if (!calls.length) {
        const emp = document.createElement("div");
        emp.className = "empty-state";
        emp.textContent = "Situasi kota kondusif — belum ada panggilan 911 aktif.";
        callCard.appendChild(emp);
      } else {
        for (const c of calls) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `911 #${c.id} · ${c.caller} (${c.dist}m)${c.claimed ? " · DITANGANI" : ""}`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = c.msg;
          main.append(t, s);
          const acts = document.createElement("div");
          acts.className = "item-card-actions";
          const gBtn = document.createElement("button");
          gBtn.type = "button";
          gBtn.className = "mini-btn is-primary";
          gBtn.textContent = "GPS TKP";
          gBtn.disabled = !state.duty;
          gBtn.addEventListener("click", () => emitAction("dispatch_gps", c.id));
          const cBtn = document.createElement("button");
          cBtn.type = "button";
          cBtn.className = "mini-btn";
          cBtn.textContent = "Selesai";
          cBtn.disabled = !state.duty;
          cBtn.addEventListener("click", () => emitAction("dispatch_close", c.id));
          acts.append(gBtn, cBtn);
          item.append(main, acts);
          callCard.appendChild(item);
        }
      }
      leftCol.append(callCard, buildGpsCard(profile));

      const opsCard = buildCard("TERMINAL TINDAKAN LAPANGAN SAPD", "Pilih warga dalam radius 8m lalu jalankan tindakan kepolisian.");
      opsCard.appendChild(buildNearbyPicker((n) => `[#${n.pid}] ${n.name}${n.cuffed ? " · BORGOL" : ""} (${n.dist}m)`));
      const quickGrid = document.createElement("div");
      quickGrid.className = "btn-grid-2";
      const quickBtns = [
        ["Borgol / Lepas", "sapd_cuff"],
        ["Geledah Tas", "sapd_frisk"],
        ["Cek Rekam MDC", "sapd_mdc"],
        ["Terbitkan SIM", "sapd_sim"],
      ];
      for (const [label, act] of quickBtns) {
        const b = document.createElement("button");
        b.type = "button";
        b.className = "ki-btn ki-btn--secondary ki-btn--sm";
        b.textContent = label;
        b.disabled = !state.duty || !state.nearby.length;
        b.addEventListener("click", () => {
          const target = getSelectedNearby();
          if (target) emitAction(act, target.pid);
        });
        quickGrid.appendChild(b);
      }

      const fineNum = document.createElement("input");
      fineNum.type = "number";
      fineNum.className = "ki-input input-sm";
      fineNum.min = "50";
      fineNum.max = "25000";
      fineNum.value = "500";
      const fineReason = document.createElement("input");
      fineReason.type = "text";
      fineReason.className = "ki-input";
      fineReason.maxLength = 80;
      fineReason.placeholder = "Pasal / alasan tilang atau penahanan...";
      const fineRow = document.createElement("div");
      fineRow.className = "inline-row";
      fineRow.append(fineNum, fineReason);

      const jailMins = document.createElement("input");
      jailMins.type = "number";
      jailMins.className = "ki-input input-sm";
      jailMins.min = "1";
      jailMins.max = "60";
      jailMins.value = "10";
      const actRow = document.createElement("div");
      actRow.className = "inline-row";
      const fineBtn = document.createElement("button");
      fineBtn.type = "button";
      fineBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
      fineBtn.textContent = "Kirim Tilang ($)";
      fineBtn.disabled = !state.duty || !state.nearby.length;
      fineBtn.addEventListener("click", () => {
        const t = getSelectedNearby();
        if (t) emitAction("sapd_fine", t.pid, Number.parseInt(fineNum.value, 10) || 500, fineReason.value.trim() || "Pelanggaran Lalu Lintas");
      });
      const jailBtn = document.createElement("button");
      jailBtn.type = "button";
      jailBtn.className = "ki-btn ki-btn--danger ki-btn--sm";
      jailBtn.textContent = "Penjara (Mnt)";
      jailBtn.disabled = !state.duty || !state.nearby.length;
      jailBtn.addEventListener("click", () => {
        const t = getSelectedNearby();
        if (t) emitAction("sapd_jail", t.pid, Number.parseInt(jailMins.value, 10) || 10, fineReason.value.trim() || "Tindak Pidana Kota");
      });
      actRow.append(fineBtn, jailMins, jailBtn);

      opsCard.append(quickGrid, fineRow, actRow);
      rightCol.appendChild(opsCard);
    }

    // ----- 2. EMS: RADAR PASIEN PINGSAN & TINDAKAN IGD -----
    else if (state.factionId === 2) {
      const koCard = buildCard("RADAR PASIEN PINGSAN SELURUH KOTA (LIVE)", "Pasien pingsan (KO) tampil di sini beserta jarak untuk evakuasi ambulans.");
      const koList = Array.isArray(state.extra.koList) ? state.extra.koList : [];
      if (!koList.length) {
        const emp = document.createElement("div");
        emp.className = "empty-state";
        emp.textContent = "Tidak ada warga pingsan (KO) di seluruh kota saat ini.";
        koCard.appendChild(emp);
      } else {
        for (const p of koList) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `[ID ${p.pid}] ${p.name}`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = `Status: PINGSAN DARURAT · Jarak ${p.dist} meter`;
          main.append(t, s);
          const gBtn = document.createElement("button");
          gBtn.type = "button";
          gBtn.className = "mini-btn is-primary";
          gBtn.textContent = "GPS Jemput";
          gBtn.disabled = !state.duty;
          gBtn.addEventListener("click", () => emitAction("ems_gps_ko", p.pid));
          item.append(main, gBtn);
          koCard.appendChild(item);
        }
      }
      leftCol.append(koCard, buildGpsCard(profile));

      const medCard = buildCard("MEJA TINDAKAN MEDIS & IGD", "Pilih pasien dalam radius 8 meter untuk resusitasi, pengobatan, atau aktivasi BPJS.");
      medCard.appendChild(buildNearbyPicker((n) => `[#${n.pid}] ${n.name} (${n.ko ? "KO!" : `${n.hp}HP`}${n.bpjs ? " · BPJS" : ""})`));
      const medBtns = [
        ["Resusitasi / Tolong (+$250)", "ems_revive", "ki-btn ki-btn--primary ki-btn--sm"],
        ["Obati Penuh (100 HP)", "ems_heal", "ki-btn ki-btn--secondary ki-btn--sm"],
        ["Aktifkan Kartu BPJS Kesehatan", "ems_bpjs", "ki-btn ki-btn--ghost ki-btn--sm"],
      ];
      for (const [label, act, cls] of medBtns) {
        const b = document.createElement("button");
        b.type = "button";
        b.className = cls;
        b.textContent = label;
        b.disabled = !state.duty || !state.nearby.length;
        b.addEventListener("click", () => {
          const t = getSelectedNearby();
          if (t) emitAction(act, t.pid);
        });
        medCard.appendChild(b);
      }
      rightCol.appendChild(medCard);
    }

    // ----- 3. PEMERINTAH: LOKET DOKUMEN & SIARAN BALAI KOTA -----
    else if (state.factionId === 3) {
      const docCard = buildCard("LOKET ADMINISTRASI & PERIZINAN WARGA", "Terbitkan dokumen resmi kependudukan dan izin berburu kepada warga di depan loket.");
      docCard.appendChild(buildNearbyPicker((n) => `[#${n.pid}] ${n.name} (KTP:${n.ktp ? "Y" : "T"} · Buru:${n.hunt ? "Y" : "T"})`));
      const docGrid = document.createElement("div");
      docGrid.className = "btn-grid-2";
      const ktpBtn = document.createElement("button");
      ktpBtn.type = "button";
      ktpBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
      ktpBtn.textContent = "Terbitkan KTP Resmi";
      ktpBtn.disabled = !state.duty || !state.nearby.length;
      ktpBtn.addEventListener("click", () => {
        const t = getSelectedNearby();
        if (t) emitAction("gov_ktp", t.pid);
      });
      const huntBtn = document.createElement("button");
      huntBtn.type = "button";
      huntBtn.className = "ki-btn ki-btn--secondary ki-btn--sm";
      huntBtn.textContent = "Terbitkan Izin Berburu";
      huntBtn.disabled = !state.duty || !state.nearby.length;
      huntBtn.addEventListener("click", () => {
        const t = getSelectedNearby();
        if (t) emitAction("gov_hunt", t.pid);
      });
      docGrid.append(ktpBtn, huntBtn);
      docCard.appendChild(docGrid);
      leftCol.append(docCard, buildGpsCard(profile));

      const annCard = buildCard("SIARAN PENGUMUMAN RESMI BALAI KOTA (RANK 5+)", "Kirim pengumuman banner resmi Pemerintah ke seluruh warga online EVOSTATE.");
      const annInput = document.createElement("input");
      annInput.type = "text";
      annInput.className = "ki-input";
      annInput.maxLength = 120;
      annInput.placeholder = "Tulis pengumuman resmi Pemerintah Kota (min 6 kar)...";
      const annBtn = document.createElement("button");
      annBtn.type = "button";
      annBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
      annBtn.textContent = state.canManage ? "Siarkan Pengumuman Kota" : "Khusus Pimpinan Pemerintah (Rank 5+)";
      annBtn.disabled = !state.duty || !state.canManage;
      annBtn.addEventListener("click", () => {
        const txt = annInput.value.trim();
        if (txt.length < 6) return showFeedback(false, "Isi pengumuman resmi minimal 6 karakter.");
        emitAction("gov_announce", 0, 0, txt);
        annInput.value = "";
      });
      annCard.append(annInput, annBtn);
      rightCol.appendChild(annCard);
    }

    // ----- 4. BENGKEL: WORKSHOP, INSPEKTOR KENDARAAN, SWATCH CAT & KASIR -----
    else if (state.factionId === 4) {
      const veh = state.extra.nearVeh || null;
      const wsCard = buildCard(
        "INSPEKTOR & SERVIS KENDARAAN TERDEKAT",
        `Lokasi: ${state.inBay ? "DI DALAM BAY BENGKEL (Gratis komponen & Cat aktif)" : "SERVIS LAPANGAN (Butuh 1 Komponen)"} · Stok Komponen Anda: ${state.compCount} pcs`
      );
      if (!veh) {
        const emp = document.createElement("div");
        emp.className = "empty-state";
        emp.textContent = "Tidak ada kendaraan dalam jarak 6 meter. Dekati kendaraan lalu klik Muat Ulang.";
        wsCard.appendChild(emp);
      } else {
        const vRow = document.createElement("div");
        vRow.className = "item-card";
        const main = document.createElement("div");
        main.className = "item-card-main";
        const t = document.createElement("span");
        t.className = "item-card-title";
        t.textContent = `${veh.name} · Plat ${veh.plate} (Model ${veh.model})`;
        const pct = Math.max(0, Math.min(100, Math.round((veh.hp / 1000) * 100)));
        const s = document.createElement("span");
        s.className = "item-card-sub";
        s.textContent = `Kondisi Mesin: ${veh.hp} / 1000 HP (${pct}%) · Warna ${veh.c1}/${veh.c2}`;
        const bar = document.createElement("div");
        bar.className = "veh-hp-bar";
        const fill = document.createElement("div");
        fill.className = "veh-hp-fill";
        fill.style.width = `${pct}%`;
        bar.appendChild(fill);
        main.append(t, s, bar);
        vRow.appendChild(main);
        wsCard.appendChild(vRow);
      }
      const repairBtn = document.createElement("button");
      repairBtn.type = "button";
      repairBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
      repairBtn.textContent = "Perbaiki Mesin & Bodi 100%";
      repairBtn.disabled = !state.duty || !veh;
      repairBtn.addEventListener("click", () => emitAction("mech_repair"));
      wsCard.appendChild(repairBtn);

      const paintLbl = document.createElement("div");
      paintLbl.className = "side-kicker";
      paintLbl.textContent = `PILIH WARNA CAT (PRIMER #${paintColor1} · SEKUNDER #${paintColor2})`;
      const swatchGrid = document.createElement("div");
      swatchGrid.className = "swatch-grid";
      for (const sw of BENGKEL_PAINT_SWATCHES) {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = sw.id === paintColor1 ? "color-swatch is-active" : "color-swatch";
        const dot = document.createElement("span");
        dot.className = "swatch-dot";
        dot.style.background = sw.hex;
        const txt = document.createElement("span");
        txt.textContent = sw.label;
        btn.append(dot, txt);
        btn.addEventListener("click", () => {
          paintColor2 = paintColor1;
          paintColor1 = sw.id;
          renderWorkspace();
        });
        swatchGrid.appendChild(btn);
      }
      const repaintBtn = document.createElement("button");
      repaintBtn.type = "button";
      repaintBtn.className = "ki-btn ki-btn--secondary ki-btn--sm";
      repaintBtn.textContent = state.inBay ? `Terapkan Repaint (#${paintColor1} / #${paintColor2})` : "Repaint hanya di area Bay Bengkel";
      repaintBtn.disabled = !state.duty || !veh || !state.inBay;
      repaintBtn.addEventListener("click", () => emitAction("mech_repaint", paintColor1, paintColor2));
      wsCard.append(paintLbl, swatchGrid, repaintBtn);
      leftCol.appendChild(wsCard);

      rightCol.append(
        buildServiceBillCard({
          title: "KASIR TAGIHAN SERVIS PELANGGAN",
          hint: "Tagih biaya servis/modifikasi secara atomik ke pelanggan di dekat Anda.",
          presets: [150, 300, 500, 1000],
          defaultDesc: "Servis & Repaint Bengkel",
          btnLabel: "Tagih Biaya Servis",
        }),
        buildGpsCard(profile)
      );
    }

    // ----- 5. PEDAGANG: 18 RESEP DAPUR LOUNGE & KASIR RESTORAN -----
    else if (state.factionId === 5) {
      const kitchenCard = buildCard(
        "DAPUR LOUNGE PEDAGANG (18 RESEP RESMI)",
        "Bahan otomatis diambil dari Tas Pribadi atau Brankas Pedagang (#5). Pilih kategori lalu klik Racik."
      );
      const filterRow = document.createElement("div");
      filterRow.className = "pill-group";
      for (const [k, lbl] of [["all", "Semua (18)"], ["makanan", "Makanan (8)"], ["minuman", "Minuman (10)"]]) {
        const chip = document.createElement("button");
        chip.type = "button";
        chip.className = loungeCatFilter === k ? "fac-chip is-active" : "fac-chip";
        chip.textContent = lbl;
        chip.addEventListener("click", () => {
          loungeCatFilter = k;
          renderWorkspace();
        });
        filterRow.appendChild(chip);
      }
      kitchenCard.appendChild(filterRow);

      const menuGrid = document.createElement("div");
      menuGrid.className = "lounge-recipe-grid";
      const list = LOUNGE_18_RECIPES.filter((r) => loungeCatFilter === "all" || r.cat === loungeCatFilter);
      for (const m of list) {
        const mc = document.createElement("div");
        mc.className = "menu-card";
        const t = document.createElement("span");
        t.className = "item-card-title";
        t.textContent = `${m.name}`;
        const d = document.createElement("span");
        d.className = "item-card-sub";
        d.textContent = `Bahan: ${m.ing}`;
        const b = document.createElement("button");
        b.type = "button";
        b.className = "ki-btn ki-btn--primary ki-btn--sm";
        b.textContent = "Racik Lounge";
        b.disabled = !state.duty;
        b.addEventListener("click", () => emitAction("lounge_cook", 0, m.idx));
        mc.append(t, d, b);
        menuGrid.appendChild(mc);
      }
      kitchenCard.appendChild(menuGrid);
      leftCol.append(kitchenCard, buildGpsCard(profile));

      rightCol.appendChild(
        buildServiceBillCard({
          title: "KASIR TAGIHAN PELANGGAN RESTORAN",
          hint: "Proses pembayaran pesanan kuliner pelanggan sekitar secara atomik.",
          presets: [75, 150, 300, 500],
          defaultDesc: "Paket Makanan & Minuman Lounge",
          btnLabel: "Tagih Pesanan Restoran",
        })
      );
    }

    // ----- 6 & 7. GOJEK & TRANS: RADAR ORDER MASUK & KALKULATOR ARGO -----
    else if (state.factionId === 6 || state.factionId === 7) {
      const isTrans = state.factionId === 7;
      const ordCard = buildCard(
        isTrans ? "PAPAN DISPATCH ORDER /TAKSI MASUK" : "RADAR ORDER /GOJEK MASUK",
        isTrans ? "Order warga dari perintah /taksi muncul otomatis di sini." : "Order warga dari perintah /gojek muncul otomatis di sini."
      );
      const orders = Array.isArray(state.extra.orders) ? state.extra.orders : [];
      if (!orders.length) {
        const emp = document.createElement("div");
        emp.className = "empty-state";
        emp.textContent = isTrans ? "Belum ada pesanan /taksi aktif saat ini." : "Belum ada pesanan /gojek aktif saat ini.";
        ordCard.appendChild(emp);
      } else {
        for (const o of orders) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `Order #${o.id} · ${o.caller} (${o.dist}m)${o.claimed ? " · DIAMBIL" : ""}`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = o.msg;
          main.append(t, s);
          const acts = document.createElement("div");
          acts.className = "item-card-actions";
          const gBtn = document.createElement("button");
          gBtn.type = "button";
          gBtn.className = "mini-btn is-primary";
          gBtn.textContent = "Terima & GPS";
          gBtn.disabled = !state.duty;
          gBtn.addEventListener("click", () => emitAction("order_gps", o.id));
          const dBtn = document.createElement("button");
          dBtn.type = "button";
          dBtn.className = "mini-btn";
          dBtn.textContent = "Selesai";
          dBtn.disabled = !state.duty;
          dBtn.addEventListener("click", () => emitAction("order_complete", o.id));
          acts.append(gBtn, dBtn);
          item.append(main, acts);
          ordCard.appendChild(item);
        }
      }
      leftCol.append(ordCard, buildGpsCard(profile));

      rightCol.appendChild(
        buildServiceBillCard({
          title: isTrans ? "ARGO METER & TAGIH TARIF TAKSI" : "KALKULATOR ONGKOS & TAGIH PENUMPANG",
          hint: "Pilih penumpang di dekat Anda lalu kirim tagihan ongkos perjalanan.",
          presets: isTrans ? [150, 300, 600, 1000] : [100, 200, 350, 500],
          defaultDesc: isTrans ? "Tarif Perjalanan Taksi Trans" : "Ongkos Perjalanan Gojek",
          btnLabel: isTrans ? "Tagih Tarif Taksi" : "Tagih Ongkos Gojek",
        })
      );
    }

    // ----- 8. FAMILIES / SINDIKAT -----
    else {
      leftCol.appendChild(buildGpsCard(profile));
      const synCard = buildCard(
        "PANDUAN OPERASI SINDIKAT",
        "Gunakan GPS di samping untuk menuju titik pengolahan Kanabis, Mixer Uranium, dan Pengepul Pasar Gelap. Seluruh barang dan uang faksi dikelola lewat Brankas & Kas Sindikat."
      );
      const list = document.createElement("div");
      list.className = "item-card";
      const main = document.createElement("div");
      main.className = "item-card-main";
      const t = document.createElement("span");
      t.className = "item-card-title";
      t.textContent = "Aktivitas Lapangan Tersedia";
      const s = document.createElement("span");
      s.className = "item-card-sub";
      s.textContent = "11 Brankas Toko (/rampok) · 24 Ladang Kanabis (/panen) · 31 Titik Uranium (/ambiluranium) · 22 Hutan Berburu (/buru)";
      main.append(t, s);
      list.appendChild(main);
      synCard.appendChild(list);
      rightCol.appendChild(synCard);
    }

    els.workspace.append(leftCol, rightCol);
  }

  function renderReportCategories() {
    if (!state) return;
    const profile = getFactionPanelProfile(state.factionId);
    if (!selectedReportCat || !profile.reportCategories.includes(selectedReportCat)) {
      selectedReportCat = profile.reportCategories[0];
    }
    els.reportCategoryPills.replaceChildren();
    for (const cat of profile.reportCategories) {
      const chip = document.createElement("button");
      chip.type = "button";
      chip.className = cat === selectedReportCat ? "fac-chip is-active" : "fac-chip";
      chip.textContent = cat;
      chip.addEventListener("click", () => {
        selectedReportCat = cat;
        renderReportCategories();
      });
      els.reportCategoryPills.appendChild(chip);
    }
  }

  function renderDutyLogs() {
    els.dutyLogsList.replaceChildren();
    els.logsCountBadge.textContent = `${dutyLogs.length} catatan`;
    if (!dutyLogs.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Belum ada catatan duty atau laporan kegiatan untuk faksi ini.";
      els.dutyLogsList.appendChild(emp);
      return;
    }
    for (const row of dutyLogs) {
      els.dutyLogsList.appendChild(renderDutyLogRow(document, row));
    }
  }

  // =========================================================================
  // RENDERER TAB FASE 2C: MDC LANJUTAN, INSPEKSI LUKA, BLACKLIST & FAMILIES
  // =========================================================================
  function renderMdcView() {
    if (!els.mdcWorkspace) return;
    els.mdcWorkspace.replaceChildren();
    const left = document.createElement("div");
    left.className = "fac-col";
    const right = document.createElement("div");
    right.className = "fac-side";

    const navCard = buildCard("TERMINAL MDC LANJUTAN SAPD", "Kelola DPO / Warrant, Pasal / Dakwaan, Buletin BOLO, dan Crime Broadcast secara terpadu.");
    const subRow = document.createElement("div");
    subRow.className = "fac-subtabs";
    for (const [k, lbl] of [
      ["warrants", `Warrants (${mdcWarrants.length})`],
      ["charges", `Pasal (${mdcCharges.length})`],
      ["bulletins", `Buletin (${mdcBulletins.length})`],
      ["broadcasts", `Broadcast (${mdcBroadcasts.length})`],
    ]) {
      const b = document.createElement("button");
      b.type = "button";
      b.className = mdcSubTab === k ? "fac-chip is-active" : "fac-chip";
      b.textContent = lbl;
      b.addEventListener("click", () => {
        mdcSubTab = k;
        renderMdcView();
      });
      subRow.appendChild(b);
    }
    navCard.appendChild(subRow);

    const listBox = document.createElement("div");
    listBox.className = "scroll-list";
    if (mdcSubTab === "warrants") {
      if (!mdcWarrants.length) {
        const e = document.createElement("div");
        e.className = "empty-state";
        e.textContent = "Tidak ada DPO / Warrant aktif saat ini.";
        listBox.appendChild(e);
      } else {
        for (const w of mdcWarrants) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `DPO #${w.id} · ${w.target} (${w.ts})`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = `${w.reason} — Oleh ${w.issuer}`;
          main.append(t, s);
          const acts = document.createElement("div");
          acts.className = "item-card-actions";
          const bOk = document.createElement("button");
          bOk.type = "button";
          bOk.className = "mini-btn is-primary";
          bOk.textContent = "Tertangkap";
          bOk.addEventListener("click", () => emitAction("mdc_close_warrant", w.id, 1));
          const bCan = document.createElement("button");
          bCan.type = "button";
          bCan.className = "mini-btn is-danger";
          bCan.textContent = "Batal";
          bCan.addEventListener("click", () => emitAction("mdc_close_warrant", w.id, 2));
          acts.append(bOk, bCan);
          item.append(main, acts);
          listBox.appendChild(item);
        }
      }
    } else if (mdcSubTab === "charges") {
      if (!mdcCharges.length) {
        const e = document.createElement("div");
        e.className = "empty-state";
        e.textContent = "Belum ada catatan dakwaan/pasal di MDC.";
        listBox.appendChild(e);
      } else {
        for (const c of mdcCharges) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `${c.target} · Denda ${formatUsd(c.fine)} · ${c.jail}m (${c.ts})`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = `${c.desc} — Petugas: ${c.issuer}`;
          main.append(t, s);
          item.appendChild(main);
          listBox.appendChild(item);
        }
      }
    } else if (mdcSubTab === "bulletins") {
      if (!mdcBulletins.length) {
        const e = document.createElement("div");
        e.className = "empty-state";
        e.textContent = "Belum ada buletin BOLO aktif.";
        listBox.appendChild(e);
      } else {
        for (const bl of mdcBulletins) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `[BOLO #${bl.id}] ${bl.title} · Target: ${bl.suspect || "Umum"}`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = `${bl.body} (${bl.issuer} · ${bl.ts})`;
          main.append(t, s);
          const del = document.createElement("button");
          del.type = "button";
          del.className = "mini-btn is-danger";
          del.textContent = "Arsip";
          del.addEventListener("click", () => emitAction("mdc_del_bulletin", bl.id));
          item.append(main, del);
          listBox.appendChild(item);
        }
      }
    } else {
      if (!mdcBroadcasts.length) {
        const e = document.createElement("div");
        e.className = "empty-state";
        e.textContent = "Belum ada riwayat Crime Broadcast.";
        listBox.appendChild(e);
      } else {
        for (const bc of mdcBroadcasts) {
          const item = document.createElement("div");
          item.className = "item-card";
          const main = document.createElement("div");
          main.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `[${String(bc.severity || "HIGH").toUpperCase()}] ${bc.title} (${bc.ts})`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = bc.msg;
          main.append(t, s);
          item.appendChild(main);
          listBox.appendChild(item);
        }
      }
    }
    navCard.appendChild(listBox);
    left.appendChild(navCard);

    // Form Kanan Dinamis sesuai sub-tab MDC
    const isSapdDuty = Boolean(state && state.factionId === 1 && state.duty);
    if (mdcSubTab === "warrants") {
      const f = buildCard("TERBITKAN DPO / WARRANT BARU", "Masukkan ID pemain online dan alasan surat perintah penangkapan.");
      const pidIn = document.createElement("input");
      pidIn.type = "number"; pidIn.className = "ki-input"; pidIn.placeholder = "ID Tersangka (online)";
      const rsnIn = document.createElement("input");
      rsnIn.type = "text"; rsnIn.className = "ki-input"; rsnIn.maxLength = 140; rsnIn.placeholder = "Alasan DPO / Pasal...";
      const btn = document.createElement("button");
      btn.type = "button"; btn.className = "ki-btn ki-btn--primary ki-btn--sm"; btn.textContent = "Terbitkan Warrant";
      btn.disabled = !isSapdDuty;
      btn.addEventListener("click", () => {
        const pid = Number.parseInt(pidIn.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "ID Tersangka tidak valid.");
        emitAction("mdc_add_warrant", pid, 0, rsnIn.value.trim());
        rsnIn.value = "";
      });
      f.append(pidIn, rsnIn, btn);
      right.appendChild(f);
    } else if (mdcSubTab === "charges") {
      const f = buildCard("CATAT DAKWAAN / PASAL PIDANA", "Catat pasal, nominal denda, dan durasi penjara tersangka ke MDC.");
      const pidIn = document.createElement("input");
      pidIn.type = "number"; pidIn.className = "ki-input"; pidIn.placeholder = "ID Tersangka";
      const row = document.createElement("div"); row.className = "inline-row";
      const fineIn = document.createElement("input");
      fineIn.type = "number"; fineIn.className = "ki-input"; fineIn.value = "500"; fineIn.placeholder = "Denda ($)";
      const jailIn = document.createElement("input");
      jailIn.type = "number"; jailIn.className = "ki-input"; jailIn.value = "10"; jailIn.placeholder = "Penjara (mnt)";
      row.append(fineIn, jailIn);
      const descIn = document.createElement("input");
      descIn.type = "text"; descIn.className = "ki-input"; descIn.maxLength = 140; descIn.placeholder = "Uraian pasal pidana...";
      const btn = document.createElement("button");
      btn.type = "button"; btn.className = "ki-btn ki-btn--primary ki-btn--sm"; btn.textContent = "Simpan Dakwaan";
      btn.disabled = !isSapdDuty;
      btn.addEventListener("click", () => {
        const pid = Number.parseInt(pidIn.value, 10);
        const fine = Number.parseInt(fineIn.value, 10) || 0;
        const jail = Number.parseInt(jailIn.value, 10) || 0;
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "ID Tersangka tidak valid.");
        emitAction("mdc_add_charge", pid, fine, `${jail}|${descIn.value.trim().replace(/\|/g, "-")}`);
        descIn.value = "";
      });
      f.append(pidIn, row, descIn, btn);
      right.appendChild(f);
    } else if (mdcSubTab === "bulletins") {
      const f = buildCard("PUBLIKASIKAN BULETIN BOLO", "Bagikan informasi tersangka/kendaraan dicurigai ke seluruh petugas SAPD.");
      const suspIn = document.createElement("input");
      suspIn.type = "text"; suspIn.className = "ki-input"; suspIn.placeholder = "Nama Tersangka / Plat (opsional)";
      const titleIn = document.createElement("input");
      titleIn.type = "text"; titleIn.className = "ki-input"; titleIn.placeholder = "Judul Buletin BOLO...";
      const bodyIn = document.createElement("input");
      bodyIn.type = "text"; bodyIn.className = "ki-input"; bodyIn.maxLength = 150; bodyIn.placeholder = "Deskripsi ciri-ciri & lokasi...";
      const btn = document.createElement("button");
      btn.type = "button"; btn.className = "ki-btn ki-btn--primary ki-btn--sm"; btn.textContent = "Publikasikan Buletin";
      btn.disabled = !isSapdDuty;
      btn.addEventListener("click", () => {
        const payload = `${(suspIn.value.trim() || "Umum").replace(/\|/g, "-")}|${(titleIn.value.trim() || "BOLO").replace(/\|/g, "-")}|${bodyIn.value.trim().replace(/\|/g, "-")}`;
        emitAction("mdc_add_bulletin", 0, 0, payload);
        titleIn.value = ""; bodyIn.value = "";
      });
      f.append(suspIn, titleIn, bodyIn, btn);
      right.appendChild(f);
    } else {
      const f = buildCard("KIRIM CRIME BROADCAST UNIT SAPD", "Siarkan peringatan darurat kriminal ke seluruh unit SAPD ON DUTY.");
      const titleIn = document.createElement("input");
      titleIn.type = "text"; titleIn.className = "ki-input"; titleIn.placeholder = "Judul Peringatan (cth: Pengejaran Sultan Hitam)";
      const msgIn = document.createElement("input");
      msgIn.type = "text"; msgIn.className = "ki-input"; msgIn.maxLength = 140; msgIn.placeholder = "Detail lokasi & instruksi unit...";
      const btn = document.createElement("button");
      btn.type = "button"; btn.className = "ki-btn ki-btn--danger ki-btn--sm"; btn.textContent = "Siarkan Crime Broadcast";
      btn.disabled = !isSapdDuty;
      btn.addEventListener("click", () => {
        const payload = `high|${(titleIn.value.trim() || "Siaga SAPD").replace(/\|/g, "-")}|${msgIn.value.trim().replace(/\|/g, "-")}`;
        emitAction("mdc_broadcast", 0, 0, payload);
        titleIn.value = ""; msgIn.value = "";
      });
      f.append(titleIn, msgIn, btn);
      right.appendChild(f);
    }

    els.mdcWorkspace.append(left, right);
  }

  function renderDlogView() {
    if (!els.dlogWorkspace) return;
    els.dlogWorkspace.replaceChildren();
    const left = document.createElement("div");
    left.className = "fac-col";
    const right = document.createElement("div");
    right.className = "fac-side";

    const listCard = buildCard("REKAM MEDIS & INSPEKSI LUKA (DAMAGE LOGS)", "Menampilkan 12 cedera terakhir per bagian tubuh dan senjata penyebab.");
    if (!dlogState) {
      const e = document.createElement("div");
      e.className = "empty-state";
      e.textContent = "Masukkan ID pasien di sebelah kanan atau gunakan Otot Mata -> Periksa Luka Medis.";
      listCard.appendChild(e);
    } else {
      const head = document.createElement("div");
      head.className = "item-card";
      const hm = document.createElement("div");
      hm.className = "item-card-main";
      const ht = document.createElement("span");
      ht.className = "item-card-title";
      ht.textContent = `Pasien: ${dlogState.targetName} [ID ${dlogState.targetPid}]`;
      const hs = document.createElement("span");
      hs.className = "item-card-sub";
      hs.textContent = `HP: ${dlogState.hp} · Armor: ${dlogState.ap} · Status: ${dlogState.ko ? "PINGSAN (KO)" : "Sadar"}`;
      hm.append(ht, hs);
      head.appendChild(hm);
      listCard.appendChild(head);

      const list = document.createElement("div");
      list.className = "scroll-list";
      if (!dlogState.logs.length) {
        const e = document.createElement("div");
        e.className = "empty-state";
        e.textContent = "Tidak ada riwayat luka/damage tercatat pada warga ini.";
        list.appendChild(e);
      } else {
        for (const l of dlogState.logs) {
          const item = document.createElement("div");
          item.className = "item-card";
          const m = document.createElement("div");
          m.className = "item-card-main";
          const t = document.createElement("span");
          t.className = "item-card-title";
          t.textContent = `${l.part} · -${l.dmg} HP (${l.weapon})`;
          const s = document.createElement("span");
          s.className = "item-card-sub";
          s.textContent = `Sumber: ${l.issuer} · Waktu: ${l.ts}`;
          m.append(t, s);
          item.appendChild(m);
          list.appendChild(item);
        }
      }
      listCard.appendChild(list);
    }
    left.appendChild(listCard);

    const reqCard = buildCard("PILIH TARGET INSPEKSI LUKA", "Periksa riwayat luka warga berdasarkan ID online (/dlog atau /adlog).");
    const pidIn = document.createElement("input");
    pidIn.type = "number"; pidIn.className = "ki-input"; pidIn.placeholder = "ID Pasien / Warga";
    if (dlogState && dlogState.targetPid >= 0) pidIn.value = String(dlogState.targetPid);
    const reqBtn = document.createElement("button");
    reqBtn.type = "button"; reqBtn.className = "ki-btn ki-btn--primary ki-btn--sm"; reqBtn.textContent = "Periksa Riwayat Luka";
    reqBtn.addEventListener("click", () => {
      const pid = Number.parseInt(pidIn.value, 10);
      if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID pemain yang valid.");
      emitAction("dlog_req", pid);
    });
    reqCard.append(pidIn, reqBtn);
    right.appendChild(reqCard);
    els.dlogWorkspace.append(left, right);
  }

  function renderBlacklistView() {
    if (!els.blacklistWorkspace) return;
    els.blacklistWorkspace.replaceChildren();
    const left = document.createElement("div");
    left.className = "fac-col";
    const right = document.createElement("div");
    right.className = "fac-side";

    const listCard = buildCard("DAFTAR BLACKLIST FAKSI AKTIF", "Warga pada daftar ini otomatis diblokir saat hendak di-/invite kembali.");
    const list = document.createElement("div");
    list.className = "scroll-list";
    if (!blacklistItems.length) {
      const e = document.createElement("div");
      e.className = "empty-state";
      e.textContent = "Tidak ada warga yang sedang ter-blacklist di faksi ini.";
      list.appendChild(e);
    } else {
      for (const b of blacklistItems) {
        const item = document.createElement("div");
        item.className = "item-card";
        const m = document.createElement("div");
        m.className = "item-card-main";
        const t = document.createElement("span");
        t.className = "item-card-title";
        t.textContent = `#${b.id} · ${b.target} (Berakhir: ${b.expires})`;
        const s = document.createElement("span");
        s.className = "item-card-sub";
        s.textContent = `Alasan: ${b.reason} — Oleh ${b.issuer}`;
        m.append(t, s);
        item.appendChild(m);
        if (state && state.canManage) {
          const rev = document.createElement("button");
          rev.type = "button";
          rev.className = "mini-btn is-danger";
          rev.textContent = "Cabut";
          rev.addEventListener("click", () => emitAction("bl_revoke", b.id));
          item.appendChild(rev);
        }
        list.appendChild(item);
      }
    }
    listCard.appendChild(list);
    left.appendChild(listCard);

    const formCard = buildCard("TAMBAH BLACKLIST WARGA (RANK 5+)", "Masukkan ID warga online, durasi hari (0 = Permanen), dan alasan.");
    const pidIn = document.createElement("input");
    pidIn.type = "number"; pidIn.className = "ki-input"; pidIn.placeholder = "ID Warga (online)";
    const daysIn = document.createElement("input");
    daysIn.type = "number"; daysIn.className = "ki-input"; daysIn.value = "7"; daysIn.placeholder = "Hari (0 = Permanen)";
    const rsnIn = document.createElement("input");
    rsnIn.type = "text"; rsnIn.className = "ki-input"; rsnIn.maxLength = 140; rsnIn.placeholder = "Alasan blacklist (min 4 kar)...";
    const addBtn = document.createElement("button");
    addBtn.type = "button"; addBtn.className = "ki-btn ki-btn--danger ki-btn--sm"; addBtn.textContent = "Masukkan ke Blacklist";
    addBtn.disabled = !(state && state.canManage);
    addBtn.addEventListener("click", () => {
      const pid = Number.parseInt(pidIn.value, 10);
      const days = Math.max(0, Number.parseInt(daysIn.value, 10) || 0);
      if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "ID Warga tidak valid.");
      emitAction("bl_add", pid, days, rsnIn.value.trim());
      rsnIn.value = "";
    });
    formCard.append(pidIn, daysIn, rsnIn, addBtn);
    right.appendChild(formCard);

    // Panel Surat Resmi Ketat Sesuai Faksi (SAPD: SKCK & GunLic | EMS: SKS | Pemda: KTA & Ubah Nama KTP)
    if (state && state.factionId === 1) {
      const docCard = buildCard("SURAT RESMI SAPD (SKCK & LISENSI SENJATA)", "Terbitkan atau cabut SKCK ($300) & Lisensi Senjata ($2.500, Rank 3+) bagi warga <= 6m.");
      const dPid = document.createElement("input");
      dPid.type = "number"; dPid.className = "ki-input"; dPid.placeholder = "ID Warga (online)";
      const r1 = document.createElement("div"); r1.className = "btn-grid-2";
      const bSkck = document.createElement("button"); bSkck.type = "button"; bSkck.className = "ki-btn ki-btn--primary ki-btn--sm"; bSkck.textContent = "Terbitkan SKCK";
      bSkck.disabled = !state.duty;
      bSkck.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_skck_issue", pid);
      });
      const bSkckRev = document.createElement("button"); bSkckRev.type = "button"; bSkckRev.className = "ki-btn ki-btn--ghost ki-btn--sm"; bSkckRev.textContent = "Cabut SKCK";
      bSkckRev.disabled = !state.duty;
      bSkckRev.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_skck_revoke", pid);
      });
      r1.append(bSkck, bSkckRev);
      const r2 = document.createElement("div"); r2.className = "btn-grid-2";
      const bGun = document.createElement("button"); bGun.type = "button"; bGun.className = "ki-btn ki-btn--secondary ki-btn--sm"; bGun.textContent = "Lisensi Senjata";
      bGun.disabled = !state.duty || state.rank < 3;
      bGun.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_gunlic_issue", pid);
      });
      const bGunRev = document.createElement("button"); bGunRev.type = "button"; bGunRev.className = "ki-btn ki-btn--danger ki-btn--sm"; bGunRev.textContent = "Cabut Senjata";
      bGunRev.disabled = !state.duty || state.rank < 3;
      bGunRev.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_gunlic_revoke", pid);
      });
      r2.append(bGun, bGunRev);
      docCard.append(dPid, r1, r2);
      right.appendChild(docCard);
    } else if (state && state.factionId === 2) {
      const docCard = buildCard("SURAT KETERANGAN SEHAT (SKS MEDIS)", "Terbitkan SKS resmi berlaku 14 hari ($200) bagi warga <= 6m.");
      const dPid = document.createElement("input");
      dPid.type = "number"; dPid.className = "ki-input"; dPid.placeholder = "ID Pasien (online)";
      const bSks = document.createElement("button"); bSks.type = "button"; bSks.className = "ki-btn ki-btn--primary ki-btn--sm"; bSks.textContent = "Terbitkan SKS Medis";
      bSks.disabled = !state.duty;
      bSks.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Pasien valid.");
        emitAction("doc_sks_issue", pid);
      });
      docCard.append(dPid, bSks);
      right.appendChild(docCard);
    } else if (state && state.factionId === 3) {
      const docCard = buildCard("ADMINISTRASI KTA & UBAH NAMA KTP", "Terbitkan KTA ($250), Ubah Nama KTP ($1.500, Rank 3+), atau Cabut KTP (Rank 4+).");
      const dPid = document.createElement("input");
      dPid.type = "number"; dPid.className = "ki-input"; dPid.placeholder = "ID Warga (online)";
      const dName = document.createElement("input");
      dName.type = "text"; dName.className = "ki-input"; dName.maxLength = 24; dName.placeholder = "Nama_Baru (Format RP untuk Ubah KTP)";
      const r1 = document.createElement("div"); r1.className = "btn-grid-2";
      const bKta = document.createElement("button"); bKta.type = "button"; bKta.className = "ki-btn ki-btn--primary ki-btn--sm"; bKta.textContent = "Terbitkan KTA";
      bKta.disabled = !state.duty;
      bKta.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_kta_issue", pid);
      });
      const bRen = document.createElement("button"); bRen.type = "button"; bRen.className = "ki-btn ki-btn--secondary ki-btn--sm"; bRen.textContent = "Ubah Nama KTP";
      bRen.disabled = !state.duty || state.rank < 3;
      bRen.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_ktp_rename", pid, 0, dName.value.trim());
      });
      r1.append(bKta, bRen);
      const bRevKtp = document.createElement("button"); bRevKtp.type = "button"; bRevKtp.className = "ki-btn ki-btn--danger ki-btn--sm"; bRevKtp.textContent = "Cabut KTP Warga (Rank 4+)";
      bRevKtp.disabled = !state.duty || state.rank < 4;
      bRevKtp.addEventListener("click", () => {
        const pid = Number.parseInt(dPid.value, 10);
        if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "Masukkan ID Warga valid.");
        emitAction("doc_ktp_revoke", pid);
      });
      docCard.append(dPid, dName, r1, bRevKtp);
      right.appendChild(docCard);
    }

    els.blacklistWorkspace.append(left, right);
  }

  function renderFamilyView() {
    if (!els.familyWorkspace) return;
    els.familyWorkspace.replaceChildren();
    const left = document.createElement("div");
    left.className = "fac-col";
    const right = document.createElement("div");
    right.className = "fac-side";

    const fs = familyState || { inFamily: false, myRedMoney: 0, myCash: 0, myFamily: null, members: [], directory: [] };

    // Sinkronkan Header Panel Khusus Mode Gang / Families (tanpa identitas faksi legal)
    if (state && state.panelMode === "family") {
      if (fs.inFamily && fs.myFamily) {
        els.emblemBadge.textContent = `GANG · ${fs.myFamily.tag}`;
        els.title.textContent = fs.myFamily.name.toUpperCase();
        els.subtitle.textContent = `Pangkat: Rank ${fs.myFamily.rank} (${fs.myFamily.rankName}) · Uang Kotor di Tas (/tas): ${formatUsd(fs.myRedMoney)}`;
        els.vaultVal.textContent = formatUsd(fs.myFamily.vaultMoney);
      } else {
        els.emblemBadge.textContent = "GANG / FAMILIES";
        els.title.textContent = "PORTAL GANG & ORGANISASI KOTA";
        els.subtitle.textContent = `Uang Kotor di Tas (/tas): ${formatUsd(fs.myRedMoney)} · Gunakan /cuciuang di lokasi rahasia`;
        els.vaultVal.textContent = formatUsd(0);
      }
    }

    if (fs.inFamily && fs.myFamily) {
      const fam = fs.myFamily;
      const headCard = buildCard(
        `GANG SAYA · [${fam.tag}] ${fam.name}`,
        `Tipe: ${fam.type} · Pangkat: Rank ${fam.rank} (${fam.rankName}) · VW Markas: ${fam.vw} · Garasi: ${fam.garages}`
      );
      const statRow = document.createElement("div");
      statRow.className = "vault-meta";
      const s1 = document.createElement("span");
      s1.textContent = `Kas Bersih Gang: ${formatUsd(fam.vaultMoney)}`;
      const s2 = document.createElement("span");
      s2.className = "val-red";
      s2.textContent = `Uang Kotor di Tas (/tas): ${formatUsd(fs.myRedMoney)}`;
      statRow.append(s1, s2);
      const btnRow = document.createElement("div");
      btnRow.className = "btn-grid-3";
      const bGps = document.createElement("button");
      bGps.type = "button"; bGps.className = "ki-btn ki-btn--ghost ki-btn--sm"; bGps.textContent = "GPS Markas";
      bGps.addEventListener("click", () => emitAction("fam_gps_hq"));
      const bVlt = document.createElement("button");
      bVlt.type = "button"; bVlt.className = "ki-btn ki-btn--secondary ki-btn--sm"; bVlt.textContent = "Brankas Item Gang";
      bVlt.addEventListener("click", () => emitAction("fam_open_brankas"));
      const bLv = document.createElement("button");
      bLv.type = "button"; bLv.className = "ki-btn ki-btn--danger ki-btn--sm"; bLv.textContent = "Keluar Gang";
      bLv.addEventListener("click", () => emitAction("fam_leave"));
      btnRow.append(bGps, bVlt, bLv);
      headCard.append(statRow, btnRow);

      const mCard = buildCard(`ROSTER ANGGOTA (${fs.members.length})`, "Officer Rank 4+ dapat mengundang, menaikkan, menurunkan, atau mengeluarkan anggota.");
      const mList = document.createElement("div");
      mList.className = "scroll-list";
      for (const m of fs.members) {
        const row = document.createElement("div");
        row.className = "member-row";
        const info = document.createElement("div");
        info.className = "member-info";
        const nm = document.createElement("span");
        nm.className = "member-name";
        nm.textContent = `${m.name} ${m.online ? `[ID ${m.pid}]` : "(Offline)"}`;
        const mt = document.createElement("span");
        mt.className = "member-meta";
        mt.textContent = `Rank ${m.rank} · ${m.rankName}`;
        info.append(nm, mt);
        const acts = document.createElement("div");
        acts.className = "member-actions";
        if (fam.isOfficer && m.rank < fam.rank) {
          const bUp = document.createElement("button");
          bUp.type = "button"; bUp.className = "mini-btn"; bUp.textContent = "Naik";
          bUp.addEventListener("click", () => emitAction("fam_promote", m.cid));
          const bDn = document.createElement("button");
          bDn.type = "button"; bDn.className = "mini-btn"; bDn.textContent = "Turun";
          bDn.addEventListener("click", () => emitAction("fam_demote", m.cid));
          const bKk = document.createElement("button");
          bKk.type = "button"; bKk.className = "mini-btn is-danger"; bKk.textContent = "Kick";
          bKk.addEventListener("click", () => emitAction("fam_kick", m.cid));
          acts.append(bUp, bDn, bKk);
        }
        row.append(info, acts);
        mList.appendChild(row);
      }
      mCard.appendChild(mList);
      left.append(headCard, mCard);

      // Kanan: Kas Bersih Gang & Penyimpanan Fisik RedMoney di Brankas Item Gang
      const cashCard = buildCard("KAS BERSIH GANG & BRANKAS REDMONEY", `Tunai Anda: ${formatUsd(fs.myCash)} · Uang Kotor (/tas): ${formatUsd(fs.myRedMoney)}`);
      const amtIn = document.createElement("input");
      amtIn.type = "number"; amtIn.className = "ki-input"; amtIn.min = "100"; amtIn.placeholder = "Nominal Kas Bersih ($100 - $5.000.000)...";
      const g1 = document.createElement("div"); g1.className = "vault-actions";
      const depC = document.createElement("button");
      depC.type = "button"; depC.className = "ki-btn ki-btn--primary ki-btn--sm"; depC.textContent = "Setor Kas";
      depC.addEventListener("click", () => emitAction("fam_vault_deposit", 0, Number.parseInt(amtIn.value, 10) || 0));
      const wdC = document.createElement("button");
      wdC.type = "button"; wdC.className = "ki-btn ki-btn--ghost ki-btn--sm"; wdC.textContent = "Tarik Kas (R4+)";
      wdC.disabled = !fam.isOfficer;
      wdC.addEventListener("click", () => emitAction("fam_vault_withdraw", 0, Number.parseInt(amtIn.value, 10) || 0));
      g1.append(depC, wdC);

      const redHint = document.createElement("p");
      redHint.className = "side-desc";
      redHint.textContent = "Uang Kotor (RedMoney) kini berbentuk item fisik di /tas. Simpan/ambil melalui Brankas Item Gang di dalam markas.";
      const openRedBtn = document.createElement("button");
      openRedBtn.type = "button"; openRedBtn.className = "ki-btn ki-btn--danger ki-btn--sm"; openRedBtn.textContent = "Buka Brankas Item Gang (Simpan RedMoney)";
      openRedBtn.addEventListener("click", () => emitAction("fam_open_brankas"));
      cashCard.append(amtIn, g1, redHint, openRedBtn);
      right.appendChild(cashCard);

      if (fam.isOfficer) {
        const invCard = buildCard("REKRUT ANGGOTA GANG (RANK 4+)", "Undang warga online ke gang Anda berdasarkan ID Pemain.");
        const invRow = document.createElement("div"); invRow.className = "inline-row";
        const invIn = document.createElement("input");
        invIn.type = "number"; invIn.className = "ki-input"; invIn.placeholder = "ID Pemain Online";
        const invBtn = document.createElement("button");
        invBtn.type = "button"; invBtn.className = "ki-btn ki-btn--primary ki-btn--sm"; invBtn.textContent = "Undang";
        invBtn.addEventListener("click", () => {
          const pid = Number.parseInt(invIn.value, 10);
          if (!Number.isInteger(pid) || pid < 0) return showFeedback(false, "ID pemain tidak valid.");
          emitAction("fam_invite", pid);
          invIn.value = "";
        });
        invRow.append(invIn, invBtn);
        invCard.appendChild(invRow);
        right.appendChild(invCard);
      }
    } else {
      const noCard = buildCard("ANDA BELUM TERGABUNG DI GANG", `RedMoney Anda: ${formatUsd(fs.myRedMoney)} · Gunakan /cuciuang di lokasi rahasia (85% tunai bersih).`);
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Hubungi pimpinan gang/family untuk bergabung atau Admin Lv 4+ (/famcreate, /setfamilies).";
      noCard.appendChild(emp);
      left.appendChild(noCard);
    }

    const dirCard = buildCard(`DIREKTORI GANG / FAMILIES AKTIF (${fs.directory.length})`, "Daftar organisasi resmi yang terdaftar di EVOSTATE.");
    const dirList = document.createElement("div");
    dirList.className = "scroll-list";
    if (!fs.directory.length) {
      const e = document.createElement("div");
      e.className = "empty-state";
      e.textContent = "Belum ada gang aktif di server.";
      dirList.appendChild(e);
    } else {
      for (const d of fs.directory) {
        const item = document.createElement("div");
        item.className = "item-card";
        const m = document.createElement("div");
        m.className = "item-card-main";
        const t = document.createElement("span");
        t.className = "item-card-title";
        t.textContent = `#${d.id} [${d.tag}] ${d.name}`;
        const s = document.createElement("span");
        s.className = "item-card-sub";
        s.textContent = `${d.type} · ${d.online} anggota online`;
        m.append(t, s);
        item.appendChild(m);
        dirList.appendChild(item);
      }
    }
    dirCard.appendChild(dirList);
    right.appendChild(dirCard);
    els.familyWorkspace.append(left, right);
  }

  function renderAll() {
    if (!state) return;
    const mode = String(state.panelMode || (state.factionId >= 1 && state.factionId <= 8 ? "faction" : "family")).toLowerCase();
    const isFamilyMode = mode === "family";
    const isDlogOnly = mode === "dlog";
    const isFactionMode = !isFamilyMode && !isDlogOnly && state.factionId >= 1 && state.factionId <= 8;
    const allowedTabs = getAllowedTabsForState(state);
    const profile = getFactionPanelProfile(isFactionMode ? state.factionId : (isDlogOnly ? 2 : 8));

    // Visibilitas ketat per-mode & per-faksi (0 kebocoran tab faksi lain / Gang di /faksi)
    if (els.tabBtnOps) els.tabBtnOps.classList.toggle("hidden", !allowedTabs.includes("ops"));
    if (els.tabBtnMdc) els.tabBtnMdc.classList.toggle("hidden", !allowedTabs.includes("mdc"));
    if (els.tabBtnDlog) els.tabBtnDlog.classList.toggle("hidden", !allowedTabs.includes("dlog"));
    if (els.tabBtnDuty) els.tabBtnDuty.classList.toggle("hidden", !allowedTabs.includes("duty"));
    if (els.tabBtnRoster) els.tabBtnRoster.classList.toggle("hidden", !allowedTabs.includes("roster"));
    if (els.tabBtnBlacklist) {
      els.tabBtnBlacklist.classList.toggle("hidden", !allowedTabs.includes("blacklist"));
      els.tabBtnBlacklist.textContent = profile.blacklistTabLabel || "Blacklist Faksi";
    }
    if (els.tabBtnFamily) els.tabBtnFamily.classList.toggle("hidden", !allowedTabs.includes("family"));

    // Sembunyikan strip Shift Duty & nav tab legal saat dalam Mode Khusus Gang / Dlog
    if (els.shiftStrip) els.shiftStrip.classList.toggle("hidden", !isFactionMode);
    if (els.dutyPill) els.dutyPill.classList.toggle("hidden", !isFactionMode);
    if (els.vaultPill) els.vaultPill.classList.toggle("hidden", isDlogOnly);
    if (els.facTabsNav) els.facTabsNav.classList.toggle("hidden", allowedTabs.length <= 1);

    if (!didApplyInitialTab || lastPanelMode !== mode) {
      didApplyInitialTab = true;
      lastPanelMode = mode;
      const targetTab = (state.initialTab && allowedTabs.includes(state.initialTab)) ? state.initialTab : allowedTabs[0];
      switchTab(targetTab);
    } else if (!allowedTabs.includes(activeTab)) {
      switchTab(allowedTabs[0]);
    }

    // Terapkan tema warna unik sesuai mode aktif
    els.panel.className = `fac-panel glass-card glass-card--strong ${profile.theme}`;
    if (isFamilyMode) {
      renderFamilyView();
      return;
    }
    if (isDlogOnly) {
      els.emblemBadge.textContent = "MEDIS · ADMIN";
      els.title.textContent = "INSPEKSI LUKA MEDIS (DAMAGE LOGS)";
      els.subtitle.textContent = "Pemeriksaan riwayat luka karakter berbasis database damage_logs";
      renderDlogView();
      return;
    }

    els.emblemBadge.textContent = profile.emblem;
    els.title.textContent = profile.panelTitle;
    els.subtitle.textContent = `${state.name} [${state.tag}] · Pangkat: Rank ${state.rank} (${state.rankName})`;

    els.tabBtnOps.textContent = profile.opsTabLabel;
    els.tabBtnDuty.textContent = profile.dutyTabLabel;
    els.tabBtnRoster.textContent = profile.rosterTabLabel;
    els.reportCardTitle.textContent = profile.reportTitle;
    els.reportCardHint.textContent = profile.reportHint;
    els.logsHeading.textContent = `LOG DUTY & KEGIATAN ${state.tag}`;
    els.rosterHeading.textContent = `PERSONEL ONLINE ${state.tag}`;
    els.rosterRankHint.textContent = `Rank ${state.rank} · ${state.rankName}`;

    els.vaultVal.textContent = formatUsd(state.vault);
    els.sideVaultVal.textContent = formatUsd(state.vault);
    els.selfCashVal.textContent = formatUsd(state.cash);

    els.dutyPill.textContent = state.duty ? "ON DUTY" : "OFF DUTY";
    els.dutyPill.className = `status-badge ${state.duty ? "is-ok" : "is-warn"}`;
    els.shiftTimerVal.textContent = state.duty ? formatShiftDuration(liveDutySec) : "OFF DUTY";
    els.shiftActionsVal.textContent = `${state.shiftActions} kegiatan`;
    els.onlineSummary.textContent = `${state.onlineTotal} Online · ${state.onlineDuty} Duty`;
    els.nearDutyHint.textContent = state.duty
      ? "Shift aktif — seluruh mekanik & laporan siap digunakan"
      : state.nearDuty
        ? "Anda berada di Titik Duty — siap memulai shift"
        : "Datangi Titik Duty markas (klik GPS) untuk mulai ON DUTY";
    els.toggleDutyBtn.textContent = state.duty ? "Akhiri Shift (Off Duty)" : "Mulai Shift (On Duty)";

    els.vaultWdBtn.disabled = !state.canManage;
    els.commandsHint.textContent = profile.commands;

    renderWorkspace();
    renderReportCategories();

    els.membersList.replaceChildren();
    if (!state.members.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Tidak ada anggota faksi yang sedang online.";
      els.membersList.appendChild(emp);
    } else {
      for (const m of state.members) {
        els.membersList.appendChild(
          renderFactionMemberRow(document, m, {
            canManage: state.canManage,
            selfPid: state.selfPid,
            selfRank: state.rank,
            onAction: (act, targetPid) => emitCef("faction:member_action", act, targetPid),
          })
        );
      }
    }
  }

  // Live timer shift (1 detik)
  setInterval(() => {
    if (state && state.duty) {
      liveDutySec++;
      els.shiftTimerVal.textContent = formatShiftDuration(liveDutySec);
    }
  }, 1000);

  // Listeners
  els.closeBtn.addEventListener("click", requestClose);
  els.refreshBtn.addEventListener("click", () => emitCef("faction:req_logs"));
  els.toggleDutyBtn.addEventListener("click", () => emitCef("faction:toggle_duty"));

  for (const tabBtn of [els.tabBtnOps, els.tabBtnMdc, els.tabBtnDlog, els.tabBtnDuty, els.tabBtnRoster, els.tabBtnBlacklist, els.tabBtnFamily]) {
    if (tabBtn) tabBtn.addEventListener("click", () => switchTab(tabBtn.dataset.tab || "ops"));
  }

  els.submitReportBtn.addEventListener("click", () => {
    const chk = validateDutyReport(selectedReportCat, els.reportNoteInput.value);
    if (!chk.ok) return showFeedback(false, chk.error);
    emitCef("faction:submit_report", chk.category, chk.note);
    els.reportNoteInput.value = "";
  });

  els.vaultDepBtn.addEventListener("click", () => {
    const chk = validateVaultAmount(els.vaultAmountInput.value, state ? state.cash : 5000000);
    if (!chk.ok) return showFeedback(false, chk.error);
    emitCef("faction:vault_action", "deposit", chk.amount);
  });

  els.vaultWdBtn.addEventListener("click", () => {
    if (!state || !state.canManage) return;
    const chk = validateVaultAmount(els.vaultAmountInput.value, state.vault);
    if (!chk.ok) return showFeedback(false, chk.error);
    emitCef("faction:vault_action", "withdraw", chk.amount);
  });

  onCef("faction:state", (rawJson) => {
    const parsed = parseFactionStatePayload(rawJson);
    if (!parsed) return;
    if (terminal.open && (state?.factionId !== parsed.factionId || !parsed.duty || parsed.panelMode !== "faction")) terminal.close();
    state = parsed;
    openMdt.classList.toggle("hidden", !allowedSections().length);
    liveDutySec = parsed.dutySec;
    renderAll();
  });

  onCef("faction:logs", (rawJson) => {
    dutyLogs = parseFactionLogsPayload(rawJson);
    renderDutyLogs();
  });

  onCef("faction:family_state", (rawJson) => {
    familyState = parseFamilyStatePayload(rawJson);
    renderFamilyView();
  });

  onCef("faction:mdc_warrants", (rawJson) => {
    mdcWarrants = parseMdcListPayload(rawJson);
    renderMdcView();
  });

  onCef("faction:mdc_charges", (rawJson) => {
    mdcCharges = parseMdcListPayload(rawJson);
    renderMdcView();
  });

  onCef("faction:mdc_bulletins", (rawJson) => {
    mdcBulletins = parseMdcListPayload(rawJson);
    renderMdcView();
  });

  onCef("faction:mdc_broadcasts", (rawJson) => {
    mdcBroadcasts = parseMdcListPayload(rawJson);
    renderMdcView();
  });

  onCef("faction:dlog_state", (rawJson) => {
    dlogState = parseDlogPayload(rawJson);
    renderDlogView();
  });

  onCef("faction:blacklist", (rawJson) => {
    blacklistItems = parseBlacklistPayload(rawJson);
    renderBlacklistView();
  });

  onCef("faction:feedback", (ok, message) => {
    showFeedback(Boolean(ok), String(message || ""));
  });

  onCef("cef:escape_menu", requestClose);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      requestClose();
    }
  });

  emitCef("faction:ui_ready");

  if (!isCefRuntime()) {
    simulateServerEvent(
      "faction:state",
      JSON.stringify({
        factionId: 1,
        name: "Kepolisian EVOSTATE",
        tag: "SAPD",
        color: "#38BDF8",
        vault: 500000,
        selfPid: 0,
        rank: 6,
        rankName: "Kapolres",
        duty: true,
        dutySec: 742,
        shiftActions: 3,
        canManage: true,
        nearDuty: true,
        inBay: false,
        compCount: 0,
        cash: 8500,
        bank: 30000,
        onlineTotal: 2,
        onlineDuty: 1,
        members: [
          { pid: 0, name: "Bent Cassano", rank: 6, rankName: "Kapolres", duty: true },
          { pid: 3, name: "Raka Pratama", rank: 2, rankName: "Bripka", duty: false },
        ],
        nearby: [{ pid: 3, name: "Raka Pratama", hp: 100, ko: false, cuffed: false, ktp: true, sim: false, hunt: false, bpjs: true, dist: 2 }],
        extra: { calls: [{ id: 1, caller: "Warga Kota", msg: "Perampokan di Toko Mulholland!", dist: 240, claimed: false }] },
      })
    );
    simulateServerEvent(
      "faction:logs",
      JSON.stringify({
        logs: [
          { name: "Bent Cassano", type: "report", summary: "[Patroli Kota] Situasi pusat kota aman terkendali", dur: 742, ts: "27/11 21:05" },
          { name: "Bent Cassano", type: "duty_start", summary: "Memulai shift ON DUTY (Kapolres · Rank 6)", dur: 0, ts: "27/11 20:52" },
        ],
      })
    );
  }
}

if (typeof document !== "undefined") {
  initFactionApp();
}
