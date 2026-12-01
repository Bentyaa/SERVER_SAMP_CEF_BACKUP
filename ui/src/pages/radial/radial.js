/**
 * Radial Menu (F1) & Panel Emote (F3) — Kota Impian Roleplay
 * 0 innerHTML (100% DOM + SVG createElementNS), 0 backdrop-filter.
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

export const EMOTE_CATALOG = [
  { idx: 0, cmd: "wave", label: "Lambaikan Tangan" },
  { idx: 1, cmd: "handsup", label: "Angkat Tangan" },
  { idx: 2, cmd: "sit", label: "Duduk Santai" },
  { idx: 3, cmd: "sit2", label: "Duduk Lantai" },
  { idx: 4, cmd: "crossarms", label: "Lipat Tangan" },
  { idx: 5, cmd: "lean", label: "Bersandar" },
  { idx: 6, cmd: "smoke", label: "Merokok" },
  { idx: 7, cmd: "dance1", label: "Menari 1" },
  { idx: 8, cmd: "dance2", label: "Menari 2" },
  { idx: 9, cmd: "dance3", label: "Menari 3" },
  { idx: 10, cmd: "dance4", label: "Menari 4" },
  { idx: 11, cmd: "salute", label: "Hormat" },
  { idx: 12, cmd: "clap", label: "Tepuk Tangan" },
  { idx: 13, cmd: "cheer", label: "Sorak" },
  { idx: 14, cmd: "laugh", label: "Tertawa" },
  { idx: 15, cmd: "facepalm", label: "Tepok Jidat" },
  { idx: 16, cmd: "think", label: "Berpikir" },
  { idx: 17, cmd: "cry", label: "Menangis" },
  { idx: 18, cmd: "tired", label: "Lelah" },
  { idx: 19, cmd: "sleep", label: "Tidur" },
  { idx: 20, cmd: "lay", label: "Berbaring" },
  { idx: 21, cmd: "pushup", label: "Push Up" },
  { idx: 22, cmd: "situp", label: "Sit Up" },
  { idx: 23, cmd: "stretch", label: "Peregangan" },
  { idx: 24, cmd: "bow", label: "Membungkuk" },
  { idx: 25, cmd: "point", label: "Menunjuk" },
  { idx: 26, cmd: "talk", label: "Berbicara" },
  { idx: 27, cmd: "phone", label: "Telepon" },
  { idx: 28, cmd: "drink", label: "Minum" },
  { idx: 29, cmd: "eat", label: "Makan" },
  { idx: 30, cmd: "fix", label: "Memperbaiki" },
  { idx: 31, cmd: "medic", label: "Periksa Medis" }
];

export const RADIAL_EMOTES = EMOTE_CATALOG;

export function filterEmotes(listOrCat, query) {
  const list = Array.isArray(listOrCat) ? listOrCat : EMOTE_CATALOG;
  const q = String(query || "").trim().toLowerCase();
  if (!q) return list;
  return list.filter((e) => e.label.toLowerCase().includes(q) || e.cmd.toLowerCase().includes(q));
}

export function renderEmoteButtonElement(doc, em, onClick) {
  const btn = doc.createElement("button");
  btn.className = "em-btn";
  if (typeof btn.setAttribute === "function") btn.setAttribute("type", "button");

  const nameEl = doc.createElement("span");
  nameEl.className = "em-btn-name";
  nameEl.textContent = String(em.label || "");

  const cmdEl = doc.createElement("span");
  cmdEl.className = "em-btn-cmd";
  cmdEl.textContent = `/e ${String(em.cmd || "")}`;

  btn.appendChild(nameEl);
  btn.appendChild(cmdEl);
  if (typeof onClick === "function" && typeof btn.addEventListener === "function") {
    btn.addEventListener("click", onClick);
  }
  return btn;
}

/**
 * Membangun daftar node Radial Menu (F1) sesuai referensi HTML FiveM + Panel Duty Fraksi:
 * - On Foot: Docs, Reload Skin, Billing, Toggle Property Blips (+ Panel Duty Fraksi jika anggota faksi)
 * - In Vehicle: Billing, Vehicle (Kelola Kendaraan), Toggle Property Blips (+ Panel Duty Fraksi jika anggota faksi)
 */
