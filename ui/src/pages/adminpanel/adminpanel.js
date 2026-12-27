/**
 * Panel Admin /tx Controller — EVOSTATE Roleplay (Vanilla ES Modules, Irisan 5)
 * - 100% XSS-safe: 0 innerHTML untuk seluruh data dinamis (hanya textContent & createElement).
 * - capabilities dari admin:init HANYA untuk tampilan UI; otorisasi ditegakkan di server Pawn.
 * - Fungsi murni diekspor untuk pengujian unit Node (ui/tests/adminpanel.test.mjs).
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const REASON_MIN_LEN = 10;
export const REASON_MAX_LEN = 120;
export const DM_MIN_LEN = 5;
export const DM_MAX_LEN = 160;
export const NOTE_MIN_LEN = 5;
export const NOTE_MAX_LEN = 250;
export const MAX_SETMONEY = 50000000;
export const MAX_GIVEMONEY = 10000000;
export const BAN_CONFIRM_THRESHOLD_MIN = 1440;
export const MAX_JAIL_MINUTES = 1440;
export const MIN_MOD_SECONDS = 10;
export const MAX_JAIL_SECONDS = 86400;
export const MAX_MUTE_SECONDS_LV1 = 3600;
export const MAX_MUTE_SECONDS_LV2 = 86400;
export const PANEL_MIN_W = 820;
export const PANEL_MAX_W = 1520;
export const PANEL_MIN_H = 500;
export const PANEL_MAX_H = 920;
export const ANN_MIN_LEN = 5;
export const ANN_MAX_LEN = 180;
export const TICKET_REPLY_MIN_LEN = 5;
export const TICKET_REPLY_MAX_LEN = 220;
export const MAX_CLEAR_AREA_RADIUS = 100;
export const LOCKED_ITEM_LABEL = "Menunggu inventory terverifikasi";
export const LOCKED_VEH_SPAWN_LABEL = "Menunggu modul kendaraan";

export const BAN_DURATION_PRESETS = Object.freeze([
  { label: "2 jam", minutes: 120, minLevel: 2 },
  { label: "8 jam", minutes: 480, minLevel: 2 },
  { label: "1 hari", minutes: 1440, minLevel: 2 },
  { label: "2 hari", minutes: 2880, minLevel: 3 },
  { label: "1 minggu", minutes: 10080, minLevel: 3 },
  { label: "2 minggu", minutes: 20160, minLevel: 3 },
  { label: "Permanen", minutes: 0, minLevel: 4 },
]);

export function safeJsonParse(raw, fallback = null) {
  if (typeof raw !== "string" || !raw.trim()) return fallback;
  try {
    return JSON.parse(raw);
  } catch {
    return fallback;
  }
}

export function formatUsd(amount) {
  const num = Number.isFinite(Number(amount)) ? Math.trunc(Number(amount)) : 0;
  const sign = num < 0 ? "-" : "";
  const absStr = String(Math.abs(num)).replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${sign}$${absStr}`;
}

export function formatDurationSec(totalSec) {
  const sec = Math.max(0, Math.trunc(Number(totalSec) || 0));
  const days = Math.floor(sec / 86400);
  const hours = Math.floor((sec % 86400) / 3600);
  const mins = Math.floor((sec % 3600) / 60);
  if (days > 0) return `${days}h ${hours}j ${mins}m`;
  if (hours > 0) return `${hours}j ${mins}m`;
  return `${mins}m`;
}

export function formatDurationMinutesLabel(minutes) {
  const m = Math.trunc(Number(minutes) || 0);
  if (m <= 0) return "Permanen";
  if (m % 10080 === 0) return `${m / 10080} minggu`;
  if (m % 1440 === 0) return `${m / 1440} hari`;
  if (m % 60 === 0) return `${m / 60} jam`;
  return `${m} menit`;
}

export function formatDistance(meters) {
  const d = Number(meters);
  if (!Number.isFinite(d) || d < 0) return "Beda VW/Int";
  if (d === 0) return "0m";
  return `${Math.trunc(d)}m`;
}

export function sanitizeSingleLine(raw) {
  if (typeof raw !== "string") return "";
  return raw
    .replace(/[\u0000-\u001F\u007F]/g, " ")
    .replace(/\s+/g, " ")
    .trim();
}

export function validateReason(raw) {
  const clean = sanitizeSingleLine(raw);
  if (clean.length < REASON_MIN_LEN) {
    return { ok: false, clean, error: `Alasan wajib diisi minimal ${REASON_MIN_LEN} karakter.` };
  }
  if (clean.length > REASON_MAX_LEN) {
    return { ok: false, clean: clean.slice(0, REASON_MAX_LEN), error: `Alasan maksimal ${REASON_MAX_LEN} karakter.` };
  }
  return { ok: true, clean, error: "" };
}

export function validateDmMessage(raw) {
  const clean = sanitizeSingleLine(raw);
  if (clean.length < DM_MIN_LEN || clean.length > DM_MAX_LEN) {
    return { ok: false, clean, error: `Pesan DM admin harus ${DM_MIN_LEN}-${DM_MAX_LEN} karakter.` };
  }
  return { ok: true, clean, error: "" };
}

export function validateNoteText(raw) {
  const clean = sanitizeSingleLine(raw);
  if (clean.length < NOTE_MIN_LEN || clean.length > NOTE_MAX_LEN) {
    return { ok: false, clean, error: `Catatan pemain harus ${NOTE_MIN_LEN}-${NOTE_MAX_LEN} karakter.` };
  }
  return { ok: true, clean, error: "" };
}

export function validateAnnouncement(kind, rawMsg) {
  const allowedKinds = new Set(["info", "warning", "maintenance"]);
  const kindStr = String(kind ?? "").trim().toLowerCase();
  if (!allowedKinds.has(kindStr)) {
    return { ok: false, kind: "", clean: sanitizeSingleLine(rawMsg), error: "Jenis pengumuman tidak dikenali (info/warning/maintenance)." };
  }
  const clean = sanitizeSingleLine(rawMsg);
  if (clean.length < ANN_MIN_LEN || clean.length > ANN_MAX_LEN) {
    return { ok: false, kind: kindStr, clean, error: `Pengumuman harus ${ANN_MIN_LEN}-${ANN_MAX_LEN} karakter.` };
  }
  return { ok: true, kind: kindStr, clean, error: "" };
}

export function validateCoordsInput(rawX, rawY, rawZ, rawInt = 0, rawVw = 0) {
  const x = Number(rawX);
  const y = Number(rawY);
  const z = Number(rawZ);
  const interior = Number.parseInt(String(rawInt ?? "0"), 10);
  const vw = Number.parseInt(String(rawVw ?? "0"), 10);
  if (!Number.isFinite(x) || !Number.isFinite(y) || !Number.isFinite(z)) {
    return { ok: false, error: "Koordinat X, Y, Z wajib berupa angka valid." };
  }
  if (x < -3500 || x > 3500 || y < -3500 || y > 3500 || z < -500 || z > 2500) {
    return { ok: false, error: "Koordinat berada di luar batas peta GTA San Andreas." };
  }
  if (!Number.isInteger(interior) || interior < 0 || interior > 255 || !Number.isInteger(vw) || vw < 0 || vw > 1000000) {
    return { ok: false, error: "Interior (0-255) atau Virtual World di luar batas aman." };
  }
  return { ok: true, x, y, z, interior, vw, error: "" };
}

export function validateSpawnVehicleModel(rawModel) {
  const model = Number.parseInt(String(rawModel ?? "").trim(), 10);
  if (!Number.isFinite(model) || model < 400 || model > 611) {
    return { ok: false, error: "ID model kendaraan harus angka 400 hingga 611 (mis. 560 Sultan)." };
  }
  return { ok: true, model };
}

export function validateClearAreaAction(rawRadius, rawReason) {
  const r = Number(rawRadius);
  if (!Number.isFinite(r) || r < 5 || r > MAX_CLEAR_AREA_RADIUS) {
    return { ok: false, radius: 0, reason: "", error: `Radius Clear Area harus 5 hingga ${MAX_CLEAR_AREA_RADIUS} meter.` };
  }
  const check = validateReason(rawReason);
  if (!check.ok) return { ok: false, radius: r, reason: check.clean, error: check.error };
  return { ok: true, radius: r, reason: check.clean, error: "" };
}

export function validateTicketResolution(raw) {
  const clean = sanitizeSingleLine(raw);
  if (clean.length < TICKET_REPLY_MIN_LEN || clean.length > TICKET_REPLY_MAX_LEN) {
    return { ok: false, clean, error: `Jawaban/catatan resolusi tiket harus ${TICKET_REPLY_MIN_LEN}-${TICKET_REPLY_MAX_LEN} karakter.` };
  }
  return { ok: true, clean, error: "" };
}

export function validateBanAction({ minutes, reason, maxBanMinutes = 0, canPermBan = false } = {}) {
  const reasonCheck = validateReason(reason);
  if (!reasonCheck.ok) {
    return { ok: false, minutes: 0, reason: reasonCheck.clean, needsTwoStepConfirm: false, error: reasonCheck.error };
  }
  const mins = Number.parseInt(String(minutes), 10);
  if (!Number.isInteger(mins) || mins < 0 || mins > 525600) {
    return { ok: false, minutes: 0, reason: reasonCheck.clean, needsTwoStepConfirm: false, error: "Durasi ban tidak valid." };
  }
  if (mins === 0) {
    if (!canPermBan) {
      return { ok: false, minutes: 0, reason: reasonCheck.clean, needsTwoStepConfirm: true, error: "Ban permanen khusus Head Admin (Level 4+)." };
    }
    return { ok: true, minutes: 0, reason: reasonCheck.clean, needsTwoStepConfirm: true, error: "" };
  }
  if (!canPermBan && mins > Number(maxBanMinutes || 0)) {
    return {
      ok: false,
      minutes: mins,
      reason: reasonCheck.clean,
      needsTwoStepConfirm: mins > BAN_CONFIRM_THRESHOLD_MIN,
      error: `Durasi melebihi batas level Anda (maks ${formatDurationMinutesLabel(maxBanMinutes)}).`,
    };
  }
  return {
    ok: true,
    minutes: mins,
    reason: reasonCheck.clean,
    needsTwoStepConfirm: mins > BAN_CONFIRM_THRESHOLD_MIN,
    error: "",
  };
}

export function clampPanelBounds({
  x = 0,
  y = 0,
  width = 1160,
  height = 680,
  viewportWidth = 1920,
  viewportHeight = 1080,
} = {}) {
  const vw = Math.max(360, Math.trunc(Number(viewportWidth) || 1920));
  const vh = Math.max(320, Math.trunc(Number(viewportHeight) || 1080));
  const maxW = Math.min(PANEL_MAX_W, Math.max(320, vw - 16));
  const maxH = Math.min(PANEL_MAX_H, Math.max(300, vh - 16));
  const minW = Math.min(PANEL_MIN_W, maxW);
  const minH = Math.min(PANEL_MIN_H, maxH);

  const clampedW = Math.max(minW, Math.min(maxW, Math.round(Number(width) || 1160)));
  const clampedH = Math.max(minH, Math.min(maxH, Math.round(Number(height) || 680)));
  const maxX = Math.max(8, vw - clampedW - 8);
  const maxY = Math.max(8, vh - clampedH - 8);
  const clampedX = Math.max(8, Math.min(maxX, Math.round(Number(x) || 8)));
  const clampedY = Math.max(8, Math.min(maxY, Math.round(Number(y) || 8)));

  return { x: clampedX, y: clampedY, width: clampedW, height: clampedH };
}

export function validateMuteAction({ minutes = 0, seconds = 0, reason, maxMuteSeconds = null, maxMuteMinutes = 60 } = {}) {
  const reasonCheck = validateReason(reason);
  if (!reasonCheck.ok) {
    return { ok: false, minutes: 0, seconds: 0, totalSeconds: 0, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  const mins = Number.parseInt(String(minutes === "" || minutes === null || minutes === undefined ? 0 : minutes), 10);
  const secs = Number.parseInt(String(seconds === "" || seconds === null || seconds === undefined ? 0 : seconds), 10);
  if (!Number.isInteger(mins) || mins < 0 || !Number.isInteger(secs) || secs < 0 || secs > 59) {
    return { ok: false, minutes: 0, seconds: 0, totalSeconds: 0, reason: reasonCheck.clean, error: "Menit harus >= 0 dan detik harus 0 hingga 59." };
  }
  const totalSeconds = mins * 60 + secs;
  const capSec = Math.max(MIN_MOD_SECONDS, Number(maxMuteSeconds) || (Math.max(1, Number(maxMuteMinutes) || 60) * 60));
  if (totalSeconds < MIN_MOD_SECONDS || totalSeconds > capSec) {
    return {
      ok: false,
      minutes: mins,
      seconds: secs,
      totalSeconds,
      reason: reasonCheck.clean,
      error: `Durasi mute harus ${MIN_MOD_SECONDS} detik hingga ${Math.floor(capSec / 60)} menit.`,
    };
  }
  return { ok: true, minutes: mins, seconds: secs, totalSeconds, reason: reasonCheck.clean, error: "" };
}

export function validateJailAction({ minutes = 0, seconds = 0, reason, maxJailSeconds = MAX_JAIL_SECONDS } = {}) {
  const reasonCheck = validateReason(reason);
  if (!reasonCheck.ok) {
    return { ok: false, minutes: 0, seconds: 0, totalSeconds: 0, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  const mins = Number.parseInt(String(minutes === "" || minutes === null || minutes === undefined ? 0 : minutes), 10);
  const secs = Number.parseInt(String(seconds === "" || seconds === null || seconds === undefined ? 0 : seconds), 10);
  if (!Number.isInteger(mins) || mins < 0 || !Number.isInteger(secs) || secs < 0 || secs > 59) {
    return { ok: false, minutes: 0, seconds: 0, totalSeconds: 0, reason: reasonCheck.clean, error: "Menit harus >= 0 dan detik harus 0 hingga 59." };
  }
  const totalSeconds = mins * 60 + secs;
  const capSec = Math.max(MIN_MOD_SECONDS, Number(maxJailSeconds) || MAX_JAIL_SECONDS);
  if (totalSeconds < MIN_MOD_SECONDS || totalSeconds > capSec) {
    return {
      ok: false,
      minutes: mins,
      seconds: secs,
      totalSeconds,
      reason: reasonCheck.clean,
      error: `Durasi jail harus ${MIN_MOD_SECONDS} detik hingga ${Math.floor(capSec / 60)} menit.`,
    };
  }
  return { ok: true, minutes: mins, seconds: secs, totalSeconds, reason: reasonCheck.clean, error: "" };
}

export function validateMoneyAction(kind, rawAmount, rawReason) {
  const reasonCheck = validateReason(rawReason);
  if (!reasonCheck.ok) {
    return { ok: false, amount: 0, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  const trimmed = typeof rawAmount === "number" ? String(Math.trunc(rawAmount)) : String(rawAmount ?? "").trim();
  if (!/^-?[0-9]{1,9}$/.test(trimmed)) {
    return { ok: false, amount: 0, reason: reasonCheck.clean, error: "Nominal harus berupa bilangan bulat valid." };
  }
  const amount = Number.parseInt(trimmed, 10);
  if (kind === "setmoney") {
    if (amount < 0 || amount > MAX_SETMONEY) {
      return { ok: false, amount, reason: reasonCheck.clean, error: `Batas Set Money: $0 hingga ${formatUsd(MAX_SETMONEY)}.` };
    }
    return { ok: true, amount, reason: reasonCheck.clean, error: "" };
  }
  if (kind === "givemoney") {
    if (amount === 0 || amount < -MAX_GIVEMONEY || amount > MAX_GIVEMONEY) {
      return { ok: false, amount, reason: reasonCheck.clean, error: `Batas Give Money: -${formatUsd(MAX_GIVEMONEY)} hingga +${formatUsd(MAX_GIVEMONEY)} (tidak 0).` };
    }
    return { ok: true, amount, reason: reasonCheck.clean, error: "" };
  }
  return { ok: false, amount: 0, reason: reasonCheck.clean, error: "Jenis aksi uang tidak dikenali." };
}

export function validateSetAdminAction(rawLevel, rawReason) {
  const reasonCheck = validateReason(rawReason);
  if (!reasonCheck.ok) {
    return { ok: false, level: 0, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  const lvl = Number.parseInt(String(rawLevel ?? ""), 10);
  if (!Number.isInteger(lvl) || lvl < 0 || lvl > 4) {
    return { ok: false, level: 0, reason: reasonCheck.clean, error: "Level admin melalui panel hanya 0 hingga 4." };
  }
  return { ok: true, level: lvl, reason: reasonCheck.clean, error: "" };
}

export const FACTION_OPTIONS = Object.freeze([
  { id: 0, tag: "WARGA", name: "Warga Sipil (Lepas Faksi)" },
  { id: 1, tag: "SAPD", name: "Kepolisian EVOSTATE" },
  { id: 2, tag: "EMS", name: "Rumah Sakit & Medis EVOSTATE" },
  { id: 3, tag: "PEMDA", name: "Pemerintah EVOSTATE" },
  { id: 4, tag: "BENGKEL", name: "Bengkel & Mekanik Kota" },
  { id: 5, tag: "PEDAGANG", name: "Pedagang & Restoran Kota" },
  { id: 6, tag: "GOJEK", name: "Gojek EVOSTATE" },
  { id: 7, tag: "TRANS", name: "Trans EVOSTATE" },
  { id: 8, tag: "SINDIKAT", name: "Sindikat EVOSTATE" },
]);

export function formatFactionLabel(factionId, rank = 0) {
  const fid = Number.parseInt(String(factionId ?? 0), 10) || 0;
  const r = Number.parseInt(String(rank ?? 0), 10) || 0;
  const found = FACTION_OPTIONS.find((f) => f.id === fid);
  if (!found || fid === 0) return "Warga Sipil";
  return `${found.tag} · ${found.name} (Rank ${Math.max(1, Math.min(6, r))})`;
}

export function validateSetFactionAction(rawFactionId, rawRank, rawReason) {
  const fid = Number.parseInt(String(rawFactionId ?? ""), 10);
  if (!Number.isInteger(fid) || fid < 0 || fid > 8) {
    return { ok: false, factionId: 0, rank: 0, encodedParam: 0, reason: "", error: "ID Faksi harus antara 0 (Warga) hingga 8 (Sindikat)." };
  }
  const rank = fid === 0 ? 0 : Number.parseInt(String(rawRank ?? ""), 10);
  if (fid > 0 && (!Number.isInteger(rank) || rank < 1 || rank > 6)) {
    return { ok: false, factionId: fid, rank: 0, encodedParam: 0, reason: "", error: "Pangkat faksi harus antara Rank 1 hingga Rank 6." };
  }
  const reasonCheck = validateReason(rawReason);
  if (!reasonCheck.ok) {
    return { ok: false, factionId: fid, rank, encodedParam: fid * 10 + rank, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  return { ok: true, factionId: fid, rank, encodedParam: fid * 10 + rank, reason: reasonCheck.clean, error: "" };
}

export function validateGiveItemAction({ itemId, qty, maxStack = 50, reason } = {}) {
  const id = Number.parseInt(String(itemId ?? ""), 10);
  if (!Number.isInteger(id) || id < 1) {
    return { ok: false, itemId: 0, qty: 0, reason: "", error: "Pilih item dari katalog terlebih dahulu." };
  }
  const cap = Math.max(1, Math.min(50, Number.parseInt(String(maxStack ?? 50), 10) || 50));
  const amount = Number.parseInt(String(qty ?? ""), 10);
  if (!Number.isInteger(amount) || amount < 1 || amount > cap) {
    return { ok: false, itemId: id, qty: 0, reason: "", error: `Jumlah item harus antara 1 hingga ${cap}.` };
  }
  const reasonCheck = validateReason(reason);
  if (!reasonCheck.ok) {
    return { ok: false, itemId: id, qty: amount, reason: reasonCheck.clean, error: reasonCheck.error };
  }
  return { ok: true, itemId: id, qty: amount, reason: reasonCheck.clean, error: "" };
}

export function renderItemCatalogChipElement(doc, item, isSelected = false) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = isSelected ? "filter-chip is-active" : "filter-chip";
  btn.setAttribute("data-item-id", String(Number(item?.id) || 0));
  btn.textContent = `#${Number(item?.id) || 0} ${String(item?.name || "Item")}`;
  return btn;
}

export function canActByHierarchy(actorLevel, targetLevel, allowSelf = false, samePlayer = false) {
  if (samePlayer) return Boolean(allowSelf);
  return Number(actorLevel) > Number(targetLevel);
}

export function filterAndSortPlayers(players, { search = "", sortBy = "id", filterChip = "all" } = {}) {
  const list = Array.isArray(players) ? players : [];
  const q = sanitizeSingleLine(search).toLowerCase();

  const filtered = list.filter((p) => {
    if (!p) return false;
    if (filterChip === "admin" && !(Number(p.adminLevel) >= 1)) return false;
    if (filterChip === "duty" && !p.duty) return false;
    if (filterChip === "jailed" && !p.jailed) return false;
    if (filterChip === "muted" && !p.muted) return false;
    if (filterChip === "frozen" && !p.frozen) return false;
    if (filterChip === "ko" && !p.ko) return false;

    if (q) {
      const idMatch = String(p.id) === q || String(p.id).includes(q);
      const nameMatch = String(p.name || "").toLowerCase().includes(q);
      const accMatch = String(p.account || "").toLowerCase().includes(q);
      if (!idMatch && !nameMatch && !accMatch) return false;
    }
    return true;
  });

  const sorted = [...filtered];
  sorted.sort((a, b) => {
    if (sortBy === "name") {
      return String(a.name || "").localeCompare(String(b.name || ""), "id", { sensitivity: "base" });
    }
    if (sortBy === "distance") {
      const da = Number.isFinite(Number(a.distance)) && Number(a.distance) >= 0 ? Number(a.distance) : 9999999;
      const db = Number.isFinite(Number(b.distance)) && Number(b.distance) >= 0 ? Number(b.distance) : 9999999;
      if (da !== db) return da - db;
      return Number(a.id) - Number(b.id);
    }
    if (sortBy === "playtime") {
      const diff = (Number(b.playtimeSec) || 0) - (Number(a.playtimeSec) || 0);
      return diff !== 0 ? diff : Number(a.id) - Number(b.id);
    }
    return Number(a.id) - Number(b.id);
  });

  return sorted;
}

export function computeActionStates({
  self = {},
  target = null,
  capabilities = {},
  reason = "",
  setAdminReason = "",
  itemReason = "",
  setFactionReason = "",
  dmText = "",
  selectedItemId = 0,
} = {}) {
  if (!target) {
    return {
      gotoDisabled: true,
      bringDisabled: true,
      spectateDisabled: true,
      freezeDisabled: true,
      healDisabled: true,
      dmDisabled: true,
      warnDisabled: true,
      kickDisabled: true,
      muteDisabled: true,
      jailDisabled: true,
      moneyDisabled: true,
      setAdminDisabled: true,
      giveItemDisabled: true,
      clearInvDisabled: true,
      setFactionDisabled: true,
      itemActionsDisabled: true,
    };
  }

  const same = Number(self.id) === Number(target.id);
  const higher = canActByHierarchy(self.adminLevel || 0, target.adminLevel || 0, false, same);
  const canActOrSelf = canActByHierarchy(self.adminLevel || 0, target.adminLevel || 0, true, same);
  const reasonOk = validateReason(reason).ok;
  const setAdminReasonOk = validateReason(setAdminReason).ok || reasonOk;
  const itemReasonOk = validateReason(itemReason).ok || reasonOk;
  const setFactionReasonOk = validateReason(setFactionReason).ok || reasonOk;
  const dmOk = validateDmMessage(dmText).ok;

  const giveItemDisabled = !capabilities.itemPanel || !canActOrSelf || !itemReasonOk || Number(selectedItemId) <= 0;
  const clearInvDisabled = !capabilities.clearInv || !canActOrSelf || !itemReasonOk;
  const setFactionDisabled = !capabilities.setFaction || !canActOrSelf || !setFactionReasonOk;

  return {
    gotoDisabled: !capabilities.goto || same || Boolean(self.spectating),
    bringDisabled: !capabilities.bring || !higher || Boolean(self.spectating) || Boolean(target.jailed),
    spectateDisabled: !capabilities.spectate || same,
    freezeDisabled: !capabilities.freeze || !higher,
    healDisabled: !capabilities.healPlayer,
    dmDisabled: !capabilities.dm || same || !dmOk,
    warnDisabled: !capabilities.warn || !higher || !reasonOk,
    kickDisabled: !capabilities.kick || !higher || !reasonOk,
    muteDisabled: !capabilities.mute || !higher || !reasonOk,
    jailDisabled: !capabilities.jail || !higher || !reasonOk,
    moneyDisabled: !capabilities.moneyAdjust || !reasonOk,
    setAdminDisabled: !capabilities.setAdmin || !higher || !setAdminReasonOk,
    giveItemDisabled,
    clearInvDisabled,
    setFactionDisabled,
    itemActionsDisabled: giveItemDisabled && clearInvDisabled,
  };
}

/**
 * Render satu baris daftar pemain secara 100% XSS-safe (hanya textContent & createElement).
 */
