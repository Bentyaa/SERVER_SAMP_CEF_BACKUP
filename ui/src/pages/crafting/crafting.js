/**
 * Meja Kerja Crafting CEF (BROWSER_ID_CRAFTING = 1026) — Kota Impian Roleplay
 * - Mendukung pemisahan ketat Meja Bengkel Legal ("mechanic") vs Meja Rakitan Ilegal ("illegal").
 * - 0 innerHTML / insertAdjacentHTML, 0 window.confirm, 0 <select>, pure DOM.
 */
import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";

export const CRAFT_CATEGORIES = Object.freeze({
  all: "Semua Resep",
  mechanic: "Otomotif & Bengkel",
  utility: "Utilitas Legal",
  armor: "Armor & Masker",
  criminal: "Peralatan Kriminal",
  ammo: "Amunisi & Magasin",
});

export const CRAFT_BENCH_CATEGORIES = Object.freeze({
  mechanic: Object.freeze([
    { key: "all", label: "Semua" },
    { key: "mechanic", label: "Otomotif & Bengkel" },
    { key: "utility", label: "Utilitas Legal" },
  ]),
  illegal: Object.freeze([
    { key: "all", label: "Semua" },
    { key: "armor", label: "Armor & Masker" },
    { key: "criminal", label: "Peralatan Kriminal" },
    { key: "ammo", label: "Amunisi & Magasin" },
  ]),
});

export function getCategoriesForBench(benchType) {
  return benchType === "illegal" ? CRAFT_BENCH_CATEGORIES.illegal : CRAFT_BENCH_CATEGORIES.mechanic;
}

export function formatWeightKg(grams) {
  const kg = (Number(grams) || 0) / 1000;
  return `${kg.toFixed(2).replace(".", ",")} kg`;
}

export function filterRecipes(recipes, { category = "all", search = "" } = {}) {
  const list = Array.isArray(recipes) ? recipes : [];
  const cat = String(category || "all").toLowerCase();
  const q = String(search || "").trim().toLowerCase();
  return list.filter((r) => {
    if (cat !== "all" && String(r.cat || "").toLowerCase() !== cat) return false;
    if (q) {
      const ingNames = Array.isArray(r.ingredients) ? r.ingredients.map((i) => i.name || "").join(" ") : "";
      const hay = `${r.name || ""} ${r.desc || ""} ${ingNames}`.toLowerCase();
      if (!hay.includes(q)) return false;
    }
    return true;
  });
}

export function renderRecipeCardElement(doc, recipe, selected = false) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = selected ? "cr-recipe-card is-selected" : "cr-recipe-card";
  btn.setAttribute("data-recipe-id", String(recipe.id));

  const top = doc.createElement("div");
  top.className = "cr-recipe-card__top";

  const nm = doc.createElement("span");
  nm.className = "cr-recipe-card__name";
  nm.textContent = String(recipe.name || "Item");

  const badge = doc.createElement("span");
  badge.className = recipe.canCraft ? "cr-badge cr-badge--ready" : "cr-badge cr-badge--missing";
  badge.textContent = recipe.canCraft ? "SIAP RAKIT" : "BAHAN KURANG";

  top.appendChild(nm);
  top.appendChild(badge);

  const sub = doc.createElement("div");
  sub.className = "cr-recipe-card__sub";
  const sec = Math.max(1, Math.round((Number(recipe.durationMs) || 5000) / 1000));
  const catLbl = CRAFT_CATEGORIES[recipe.cat] || String(recipe.cat || "Umum");
  sub.textContent = `${catLbl} · Durasi ${sec} detik · Hasil x${recipe.qty || 1}`;

  btn.appendChild(top);
  btn.appendChild(sub);
  return btn;
}

export function renderIngredientRowElement(doc, ing) {
  const have = Number(ing.have || 0);
  const req = Number(ing.req || 1);
  const ok = have >= req;

  const row = doc.createElement("div");
  row.className = ok ? "cr-ing-row is-ok" : "cr-ing-row is-lack";

  const nameEl = doc.createElement("span");
  nameEl.textContent = String(ing.name || `Item #${ing.itemId}`);

  const cntEl = doc.createElement("span");
  cntEl.className = ok ? "cr-ing-count is-ok" : "cr-ing-count is-lack";
  cntEl.textContent = `${have} / ${req}`;

  row.appendChild(nameEl);
  row.appendChild(cntEl);
  return row;
}

