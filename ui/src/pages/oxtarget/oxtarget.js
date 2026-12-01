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
  const wrapper = document.getElementById("optionsWrapper");
  const dotEl = document.getElementById("targetDot");
  const entityLabelEl = document.getElementById("targetEntityLabel");

  function renderOptions(title, options) {
    wrapper.textContent = "";
    if (entityLabelEl) {
      entityLabelEl.textContent = String(title || "OTOT MATA AKTIF");
    }

    if (!Array.isArray(options) || options.length === 0) {
      dotEl.classList.remove("has-target");
      return;
    }

    dotEl.classList.add("has-target");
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
        emitCef("oxtarget:select", String(opt.action || ""), Number(opt.targetId) || 0);
      });
      grid.appendChild(item);
    });

    wrapper.appendChild(grid);
  }

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" || e.key === "Alt") {
      e.preventDefault();
      emitCef("oxtarget:close");
    }
  });

  onCef("oxtarget:state", (rawJson) => {
    try {
      const parsed = typeof rawJson === "string" ? JSON.parse(rawJson) : rawJson;
      if (parsed && typeof parsed === "object") {
        renderOptions(parsed.title || "OTOT MATA AKTIF", parsed.options || []);
      }
    } catch (_err) {
      renderOptions("OTOT MATA AKTIF", []);
    }
  });

  onCef("cef:escape_menu", (visible) => {
    if (visible === true || visible === 1 || visible === "1") {
      emitCef("oxtarget:close");
    }
  });

  emitCef("oxtarget:ui_ready");
}
