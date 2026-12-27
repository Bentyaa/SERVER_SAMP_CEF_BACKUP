/**
 * Radial Menu (F1) & Panel Emote (F3) — EVOSTATE Roleplay
 * 0 innerHTML (100% DOM + SVG createElementNS), 0 backdrop-filter.
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

export const EMOTE_CATALOG = [
  { idx: 0, cmd: "lambai", label: "Lambai Tangan" },
  { idx: 1, cmd: "hormat", label: "Hormat Tegas" },
  { idx: 2, cmd: "angguk", label: "Mengangguk" },
  { idx: 3, cmd: "tawa", label: "Tertawa Lepas" },
  { idx: 4, cmd: "salam", label: "Sapaan Hangat" },
  { idx: 5, cmd: "chat", label: "Ngobrol Santai" },
  { idx: 6, cmd: "nangis", label: "Menangis" },
  { idx: 7, cmd: "sorak", label: "Sorak Gembira" },
  { idx: 8, cmd: "duduk", label: "Duduk Santai" },
  { idx: 9, cmd: "duduk2", label: "Duduk Ngobrol" },
  { idx: 10, cmd: "santai", label: "Rebahan Pantai" },
  { idx: 11, cmd: "santai2", label: "Duduk Taman" },
  { idx: 12, cmd: "turu", label: "Tidur Pulas" },
  { idx: 13, cmd: "lelah", label: "Kelelahan" },
  { idx: 14, cmd: "pikir", label: "Berpikir Keras" },
  { idx: 15, cmd: "tunggu", label: "Menunggu" },
  { idx: 16, cmd: "liptang", label: "Lipat Tangan" },
  { idx: 17, cmd: "liptang2", label: "Berdiri Santai" },
  { idx: 18, cmd: "rokok", label: "Merokok Santai" },
  { idx: 19, cmd: "jam", label: "Lihat Jam Tangan" },
  { idx: 20, cmd: "garuk", label: "Menggaruk" },
  { idx: 21, cmd: "mabok", label: "Jalan Sempoyongan" },
  { idx: 22, cmd: "muntah", label: "Mual / Muntah" },
  { idx: 23, cmd: "yoga", label: "Tai Chi / Yoga" },
  { idx: 24, cmd: "olahraga", label: "Shadow Boxing" },
  { idx: 25, cmd: "rap", label: "Gaya Rap 1" },
  { idx: 26, cmd: "rap2", label: "Gaya Rap 2" },
  { idx: 27, cmd: "dansa", label: "Dansa Pesta 1" },
  { idx: 28, cmd: "dansa2", label: "Dansa Pesta 2" },
  { idx: 29, cmd: "handsup", label: "Angkat Tangan" },
  { idx: 30, cmd: "periksa", label: "Jongkok Periksa" },
  { idx: 31, cmd: "tulis", label: "Mencatat Dokumen" }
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
 * Membangun daftar node Radial Menu (F1) sesuai referensi HTML + Panel Duty Fraksi:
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

  const categories = {
    Semua: EMOTE_CATALOG.map(item => item.idx),
    Sosial: [0,1,2,4,5,7,29],
    Santai: [8,9,10,11,12,15,16,17,18],
    Tarian: [25,26,27,28],
    Ekspresi: [3,6,13,14,19,20],
    Aktivitas: [21,22,23,24,30,31],
  };
  const favorites = new Set();
  const favoriteKey = "evostate.emotes.favorites";
  try {
    const saved = JSON.parse(localStorage.getItem(favoriteKey));
    if (Array.isArray(saved)) for (const index of saved) {
      if (categories.Semua.includes(index)) favorites.add(index);
    }
  } catch {}
  let category = "Semua";
  const tabs = document.getElementById("emCategories");
  for (const name of Object.keys(categories)) {
    const tab = document.createElement("button");
    tab.textContent = name;
    tab.onclick = () => { category = name; renderEmotes(); };
    tabs.appendChild(tab);
  }

  // Coordinates for left hand, right hand, left and right foot in the preview.
  const poses = [
    [9,10,45,43],[26,10,42,47],[22,36,38,36],[23,33,37,33],
    [9,10,45,43],[10,27,49,32],[26,12,34,12],[3,4,57,4],
    [20,41,40,41,12,63,47,63],[18,52,42,52,40,62,20,62],[16,46,44,46],[18,52,42,52,40,62,20,62],
    [35,15,36,14],[17,36,43,36],[29,18,22,33],[17,45,41,37,24,74,49,72],
    [39,30,21,30],[17,45,41,37,24,74,49,72],[25,14,43,45],[29,18,22,33],
    [29,10,42,45],[4,21,56,21,10,72,49,72],[17,36,43,36],[30,1,30,1],
    [30,24,30,24],[5,8,54,29,9,70,43,65],[14,43,48,3,22,62,50,74],[4,21,56,21,10,72,49,72],
    [12,4,48,4,22,74,45,57],[7,6,53,6],[20,48,45,43,12,65,45,61],[12,40,18,44,22,60,47,73],
  ];
  function poseIcon(index) {
    const [x,y,u,v,l=21,b=74,r=39,h=74] = poses[index];
    const svg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
    svg.setAttribute("viewBox", "0 -5 60 86");
    svg.setAttribute("aria-hidden", "true");
    const path = document.createElementNS(svg.namespaceURI, "path");
    path.setAttribute("d", "M30 9v2 M30 21V43 M30 43L"+l+" "+b+" M30 43L"+r+" "+h+
      " M"+x+" "+y+"L20 23H40L"+u+" "+v);
    const head = document.createElementNS(svg.namespaceURI, "circle");
    head.setAttribute("cx", "30");
    head.setAttribute("cy", "10");
    head.setAttribute("r", "4");
    const body = document.createElementNS(svg.namespaceURI, "path");
    body.setAttribute("d", "M20 21 Q30 17 40 21 L36 39 Q30 44 24 39Z");
    body.setAttribute("fill", "currentColor");
    body.setAttribute("stroke-width", "2");
    svg.append(path, body, head);
    return svg;
  }
  function renderEmotes() {
    emoteGrid.replaceChildren();
    for (const tab of tabs.children) tab.setAttribute("aria-pressed", String(tab.textContent === category));
    const list = filterEmotes(EMOTE_CATALOG, emoteSearch.value).filter(em => categories[category].includes(em.idx));
    if (!list.length) emoteGrid.textContent = "Emote tidak ditemukan";
    const saved = document.getElementById("emFavorites");
    saved.replaceChildren();
    const play = em => cef.emit("radial:emote", em.idx);
    for (const em of EMOTE_CATALOG.filter(item => favorites.has(item.idx))) {
      const shortcut = document.createElement("button");
      shortcut.textContent = em.label;
      shortcut.onclick = () => play(em);
      saved.appendChild(shortcut);
    }
    for (const em of list) {
      const tile = document.createElement("article");
      const btn = document.createElement("button");
      btn.className = "em-btn";
      btn.textContent = em.label;
      const cmd = document.createElement("small");
      cmd.textContent = "/e " + em.cmd;
      btn.append(cmd, poseIcon(em.idx));
      btn.onclick = () => play(em);
      const star = document.createElement("button");
      star.className = "em-star";
      star.textContent = favorites.has(em.idx) ? "★" : "☆";
      star.setAttribute("aria-label", "Favorit " + em.label);
      star.setAttribute("aria-pressed", String(favorites.has(em.idx)));
      star.onclick = () => {
        if (favorites.has(em.idx)) favorites.delete(em.idx);
        else favorites.add(em.idx);
        try { localStorage.setItem(favoriteKey, JSON.stringify([...favorites])); } catch {}
        renderEmotes();
      };
      tile.append(btn, star);
      emoteGrid.appendChild(tile);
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
