/**
 * Modshop & Aksesoris Kendaraan CEF (BROWSER_ID_MODSHOP = 1025)
 * - Panel samping kanan ramping agar kendaraan 3D di tengah tetap terlihat jelas.
 * - Tab Aksesoris terpecah menjadi 3 sub-tab (Terpasang & Edit, Stiker Teks, Preset 3D),
 *   kontrol transform 6-axis penuh (X/Y/Z + RX/RY/RZ) dengan 3 presisi step, Reset & Simpan,
 *   serta editor stiker teks langsung (teks, warna, font SA-MP, ukuran, Bold).
 * - 0 innerHTML / insertAdjacentHTML, 0 <select>, 0 window.confirm.
 */
import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";

export const MODSHOP_COLORS = Object.freeze([
  { id: 1, name: "Putih Mutiara", hex: "#f8fafc" },
  { id: 0, name: "Hitam Metalik", hex: "#111827" },
  { id: 3, name: "Merah Crimson", hex: "#b91c1c" },
  { id: 79, name: "Biru Navy", hex: "#1d4ed8" },
  { id: 6, name: "Emas Klasik", hex: "#eab308" },
  { id: 8, name: "Perak Titanium", hex: "#94a3b8" },
  { id: 16, name: "Hijau Zamrud", hex: "#15803d" },
  { id: 2, name: "Biru Langit", hex: "#0284c7" },
  { id: 5, name: "Ungu Royal", hex: "#7e22ce" },
  { id: 158, name: "Oranye Sport", hex: "#ea580c" },
  { id: 126, name: "Pink Neon", hex: "#ec4899" },
  { id: 86, name: "Hijau Limau", hex: "#84cc16" },
  { id: 7, name: "Biru Baja", hex: "#3b82f6" },
  { id: 13, name: "Abu Grafit", hex: "#475569" },
  { id: 65, name: "Krem Pasir", hex: "#d6b888" },
  { id: 18, name: "Merah Marun", hex: "#7f1d1d" },
]);

export const MODSHOP_NEONS = Object.freeze([
  { id: 1, name: "Neon Merah", hex: "#ef4444" },
  { id: 2, name: "Neon Biru", hex: "#3b82f6" },
  { id: 3, name: "Neon Hijau", hex: "#22c55e" },
  { id: 4, name: "Neon Kuning", hex: "#facc15" },
  { id: 5, name: "Neon Pink", hex: "#ec4899" },
  { id: 6, name: "Neon Putih", hex: "#f8fafc" },
]);

export const MODSHOP_ACC_PRESETS = Object.freeze([
  { idx: 0, name: "Tanduk Banteng (Bull Horns)", price: 2500, tag: "Bodi" },
  { idx: 1, name: "Spotlight Putih Depan", price: 1800, tag: "Lampu" },
  { idx: 2, name: "Spotlight Merah Sport", price: 1800, tag: "Lampu" },
  { idx: 3, name: "Spotlight Hijau Neon", price: 1800, tag: "Lampu" },
  { idx: 4, name: "Spotlight Biru Taktis", price: 1800, tag: "Lampu" },
  { idx: 5, name: "Lampu Atap Taksi / Sign", price: 2000, tag: "Atap" },
  { idx: 6, name: "Spoiler Custom Tempel", price: 3000, tag: "Bodi" },
  { idx: 7, name: "Velg Cadangan Belakang", price: 2800, tag: "Bodi" },
]);

export const STICKER_COLORS = Object.freeze([
  { name: "Putih", argb: -1, hex: "#ffffff" },
  { name: "Emas", argb: -340715, hex: "#facc15" },
  { name: "Merah", argb: -1096636, hex: "#ef4444" },
  { name: "Biru", argb: -13008648, hex: "#38bdf8" },
  { name: "Hijau", argb: -14503604, hex: "#22c55e" },
  { name: "Oranye", argb: -358400, hex: "#fa8800" },
  { name: "Pink", argb: -1292135, hex: "#ec4899" },
  { name: "Hitam", argb: -16777216, hex: "#111827" },
]);

export const STICKER_FONTS = Object.freeze([
  "Arial",
  "Impact",
  "Verdana",
  "Tahoma",
  "Georgia",
  "Courier New",
]);

export const STICKER_FONT_SIZES = Object.freeze([18, 24, 32, 42, 54]);

export const MODSHOP_STEP_PRESETS = Object.freeze({
  fine: Object.freeze({ key: "fine", label: "Halus", pos: 0.01, rot: 1 }),
  medium: Object.freeze({ key: "medium", label: "Sedang", pos: 0.05, rot: 5 }),
  fast: Object.freeze({ key: "fast", label: "Cepat", pos: 0.15, rot: 15 }),
});

export function formatUsd(amount) {
  const n = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(n).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return n < 0 ? `-$${abs}` : `$${abs}`;
}

export function validateStickerText(raw) {
  const txt = String(raw || "").trim();
  if (txt.length < 1 || txt.length > 32) {
    return { ok: false, reason: "Teks stiker wajib 1 sampai 32 karakter." };
  }
  if (txt.includes("|")) {
    return { ok: false, reason: "Teks stiker tidak boleh mengandung karakter '|'." };
  }
  return { ok: true, value: txt };
}

export function getComponentCategories(components) {
  const list = Array.isArray(components) ? components : [];
  const cats = [];
  for (const c of list) {
    const k = String(c?.cat || "Lainnya");
    if (!cats.includes(k)) cats.push(k);
  }
  return cats;
}

export function filterComponentsByCategory(components, cat) {
  const list = Array.isArray(components) ? components : [];
  if (!cat || cat === "all") return list;
  return list.filter((c) => String(c?.cat || "") === String(cat));
}

export function getStepValues(stepKey) {
  return MODSHOP_STEP_PRESETS[stepKey] || MODSHOP_STEP_PRESETS.medium;
}

