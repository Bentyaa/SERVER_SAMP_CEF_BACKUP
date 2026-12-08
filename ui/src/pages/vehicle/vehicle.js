/**
 * Panel Kendaraan Terpadu CEF — Kota Impian Roleplay (Tema 3D Glass Opsi A)
 * 0 innerHTML (seluruh elemen dinamis dibangun via createElement + textContent),
 * 0 <select> native, ESC menutup modal bersih melalui cef:escape_menu.
 */
import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";

export const VEHICLE_COLOR_PRESETS = Object.freeze([
  { id: 1, name: "Putih Mutiara", hex: "#f5f5f5" },
  { id: 0, name: "Hitam Metalik", hex: "#141414" },
  { id: 3, name: "Merah Crimson", hex: "#b91c1c" },
  { id: 79, name: "Biru Navy", hex: "#1d4ed8" },
  { id: 6, name: "Emas Klasik", hex: "#eab308" },
  { id: 8, name: "Perak Titanium", hex: "#94a3b8" },
  { id: 16, name: "Hijau Zamrud", hex: "#15803d" },
  { id: 2, name: "Biru Langit", hex: "#0284c7" },
  { id: 5, name: "Ungu Royal", hex: "#7e22ce" },
  { id: 158, name: "Oranye Sport", hex: "#ea580c" },
]);

export const RENTAL_OPTIONS = Object.freeze([
  { model: 481, name: "BMX", desc: "Sepeda lincah hemat tanpa bahan bakar.", price: 400, tag: "SEPEDA" },
  { model: 462, name: "Faggio", desc: "Skuter kota irit BBM untuk mobilitas cepat.", price: 1000, tag: "MOTOR" },
  { model: 586, name: "Wayfarer", desc: "Motor touring nyaman untuk perjalanan jauh.", price: 1500, tag: "MOTOR" },
]);

export const CATEGORY_LABELS = Object.freeze({
  motor: "Motor & Sepeda",
  truk: "Truk & Van",
  suv: "SUV & Wagon",
  classic: "Classic & Lowrider",
  compact: "2 Pintu & Compact",
  luxury: "4 Pintu & Luxury",
});

export function formatUsd(amount) {
  const n = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(n).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return n < 0 ? `-$${abs}` : `$${abs}`;
}

export function filterCatalog(catalog, { category = "all", search = "" } = {}) {
  const list = Array.isArray(catalog) ? catalog : [];
  const cat = String(category || "all").toLowerCase();
  const q = String(search || "").trim().toLowerCase();
  return list.filter((item) => {
    if (cat !== "all" && String(item.cat || "").toLowerCase() !== cat) {
      return false;
    }
    if (q) {
      const hay = `${item.name || ""} ${item.model || ""} ${item.cat || ""}`.toLowerCase();
      if (!hay.includes(q)) return false;
    }
    return true;
  });
}

export function renderCatalogCardElement(doc, item, selected = false) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = selected ? "veh-card is-selected" : "veh-card";
  btn.setAttribute("data-item-id", String(item.id));

  const top = doc.createElement("div");
  top.className = "veh-card-top";

  const titleWrap = doc.createElement("div");
  const nameEl = doc.createElement("div");
  nameEl.className = "veh-card-name";
  nameEl.textContent = String(item.name || "Kendaraan");
  const subEl = doc.createElement("div");
  subEl.className = "veh-card-sub";
  subEl.textContent = `Model #${item.model} · Bagasi ${item.trunkSlots || 0} slot`;
  titleWrap.appendChild(nameEl);
  titleWrap.appendChild(subEl);

  const tag = doc.createElement("span");
  tag.className = "veh-tag";
  tag.textContent = CATEGORY_LABELS[item.cat] || String(item.cat || "Umum");

  top.appendChild(titleWrap);
  top.appendChild(tag);

  const foot = doc.createElement("div");
  foot.className = "veh-card-footer";
  const capEl = doc.createElement("span");
  capEl.textContent = item.trunkKg > 0 ? `Maks ${item.trunkKg} kg` : "Tanpa bagasi";
  const priceEl = doc.createElement("strong");
  priceEl.className = "veh-card-price";
  priceEl.textContent = formatUsd(item.price);
  foot.appendChild(capEl);
  foot.appendChild(priceEl);

  btn.appendChild(top);
  btn.appendChild(foot);
  return btn;
}