export function buildRadialActionItems(state) {
  const st = state || {};
  const items = st.inVehicle
    ? [
        { id: "open_billing", label: "Billing", icon: "billing" },
        { id: "open_vehctrl", label: "Vehicle", icon: "vehicle" },
        { id: "toggle_blips", label: "Toggle Property Blips", icon: "blips" }
      ]
    : [
        { id: "open_docs", label: "Docs", icon: "docs" },
        { id: "reload_skin", label: "Reload Skin", icon: "reload" },
        { id: "open_billing", label: "Billing", icon: "billing" },
        { id: "toggle_blips", label: "Toggle Property Blips", icon: "blips" }
      ];

  if (st.hasFaction) {
    items.push({ id: "open_faction", label: "Panel Duty Fraksi", icon: "faction" });
  }
  return items;
}

const SVG_NS = "http://www.w3.org/2000/svg";

function makeSvgIcon(iconName) {
  const svg = document.createElementNS(SVG_NS, "svg");
  svg.setAttribute("viewBox", "0 0 24 24");
  svg.setAttribute("fill", "none");
  svg.setAttribute("stroke", "currentColor");
  svg.setAttribute("stroke-width", "1.9");
  svg.setAttribute("stroke-linecap", "round");
  svg.setAttribute("stroke-linejoin", "round");

  const add = (tag, attrs) => {
    const el = document.createElementNS(SVG_NS, tag);
    for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, String(v));
    svg.appendChild(el);
  };

  if (iconName === "docs") {
    add("path", { d: "M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z" });
    add("polyline", { points: "14 2 14 8 20 8" });
    add("line", { x1: 16, y1: 13, x2: 8, y2: 13 });
    add("line", { x1: 16, y1: 17, x2: 8, y2: 17 });
  } else if (iconName === "reload") {
    add("polyline", { points: "23 4 23 10 17 10" });
    add("polyline", { points: "1 20 1 14 7 14" });
    add("path", { d: "M3.51 9a9 9 0 0 1 14.85-3.36L23 10M1 14l4.64 4.36A9 9 0 0 0 20.49 15" });
  } else if (iconName === "billing") {
    add("rect", { x: 4, y: 2, width: 16, height: 20, rx: 2 });
    add("line", { x1: 8, y1: 7, x2: 16, y2: 7 });
    add("line", { x1: 8, y1: 11, x2: 16, y2: 11 });
    add("line", { x1: 8, y1: 15, x2: 12, y2: 15 });
  } else if (iconName === "blips") {
    add("circle", { cx: 12, cy: 12, r: 8 });
    add("circle", { cx: 12, cy: 12, r: 2.5 });
  } else if (iconName === "vehicle") {
    add("path", { d: "M19 17h2c.6 0 1-.4 1-1v-3c0-.9-.7-1.7-1.5-1.9C18.7 10.6 16 10 16 10s-1.3-1.4-2.2-2.3c-.5-.4-1.1-.7-1.8-.7H5c-.6 0-1.1.4-1.4.9l-1.4 2.9A3.7 3.7 0 0 0 2 12v4c0 .6.4 1 1 1h2" });
    add("circle", { cx: 7, cy: 17, r: 2 });
    add("path", { d: "M9 17h6" });
    add("circle", { cx: 17, cy: 17, r: 2 });
  } else if (iconName === "faction") {
    add("path", { d: "M12 2l7 4v6c0 5-3.5 8.5-7 10-3.5-1.5-7-5-7-10V6l7-4z" });
    add("polyline", { points: "9 12 11 14 15 10" });
  } else {
    add("circle", { cx: 12, cy: 12, r: 3 });
  }
  return svg;
}