/**
 * Render kartu inspektor transformasi 6-Axis penuh (X/Y/Z + RX/RY/RZ),
 * Reset Posisi, Simpan, Tampil/Sembunyi, & 2-klik Hapus (0 innerHTML).
 */
export function renderInstalledObjectCard(
  doc,
  obj,
  { armedDelete = false, stepKey = "medium", onNudge, onToggle, onDelete, onReset, onSave } = {}
) {
  const step = getStepValues(stepKey);
  const posStr = step.pos.toFixed(2);
  const posNeg = (-step.pos).toFixed(2);
  const rotStr = step.rot.toFixed(1);
  const rotNeg = (-step.rot).toFixed(1);

  const card = doc.createElement("div");
  card.className = "ms-obj-card";
  card.setAttribute("data-obj-id", String(obj.id));

  const top = doc.createElement("div");
  top.className = "ms-card__head";

  const title = doc.createElement("strong");
  title.className = "ms-item-name";
  title.textContent = obj.type === 2 ? `Stiker: ${obj.text || "TEXT"}` : String(obj.text || `Objek #${obj.model}`);

  const btns = doc.createElement("div");
  btns.className = "ms-item-actions";

  const btnVis = doc.createElement("button");
  btnVis.type = "button";
  btnVis.className = "ki-btn ki-btn--secondary ki-btn--sm";
  btnVis.textContent = obj.visible ? "Sembunyi" : "Tampil";
  btnVis.addEventListener("click", () => onToggle && onToggle(obj.id));

  const btnDel = doc.createElement("button");
  btnDel.type = "button";
  btnDel.className = "ki-btn ki-btn--danger ki-btn--sm";
  btnDel.textContent = armedDelete ? "Konfirmasi?" : "Hapus";
  btnDel.addEventListener("click", () => onDelete && onDelete(obj.id));

  btns.appendChild(btnVis);
  btns.appendChild(btnDel);
  top.appendChild(title);
  top.appendChild(btns);

  const meta = doc.createElement("span");
  meta.className = "ms-item-meta";
  meta.textContent =
    `Pos (${Number(obj.x || 0).toFixed(2)}, ${Number(obj.y || 0).toFixed(2)}, ${Number(obj.z || 0).toFixed(2)}) · ` +
    `Rot (${Math.round(Number(obj.rx || 0))}°, ${Math.round(Number(obj.ry || 0))}°, ${Math.round(Number(obj.rz || 0))}°)`;

  // Grid 12 tombol Transform 6-Axis (baris 1: Posisi X/Y/Z, baris 2: Rotasi RX/RY/RZ)
  const grid = doc.createElement("div");
  grid.className = "ms-obj-nudge-grid";
  const nudges = [
    ["X-", "x", posNeg, "Geser Kiri (-X)"],
    ["X+", "x", posStr, "Geser Kanan (+X)"],
    ["Y-", "y", posNeg, "Geser Belakang (-Y)"],
    ["Y+", "y", posStr, "Geser Depan (+Y)"],
    ["Z-", "z", posNeg, "Geser Bawah (-Z)"],
    ["Z+", "z", posStr, "Geser Atas (+Z)"],
    ["RX-", "rx", rotNeg, "Miring Depan/Belakang (-RX)"],
    ["RX+", "rx", rotStr, "Miring Depan/Belakang (+RX)"],
    ["RY-", "ry", rotNeg, "Miring Kiri/Kanan (-RY)"],
    ["RY+", "ry", rotStr, "Miring Kiri/Kanan (+RY)"],
    ["RZ-", "rz", rotNeg, "Putar Kiri (-RZ)"],
    ["RZ+", "rz", rotStr, "Putar Kanan (+RZ)"],
  ];
  for (const [lbl, axis, delta, tip] of nudges) {
    const nb = doc.createElement("button");
    nb.type = "button";
    nb.className = "ms-nudge-btn";
    nb.textContent = lbl;
    nb.title = tip;
    nb.setAttribute("data-axis", axis);
    nb.addEventListener("click", () => onNudge && onNudge(obj.id, axis, delta));
    grid.appendChild(nb);
  }

  const footActs = doc.createElement("div");
  footActs.className = "ms-obj-footer-acts";

  const btnReset = doc.createElement("button");
  btnReset.type = "button";
  btnReset.className = "ki-btn ki-btn--secondary ki-btn--sm";
  btnReset.textContent = "Reset Posisi";
  btnReset.addEventListener("click", () => onReset && onReset(obj.id));

  const btnSave = doc.createElement("button");
  btnSave.type = "button";
  btnSave.className = "ki-btn ki-btn--primary ki-btn--sm";
  btnSave.textContent = "Simpan";
  btnSave.addEventListener("click", () => onSave && onSave(obj.id));

  footActs.appendChild(btnReset);
  footActs.appendChild(btnSave);

  card.appendChild(top);
  card.appendChild(meta);
  card.appendChild(grid);
  card.appendChild(footActs);
  return card;
}

