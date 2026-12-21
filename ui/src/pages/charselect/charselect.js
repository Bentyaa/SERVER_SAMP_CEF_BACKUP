import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

const STARTER_SKINS = {
  1: [299, 101, 29, 60, 170, 240],
  2: [192, 56, 93, 141, 211, 233],
};

const accountSubtitle = document.getElementById("accountSubtitle");
const statusBox = document.getElementById("statusBox");
const listView = document.getElementById("listView");
const slotGrid = document.getElementById("slotGrid");
const createForm = document.getElementById("createForm");
const logoutBtn = document.getElementById("logoutBtn");
const backToListBtn = document.getElementById("backToListBtn");
const charNameInput = document.getElementById("charNameInput");
const genderSelect = document.getElementById("genderSelect");
const birthdateInput = document.getElementById("birthdateInput");
const originInput = document.getElementById("originInput");
const prevSkinBtn = document.getElementById("prevSkinBtn");
const nextSkinBtn = document.getElementById("nextSkinBtn");
const skinIdText = document.getElementById("skinIdText");
const skinIndexText = document.getElementById("skinIndexText");
const createSubmitBtn = document.getElementById("createSubmitBtn");
const mockBanner = document.getElementById("mockBanner");

let state = {
  accountName: "-",
  maxChars: 1,
  characters: [],
  skinIdx: 0,
  busy: false,
};

function formatCurrency(value) {
  const num = Number.parseInt(value, 10) || 0;
  return `$${num.toLocaleString("en-US")}`;
}

function setStatus(type, message) {
  statusBox.className = `status-box ${type}`;
  statusBox.textContent = message;
  statusBox.classList.remove("hidden");
}

function clearStatus() {
  statusBox.classList.add("hidden");
  statusBox.textContent = "";
}

function showView(viewName) {
  document.getElementById("spawnView").classList.toggle("hidden", viewName !== "spawn");
  const isCreate = viewName === "create";
  listView.classList.toggle("hidden", viewName !== "list");
  createForm.classList.toggle("hidden", !isCreate);
  if (isCreate) {
    updateSkinPreview();
    charNameInput.focus();
  }
}

function getCurrentSkinList() {
  const gender = Number.parseInt(genderSelect.value, 10) === 2 ? 2 : 1;
  return STARTER_SKINS[gender];
}

function updateSkinPreview() {
  const skins = getCurrentSkinList();
  state.skinIdx = ((state.skinIdx % skins.length) + skins.length) % skins.length;
  skinIdText.textContent = `Skin #${skins[state.skinIdx]}`;
  skinIndexText.textContent = `${state.skinIdx + 1} / ${skins.length}`;
}

function parseCharacterPayload(payload) {
  if (!payload || typeof payload !== "string") return [];
  return payload
    .split("|")
    .filter(Boolean)
    .map((entry) => {
      const [id, name, skin, level, cash, bank, gender, origin] = entry.split("~");
      return {
        id: Number.parseInt(id, 10) || 0,
        name: name || "Tanpa_Nama",
        skin: Number.parseInt(skin, 10) || 299,
        level: Number.parseInt(level, 10) || 1,
        cash: Number.parseInt(cash, 10) || 0,
        bank: Number.parseInt(bank, 10) || 0,
        gender: Number.parseInt(gender, 10) === 2 ? 2 : 1,
        origin: origin || "Los Santos",
      };
    });
}

function renderSlots() {
  accountSubtitle.textContent = state.characters.length ? "Profil kota" : "Buat karakter pertama Anda";
  slotGrid.textContent = "";

  for (let i = 0; i < state.maxChars; i += 1) {
    const ch = state.characters[i];
    const card = document.createElement("article");

    if (ch) {
      card.className = "slot-card";

      const top = document.createElement("div");
      const meta = document.createElement("div");
      meta.className = "slot-meta";

      const slotTag = document.createElement("span");
      slotTag.textContent = "Karakter aktif";
      const lvlTag = document.createElement("span");
      lvlTag.textContent = `Lv. ${ch.level} • Skin #${ch.skin}`;
      meta.append(slotTag, lvlTag);

      const h3 = document.createElement("h3");
      h3.className = "char-name";
      h3.textContent = ch.name.replaceAll("_", " ");

      const origin = document.createElement("p");
      origin.className = "char-origin";
      origin.textContent = `${ch.gender === 2 ? "Perempuan" : "Laki-laki"} • Asal: ${ch.origin}`;

      const stats = document.createElement("div");
      stats.className = "char-stats";

      const cashBox = document.createElement("div");
      cashBox.className = "stat-item";
      const cashLabel = document.createElement("span");
      cashLabel.textContent = "Tunai";
      const cashVal = document.createElement("strong");
      cashVal.textContent = formatCurrency(ch.cash);
      cashBox.append(cashLabel, cashVal);

      const bankBox = document.createElement("div");
      bankBox.className = "stat-item";
      const bankLabel = document.createElement("span");
      bankLabel.textContent = "Bank";
      const bankVal = document.createElement("strong");
      bankVal.textContent = formatCurrency(ch.bank);
      bankBox.append(bankLabel, bankVal);

      stats.append(cashBox, bankBox);
      top.append(meta, h3, origin, stats);

      const playBtn = document.createElement("button");
      playBtn.type = "button";
      playBtn.className = "btn-primary";
      playBtn.textContent = "MAIN";
      playBtn.disabled = state.busy;
      playBtn.addEventListener("click", () => {
        if (state.busy) return;
        clearStatus();
        showView("spawn");
      });

      card.append(top, playBtn);
    } else {
      card.className = "slot-card empty";

      const emptyLabel = document.createElement("p");
      emptyLabel.className = "char-origin";
      emptyLabel.textContent = `Slot ${i + 1} Kosong`;

      const createBtn = document.createElement("button");
      createBtn.type = "button";
      createBtn.className = "btn-secondary";
      createBtn.textContent = "+ Buat Karakter Baru";
      createBtn.addEventListener("click", () => {
        clearStatus();
        showView("create");
      });

      card.append(emptyLabel, createBtn);
    }

    slotGrid.appendChild(card);
  }
}

