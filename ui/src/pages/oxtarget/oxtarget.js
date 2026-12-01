import { emitCef, onCef } from "../../bridge/cef-bridge.js";

const ICON_GLYPHS = {
  person: "●",
  cash: "$",
  medical: "+",
  heart: "♥",
  car: "◈",
  lock: "◆",
  trunk: "▣",
  bank: "❖",
  shop: "◉",
  docs: "▤",
  bag: "■",
  wrench: "✦",
  badge: "★",
  default: "•"
};

if (typeof document !== "undefined") {
  const rootEl = document.getElementById("oxRoot");
  const wrapper = document.getElementById("optionsWrapper");
  const dotEl = document.getElementById("targetDot");
  const hintWrap = document.getElementById("targetHeaderHint");
  const entityLabelEl = document.getElementById("targetEntityLabel");
  const closeHintEl = document.getElementById("targetCloseHint");

  let isVisible = false;

  function clearOptions() {
    wrapper.textContent = "";
    dotEl.classList.remove("has-target");
    hintWrap.classList.add("is-hidden");
  }

  function renderOptions(title, options) {
    wrapper.textContent = "";
    if (!isVisible || !Array.isArray(options) || options.length === 0) {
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
        // Sembunyikan overlay secara instan & blokir packet setTarget yang terlambat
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

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      e.preventDefault();
      isVisible = false;
      rootEl.classList.add("is-hidden");
      rootEl.classList.remove("is-focused");
      clearOptions();
      emitCef("target:close");
    }
  });

  // Protokol standar spesifikasi ox_target SA-MP CEF
  onCef("target:visible", (vis) => {
    const show = vis === true || vis === 1 || vis === "1" || vis === "true";
    isVisible = show;
    rootEl.classList.toggle("is-hidden", !show);
    if (!show) {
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

  onCef("target:setTarget", (rawJson) => {
    if (!isVisible) return;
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

  onCef("cef:escape_menu", (visible) => {
    if (visible === true || visible === 1 || visible === "1") {
      emitCef("target:close");
    }
  });
}