export function renderOwnedCardElement(doc, veh, selected = false) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = selected ? "veh-card is-selected" : "veh-card";
  btn.setAttribute("data-veh-id", String(veh.id));

  const top = doc.createElement("div");
  top.className = "veh-card-top";

  const titleWrap = doc.createElement("div");
  const nameEl = doc.createElement("div");
  nameEl.className = "veh-card-name";
  nameEl.textContent = String(veh.name || "Kendaraan");
  const subEl = doc.createElement("div");
  subEl.className = "veh-card-sub";
  subEl.textContent = `Plat ${veh.plate || "-"} · ${veh.location || "-"}`;
  titleWrap.appendChild(nameEl);
  titleWrap.appendChild(subEl);

  const tag = doc.createElement("span");
  const st = String(veh.status || "garage");
  tag.className =
    st === "active"
      ? "veh-tag veh-tag--active"
      : st === "insurance" || st === "impound"
        ? "veh-tag veh-tag--insurance"
        : "veh-tag veh-tag--garage";
  tag.textContent = st === "active" ? "Aktif" : st === "impound" ? "Impound" : st === "insurance" ? "Asuransi" : "Garasi";

  top.appendChild(titleWrap);
  top.appendChild(tag);

  const foot = doc.createElement("div");
  foot.className = "veh-card-footer";
  const fuelEl = doc.createElement("span");
  fuelEl.textContent = `BBM ${veh.fuel ?? 100}% · Mesin ${veh.hpPct ?? 100}%`;
  const lockEl = doc.createElement("span");
  lockEl.textContent = veh.locked ? "Terkunci" : "Terbuka";
  foot.appendChild(fuelEl);
  foot.appendChild(lockEl);

  btn.appendChild(top);
  btn.appendChild(foot);
  return btn;
}