if (typeof document !== "undefined") {
  const cef = createCefBridge();
  const radialView = document.getElementById("radialView");
  const emotesView = document.getElementById("emotesView");
  const centerTitle = document.getElementById("centerTitle");
  const centerSubtitle = document.getElementById("centerSubtitle");
  const itemsLayer = document.getElementById("radialItemsLayer");
  const radialCenterBtn = document.getElementById("radialCenterBtn");
  const btnStopAnim = document.getElementById("btnStopAnim");
  const btnCloseEmotes = document.getElementById("btnCloseEmotes");
  const emoteSearch = document.getElementById("emoteSearch");
  const emoteGrid = document.getElementById("emoteGrid");

  let currentState = { openMode: "radial", inVehicle: false, hasFaction: false };

  function setCenter(title, sub) {
    if (centerTitle) centerTitle.textContent = title;
    if (centerSubtitle) centerSubtitle.textContent = sub;
  }

  function renderRadial() {
    if (!itemsLayer) return;
    itemsLayer.textContent = "";
    const items = buildRadialActionItems(currentState);
    const cx = 134;
    const cy = 134;
    const radius = 94;
    const count = items.length;

    items.forEach((item, index) => {
      const angleDeg = -90 + (360 / count) * index;
      const angleRad = (angleDeg * Math.PI) / 180;
      const x = cx + radius * Math.cos(angleRad);
      const y = cy + radius * Math.sin(angleRad);

      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "radial-node";
      btn.style.left = `${x.toFixed(1)}px`;
      btn.style.top = `${y.toFixed(1)}px`;
      btn.title = item.label;
      btn.appendChild(makeSvgIcon(item.icon));

      btn.addEventListener("mouseenter", () => {
        setCenter(item.label, "Select");
      });
      btn.addEventListener("mouseleave", () => {
        setCenter("Radial", "Esc to close");
      });
      btn.addEventListener("click", () => {
        cef.emit("radial:action", item.id);
      });
      itemsLayer.appendChild(btn);
    });
    setCenter("Radial", "Esc to close");
  }

  function renderEmotes() {
    if (!emoteGrid) return;
    emoteGrid.textContent = "";
    const list = filterEmotes(EMOTE_CATALOG, emoteSearch ? emoteSearch.value : "");
    for (const em of list) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "em-btn";

      const nameEl = document.createElement("span");
      nameEl.className = "em-btn-name";
      nameEl.textContent = em.label;

      const cmdEl = document.createElement("span");
      cmdEl.className = "em-btn-cmd";
      cmdEl.textContent = `/e ${em.cmd}`;

      btn.appendChild(nameEl);
      btn.appendChild(cmdEl);
      btn.addEventListener("click", () => {
        cef.emit("radial:emote", em.idx);
      });
      emoteGrid.appendChild(btn);
    }
  }

  function applyViewMode() {
    const isEmotes = currentState.openMode === "emotes";
    if (radialView) radialView.classList.toggle("is-hidden", isEmotes);
    if (emotesView) emotesView.classList.toggle("is-hidden", !isEmotes);
    if (isEmotes) {
      renderEmotes();
      if (emoteSearch) emoteSearch.focus();
    } else {
      renderRadial();
    }
  }

  if (radialCenterBtn) {
    radialCenterBtn.addEventListener("click", () => cef.emit("radial:close"));
  }
  if (btnCloseEmotes) {
    btnCloseEmotes.addEventListener("click", () => cef.emit("radial:close"));
  }
  if (btnStopAnim) {
    btnStopAnim.addEventListener("click", () => cef.emit("radial:action", "stop_anim"));
  }
  if (emoteSearch) {
    emoteSearch.addEventListener("input", renderEmotes);
  }

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      cef.emit("radial:close");
    }
  });

  cef.on("radial:state", (raw) => {
    try {
      const parsed = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (parsed && typeof parsed === "object") {
        currentState = Object.assign({}, currentState, parsed);
        applyViewMode();
      }
    } catch (_err) {
      // ignore malformed payload
    }
  });

  cef.on("cef:escape_menu", (visible) => {
    if (visible === true || visible === "1" || visible === 1) {
      cef.emit("radial:close");
    }
  });

  applyViewMode();
  cef.emit("radial:ui_ready");
}