export function renderPlayerRowElement(doc, player, isSelected = false) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = isSelected ? "player-row is-selected" : "player-row";
  btn.setAttribute("role", "option");
  btn.setAttribute("aria-selected", isSelected ? "true" : "false");
  btn.setAttribute("data-player-id", String(player.id));
  btn.setAttribute("data-char-id", String(player.charId));

  const idEl = doc.createElement("span");
  idEl.className = "player-id";
  idEl.textContent = `#${player.id}`;
  btn.appendChild(idEl);

  const mainEl = doc.createElement("div");
  mainEl.className = "player-main";

  const nameEl = doc.createElement("span");
  nameEl.className = "player-name";
  nameEl.textContent = String(player.name || "Tanpa Nama");
  mainEl.appendChild(nameEl);

  const subEl = doc.createElement("span");
  subEl.className = "player-sub";
  subEl.textContent = `${player.account || "-"} · ${formatDistance(player.distance)} · ${formatDurationSec(player.playtimeSec)} · ${Number(player.ping) || 0}ms`;
  mainEl.appendChild(subEl);
  btn.appendChild(mainEl);

  const badgesEl = doc.createElement("div");
  badgesEl.className = "player-badges";

  if (player.duty) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--duty";
    b.textContent = "DUTY";
    badgesEl.appendChild(b);
  } else if (Number(player.adminLevel) >= 1) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--admin";
    b.textContent = `LV${player.adminLevel}`;
    badgesEl.appendChild(b);
  }
  if (player.jailed) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--jail";
    b.textContent = "JAIL";
    badgesEl.appendChild(b);
  }
  if (player.muted) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--mute";
    b.textContent = "MUTE";
    badgesEl.appendChild(b);
  }
  if (Number(player.warns) > 0) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--warn";
    b.textContent = `W:${player.warns}`;
    badgesEl.appendChild(b);
  }
  if (player.frozen) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--frozen";
    b.textContent = "FRZ";
    badgesEl.appendChild(b);
  }
  if (player.ko) {
    const b = doc.createElement("span");
    b.className = "p-badge p-badge--ko";
    b.textContent = "KO";
    badgesEl.appendChild(b);
  }
  if (player.spectating) {
    const b = doc.createElement("span");
    b.className = "p-badge";
    b.textContent = "SPEC";
    badgesEl.appendChild(b);
  }
  if (Number(player.factionId) > 0) {
    const fOpt = FACTION_OPTIONS.find((f) => f.id === Number(player.factionId));
    if (fOpt) {
      const b = doc.createElement("span");
      b.className = "p-badge";
      b.textContent = fOpt.tag;
      badgesEl.appendChild(b);
    }
  }

  btn.appendChild(badgesEl);
  return btn;
}

/**
 * Render satu baris log audit secara 100% XSS-safe (0 innerHTML).
 */
export function renderAuditLogRowElement(doc, log) {
  const row = doc.createElement("div");
  row.className = "log-row";
  row.setAttribute("role", "listitem");

  const tsEl = doc.createElement("span");
  tsEl.className = "log-time";
  tsEl.textContent = String(log.ts || "--/-- --:--");
  row.appendChild(tsEl);

  const actEl = doc.createElement("span");
  actEl.className = log.category === "admin_sec" ? "log-action is-sec" : "log-action";
  actEl.textContent = String(log.action || "audit");
  row.appendChild(actEl);

  const sumEl = doc.createElement("span");
  sumEl.className = "log-summary";
  sumEl.textContent = String(log.summary || "-");
  row.appendChild(sumEl);

  return row;
}

export function renderNoteRowElement(doc, note, { canRevoke = false, onRevoke = null } = {}) {
  const card = doc.createElement("div");
  card.className = "record-card";
  card.setAttribute("role", "listitem");

  const top = doc.createElement("div");
  top.className = "record-top";

  const title = doc.createElement("span");
  title.className = "record-title";
  title.textContent = `#${note.id} · ${note.author || "Staf"} (${note.ts || "-"})`;
  top.appendChild(title);

  if (canRevoke && typeof onRevoke === "function") {
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = "ki-btn ki-btn--ghost ki-btn--sm";
    btn.textContent = "Arsipkan";
    btn.addEventListener("click", () => onRevoke(note));
    top.appendChild(btn);
  }

  const body = doc.createElement("div");
  body.className = "record-body";
  body.textContent = String(note.note || "");

  card.appendChild(top);
  card.appendChild(body);
  return card;
}

