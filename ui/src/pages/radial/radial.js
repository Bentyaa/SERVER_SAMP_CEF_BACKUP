/**
 * Radial Menu (F1), Panel Kelola Kendaraan (Khusus di dalam Kendaraan) & Panel 32 Emotes (F3)
 * Kota Impian Roleplay (BROWSER_ID_RADIAL = 1015)
 * - 100% Vanilla ES Modules, 0 innerHTML, 0 <select> native.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const RADIAL_EMOTES = Object.freeze([
  { idx: 0,  cmd: "lambai",   label: "Lambai Tangan",     cat: "sapaan" },
  { idx: 1,  cmd: "hormat",   label: "Hormat Tegas",      cat: "sapaan" },
  { idx: 2,  cmd: "angguk",   label: "Mengangguk",        cat: "sapaan" },
  { idx: 3,  cmd: "tawa",     label: "Tertawa Lepas",     cat: "sapaan" },
  { idx: 4,  cmd: "salam",    label: "Sapaan Hangat",     cat: "sapaan" },
  { idx: 5,  cmd: "chat",     label: "Ngobrol Santai",    cat: "sapaan" },
  { idx: 6,  cmd: "nangis",   label: "Menangis",          cat: "sapaan" },
  { idx: 7,  cmd: "sorak",    label: "Sorak Gembira",     cat: "sapaan" },
  { idx: 8,  cmd: "duduk",    label: "Duduk Santai",      cat: "duduk" },
  { idx: 9,  cmd: "duduk2",   label: "Duduk Ngobrol",     cat: "duduk" },
  { idx: 10, cmd: "santai",   label: "Rebahan Pantai",    cat: "duduk" },
  { idx: 11, cmd: "santai2",  label: "Duduk Taman",       cat: "duduk" },
  { idx: 12, cmd: "turu",     label: "Tidur Pulas",       cat: "duduk" },
  { idx: 13, cmd: "lelah",    label: "Kelelahan",         cat: "duduk" },
  { idx: 14, cmd: "pikir",    label: "Berpikir Keras",    cat: "duduk" },
  { idx: 15, cmd: "tunggu",   label: "Menunggu",          cat: "duduk" },
  { idx: 16, cmd: "liptang",  label: "Lipat Tangan",      cat: "gaya" },
  { idx: 17, cmd: "liptang2", label: "Berdiri Santai",    cat: "gaya" },
  { idx: 18, cmd: "rokok",    label: "Merokok Santai",    cat: "gaya" },
  { idx: 19, cmd: "jam",      label: "Lihat Jam Tangan",  cat: "gaya" },
  { idx: 20, cmd: "garuk",    label: "Menggaruk",         cat: "gaya" },
  { idx: 21, cmd: "mabok",    label: "Jalan Sempoyongan", cat: "gaya" },
  { idx: 22, cmd: "muntah",   label: "Mual / Muntah",     cat: "gaya" },
  { idx: 23, cmd: "yoga",     label: "Tai Chi / Yoga",    cat: "tari" },
  { idx: 24, cmd: "olahraga", label: "Shadow Boxing",     cat: "tari" },
  { idx: 25, cmd: "rap",      label: "Gaya Rap 1",        cat: "tari" },
  { idx: 26, cmd: "rap2",     label: "Gaya Rap 2",        cat: "tari" },
  { idx: 27, cmd: "dansa",    label: "Dansa Pesta 1",     cat: "tari" },
  { idx: 28, cmd: "dansa2",   label: "Dansa Pesta 2",     cat: "tari" },
  { idx: 29, cmd: "handsup",  label: "Angkat Tangan",     cat: "rp" },
  { idx: 30, cmd: "periksa",  label: "Jongkok Periksa",   cat: "rp" },
  { idx: 31, cmd: "tulis",    label: "Mencatat Dokumen",  cat: "rp" },
]);

const EMOTE_CATS = [
  { key: "all", label: "Semua (32)" },
  { key: "sapaan", label: "Sapaan" },
  { key: "duduk", label: "Duduk & Santai" },
  { key: "gaya", label: "Gaya & Sikap" },
  { key: "tari", label: "Olahraga & Tari" },
  { key: "rp", label: "Aksi RP" },
];

export function filterEmotes(cat = "all", query = "") {
  const q = String(query || "").trim().toLowerCase();
  return RADIAL_EMOTES.filter((e) => {
    if (cat !== "all" && e.cat !== cat) return false;
    if (q && !e.label.toLowerCase().includes(q) && !e.cmd.toLowerCase().includes(q)) return false;
    return true;
  });
}

export function renderEmoteButtonElement(doc, emote, onPick) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = "emote-btn";
  btn.setAttribute("role", "listitem");

  const name = doc.createElement("span");
  name.className = "emote-name";
  name.textContent = String(emote.label || "Emote");

  const cmd = doc.createElement("span");
  cmd.className = "emote-cmd";
  cmd.textContent = `/e ${emote.cmd}`;

  btn.append(name, cmd);
  btn.addEventListener("click", () => onPick && onPick(emote.idx));
  return btn;
}

export function buildRadialActionItems(st) {
  const items = [];
  // Menu Kelola Kendaraan HANYA muncul saat pemain berada di dalam kendaraan
  if (st.inVehicle) {
    items.push({
      id: "manage_vehicle",
      code: "KENDARAAN",
      title: "Kelola Kendaraan",
      sub: "Panel terpadu: Mesin, Lampu, Seatbelt, Helm, Kunci & Kap",
      isVehicleEntry: true,
    });
  }
  items.push(
    { id: "open_faction", code: "FAKSI", title: "Panel Duty Faksi", sub: "Buka panel dinas faksi resmi Anda", disabled: !st.hasFaction },
    { id: "open_job", code: "KERJA", title: "Disnaker & Kerja", sub: "Info pekerjaan & penanda GPS kerja" },
    { id: "toggle_weapons", code: "SENJATA", title: st.hideWeapons ? "Tampil Senjata" : "Sembunyi Senjata", sub: "Atur visual senjata di badan" },
    { id: "open_hud_settings", code: "HUD", title: "Pengaturan HUD", sub: "Ubah HUD Klasik / GTA VI (/hudsettings)" },
    { id: "call_911", code: "911", title: "Darurat 911", sub: "Kirim sinyal darurat cepat ke SAPD & EMS" },
    { id: "stop_anim", code: "ANIM", title: "Hentikan Animasi", sub: "Reset posisi animasi karakter (/stopanim)" },
  );
  return items;
}

function initRadialApp() {
  const els = {
    heading: document.getElementById("radHeading"),
    sub: document.getElementById("radSub"),
    closeBtn: document.getElementById("closeBtn"),
    stopAnimQuickBtn: document.getElementById("stopAnimQuickBtn"),
    modeQuick: document.getElementById("mode-quick"),
    modeVehicle: document.getElementById("mode-vehicle"),
    modeEmotes: document.getElementById("mode-emotes"),
    quickGrid: document.getElementById("quickActionsGrid"),
    vehBackBtn: document.getElementById("vehBackBtn"),
    vehModelBadge: document.getElementById("vehModelBadge"),
    vehRoleBadge: document.getElementById("vehRoleBadge"),
    vehGrid: document.getElementById("vehicleControlsGrid"),
    emoteCatPills: document.getElementById("emoteCatPills"),
    emoteSearchInput: document.getElementById("emoteSearchInput"),
    emotesGrid: document.getElementById("emotesGrid"),
  };

  let state = {
    openMode: "radial",
    inVehicle: false,
    isDriver: false,
    vehName: "",
    engineOn: false,
    lightsOn: false,
    seatbeltOn: false,
    helmetOn: false,
    locked: false,
    bootOpen: false,
    hasFaction: false,
    hasJob: false,
    hideWeapons: false,
  };
  let currentView = "quick"; // "quick" | "vehicle" | "emotes"
  let activeCat = "all";

  function applyView(viewName) {
    currentView = viewName;
    els.modeQuick.classList.toggle("is-active", viewName === "quick");
    els.modeVehicle.classList.toggle("is-active", viewName === "vehicle");
    els.modeEmotes.classList.toggle("is-active", viewName === "emotes");

    if (viewName === "emotes") {
      els.heading.textContent = "EMOTE & ANIMASI RP (F3)";
      els.sub.textContent = "32 animasi roleplay Kota Impian — Tekan F3 atau ESC untuk menutup";
    } else if (viewName === "vehicle") {
      els.heading.textContent = "PANEL KELOLA KENDARAAN";
      els.sub.textContent = "Kontrol terpadu Mesin, Lampu, Sabuk, Helm, Kunci (L) & Kap Bagasi";
    } else {
      els.heading.textContent = "RADIAL MENU (F1)";
      els.sub.textContent = "HP (M) · Tas (F2) · Emote (F3) · Wardrobe (K) · Kunci (L) · Kartu Identitas di Tas";
    }
  }

  function createTile(cfg, onClick) {
    const btn = document.createElement("button");
    btn.type = "button";
    let cls = "rad-tile";
    if (cfg.isVehicleEntry) cls += " rad-tile--vehicle-entry";
    if (cfg.isOn) cls += " rad-tile--on";
    btn.className = cls;
    btn.disabled = Boolean(cfg.disabled);

    const top = document.createElement("div");
    top.className = "rad-tile-top";

    const c = document.createElement("span");
    c.className = "rad-tile-code";
    c.textContent = cfg.code;
    top.appendChild(c);

    if (cfg.stateText) {
      const sp = document.createElement("span");
      sp.className = cfg.isOn ? "rad-state-pill is-on" : "rad-state-pill";
      sp.textContent = cfg.stateText;
      top.appendChild(sp);
    }

    const t = document.createElement("span");
    t.className = "rad-tile-title";
    t.textContent = cfg.title;

    const s = document.createElement("span");
    s.className = "rad-tile-sub";
    s.textContent = cfg.sub;

    btn.append(top, t, s);
    btn.addEventListener("click", onClick);
    return btn;
  }

  function buildQuickActions() {
    const actions = buildRadialActionItems(state);
    els.quickGrid.replaceChildren();
    for (const a of actions) {
      els.quickGrid.appendChild(createTile(a, () => {
        if (a.id === "manage_vehicle") {
          if (state.inVehicle) {
            buildVehicleControls();
            applyView("vehicle");
          }
          return;
        }
        emitCef("radial:action", a.id);
      }));
    }
  }

  function buildVehicleControls() {
    els.vehModelBadge.textContent = state.vehName ? state.vehName.toUpperCase() : "KENDARAAN";
    els.vehRoleBadge.textContent = state.isDriver ? "Posisi: Pengemudi" : "Posisi: Penumpang";

    const controls = [
      {
        id: "veh_engine",
        code: "MESIN",
        title: state.engineOn ? "Matikan Mesin" : "Nyalakan Mesin",
        sub: "Pintasan cepat: CTRL Kiri atau /en",
        stateText: state.engineOn ? "MENYALA" : "MATI",
        isOn: state.engineOn,
        disabled: !state.isDriver,
      },
      {
        id: "veh_lights",
        code: "LAMPU",
        title: state.lightsOn ? "Matikan Lampu" : "Nyalakan Lampu",
        sub: "Lampu utama kendaraan (/lampu)",
        stateText: state.lightsOn ? "MENYALA" : "MATI",
        isOn: state.lightsOn,
        disabled: !state.isDriver,
      },
      {
        id: "veh_seatbelt",
        code: "SABUK",
        title: state.seatbeltOn ? "Lepas Seatbelt" : "Pasang Seatbelt",
        sub: "Sabuk pengaman kabin (/seatbelt)",
        stateText: state.seatbeltOn ? "TERPASANG" : "LEPAS",
        isOn: state.seatbeltOn,
        disabled: false,
      },
      {
        id: "toggle_helmet",
        code: "HELM",
        title: state.helmetOn ? "Lepas Helm" : "Pasang Helm",
        sub: "Helm pengaman motor (/helm)",
        stateText: state.helmetOn ? "DIPAKAI" : "LEPAS",
        isOn: state.helmetOn,
        disabled: false,
      },
      {
        id: "veh_lock",
        code: "KUNCI",
        title: state.locked ? "Buka Kunci Pintu" : "Kunci Pintu",
        sub: "Pintasan cepat: Tombol L atau /sl",
        stateText: state.locked ? "TERKUNCI" : "TERBUKA",
        isOn: state.locked,
        disabled: false,
      },
      {
        id: "veh_boot",
        code: "BAGASI",
        title: state.bootOpen ? "Tutup Kap Bagasi" : "Buka Kap Bagasi",
        sub: "Buka/tutup kap belakang dari kabin",
        stateText: state.bootOpen ? "TERBUKA" : "TERTUTUP",
        isOn: state.bootOpen,
        disabled: !state.isDriver,
      },
    ];

    els.vehGrid.replaceChildren();
    for (const c of controls) {
      els.vehGrid.appendChild(createTile(c, () => emitCef("radial:action", c.id)));
    }
  }

  function renderEmotes() {
    els.emoteCatPills.replaceChildren();
    for (const c of EMOTE_CATS) {
      const chip = document.createElement("button");
      chip.type = "button";
      chip.className = c.key === activeCat ? "rad-chip is-active" : "rad-chip";
      chip.textContent = c.label;
      chip.addEventListener("click", () => {
        activeCat = c.key;
        renderEmotes();
      });
      els.emoteCatPills.appendChild(chip);
    }

    els.emotesGrid.replaceChildren();
    for (const em of filterEmotes(activeCat, els.emoteSearchInput.value)) {
      els.emotesGrid.appendChild(renderEmoteButtonElement(document, em, (idx) => emitCef("radial:emote", idx)));
    }
  }

  const closeRad = () => emitCef("radial:close");
  els.closeBtn.addEventListener("click", closeRad);
  els.stopAnimQuickBtn.addEventListener("click", () => emitCef("radial:action", "stop_anim"));
  els.vehBackBtn.addEventListener("click", () => applyView("quick"));
  els.emoteSearchInput.addEventListener("input", renderEmotes);

  onCef("radial:state", (raw) => {
    try {
      const d = JSON.parse(raw);
      if (d) {
        const prevMode = state.openMode;
        state = {
          openMode: d.openMode === "emotes" ? "emotes" : "radial",
          inVehicle: Boolean(d.inVehicle),
          isDriver: Boolean(d.isDriver),
          vehName: String(d.vehName || ""),
          engineOn: Boolean(d.engineOn),
          lightsOn: Boolean(d.lightsOn),
          seatbeltOn: Boolean(d.seatbeltOn),
          helmetOn: Boolean(d.helmetOn),
          locked: Boolean(d.locked),
          bootOpen: Boolean(d.bootOpen),
          hasFaction: Boolean(d.hasFaction),
          hasJob: Boolean(d.hasJob),
          hideWeapons: Boolean(d.hideWeapons),
        };
        buildQuickActions();
        buildVehicleControls();
        if (state.openMode === "emotes") {
          applyView("emotes");
        } else if (currentView === "vehicle" && state.inVehicle && prevMode === "radial") {
          applyView("vehicle");
        } else {
          applyView("quick");
        }
      }
    } catch {}
  });

  onCef("cef:escape_menu", closeRad);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      if (currentView === "vehicle") {
        applyView("quick");
        return;
      }
      closeRad();
    }
  });

  buildQuickActions();
  buildVehicleControls();
  renderEmotes();
  emitCef("radial:ui_ready");

  if (!isCefRuntime()) {
    simulateServerEvent("radial:state", JSON.stringify({
      openMode: "radial",
      inVehicle: true,
      isDriver: true,
      vehName: "Sultan",
      engineOn: true,
      lightsOn: false,
      seatbeltOn: true,
      helmetOn: false,
      locked: false,
      bootOpen: false,
      hasFaction: true,
      hasJob: true,
      hideWeapons: false,
    }));
  }
}

if (typeof document !== "undefined") {
  initRadialApp();
}
