/**
 * Manajemen Properti Terpadu (BROWSER_ID_PROPERTY = 1024) — Kota Impian Roleplay
 * Mendukung Rumah, Rusun, Gudang, & Garasi Pribadi (Mode Detail & Properti Saya).
 * Invarian: 0 innerHTML / insertAdjacentHTML, 0 <select>, 0 window.confirm, 100% XSS-safe.
 */
import { emitCef, onCef, isCefRuntime } from "../../bridge/cef-bridge.js";

export const PROP_TYPE_META = Object.freeze({
  house: {
    label: "RUMAH PRIBADI",
    shortLabel: "Rumah",
    badgeClass: "prop-badge--house",
    isRent: false,
    hasInterior: true,
    hasLock: true,
    hasKeys: true,
    hasVault: true,
    isGarage: false,
  },
  rusun: {
    label: "RUSUN SEWA",
    shortLabel: "Rusun",
    badgeClass: "prop-badge--rusun",
    isRent: true,
    hasInterior: true,
    hasLock: true,
    hasKeys: false,
    hasVault: true,
    isGarage: false,
  },
  gudang: {
    label: "GUDANG SEWA",
    shortLabel: "Gudang",
    badgeClass: "prop-badge--gudang",
    isRent: true,
    hasInterior: false,
    hasLock: false,
    hasKeys: false,
    hasVault: true,
    isGarage: false,
  },
  garage: {
    label: "GARASI PRIBADI",
    shortLabel: "Garasi Pribadi",
    badgeClass: "prop-badge--garage",
    isRent: false,
    hasInterior: false,
    hasLock: true,
    hasKeys: false,
    hasVault: false,
    isGarage: true,
  },
});

export const HOUSE_PRESETS = Object.freeze([
  { id: 1, name: "Studio Sederhana", slots: 20, kg: 100 },
  { id: 2, name: "Rumah Minimalis", slots: 20, kg: 100 },
  { id: 3, name: "Rumah Keluarga", slots: 25, kg: 150 },
  { id: 4, name: "Apartemen Modern", slots: 25, kg: 150 },
  { id: 5, name: "Villa Mewah", slots: 30, kg: 200 },
  { id: 6, name: "Mansion Eksklusif", slots: 30, kg: 200 },
]);

export function formatUsd(amount) {
  const num = Number(amount);
  const safe = Number.isFinite(num) ? Math.trunc(num) : 0;
  const sign = safe < 0 ? "-" : "";
  const absStr = Math.abs(safe).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${sign}$${absStr}`;
}

export function validatePropertyName(rawName) {
  const clean = String(rawName ?? "").trim();
  if (clean.length < 3) {
    return { ok: false, error: "Nama properti minimal 3 karakter." };
  }
  if (clean.length > 48) {
    return { ok: false, error: "Nama properti maksimal 48 karakter." };
  }
  return { ok: true, value: clean };
}

export function validateGuestInput(rawInput) {
  const clean = String(rawInput ?? "").trim();
  if (clean.length < 1) {
    return { ok: false, error: "Masukkan ID pemain online atau nama lengkap karakter." };
  }
  if (clean.length > 32) {
    return { ok: false, error: "Input target terlalu panjang (maksimal 32 karakter)." };
  }
  return { ok: true, value: clean };
}

export function filterMyProperties(list, filterKey = "all") {
  if (!Array.isArray(list)) return [];
  if (!filterKey || filterKey === "all") return list.slice();
  return list.filter((item) => item && item.type === filterKey);
}

/**
 * Pure-DOM renderer untuk 1 baris pemegang kunci tamu rumah (0 innerHTML, tahan XSS).
 */
export function renderKeyRowElement(doc, keyItem, { canRevoke = false, onRevoke = null } = {}) {
  const row = doc.createElement("div");
  row.className = "prop-key-row";

  const meta = doc.createElement("div");
  meta.className = "prop-key-row__meta";

  const nameEl = doc.createElement("strong");
  nameEl.className = "prop-key-row__name";
  nameEl.textContent = String(keyItem?.name || "Warga");

  const idEl = doc.createElement("span");
  idEl.className = "prop-key-row__id";
  idEl.textContent = `ID Karakter #${Number(keyItem?.charId) || 0}`;

  meta.appendChild(nameEl);
  meta.appendChild(idEl);
  row.appendChild(meta);

  if (canRevoke) {
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = "ki-btn ki-btn--danger ki-btn--sm";
    btn.textContent = "Cabut Kunci";
    if (typeof onRevoke === "function") {
      btn.addEventListener("click", () => onRevoke(Number(keyItem?.charId) || 0));
    }
    row.appendChild(btn);
  }
  return row;
}

