import { emitCef, onCef } from "../../bridge/cef-bridge.js";

const ICON_GLYPHS = {
  person: "●",
  cash: "$",
  medical: "+",
  heart: "♥",
  car: "◈",
  door: "◫",
  lock: "◆",
  trunk: "▣",
  bank: "❖",
  shop: "◉",
  docs: "▤",
  bag: "■",
  wrench: "✦",
  badge: "★",
  carry: "⇄",
  music: "♪",
  default: "•"
};

if (typeof document !== "undefined") {
  const rootEl = document.getElementById("oxRoot");
  const wrapper = document.getElementById("optionsWrapper");
  const dotEl = document.getElementById("targetDot");
  const hintWrap = document.getElementById("targetHeaderHint");
  const entityLabelEl = document.getElementById("targetEntityLabel");
  const closeHintEl = document.getElementById("targetCloseHint");

  const cashModalEl = document.getElementById("cashPromptModal");
  const cashMetaEl = document.getElementById("cashPromptMeta");
  const cashInputEl = document.getElementById("cashAmountInput");
  const cashErrEl = document.getElementById("cashPromptError");
  const cashConfirmBtn = document.getElementById("btnCashConfirm");
  const cashCancelBtn = document.getElementById("btnCashCancel");

  let isVisible = false;
  let cashPromptState = { active: false, targetId: -1, maxCash: 0 };

  function hideCashPrompt() {
    cashPromptState = { active: false, targetId: -1, maxCash: 0 };
    if (cashModalEl) cashModalEl.classList.add("is-hidden");
    if (cashErrEl) {
      cashErrEl.textContent = "";
      cashErrEl.classList.add("is-hidden");
    }
    if (cashInputEl) {
      cashInputEl.value = "";
      cashInputEl.blur();
    }
  }

  function showCashError(msg) {
    if (!cashErrEl) return;
    cashErrEl.textContent = String(msg || "");
    cashErrEl.classList.toggle("is-hidden", !msg);
  }

  function closeAllAndEmit() {
    hideCashPrompt();
    isVisible = false;
    rootEl.classList.add("is-hidden");
    rootEl.classList.remove("is-focused");
    clearOptions();
    emitCef("target:close");
  }

  function submitCashPrompt() {
    if (!cashPromptState.active || !cashInputEl) return;
    const raw = String(cashInputEl.value || "").trim();
    const amt = Number.parseInt(raw, 10);
    if (!Number.isFinite(amt) || amt < 1 || amt > 1000000) {
      showCashError("Masukkan nominal valid ($1 - $1.000.000).");
      return;
    }
    if (amt > cashPromptState.maxCash) {
      showCashError(`Saldo tunai Anda tidak cukup (maks $${cashPromptState.maxCash.toLocaleString("id-ID")}).`);
      return;
    }
    const tid = cashPromptState.targetId;
    hideCashPrompt();
    isVisible = false;
    rootEl.classList.add("is-hidden");
    rootEl.classList.remove("is-focused");
    clearOptions();
    emitCef("target:giveCash", tid, amt);
  }

  function clearOptions() {
    wrapper.textContent = "";
    dotEl.classList.remove("has-target");
    hintWrap.classList.add("is-hidden");
  }

  function renderOptions(title, options) {
    wrapper.textContent = "";
    if (!isVisible || cashPromptState.active || !Array.isArray(options) || options.length === 0) {
      clearOptions();
      return;
    }

    dotEl.classList.add("has-target");
    hintWrap.classList.remove("is-hidden");
    entityLabelEl.textContent = String(title || "TARGET");

    const displayOptions = options.length === 1 ? [options[0], Object.assign({}, options[0])] : options;

    const grid = document.createElement("div");
    grid.className = "options-grid";

    displayOptions.forEach((opt, idx) => {
      const item = document.createElement("button");
      item.type = "button";
      const branchClass = idx % 2 === 1 ? "branch-right" : "branch-left";
      item.className = `option-item ${branchClass}`;

      const iconEl = document.createElement("span");
      iconEl.className = "option-icon";
      iconEl.textContent = ICON_GLYPHS[opt.icon] || ICON_GLYPHS.default;

      const labelEl = document.createElement("span");
      labelEl.className = "option-label";
      labelEl.textContent = String(opt.label || "Interaksi");

      item.append(iconEl, labelEl);
      item.addEventListener("click", () => {
        if (opt.keepOpen) {
          clearOptions();
          emitCef("target:select", Number(opt.id) || 0);
          return;
        }
        // Sembunyikan overlay secara instan & blokir packet setTarget yang terlambat
        hideCashPrompt();
        isVisible = false;
        rootEl.classList.add("is-hidden");
        rootEl.classList.remove("is-focused");
        clearOptions();
        emitCef("target:select", Number(opt.id) || 0);
      });
      grid.appendChild(item);
    });

    wrapper.appendChild(grid);
  }

  if (cashCancelBtn) {
    cashCancelBtn.addEventListener("click", closeAllAndEmit);
  }
  if (cashConfirmBtn) {
    cashConfirmBtn.addEventListener("click", submitCashPrompt);
  }
  if (cashInputEl) {
    cashInputEl.addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        submitCashPrompt();
      } else if (e.key === "Escape") {
        e.preventDefault();
        closeAllAndEmit();
      }
    });
    cashInputEl.addEventListener("input", () => showCashError(""));
  }
  document.querySelectorAll(".cash-preset-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      if (!cashInputEl) return;
      const amt = Number.parseInt(btn.dataset.amt || "0", 10);
      if (amt > 0) {
        cashInputEl.value = String(amt);
        showCashError("");
        cashInputEl.focus();
      }
    });
  });

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      e.preventDefault();
      closeAllAndEmit();
    }
  });

  // Protokol standar spesifikasi ox_target SA-MP CEF
  onCef("target:visible", (vis) => {
    const show = vis === true || vis === 1 || vis === "1" || vis === "true";
    isVisible = show;
    rootEl.classList.toggle("is-hidden", !show);
    if (!show) {
      hideCashPrompt();
      rootEl.classList.remove("is-focused");
      clearOptions();
    }
  });

  onCef("target:focus", (focused) => {
    const isFoc = isVisible && (focused === true || focused === 1 || focused === "1" || focused === "true");
    rootEl.classList.toggle("is-focused", isFoc);
    if (closeHintEl) {
      closeHintEl.textContent = isFoc ? "Klik opsi atau tekan ESC untuk batal" : "Klik Kanan untuk memilih opsi";
    }
  });

  onCef("target:cashPrompt", (rawJson) => {
    try {
      const parsed = typeof rawJson === "string" ? JSON.parse(rawJson) : rawJson;
      if (!parsed || typeof parsed !== "object") return;
      isVisible = true;
      rootEl.classList.remove("is-hidden");
      rootEl.classList.add("is-focused");
      clearOptions();
      cashPromptState = {
        active: true,
        targetId: Number(parsed.targetId) || 0,
        maxCash: Math.max(0, Number(parsed.maxCash) || 0)
      };
      if (cashMetaEl) {
        cashMetaEl.textContent = `Penerima: ${parsed.targetName || "Warga"} · Tunai Anda: $${cashPromptState.maxCash.toLocaleString("id-ID")}`;
      }
      showCashError("");
      if (cashModalEl) cashModalEl.classList.remove("is-hidden");
      if (cashInputEl) {
        cashInputEl.value = "";
        cashInputEl.focus();
      }
    } catch (_err) {
      closeAllAndEmit();
    }
  });

  onCef("target:setTarget", (rawJson) => {
    if (!isVisible || cashPromptState.active) return;
    try {
      const parsed = typeof rawJson === "string" ? JSON.parse(rawJson) : rawJson;
      if (Array.isArray(parsed)) {
        renderOptions("TARGET", parsed);
      } else if (parsed && typeof parsed === "object") {
        renderOptions(parsed.title || "TARGET", parsed.options || []);
      }
    } catch (_err) {
      clearOptions();
    }
  });

  onCef("target:leftTarget", () => {
    clearOptions();
  });

  window.addEventListener("contextmenu", (e) => e.preventDefault());

  onCef("cef:escape_menu", (visible) => {
    if (isVisible && (visible === true || visible === 1 || visible === "1")) {
      closeAllAndEmit();
    }
  });
}