export function renderWarnRowElement(doc, warn, { canUnwarn = false, onUnwarn = null } = {}) {
  const card = doc.createElement("div");
  card.className = "record-card";
  card.setAttribute("role", "listitem");

  const top = doc.createElement("div");
  top.className = "record-top";

  const title = doc.createElement("span");
  title.className = "record-title";
  title.textContent = `Warn #${warn.id} · ${warn.active ? "AKTIF" : "DICABUT"} · oleh ${warn.admin || "-"} (${warn.ts || "-"})`;
  top.appendChild(title);

  if (warn.active && canUnwarn && typeof onUnwarn === "function") {
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = "ki-btn ki-btn--ghost ki-btn--sm";
    btn.textContent = "Cabut";
    btn.addEventListener("click", () => onUnwarn(warn));
    top.appendChild(btn);
  }

  const body = doc.createElement("div");
  body.className = "record-body";
  body.textContent = String(warn.reason || "");

  card.appendChild(top);
  card.appendChild(body);

  if (!warn.active && warn.revokedBy) {
    const meta = doc.createElement("div");
    meta.className = "record-meta";
    meta.textContent = `Dicabut oleh ${warn.revokedBy}: ${warn.revokeReason || "-"}`;
    card.appendChild(meta);
  }
  return card;
}

export function renderBanRowElement(doc, ban, { canUnban = false, onUnban = null } = {}) {
  const card = doc.createElement("div");
  card.className = "record-card";
  card.setAttribute("role", "listitem");

  const top = doc.createElement("div");
  top.className = "record-top";

  const title = doc.createElement("span");
  title.className = "record-title";
  const ipSuffix = ban.ip ? ` · IP: ${ban.ip}` : "";
  title.textContent = `Ban #${ban.id} · ${ban.username || "-"}${ipSuffix} · ${ban.active ? "AKTIF" : "DICABUT"}`;
  top.appendChild(title);

  if (ban.active && canUnban && typeof onUnban === "function") {
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = "ki-btn ki-btn--secondary ki-btn--sm";
    btn.textContent = "Unban";
    btn.addEventListener("click", () => onUnban(ban));
    top.appendChild(btn);
  }

  const body = doc.createElement("div");
  body.className = "record-body";
  body.textContent = String(ban.reason || "");

  const meta = doc.createElement("div");
  meta.className = "record-meta";
  meta.textContent = `Admin: ${ban.admin || "-"} · Dibuat: ${ban.ts || "-"} · Berakhir: ${ban.expires || "Permanen"}`;

  card.appendChild(top);
  card.appendChild(body);
  card.appendChild(meta);

  if (!ban.active && ban.revokedBy) {
    const rev = doc.createElement("div");
    rev.className = "record-meta";
    rev.textContent = `Unban oleh ${ban.revokedBy}: ${ban.revokeReason || "-"}`;
    card.appendChild(rev);
  }
  return card;
}

export function renderReportChatBubbleElement(doc, msg) {
  const isAdmin = Boolean(msg?.isAdmin);
  const wrap = doc.createElement("div");
  wrap.className = isAdmin ? "chat-bubble chat-bubble--admin" : "chat-bubble chat-bubble--player";

  const head = doc.createElement("div");
  head.className = "chat-bubble-head";
  const who = doc.createElement("span");
  who.textContent = isAdmin ? `[STAF] ${msg?.sender || "Admin"}` : String(msg?.sender || "Pelapor");
  const ts = doc.createElement("span");
  ts.textContent = String(msg?.ts || "--:--");
  head.appendChild(who);
  head.appendChild(ts);

  const body = doc.createElement("div");
  body.className = "chat-bubble-body";
  body.textContent = String(msg?.message || "");

  wrap.appendChild(head);
  wrap.appendChild(body);
  return wrap;
}

export function renderReportRowElement(doc, ticket, { onAction = null, onOpenChat = null, isSelected = false } = {}) {
  const card = doc.createElement("div");
  card.className = isSelected ? "ticket-card is-selected" : "ticket-card";
  card.setAttribute("role", "listitem");

  const head = doc.createElement("div");
  head.className = "ticket-head";

  const badges = doc.createElement("div");
  badges.className = "ticket-badges";

  const idTag = doc.createElement("strong");
  idTag.textContent = `#${Number(ticket?.id) || 0}`;
  badges.appendChild(idTag);

  const kindPill = doc.createElement("span");
  const isAsk = String(ticket?.kind || "") === "ask";
  kindPill.className = isAsk ? "ticket-pill ticket-pill--ask" : "ticket-pill ticket-pill--report";
  kindPill.textContent = isAsk ? "ASK" : "REPORT";
  badges.appendChild(kindPill);

  const st = String(ticket?.status || "open");
  const stPill = doc.createElement("span");
  stPill.className = `ticket-pill ticket-pill--${st}`;
  stPill.textContent = st.toUpperCase();
  badges.appendChild(stPill);

  const onlineId = Number(ticket?.reporterOnlineId);
  const reporterText = doc.createElement("span");
  reporterText.className = "ticket-meta";
  const onlineLabel = Number.isInteger(onlineId) && onlineId >= 0 ? `Online ID:${onlineId}` : "Offline";
  const targPart = ticket?.targetName ? ` -> Target: ${ticket.targetName}` : "";
  reporterText.textContent = `Pelapor: ${ticket?.reporterName || "-"} (${onlineLabel})${targPart}`;
  badges.appendChild(reporterText);

  const timeSpan = doc.createElement("span");
  timeSpan.className = "ticket-meta";
  timeSpan.textContent = ticket?.closedTs ? `${ticket?.ts || ""} · Tutup ${ticket.closedTs}` : String(ticket?.ts || "");

  head.appendChild(badges);
  head.appendChild(timeSpan);
  card.appendChild(head);

  const msgP = doc.createElement("p");
  msgP.className = "ticket-msg";
  msgP.textContent = String(ticket?.message || "");
  card.appendChild(msgP);

  if (ticket?.handledBy || ticket?.resolution) {
    const resDiv = doc.createElement("div");
    resDiv.className = "ticket-resolution";
    resDiv.textContent = `Penangan: ${ticket?.handledBy || "-"}${ticket?.resolution ? ` · Catatan: ${ticket.resolution}` : ""}`;
    card.appendChild(resDiv);
  }

  if (typeof onAction === "function" || typeof onOpenChat === "function") {
    const actRow = doc.createElement("div");
    actRow.className = "ticket-actions";

    if (typeof onOpenChat === "function") {
      const chatBtn = doc.createElement("button");
      chatBtn.type = "button";
      chatBtn.className = "ki-btn ki-btn--secondary ki-btn--sm";
      chatBtn.textContent = "Chat";
      chatBtn.addEventListener("click", () => onOpenChat(ticket));
      actRow.appendChild(chatBtn);
    }

    if ((st === "open" || st === "claimed") && typeof onAction === "function") {
      const replyInput = doc.createElement("input");
      replyInput.type = "text";
      replyInput.className = "ki-input";
      replyInput.setAttribute("maxlength", String(TICKET_REPLY_MAX_LEN));
      replyInput.setAttribute("placeholder", "Catatan penutupan/resolusi (min 5 kar)...");
      actRow.appendChild(replyInput);

      if (st === "open") {
        const claimBtn = doc.createElement("button");
        claimBtn.type = "button";
        claimBtn.className = "ki-btn ki-btn--ghost ki-btn--sm";
        claimBtn.textContent = "Claim";
        claimBtn.addEventListener("click", () => onAction("claim", ticket, ""));
        actRow.appendChild(claimBtn);
      }

      if (Number.isInteger(onlineId) && onlineId >= 0) {
        const gotoBtn = doc.createElement("button");
        gotoBtn.type = "button";
        gotoBtn.className = "ki-btn ki-btn--ghost ki-btn--sm";
        gotoBtn.textContent = "Go To";
        gotoBtn.addEventListener("click", () => onAction("goto_reporter", ticket, ""));
        actRow.appendChild(gotoBtn);
      }

      const resolveBtn = doc.createElement("button");
      resolveBtn.type = "button";
      resolveBtn.className = "ki-btn ki-btn--primary ki-btn--sm";
      resolveBtn.textContent = "Selesai";
      resolveBtn.addEventListener("click", () => onAction("resolve", ticket, replyInput.value));
      actRow.appendChild(resolveBtn);

      const dismissBtn = doc.createElement("button");
      dismissBtn.type = "button";
      dismissBtn.className = "ki-btn ki-btn--danger ki-btn--sm";
      dismissBtn.textContent = "Tutup";
      dismissBtn.addEventListener("click", () => onAction("dismiss", ticket, replyInput.value));
      actRow.appendChild(dismissBtn);
    }

    if (actRow.children.length > 0) {
      card.appendChild(actRow);
    }
  }

  return card;
}

export function createForceCloseHandler({ onClose = () => {} } = {}) {
  return (reason) => {
    onClose(String(reason || "Panel ditutup otomatis oleh server."));
  };
}