export function initCraftingPage({ doc = document, bridge = { emitCef, onCef, isCefRuntime } } = {}) {
  const el = (id) => doc.getElementById(id);
  const els = {
    mockBanner: el("mockBanner"),
    header: el("crHeader"),
    benchBadge: el("crBenchBadge"),
    title: el("crTitle"),
    subtitle: el("crSubtitle"),
    bagBadge: el("crBagBadge"),
    btnClose: el("btnCloseCraft"),
    feedback: el("crFeedback"),
    catChips: el("crCatChips"),
    searchInput: el("crSearchInput"),
    recipeList: el("crRecipeList"),
    detailCat: el("crDetailCat"),
    detailTime: el("crDetailTime"),
    detailName: el("crDetailName"),
    detailDesc: el("crDetailDesc"),
    detailQty: el("crDetailQty"),
    detailWeight: el("crDetailWeight"),
    detailStack: el("crDetailStack"),
    ingList: el("crIngList"),
    statusHint: el("crStatusHint"),
    btnStartCraft: el("btnStartCraft"),
  };

  const state = {
    benchType: "mechanic",
    benchBadge: "MEJA BENGKEL · LEGAL",
    benchName: "Meja Kerja Bengkel Kota",
    benchTitle: "MEJA KERJA BENGKEL — KHUSUS PERALATAN MEKANIK",
    benchSub: "Khusus perakitan perkakas otomotif, komponen bengkel, jerigen, & utilitas legal warga.",
    weightGram: 0,
    maxWeightGram: 20000,
    usedSlots: 0,
    maxSlots: 20,
    category: "all",
    search: "",
    selectedId: null,
    recipes: [],
  };

  function clearNode(node) {
    if (!node) return;
    node.textContent = "";
  }

  function showFeedback(text, tone = "info") {
    if (!els.feedback) return;
    els.feedback.textContent = String(text || "");
    els.feedback.classList.remove("hidden", "is-success", "is-error");
    if (tone === "success") els.feedback.classList.add("is-success");
    if (tone === "error") els.feedback.classList.add("is-error");
  }

  function renderCategoryChips() {
    if (!els.catChips) return;
    const cats = getCategoriesForBench(state.benchType);
    if (!cats.some((c) => c.key === state.category)) {
      state.category = "all";
    }
    clearNode(els.catChips);
    for (const c of cats) {
      const chip = doc.createElement("button");
      chip.type = "button";
      chip.className = c.key === state.category ? "cr-chip is-active" : "cr-chip";
      chip.setAttribute("data-cat", c.key);
      chip.textContent = c.label;
      chip.addEventListener("click", () => {
        state.category = c.key;
        renderCategoryChips();
        renderList();
      });
      els.catChips.appendChild(chip);
    }
  }

  function renderHeader() {
    const isIllegal = state.benchType === "illegal";
    els.header?.classList.toggle("is-illegal", isIllegal);
    if (els.benchBadge) {
      els.benchBadge.textContent = String(state.benchBadge || (isIllegal ? "MEJA RAKITAN · ILEGAL" : "MEJA BENGKEL · LEGAL"));
      els.benchBadge.classList.toggle("cr-badge--gold", !isIllegal);
      els.benchBadge.classList.toggle("cr-badge--illegal", isIllegal);
    }
    if (els.title) {
      els.title.textContent = String(state.benchTitle || state.benchName || "MEJA KERJA CRAFTING").toUpperCase();
    }
    if (els.subtitle) {
      els.subtitle.textContent = String(state.benchSub || "Pilih resep yang tersedia di meja ini.");
    }
    if (els.bagBadge) {
      els.bagBadge.textContent = `TAS: ${state.usedSlots}/${state.maxSlots} SLOT · ${formatWeightKg(state.weightGram)} / ${formatWeightKg(state.maxWeightGram)}`;
    }
  }

  function renderDetail() {
    clearNode(els.ingList);
    const rec = state.recipes.find((r) => r.id === state.selectedId) || null;
    if (!rec) {
      if (els.detailCat) els.detailCat.textContent = "RESEP";
      if (els.detailTime) els.detailTime.textContent = "0 DETIK";
      if (els.detailName) els.detailName.textContent = "Pilih Resep Crafting";
      if (els.detailDesc) els.detailDesc.textContent = "Pilih salah satu resep di daftar kiri untuk melihat rincian bahan.";
      if (els.detailQty) els.detailQty.textContent = "-";
      if (els.detailWeight) els.detailWeight.textContent = "-";
      if (els.detailStack) els.detailStack.textContent = "-";
      if (els.statusHint) els.statusHint.textContent = "Belum ada resep dipilih.";
      if (els.btnStartCraft) {
        els.btnStartCraft.disabled = true;
        els.btnStartCraft.textContent = "Rakit Sekarang";
      }
      return;
    }

    const sec = Math.max(1, Math.round((Number(rec.durationMs) || 5000) / 1000));
    if (els.detailCat) els.detailCat.textContent = (CRAFT_CATEGORIES[rec.cat] || rec.cat || "RESEP").toUpperCase();
    if (els.detailTime) els.detailTime.textContent = `${sec} DETIK`;
    if (els.detailName) els.detailName.textContent = String(rec.name || "Item");
    if (els.detailDesc) els.detailDesc.textContent = String(rec.desc || "");
    if (els.detailQty) els.detailQty.textContent = `x${rec.qty || 1}`;
    if (els.detailWeight) els.detailWeight.textContent = formatWeightKg(rec.outWeight);
    if (els.detailStack) els.detailStack.textContent = `${rec.maxStack || 1} / slot`;

    const ings = Array.isArray(rec.ingredients) ? rec.ingredients : [];
    let hasAllIngs = true;
    for (const ing of ings) {
      if (Number(ing.have || 0) < Number(ing.req || 1)) hasAllIngs = false;
      els.ingList?.appendChild(renderIngredientRowElement(doc, ing));
    }

    const weightOk = rec.weightOk !== false;
    const canCraft = Boolean(rec.canCraft) && hasAllIngs && weightOk;
    if (els.statusHint) {
      if (!hasAllIngs) els.statusHint.textContent = "Bahan di tas Anda belum mencukupi untuk resep ini.";
      else if (!weightOk) els.statusHint.textContent = "Kapasitas berat tas (20,00 kg) akan terlampaui.";
      else els.statusHint.textContent = `Semua bahan tersedia! Klik Rakit untuk memulai (${sec} detik).`;
    }
    if (els.btnStartCraft) {
      els.btnStartCraft.disabled = !canCraft;
      els.btnStartCraft.textContent = canCraft
        ? `Rakit ${rec.name} (${sec}d)`
        : !hasAllIngs
          ? "Bahan Tidak Cukup"
          : "Tas Melebihi Batas Berat";
    }
  }

  function renderList() {
    renderHeader();
    clearNode(els.recipeList);
    const allowedKeys = new Set(getCategoriesForBench(state.benchType).map((c) => c.key));
    const scopedRecipes = state.recipes.filter((r) => allowedKeys.has(String(r.cat || "").toLowerCase()));
    const filtered = filterRecipes(scopedRecipes, { category: state.category, search: state.search });
    if (filtered.length === 0) {
      state.selectedId = null;
      const empty = doc.createElement("div");
      empty.className = "cr-empty";
      empty.textContent = "Tidak ada resep yang cocok dengan filter atau kata kunci pada meja ini.";
      els.recipeList?.appendChild(empty);
      renderDetail();
      return;
    }

    if (!filtered.some((r) => r.id === state.selectedId)) {
      state.selectedId = filtered[0].id;
    }
    for (const rec of filtered) {
      const card = renderRecipeCardElement(doc, rec, rec.id === state.selectedId);
      card.addEventListener("click", () => {
        state.selectedId = rec.id;
        renderList();
      });
      els.recipeList?.appendChild(card);
    }
    renderDetail();
  }

  els.btnClose?.addEventListener("click", () => bridge.emitCef("craft:close"));

  els.searchInput?.addEventListener("input", () => {
    state.search = els.searchInput.value || "";
    renderList();
  });

  els.btnStartCraft?.addEventListener("click", () => {
    if (!state.selectedId) return;
    showFeedback("Memulai proses perakitan...", "info");
    bridge.emitCef("craft:start", Number(state.selectedId));
  });

  doc.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") bridge.emitCef("craft:close");
  });

  bridge.onCef("craft:state", (raw) => {
    try {
      const data = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (!data || typeof data !== "object") return;
      const nextType = data.benchType === "illegal" ? "illegal" : "mechanic";
      if (nextType !== state.benchType) {
        state.category = "all";
        state.selectedId = null;
      }
      state.benchType = nextType;
      state.benchBadge = String(data.benchBadge || (nextType === "illegal" ? "MEJA RAKITAN · ILEGAL" : "MEJA BENGKEL · LEGAL"));
      state.benchName = String(data.benchName || "Meja Crafting");
      state.benchTitle = String(data.benchTitle || state.benchName);
      state.benchSub = String(data.benchSub || "");
      state.weightGram = Number(data.weightGram || 0);
      state.maxWeightGram = Number(data.maxWeightGram || 20000);
      state.usedSlots = Number(data.usedSlots || 0);
      state.maxSlots = Number(data.maxSlots || 20);
      renderCategoryChips();
      renderList();
    } catch {
      // ignore
    }
  });

  bridge.onCef("craft:recipes_chunk", (isFirst, isLast, raw) => {
    try {
      const items = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (!Array.isArray(items)) return;
      const first = isFirst === true || isFirst === 1 || isFirst === "1";
      const last = isLast === true || isLast === 1 || isLast === "1";
      if (first) state.recipes = [];
      for (const it of items) {
        if (it && typeof it === "object") state.recipes.push(it);
      }
      if (last || state.recipes.length > 0) renderList();
    } catch {
      // ignore
    }
  });

  bridge.onCef("craft:feedback", (ok, msg) => {
    const isOk = ok === true || ok === 1 || ok === "1" || ok === "true";
    showFeedback(String(msg || ""), isOk ? "success" : "error");
  });

  if (bridge.isCefRuntime()) {
    bridge.emitCef("craft:ui_ready");
  } else {
    els.mockBanner?.classList.remove("hidden");
    state.benchType = "mechanic";
    state.weightGram = 4200;
    state.usedSlots = 6;
    state.recipes = [
      {
        id: 10,
        cat: "mechanic",
        outItemId: 8,
        name: "Kotak Perkakas",
        qty: 1,
        durationMs: 6000,
        outWeight: 1500,
        maxStack: 3,
        desc: "Kotak perkakas perbaikan darurat kendaraan di jalan.",
        canCraft: true,
        weightOk: true,
        ingredients: [
          { itemId: 11, name: "Besi Olahan", req: 4, have: 6 },
          { itemId: 85, name: "Logam Tembaga", req: 3, have: 5 },
          { itemId: 21, name: "Komponen Bengkel", req: 5, have: 8 },
        ],
      },
      {
        id: 15,
        cat: "utility",
        outItemId: 101,
        name: "Radio HT",
        qty: 1,
        durationMs: 6000,
        outWeight: 300,
        maxStack: 2,
        desc: "Walkie-talkie frekuensi komunikasi jarak jauh resmi.",
        canCraft: false,
        weightOk: true,
        ingredients: [
          { itemId: 82, name: "Plastik Daur Ulang", req: 3, have: 1 },
          { itemId: 85, name: "Logam Tembaga", req: 4, have: 2 },
        ],
      },
    ];
    renderCategoryChips();
    renderList();
  }

  return { state, renderList, renderCategoryChips };
}

if (typeof document !== "undefined" && document.getElementById("crTitle")) {
  initCraftingPage();
}