function bootVehicleApp() {
  if (typeof document === "undefined") return;
  const appRoot = document.getElementById("vehApp");
  if (!appRoot) return;

  const els = {
    mockBanner: document.getElementById("mockBanner"),
    vehTitle: document.getElementById("vehTitle"),
    vehSubtitle: document.getElementById("vehSubtitle"),
    vehCashValue: document.getElementById("vehCashValue"),
    vehBankValue: document.getElementById("vehBankValue"),
    vehSlotBadge: document.getElementById("vehSlotBadge"),
    vehCloseBtn: document.getElementById("vehCloseBtn"),
    showroomTabRow: document.getElementById("showroomTabRow"),
    srTabBuyBtn: document.getElementById("srTabBuyBtn"),
    srTabSellBtn: document.getElementById("srTabSellBtn"),
    showroomCatRow: document.getElementById("showroomCatRow"),
    walletSwitchWrap: document.getElementById("walletSwitchWrap"),
    walletCashBtn: document.getElementById("walletCashBtn"),
    walletBankBtn: document.getElementById("walletBankBtn"),
    vehSearchRow: document.getElementById("vehSearchRow"),
    vehSearchInput: document.getElementById("vehSearchInput"),
    vehFeedback: document.getElementById("vehFeedback"),
    vehGrid: document.getElementById("vehGrid"),
    inspHeading: document.getElementById("inspHeading"),
    inspBadge: document.getElementById("inspBadge"),
    inspName: document.getElementById("inspName"),
    inspDesc: document.getElementById("inspDesc"),
    inspStats: document.getElementById("inspStats"),
    colorPickerBlock: document.getElementById("colorPickerBlock"),
    colorSwatchRow: document.getElementById("colorSwatchRow"),
    inspPriceBox: document.getElementById("inspPriceBox"),
    inspPriceLabel: document.getElementById("inspPriceLabel"),
    inspPriceValue: document.getElementById("inspPriceValue"),
    inspActions: document.getElementById("inspActions"),
    inspHint: document.getElementById("inspHint"),
  };

  const state = {
    mode: "myv",
    title: "KENDARAAN KOTA IMPIAN",
    subtitle: "",
    cash: 0,
    bank: 0,
    ownedCount: 0,
    maxOwned: 5,
    nearShowroom: false,
    hasRental: false,
    rentalSecLeft: 0,
    claimFee: 700,
    owned: [],
    catalog: [],
    sellOffer: null,
    showroomTab: "buy",
    category: "all",
    search: "",
    wallet: "cash",
    selectedColor: 1,
    selectedId: null,
  };

  function clearNode(node) {
    while (node.firstChild) node.removeChild(node.firstChild);
  }

  function showFeedback(text, tone = "info") {
    els.vehFeedback.textContent = String(text || "");
    els.vehFeedback.classList.remove("hidden", "is-success", "is-error");
    if (tone === "success") els.vehFeedback.classList.add("is-success");
    if (tone === "error") els.vehFeedback.classList.add("is-error");
  }

  function addStatRow(key, val) {
    const row = document.createElement("div");
    row.className = "insp-row";
    const kEl = document.createElement("span");
    kEl.className = "insp-key";
    kEl.textContent = key;
    const vEl = document.createElement("strong");
    vEl.className = "insp-val";
    vEl.textContent = val;
    row.appendChild(kEl);
    row.appendChild(vEl);
    els.inspStats.appendChild(row);
  }

  function makeBtn(label, variant, onClick, disabled = false) {
    const btn = document.createElement("button");
    btn.type = "button";
    btn.className = `ki-btn ki-btn--${variant}`;
    btn.textContent = label;
    btn.disabled = disabled;
    btn.addEventListener("click", onClick);
    return btn;
  }

  function renderColorSwatches() {
    clearNode(els.colorSwatchRow);
    for (const preset of VEHICLE_COLOR_PRESETS) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = preset.id === state.selectedColor ? "color-swatch is-active" : "color-swatch";
      btn.style.backgroundColor = preset.hex;
      btn.title = `${preset.name} (#${preset.id})`;
      btn.setAttribute("aria-label", preset.name);
      btn.addEventListener("click", () => {
        state.selectedColor = preset.id;
        renderColorSwatches();
      });
      els.colorSwatchRow.appendChild(btn);
    }
  }

  function renderInspector() {
    clearNode(els.inspStats);
    clearNode(els.inspActions);
    els.colorPickerBlock.classList.add("hidden");
    els.inspPriceBox.classList.add("hidden");

    if (state.mode === "sell_offer") {
      els.inspHeading.textContent = "KONFIRMASI BELI P2P";
      const offer = state.sellOffer;
      if (!offer) {
        els.inspBadge.textContent = "PENAWARAN";
        els.inspName.textContent = "Tidak Ada Penawaran";
        els.inspDesc.textContent = "Penawaran jual beli kendaraan sudah tidak aktif.";
        return;
      }
      els.inspBadge.textContent = `PLAT ${offer.plate || "-"}`;
      els.inspName.textContent = String(offer.vehName || "Kendaraan");
      els.inspDesc.textContent = `Penjual: ${offer.sellerName || "-"} · Model #${offer.model || 0}`;
      addStatRow("Upgrade Mesin", Number(offer.engineUpgrade) > 0 ? "Terpasang (1500 HP)" : "Standar");
      addStatRow("Upgrade Bodi", Number(offer.bodyUpgrade) > 0 ? "Terpasang (Armor)" : "Standar");
      addStatRow("Lampu Neon", Number(offer.neonColor) > 0 ? `Aktif (#${offer.neonColor})` : "Tidak Ada");
      addStatRow("Mod Komponen", `${Number(offer.modCount || 0)} terpasang`);
      addStatRow("Metode Bayar", state.wallet === "bank" ? "Rekening Bank" : "Uang Tunai");

      els.inspPriceBox.classList.remove("hidden");
      els.inspPriceLabel.textContent = "HARGA PENAWARAN";
      els.inspPriceValue.textContent = formatUsd(offer.price);

      const canAfford = (state.wallet === "bank" ? state.bank : state.cash) >= Number(offer.price || 0);
      const hasSlot = state.ownedCount < state.maxOwned;
      els.inspActions.appendChild(
        makeBtn(
          hasSlot
            ? canAfford
              ? `Terima & Beli (${formatUsd(offer.price)})`
              : "Saldo Tidak Cukup"
            : "Slot Kendaraan Penuh",
          "primary",
          () => emitCef("veh:sell_offer_resp", 1, state.wallet),
          !canAfford || !hasSlot
        )
      );
      els.inspActions.appendChild(
        makeBtn("Tolak Penawaran", "danger", () => emitCef("veh:sell_offer_resp", 0, state.wallet))
      );
      return;
    }

    if (state.mode === "showroom" && state.showroomTab === "buy") {
      els.inspHeading.textContent = "BELI KENDARAAN BARU";
      const item = state.catalog.find((c) => c.id === state.selectedId);
      if (!item) {
        els.inspBadge.textContent = "SHOWROOM";
        els.inspName.textContent = "Pilih Model Kendaraan";
        els.inspDesc.textContent = "Klik salah satu kendaraan di daftar untuk memilih warna dan membeli.";
        return;
      }
      els.inspBadge.textContent = CATEGORY_LABELS[item.cat] || item.cat;
      els.inspName.textContent = item.name;
      els.inspDesc.textContent = `Model #${item.model} · Sudah termasuk plat resmi KI & 3 slot asuransi.`;
      addStatRow("Kapasitas Bagasi", item.trunkSlots > 0 ? `${item.trunkSlots} slot (${item.trunkKg} kg)` : "Tidak ada");
      addStatRow("Metode Bayar", state.wallet === "bank" ? "Rekening Bank" : "Uang Tunai");
      addStatRow("Slot Dimiliki", `${state.ownedCount} / ${state.maxOwned}`);
      els.colorPickerBlock.classList.remove("hidden");
      renderColorSwatches();
      els.inspPriceBox.classList.remove("hidden");
      els.inspPriceLabel.textContent = "HARGA RESMI";
      els.inspPriceValue.textContent = formatUsd(item.price);

      const canAfford = (state.wallet === "bank" ? state.bank : state.cash) >= item.price;
      const hasSlot = state.ownedCount < state.maxOwned;
      els.inspActions.appendChild(
        makeBtn(
          hasSlot ? (canAfford ? "Beli Kendaraan" : "Saldo Tidak Cukup") : "Slot Kendaraan Penuh",
          "primary",
          () => emitCef("veh:buy", item.id, state.selectedColor, state.selectedColor, state.wallet),
          !canAfford || !hasSlot
        )
      );
      return;
    }

    if (state.mode === "rental") {
      els.inspHeading.textContent = "SEWA KENDARAAN";
      const opt = RENTAL_OPTIONS.find((r) => r.model === state.selectedId);
      if (opt) {
        els.inspBadge.textContent = opt.tag;
        els.inspName.textContent = opt.name;
        els.inspDesc.textContent = opt.desc;
        addStatRow("Metode Bayar", state.wallet === "bank" ? "Rekening Bank" : "Uang Tunai");
        addStatRow("Status Rental", state.hasRental ? "Sedang Menyewa" : "Belum Menyewa");
        els.inspPriceBox.classList.remove("hidden");
        els.inspPriceLabel.textContent = "BIAYA SEWA";
        els.inspPriceValue.textContent = formatUsd(opt.price);

        const canAfford = (state.wallet === "bank" ? state.bank : state.cash) >= opt.price;
        els.inspActions.appendChild(
          makeBtn(
            state.hasRental ? "Sudah Menyewa Unit" : canAfford ? `Sewa ${opt.name}` : "Saldo Tidak Cukup",
            "primary",
            () => emitCef("veh:rental_rent", opt.model, state.wallet),
            state.hasRental || !canAfford
          )
        );
      } else {
        els.inspBadge.textContent = "RENTAL BANDARA LS";
        els.inspName.textContent = "Pilih Unit Sewa";
        els.inspDesc.textContent = "Pilih BMX, Faggio, atau Wayfarer untuk memulai sewa.";
      }
      if (state.hasRental) {
        els.inspActions.appendChild(
          makeBtn("Kembalikan Kendaraan Rental", "danger", () => emitCef("veh:rental_return"))
        );
      }
      return;
    }

    // Mode berbasis kendaraan milik pemain (myv, garage, insurance, showroom sell)
    const veh = state.owned.find((v) => v.id === state.selectedId);
    if (!veh) {
      els.inspBadge.textContent = state.mode.toUpperCase();
      els.inspName.textContent = "Pilih Kendaraan Anda";
      els.inspDesc.textContent = "Pilih unit kendaraan milik Anda pada daftar di kiri.";
      return;
    }

    els.inspBadge.textContent = `PLAT ${veh.plate}`;
    els.inspName.textContent = veh.name;
    els.inspDesc.textContent = `Lokasi: ${veh.location}`;
    addStatRow("Bahan Bakar", `${veh.fuel}%`);
    addStatRow("Kondisi Mesin", `${veh.hpPct}%`);
    addStatRow("Kunci Pintu", veh.locked ? "Terkunci" : "Terbuka");
    addStatRow("Bagasi", veh.trunkSlots > 0 ? `${veh.trunkSlots} slot (${veh.trunkKg} kg)` : "Tidak ada");
    addStatRow("Sisa Asuransi", `${veh.insSlots} slot`);

    if (state.mode === "showroom" && state.showroomTab === "sell") {
      els.inspHeading.textContent = "JUAL KE NEGARA (50%)";
      els.inspPriceBox.classList.remove("hidden");
      els.inspPriceLabel.textContent = "DANA MASUK BANK";
      els.inspPriceValue.textContent = formatUsd(veh.sellPrice);
      els.inspActions.appendChild(
        makeBtn(
          veh.status === "impound"
            ? "Sedang di Impound SAPD"
            : veh.status === "insurance"
              ? "Masih di Asuransi"
              : `Jual ${veh.name} (${formatUsd(veh.sellPrice)})`,
          "danger",
          () => emitCef("veh:sell", veh.id),
          veh.status === "insurance" || veh.status === "impound"
        )
      );
      return;
    }

    if (state.mode === "garage") {
      els.inspHeading.textContent = "AKSI GARASI KOTA";
      if (veh.status === "garage") {
        els.inspActions.appendChild(
          makeBtn("Keluarkan dari Garasi", "primary", () => emitCef("veh:garage_take", veh.id))
        );
      } else if (veh.status === "active") {
        els.inspActions.appendChild(
          makeBtn(
            veh.canStoreHere ? "Simpan ke Garasi Ini" : "Dekatkan Kendaraan (<= 15m)",
            "primary",
            () => emitCef("veh:garage_store", veh.id),
            !veh.canStoreHere
          )
        );
      } else {
        els.inspActions.appendChild(
          makeBtn(
            veh.status === "impound" ? "Di Impound SAPD (/tebusimpound)" : "Di Kantor Asuransi (/asuransi)",
            "ghost",
            () => {},
            true
          )
        );
      }
      return;
    }

    if (state.mode === "insurance") {
      els.inspHeading.textContent = "KLAIM ASURANSI";
      els.inspPriceBox.classList.remove("hidden");
      els.inspPriceLabel.textContent = "BIAYA TEBUS";
      els.inspPriceValue.textContent = formatUsd(state.claimFee);
      const canAfford = (state.wallet === "bank" ? state.bank : state.cash) >= state.claimFee;
      els.inspActions.appendChild(
        makeBtn(
          canAfford ? `Tebus Kendaraan (${formatUsd(state.claimFee)})` : "Saldo Tidak Cukup",
          "primary",
          () => emitCef("veh:insurance_claim", veh.id, state.wallet),
          !canAfford
        )
      );
      return;
    }

    // Default: /myv
    els.inspHeading.textContent = "KONTROL KENDARAAN";
    els.inspActions.appendChild(
      makeBtn("Lacak Lokasi (GPS)", "primary", () => emitCef("veh:myv_action", "locate", veh.id))
    );
    if (veh.status === "active") {
      els.inspActions.appendChild(
        makeBtn(veh.locked ? "Buka Kunci (/sl)" : "Kunci Pintu (/sl)", "secondary", () =>
          emitCef("veh:myv_action", "lock", veh.id)
        )
      );
    }
    if (state.nearShowroom && veh.status !== "insurance" && veh.status !== "impound") {
      els.inspActions.appendChild(
        makeBtn(`Jual ke Showroom (${formatUsd(veh.sellPrice)})`, "danger", () =>
          emitCef("veh:myv_action", "sell", veh.id)
        )
      );
    }
  }

  function renderGrid() {
    clearNode(els.vehGrid);

    const isSrBuy = state.mode === "showroom" && state.showroomTab === "buy";
    const isSrSell = state.mode === "showroom" && state.showroomTab === "sell";
    const showWallet = isSrBuy || state.mode === "rental" || state.mode === "insurance" || state.mode === "sell_offer";

    els.showroomTabRow.classList.toggle("hidden", state.mode !== "showroom");
    els.showroomCatRow.classList.toggle("hidden", !isSrBuy);
    els.vehSearchRow.classList.toggle("hidden", !isSrBuy);
    els.walletSwitchWrap.classList.toggle("hidden", !showWallet);

    els.srTabBuyBtn.classList.toggle("is-active", state.showroomTab === "buy");
    els.srTabSellBtn.classList.toggle("is-active", state.showroomTab === "sell");

    if (isSrBuy) {
      const items = filterCatalog(state.catalog, { category: state.category, search: state.search });
      if (items.length === 0) {
        const empty = document.createElement("div");
        empty.className = "veh-empty";
        empty.textContent = "Tidak ada kendaraan yang cocok dengan filter pencarian.";
        els.vehGrid.appendChild(empty);
      } else {
        if (!items.some((i) => i.id === state.selectedId)) state.selectedId = items[0].id;
        for (const item of items) {
          const card = renderCatalogCardElement(document, item, item.id === state.selectedId);
          card.addEventListener("click", () => {
            state.selectedId = item.id;
            renderGrid();
          });
          els.vehGrid.appendChild(card);
        }
      }
      renderInspector();
      return;
    }

    if (state.mode === "sell_offer") {
      if (state.sellOffer) {
        const card = renderOwnedCardElement(
          document,
          {
            id: state.sellOffer.vehId,
            name: state.sellOffer.vehName,
            plate: state.sellOffer.plate,
            location: `Dari ${state.sellOffer.sellerName}`,
            status: "active",
            fuel: 100,
            hpPct: Number(state.sellOffer.engineUpgrade) > 0 ? 150 : 100,
            locked: false,
          },
          true
        );
        els.vehGrid.appendChild(card);
      } else {
        const empty = document.createElement("div");
        empty.className = "veh-empty";
        empty.textContent = "Penawaran jual beli kendaraan tidak tersedia atau kedaluwarsa.";
        els.vehGrid.appendChild(empty);
      }
      renderInspector();
      return;
    }

    if (state.mode === "rental") {
      if (!RENTAL_OPTIONS.some((r) => r.model === state.selectedId)) {
        state.selectedId = RENTAL_OPTIONS[0].model;
      }
      for (const opt of RENTAL_OPTIONS) {
        const card = renderCatalogCardElement(
          document,
          { id: opt.model, model: opt.model, name: opt.name, cat: opt.tag, price: opt.price, trunkSlots: 0, trunkKg: 0 },
          opt.model === state.selectedId
        );
        card.addEventListener("click", () => {
          state.selectedId = opt.model;
          renderGrid();
        });
        els.vehGrid.appendChild(card);
      }
      renderInspector();
      return;
    }

    // List kendaraan milik pemain (disaring untuk insurance)
    const list =
      state.mode === "insurance"
        ? state.owned.filter((v) => v.status === "insurance")
        : isSrSell
          ? state.owned.filter((v) => v.status !== "insurance" && v.status !== "impound")
          : state.owned;

    if (list.length === 0) {
      state.selectedId = null;
      const empty = document.createElement("div");
      empty.className = "veh-empty";
      empty.textContent =
        state.mode === "insurance"
          ? "Tidak ada kendaraan Anda yang sedang berada di Kantor Asuransi."
          : state.mode === "garage"
            ? "Anda belum memiliki kendaraan pribadi. Kunjungi Showroom Kota Impian."
            : "Belum ada kendaraan pribadi terdaftar. Kunjungi Showroom (/showroom) untuk membeli.";
      els.vehGrid.appendChild(empty);
    } else {
      if (!list.some((v) => v.id === state.selectedId)) state.selectedId = list[0].id;
      for (const veh of list) {
        const card = renderOwnedCardElement(document, veh, veh.id === state.selectedId);
        card.addEventListener("click", () => {
          state.selectedId = veh.id;
          renderGrid();
        });
        els.vehGrid.appendChild(card);
      }
    }
    renderInspector();
  }

  function applyStatePayload(rawJson) {
    let data = rawJson;
    if (typeof rawJson === "string") {
      try {
        data = JSON.parse(rawJson);
      } catch {
        return;
      }
    }
    if (!data || typeof data !== "object") return;

    const modeChanged = state.mode !== data.mode;
    state.mode = String(data.mode || "myv");
    state.title = String(data.title || "KENDARAAN KOTA IMPIAN");
    state.subtitle = String(data.subtitle || "");
    state.cash = Number(data.cash || 0);
    state.bank = Number(data.bank || 0);
    state.ownedCount = Number(data.ownedCount || 0);
    state.maxOwned = Number(data.maxOwned || 5);
    state.nearShowroom = Boolean(data.nearShowroom);
    state.hasRental = Boolean(data.hasRental);
    state.rentalSecLeft = Number(data.rentalSecLeft || 0);
    state.claimFee = Number(data.claimFee || 700);
    state.owned = Array.isArray(data.owned) ? data.owned : [];
    state.sellOffer = data.sellOffer && typeof data.sellOffer === "object" ? data.sellOffer : null;
    if (Array.isArray(data.catalog) && data.catalog.length > 0) {
      state.catalog = data.catalog;
    }
    if (modeChanged) {
      state.showroomTab = "buy";
      state.selectedId = null;
    }

    els.vehTitle.textContent = state.title;
    els.vehSubtitle.textContent = state.subtitle;
    els.vehCashValue.textContent = formatUsd(state.cash);
    els.vehBankValue.textContent = formatUsd(state.bank);
    els.vehSlotBadge.textContent = `Slot: ${state.ownedCount} / ${state.maxOwned}`;
    renderGrid();
  }

  function applyCatalogChunk(isFirst, isLast, rawJson) {
    let items = rawJson;
    if (typeof rawJson === "string") {
      try {
        items = JSON.parse(rawJson);
      } catch {
        return;
      }
    }
    if (!Array.isArray(items)) return;
    if (isFirst) {
      state.catalog = [];
    }
    for (const it of items) {
      if (it && typeof it === "object") {
        state.catalog.push(it);
      }
    }
    if (isLast || state.catalog.length > 0) {
      renderGrid();
    }
  }

  function closeModal() {
    emitCef("veh:close");
  }

  els.vehCloseBtn.addEventListener("click", closeModal);
  els.srTabBuyBtn.addEventListener("click", () => {
    state.showroomTab = "buy";
    state.selectedId = null;
    renderGrid();
  });
  els.srTabSellBtn.addEventListener("click", () => {
    state.showroomTab = "sell";
    state.selectedId = null;
    renderGrid();
  });

  els.showroomCatRow.addEventListener("click", (ev) => {
    const btn = ev.target.closest("button[data-cat]");
    if (!btn) return;
    state.category = btn.dataset.cat || "all";
    els.showroomCatRow.querySelectorAll(".veh-chip").forEach((b) => b.classList.toggle("is-active", b === btn));
    renderGrid();
  });

  els.vehSearchInput.addEventListener("input", () => {
    state.search = els.vehSearchInput.value || "";
    renderGrid();
  });

  function setWallet(w) {
    state.wallet = w === "bank" ? "bank" : "cash";
    els.walletCashBtn.classList.toggle("is-active", state.wallet === "cash");
    els.walletCashBtn.setAttribute("aria-checked", String(state.wallet === "cash"));
    els.walletBankBtn.classList.toggle("is-active", state.wallet === "bank");
    els.walletBankBtn.setAttribute("aria-checked", String(state.wallet === "bank"));
    renderInspector();
  }

  els.walletCashBtn.addEventListener("click", () => setWallet("cash"));
  els.walletBankBtn.addEventListener("click", () => setWallet("bank"));

  onCef("veh:state", applyStatePayload);
  onCef("veh:catalog_chunk", applyCatalogChunk);
  onCef("veh:feedback", (ok, msg) => showFeedback(msg, ok ? "success" : "error"));
  onCef("cef:escape_menu", closeModal);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      closeModal();
    }
  });

  if (isCefRuntime()) {
    emitCef("veh:ui_ready");
  } else {
    els.mockBanner.classList.remove("hidden");
    applyStatePayload({
      mode: "showroom",
      title: "SHOWROOM KOTA IMPIAN",
      subtitle: "Preview Mock Mode · 62 model kendaraan resmi",
      cash: 15000,
      bank: 45000,
      ownedCount: 1,
      maxOwned: 5,
      nearShowroom: true,
      owned: [
        { id: 1, model: 462, name: "Faggio", plate: "KI-0001", fuel: 88, hpPct: 96, locked: false, status: "active", location: "Aktif di Jalan", insSlots: 3, sellPrice: 350, trunkSlots: 6, trunkKg: 10, canStoreHere: true },
      ],
      catalog: [
        { id: 4, model: 462, name: "Faggio", cat: "motor", price: 700, trunkSlots: 6, trunkKg: 10 },
        { id: 5, model: 468, name: "Sanchez", cat: "motor", price: 4000, trunkSlots: 6, trunkKg: 10 },
        { id: 62, model: 560, name: "Sultan", cat: "luxury", price: 27500, trunkSlots: 20, trunkKg: 40 },
      ],
    });
  }
}

bootVehicleApp();