function initAdminPanelApp() {
  const els = {
    txShell: document.getElementById("txShell"),
    txDragHandle: document.getElementById("txDragHandle"),
    panelResizeHandle: document.getElementById("panelResizeHandle"),
    resetLayoutBtn: document.getElementById("resetLayoutBtn"),
    mockBanner: document.getElementById("mockBanner"),
    selfIdentity: document.getElementById("selfIdentity"),
    selfRankBadge: document.getElementById("selfRankBadge"),
    toggleDutyBtn: document.getElementById("toggleDutyBtn"),
    refreshAllBtn: document.getElementById("refreshAllBtn"),
    closePanelBtn: document.getElementById("closePanelBtn"),
    spectateBanner: document.getElementById("spectateBanner"),
    spectateText: document.getElementById("spectateText"),
    stopSpectateBannerBtn: document.getElementById("stopSpectateBannerBtn"),
    feedback: document.getElementById("feedback"),
    navPlayersCount: document.getElementById("navPlayersCount"),
    playersCountLabel: document.getElementById("playersCountLabel"),
    refreshPlayersBtn: document.getElementById("refreshPlayersBtn"),
    playerSearchInput: document.getElementById("playerSearchInput"),
    playerSortChips: document.getElementById("playerSortChips"),
    playerFilterChips: document.getElementById("playerFilterChips"),
    playersList: document.getElementById("playersList"),
    inspectorEmpty: document.getElementById("inspectorEmpty"),
    inspectorContent: document.getElementById("inspectorContent"),
    targetNameTitle: document.getElementById("targetNameTitle"),
    targetMetaLine: document.getElementById("targetMetaLine"),
    targetStatusPills: document.getElementById("targetStatusPills"),
    actGotoBtn: document.getElementById("actGotoBtn"),
    actBringBtn: document.getElementById("actBringBtn"),
    actSpectateBtn: document.getElementById("actSpectateBtn"),
    actFreezeBtn: document.getElementById("actFreezeBtn"),
    actHealBtn: document.getElementById("actHealBtn"),
    dmMessageInput: document.getElementById("dmMessageInput"),
    actDmBtn: document.getElementById("actDmBtn"),
    actionReasonInput: document.getElementById("actionReasonInput"),
    reasonCounter: document.getElementById("reasonCounter"),
    actWarnBtn: document.getElementById("actWarnBtn"),
    actKickBtn: document.getElementById("actKickBtn"),
    modMinutesInput: document.getElementById("modMinutesInput"),
    modSecondsInput: document.getElementById("modSecondsInput"),
    actMuteBtn: document.getElementById("actMuteBtn"),
    actJailBtn: document.getElementById("actJailBtn"),
    moneyAmountInput: document.getElementById("moneyAmountInput"),
    actGiveMoneyBtn: document.getElementById("actGiveMoneyBtn"),
    actSetMoneyBtn: document.getElementById("actSetMoneyBtn"),
    moneyAccessBadge: document.getElementById("moneyAccessBadge"),
    setAdminLevelPills: document.getElementById("setAdminLevelPills"),
    setAdminReasonInput: document.getElementById("setAdminReasonInput"),
    actSetAdminBtn: document.getElementById("actSetAdminBtn"),
    rankAccessBadge: document.getElementById("rankAccessBadge"),
    itemAccessBadge: document.getElementById("itemAccessBadge"),
    itemCatalogPills: document.getElementById("itemCatalogPills"),
    itemSelectedMeta: document.getElementById("itemSelectedMeta"),
    itemQtyInput: document.getElementById("itemQtyInput"),
    itemReasonInput: document.getElementById("itemReasonInput"),
    actGiveItemBtn: document.getElementById("actGiveItemBtn"),
    actClearInvBtn: document.getElementById("actClearInvBtn"),
    factionAccessBadge: document.getElementById("factionAccessBadge"),
    setFactionPills: document.getElementById("setFactionPills"),
    setFactionRankPills: document.getElementById("setFactionRankPills"),
    setFactionReasonInput: document.getElementById("setFactionReasonInput"),
    actSetFactionBtn: document.getElementById("actSetFactionBtn"),
    infoPlaytime: document.getElementById("infoPlaytime"),
    infoSession: document.getElementById("infoSession"),
    infoHealth: document.getElementById("infoHealth"),
    infoNeeds: document.getElementById("infoNeeds"),
    infoCash: document.getElementById("infoCash"),
    infoBank: document.getElementById("infoBank"),
    infoWorld: document.getElementById("infoWorld"),
    infoModState: document.getElementById("infoModState"),
    infoFaction: document.getElementById("infoFaction"),
    infoCoords: document.getElementById("infoCoords"),
    noteAddInput: document.getElementById("noteAddInput"),
    noteAddBtn: document.getElementById("noteAddBtn"),
    notesList: document.getElementById("notesList"),
    idsLockedBox: document.getElementById("idsLockedBox"),
    idsOwnerBox: document.getElementById("idsOwnerBox"),
    loadIdsBtn: document.getElementById("loadIdsBtn"),
    idsAuditNotice: document.getElementById("idsAuditNotice"),
    idsUserChar: document.getElementById("idsUserChar"),
    idsDiscordJoin: document.getElementById("idsDiscordJoin"),
    idsIp: document.getElementById("idsIp"),
    idsSerial: document.getElementById("idsSerial"),
    idsRelatedList: document.getElementById("idsRelatedList"),
    refreshHistoryBtn: document.getElementById("refreshHistoryBtn"),
    unwarnReasonInput: document.getElementById("unwarnReasonInput"),
    historyWarnsList: document.getElementById("historyWarnsList"),
    historyBansList: document.getElementById("historyBansList"),
    banCapBadge: document.getElementById("banCapBadge"),
    banPresetButtons: document.getElementById("banPresetButtons"),
    banCustomWrap: document.getElementById("banCustomWrap"),
    banCustomMinutesInput: document.getElementById("banCustomMinutesInput"),
    banReasonInput: document.getElementById("banReasonInput"),
    banReasonCounter: document.getElementById("banReasonCounter"),
    actBanSubmitBtn: document.getElementById("actBanSubmitBtn"),
    dashOnline: document.getElementById("dashOnline"),
    dashDuty: document.getElementById("dashDuty"),
    dashUptime: document.getElementById("dashUptime"),
    dashTickrate: document.getElementById("dashTickrate"),
    dashDbStatus: document.getElementById("dashDbStatus"),
    dashEconDbStatus: document.getElementById("dashEconDbStatus"),
    dashAtmCount: document.getElementById("dashAtmCount"),
    dashShopCount: document.getElementById("dashShopCount"),
    dashInvSummary: document.getElementById("dashInvSummary"),
    dashTxStatsNote: document.getElementById("dashTxStatsNote"),
    dashKick24: document.getElementById("dashKick24"),
    dashWarn24: document.getElementById("dashWarn24"),
    dashBan24: document.getElementById("dashBan24"),
    dashDm24: document.getElementById("dashDm24"),
    dashLogsList: document.getElementById("dashLogsList"),
    refreshDashBtn: document.getElementById("refreshDashBtn"),
    bansFilterPills: document.getElementById("bansFilterPills"),
    bansSearchInput: document.getElementById("bansSearchInput"),
    bansSearchBtn: document.getElementById("bansSearchBtn"),
    unbanReasonInput: document.getElementById("unbanReasonInput"),
    bansPrevBtn: document.getElementById("bansPrevBtn"),
    bansPageLabel: document.getElementById("bansPageLabel"),
    bansNextBtn: document.getElementById("bansNextBtn"),
    bansTableList: document.getElementById("bansTableList"),
    logsCategoryPills: document.getElementById("logsCategoryPills"),
    logsSecBtn: document.getElementById("logsSecBtn"),
    logsActionInput: document.getElementById("logsActionInput"),
    logsSearchInput: document.getElementById("logsSearchInput"),
    logsSearchBtn: document.getElementById("logsSearchBtn"),
    logsPrevBtn: document.getElementById("logsPrevBtn"),
    logsPageLabel: document.getElementById("logsPageLabel"),
    logsNextBtn: document.getElementById("logsNextBtn"),
    logsTableList: document.getElementById("logsTableList"),
    confirmOverlay: document.getElementById("confirmOverlay"),
    confirmBadge: document.getElementById("confirmBadge"),
    confirmSummary: document.getElementById("confirmSummary"),
    confirmTarget: document.getElementById("confirmTarget"),
    confirmParam: document.getElementById("confirmParam"),
    confirmReason: document.getElementById("confirmReason"),
    confirmFooterNote: document.getElementById("confirmFooterNote"),
    confirmCancelBtn: document.getElementById("confirmCancelBtn"),
    confirmProceedBtn: document.getElementById("confirmProceedBtn"),
    mainModeBadge: document.getElementById("mainModeBadge"),
    mainModeNormalBtn: document.getElementById("mainModeNormalBtn"),
    mainModeGodBtn: document.getElementById("mainModeGodBtn"),
    mainModeNoclipBtn: document.getElementById("mainModeNoclipBtn"),
    mainHideBtn: document.getElementById("mainHideBtn"),
    mainVehPresetPills: document.getElementById("mainVehPresetPills"),
    mainVehModelInput: document.getElementById("mainVehModelInput"),
    mainVehSpawnBtn: document.getElementById("mainVehSpawnBtn"),
    mainVehFixBtn: document.getElementById("mainVehFixBtn"),
    mainVehDelBtn: document.getElementById("mainVehDelBtn"),
    mainWaypointBtn: document.getElementById("mainWaypointBtn"),
    mainTpBackBtn: document.getElementById("mainTpBackBtn"),
    tpXInput: document.getElementById("tpXInput"),
    tpYInput: document.getElementById("tpYInput"),
    tpZInput: document.getElementById("tpZInput"),
    tpIntInput: document.getElementById("tpIntInput"),
    tpVwInput: document.getElementById("tpVwInput"),
    mainTpCoordsBtn: document.getElementById("mainTpCoordsBtn"),
    mainToggleIdsBtn: document.getElementById("mainToggleIdsBtn"),
    mainCoordsText: document.getElementById("mainCoordsText"),
    mainRefreshCoordsBtn: document.getElementById("mainRefreshCoordsBtn"),
    mainCopyCoordsBtn: document.getElementById("mainCopyCoordsBtn"),
    mainHealSelfBtn: document.getElementById("mainHealSelfBtn"),
    mainHealAllReasonInput: document.getElementById("mainHealAllReasonInput"),
    mainHealAllBtn: document.getElementById("mainHealAllBtn"),
    mainClearRadiusPills: document.getElementById("mainClearRadiusPills"),
    mainClearReasonInput: document.getElementById("mainClearReasonInput"),
    mainClearAreaBtn: document.getElementById("mainClearAreaBtn"),
    annKindPills: document.getElementById("annKindPills"),
    annMessageInput: document.getElementById("annMessageInput"),
    annSendBtn: document.getElementById("annSendBtn"),
    refreshAnnBtn: document.getElementById("refreshAnnBtn"),
    annHistoryList: document.getElementById("annHistoryList"),
    navReportsCount: document.getElementById("navReportsCount"),
    reportsKindPills: document.getElementById("reportsKindPills"),
    reportsStatusPills: document.getElementById("reportsStatusPills"),
    reportsRefreshBtn: document.getElementById("reportsRefreshBtn"),
    reportsPrevBtn: document.getElementById("reportsPrevBtn"),
    reportsPageLabel: document.getElementById("reportsPageLabel"),
    reportsNextBtn: document.getElementById("reportsNextBtn"),
    reportsClearReasonInput: document.getElementById("reportsClearReasonInput"),
    reportsClearRepBtn: document.getElementById("reportsClearRepBtn"),
    reportsClearAskBtn: document.getElementById("reportsClearAskBtn"),
    reportsTableList: document.getElementById("reportsTableList"),
    reportChatTitle: document.getElementById("reportChatTitle"),
    reportChatRefreshBtn: document.getElementById("reportChatRefreshBtn"),
    reportChatList: document.getElementById("reportChatList"),
    reportChatInput: document.getElementById("reportChatInput"),
    reportChatSendBtn: document.getElementById("reportChatSendBtn"),
  };

  const state = {
    self: {
      id: -1,
      charId: 0,
      userId: 0,
      name: "",
      account: "",
      adminLevel: 0,
      rankName: "Pemain",
      duty: false,
      spectating: false,
      specTargetId: -1,
      specTargetName: "",
    },
    capabilities: { itemPanel: false, clearInv: false, setFaction: false, itemActionsReady: true, maxBanMinutes: 0, canPermBan: false, maxMuteMinutes: 60, maxMuteSeconds: 3600, maxJailSeconds: 86400 },
    itemCatalog: [],
    selectedItemId: 0,
    setFactionId: 0,
    setFactionRank: 1,
    players: [],
    selectedId: null,
    selectedCharId: 0,
    playerInfo: null,
    playerJoinDate: "-",
    playerNotes: [],
    playerIds: null,
    playerHistory: { warns: [], bans: [] },
    selectedBanPresetMin: 120,
    banUseCustom: false,
    setAdminLevel: 0,
    bansFilter: "active",
    bansPage: 1,
    bansHasMore: false,
    logsCategory: "all",
    logsPage: 1,
    logsHasMore: false,
    clearRadius: 30,
    annKind: "info",
    reportsKind: "all",
    reportsStatus: "active",
    reportsRows: [],
    reportsPage: 1,
    reportsHasMore: false,
    activeReportId: 0,
    activeReportMessages: [],
    search: "",
    sortBy: "id",
    filterChip: "all",
    activeNav: "players",
    pendingConfirm: null,
  };

  function showFeedback(message, tone = "info") {
    if (!message) {
      els.feedback.classList.add("hidden");
      return;
    }
    els.feedback.textContent = String(message);
    els.feedback.classList.remove("hidden", "is-success", "is-error");
    if (tone === "success") els.feedback.classList.add("is-success");
    else if (tone === "error") els.feedback.classList.add("is-error");
  }

  function getSelectedPlayer() {
    if (state.selectedId === null) return null;
    return state.players.find((p) => p.id === state.selectedId && p.charId === state.selectedCharId) || null;
  }

  function renderHeader() {
    const s = state.self;
    els.selfIdentity.textContent = s.name ? `${s.name} (ID: ${s.id}) · Akun: ${s.account || "-"}` : "Memuat identitas staf...";
    els.selfRankBadge.textContent = `${s.rankName || "Pemain"} · Lv ${s.adminLevel || 0}`;
    els.toggleDutyBtn.textContent = s.duty ? "ON DUTY ●" : "OFF DUTY";
    els.toggleDutyBtn.classList.toggle("tx-duty-active", Boolean(s.duty));
    els.toggleDutyBtn.disabled = !state.capabilities.aduty;

    if (s.spectating) {
      els.spectateText.textContent = `SPECTATE AKTIF — Memantau ${s.specTargetName || "Target"} (ID: ${s.specTargetId}) · Posisi asal tersimpan aman`;
      els.spectateBanner.classList.remove("hidden");
    } else {
      els.spectateBanner.classList.add("hidden");
    }

    els.moneyAccessBadge.textContent = state.capabilities.moneyAdjust ? "Owner Lv 5 · Aktif" : "Terkunci (Khusus Lv 5)";
    els.rankAccessBadge.textContent = state.capabilities.setAdmin ? "Owner Lv 5 · Aktif" : "Terkunci (Khusus Lv 5)";
    if (els.itemAccessBadge) {
      if (state.capabilities.itemPanel && state.capabilities.clearInv) {
        els.itemAccessBadge.textContent = "Give & Clear · Aktif";
      } else if (state.capabilities.itemPanel) {
        els.itemAccessBadge.textContent = "Give Item · Aktif (Lv 2+)";
      } else {
        els.itemAccessBadge.textContent = "Terkunci (Min. Lv 2)";
      }
    }
    if (els.factionAccessBadge) {
      els.factionAccessBadge.textContent = state.capabilities.setFaction ? "Senior Lv 3+ · Aktif" : "Terkunci (Min. Lv 3)";
    }

    // IDs visibility
    const canIds = Boolean(state.capabilities.viewIdentifiers);
    els.idsLockedBox.classList.toggle("hidden", canIds);
    els.idsOwnerBox.classList.toggle("hidden", !canIds);

    // admin_sec log filter visibility
    if (els.logsSecBtn) {
      els.logsSecBtn.disabled = !state.capabilities.viewSecLogs;
    }

    // Ban cap badge & presets
    const maxBan = Number(state.capabilities.maxBanMinutes) || 0;
    els.banCapBadge.textContent = state.capabilities.canPermBan
      ? "Maks: Permanen (Lv 4+)"
      : maxBan > 0
        ? `Maks: ${formatDurationMinutesLabel(maxBan)}`
        : "Terkunci (Lv 2+)";
    renderBanPresets();
    renderMainControls();
  }

  function renderMainControls() {
    const s = state.self;
    const c = state.capabilities;
    const modeLabel = s.noclip && s.godMode ? "NOCLIP + GOD" : s.noclip ? "NOCLIP" : s.godMode ? "GOD MODE" : "Normal";
    els.mainModeBadge.textContent = modeLabel;
    els.mainModeNormalBtn.classList.toggle("tx-mode-active", !s.godMode && !s.noclip);
    els.mainModeGodBtn.classList.toggle("tx-mode-active", Boolean(s.godMode));
    els.mainModeGodBtn.disabled = !c.godMode || !s.duty;

    els.mainModeNoclipBtn.textContent = s.noclip ? "NoClip: ON" : "NoClip (Lv 3+)";
    els.mainModeNoclipBtn.classList.toggle("tx-mode-active", Boolean(s.noclip));
    els.mainModeNoclipBtn.disabled = !c.noclip || (!s.noclip && !s.duty);

    els.mainHideBtn.textContent = s.hidden ? "Hide: ON" : "Hide: OFF";
    els.mainHideBtn.classList.toggle("tx-mode-active", Boolean(s.hidden));
    els.mainHideBtn.disabled = !c.toggleHide;

    els.mainWaypointBtn.textContent = s.waypointTp ? "Waypoint: ON" : "Waypoint: OFF";
    els.mainWaypointBtn.classList.toggle("tx-mode-active", Boolean(s.waypointTp));
    els.mainWaypointBtn.disabled = !c.tpWaypoint || (!s.waypointTp && !s.duty);
    els.mainTpBackBtn.disabled = !c.tpCoords || !s.hasBackPos;
    els.mainTpCoordsBtn.disabled = !c.tpCoords;

    els.mainVehSpawnBtn.disabled = !c.vehFixDel;
    els.mainVehFixBtn.disabled = !c.vehFixDel;
    els.mainVehDelBtn.disabled = !c.vehFixDel;

    els.mainToggleIdsBtn.textContent = s.playerIds ? "Player IDs: ON" : "Player IDs: OFF";
    els.mainToggleIdsBtn.classList.toggle("tx-mode-active", Boolean(s.playerIds));
    els.mainToggleIdsBtn.disabled = !c.toggleIds || (!s.playerIds && !s.duty);

    els.mainHealSelfBtn.disabled = !c.healSelf;
    els.mainHealAllBtn.disabled = !c.healAll;
    els.mainClearAreaBtn.disabled = !c.clearArea;
    els.annSendBtn.disabled = !c.announce;
    els.reportsClearRepBtn.disabled = !c.reportsClear;
    els.reportsClearAskBtn.disabled = !c.reportsClear;
  }

  function selectSetAdminLevel(lvl) {
    const safeLvl = Math.max(0, Math.min(4, Number.parseInt(String(lvl), 10) || 0));
    state.setAdminLevel = safeLvl;
    els.setAdminLevelPills.querySelectorAll(".filter-chip").forEach((btn) => {
      btn.classList.toggle("is-active", Number(btn.dataset.level) === safeLvl);
    });
  }

  function selectSetFaction(fid, rank = null) {
    const safeFid = Math.max(0, Math.min(8, Number.parseInt(String(fid), 10) || 0));
    state.setFactionId = safeFid;
    if (rank !== null) {
      state.setFactionRank = Math.max(1, Math.min(6, Number.parseInt(String(rank), 10) || 1));
    }
    if (els.setFactionPills) {
      els.setFactionPills.querySelectorAll(".filter-chip").forEach((btn) => {
        btn.classList.toggle("is-active", Number(btn.dataset.faction) === safeFid);
      });
    }
    if (els.setFactionRankPills) {
      els.setFactionRankPills.querySelectorAll(".filter-chip").forEach((btn) => {
        btn.classList.toggle("is-active", Number(btn.dataset.frank) === state.setFactionRank);
        btn.disabled = safeFid === 0;
      });
    }
  }

  function getSelectedCatalogItem() {
    return state.itemCatalog.find((it) => Number(it.id) === Number(state.selectedItemId)) || null;
  }

  function renderItemCatalogPills() {
    if (!els.itemCatalogPills) return;
    els.itemCatalogPills.replaceChildren();
    if (!state.itemCatalog.length) {
      if (els.itemSelectedMeta) {
        els.itemSelectedMeta.textContent = "Belum ada item pada katalog database.";
      }
      return;
    }
    if (!getSelectedCatalogItem()) {
      state.selectedItemId = Number(state.itemCatalog[0].id) || 0;
    }
    for (const item of state.itemCatalog) {
      const active = Number(item.id) === Number(state.selectedItemId);
      const chip = renderItemCatalogChipElement(document, item, active);
      chip.addEventListener("click", () => {
        state.selectedItemId = Number(item.id) || 0;
        renderItemCatalogPills();
        syncActionButtons();
      });
      els.itemCatalogPills.appendChild(chip);
    }
    const sel = getSelectedCatalogItem();
    if (sel && els.itemSelectedMeta) {
      const cap = Math.max(1, Number(sel.maxStack) || 10);
      const wg = Number(sel.weightGram) || 0;
      const wgStr = wg >= 1000 ? `${(wg / 1000).toFixed(2).replace(".", ",")} kg` : `${wg} g`;
      els.itemSelectedMeta.textContent = `Terpilih: #${sel.id} ${sel.name} · Maks stack: ${cap} · Berat/unit: ${wgStr} · Wajib alasan >= ${REASON_MIN_LEN} karakter.`;
      if (els.itemQtyInput) {
        els.itemQtyInput.max = String(cap);
        const curQty = Number.parseInt(els.itemQtyInput.value, 10);
        if (!Number.isInteger(curQty) || curQty < 1) els.itemQtyInput.value = "1";
        else if (curQty > cap) els.itemQtyInput.value = String(cap);
      }
    }
  }

  function renderReportChat() {
    const activeTicket = state.reportsRows.find((r) => Number(r.id) === Number(state.activeReportId)) || null;
    const hasActive = state.activeReportId > 0;
    const isClosed = Boolean(activeTicket && activeTicket.status !== "open" && activeTicket.status !== "claimed");

    els.reportChatTitle.textContent = hasActive
      ? `CHAT TIKET #${state.activeReportId}${activeTicket ? ` · ${activeTicket.reporterName || "-"} (${String(activeTicket.status || "").toUpperCase()})` : ""}`
      : "CHAT TIKET — PILIH TIKET";
    els.reportChatRefreshBtn.disabled = !hasActive;
    els.reportChatInput.disabled = !hasActive || isClosed;
    els.reportChatSendBtn.disabled = !hasActive || isClosed;

    els.reportChatList.replaceChildren();
    if (!hasActive) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = 'Klik tombol "Chat" atau "Claim" pada tiket di kiri untuk berkomunikasi langsung dengan pelapor.';
      els.reportChatList.appendChild(empty);
      return;
    }
    if (!state.activeReportMessages.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Belum ada pesan percakapan pada tiket ini.";
      els.reportChatList.appendChild(empty);
      return;
    }
    for (const m of state.activeReportMessages) {
      els.reportChatList.appendChild(renderReportChatBubbleElement(document, m));
    }
    els.reportChatList.scrollTop = els.reportChatList.scrollHeight;
  }

  function openReportChat(ticket) {
    if (!ticket || !ticket.id) return;
    state.activeReportId = Number(ticket.id);
    state.activeReportMessages = [];
    renderReportsTableFromState();
    renderReportChat();
    emitCef("admin:req_report_msgs", state.activeReportId);
  }

  function renderReportsTableFromState() {
    els.reportsTableList.replaceChildren();
    const rows = state.reportsRows;
    if (!rows.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada tiket pada filter ini.";
      els.reportsTableList.appendChild(empty);
      return;
    }

    for (const ticket of rows) {
      const el = renderReportRowElement(document, ticket, {
        isSelected: Number(ticket.id) === Number(state.activeReportId),
        onOpenChat(tk) {
          openReportChat(tk);
        },
        onAction(action, tk, rawNote) {
          if (action === "resolve" || action === "dismiss") {
            const check = validateTicketResolution(rawNote);
            if (!check.ok) return showFeedback(check.error, "error");
            emitCef("admin:report_action", action, tk.id, check.clean);
            return;
          }
          if (action === "claim") {
            state.activeReportId = Number(tk.id);
          }
          emitCef("admin:report_action", action, tk.id, "");
        },
      });
      els.reportsTableList.appendChild(el);
    }
  }

  function renderReportsTable(data) {
    state.reportsPage = Number(data?.page) || 1;
    state.reportsHasMore = Boolean(data?.hasNext);
    state.reportsRows = Array.isArray(data?.rows) ? data.rows : [];
    els.navReportsCount.textContent = String(Number(data?.openCount) || 0);
    els.reportsPageLabel.textContent = `Hal ${state.reportsPage}`;
    els.reportsPrevBtn.disabled = state.reportsPage <= 1;
    els.reportsNextBtn.disabled = !state.reportsHasMore;
    renderReportsTableFromState();
    renderReportChat();
  }

  function renderAnnouncements(rows) {
    els.annHistoryList.replaceChildren();
    if (!rows.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Belum ada riwayat pengumuman global.";
      els.annHistoryList.appendChild(empty);
      return;
    }
    for (const row of rows) {
      els.annHistoryList.appendChild(
        renderAuditLogRowElement(document, { id: row.id, category: "admin", action: "announce", summary: row.summary, ts: row.ts })
      );
    }
  }

  function renderBanPresets() {
    els.banPresetButtons.replaceChildren();
    const canPerm = Boolean(state.capabilities.canPermBan);
    const maxBan = Number(state.capabilities.maxBanMinutes) || 0;

    for (const preset of BAN_DURATION_PRESETS) {
      const btn = document.createElement("button");
      btn.type = "button";
      const allowed = preset.minutes === 0 ? canPerm : (canPerm || preset.minutes <= maxBan);
      const active = !state.banUseCustom && state.selectedBanPresetMin === preset.minutes;
      btn.className = active ? "ban-preset-btn is-active" : "ban-preset-btn";
      btn.textContent = preset.label;
      btn.disabled = !allowed;
      btn.addEventListener("click", () => {
        state.banUseCustom = false;
        state.selectedBanPresetMin = preset.minutes;
        els.banCustomWrap.classList.add("hidden");
        renderBanPresets();
        syncBanButton();
      });
      els.banPresetButtons.appendChild(btn);
    }

    const customBtn = document.createElement("button");
    customBtn.type = "button";
    customBtn.className = state.banUseCustom ? "ban-preset-btn is-active" : "ban-preset-btn";
    customBtn.textContent = "Kustom";
    customBtn.disabled = !state.capabilities.ban24h;
    customBtn.addEventListener("click", () => {
      state.banUseCustom = true;
      els.banCustomWrap.classList.remove("hidden");
      renderBanPresets();
      syncBanButton();
    });
    els.banPresetButtons.appendChild(customBtn);
  }

  function getSelectedBanMinutes() {
    if (state.banUseCustom) {
      return Number.parseInt(els.banCustomMinutesInput.value, 10);
    }
    return state.selectedBanPresetMin;
  }

  function syncBanButton() {
    const target = getSelectedPlayer();
    const clean = sanitizeSingleLine(els.banReasonInput.value);
    els.banReasonCounter.textContent = `${clean.length} / ${REASON_MIN_LEN} min`;
    els.banReasonCounter.classList.toggle("is-ok", clean.length >= REASON_MIN_LEN);

    if (!target || !state.capabilities.ban24h) {
      els.actBanSubmitBtn.disabled = true;
      return;
    }
    const same = Number(state.self.id) === Number(target.id);
    const higher = canActByHierarchy(state.self.adminLevel || 0, target.adminLevel || 0, false, same);
    const check = validateBanAction({
      minutes: getSelectedBanMinutes(),
      reason: els.banReasonInput.value,
      maxBanMinutes: state.capabilities.maxBanMinutes,
      canPermBan: state.capabilities.canPermBan,
    });
    els.actBanSubmitBtn.disabled = !higher || !check.ok;
  }

  const inspector = document.querySelector(".player-inspector");
  const dismissInspector = document.getElementById("closeInspector");
  dismissInspector.onclick = () => {
    inspector.classList.remove("is-open");
    els.playersList.querySelector(".is-selected")?.focus();
  };

  function renderPlayersList() {
    const filtered = filterAndSortPlayers(state.players, {
      search: state.search,
      sortBy: state.sortBy,
      filterChip: state.filterChip,
    });
    els.navPlayersCount.textContent = String(state.players.length);
    els.playersCountLabel.textContent = String(filtered.length);
    els.playersList.replaceChildren();

    if (!filtered.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = state.players.length ? "Tidak ada pemain yang cocok dengan pencarian/filter." : "Belum ada pemain online.";
      els.playersList.appendChild(empty);
      return;
    }

    for (const p of filtered) {
      const isSelected = p.id === state.selectedId && p.charId === state.selectedCharId;
      const row = renderPlayerRowElement(document, p, isSelected);
      row.addEventListener("click", () => {
        inspector.classList.add("is-open");
        state.selectedId = p.id;
        state.selectedCharId = p.charId;
        state.playerInfo = null;
        state.playerJoinDate = "-";
        state.playerNotes = [];
        state.playerIds = null;
        state.playerHistory = { warns: [], bans: [] };
        selectSetAdminLevel(Math.min(4, Math.max(0, Number(p.adminLevel) || 0)));
        selectSetFaction(Number(p.factionId) || 0, Math.max(1, Number(p.factionRank) || 1));
        renderPlayersList();
        renderInspector();
        renderPlayerIds();
        renderPlayerHistory();
        dismissInspector.focus();
        emitCef("admin:req_player_info", p.id, p.charId);
      });
      els.playersList.appendChild(row);
    }
  }

  function renderInspector() {
    const target = getSelectedPlayer();
    if (!target) {
      inspector.classList.remove("is-open");
      els.inspectorEmpty.classList.remove("hidden");
      els.inspectorContent.classList.add("hidden");
      return;
    }

    els.inspectorEmpty.classList.add("hidden");
    els.inspectorContent.classList.remove("hidden");
    els.targetNameTitle.textContent = `${target.name} (ID: ${target.id})`;
    els.targetMetaLine.textContent = `Akun: ${target.account || "-"} · Char #${target.charId} · ${target.rankName || "Pemain"} (Lv ${target.adminLevel || 0})`;

    els.targetStatusPills.replaceChildren();
    const badges = [];
    if (target.duty) badges.push({ label: "ON DUTY", cls: "p-badge p-badge--duty" });
    if (target.jailed) badges.push({ label: "JAIL", cls: "p-badge p-badge--jail" });
    if (target.muted) badges.push({ label: "MUTE", cls: "p-badge p-badge--mute" });
    if (target.frozen) badges.push({ label: "FROZEN", cls: "p-badge p-badge--frozen" });
    if (target.ko) badges.push({ label: "KO", cls: "p-badge p-badge--ko" });
    for (const b of badges) {
      const span = document.createElement("span");
      span.className = b.cls;
      span.textContent = b.label;
      els.targetStatusPills.appendChild(span);
    }

    const isSpecTarget = state.self.spectating && state.self.specTargetId === target.id;
    els.actSpectateBtn.textContent = isSpecTarget ? "Stop Spectate" : "Spectate";
    els.actFreezeBtn.textContent = target.frozen ? "Unfreeze" : "Freeze";
    els.actMuteBtn.textContent = target.muted ? "Unmute" : "Mute";
    els.actJailBtn.textContent = target.jailed ? "Unjail" : "Jail";

    syncActionButtons();
    syncBanButton();
    renderPlayerInfoFields();
    renderPlayerNotes();
  }

  function syncActionButtons() {
    const target = getSelectedPlayer();
    const reasonText = els.actionReasonInput.value;
    const dmText = els.dmMessageInput.value;
    const cleanReason = sanitizeSingleLine(reasonText);

    els.reasonCounter.textContent = `${cleanReason.length} / ${REASON_MIN_LEN} min`;
    els.reasonCounter.classList.toggle("is-ok", cleanReason.length >= REASON_MIN_LEN);

    const states = computeActionStates({
      self: state.self,
      target,
      capabilities: state.capabilities,
      reason: reasonText,
      setAdminReason: els.setAdminReasonInput.value,
      itemReason: els.itemReasonInput ? els.itemReasonInput.value : "",
      setFactionReason: els.setFactionReasonInput ? els.setFactionReasonInput.value : "",
      dmText,
      selectedItemId: state.selectedItemId,
    });

    const isSpecTarget = Boolean(target && state.self.spectating && state.self.specTargetId === target.id);
    els.actGotoBtn.disabled = states.gotoDisabled;
    els.actBringBtn.disabled = states.bringDisabled;
    els.actSpectateBtn.disabled = isSpecTarget ? !state.capabilities.spectate : states.spectateDisabled;
    els.actFreezeBtn.disabled = states.freezeDisabled;
    els.actHealBtn.disabled = states.healDisabled;
    els.actDmBtn.disabled = states.dmDisabled;
    els.actWarnBtn.disabled = states.warnDisabled;
    els.actKickBtn.disabled = states.kickDisabled;
    els.actMuteBtn.disabled = states.muteDisabled;
    els.actJailBtn.disabled = states.jailDisabled;
    els.actGiveMoneyBtn.disabled = states.moneyDisabled;
    els.actSetMoneyBtn.disabled = states.moneyDisabled;
    els.actSetAdminBtn.disabled = states.setAdminDisabled;
    if (els.actGiveItemBtn) els.actGiveItemBtn.disabled = states.giveItemDisabled;
    if (els.actClearInvBtn) els.actClearInvBtn.disabled = states.clearInvDisabled;
    if (els.actSetFactionBtn) els.actSetFactionBtn.disabled = states.setFactionDisabled;
  }

  function renderPlayerInfoFields() {
    const info = state.playerInfo;
    if (!info) {
      els.infoPlaytime.textContent = "Memuat...";
      els.infoSession.textContent = state.playerJoinDate || "-";
      els.infoHealth.textContent = "-";
      els.infoNeeds.textContent = "-";
      els.infoCash.textContent = "-";
      els.infoBank.textContent = "-";
      els.infoWorld.textContent = "-";
      els.infoModState.textContent = "-";
      if (els.infoFaction) els.infoFaction.textContent = "-";
      els.infoCoords.textContent = "-";
      return;
    }

    els.infoPlaytime.textContent = formatDurationSec(info.playtimeSec);
    els.infoSession.textContent = `${formatDurationSec(info.sessionSec)} · ${state.playerJoinDate}`;
    els.infoHealth.textContent = `${info.health} HP / ${info.armour} AP`;
    els.infoNeeds.textContent = `${info.hunger}% / ${info.thirst}% / ${info.stress}%`;
    els.infoCash.textContent = formatUsd(info.cash);
    els.infoBank.textContent = formatUsd(info.bank);
    els.infoWorld.textContent = `Int ${info.interior} · VW ${info.vw} · Warn ${info.activeWarns || 0}`;
    const jailTxt = info.jailed ? `Jail ${formatDurationSec(info.jailRemSec)}` : "Bebas";
    const muteTxt = info.muted ? `Mute ${formatDurationSec(info.muteRemSec)}` : "Chat Aktif";
    els.infoModState.textContent = `${jailTxt} · ${muteTxt}`;
    if (els.infoFaction) els.infoFaction.textContent = formatFactionLabel(info.factionId, info.factionRank);
    els.infoCoords.textContent = `${Number(info.posX).toFixed(2)}, ${Number(info.posY).toFixed(2)}, ${Number(info.posZ).toFixed(2)} (${info.ping}ms)`;
  }

  function renderPlayerNotes() {
    els.notesList.replaceChildren();
    const target = getSelectedPlayer();
    if (!state.playerNotes.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Belum ada catatan staf aktif pada akun ini.";
      els.notesList.appendChild(empty);
      return;
    }
    for (const note of state.playerNotes) {
      const el = renderNoteRowElement(document, note, {
        canRevoke: Boolean(state.capabilities.noteRevoke),
        onRevoke(n) {
          const check = validateReason(els.actionReasonInput.value);
          if (!check.ok) {
            showFeedback("Isi alasan minimal 10 karakter pada kotak Alasan Moderasi (Actions) sebelum mengarsipkan catatan.", "error");
            return;
          }
          if (!target) return;
          emitCef("admin:note_action", "revoke", target.userId, n.id, check.clean);
        },
      });
      els.notesList.appendChild(el);
    }
  }

  function renderPlayerIds() {
    const d = state.playerIds;
    if (!d) {
      els.idsUserChar.textContent = "-";
      els.idsDiscordJoin.textContent = "-";
      els.idsIp.textContent = "(Klik 'Muat IDs' untuk memuat & mencatat audit)";
      els.idsSerial.textContent = "-";
      els.idsRelatedList.replaceChildren();
      return;
    }
    els.idsUserChar.textContent = `User #${d.userId} · Char #${d.targetCharId}`;
    els.idsDiscordJoin.textContent = `${d.discordId || "-"} · ${d.joinDate || "-"}`;
    els.idsIp.textContent = d.ip || "-";
    els.idsSerial.textContent = d.serial || "(tidak tersedia)";
    els.idsAuditNotice.textContent = d.auditNotice || "Tercatat di audit_logs (view_identifiers).";

    els.idsRelatedList.replaceChildren();
    const rel = Array.isArray(d.relatedAccounts) ? d.relatedAccounts : [];
    if (!rel.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada akun lain dengan kesamaan IP atau serial GPCI.";
      els.idsRelatedList.appendChild(empty);
      return;
    }
    for (const acc of rel) {
      const card = document.createElement("div");
      card.className = "record-card";
      card.setAttribute("role", "listitem");
      card.textContent = `User #${acc.userId} · ${acc.username} (Role Lv ${acc.role})`;
      els.idsRelatedList.appendChild(card);
    }
  }

  function renderPlayerHistory() {
    els.historyWarnsList.replaceChildren();
    const warns = state.playerHistory.warns || [];
    if (!warns.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada riwayat peringatan pada akun ini.";
      els.historyWarnsList.appendChild(empty);
    } else {
      for (const w of warns) {
        const el = renderWarnRowElement(document, w, {
          canUnwarn: Boolean(state.capabilities.unwarn),
          onUnwarn(warnObj) {
            const check = validateReason(els.unwarnReasonInput.value);
            if (!check.ok) {
              showFeedback("Isi alasan pencabutan warn minimal 10 karakter terlebih dahulu.", "error");
              return;
            }
            emitCef("admin:unwarn", warnObj.id, check.clean);
            els.unwarnReasonInput.value = "";
            const t = getSelectedPlayer();
            if (t) setTimeout(() => emitCef("admin:req_player_history", t.id, t.charId), 300);
          },
        });
        els.historyWarnsList.appendChild(el);
      }
    }

    els.historyBansList.replaceChildren();
    const bans = state.playerHistory.bans || [];
    if (!bans.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada riwayat ban pada akun ini.";
      els.historyBansList.appendChild(empty);
    } else {
      for (const b of bans) {
        els.historyBansList.appendChild(renderBanRowElement(document, b, { canUnban: false }));
      }
    }
  }

  function renderBansTable(data) {
    state.bansPage = Number(data?.page) || 1;
    state.bansHasMore = Boolean(data?.hasMore);
    els.bansPageLabel.textContent = `Hal ${state.bansPage}`;
    els.bansPrevBtn.disabled = state.bansPage <= 1;
    els.bansNextBtn.disabled = !state.bansHasMore;

    els.bansTableList.replaceChildren();
    const rows = Array.isArray(data?.rows) ? data.rows : [];
    if (!rows.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada data ban pada halaman/filter ini.";
      els.bansTableList.appendChild(empty);
      return;
    }

    const canUnban = Boolean(state.capabilities.unbanOwn || state.capabilities.unbanAny);
    for (const ban of rows) {
      const el = renderBanRowElement(document, ban, {
        canUnban,
        onUnban(b) {
          const check = validateReason(els.unbanReasonInput.value);
          if (!check.ok) {
            showFeedback("Isi alasan Unban minimal 10 karakter di kolom alasan atas terlebih dahulu.", "error");
            return;
          }
          emitCef("admin:unban", b.id, check.clean);
          els.unbanReasonInput.value = "";
          setTimeout(() => requestBans(state.bansPage), 350);
        },
      });
      els.bansTableList.appendChild(el);
    }
  }

  function renderLogsTable(data) {
    state.logsPage = Number(data?.page) || 1;
    state.logsHasMore = Boolean(data?.hasMore);
    els.logsPageLabel.textContent = `Hal ${state.logsPage}`;
    els.logsPrevBtn.disabled = state.logsPage <= 1;
    els.logsNextBtn.disabled = !state.logsHasMore;

    els.logsTableList.replaceChildren();
    const rows = Array.isArray(data?.rows) ? data.rows : [];
    if (!rows.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Tidak ada log audit yang cocok dengan filter ini.";
      els.logsTableList.appendChild(empty);
      return;
    }
    for (const row of rows) {
      els.logsTableList.appendChild(renderAuditLogRowElement(document, row));
    }
  }

  function renderDashboard(data) {
    if (!data) return;
    els.dashOnline.textContent = `${Number(data.online) || 0} / ${Number(data.maxPlayers) || 0}`;
    els.dashDuty.textContent = String(Number(data.dutyAdmins) || 0);
    els.dashUptime.textContent = formatDurationSec(data.uptimeSec);
    els.dashTickrate.textContent = `${Number(data.tickRate) || 0} TPS`;

    els.dashDbStatus.textContent = data.dbOk ? "ONLINE" : "OFFLINE";
    els.dashDbStatus.classList.toggle("is-ok", Boolean(data.dbOk));
    els.dashDbStatus.classList.toggle("is-err", !data.dbOk);

    els.dashEconDbStatus.textContent = data.econDbOk ? "ONLINE" : "OFFLINE";
    els.dashEconDbStatus.classList.toggle("is-ok", Boolean(data.econDbOk));
    els.dashEconDbStatus.classList.toggle("is-err", !data.econDbOk);

    const txStats = data.txStats || {};
    els.dashAtmCount.textContent = String(Number(txStats.activeAtms) || 0);
    if (els.dashShopCount) {
      els.dashShopCount.textContent = String(Number(txStats.activeShops) || 0);
    }
    if (els.dashInvSummary) {
      const stCount = Number(txStats.activeStorages) || 0;
      const catCount = Number(txStats.catalogItems) || 0;
      els.dashInvSummary.textContent = `${stCount} loker · ${catCount} item`;
    }
    els.dashTxStatsNote.textContent = txStats.note || "Statistik sistem aktif.";

    const mod24 = data.mod24h || {};
    els.dashKick24.textContent = String(Number(mod24.kicks) || 0);
    els.dashWarn24.textContent = String(Number(mod24.warns) || 0);
    els.dashBan24.textContent = String(Number(mod24.bans) || 0);
    els.dashDm24.textContent = String(Number(mod24.dms) || 0);

    els.dashLogsList.replaceChildren();
    const logs = Array.isArray(data.recentLogs) ? data.recentLogs : [];
    if (!logs.length) {
      const empty = document.createElement("div");
      empty.className = "list-empty";
      empty.textContent = "Belum ada catatan audit_logs terbaru.";
      els.dashLogsList.appendChild(empty);
      return;
    }
    for (const row of logs) {
      els.dashLogsList.appendChild(renderAuditLogRowElement(document, row));
    }
  }

  function openConfirmDialog(pending) {
    state.pendingConfirm = pending;
    els.confirmBadge.textContent = pending.badge || "Aksi Sensitif";
    els.confirmSummary.textContent = pending.summary;
    els.confirmTarget.textContent = pending.targetLabel;
    els.confirmParam.textContent = pending.paramLabel;
    els.confirmReason.textContent = pending.reason;
    els.confirmFooterNote.textContent = pending.footerNote || "Server akan memverifikasi izin Anda sebelum mengeksekusi.";
    els.confirmOverlay.classList.remove("hidden");
  }

  function closeConfirmDialog() {
    state.pendingConfirm = null;
    els.confirmOverlay.classList.add("hidden");
  }

  function dispatchPlayerAction(action, target, numParam = 0, textParam = "") {
    emitCef("admin:player_action", action, target ? target.id : -1, target ? target.charId : 0, numParam, textParam);
  }

  function requestBans(page = 1) {
    emitCef("admin:req_bans", state.bansFilter, sanitizeSingleLine(els.bansSearchInput.value), page);
  }

  function requestLogs(page = 1) {
    emitCef(
      "admin:req_logs",
      state.logsCategory,
      sanitizeSingleLine(els.logsActionInput.value),
      sanitizeSingleLine(els.logsSearchInput.value),
      page
    );
  }

  function requestReports(page = 1) {
    emitCef("admin:req_reports", state.reportsKind, state.reportsStatus, page);
  }

  // =========================================================================
  // Drag & Resize Panel /tx dengan Batas Aman Viewport + localStorage (Poin #5)
  // =========================================================================
  const BOUNDS_STORAGE_KEY = "ki_txpanel_bounds_v1";
  let currentBounds = null;

  function applyPanelBounds(bounds, persist = false) {
    if (!els.txShell || !bounds) return;
    const safe = clampPanelBounds({
      ...bounds,
      viewportWidth: window.innerWidth,
      viewportHeight: window.innerHeight,
    });
    currentBounds = safe;
    els.txShell.classList.add("is-custom-bounds");
    els.txShell.style.left = `${safe.x}px`;
    els.txShell.style.top = `${safe.y}px`;
    els.txShell.style.width = `${safe.width}px`;
    els.txShell.style.height = `${safe.height}px`;
    if (persist) {
      try {
        localStorage.setItem(BOUNDS_STORAGE_KEY, JSON.stringify(safe));
      } catch {
        // Abaikan jika storage penuh
      }
    }
  }

  function resetPanelLayout() {
    currentBounds = null;
    if (els.txShell) {
      els.txShell.classList.remove("is-custom-bounds");
      els.txShell.style.left = "";
      els.txShell.style.top = "";
      els.txShell.style.width = "";
      els.txShell.style.height = "";
    }
    try {
      localStorage.removeItem(BOUNDS_STORAGE_KEY);
    } catch {
      // Abaikan
    }
  }

  function restoreSavedPanelBounds() {
    try {
      const raw = localStorage.getItem(BOUNDS_STORAGE_KEY);
      if (!raw) return;
      const parsed = JSON.parse(raw);
      if (parsed && typeof parsed.width === "number" && typeof parsed.height === "number") {
        applyPanelBounds(parsed, false);
      }
    } catch {
      // Abaikan bila data rusak
    }
  }

  let dragMode = null;
  let dragStartX = 0;
  let dragStartY = 0;
  let startRect = null;

  if (els.txDragHandle && els.txShell) {
    els.txDragHandle.addEventListener("mousedown", (e) => {
      if (e.button !== 0) return;
      if (e.target && e.target.closest && e.target.closest("button, input, textarea")) return;
      const rect = els.txShell.getBoundingClientRect();
      dragMode = "move";
      dragStartX = e.clientX;
      dragStartY = e.clientY;
      startRect = { x: rect.left, y: rect.top, width: rect.width, height: rect.height };
      els.txDragHandle.classList.add("is-dragging");
      e.preventDefault();
    });
  }

  if (els.panelResizeHandle && els.txShell) {
    els.panelResizeHandle.addEventListener("mousedown", (e) => {
      if (e.button !== 0) return;
      const rect = els.txShell.getBoundingClientRect();
      dragMode = "resize";
      dragStartX = e.clientX;
      dragStartY = e.clientY;
      startRect = { x: rect.left, y: rect.top, width: rect.width, height: rect.height };
      e.preventDefault();
    });
  }

  window.addEventListener("mousemove", (e) => {
    if (!dragMode || !startRect) return;
    const dx = e.clientX - dragStartX;
    const dy = e.clientY - dragStartY;
    if (dragMode === "move") {
      applyPanelBounds({ ...startRect, x: startRect.x + dx, y: startRect.y + dy }, false);
    } else if (dragMode === "resize") {
      applyPanelBounds({ ...startRect, width: startRect.width + dx, height: startRect.height + dy }, false);
    }
  });

  window.addEventListener("mouseup", () => {
    if (!dragMode) return;
    if (els.txDragHandle) els.txDragHandle.classList.remove("is-dragging");
    if (currentBounds) applyPanelBounds(currentBounds, true);
    dragMode = null;
    startRect = null;
  });

  window.addEventListener("resize", () => {
    if (currentBounds) applyPanelBounds(currentBounds, false);
  });

  if (els.resetLayoutBtn) {
    els.resetLayoutBtn.addEventListener("click", () => {
      resetPanelLayout();
      showFeedback("Posisi dan ukuran panel /tx dikembalikan ke default.", "info");
    });
  }
  restoreSavedPanelBounds();

  function closePanel() {
    closeConfirmDialog();
    emitCef("admin:close");
  }

  // Navigation switching
  document.querySelectorAll(".tx-nav-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const nav = btn.dataset.nav;
      inspector.classList.remove("is-open");
      state.activeNav = nav;
      document.querySelectorAll(".tx-nav-btn").forEach((b) => {
        const active = b === btn;
        b.classList.toggle("is-active", active);
        b.setAttribute("aria-selected", active ? "true" : "false");
      });
      document.querySelectorAll(".tx-view").forEach((view) => {
        view.classList.toggle("is-active", view.id === `view-${nav}`);
      });
      if (nav === "dashboard") emitCef("admin:req_dashboard");
      if (nav === "players") emitCef("admin:req_players");
      if (nav === "bans") requestBans(1);
      if (nav === "logs") requestLogs(1);
      if (nav === "main") emitCef("admin:main_action", "req_coords", "");
      if (nav === "announce") emitCef("admin:req_announcements");
      if (nav === "reports") requestReports(1);
    });
  });

  // Sub-tab switching
  document.querySelectorAll(".sub-tabs .ki-tab").forEach((tab) => {
    tab.addEventListener("click", () => {
      const sub = tab.dataset.subtab;
      document.querySelectorAll(".sub-tabs .ki-tab").forEach((t) => {
        const active = t === tab;
        t.classList.toggle("is-active", active);
        t.setAttribute("aria-selected", active ? "true" : "false");
      });
      document.querySelectorAll(".sub-panel").forEach((p) => {
        p.classList.toggle("is-active", p.id === `subpanel-${sub}`);
      });
      const target = getSelectedPlayer();
      if (sub === "info" && target) emitCef("admin:req_player_info", target.id, target.charId);
      if (sub === "history" && target) emitCef("admin:req_player_history", target.id, target.charId);
    });
  });

  // Search, Sort (pure-DOM chips), Filter
  els.playerSearchInput.addEventListener("input", () => {
    state.search = els.playerSearchInput.value;
    renderPlayersList();
  });
  els.playerSortChips.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.sortBy = chip.dataset.sort || "id";
      els.playerSortChips.querySelectorAll(".filter-chip").forEach((c) => {
        c.classList.toggle("is-active", c === chip);
      });
      renderPlayersList();
    });
  });
  els.playerFilterChips.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.filterChip = chip.dataset.filter || "all";
      els.playerFilterChips.querySelectorAll(".filter-chip").forEach((c) => {
        c.classList.toggle("is-active", c === chip);
      });
      renderPlayersList();
    });
  });
  els.setAdminLevelPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      selectSetAdminLevel(chip.dataset.level);
    });
  });
  if (els.setFactionPills) {
    els.setFactionPills.querySelectorAll(".filter-chip").forEach((chip) => {
      chip.addEventListener("click", () => {
        selectSetFaction(chip.dataset.faction);
      });
    });
  }
  if (els.setFactionRankPills) {
    els.setFactionRankPills.querySelectorAll(".filter-chip").forEach((chip) => {
      chip.addEventListener("click", () => {
        if (chip.disabled) return;
        selectSetFaction(state.setFactionId, chip.dataset.frank);
      });
    });
  }

  els.actionReasonInput.addEventListener("input", syncActionButtons);
  els.setAdminReasonInput.addEventListener("input", syncActionButtons);
  if (els.itemReasonInput) els.itemReasonInput.addEventListener("input", syncActionButtons);
  if (els.itemQtyInput) els.itemQtyInput.addEventListener("input", syncActionButtons);
  if (els.setFactionReasonInput) els.setFactionReasonInput.addEventListener("input", syncActionButtons);
  els.dmMessageInput.addEventListener("input", syncActionButtons);
  els.banReasonInput.addEventListener("input", syncBanButton);
  els.banCustomMinutesInput.addEventListener("input", syncBanButton);

  // Header & Spectate actions
  els.toggleDutyBtn.addEventListener("click", () => emitCef("admin:toggle_duty"));
  els.refreshAllBtn.addEventListener("click", () => {
    emitCef("admin:req_players");
    emitCef("admin:req_dashboard");
  });
  els.refreshPlayersBtn.addEventListener("click", () => emitCef("admin:req_players"));
  els.refreshDashBtn.addEventListener("click", () => emitCef("admin:req_dashboard"));
  els.closePanelBtn.addEventListener("click", closePanel);
  els.stopSpectateBannerBtn.addEventListener("click", () => dispatchPlayerAction("spectate_stop", null, 0, ""));

  // Player actions
  els.actGotoBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) dispatchPlayerAction("goto", t, 0, "");
  });
  els.actBringBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) dispatchPlayerAction("bring", t, 0, "");
  });
  els.actSpectateBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    if (state.self.spectating && state.self.specTargetId === t.id) dispatchPlayerAction("spectate_stop", null, 0, "");
    else dispatchPlayerAction("spectate", t, 0, "");
  });
  els.actFreezeBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) dispatchPlayerAction(t.frozen ? "unfreeze" : "freeze", t, 0, sanitizeSingleLine(els.actionReasonInput.value));
  });
  els.actHealBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) dispatchPlayerAction("heal", t, 0, "");
  });
  els.actDmBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateDmMessage(els.dmMessageInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    dispatchPlayerAction("dm", t, 0, check.clean);
    els.dmMessageInput.value = "";
    syncActionButtons();
  });
  els.actWarnBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateReason(els.actionReasonInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    dispatchPlayerAction("warn", t, 0, check.clean);
    els.actionReasonInput.value = "";
    syncActionButtons();
  });
  els.actKickBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateReason(els.actionReasonInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    dispatchPlayerAction("kick", t, 0, check.clean);
    els.actionReasonInput.value = "";
    syncActionButtons();
  });
  els.actMuteBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    if (t.muted) {
      const check = validateReason(els.actionReasonInput.value);
      if (!check.ok) return showFeedback(check.error, "error");
      dispatchPlayerAction("unmute", t, 0, check.clean);
    } else {
      const check = validateMuteAction({
        minutes: els.modMinutesInput.value,
        seconds: els.modSecondsInput.value,
        reason: els.actionReasonInput.value,
        maxMuteSeconds: state.capabilities.maxMuteSeconds || (state.capabilities.maxMuteMinutes || 60) * 60,
      });
      if (!check.ok) return showFeedback(check.error, "error");
      dispatchPlayerAction("mute", t, check.totalSeconds, check.reason);
    }
    els.actionReasonInput.value = "";
    syncActionButtons();
  });
  els.actJailBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    if (t.jailed) {
      const check = validateReason(els.actionReasonInput.value);
      if (!check.ok) return showFeedback(check.error, "error");
      dispatchPlayerAction("unjail", t, 0, check.clean);
    } else {
      const check = validateJailAction({
        minutes: els.modMinutesInput.value,
        seconds: els.modSecondsInput.value,
        reason: els.actionReasonInput.value,
        maxJailSeconds: state.capabilities.maxJailSeconds || MAX_JAIL_SECONDS,
      });
      if (!check.ok) return showFeedback(check.error, "error");
      dispatchPlayerAction("jail", t, check.totalSeconds, check.reason);
    }
    els.actionReasonInput.value = "";
    syncActionButtons();
  });

  // Notes, IDs, History, Ban
  els.noteAddBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateNoteText(els.noteAddInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    emitCef("admin:note_action", "add", t.userId, 0, check.clean);
    els.noteAddInput.value = "";
  });

  els.loadIdsBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    emitCef("admin:req_player_ids", t.id, t.charId);
  });

  els.refreshHistoryBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) emitCef("admin:req_player_history", t.id, t.charId);
  });

  els.actBanSubmitBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateBanAction({
      minutes: getSelectedBanMinutes(),
      reason: els.banReasonInput.value,
      maxBanMinutes: state.capabilities.maxBanMinutes,
      canPermBan: state.capabilities.canPermBan,
    });
    if (!check.ok) return showFeedback(check.error, "error");

    if (check.needsTwoStepConfirm) {
      openConfirmDialog({
        badge: check.minutes === 0 ? "Ban Permanen (Lv 4+)" : "Ban > 24 Jam",
        action: "ban",
        target: t,
        numParam: check.minutes,
        reason: check.reason,
        summary: "Pemblokiran > 24 jam atau permanen wajib dikonfirmasi 2 langkah sebelum dieksekusi.",
        targetLabel: `${t.name} (${t.account || "-"})`,
        paramLabel: `Durasi: ${formatDurationMinutesLabel(check.minutes)}`,
        footerNote:
          check.minutes === 0
            ? "Server akan membaca ulang users.role dari database sebelum mengeksekusi ban permanen."
            : "Tindakan ini dicatat di bans & audit_logs (hanya dapat dicabut via soft-revoke UPDATE).",
      });
      return;
    }

    dispatchPlayerAction("ban", t, check.minutes, check.reason);
    els.banReasonInput.value = "";
    syncBanButton();
  });

  // Daftar Ban & Log Aksi toolbar (Pure-DOM Pills)
  els.bansSearchBtn.addEventListener("click", () => requestBans(1));
  els.bansFilterPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.bansFilter = chip.dataset.banFilter || "active";
      els.bansFilterPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
      requestBans(1);
    });
  });
  els.bansPrevBtn.addEventListener("click", () => requestBans(Math.max(1, state.bansPage - 1)));
  els.bansNextBtn.addEventListener("click", () => requestBans(state.bansPage + 1));

  els.logsSearchBtn.addEventListener("click", () => requestLogs(1));
  els.logsCategoryPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      if (chip.disabled) return;
      state.logsCategory = chip.dataset.logCat || "all";
      els.logsCategoryPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
      requestLogs(1);
    });
  });
  els.logsPrevBtn.addEventListener("click", () => requestLogs(Math.max(1, state.logsPage - 1)));
  els.logsNextBtn.addEventListener("click", () => requestLogs(state.logsPage + 1));

  // Lv 5 Destructive actions (2-step confirmation)
  function startMoneyConfirm(kind) {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateMoneyAction(kind, els.moneyAmountInput.value, els.actionReasonInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      badge: "Aksi Sensitif Lv 5",
      action: kind,
      target: t,
      numParam: check.amount,
      reason: check.reason,
      summary:
        kind === "setmoney"
          ? "Anda akan menetapkan ulang saldo uang tunai pemain ini melalui API Ekonomi."
          : "Anda akan mengubah saldo uang tunai pemain ini melalui API Ekonomi.",
      targetLabel: `${t.name} (ID: ${t.id})`,
      paramLabel: kind === "setmoney" ? `Set Tunai -> ${formatUsd(check.amount)}` : `Give Tunai ${check.amount >= 0 ? "+" : ""}${formatUsd(check.amount)}`,
      footerNote: "Server akan membaca ulang users.role = 5 dari database sebelum mengeksekusi via Econ_* API.",
    });
  }

  els.actGiveMoneyBtn.addEventListener("click", () => startMoneyConfirm("givemoney"));
  els.actSetMoneyBtn.addEventListener("click", () => startMoneyConfirm("setmoney"));
  els.actSetAdminBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const rawReason = sanitizeSingleLine(els.setAdminReasonInput.value)
      ? els.setAdminReasonInput.value
      : els.actionReasonInput.value;
    const check = validateSetAdminAction(state.setAdminLevel, rawReason);
    if (!check.ok) return showFeedback(check.error, "error");
    const labelMap = ["Pemain (0)", "Helper (1)", "Moderator (2)", "Senior Admin (3)", "Head Admin (4)"];
    openConfirmDialog({
      badge: "Aksi Sensitif Lv 5",
      action: "setadmin",
      target: t,
      numParam: check.level,
      reason: check.reason,
      summary: "Perubahan level admin akan menutup otomatis panel /tx milik target jika sedang terbuka.",
      targetLabel: `${t.name} (${t.account || "-"})`,
      paramLabel: `Level ${t.adminLevel || 0} -> ${labelMap[check.level]}`,
      footerNote: "Server akan membaca ulang users.role = 5 dari database sebelum mengubah role target.",
    });
  });

  els.actGiveItemBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const item = getSelectedCatalogItem();
    if (!item) return showFeedback("Pilih item dari katalog terlebih dahulu.", "error");
    const rawReason = sanitizeSingleLine(els.itemReasonInput?.value || "")
      ? els.itemReasonInput.value
      : els.actionReasonInput.value;
    const check = validateGiveItemAction({
      itemId: item.id,
      qty: els.itemQtyInput?.value,
      maxStack: item.maxStack,
      reason: rawReason,
    });
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      badge: "Give Item (Lv 2+)",
      action: "giveitem",
      target: t,
      numParam: check.itemId,
      reason: check.reason,
      textParam: `${check.qty}~${check.reason}`,
      summary: "Item akan diberikan secara atomik ke tas pemain target melalui transaksi MariaDB.",
      targetLabel: `${t.name} (ID: ${t.id})`,
      paramLabel: `${check.qty}x ${item.name} (#${item.id})`,
      footerNote: "Tercatat permanen di audit_logs (action: giveitem) & batas berat 20,00 kg tetap ditegakkan.",
    });
  });

  els.actClearInvBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const rawReason = sanitizeSingleLine(els.itemReasonInput?.value || "")
      ? els.itemReasonInput.value
      : els.actionReasonInput.value;
    const check = validateReason(rawReason);
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      badge: "Clear Inventory (Lv 3+)",
      action: "clearinv",
      target: t,
      numParam: 0,
      reason: check.clean,
      textParam: check.clean,
      summary: "PERHATIAN: Seluruh isi slot tas pemain target akan dikosongkan permanen.",
      targetLabel: `${t.name} (ID: ${t.id})`,
      paramLabel: "Kosongkan Seluruh Tas (20 Slot)",
      footerNote: "Operasi atomik di MariaDB & tercatat permanen di audit_logs (action: clearinv).",
    });
  });

  if (els.actSetFactionBtn) {
    els.actSetFactionBtn.addEventListener("click", () => {
      const t = getSelectedPlayer();
      if (!t) return;
      const rawReason = sanitizeSingleLine(els.setFactionReasonInput?.value || "")
        ? els.setFactionReasonInput.value
        : els.actionReasonInput.value;
      const check = validateSetFactionAction(state.setFactionId, state.setFactionRank, rawReason);
      if (!check.ok) return showFeedback(check.error, "error");
      openConfirmDialog({
        badge: "Set Faksi (Lv 3+)",
        action: "setfaction",
        target: t,
        numParam: check.encodedParam,
        reason: check.reason,
        textParam: check.reason,
        summary: "Penugasan faksi pemain akan langsung diperbarui ke MariaDB dan menyinkronkan Panel Duty faksi.",
        targetLabel: `${t.name} (ID: ${t.id})`,
        paramLabel: `${formatFactionLabel(t.factionId, t.factionRank)} -> ${formatFactionLabel(check.factionId, check.rank)}`,
        footerNote: "Tercatat permanen di audit_logs (action: setfaction). Duty aktif lama akan dihentikan otomatis.",
      });
    });
  }

  els.confirmCancelBtn.addEventListener("click", closeConfirmDialog);
  els.confirmProceedBtn.addEventListener("click", () => {
    const p = state.pendingConfirm;
    if (!p) return;
    closeConfirmDialog();
    if (p.eventType === "main_action") {
      emitCef("admin:main_action", p.action, p.paramStr || "");
      if (p.action === "heal_all") els.mainHealAllReasonInput.value = "";
      if (p.action === "clear_area") els.mainClearReasonInput.value = "";
      return;
    }
    if (p.eventType === "announce") {
      emitCef("admin:announce", p.kind, p.reason);
      els.annMessageInput.value = "";
      return;
    }
    if (p.eventType === "report_action") {
      emitCef("admin:report_action", p.action, 0, p.reason);
      els.reportsClearReasonInput.value = "";
      return;
    }
    dispatchPlayerAction(p.action, p.target, p.numParam, p.textParam !== undefined ? p.textParam : p.reason);
    els.moneyAmountInput.value = "";
    els.actionReasonInput.value = "";
    els.setAdminReasonInput.value = "";
    if (els.itemReasonInput) els.itemReasonInput.value = "";
    if (els.setFactionReasonInput) els.setFactionReasonInput.value = "";
    els.banReasonInput.value = "";
    syncActionButtons();
    syncBanButton();
  });

  // Tab Main, Tab Pengumuman, & Tab Tiket handlers (Irisan 4 & 5)
  els.mainModeNormalBtn.addEventListener("click", () => emitCef("admin:main_action", "mode_normal", ""));
  els.mainModeGodBtn.addEventListener("click", () => emitCef("admin:main_action", "mode_god", ""));
  els.mainModeNoclipBtn.addEventListener("click", () => emitCef("admin:main_action", "mode_noclip", ""));
  els.mainHideBtn.addEventListener("click", () => emitCef("admin:main_action", "toggle_hide", ""));
  els.mainWaypointBtn.addEventListener("click", () => emitCef("admin:main_action", "tp_waypoint_toggle", ""));
  els.mainTpBackBtn.addEventListener("click", () => emitCef("admin:main_action", "tp_back", ""));
  els.mainTpCoordsBtn.addEventListener("click", () => {
    const check = validateCoordsInput(
      els.tpXInput.value,
      els.tpYInput.value,
      els.tpZInput.value,
      els.tpIntInput.value,
      els.tpVwInput.value
    );
    if (!check.ok) return showFeedback(check.error, "error");
    emitCef("admin:main_action", "tp_coords", `${check.x}~${check.y}~${check.z}~${check.interior}~${check.vw}`);
  });
  els.mainVehPresetPills.addEventListener("click", (ev) => {
    const btn = ev.target.closest("button[data-veh-model]");
    if (!btn) return;
    const m = btn.dataset.vehModel || "560";
    els.mainVehModelInput.value = m;
    els.mainVehPresetPills.querySelectorAll(".filter-chip").forEach((b) => {
      b.classList.toggle("is-active", b === btn);
    });
  });
  els.mainVehSpawnBtn.addEventListener("click", () => {
    const check = validateSpawnVehicleModel(els.mainVehModelInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    emitCef("admin:main_action", "veh_spawn", `${check.model}~1~1`);
  });
  els.mainVehFixBtn.addEventListener("click", () => emitCef("admin:main_action", "veh_fix", ""));
  els.mainVehDelBtn.addEventListener("click", () => emitCef("admin:main_action", "veh_delete", ""));
  els.mainToggleIdsBtn.addEventListener("click", () => emitCef("admin:main_action", "toggle_ids", ""));
  els.mainRefreshCoordsBtn.addEventListener("click", () => emitCef("admin:main_action", "req_coords", ""));
  els.mainCopyCoordsBtn.addEventListener("click", () => {
    const txt = els.mainCoordsText.value || "";
    if (!txt) return;
    if (navigator.clipboard && typeof navigator.clipboard.writeText === "function") {
      navigator.clipboard
        .writeText(txt)
        .then(() => showFeedback("Koordinat disalin ke clipboard.", "success"))
        .catch(() => {
          els.mainCoordsText.select();
          showFeedback("Clipboard CEF dibatasi — teks koordinat sudah dipilih untuk disalin manual (Ctrl+C).", "info");
        });
    } else {
      els.mainCoordsText.select();
      showFeedback("Teks koordinat siap disalin manual (Ctrl+C).", "info");
    }
  });
  els.mainHealSelfBtn.addEventListener("click", () => emitCef("admin:main_action", "heal_self", ""));
  els.mainHealAllBtn.addEventListener("click", () => {
    const check = validateReason(els.mainHealAllReasonInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      eventType: "main_action",
      badge: "Aksi Massal Lv 4+",
      action: "heal_all",
      paramStr: check.clean,
      summary: "Memulihkan HP & kebutuhan seluruh pemain online di server (cooldown 60 detik).",
      targetLabel: "Seluruh Pemain Online",
      paramLabel: "Heal All Players",
      reason: check.clean,
      footerNote: "Server akan membaca ulang users.role >= 4 dari database sebelum mengeksekusi.",
    });
  });
  els.mainClearRadiusPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.clearRadius = Number(chip.dataset.radius) || 30;
      els.mainClearRadiusPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
    });
  });
  els.mainClearAreaBtn.addEventListener("click", () => {
    const check = validateClearAreaAction(state.clearRadius, els.mainClearReasonInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      eventType: "main_action",
      badge: "Aksi Area Lv 3+",
      action: "clear_area",
      paramStr: `${check.radius}~${check.reason}`,
      summary: "Menghapus HANYA kendaraan kosong tanpa penumpang dalam radius terpilih (cooldown 30 detik).",
      targetLabel: `Radius ${check.radius} meter`,
      paramLabel: "Clear Area (Kendaraan Kosong)",
      reason: check.reason,
      footerNote: "Kendaraan berpenumpang dan objek peta tidak akan dihapus.",
    });
  });
  els.annKindPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.annKind = chip.dataset.annKind || "info";
      els.annKindPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
    });
  });
  els.annSendBtn.addEventListener("click", () => {
    const check = validateAnnouncement(state.annKind, els.annMessageInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    openConfirmDialog({
      eventType: "announce",
      badge: "Pengumuman Global",
      kind: check.kind,
      summary: "Mengirim pengumuman ke Banner Atas-Tengah DENGAN suara notifikasi ke seluruh pemain online (cooldown 10 detik).",
      targetLabel: "Seluruh Pemain Online",
      paramLabel: `Kategori: ${check.kind.toUpperCase()}`,
      reason: check.clean,
      footerNote: "Tercatat permanen di tabel audit_logs.",
    });
  });
  els.refreshAnnBtn.addEventListener("click", () => emitCef("admin:req_announcements"));

  // Tab Tiket handlers (Pure-DOM Filter Pills + Live Chat 2 Arah)
  els.reportsRefreshBtn.addEventListener("click", () => requestReports(state.reportsPage));
  els.reportsKindPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.reportsKind = chip.dataset.reportKind || "all";
      els.reportsKindPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
      requestReports(1);
    });
  });
  els.reportsStatusPills.querySelectorAll(".filter-chip").forEach((chip) => {
    chip.addEventListener("click", () => {
      state.reportsStatus = chip.dataset.reportStatus || "active";
      els.reportsStatusPills.querySelectorAll(".filter-chip").forEach((c) => c.classList.toggle("is-active", c === chip));
      requestReports(1);
    });
  });
  els.reportsPrevBtn.addEventListener("click", () => requestReports(Math.max(1, state.reportsPage - 1)));
  els.reportsNextBtn.addEventListener("click", () => requestReports(state.reportsPage + 1));

  function sendAdminTicketChat() {
    if (state.activeReportId <= 0) return;
    const clean = sanitizeSingleLine(els.reportChatInput.value);
    if (!clean) return;
    emitCef("admin:report_send_msg", state.activeReportId, clean);
    els.reportChatInput.value = "";
  }
  els.reportChatRefreshBtn.addEventListener("click", () => {
    if (state.activeReportId > 0) emitCef("admin:req_report_msgs", state.activeReportId);
  });
  els.reportChatSendBtn.addEventListener("click", sendAdminTicketChat);
  els.reportChatInput.addEventListener("keydown", (e) => {
    if (e.key === "Enter" && !e.shiftKey) {
      e.preventDefault();
      sendAdminTicketChat();
    }
  });
  function confirmClearTickets(action, label) {
    const check = validateReason(els.reportsClearReasonInput.value);
    if (!check.ok) return showFeedback("Isi alasan penutupan massal tiket minimal 10 karakter terlebih dahulu.", "error");
    openConfirmDialog({
      eventType: "report_action",
      badge: "Soft-Dismiss Tiket (Lv 3+)",
      action,
      summary: `Menutup (soft-dismiss via UPDATE, 0 DELETE) seluruh tiket ${label} terbuka.`,
      targetLabel: `Semua Tiket ${label} Terbuka`,
      paramLabel: "status -> dismissed",
      reason: check.clean,
      footerNote: "Riwayat tiket tetap tersimpan di admin_reports (dilindungi trigger anti-DELETE).",
    });
  }
  els.reportsClearRepBtn.addEventListener("click", () => confirmClearTickets("clear_reports", "Report"));
  els.reportsClearAskBtn.addEventListener("click", () => confirmClearTickets("clear_asks", "Ask"));

  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      if (!els.confirmOverlay.classList.contains("hidden")) closeConfirmDialog();
      else if (inspector.classList.contains("is-open")) dismissInspector.click();
      else closePanel();
    }
  });

  // CEF Server Listeners
  onCef("admin:init", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (!parsed) return;
    if (parsed.self) state.self = { ...state.self, ...parsed.self };
    if (parsed.capabilities) state.capabilities = { ...state.capabilities, ...parsed.capabilities };
    renderHeader();
    renderInspector();
  });

  let itemCatalogChunkAcc = [];
  onCef("admin:item_catalog", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    state.itemCatalog = Array.isArray(parsed?.items) ? parsed.items : [];
    renderItemCatalogPills();
    syncActionButtons();
  });

  onCef("admin:item_catalog_chunk", (isFirst, isLast, jsonStr) => {
    const firstFlag = isFirst === true || isFirst === 1 || isFirst === "true" || isFirst === "1";
    const lastFlag = isLast === true || isLast === 1 || isLast === "true" || isLast === "1";
    if (firstFlag) {
      itemCatalogChunkAcc = [];
    }
    const parsed = safeJsonParse(jsonStr, null);
    if (Array.isArray(parsed?.items)) {
      for (const it of parsed.items) {
        itemCatalogChunkAcc.push(it);
      }
    }
    if (lastFlag) {
      state.itemCatalog = itemCatalogChunkAcc;
      itemCatalogChunkAcc = [];
      renderItemCatalogPills();
      syncActionButtons();
    }
  });

  onCef("admin:players", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    state.players = Array.isArray(parsed?.players) ? parsed.players : [];
    if (state.selectedId !== null && !getSelectedPlayer()) {
      state.selectedId = null;
      state.selectedCharId = 0;
      state.playerInfo = null;
      state.playerNotes = [];
      state.playerIds = null;
      state.playerHistory = { warns: [], bans: [] };
    }
    renderPlayersList();
    renderInspector();
  });

  onCef("admin:player_info", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed && parsed.id === state.selectedId && parsed.charId === state.selectedCharId) {
      state.playerInfo = parsed;
      renderPlayerInfoFields();
    }
  });

  onCef("admin:player_notes", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    const t = getSelectedPlayer();
    if (parsed && t && Number(parsed.userId) === Number(t.userId)) {
      state.playerJoinDate = parsed.joinDate || "-";
      state.playerNotes = Array.isArray(parsed.notes) ? parsed.notes : [];
      renderPlayerInfoFields();
      renderPlayerNotes();
    }
  });

  onCef("admin:player_ids", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    const t = getSelectedPlayer();
    if (parsed && t && Number(parsed.userId) === Number(t.userId)) {
      state.playerIds = parsed;
      renderPlayerIds();
    }
  });

  onCef("admin:player_history", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    const t = getSelectedPlayer();
    if (parsed && t && Number(parsed.userId) === Number(t.userId)) {
      state.playerHistory = {
        warns: Array.isArray(parsed.warns) ? parsed.warns : [],
        bans: Array.isArray(parsed.bans) ? parsed.bans : [],
      };
      renderPlayerHistory();
    }
  });

  onCef("admin:bans", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed) renderBansTable(parsed);
  });

  onCef("admin:logs", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed) renderLogsTable(parsed);
  });

  onCef("admin:dashboard", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed) renderDashboard(parsed);
  });

  onCef("admin:coords", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (!parsed) return;
    els.mainCoordsText.value = parsed.formatted || `${parsed.x}, ${parsed.y}, ${parsed.z}`;
    if (!els.tpXInput.value) els.tpXInput.value = String(parsed.x);
    if (!els.tpYInput.value) els.tpYInput.value = String(parsed.y);
    if (!els.tpZInput.value) els.tpZInput.value = String(parsed.z);
  });

  onCef("admin:announcements", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    renderAnnouncements(Array.isArray(parsed?.rows) ? parsed.rows : []);
  });

  onCef("admin:reports", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed) renderReportsTable(parsed);
  });

  onCef("admin:report_msgs", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (!parsed) return;
    const tid = Number(parsed.ticketId) || 0;
    if (tid > 0 && (state.activeReportId === 0 || state.activeReportId === tid)) {
      state.activeReportId = tid;
      state.activeReportMessages = Array.isArray(parsed.messages) ? parsed.messages : [];
      renderReportsTableFromState();
      renderReportChat();
    }
  });

  onCef("admin:feedback", (ok, message) => {
    showFeedback(message || (ok ? "Aksi berhasil dijalankan." : "Aksi ditolak server."), ok ? "success" : "error");
  });

  onCef(
    "admin:force_close",
    createForceCloseHandler({
      onClose(reason) {
        closeConfirmDialog();
        showFeedback(reason, "error");
      },
    })
  );

  onCef("cef:escape_menu", (visible) => {
    if (!visible) closePanel();
  });

  // Boot
  if (isCefRuntime()) {
    emitCef("admin:ready");
  } else {
    els.mockBanner.classList.remove("hidden");
    simulateServerEvent(
      "admin:init",
      JSON.stringify({
        self: { id: 0, charId: 1, userId: 1, name: "Raka Mahendra", account: "owner_raka", adminLevel: 5, rankName: "Owner", duty: true, spectating: false, specTargetId: -1, specTargetName: "" },
        capabilities: { openPanel: true, aduty: true, viewDashboard: true, viewPlayers: true, goto: true, bring: true, spectate: true, healPlayer: true, dm: true, freeze: true, warn: true, kick: true, mute: true, jail: true, ban24h: true, ban14d: true, banPerm: true, unwarn: true, unbanOwn: true, unbanAny: true, viewHistory: true, notesViewAdd: true, noteRevoke: true, viewBans: true, viewLogs: true, viewSecLogs: true, moneyAdjust: true, viewIdentifiers: true, setAdmin: true, itemPanel: true, clearInv: true, setFaction: true, maxBanMinutes: 2147483647, canPermBan: true, maxMuteMinutes: 1440, itemActionsReady: true },
      })
    );
    simulateServerEvent(
      "admin:item_catalog",
      JSON.stringify({
        items: [
          { id: 1, name: "Air Mineral", category: "consumable", maxStack: 10, weightGram: 250 },
          { id: 2, name: "Nasi Goreng", category: "consumable", maxStack: 10, weightGram: 350 },
          { id: 3, name: "Kotak P3K", category: "medical", maxStack: 5, weightGram: 600 },
          { id: 4, name: "Rompi Anti Peluru", category: "armor", maxStack: 2, weightGram: 2500 },
          { id: 5, name: "Minuman Soda Sprunk", category: "consumable", maxStack: 10, weightGram: 330 },
          { id: 6, name: "Burger Ayam", category: "consumable", maxStack: 10, weightGram: 300 },
          { id: 7, name: "Perban Medis", category: "medical", maxStack: 10, weightGram: 150 },
          { id: 8, name: "Kotak Perkakas", category: "tool", maxStack: 3, weightGram: 1500 },
        ],
      })
    );
    simulateServerEvent(
      "admin:players",
      JSON.stringify({
        players: [
          { id: 0, charId: 1, userId: 1, name: "Raka Mahendra", account: "owner_raka", ping: 18, distance: 0, playtimeSec: 84200, sessionSec: 3200, adminLevel: 5, rankName: "Owner", duty: true, jailed: false, muted: false, warns: 0, frozen: false, ko: false, spectating: false },
          { id: 3, charId: 14, userId: 9, name: "Budi Santoso", account: "budi_rp", ping: 42, distance: 45, playtimeSec: 12600, sessionSec: 1400, adminLevel: 0, rankName: "Pemain", duty: false, jailed: false, muted: true, warns: 1, frozen: false, ko: false, spectating: false },
        ],
      })
    );
  }
}

if (typeof document !== "undefined" && document.getElementById("adminPanelApp")) {
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initAdminPanelApp);
  } else {
    initAdminPanelApp();
  }
}