export function initModshopPage({ doc = document, win = window, bridge } = {}) {
  if (!doc) return null;
  const b = bridge || { emitCef, onCef, isCefRuntime };
  const byId = (id) => doc.getElementById(id);

  const els = {
    mockBanner: byId("mockBanner"),
    msVehTitle: byId("msVehTitle"),
    msVehSub: byId("msVehSub"),
    msPlateBadge: byId("msPlateBadge"),
    msDiscountBadge: byId("msDiscountBadge"),
    msCashVal: byId("msCashVal"),
    msBankVal: byId("msBankVal"),
    btnMsWalletCash: byId("btnMsWalletCash"),
    btnMsWalletBank: byId("btnMsWalletBank"),
    btnCloseModshop: byId("btnCloseModshop"),
    msFeedback: byId("msFeedback"),
    msTabComp: byId("msTabComp"),
    msTabPaint: byId("msTabPaint"),
    msTabNeon: byId("msTabNeon"),
    msTabUpg: byId("msTabUpg"),
    msTabObj: byId("msTabObj"),
    msPanelComp: byId("msPanelComp"),
    msPanelPaint: byId("msPanelPaint"),
    msPanelNeon: byId("msPanelNeon"),
    msPanelUpg: byId("msPanelUpg"),
    msPanelObj: byId("msPanelObj"),
    msCompCatChips: byId("msCompCatChips"),
    msCompList: byId("msCompList"),
    btnMsRevertPreview: byId("btnMsRevertPreview"),
    msColorPriceTag: byId("msColorPriceTag"),
    btnColorSlot1: byId("btnColorSlot1"),
    btnColorSlot2: byId("btnColorSlot2"),
    lblColor1: byId("lblColor1"),
    lblColor2: byId("lblColor2"),
    inputColorId: byId("inputColorId"),
    msColorSwatches: byId("msColorSwatches"),
    btnBuyColor: byId("btnBuyColor"),
    msPjPriceTag: byId("msPjPriceTag"),
    msPjNote: byId("msPjNote"),
    msPjGrid: byId("msPjGrid"),
    msNeonPriceTag: byId("msNeonPriceTag"),
    msNeonNote: byId("msNeonNote"),
    msNeonList: byId("msNeonList"),
    msEnginePriceTag: byId("msEnginePriceTag"),
    btnBuyEngineUpg: byId("btnBuyEngineUpg"),
    msBodyPriceTag: byId("msBodyPriceTag"),
    btnBuyBodyUpg: byId("btnBuyBodyUpg"),
    // Aksesoris 3 Sub-Tabs & 6-Axis / Sticker Editor
    msObjSubTabInstalled: byId("msObjSubTabInstalled"),
    msObjSubTabSticker: byId("msObjSubTabSticker"),
    msObjSubTabPresets: byId("msObjSubTabPresets"),
    msObjSubInstalled: byId("msObjSubInstalled"),
    msObjSubSticker: byId("msObjSubSticker"),
    msObjSubPresets: byId("msObjSubPresets"),
    msObjCountBadge: byId("msObjCountBadge"),
    msPresetSlotHint: byId("msPresetSlotHint"),
    msInstalledObjTabs: byId("msInstalledObjTabs"),
    msStepBar: byId("msStepBar"),
    btnStepFine: byId("btnStepFine"),
    btnStepMed: byId("btnStepMed"),
    btnStepFast: byId("btnStepFast"),
    msInstalledObjList: byId("msInstalledObjList"),
    // Edit stiker terpasang langsung
    msEditStickerCard: byId("msEditStickerCard"),
    inputEditStickerText: byId("inputEditStickerText"),
    msEditStickerColors: byId("msEditStickerColors"),
    msEditStickerFonts: byId("msEditStickerFonts"),
    msEditStickerSizes: byId("msEditStickerSizes"),
    btnEditStickerBold: byId("btnEditStickerBold"),
    btnSaveEditSticker: byId("btnSaveEditSticker"),
    // Beli stiker baru
    msStickerPriceTag: byId("msStickerPriceTag"),
    inputStickerText: byId("inputStickerText"),
    msStickerColors: byId("msStickerColors"),
    msStickerFonts: byId("msStickerFonts"),
    msStickerSizes: byId("msStickerSizes"),
    btnStickerBold: byId("btnStickerBold"),
    btnBuySticker: byId("btnBuySticker"),
    msAccPresetsList: byId("msAccPresetsList"),
  };

  const state = {
    vehDbId: 0,
    model: 560,
    name: "Kendaraan",
    plate: "-",
    cash: 0,
    bank: 0,
    isMech: false,
    discountPct: 0,
    wallet: "cash",
    activeTab: "comp",
    objSubTab: "installed",
    selectedObjId: 0,
    stepKey: "medium",
    compCat: "",
    previewCompId: 0,
    previewPaintjob: -1,
    colorSlot: 1,
    color1: 1,
    color2: 1,
    paintjob: 3,
    supportsPaintjob: false,
    neonColor: 0,
    supportsNeon: true,
    engineUpgrade: 0,
    bodyUpgrade: 0,
    maxObjects: 6,
    prices: { color: 400, paintjob: 1200, neon: 2500, engine: 10000, body: 7500, sticker: 2500 },
    components: [],
    objects: [],
    // Draft buat stiker baru
    stickerColorArgb: -1,
    stickerFont: "Arial",
    stickerFontSize: 32,
    stickerBold: true,
    // Draft edit stiker terpasang
    editStickerObjId: 0,
    editStickerColorArgb: -1,
    editStickerFont: "Arial",
    editStickerFontSize: 32,
    editStickerBold: true,
    armedDeleteObjId: 0,
  };

  function clearNode(node) {
    if (node) node.textContent = "";
  }

  function showFeedback(text, tone = "info") {
    if (!els.msFeedback) return;
    els.msFeedback.textContent = String(text || "");
    els.msFeedback.classList.remove("hidden", "is-success", "is-error");
    if (tone === "success") els.msFeedback.classList.add("is-success");
    if (tone === "error") els.msFeedback.classList.add("is-error");
  }

  function discountPrice(base) {
    if (!state.isMech || !state.discountPct) return base;
    return Math.max(50, Math.floor((base * (100 - state.discountPct)) / 100));
  }

  function setTab(tab) {
    state.activeTab = tab;
    const pairs = [
      ["comp", els.msTabComp, els.msPanelComp],
      ["paint", els.msTabPaint, els.msPanelPaint],
      ["neon", els.msTabNeon, els.msPanelNeon],
      ["upgrade", els.msTabUpg, els.msPanelUpg],
      ["objects", els.msTabObj, els.msPanelObj],
    ];
    for (const [key, btn, panel] of pairs) {
      const on = key === tab;
      btn?.classList.toggle("is-active", on);
      btn?.setAttribute("aria-selected", String(on));
      panel?.classList.toggle("hidden", !on);
    }
  }

  function setObjSubTab(sub) {
    state.objSubTab = sub;
    const pairs = [
      ["installed", els.msObjSubTabInstalled, els.msObjSubInstalled],
      ["sticker", els.msObjSubTabSticker, els.msObjSubSticker],
      ["presets", els.msObjSubTabPresets, els.msObjSubPresets],
    ];
    for (const [key, btn, panel] of pairs) {
      const on = key === sub;
      btn?.classList.toggle("is-active", on);
      btn?.setAttribute("aria-selected", String(on));
      panel?.classList.toggle("hidden", !on);
    }
  }

  function setStepKey(stepKey) {
    state.stepKey = MODSHOP_STEP_PRESETS[stepKey] ? stepKey : "medium";
    els.btnStepFine?.classList.toggle("is-active", state.stepKey === "fine");
    els.btnStepMed?.classList.toggle("is-active", state.stepKey === "medium");
    els.btnStepFast?.classList.toggle("is-active", state.stepKey === "fast");
    renderInstalledEditor();
  }

  function setWallet(w) {
    state.wallet = w === "bank" ? "bank" : "cash";
    els.btnMsWalletCash?.classList.toggle("is-active", state.wallet === "cash");
    els.btnMsWalletBank?.classList.toggle("is-active", state.wallet === "bank");
  }

  function renderComponents() {
    clearNode(els.msCompCatChips);
    clearNode(els.msCompList);

    const cats = getComponentCategories(state.components);
    if (cats.length === 0) {
      const empty = doc.createElement("div");
      empty.className = "ms-empty";
      empty.textContent = "Model kendaraan ini tidak memiliki slot komponen body GTA:SA (gunakan Cat, Upgrade, atau Aksesoris).";
      els.msCompList?.appendChild(empty);
      return;
    }

    if (!cats.includes(state.compCat)) state.compCat = cats[0];

    for (const cat of cats) {
      const chip = doc.createElement("button");
      chip.type = "button";
      chip.className = cat === state.compCat ? "ms-pill is-active" : "ms-pill";
      chip.textContent = cat;
      chip.addEventListener("click", () => {
        state.compCat = cat;
        renderComponents();
      });
      els.msCompCatChips?.appendChild(chip);
    }

    const items = filterComponentsByCategory(state.components, state.compCat);
    for (const comp of items) {
      const row = doc.createElement("div");
      row.className = comp.installed
        ? "ms-item-row is-installed"
        : state.previewCompId === comp.id
          ? "ms-item-row is-preview"
          : "ms-item-row";

      const info = doc.createElement("div");
      info.className = "ms-item-info";
      const nm = doc.createElement("span");
      nm.className = "ms-item-name";
      nm.textContent = String(comp.name || `Komponen #${comp.id}`);
      const meta = doc.createElement("span");
      meta.className = "ms-item-meta";
      meta.textContent = comp.installed ? "Terpasang saat ini" : `${formatUsd(comp.price)} · Klik untuk preview 3D`;
      info.appendChild(nm);
      info.appendChild(meta);
      info.addEventListener("click", () => {
        state.previewCompId = comp.id;
        b.emitCef("modshop:preview", "comp", Number(comp.id), 0);
        renderComponents();
      });

      const acts = doc.createElement("div");
      acts.className = "ms-item-actions";
      if (comp.installed) {
        const btnRem = doc.createElement("button");
        btnRem.type = "button";
        btnRem.className = "ki-btn ki-btn--danger ki-btn--sm";
        btnRem.textContent = "Lepas";
        btnRem.addEventListener("click", () => {
          b.emitCef("modshop:buy", "comp_remove", Number(comp.slot), 0, state.wallet);
        });
        acts.appendChild(btnRem);
      } else {
        const btnBuy = doc.createElement("button");
        btnBuy.type = "button";
        btnBuy.className = "ki-btn ki-btn--primary ki-btn--sm";
        btnBuy.textContent = "Pasang";
        btnBuy.addEventListener("click", () => {
          showFeedback(`Memasang ${comp.name}...`, "info");
          b.emitCef("modshop:buy", "comp", Number(comp.id), 0, state.wallet);
        });
        acts.appendChild(btnBuy);
      }

      row.appendChild(info);
      row.appendChild(acts);
      els.msCompList?.appendChild(row);
    }
  }

  function renderPaint() {
    if (els.msColorPriceTag) els.msColorPriceTag.textContent = formatUsd(state.prices.color);
    if (els.msPjPriceTag) els.msPjPriceTag.textContent = formatUsd(state.prices.paintjob);
    if (els.lblColor1) els.lblColor1.textContent = String(state.color1);
    if (els.lblColor2) els.lblColor2.textContent = String(state.color2);
    els.btnColorSlot1?.classList.toggle("is-active", state.colorSlot === 1);
    els.btnColorSlot2?.classList.toggle("is-active", state.colorSlot === 2);

    clearNode(els.msColorSwatches);
    const curCol = state.colorSlot === 1 ? state.color1 : state.color2;
    for (const c of MODSHOP_COLORS) {
      const sw = doc.createElement("button");
      sw.type = "button";
      sw.className = c.id === curCol ? "ms-swatch is-active" : "ms-swatch";
      sw.style.backgroundColor = c.hex;
      sw.title = `${c.name} (#${c.id})`;
      sw.addEventListener("click", () => {
        if (state.colorSlot === 1) state.color1 = c.id;
        else state.color2 = c.id;
        b.emitCef("modshop:preview", "color", Number(state.color1), Number(state.color2));
        renderPaint();
      });
      els.msColorSwatches?.appendChild(sw);
    }

    clearNode(els.msPjGrid);
    if (!state.supportsPaintjob) {
      if (els.msPjNote) els.msPjNote.textContent = "Model kendaraan ini tidak mendukung Paintjob livery.";
      return;
    }
    if (els.msPjNote) els.msPjNote.textContent = "Klik sekali untuk preview Paintjob 3D, klik sekali lagi untuk membeli & memasang.";
    const pjs = [
      { id: 0, label: "Paintjob #1" },
      { id: 1, label: "Paintjob #2" },
      { id: 2, label: "Paintjob #3" },
      { id: 3, label: "Reset Default" },
    ];
    for (const pj of pjs) {
      const isCurrent = state.paintjob === pj.id;
      const isArmed = state.previewPaintjob === pj.id && !isCurrent;
      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = isCurrent || isArmed ? "ki-btn ki-btn--primary ki-btn--sm" : "ki-btn ki-btn--secondary ki-btn--sm";
      btn.textContent = isCurrent ? `${pj.label} (Aktif)` : isArmed ? `Pasang ${pj.label}?` : pj.label;
      btn.disabled = isCurrent;
      btn.addEventListener("click", () => {
        if (state.previewPaintjob !== pj.id) {
          state.previewPaintjob = pj.id;
          b.emitCef("modshop:preview", "paintjob", pj.id, 0);
          showFeedback(`Preview ${pj.label} aktif. Klik lagi untuk memasang permanen.`, "info");
          renderPaint();
          return;
        }
        state.previewPaintjob = -1;
        b.emitCef("modshop:buy", "paintjob", pj.id, 0, state.wallet);
      });
      els.msPjGrid?.appendChild(btn);
    }
  }

  function renderNeon() {
    if (els.msNeonPriceTag) els.msNeonPriceTag.textContent = formatUsd(state.prices.neon);
    clearNode(els.msNeonList);

    if (!state.supportsNeon) {
      if (els.msNeonNote) els.msNeonNote.textContent = "Neon bawah hanya tersedia untuk kendaraan roda empat.";
      return;
    }
    if (els.msNeonNote) els.msNeonNote.textContent = "Klik nama neon untuk preview 3D di bawah bodi, lalu klik Pasang.";

    for (const n of MODSHOP_NEONS) {
      const isInstalled = state.neonColor === n.id;
      const row = doc.createElement("div");
      row.className = isInstalled ? "ms-item-row is-installed" : "ms-item-row";

      const info = doc.createElement("div");
      info.className = "ms-item-info";
      const nm = doc.createElement("span");
      nm.className = "ms-item-name";
      const dot = doc.createElement("span");
      dot.className = "ms-neon-dot";
      dot.style.backgroundColor = n.hex;
      nm.appendChild(dot);
      nm.appendChild(doc.createTextNode ? doc.createTextNode(n.name) : (() => { const s = doc.createElement("span"); s.textContent = n.name; return s; })());
      const meta = doc.createElement("span");
      meta.className = "ms-item-meta";
      meta.textContent = isInstalled ? "Terpasang aktif" : `${formatUsd(state.prices.neon)} · Klik preview 3D`;
      info.appendChild(nm);
      info.appendChild(meta);
      info.addEventListener("click", () => {
        b.emitCef("modshop:preview", "neon", n.id, 0);
      });

      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = isInstalled ? "ki-btn ki-btn--danger ki-btn--sm" : "ki-btn ki-btn--primary ki-btn--sm";
      btn.textContent = isInstalled ? "Lepas" : "Pasang";
      btn.addEventListener("click", () => {
        b.emitCef("modshop:buy", "neon", isInstalled ? 0 : n.id, 0, state.wallet);
      });

      row.appendChild(info);
      row.appendChild(btn);
      els.msNeonList?.appendChild(row);
    }
  }

  function renderUpgrades() {
    if (els.msEnginePriceTag) els.msEnginePriceTag.textContent = formatUsd(state.prices.engine);
    if (els.msBodyPriceTag) els.msBodyPriceTag.textContent = formatUsd(state.prices.body);
    if (els.btnBuyEngineUpg) {
      els.btnBuyEngineUpg.disabled = state.engineUpgrade > 0;
      els.btnBuyEngineUpg.textContent = state.engineUpgrade > 0
        ? "Upgrade Mesin Sudah Terpasang (1500 HP)"
        : `Pasang Upgrade Mesin (${formatUsd(state.prices.engine)})`;
    }
    if (els.btnBuyBodyUpg) {
      els.btnBuyBodyUpg.disabled = state.bodyUpgrade > 0;
      els.btnBuyBodyUpg.textContent = state.bodyUpgrade > 0
        ? "Upgrade Bodi Armor Sudah Terpasang"
        : `Pasang Upgrade Bodi (${formatUsd(state.prices.body)})`;
    }
  }

  function renderStickerControls(colorEl, fontEl, sizeEl, boldBtn, current, onChange) {
    clearNode(colorEl);
    for (const sc of STICKER_COLORS) {
      const sw = doc.createElement("button");
      sw.type = "button";
      sw.className = sc.argb === current.colorArgb ? "ms-mini-swatch is-active" : "ms-mini-swatch";
      sw.style.backgroundColor = sc.hex;
      sw.title = sc.name;
      sw.addEventListener("click", () => onChange({ colorArgb: sc.argb }));
      colorEl?.appendChild(sw);
    }

    clearNode(fontEl);
    for (const f of STICKER_FONTS) {
      const fb = doc.createElement("button");
      fb.type = "button";
      fb.className = f === current.font ? "ms-pill is-active" : "ms-pill";
      fb.textContent = f;
      fb.addEventListener("click", () => onChange({ font: f }));
      fontEl?.appendChild(fb);
    }

    clearNode(sizeEl);
    for (const sz of STICKER_FONT_SIZES) {
      const sb = doc.createElement("button");
      sb.type = "button";
      sb.className = Number(sz) === Number(current.fontSize) ? "ms-pill is-active" : "ms-pill";
      sb.textContent = `${sz}px`;
      sb.addEventListener("click", () => onChange({ fontSize: sz }));
      sizeEl?.appendChild(sb);
    }

    if (boldBtn) {
      boldBtn.classList.toggle("is-active", Boolean(current.bold));
      boldBtn.textContent = current.bold ? "Bold: ON" : "Bold: OFF";
    }
  }

  function syncEditStickerDraftFromObj(obj) {
    if (!obj || obj.type !== 2) {
      state.editStickerObjId = 0;
      return;
    }
    if (state.editStickerObjId !== obj.id) {
      state.editStickerObjId = obj.id;
      state.editStickerColorArgb = Number(obj.color ?? -1);
      state.editStickerFont = STICKER_FONTS.includes(obj.font) ? obj.font : "Arial";
      state.editStickerFontSize = Number(obj.fontSize || 32);
      state.editStickerBold = obj.bold !== false;
      if (els.inputEditStickerText) {
        els.inputEditStickerText.value = String(obj.text || "");
      }
    }
  }

  function renderInstalledEditor() {
    clearNode(els.msInstalledObjTabs);
    clearNode(els.msInstalledObjList);

    const hasObjects = state.objects.length > 0;
    els.msStepBar?.classList.toggle("hidden", !hasObjects);

    if (!hasObjects) {
      state.selectedObjId = 0;
      state.editStickerObjId = 0;
      els.msEditStickerCard?.classList.add("hidden");
      const empty = doc.createElement("div");
      empty.className = "ms-empty";
      empty.textContent = "Belum ada stiker atau aksesoris 3D terpasang. Buka sub-tab Stiker Teks atau Preset 3D untuk memasang.";
      els.msInstalledObjList?.appendChild(empty);
      return;
    }

    if (!state.objects.some((o) => o.id === state.selectedObjId)) {
      state.selectedObjId = state.objects[0].id;
    }

    for (const obj of state.objects) {
      const selBtn = doc.createElement("button");
      selBtn.type = "button";
      selBtn.className = obj.id === state.selectedObjId ? "ms-obj-sel-btn is-active" : "ms-obj-sel-btn";
      selBtn.textContent = obj.type === 2 ? `Teks: ${obj.text || "TEXT"}` : String(obj.text || `Objek #${obj.model}`);
      selBtn.addEventListener("click", () => {
        state.selectedObjId = obj.id;
        state.armedDeleteObjId = 0;
        renderInstalledEditor();
      });
      els.msInstalledObjTabs?.appendChild(selBtn);
    }

    const activeObj = state.objects.find((o) => o.id === state.selectedObjId) || state.objects[0];
    const card = renderInstalledObjectCard(doc, activeObj, {
      armedDelete: state.armedDeleteObjId === activeObj.id,
      stepKey: state.stepKey,
      onNudge: (id, axis, delta) => b.emitCef("modshop:obj_action", "nudge", Number(id), `${axis}|${delta}`),
      onToggle: (id) => b.emitCef("modshop:obj_action", "toggle", Number(id), ""),
      onReset: (id) => b.emitCef("modshop:obj_action", "reset", Number(id), ""),
      onSave: (id) => b.emitCef("modshop:obj_action", "save", Number(id), ""),
      onDelete: (id) => {
        if (state.armedDeleteObjId !== id) {
          state.armedDeleteObjId = id;
          showFeedback("Klik 'Konfirmasi?' sekali lagi untuk menghapus aksesoris ini.", "info");
          renderInstalledEditor();
          return;
        }
        state.armedDeleteObjId = 0;
        b.emitCef("modshop:obj_action", "delete", Number(id), "");
      },
    });
    els.msInstalledObjList?.appendChild(card);

    // Tampilkan editor gaya stiker langsung hanya jika item terpilih adalah Stiker Teks (type === 2)
    if (activeObj.type === 2) {
      els.msEditStickerCard?.classList.remove("hidden");
      syncEditStickerDraftFromObj(activeObj);
      renderStickerControls(
        els.msEditStickerColors,
        els.msEditStickerFonts,
        els.msEditStickerSizes,
        els.btnEditStickerBold,
        {
          colorArgb: state.editStickerColorArgb,
          font: state.editStickerFont,
          fontSize: state.editStickerFontSize,
          bold: state.editStickerBold,
        },
        (patch) => {
          if (patch.colorArgb !== undefined) state.editStickerColorArgb = patch.colorArgb;
          if (patch.font !== undefined) state.editStickerFont = patch.font;
          if (patch.fontSize !== undefined) state.editStickerFontSize = patch.fontSize;
          renderInstalledEditor();
        }
      );
    } else {
      state.editStickerObjId = 0;
      els.msEditStickerCard?.classList.add("hidden");
    }
  }

  function renderObjects() {
    if (els.msStickerPriceTag) els.msStickerPriceTag.textContent = formatUsd(state.prices.sticker);
    if (els.msObjCountBadge) els.msObjCountBadge.textContent = `${state.objects.length}/${state.maxObjects}`;
    if (els.msPresetSlotHint) els.msPresetSlotHint.textContent = `${state.objects.length} / ${state.maxObjects}`;

    renderStickerControls(
      els.msStickerColors,
      els.msStickerFonts,
      els.msStickerSizes,
      els.btnStickerBold,
      {
        colorArgb: state.stickerColorArgb,
        font: state.stickerFont,
        fontSize: state.stickerFontSize,
        bold: state.stickerBold,
      },
      (patch) => {
        if (patch.colorArgb !== undefined) state.stickerColorArgb = patch.colorArgb;
        if (patch.font !== undefined) state.stickerFont = patch.font;
        if (patch.fontSize !== undefined) state.stickerFontSize = patch.fontSize;
        renderObjects();
      }
    );

    clearNode(els.msAccPresetsList);
    for (const acc of MODSHOP_ACC_PRESETS) {
      const price = discountPrice(acc.price);
      const row = doc.createElement("div");
      row.className = "ms-item-row";

      const info = doc.createElement("div");
      info.className = "ms-item-info";
      const nm = doc.createElement("span");
      nm.className = "ms-item-name";
      nm.textContent = acc.name;
      const meta = doc.createElement("span");
      meta.className = "ms-item-meta";
      meta.textContent = `${acc.tag} · ${formatUsd(price)}`;
      info.appendChild(nm);
      info.appendChild(meta);

      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = "ki-btn ki-btn--primary ki-btn--sm";
      btn.textContent = "Pasang";
      btn.disabled = state.objects.length >= state.maxObjects;
      btn.addEventListener("click", () => {
        b.emitCef("modshop:obj_action", "add_acc", acc.idx, `0|${state.wallet}`);
      });

      row.appendChild(info);
      row.appendChild(btn);
      els.msAccPresetsList?.appendChild(row);
    }

    renderInstalledEditor();
  }

  function renderAll() {
    if (els.msVehTitle) els.msVehTitle.textContent = `${state.name} (#${state.model})`;
    if (els.msPlateBadge) els.msPlateBadge.textContent = `PLAT ${state.plate}`;
    els.msDiscountBadge?.classList.toggle("hidden", !state.isMech);
    if (els.msCashVal) els.msCashVal.textContent = formatUsd(state.cash);
    if (els.msBankVal) els.msBankVal.textContent = formatUsd(state.bank);
    renderComponents();
    renderPaint();
    renderNeon();
    renderUpgrades();
    renderObjects();
  }

  function applyState(raw) {
    let d = raw;
    if (typeof raw === "string") {
      try { d = JSON.parse(raw); } catch { return; }
    }
    if (!d || typeof d !== "object") return;
    state.vehDbId = Number(d.vehDbId || 0);
    state.model = Number(d.model || 560);
    state.name = String(d.name || "Kendaraan");
    state.plate = String(d.plate || "-");
    state.cash = Number(d.cash || 0);
    state.bank = Number(d.bank || 0);
    state.isMech = Boolean(d.isMech);
    state.discountPct = Number(d.discountPct || 0);
    state.color1 = Number(d.color1 ?? 1);
    state.color2 = Number(d.color2 ?? 1);
    state.paintjob = Number(d.paintjob ?? 3);
    state.previewPaintjob = -1;
    state.supportsPaintjob = Boolean(d.supportsPaintjob);
    state.neonColor = Number(d.neonColor || 0);
    state.supportsNeon = d.supportsNeon !== false;
    state.engineUpgrade = Number(d.engineUpgrade || 0);
    state.bodyUpgrade = Number(d.bodyUpgrade || 0);
    state.maxObjects = Number(d.maxObjects || 6);
    if (d.prices && typeof d.prices === "object") {
      state.prices = { ...state.prices, ...d.prices };
    }
    renderAll();
  }

  function applyComponents(raw) {
    let list = raw;
    if (typeof raw === "string") {
      try { list = JSON.parse(raw); } catch { return; }
    }
    if (Array.isArray(list)) {
      state.components = list;
      renderComponents();
    }
  }

  function applyObjects(raw) {
    let list = raw;
    if (typeof raw === "string") {
      try { list = JSON.parse(raw); } catch { return; }
    }
    if (Array.isArray(list)) {
      state.objects = list;
      state.armedDeleteObjId = 0;
      renderObjects();
    }
  }

  function selectObjectForEdit(objId) {
    const id = Number(objId || 0);
    if (id <= 0) return;
    state.selectedObjId = id;
    state.editStickerObjId = 0; // force draft sync dari objek baru
    setTab("objects");
    setObjSubTab("installed");
    renderInstalledEditor();
  }

  // Event Wiring
  els.btnCloseModshop?.addEventListener("click", () => b.emitCef("modshop:close"));
  els.btnMsWalletCash?.addEventListener("click", () => setWallet("cash"));
  els.btnMsWalletBank?.addEventListener("click", () => setWallet("bank"));
  els.msTabComp?.addEventListener("click", () => setTab("comp"));
  els.msTabPaint?.addEventListener("click", () => setTab("paint"));
  els.msTabNeon?.addEventListener("click", () => setTab("neon"));
  els.msTabUpg?.addEventListener("click", () => setTab("upgrade"));
  els.msTabObj?.addEventListener("click", () => setTab("objects"));

  els.msObjSubTabInstalled?.addEventListener("click", () => setObjSubTab("installed"));
  els.msObjSubTabSticker?.addEventListener("click", () => setObjSubTab("sticker"));
  els.msObjSubTabPresets?.addEventListener("click", () => setObjSubTab("presets"));

  els.btnStepFine?.addEventListener("click", () => setStepKey("fine"));
  els.btnStepMed?.addEventListener("click", () => setStepKey("medium"));
  els.btnStepFast?.addEventListener("click", () => setStepKey("fast"));

  els.btnStickerBold?.addEventListener("click", () => {
    state.stickerBold = !state.stickerBold;
    renderObjects();
  });

  els.btnEditStickerBold?.addEventListener("click", () => {
    state.editStickerBold = !state.editStickerBold;
    renderInstalledEditor();
  });

  els.btnMsRevertPreview?.addEventListener("click", () => {
    state.previewCompId = 0;
    state.previewPaintjob = -1;
    b.emitCef("modshop:preview", "revert", 0, 0);
    showFeedback("Preview sementara dikembalikan ke tampilan tersimpan.", "info");
    renderComponents();
    renderPaint();
  });

  els.btnColorSlot1?.addEventListener("click", () => { state.colorSlot = 1; renderPaint(); });
  els.btnColorSlot2?.addEventListener("click", () => { state.colorSlot = 2; renderPaint(); });
  els.inputColorId?.addEventListener("change", () => {
    const val = Math.max(0, Math.min(255, Math.trunc(Number(els.inputColorId.value) || 0)));
    if (state.colorSlot === 1) state.color1 = val;
    else state.color2 = val;
    b.emitCef("modshop:preview", "color", Number(state.color1), Number(state.color2));
    renderPaint();
  });
  els.btnBuyColor?.addEventListener("click", () => {
    b.emitCef("modshop:buy", "color", Number(state.color1), Number(state.color2), state.wallet);
  });

  els.btnBuyEngineUpg?.addEventListener("click", () => {
    b.emitCef("modshop:buy", "engine_upg", 1, 0, state.wallet);
  });
  els.btnBuyBodyUpg?.addEventListener("click", () => {
    b.emitCef("modshop:buy", "body_upg", 1, 0, state.wallet);
  });

  els.btnBuySticker?.addEventListener("click", () => {
    const chk = validateStickerText(els.inputStickerText?.value);
    if (!chk.ok) {
      showFeedback(chk.reason, "error");
      return;
    }
    const boldNum = state.stickerBold ? 1 : 0;
    b.emitCef(
      "modshop:obj_action",
      "add_sticker",
      0,
      `${chk.value}|${state.stickerColorArgb}|${state.stickerFontSize}|${state.wallet}|${state.stickerFont}|${boldNum}`
    );
    if (els.inputStickerText) els.inputStickerText.value = "";
  });

  els.btnSaveEditSticker?.addEventListener("click", () => {
    if (!state.selectedObjId) return;
    const chk = validateStickerText(els.inputEditStickerText?.value);
    if (!chk.ok) {
      showFeedback(chk.reason, "error");
      return;
    }
    const boldNum = state.editStickerBold ? 1 : 0;
    b.emitCef(
      "modshop:obj_action",
      "edit_sticker",
      Number(state.selectedObjId),
      `${chk.value}|${state.editStickerColorArgb}|${state.editStickerFont}|${state.editStickerFontSize}|${boldNum}`
    );
  });

  bindOrbit(doc.getElementById("orbitViewport"), dir => b.emitCef("modshop:camera", dir));
  const camBtns = doc.querySelectorAll ? doc.querySelectorAll("button[data-cam]") : [];
  for (const cb of camBtns) {
    cb.addEventListener("click", () => {
      const dir = cb.getAttribute("data-cam") || "right";
      b.emitCef("modshop:camera", dir);
    });
  }

  doc.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      if (ev.preventDefault) ev.preventDefault();
      b.emitCef("modshop:close");
    }
  });

  b.onCef("modshop:state", applyState);
  b.onCef("modshop:components", applyComponents);
  b.onCef("modshop:objects", applyObjects);
  b.onCef("modshop:select_obj", selectObjectForEdit);
  b.onCef("modshop:feedback", (ok, msg) => {
    const isOk = ok === true || ok === 1 || ok === "1" || ok === "true";
    showFeedback(msg, isOk ? "success" : "error");
  });

  if (b.isCefRuntime()) {
    b.emitCef("modshop:ui_ready");
  } else {
    els.mockBanner?.classList.remove("hidden");
    applyState({
      vehDbId: 7, model: 560, name: "Sultan", plate: "KI 2026 RP",
      cash: 12000, bank: 85000, isMech: true, discountPct: 30,
      color1: 79, color2: 1, paintjob: 3, supportsPaintjob: true,
      neonColor: 2, supportsNeon: true, engineUpgrade: 0, bodyUpgrade: 1, maxObjects: 6,
      prices: { color: 280, paintjob: 840, neon: 1750, engine: 7000, body: 5250, sticker: 1750 },
    });
    applyComponents([
      { cat: "Spoiler", slot: 0, id: 1138, name: "Spoiler Alien", price: 1050, installed: true },
      { cat: "Spoiler", slot: 0, id: 1139, name: "Spoiler X-Flow", price: 1050, installed: false },
      { cat: "Velg", slot: 15, id: 1082, name: "Velg Import", price: 1260, installed: false },
      { cat: "Nitro", slot: 1, id: 1010, name: "Nitro 10x Boost", price: 2240, installed: false },
    ]);
    applyObjects([
      {
        id: 11, model: 18661, type: 2, visible: true, color: -1,
        x: 1.05, y: 0.0, z: 0.08, rx: 0, ry: 0, rz: 0,
        text: "KOTA IMPIAN", font: "Impact", fontSize: 32, bold: true,
      },
    ]);
  }

  return { state, applyState, applyComponents, applyObjects, setTab, setObjSubTab, setStepKey, setWallet, selectObjectForEdit };
}