genderSelect.addEventListener("change", () => {
  state.skinIdx = 0;
  updateSkinPreview();
});

prevSkinBtn.addEventListener("click", () => {
  state.skinIdx -= 1;
  updateSkinPreview();
});

nextSkinBtn.addEventListener("click", () => {
  state.skinIdx += 1;
  updateSkinPreview();
});

document.getElementById("cancelSpawn").addEventListener("click", () => showView("list"));
for (const button of document.querySelectorAll("[data-spawn]")) {
  button.addEventListener("click", () => {
    if (state.busy || !state.characters.length) return;
    state.busy = true;
    setStatus("info", "Memuat karakter…");
    emitCef("char:select", state.characters[0].id, Number(button.dataset.spawn));
  });
}

backToListBtn.addEventListener("click", () => {
  clearStatus();
  showView("list");
});

logoutBtn.addEventListener("click", () => {
  emitCef("char:logout");
  if (!isCefRuntime()) {
    setStatus("info", "Keluar dari kota (mock).");
  }
});

createForm.addEventListener("submit", (event) => {
  event.preventDefault();
  if (state.busy) return;

  const charName = charNameInput.value.trim();
  const gender = Number.parseInt(genderSelect.value, 10) === 2 ? 2 : 1;
  const birthdate = birthdateInput.value.trim();
  const origin = originInput.value.trim();
  const skin = getCurrentSkinList()[state.skinIdx];

  if (!/^[A-Z][a-zA-Z]{1,11}_[A-Z][a-zA-Z]{1,11}$/.test(charName) || charName.length > 24) {
    setStatus("error", "Nama karakter wajib format Roleplay 'Nama_Belakang' (awalan kapital, hanya huruf).");
    return;
  }
  if (!/^\d{4}-\d{2}-\d{2}$/.test(birthdate)) {
    setStatus("error", "Format tanggal lahir wajib YYYY-MM-DD (contoh: 1998-05-15).");
    return;
  }
  if (origin.length < 2 || origin.length > 40 || /[|~<>]/.test(origin)) {
    setStatus("error", "Asal kota harus 2-40 karakter tanpa simbol khusus.");
    return;
  }

  state.busy = true;
  createSubmitBtn.disabled = true;
  setStatus("info", "Menyimpan karakter baru...");
  emitCef("char:create", charName, gender, birthdate, origin, skin);

  if (!isCefRuntime()) {
    setTimeout(() => {
      const nextId = state.characters.length + 1;
      state.characters.push({
        id: nextId,
        name: charName,
        skin,
        level: 1,
        cash: 5000,
        bank: 25000,
        gender,
        origin,
      });
      simulateServerEvent("char:result", true, "Karakter baru berhasil dibuat! (mock)");
      showView("list");
      renderSlots();
    }, 350);
  }
});

onCef("char:list", (accountName, maxChars, payload) => {
  state.accountName = String(accountName || "-");
  state.maxChars = 1;
  state.characters = parseCharacterPayload(payload).slice(0, 1);
  state.busy = false;
  createSubmitBtn.disabled = false;
  showView(state.characters.length ? "list" : "create");
  renderSlots();
});

onCef("char:result", (ok, message) => {
  state.busy = false;
  createSubmitBtn.disabled = false;
  setStatus(ok ? "success" : "error", String(message || (ok ? "Berhasil." : "Terjadi kesalahan.")));
  if (ok) {
    charNameInput.value = "";
  }
  renderSlots();
});

if (!isCefRuntime()) {
  mockBanner.classList.remove("hidden");
  simulateServerEvent(
    "char:list",
    "BudiAccount",
    1,
    "1~Budi_Santoso~299~3~5250~25000~1~Jakarta"
  );
} else {
  emitCef("char:ui_ready");
}
