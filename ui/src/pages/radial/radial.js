/**
 * Radial Menu & 32 Emotes Controller — Kota Impian Roleplay (BROWSER_ID_RADIAL = 1015)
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

function initRadialApp() {
  const els = {
    closeBtn: document.getElementById("closeBtn"),
    stopAnimQuickBtn: document.getElementById("stopAnimQuickBtn"),
    quickGrid: document.getElementById("quickActionsGrid"),
    emoteCatPills: document.getElementById("emoteCatPills"),
    emoteSearchInput: document.getElementById("emoteSearchInput"),
    emotesGrid: document.getElementById("emotesGrid"),
  };

  let state = { inVehicle: false, hasFaction: false, hasJob: false, helmetOn: false, hideWeapons: false };
  let activeCat = "all";

  function buildQuickActions() {
    const actions = [
      { id: "open_phone", code: "HP", title: "Smartphone", sub: "SMS, Telp, 911, Kicau & GPS" },
      { id: "open_inv", code: "TAS", title: "Tas Inventory", sub: "Kelola barang & slot cepat" },
      { id: "open_wardrobe", code: "SKIN", title: "Wardrobe & Toys", sub: "Lemari baju & aksesoris badan" },
      { id: "show_id", code: "KTP", title: "Tunjukkan Identitas", sub: "KTP, SIM, BPJS ke warga sekitar" },
      { id: "open_faction", code: "FAKSI", title: "Panel Duty Faksi", sub: "Buka panel dinas faksi Anda", disabled: !state.hasFaction },
      { id: "open_job", code: "KERJA", title: "Disnaker & Kerja", sub: "Info pekerjaan & GPS kerja" },
      { id: "toggle_helmet", code: "HELM", title: state.helmetOn ? "Lepas Helm" : "Pasang Helm", sub: "Helm pengaman motor" },
      { id: "toggle_weapons", code: "SENJATA", title: state.hideWeapons ? "Tampil Senjata" : "Sembunyi Senjata", sub: "Visual senjata di badan" },
      { id: "veh_engine", code: "MESIN", title: "Mesin Kendaraan", sub: "Nyalakan / matikan mesin (/en)", disabled: !state.inVehicle },
      { id: "veh_lights", code: "LAMPU", title: "Lampu Kendaraan", sub: "Nyalakan / matikan lampu", disabled: !state.inVehicle },
      { id: "veh_lock", code: "KUNCI", title: "Kunci Kendaraan", sub: "Kunci / buka pintu kendaraan" },
      { id: "veh_seatbelt", code: "SABUK", title: "Sabuk Pengaman", sub: "Pasang / lepas seatbelt", disabled: !state.inVehicle },
    ];

    els.quickGrid.replaceChildren();
    for (const a of actions) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "rad-tile";
      btn.disabled = Boolean(a.disabled);
      const c = document.createElement("span");
      c.className = "rad-tile-code";
      c.textContent = a.code;
      const t = document.createElement("span");
      t.className = "rad-tile-title";
      t.textContent = a.title;
      const s = document.createElement("span");
      s.className = "rad-tile-sub";
      s.textContent = a.sub;
      btn.append(c, t, s);
      btn.addEventListener("click", () => emitCef("radial:action", a.id));
      els.quickGrid.appendChild(btn);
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

  document.querySelectorAll(".rad-tab").forEach((t) => {
    t.addEventListener("click", () => {
      const mode = t.dataset.mode;
      document.querySelectorAll(".rad-tab").forEach((b) => b.classList.toggle("is-active", b === t));
      document.querySelectorAll(".rad-view").forEach((v) => v.classList.toggle("is-active", v.id === `mode-${mode}`));
    });
  });

  const closeRad = () => emitCef("radial:close");
  els.closeBtn.addEventListener("click", closeRad);
  els.stopAnimQuickBtn.addEventListener("click", () => emitCef("radial:action", "stop_anim"));
  els.emoteSearchInput.addEventListener("input", renderEmotes);

  onCef("radial:state", (raw) => {
    try {
      const d = JSON.parse(raw);
      if (d) {
        state = {
          inVehicle: Boolean(d.inVehicle),
          hasFaction: Boolean(d.hasFaction),
          hasJob: Boolean(d.hasJob),
          helmetOn: Boolean(d.helmetOn),
          hideWeapons: Boolean(d.hideWeapons),
        };
      }
      buildQuickActions();
    } catch {}
  });
  onCef("cef:escape_menu", closeRad);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      closeRad();
    }
  });

  buildQuickActions();
  renderEmotes();
  emitCef("radial:ui_ready");

  if (!isCefRuntime()) {
    simulateServerEvent("radial:state", JSON.stringify({ inVehicle: true, hasFaction: true, hasJob: true, helmetOn: false, hideWeapons: false }));
  }
}

if (typeof document !== "undefined") {
  initRadialApp();
}