if (typeof document !== "undefined" && document.getElementById("msVehTitle")) {
  initModshopPage();
}

export function bindOrbit(view, send) {
  if (!view) return;
  const win = view.ownerDocument?.defaultView || view;
  let last, mask, pan, dx = 0, dy = 0, zoom = 0, timer;
  function flush() {
    clearTimeout(timer);
    timer = null;
    if (dx || dy || zoom) send([pan ? 'pan' : 'drag', Math.round(dx), Math.round(dy), zoom].join('|'));
    dx = dy = zoom = 0;
  }
  function queue() {
    timer ??= setTimeout(flush, 20);
  }
  view.addEventListener('contextmenu', e => e.preventDefault());
  view.addEventListener('mousedown', e => {
    if (![0, 1, 2].includes(e.button)) return;
    e.preventDefault?.();
    flush();
    mask = [1, 4, 2][e.button];
    pan = e.button !== 0 || e.shiftKey;
    last = e;
  });
  win.addEventListener('mousemove', e => {
    if (!(e.buttons & mask)) last = null;
    if (!last) return;
    dx += e.clientX - last.clientX;
    dy += e.clientY - last.clientY;
    last = e;
    queue();
  });
  for (const event of ['mouseup', 'blur', 'mouseleave']) {
    win.addEventListener(event, () => { last = null; });
  }
  view.addEventListener('wheel', e => {
    e.preventDefault();
    zoom += Math.sign(e.deltaY);
    queue();
  }, { passive: false });
}