/**
 * Pure-DOM renderer untuk 1 kartu preset interior rumah (0 innerHTML).
 */
export function renderPresetCardElement(doc, preset, { isCurrent = false, onApply = null } = {}) {
  const card = doc.createElement("div");
  card.className = isCurrent ? "prop-preset-card is-current" : "prop-preset-card";

  const head = doc.createElement("div");
  const titleEl = doc.createElement("div");
  titleEl.className = "prop-preset-card__name";
  titleEl.textContent = `#${preset.id} ${preset.name}`;

  const specEl = doc.createElement("div");
  specEl.className = "prop-preset-card__spec";
  specEl.textContent = `Brankas: ${preset.slots} slot / ${preset.kg} kg`;

  head.appendChild(titleEl);
  head.appendChild(specEl);
  card.appendChild(head);

  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = isCurrent ? "ki-btn ki-btn--ghost ki-btn--sm" : "ki-btn ki-btn--secondary ki-btn--sm";
  btn.disabled = isCurrent;
  btn.textContent = isCurrent ? "Interior Aktif" : "Terapkan";
  if (!isCurrent && typeof onApply === "function") {
    btn.addEventListener("click", () => onApply(preset.id));
  }
  card.appendChild(btn);

  return card;
}

/**
 * Pure-DOM renderer untuk 1 kartu properti pada mode Properti Saya (/properti) — 0 innerHTML.
 */
export function renderMyPropertyCardElement(doc, item, { onGps = null, onOpenDetail = null } = {}) {
  const meta = PROP_TYPE_META[item?.type] || PROP_TYPE_META.house;

  const card = doc.createElement("article");
  card.className = "prop-card ki-well";

  const top = doc.createElement("div");
  top.className = "prop-card__top";

  const typeBadge = doc.createElement("span");
  typeBadge.className = `prop-badge ${meta.badgeClass}`;
  typeBadge.textContent = `${meta.shortLabel} #${Number(item?.id) || 0}`;

  const lockBadge = doc.createElement("span");
  if (!meta.hasLock) {
    lockBadge.className = "prop-badge prop-badge--open";
    lockBadge.textContent = "DISEWA";
  } else {
    lockBadge.className = item?.locked ? "prop-badge prop-badge--locked" : "prop-badge prop-badge--open";
    lockBadge.textContent = item?.locked ? "TERKUNCI" : "TERBUKA";
  }

  top.appendChild(typeBadge);
  top.appendChild(lockBadge);

  const titleEl = doc.createElement("h3");
  titleEl.className = "prop-card__title";
  titleEl.textContent = String(item?.name || "Properti");

  const metaBox = doc.createElement("div");
  metaBox.className = "prop-card__meta";

  const roleLine = doc.createElement("span");
  const roleLabel = item?.role === "key" ? "Pemegang Kunci Tamu" : item?.role === "tenant" ? "Penyewa Aktif" : "Pemilik Sah";
  roleLine.textContent = `Peran: ${roleLabel}`;

  const rentLine = doc.createElement("span");
  rentLine.textContent = meta.isRent
    ? `Sewa: ${formatUsd(item?.price)} · Sisa: ${String(item?.rentText || "-")}`
    : `Status: ${String(item?.rentText || "Permanen")}`;

  metaBox.appendChild(roleLine);
  metaBox.appendChild(rentLine);

  const actions = doc.createElement("div");
  actions.className = "prop-card__actions";

  const btnGps = doc.createElement("button");
  btnGps.type = "button";
  btnGps.className = "ki-btn ki-btn--secondary ki-btn--sm";
  btnGps.textContent = "Pasang GPS";
  if (typeof onGps === "function") {
    btnGps.addEventListener("click", () => onGps(item));
  }

  const btnDetail = doc.createElement("button");
  btnDetail.type = "button";
  btnDetail.className = "ki-btn ki-btn--primary ki-btn--sm";
  btnDetail.textContent = "Kelola Detail";
  if (typeof onOpenDetail === "function") {
    btnDetail.addEventListener("click", () => onOpenDetail(item));
  }

  actions.appendChild(btnGps);
  actions.appendChild(btnDetail);

  card.appendChild(top);
  card.appendChild(titleEl);
  card.appendChild(metaBox);
  card.appendChild(actions);
  return card;
}

