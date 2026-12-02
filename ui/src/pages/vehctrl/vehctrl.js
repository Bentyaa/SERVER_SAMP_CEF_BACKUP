/**
 * Vehicle Control Menu — Kota Impian Roleplay (0 innerHTML, 100% XSS-safe)
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

const SVG_NS = "http://www.w3.org/2000/svg";

function makeIcon(name) {
  const svg = document.createElementNS(SVG_NS, "svg");
  svg.setAttribute("viewBox", "0 0 24 24");
  svg.setAttribute("fill", "none");
  svg.setAttribute("stroke", "currentColor");
  svg.setAttribute("stroke-width", "1.8");
  svg.setAttribute("stroke-linecap", "round");
  svg.setAttribute("stroke-linejoin", "round");
  const add = (tag, attrs) => {
    const el = document.createElementNS(SVG_NS, tag);
    for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, String(v));
    svg.appendChild(el);
  };

  if (name === "car") {
    add("path", { d: "M19 17h2c.6 0 1-.4 1-1v-3c0-.9-.7-1.7-1.5-1.9C18.7 10.6 16 10 16 10s-1.3-1.4-2.2-2.3c-.5-.4-1.1-.7-1.8-.7H5c-.6 0-1.1.4-1.4.9l-1.4 2.9A3.7 3.7 0 0 0 2 12v4c0 .6.4 1 1 1h2" });
    add("circle", { cx: 7, cy: 17, r: 2 });
    add("path", { d: "M9 17h6" });
    add("circle", { cx: 17, cy: 17, r: 2 });
  } else if (name === "engine") {
    add("path", { d: "M18.36 6.64a9 9 0 1 1-12.73 0" });
    add("line", { x1: 12, y1: 2, x2: 12, y2: 12 });
  } else if (name === "door") {
    add("path", { d: "M6 4h9l3 5v11H6V4z" });
    add("path", { d: "M9 8h5v4H9z" });
    add("line", { x1: 14, y1: 15, x2: 16, y2: 15 });
  } else if (name === "hood") {
    add("path", { d: "M3 16h18v2a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1v-2z" });
    add("path", { d: "M4 16l4-6 9 2" });
  } else if (name === "trunk") {
    add("path", { d: "M21 16V8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16z" });
    add("line", { x1: 12, y1: 22, x2: 12, y2: 12 });
  } else if (name === "window") {
    add("path", { d: "M8 7l4-4 4 4" });
    add("path", { d: "M12 3v18" });
    add("path", { d: "M16 17l-4 4-4-4" });
  } else if (name === "driver") {
    add("circle", { cx: 12, cy: 12, r: 9 });
    add("circle", { cx: 12, cy: 12, r: 2.5 });
    add("line", { x1: 12, y1: 3, x2: 12, y2: 9.5 });
  } else if (name === "passenger") {
    add("path", { d: "M7 16v-5a3 3 0 0 1 3-3h4a3 3 0 0 1 3 3v5" });
    add("path", { d: "M5 16h14v2H5z" });
  } else if (name === "lights") {
    add("circle", { cx: 12, cy: 12, r: 4 });
    add("line", { x1: 12, y1: 2, x2: 12, y2: 5 });
    add("line", { x1: 12, y1: 19, x2: 12, y2: 22 });
    add("line", { x1: 4.93, y1: 4.93, x2: 7.05, y2: 7.05 });
    add("line", { x1: 16.95, y1: 16.95, x2: 19.07, y2: 19.07 });
  } else if (name === "seatbelt") {
    add("path", { d: "M12 2l7 4v6c0 5-3.5 8.5-7 10-3.5-1.5-7-5-7-10V6l7-4z" });
    add("line", { x1: 9, y1: 9, x2: 15, y2: 15 });
  } else if (name === "lock") {
    add("rect", { x: 5, y: 11, width: 14, height: 10, rx: 2 });
    add("path", { d: "M8 11V7a4 4 0 0 1 8 0v4" });
  } else if (name === "alarm") {
    add("path", { d: "M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z" });
    add("line", { x1: 12, y1: 9, x2: 12, y2: 13 });
    add("line", { x1: 12, y1: 17, x2: 12.01, y2: 17 });
  } else if (name === "helmet") {
    add("path", { d: "M4 14a8 8 0 0 1 16 0v3H4v-3z" });
    add("line", { x1: 12, y1: 11, x2: 20, y2: 11 });
  }
  return svg;
}

export const LAYOUT_PRESETS = {
  "4seat": {
    doors: [
      { index: 0, label: "Pintu Depan Kiri", icon: "door" },
      { index: 1, label: "Pintu Depan Kanan", icon: "door" },
      { index: 2, label: "Pintu Belakang Kiri", icon: "door" },
      { index: 3, label: "Pintu Belakang Kanan", icon: "door" },
      { index: 4, label: "Kap Mesin (Hood)", icon: "hood" },
      { index: 5, label: "Bagasi (Trunk)", icon: "trunk" }
    ],
    windows: [
      { index: 0, label: "Jendela Depan Kiri" },
      { index: 1, label: "Jendela Depan Kanan" },
      { index: 2, label: "Jendela Belakang Kiri" },
      { index: 3, label: "Jendela Belakang Kanan" }
    ],
    seats: [
      { index: 0, label: "Pengemudi", icon: "driver" },
      { index: 1, label: "Penumpang Depan", icon: "passenger" },
      { index: 2, label: "Belakang Kiri", icon: "passenger" },
      { index: 3, label: "Belakang Kanan", icon: "passenger" }
    ]
  },
  "2seat": {
    doors: [
      { index: 0, label: "Pintu Kiri", icon: "door" },
      { index: 1, label: "Pintu Kanan", icon: "door" },
      { index: 4, label: "Kap Mesin (Hood)", icon: "hood" },
      { index: 5, label: "Bagasi (Trunk)", icon: "trunk" }
    ],
    windows: [
      { index: 0, label: "Jendela Kiri" },
      { index: 1, label: "Jendela Kanan" }
    ],
    seats: [
      { index: 0, label: "Pengemudi", icon: "driver" },
      { index: 1, label: "Penumpang", icon: "passenger" }
    ]
  },
  bike: {
    doors: [],
    windows: [],
    seats: [
      { index: 0, label: "Pengendara", icon: "driver" },
      { index: 1, label: "Pembonceng", icon: "passenger" }
    ]
  }
};

if (typeof document !== "undefined") {
  const cef = createCefBridge();
  const panelEl = document.getElementById("vehMenuNui");
  const vehIconBadge = document.getElementById("vehIconBadge");
  const engineCardIcon = document.getElementById("engineCardIcon");
  if (vehIconBadge) vehIconBadge.appendChild(makeIcon("car"));
  if (engineCardIcon) engineCardIcon.appendChild(makeIcon("engine"));

  const state = {
    vehicleType: "4seat",
    modelName: "Kendaraan",
    plate: "-",
    engine: false,
    lights: false,
    alarm: false,
    locked: false,
    seatbelt: false,
    helmet: false,
    seat: 0,
    doors: [0, 0, 0, 0, 0, 0],
    windows: [0, 0, 0, 0]
  };

  function render() {
    const preset = LAYOUT_PRESETS[state.vehicleType] || LAYOUT_PRESETS["4seat"];
    document.getElementById("vehModelName").textContent = state.modelName || "Kendaraan";
    document.getElementById("vehPlateText").textContent = state.plate || "-";

    const engineCard = document.getElementById("btnEngineCard");
    engineCard.classList.toggle("on", Boolean(state.engine));
    document.getElementById("engineCardStatus").textContent = state.engine ? "On" : "Off";
    document.getElementById("metaEngine").textContent = state.engine ? "engine on" : "engine off";

    const seatObj = preset.seats.find((s) => s.index === state.seat) || preset.seats[0];
    document.getElementById("summarySeat").textContent = seatObj.label;
    document.getElementById("metaSeat").textContent = seatObj.label.toLowerCase();
    document.getElementById("summaryLights").textContent = state.lights ? "On" : "Off";
    document.getElementById("summaryLock").textContent = state.locked ? "Terkunci" : "Terbuka";

    // Doors
    const groupDoors = document.getElementById("groupDoors");
    const doorsGrid = document.getElementById("doorsGrid");
    doorsGrid.textContent = "";
    if (preset.doors.length === 0) {
      groupDoors.style.display = "none";
      document.getElementById("summaryDoors").textContent = "N/A";
    } else {
      groupDoors.style.display = "flex";
      const openCnt = preset.doors.filter((d) => Boolean(state.doors[d.index])).length;
      document.getElementById("summaryDoors").textContent = `${openCnt} terbuka`;
      document.getElementById("metaDoors").textContent = `${openCnt} terbuka`;
      preset.doors.forEach((d) => {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = "ctrl-btn" + (state.doors[d.index] ? " open-active" : "");
        btn.title = d.label;
        const dot = document.createElement("span");
        dot.className = "status-dot";
        btn.appendChild(dot);
        btn.appendChild(makeIcon(d.icon));
        btn.addEventListener("click", () => cef.emit("vehctrl:toggle_door", d.index));
        doorsGrid.appendChild(btn);
      });
    }

    // Windows
    const groupWindows = document.getElementById("groupWindows");
    const windowsGrid = document.getElementById("windowsGrid");
    windowsGrid.textContent = "";
    if (preset.windows.length === 0) {
      groupWindows.style.display = "none";
      document.getElementById("summaryWindows").textContent = "N/A";
    } else {
      groupWindows.style.display = "flex";
      const downCnt = preset.windows.filter((w) => Boolean(state.windows[w.index])).length;
      document.getElementById("summaryWindows").textContent = `${downCnt} turun`;
      document.getElementById("metaWindows").textContent = `${downCnt} turun`;
      preset.windows.forEach((w) => {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = "ctrl-btn" + (state.windows[w.index] ? " open-active" : "");
        btn.title = w.label;
        const dot = document.createElement("span");
        dot.className = "status-dot";
        btn.appendChild(dot);
        btn.appendChild(makeIcon("window"));
        btn.addEventListener("click", () => cef.emit("vehctrl:toggle_window", w.index));
        windowsGrid.appendChild(btn);
      });
    }

    // Seats
    const seatsGrid = document.getElementById("seatsGrid");
    seatsGrid.textContent = "";
    preset.seats.forEach((s) => {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "ctrl-btn" + (s.index === state.seat ? " seat-active" : "");
      btn.title = s.label;
      btn.appendChild(makeIcon(s.icon));
      btn.addEventListener("click", () => cef.emit("vehctrl:switch_seat", s.index));
      seatsGrid.appendChild(btn);
    });

    // Controls
    const controlsGrid = document.getElementById("controlsGrid");
    controlsGrid.textContent = "";
    const ctrls = [
      { id: "engine", title: "Mesin ON/OFF", icon: "engine", active: state.engine, cls: "ctrl-active-green", isEngine: true },
      { id: "lights", title: "Lampu Utama", icon: "lights", active: state.lights, cls: "ctrl-active-amber" },
      { id: "seatbelt", title: "Sabuk Pengaman", icon: "seatbelt", active: state.seatbelt, cls: "ctrl-active-green" },
      { id: "helmet", title: "Helm Motor", icon: "helmet", active: state.helmet, cls: "ctrl-active-green" },
      { id: "lock", title: "Kunci Kendaraan (L)", icon: "lock", active: state.locked, cls: "open-active" },
      { id: "alarm", title: "Hazard / Alarm", icon: "alarm", active: state.alarm, cls: "ctrl-active-amber" }
    ];
    ctrls.forEach((c) => {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "ctrl-btn" + (c.active ? ` ${c.cls}` : "");
      btn.title = c.title;
      btn.appendChild(makeIcon(c.icon));
      btn.addEventListener("click", () => {
        if (c.isEngine) cef.emit("vehctrl:toggle_engine");
        else cef.emit("vehctrl:control", c.id);
      });
      controlsGrid.appendChild(btn);
    });
  }

  document.getElementById("btnEngineCard").addEventListener("click", () => cef.emit("vehctrl:toggle_engine"));
  document.getElementById("btnCloseVeh").addEventListener("click", () => cef.emit("vehctrl:close"));

  document.addEventListener("mousedown", (e) => {
    if (panelEl && !panelEl.contains(e.target)) panelEl.classList.add("see-through");
    else if (panelEl) panelEl.classList.remove("see-through");
  });
  document.addEventListener("contextmenu", (e) => {
    e.preventDefault();
    if (panelEl) panelEl.classList.remove("see-through");
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") cef.emit("vehctrl:close");
  });

  cef.on("vehctrl:state", (raw) => {
    try {
      const parsed = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (parsed && typeof parsed === "object") {
        Object.assign(state, parsed);
        render();
      }
    } catch (_err) {
      // ignore
    }
  });

  render();
  cef.emit("vehctrl:ui_ready");
}
