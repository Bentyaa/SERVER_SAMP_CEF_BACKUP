/**
 * Panel Duty & Operasional Per-Faksi — Kota Impian Roleplay (BROWSER_ID_FACTION = 1012)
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
    opsTabLabel: "MDC & Patroli 911",
    dutyTabLabel: "Laporan Patroli",
    rosterTabLabel: "Personel & Kas",
    reportTitle: "LAPORAN SHIFT PATROLI SAPD",
    reportHint: "Laporkan hasil patroli, razia, tilang, atau penangkapan selama shift.",
    reportCategories: ["Patroli Kota", "Tilang & Razia", "Penangkapan", "Pengawalan"],
    commands: "/duty · /brankas · /fveh · /r · /borgol · /geledah · /tilang · /penjara · /bebaskan · /buatsim · /mdc",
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
    reportTitle: "LAPORAN SHIFT MEDIS & IGD",
    reportHint: "Catat penanganan evakuasi darurat, pasien IGD, dan penerbitan BPJS.",
    reportCategories: ["Evakuasi Darurat", "Rawat IGD", "Penerbitan BPJS", "Siaga Ambulans"],
    commands: "/duty · /brankas · /fveh · /r · /tolong [id] · /obati [id] · /buatbpjs [id]",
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
    reportTitle: "LAPORAN PELAYANAN APARATUR",
    reportHint: "Dokumentasikan pelayanan dokumen kependudukan, izin berburu, dan pengumuman kota.",
    reportCategories: ["Pelayanan KTP", "Izin Berburu", "Pengumuman Kota", "Rapat & Regulasi"],
    commands: "/duty · /brankas · /fveh · /r · /buatktp [id] · /buatizinburu [id]",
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
    opsTabLabel: "Workshop, Cat & Kasir",
    dutyTabLabel: "Laporan Servis",
    rosterTabLabel: "Mekanik & Kas",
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
    opsTabLabel: "Dapur Racik & Kasir",
    dutyTabLabel: "Laporan Penjualan",
    rosterTabLabel: "Kru Resto & Kas",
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

export function getFactionPanelProfile(factionId) {
  return FACTION_PANEL_PROFILES[Number(factionId)] || FACTION_PANEL_PROFILES[1];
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
      factionId: Number(p.factionId) || 0,
      name: String(p.name || "Faksi Kota Impian"),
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
      onlineTotal: Number(p.onlineTotal) || 0,
      onlineDuty: Number(p.onlineDuty) || 0,
      members: Array.isArray(p.members) ? p.members : [],
      nearby: Array.isArray(p.nearby) ? p.nearby : [],
      extra: p.extra && typeof p.extra === "object" ? p.extra : {},
    };
  } catch {
    return null;
  }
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
    tabBtnDuty: document.getElementById("tabBtnDuty"),
    tabBtnRoster: document.getElementById("tabBtnRoster"),
    viewOps: document.getElementById("viewOps"),
    viewDuty: document.getElementById("viewDuty"),
    viewRoster: document.getElementById("viewRoster"),
    workspace: document.getElementById("factionWorkspace"),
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

  function requestClose() {
    emitCef("faction:close");
  }

  function emitAction(action, targetParam = 0, numParam = 0, textParam = "") {
    emitCef("faction:action", String(action), Number(targetParam) || 0, Number(numParam) || 0, String(textParam || ""));
  }

  function switchTab(nextTab) {
    activeTab = nextTab;
    const tabs = [
      [els.tabBtnOps, els.viewOps, "ops"],
      [els.tabBtnDuty, els.viewDuty, "duty"],
      [els.tabBtnRoster, els.viewRoster, "roster"],
    ];
    for (const [btn, view, key] of tabs) {
      const isAct = key === activeTab;
      btn.classList.toggle("is-active", isAct);
      btn.setAttribute("aria-selected", isAct ? "true" : "false");
      view.classList.toggle("is-active", isAct);
    }
    if (nextTab === "duty") emitCef("faction:req_logs");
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

      const annCard = buildCard("SIARAN PENGUMUMAN RESMI BALAI KOTA (RANK 5+)", "Kirim pengumuman banner resmi Pemerintah ke seluruh warga online Kota Impian.");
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

    // ----- 5. PEDAGANG: DAPUR RACIK MENU & KASIR RESTORAN -----
    else if (state.factionId === 5) {
      const kitchenCard = buildCard("DAPUR RACIK HIDANGAN RESTORAN", "Racik stok makanan & minuman segar di area Dapur Restoran ($15 bahan/porsi).");
      const menuGrid = document.createElement("div");
      menuGrid.className = "menu-grid";
      for (const m of PEDAGANG_MENU_ITEMS) {
        const mc = document.createElement("div");
        mc.className = "menu-card";
        const t = document.createElement("span");
        t.className = "item-card-title";
        t.textContent = `${m.name} (${m.tag})`;
        const d = document.createElement("span");
        d.className = "item-card-sub";
        d.textContent = m.desc;
        const b = document.createElement("button");
        b.type = "button";
        b.className = "ki-btn ki-btn--primary ki-btn--sm";
        b.textContent = "Racik 1 Porsi";
        b.disabled = !state.duty;
        b.addEventListener("click", () => emitAction("pedagang_cook", 0, m.id));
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
          defaultDesc: "Paket Makanan & Minuman",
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

  function renderAll() {
    if (!state) return;
    const profile = getFactionPanelProfile(state.factionId);

    // Terapkan tema warna unik faksi
    els.panel.className = `fac-panel glass-card glass-card--strong ${profile.theme}`;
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

  for (const tabBtn of [els.tabBtnOps, els.tabBtnDuty, els.tabBtnRoster]) {
    tabBtn.addEventListener("click", () => switchTab(tabBtn.dataset.tab || "ops"));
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
    state = parsed;
    liveDutySec = parsed.dutySec;
    renderAll();
  });

  onCef("faction:logs", (rawJson) => {
    dutyLogs = parseFactionLogsPayload(rawJson);
    renderDutyLogs();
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
        name: "Kepolisian Kota Impian",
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