export function initPropertyPage({ doc = document, win = window, bridge = null } = {}) {
  const api = bridge || {
    emitCef,
    onCef,
    isCefRuntime,
  };

  const el = {
    mockBanner: doc.getElementById("mockBanner"),
    propTypeBadge: doc.getElementById("propTypeBadge"),
    propLockBadge: doc.getElementById("propLockBadge"),
    propTitle: doc.getElementById("propTitle"),
    propSubtitle: doc.getElementById("propSubtitle"),
    propCashVal: doc.getElementById("propCashVal"),
    propBankVal: doc.getElementById("propBankVal"),
    btnSwitchMyList: doc.getElementById("btnSwitchMyList"),
    btnCloseProp: doc.getElementById("btnCloseProp"),
    propFeedback: doc.getElementById("propFeedback"),
    viewDetail: doc.getElementById("viewDetail"),
    viewMyList: doc.getElementById("viewMyList"),
    tabBtnOverview: doc.getElementById("tabBtnOverview"),
    tabBtnKeys: doc.getElementById("tabBtnKeys"),
    tabBtnSettings: doc.getElementById("tabBtnSettings"),
    tabPanelOverview: doc.getElementById("tabPanelOverview"),
    tabPanelKeys: doc.getElementById("tabPanelKeys"),
    tabPanelSettings: doc.getElementById("tabPanelSettings"),
    detOwnerVal: doc.getElementById("detOwnerVal"),
    detPriceLabel: doc.getElementById("detPriceLabel"),
    detPriceVal: doc.getElementById("detPriceVal"),
    detRentVal: doc.getElementById("detRentVal"),
    detCapLabel: doc.getElementById("detCapLabel"),
    detCapVal: doc.getElementById("detCapVal"),
    walletPickerBox: doc.getElementById("walletPickerBox"),
    walletPickerHint: doc.getElementById("walletPickerHint"),
    btnWalletCash: doc.getElementById("btnWalletCash"),
    btnWalletBank: doc.getElementById("btnWalletBank"),
    detPrimaryActions: doc.getElementById("detPrimaryActions"),
    keysFormCard: doc.getElementById("keysFormCard"),
    inputKeyTarget: doc.getElementById("inputKeyTarget"),
    btnAddKey: doc.getElementById("btnAddKey"),
    keysCountBadge: doc.getElementById("keysCountBadge"),
    keysList: doc.getElementById("keysList"),
    setStorageTitle: doc.getElementById("setStorageTitle"),
    setStorageDesc: doc.getElementById("setStorageDesc"),
    btnSettingsOpenStorage: doc.getElementById("btnSettingsOpenStorage"),
    renameSection: doc.getElementById("renameSection"),
    inputPropName: doc.getElementById("inputPropName"),
    btnSavePropName: doc.getElementById("btnSavePropName"),
    interiorSection: doc.getElementById("interiorSection"),
    interiorFeeDesc: doc.getElementById("interiorFeeDesc"),
    btnRenovCash: doc.getElementById("btnRenovCash"),
    btnRenovBank: doc.getElementById("btnRenovBank"),
    interiorPresetsGrid: doc.getElementById("interiorPresetsGrid"),
    dangerSection: doc.getElementById("dangerSection"),
    dangerTitle: doc.getElementById("dangerTitle"),
    dangerDesc: doc.getElementById("dangerDesc"),
    btnDangerAction: doc.getElementById("btnDangerAction"),
    myListFilterPills: doc.getElementById("myListFilterPills"),
    myListCountBadge: doc.getElementById("myListCountBadge"),
    myPropertiesGrid: doc.getElementById("myPropertiesGrid"),
  };

  if (el.mockBanner && !api.isCefRuntime()) {
    el.mockBanner.classList.remove("hidden");
  }

  const state = {
    mode: "mylist",
    cash: 0,
    bank: 0,
    renovFee: 2500,
    detail: null,
    myProperties: [],
    activeTab: "overview",
    wallet: "cash",
    renovWallet: "cash",
    myListFilter: "all",
    dangerArmed: false,
  };

  let feedbackTimer = null;

  function showFeedback(ok, message) {
    if (!el.propFeedback) return;
    el.propFeedback.textContent = String(message || "");
    el.propFeedback.className = ok ? "prop-feedback prop-feedback--ok" : "prop-feedback prop-feedback--err";
    if (feedbackTimer) clearTimeout(feedbackTimer);
    feedbackTimer = setTimeout(() => {
      if (el.propFeedback) el.propFeedback.classList.add("hidden");
    }, 4500);
  }

  function setActiveTab(tabKey) {
    const det = state.detail;
    const meta = det ? PROP_TYPE_META[det.type] || PROP_TYPE_META.house : null;
    if (tabKey === "keys" && (!meta || !meta.hasKeys)) {
      tabKey = "overview";
    }
    state.activeTab = tabKey;
    state.dangerArmed = false;

    const tabs = [
      ["overview", el.tabBtnOverview, el.tabPanelOverview],
      ["keys", el.tabBtnKeys, el.tabPanelKeys],
      ["settings", el.tabBtnSettings, el.tabPanelSettings],
    ];
    for (const [key, btn, panel] of tabs) {
      const active = key === tabKey;
      if (btn) {
        btn.classList.toggle("is-active", active);
        btn.setAttribute("aria-selected", active ? "true" : "false");
      }
      if (panel) {
        panel.classList.toggle("hidden", !active);
      }
    }
  }

  function syncWalletPills() {
    if (el.btnWalletCash) el.btnWalletCash.classList.toggle("is-active", state.wallet === "cash");
    if (el.btnWalletBank) el.btnWalletBank.classList.toggle("is-active", state.wallet === "bank");
    if (el.btnRenovCash) el.btnRenovCash.classList.toggle("is-active", state.renovWallet === "cash");
    if (el.btnRenovBank) el.btnRenovBank.classList.toggle("is-active", state.renovWallet === "bank");
  }

  function appendActionButton(container, label, variant, onClick, { full = false, disabled = false } = {}) {
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = `ki-btn ki-btn--${variant}${full ? " prop-btn--full" : ""}`;
    btn.textContent = label;
    btn.disabled = disabled;
    if (!disabled && typeof onClick === "function") {
      btn.addEventListener("click", onClick);
    }
    container.appendChild(btn);
    return btn;
  }

  function emitPropAction(action, propType, propId, extra = "", busyHint = "") {
    if (busyHint) {
      showFeedback(true, busyHint);
    }
    api.emitCef(
      "prop:action",
      String(action || ""),
      String(propType || "none"),
      Math.trunc(Number(propId)) || 0,
      String(extra ?? "")
    );
  }

  function renderDetail() {
    const det = state.detail;
    if (!det) return;
    const meta = PROP_TYPE_META[det.type] || PROP_TYPE_META.house;

    if (el.propTypeBadge) {
      el.propTypeBadge.className = `prop-badge ${meta.badgeClass}`;
      el.propTypeBadge.textContent = `${meta.label} #${det.id}`;
    }
    if (el.propLockBadge) {
      el.propLockBadge.classList.remove("hidden");
      if (!meta.hasLock) {
        el.propLockBadge.className = det.owned ? "prop-badge prop-badge--open" : "prop-badge prop-badge--gold";
        el.propLockBadge.textContent = det.owned ? "DISEWA" : "TERSEDIA";
      } else {
        el.propLockBadge.className = det.locked ? "prop-badge prop-badge--locked" : "prop-badge prop-badge--open";
        el.propLockBadge.textContent = det.locked ? "TERKUNCI" : "TERBUKA";
      }
    }
    if (el.propTitle) el.propTitle.textContent = det.name || `${meta.shortLabel} #${det.id}`;
    if (el.propSubtitle) {
      if (!det.owned) {
        el.propSubtitle.textContent = meta.isRent
          ? "Tersedia untuk disewa selama 30 hari per periode."
          : "Tersedia untuk dibeli secara permanen.";
      } else if (det.isOwner) {
        el.propSubtitle.textContent = meta.isRent
          ? "Anda adalah penyewa sah unit ini."
          : "Anda adalah pemilik sah properti ini.";
      } else if (det.hasKey) {
        el.propSubtitle.textContent = `Anda memiliki akses kunci tamu dari ${det.ownerName || "Pemilik"}.`;
      } else {
        el.propSubtitle.textContent = `Dimiliki / disewa oleh ${det.ownerName || "Warga"}.`;
      }
    }

    if (el.btnSwitchMyList) {
      el.btnSwitchMyList.classList.remove("hidden");
    }

    // Tab Kunci hanya untuk Rumah
    if (el.tabBtnKeys) {
      el.tabBtnKeys.classList.toggle("hidden", !meta.hasKeys);
    }
    if (state.activeTab === "keys" && !meta.hasKeys) {
      state.activeTab = "overview";
    }
    setActiveTab(state.activeTab);

    // Metrics
    if (el.detOwnerVal) {
      el.detOwnerVal.textContent = det.owned ? (det.ownerName || "Warga") : "Tersedia (Belum Dimiliki)";
    }
    if (el.detPriceLabel) {
      el.detPriceLabel.textContent = meta.isRent ? "TARIF SEWA / 30 HARI" : "HARGA BELI PERMANEN";
    }
    if (el.detPriceVal) {
      el.detPriceVal.textContent = formatUsd(det.price);
    }
    if (el.detRentVal) {
      el.detRentVal.textContent = det.rentText || (meta.isRent ? "30 Hari / Periode" : "Kepemilikan Permanen");
    }
    if (el.detCapLabel && el.detCapVal) {
      if (meta.isGarage) {
        el.detCapLabel.textContent = "SLOT KENDARAAN";
        el.detCapVal.textContent = det.isOwner
          ? `${det.garageUsed} / ${det.garageMax} Unit Tersimpan`
          : `Kapasitas Maks ${det.garageMax} Unit`;
      } else {
        el.detCapLabel.textContent = det.type === "gudang" ? "PENYIMPANAN GUDANG" : "BRANKAS PENYIMPANAN";
        el.detCapVal.textContent = `${det.vaultSlots} Slot · ${det.vaultKg} kg`;
      }
    }

    // Wallet picker tampil jika bisa beli / sewa / perpanjang
    const canBuyOrRent = !det.owned;
    const canExtend = det.owned && det.isOwner && meta.isRent;
    if (el.walletPickerBox) {
      el.walletPickerBox.classList.toggle("hidden", !(canBuyOrRent || canExtend));
    }
    if (el.walletPickerHint) {
      el.walletPickerHint.textContent = canExtend
        ? `Perpanjang masa sewa +30 hari dengan tarif ${formatUsd(det.price)}.`
        : `Pilih metode pembayaran untuk ${meta.isRent ? "menyewa" : "membeli"} seharga ${formatUsd(det.price)}.`;
    }
    syncWalletPills();

    // Tombol Aksi Utama (selaras aturan akses ketat ox_target)
    if (el.detPrimaryActions) {
      el.detPrimaryActions.textContent = "";

      if (canBuyOrRent) {
        const buyLbl = meta.isRent
          ? `Sewa ${meta.shortLabel} 30 Hari (${formatUsd(det.price)})`
          : `Beli ${meta.shortLabel} (${formatUsd(det.price)})`;
        appendActionButton(
          el.detPrimaryActions,
          buyLbl,
          "primary",
          () => emitPropAction(
            "buy",
            det.type,
            det.id,
            state.wallet,
            `Memproses pembayaran ${state.wallet === "bank" ? "Rekening Bank" : "Tunai"}...`
          ),
          { full: true }
        );
      }

      if (canExtend) {
        appendActionButton(
          el.detPrimaryActions,
          `Perpanjang Sewa +30 Hari (${formatUsd(det.price)})`,
          "primary",
          () => emitPropAction(
            "extend",
            det.type,
            det.id,
            state.wallet,
            `Memproses perpanjangan sewa via ${state.wallet === "bank" ? "Rekening Bank" : "Tunai"}...`
          ),
          { full: true }
        );
      }

      // Masuk / Keluar Interior (Hanya Rumah & Rusun; DILARANG masuk bila belum dimiliki/disewa atau terkunci oleh pemilik lain)
      if (meta.hasInterior && det.isNear) {
        if (det.isInside) {
          appendActionButton(
            el.detPrimaryActions,
            `Keluar ${meta.shortLabel}`,
            "secondary",
            () => emitPropAction("exit", det.type, det.id, "")
          );
        } else if (det.owned && (det.isOwner || det.hasKey || !det.locked)) {
          appendActionButton(
            el.detPrimaryActions,
            `Masuk ${meta.shortLabel}`,
            "primary",
            () => emitPropAction("enter", det.type, det.id, "")
          );
        }
      }

      // Akses Langsung Penyimpanan Gudang dari Gerbang Luar (tanpa interior)
      if (det.type === "gudang" && det.owned && det.isOwner && det.isNear) {
        appendActionButton(
          el.detPrimaryActions,
          `Buka Gudang (${det.vaultSlots} Slot / ${det.vaultKg} kg)`,
          "primary",
          () => emitPropAction("open_vault", det.type, det.id, ""),
          { full: true }
        );
      }

      if (meta.isGarage && det.owned && det.isNear && (det.isOwner || !det.locked)) {
        appendActionButton(
          el.detPrimaryActions,
          "Buka Garasi Kendaraan",
          "primary",
          () => emitPropAction("open_garage", det.type, det.id, "")
        );
      }

      if (meta.hasLock && det.owned && (det.isOwner || det.hasKey)) {
        appendActionButton(
          el.detPrimaryActions,
          det.locked ? "Buka Kunci Pintu" : "Kunci Pintu",
          "secondary",
          () => emitPropAction("lock", det.type, det.id, "")
        );
      }

      if (meta.hasVault && meta.hasInterior && det.owned && (det.isOwner || det.hasKey) && det.isInside) {
        appendActionButton(
          el.detPrimaryActions,
          "Buka Brankas Penyimpanan",
          "primary",
          () => emitPropAction("open_vault", det.type, det.id, "")
        );
      }

      appendActionButton(
        el.detPrimaryActions,
        "Pasang Rute GPS",
        "ghost",
        () => emitPropAction("gps", det.type, det.id, "")
      );
    }

    // Tab 2: Kunci & Tamu (Rumah)
    if (meta.hasKeys && el.keysList) {
      if (el.keysFormCard) {
        el.keysFormCard.classList.toggle("hidden", !det.isOwner);
      }
      const keys = Array.isArray(det.keys) ? det.keys : [];
      if (el.keysCountBadge) {
        el.keysCountBadge.textContent = `${keys.length} / 5`;
      }
      el.keysList.textContent = "";
      if (keys.length === 0) {
        const empty = doc.createElement("div");
        empty.className = "prop-empty";
        empty.textContent = "Belum ada tamu yang diberi kunci rumah ini.";
        el.keysList.appendChild(empty);
      } else {
        for (const k of keys) {
          el.keysList.appendChild(
            renderKeyRowElement(doc, k, {
              canRevoke: Boolean(det.isOwner),
              onRevoke: (targetCharId) => api.emitCef("prop:key_remove", Number(det.id), targetCharId),
            })
          );
        }
      }
    }

    // Tab 3: Pengaturan & Penyimpanan
    if (el.setStorageTitle && el.setStorageDesc && el.btnSettingsOpenStorage) {
      if (meta.isGarage) {
        el.setStorageTitle.textContent = "PENYIMPANAN KENDARAAN PRIBADI";
        el.setStorageDesc.textContent = `Kapasitas ${det.garageMax} kendaraan terhubung langsung dengan UI Garasi Kota Impian.`;
        el.btnSettingsOpenStorage.textContent = "Buka Garasi";
        el.btnSettingsOpenStorage.disabled = !(det.owned && det.isNear && (det.isOwner || !det.locked));
      } else if (det.type === "gudang") {
        el.setStorageTitle.textContent = `PENYIMPANAN GUDANG (${det.vaultSlots} SLOT / ${det.vaultKg} KG)`;
        el.setStorageDesc.textContent = det.owned && det.isOwner && det.isNear
          ? "Anda berada di gerbang gudang. Tekan tombol untuk langsung membuka penyimpanan gudang."
          : det.owned && det.isOwner
            ? "Dekati gerbang luar gudang ini lalu tahan ALT (Otot Mata) untuk membuka penyimpanan."
            : "Sewa gudang ini terlebih dahulu untuk mengakses penyimpanan langsung dari gerbang luar.";
        el.btnSettingsOpenStorage.textContent = "Buka Gudang";
        el.btnSettingsOpenStorage.disabled = !(det.owned && det.isOwner && det.isNear);
      } else {
        el.setStorageTitle.textContent = `BRANKAS (${det.vaultSlots} SLOT / ${det.vaultKg} KG)`;
        el.setStorageDesc.textContent = det.isInside
          ? "Anda berada di dalam properti. Dekati lemari/brankas lalu tekan tombol untuk membuka penyimpanan."
          : "Masuk ke dalam interior properti terlebih dahulu untuk mengakses lemari brankas penyimpanan.";
        el.btnSettingsOpenStorage.textContent = "Buka Brankas";
        el.btnSettingsOpenStorage.disabled = !(det.owned && (det.isOwner || det.hasKey) && det.isInside);
      }
    }

    if (el.renameSection) {
      el.renameSection.classList.toggle("hidden", !(det.owned && det.isOwner));
    }
    if (el.inputPropName && det.owned && det.isOwner) {
      el.inputPropName.value = det.name || "";
    }

    // Renovasi Interior Rumah (khusus pemilik Rumah)
    const showInterior = meta.hasKeys && det.owned && det.isOwner;
    if (el.interiorSection) {
      el.interiorSection.classList.toggle("hidden", !showInterior);
    }
    if (showInterior && el.interiorPresetsGrid) {
      if (el.interiorFeeDesc) {
        el.interiorFeeDesc.textContent = `Pilih preset interior GTA:SA untuk rumah Anda (Biaya renovasi ${formatUsd(state.renovFee)}).`;
      }
      el.interiorPresetsGrid.textContent = "";
      for (const preset of HOUSE_PRESETS) {
        el.interiorPresetsGrid.appendChild(
          renderPresetCardElement(doc, preset, {
            isCurrent: Number(det.housePreset) === preset.id,
            onApply: (presetId) => api.emitCef("prop:set_interior", Number(det.id), presetId, state.renovWallet),
          })
        );
      }
    }

    // Zona Berbahaya (Jual / Lepas Sewa)
    const showDanger = Boolean(det.owned && det.isOwner);
    if (el.dangerSection) {
      el.dangerSection.classList.toggle("hidden", !showDanger);
    }
    if (showDanger && el.dangerTitle && el.dangerDesc && el.btnDangerAction) {
      state.dangerArmed = false;
      if (meta.isRent) {
        el.dangerTitle.textContent = `LEPAS SEWA ${meta.shortLabel.toUpperCase()}`;
        el.dangerDesc.textContent = "Melepas sewa akan mengosongkan kepemilikan unit segera tanpa pengembalian sisa biaya sewa.";
        el.btnDangerAction.textContent = "Lepas Sewa";
      } else {
        el.dangerTitle.textContent = `JUAL ${meta.shortLabel.toUpperCase()} KE PEMERINTAH`;
        el.dangerDesc.textContent = `Dana pengembalian 50% sebesar ${formatUsd(det.sellRefund)} akan ditransfer otomatis ke rekening Bank Anda.`;
        el.btnDangerAction.textContent = `Jual (${formatUsd(det.sellRefund)})`;
      }
    }
  }

  function renderMyList() {
    if (el.propTypeBadge) {
      el.propTypeBadge.className = "prop-badge prop-badge--gold";
      el.propTypeBadge.textContent = "ASET PROPERTI WARGA";
    }
    if (el.propLockBadge) {
      el.propLockBadge.classList.add("hidden");
    }
    if (el.propTitle) el.propTitle.textContent = "PROPERTI SAYA";
    if (el.propSubtitle) {
      el.propSubtitle.textContent = "Daftar Rumah, Rusun, Gudang, & Garasi Pribadi yang Anda miliki, sewa, atau miliki kunci tamunya.";
    }
    if (el.btnSwitchMyList) {
      el.btnSwitchMyList.classList.add("hidden");
    }

    const filtered = filterMyProperties(state.myProperties, state.myListFilter);
    if (el.myListCountBadge) {
      el.myListCountBadge.textContent = `${filtered.length} Properti`;
    }

    if (el.myPropertiesGrid) {
      el.myPropertiesGrid.textContent = "";
      if (filtered.length === 0) {
        const empty = doc.createElement("div");
        empty.className = "prop-empty";
        empty.textContent = state.myProperties.length === 0
          ? "Anda belum memiliki atau menyewa properti. Kunjungi Kompleks Rusun East LS, Gudang Sewa, atau Rumah Dijual dan tahan ALT (Otot Mata) pada pintu / gerbang."
          : "Tidak ada properti pada kategori filter ini.";
        el.myPropertiesGrid.appendChild(empty);
      } else {
        for (const item of filtered) {
          el.myPropertiesGrid.appendChild(
            renderMyPropertyCardElement(doc, item, {
              onGps: (it) => emitPropAction("gps", it.type, it.id, ""),
              onOpenDetail: (it) => emitPropAction("select_detail", it.type, it.id, ""),
            })
          );
        }
      }
    }
  }

  function render() {
    if (el.propCashVal) el.propCashVal.textContent = formatUsd(state.cash);
    if (el.propBankVal) el.propBankVal.textContent = formatUsd(state.bank);

    const isDetail = state.mode === "detail" && state.detail;
    if (el.viewDetail) el.viewDetail.classList.toggle("hidden", !isDetail);
    if (el.viewMyList) el.viewMyList.classList.toggle("hidden", Boolean(isDetail));

    if (isDetail) {
      renderDetail();
    } else {
      renderMyList();
    }
  }

  // Event bindings
  if (el.btnCloseProp) {
    el.btnCloseProp.addEventListener("click", () => api.emitCef("prop:close"));
  }
  if (el.btnSwitchMyList) {
    el.btnSwitchMyList.addEventListener("click", () => {
      emitPropAction("switch_mylist", "none", 0, "");
    });
  }

  for (const [key, btn] of [["overview", el.tabBtnOverview], ["keys", el.tabBtnKeys], ["settings", el.tabBtnSettings]]) {
    if (btn) {
      btn.addEventListener("click", () => setActiveTab(key));
    }
  }

  if (el.btnWalletCash) {
    el.btnWalletCash.addEventListener("click", () => {
      state.wallet = "cash";
      syncWalletPills();
    });
  }
  if (el.btnWalletBank) {
    el.btnWalletBank.addEventListener("click", () => {
      state.wallet = "bank";
      syncWalletPills();
    });
  }
  if (el.btnRenovCash) {
    el.btnRenovCash.addEventListener("click", () => {
      state.renovWallet = "cash";
      syncWalletPills();
    });
  }
  if (el.btnRenovBank) {
    el.btnRenovBank.addEventListener("click", () => {
      state.renovWallet = "bank";
      syncWalletPills();
    });
  }

  if (el.btnAddKey) {
    el.btnAddKey.addEventListener("click", () => {
      if (!state.detail) return;
      const res = validateGuestInput(el.inputKeyTarget ? el.inputKeyTarget.value : "");
      if (!res.ok) {
        showFeedback(false, res.error);
        return;
      }
      api.emitCef("prop:key_add", Number(state.detail.id), res.value);
      if (el.inputKeyTarget) el.inputKeyTarget.value = "";
    });
  }

  if (el.btnSavePropName) {
    el.btnSavePropName.addEventListener("click", () => {
      if (!state.detail) return;
      const res = validatePropertyName(el.inputPropName ? el.inputPropName.value : "");
      if (!res.ok) {
        showFeedback(false, res.error);
        return;
      }
      api.emitCef("prop:set_name", state.detail.type, Number(state.detail.id), res.value);
    });
  }

  if (el.btnSettingsOpenStorage) {
    el.btnSettingsOpenStorage.addEventListener("click", () => {
      if (!state.detail) return;
      const meta = PROP_TYPE_META[state.detail.type] || PROP_TYPE_META.house;
      emitPropAction(meta.isGarage ? "open_garage" : "open_vault", state.detail.type, state.detail.id, "");
    });
  }

  if (el.btnDangerAction) {
    el.btnDangerAction.addEventListener("click", () => {
      if (!state.detail) return;
      const meta = PROP_TYPE_META[state.detail.type] || PROP_TYPE_META.house;
      if (!state.dangerArmed) {
        state.dangerArmed = true;
        el.btnDangerAction.textContent = meta.isRent
          ? "Klik Sekali Lagi: Konfirmasi Lepas Sewa"
          : "Klik Sekali Lagi: Konfirmasi Jual";
        showFeedback(false, "Klik tombol merah sekali lagi untuk mengonfirmasi pelepasan properti.");
        return;
      }
      state.dangerArmed = false;
      emitPropAction(
        meta.isRent ? "release" : "sell",
        state.detail.type,
        state.detail.id,
        "",
        meta.isRent ? "Memproses pelepasan sewa..." : "Memproses penjualan properti..."
      );
    });
  }

  if (el.myListFilterPills) {
    el.myListFilterPills.addEventListener("click", (ev) => {
      const target = ev.target && ev.target.closest ? ev.target.closest("[data-filter]") : null;
      if (!target) return;
      state.myListFilter = target.getAttribute("data-filter") || "all";
      const pills = el.myListFilterPills.querySelectorAll ? el.myListFilterPills.querySelectorAll("[data-filter]") : [];
      for (const p of pills) {
        p.classList.toggle("is-active", p.getAttribute("data-filter") === state.myListFilter);
      }
      renderMyList();
    });
  }

  if (doc && typeof doc.addEventListener === "function") {
    doc.addEventListener("keydown", (e) => {
      if (e.key === "Escape") {
        api.emitCef("prop:close");
      }
    });
  }

  api.onCef("prop:state", (raw) => {
    try {
      const parsed = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (!parsed || typeof parsed !== "object") return;
      state.mode = parsed.mode === "detail" && parsed.detail ? "detail" : "mylist";
      state.cash = Number(parsed.cash) || 0;
      state.bank = Number(parsed.bank) || 0;
      if (parsed.renovFee) state.renovFee = Number(parsed.renovFee) || 2500;
      state.detail = parsed.detail || null;
      state.myProperties = Array.isArray(parsed.myProperties) ? parsed.myProperties : [];
      state.dangerArmed = false;
      render();
    } catch (_err) {
      // ignore malformed payload
    }
  });

  api.onCef("prop:feedback", (ok, message) => {
    const isOk = ok === true || ok === 1 || ok === "1" || ok === "true";
    showFeedback(isOk, message);
  });

  render();
  api.emitCef("prop:ui_ready");

  return {
    state,
    render,
    setActiveTab,
    showFeedback,
  };
}

if (typeof document !== "undefined" && typeof window !== "undefined") {
  initPropertyPage({ doc: document, win: window });
}
