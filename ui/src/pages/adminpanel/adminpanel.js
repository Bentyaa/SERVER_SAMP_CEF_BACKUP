/**
 * Panel Admin /tx Controller — Kota Impian Roleplay (Vanilla ES Modules, Irisan 2)
 * - 100% XSS-safe: 0 innerHTML untuk seluruh data dinamis (hanya textContent & createElement).
 * - capabilities dari admin:init HANYA untuk tampilan UI; otorisasi ditegakkan di server Pawn.
 * - Fungsi murni diekspor untuk pengujian unit Node (ui/tests/adminpanel.test.mjs).
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const REASON_MIN_LEN = 10;
export const REASON_MAX_LEN = 120;
export const DM_MIN_LEN = 5;
export const DM_MAX_LEN = 160;
export const MAX_SETMONEY = 50000000;
export const MAX_GIVEMONEY = 10000000;
export const LOCKED_ITEM_LABEL = "Menunggu inventory terverifikasi";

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

export function computeActionStates({ self = {}, target = null, capabilities = {}, reason = "", dmText = "" } = {}) {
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
      moneyDisabled: true,
      setAdminDisabled: true,
      itemActionsDisabled: true,
    };
  }

  const same = Number(self.id) === Number(target.id);
  const higher = canActByHierarchy(self.adminLevel || 0, target.adminLevel || 0, false, same);
  const reasonOk = validateReason(reason).ok;
  const dmOk = validateDmMessage(dmText).ok;

  return {
    gotoDisabled: !capabilities.goto || same || Boolean(self.spectating),
    bringDisabled: !capabilities.bring || !higher || Boolean(self.spectating),
    spectateDisabled: !capabilities.spectate || same,
    freezeDisabled: !capabilities.freeze || !higher,
    healDisabled: !capabilities.healPlayer,
    dmDisabled: !capabilities.dm || same || !dmOk,
    warnDisabled: !capabilities.warn || !higher || !reasonOk,
    kickDisabled: !capabilities.kick || !higher || !reasonOk,
    moneyDisabled: !capabilities.moneyAdjust || !reasonOk,
    setAdminDisabled: !capabilities.setAdmin || !higher || !reasonOk,
    // Selalu terkunci hingga modul inventory terverifikasi
    itemActionsDisabled: true,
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

  btn.appendChild(badgesEl);
  return btn;
}

/**
 * Render satu baris log audit Dashboard secara 100% XSS-safe (0 innerHTML).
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

export function createForceCloseHandler({ onClose = () => {} } = {}) {
  return (reason) => {
    onClose(String(reason || "Panel ditutup otomatis oleh server."));
  };
}

function initAdminPanelApp() {
  const els = {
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
    playerSortSelect: document.getElementById("playerSortSelect"),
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
    moneyAmountInput: document.getElementById("moneyAmountInput"),
    actGiveMoneyBtn: document.getElementById("actGiveMoneyBtn"),
    actSetMoneyBtn: document.getElementById("actSetMoneyBtn"),
    moneyAccessBadge: document.getElementById("moneyAccessBadge"),
    setAdminLevelSelect: document.getElementById("setAdminLevelSelect"),
    actSetAdminBtn: document.getElementById("actSetAdminBtn"),
    rankAccessBadge: document.getElementById("rankAccessBadge"),
    itemLockedNotice: document.getElementById("itemLockedNotice"),
    infoPlaytime: document.getElementById("infoPlaytime"),
    infoSession: document.getElementById("infoSession"),
    infoHealth: document.getElementById("infoHealth"),
    infoNeeds: document.getElementById("infoNeeds"),
    infoCash: document.getElementById("infoCash"),
    infoBank: document.getElementById("infoBank"),
    infoWorld: document.getElementById("infoWorld"),
    infoNet: document.getElementById("infoNet"),
    infoCoords: document.getElementById("infoCoords"),
    infoNotesStatus: document.getElementById("infoNotesStatus"),
    banPresetPreview: document.getElementById("banPresetPreview"),
    dashOnline: document.getElementById("dashOnline"),
    dashDuty: document.getElementById("dashDuty"),
    dashUptime: document.getElementById("dashUptime"),
    dashTickrate: document.getElementById("dashTickrate"),
    dashDbStatus: document.getElementById("dashDbStatus"),
    dashEconDbStatus: document.getElementById("dashEconDbStatus"),
    dashAtmCount: document.getElementById("dashAtmCount"),
    dashTxStatsNote: document.getElementById("dashTxStatsNote"),
    dashKick24: document.getElementById("dashKick24"),
    dashWarn24: document.getElementById("dashWarn24"),
    dashBan24: document.getElementById("dashBan24"),
    dashDm24: document.getElementById("dashDm24"),
    dashLogsList: document.getElementById("dashLogsList"),
    refreshDashBtn: document.getElementById("refreshDashBtn"),
    confirmOverlay: document.getElementById("confirmOverlay"),
    confirmSummary: document.getElementById("confirmSummary"),
    confirmTarget: document.getElementById("confirmTarget"),
    confirmParam: document.getElementById("confirmParam"),
    confirmReason: document.getElementById("confirmReason"),
    confirmCancelBtn: document.getElementById("confirmCancelBtn"),
    confirmProceedBtn: document.getElementById("confirmProceedBtn"),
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
    capabilities: { itemActionsReady: false },
    players: [],
    selectedId: null,
    selectedCharId: 0,
    playerInfo: null,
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
    els.itemLockedNotice.textContent = LOCKED_ITEM_LABEL;

    renderBanPresetPreview();
  }

  function renderBanPresetPreview() {
    els.banPresetPreview.replaceChildren();
    const myLvl = Number(state.self.adminLevel) || 0;
    for (const preset of BAN_DURATION_PRESETS) {
      const chip = document.createElement("span");
      const allowed = myLvl >= preset.minLevel;
      chip.className = allowed ? "p-badge p-badge--admin" : "p-badge";
      chip.textContent = `${preset.label} (Lv ${preset.minLevel}+)`;
      els.banPresetPreview.appendChild(chip);
    }
  }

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
        state.selectedId = p.id;
        state.selectedCharId = p.charId;
        state.playerInfo = null;
        renderPlayersList();
        renderInspector();
        emitCef("admin:req_player_info", p.id, p.charId);
        if (!isCefRuntime()) {
          simulateServerEvent(
            "admin:player_info",
            JSON.stringify({
              id: p.id,
              charId: p.charId,
              userId: p.userId,
              name: p.name,
              account: p.account,
              adminLevel: p.adminLevel,
              rankName: p.rankName,
              duty: p.duty,
              frozen: p.frozen,
              ko: p.ko,
              level: 4,
              ping: p.ping,
              playtimeSec: p.playtimeSec,
              sessionSec: p.sessionSec || 940,
              health: p.ko ? 15 : 96,
              armour: 25,
              hunger: 82,
              thirst: 76,
              stress: 12,
              cash: 14500,
              bank: 42000,
              interior: 0,
              vw: 0,
              inVehicle: false,
              posX: 1715.27,
              posY: -1912.23,
              posZ: 13.57,
              notesReady: false,
              notesStatus: "Player Notes persisten aktif pada Irisan 3 (migrasi 003c2).",
            })
          );
        }
      });
      els.playersList.appendChild(row);
    }
  }

  function renderInspector() {
    const target = getSelectedPlayer();
    if (!target) {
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

    syncActionButtons();
    renderPlayerInfoFields();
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
      dmText,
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
    els.actGiveMoneyBtn.disabled = states.moneyDisabled;
    els.actSetMoneyBtn.disabled = states.moneyDisabled;
    els.actSetAdminBtn.disabled = states.setAdminDisabled;
  }

  function renderPlayerInfoFields() {
    const info = state.playerInfo;
    if (!info) {
      els.infoPlaytime.textContent = "Memuat...";
      els.infoSession.textContent = "-";
      els.infoHealth.textContent = "-";
      els.infoNeeds.textContent = "-";
      els.infoCash.textContent = "-";
      els.infoBank.textContent = "-";
      els.infoWorld.textContent = "-";
      els.infoNet.textContent = "-";
      els.infoCoords.textContent = "-";
      return;
    }

    els.infoPlaytime.textContent = formatDurationSec(info.playtimeSec);
    els.infoSession.textContent = formatDurationSec(info.sessionSec);
    els.infoHealth.textContent = `${info.health} HP / ${info.armour} AP`;
    els.infoNeeds.textContent = `${info.hunger}% / ${info.thirst}% / ${info.stress}%`;
    els.infoCash.textContent = formatUsd(info.cash);
    els.infoBank.textContent = formatUsd(info.bank);
    els.infoWorld.textContent = `Int ${info.interior} · VW ${info.vw}`;
    els.infoNet.textContent = `${info.ping} ms · ${info.inVehicle ? "Di kendaraan" : "Jalan kaki"}`;
    els.infoCoords.textContent = `${Number(info.posX).toFixed(2)}, ${Number(info.posY).toFixed(2)}, ${Number(info.posZ).toFixed(2)}`;
    els.infoNotesStatus.textContent = info.notesStatus || "Player Notes aktif pada Irisan 3 (003c2).";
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
    els.dashTxStatsNote.textContent = txStats.note || "Fallback aman /txstats.";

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
    els.confirmSummary.textContent = pending.summary;
    els.confirmTarget.textContent = pending.targetLabel;
    els.confirmParam.textContent = pending.paramLabel;
    els.confirmReason.textContent = pending.reason;
    els.confirmOverlay.classList.remove("hidden");
  }

  function closeConfirmDialog() {
    state.pendingConfirm = null;
    els.confirmOverlay.classList.add("hidden");
  }

  function dispatchPlayerAction(action, target, numParam = 0, textParam = "") {
    emitCef("admin:player_action", action, target ? target.id : -1, target ? target.charId : 0, numParam, textParam);
    if (!isCefRuntime()) {
      showFeedback(`[MOCK] Event admin:player_action (${action}) terkirim.`, "success");
    }
  }

  function closePanel() {
    closeConfirmDialog();
    emitCef("admin:close");
  }

  // Navigation switching
  document.querySelectorAll(".tx-nav-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      const nav = btn.dataset.nav;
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
      if (sub === "info") {
        const target = getSelectedPlayer();
        if (target) emitCef("admin:req_player_info", target.id, target.charId);
      }
    });
  });

  // Search, Sort, Filter
  els.playerSearchInput.addEventListener("input", () => {
    state.search = els.playerSearchInput.value;
    renderPlayersList();
  });
  els.playerSortSelect.addEventListener("change", () => {
    state.sortBy = els.playerSortSelect.value;
    renderPlayersList();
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

  // Form listeners
  els.actionReasonInput.addEventListener("input", syncActionButtons);
  els.dmMessageInput.addEventListener("input", syncActionButtons);

  // Header & Spectate actions
  els.toggleDutyBtn.addEventListener("click", () => emitCef("admin:toggle_duty"));
  els.refreshAllBtn.addEventListener("click", () => {
    emitCef("admin:req_players");
    emitCef("admin:req_dashboard");
  });
  els.refreshPlayersBtn.addEventListener("click", () => emitCef("admin:req_players"));
  els.refreshDashBtn.addEventListener("click", () => emitCef("admin:req_dashboard"));
  els.closePanelBtn.addEventListener("click", closePanel);
  els.stopSpectateBannerBtn.addEventListener("click", () => {
    dispatchPlayerAction("spectate_stop", null, 0, "");
  });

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
    if (state.self.spectating && state.self.specTargetId === t.id) {
      dispatchPlayerAction("spectate_stop", null, 0, "");
    } else {
      dispatchPlayerAction("spectate", t, 0, "");
    }
  });
  els.actFreezeBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    dispatchPlayerAction(t.frozen ? "unfreeze" : "freeze", t, 0, sanitizeSingleLine(els.actionReasonInput.value));
  });
  els.actHealBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (t) dispatchPlayerAction("heal", t, 0, "");
  });
  els.actDmBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateDmMessage(els.dmMessageInput.value);
    if (!check.ok) {
      showFeedback(check.error, "error");
      return;
    }
    dispatchPlayerAction("dm", t, 0, check.clean);
    els.dmMessageInput.value = "";
    syncActionButtons();
  });
  els.actWarnBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateReason(els.actionReasonInput.value);
    if (!check.ok) {
      showFeedback(check.error, "error");
      return;
    }
    dispatchPlayerAction("warn", t, 0, check.clean);
    els.actionReasonInput.value = "";
    syncActionButtons();
  });
  els.actKickBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateReason(els.actionReasonInput.value);
    if (!check.ok) {
      showFeedback(check.error, "error");
      return;
    }
    dispatchPlayerAction("kick", t, 0, check.clean);
    els.actionReasonInput.value = "";
    syncActionButtons();
  });

  // Lv 5 Destructive actions (2-step confirmation modal)
  function startMoneyConfirm(kind) {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateMoneyAction(kind, els.moneyAmountInput.value, els.actionReasonInput.value);
    if (!check.ok) {
      showFeedback(check.error, "error");
      return;
    }
    openConfirmDialog({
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
    });
  }

  els.actGiveMoneyBtn.addEventListener("click", () => startMoneyConfirm("givemoney"));
  els.actSetMoneyBtn.addEventListener("click", () => startMoneyConfirm("setmoney"));

  els.actSetAdminBtn.addEventListener("click", () => {
    const t = getSelectedPlayer();
    if (!t) return;
    const check = validateSetAdminAction(els.setAdminLevelSelect.value, els.actionReasonInput.value);
    if (!check.ok) {
      showFeedback(check.error, "error");
      return;
    }
    const labelMap = ["Pemain (0)", "Helper (1)", "Moderator (2)", "Senior Admin (3)", "Head Admin (4)"];
    openConfirmDialog({
      action: "setadmin",
      target: t,
      numParam: check.level,
      reason: check.reason,
      summary: "Perubahan level admin akan menutup otomatis panel /tx milik target jika sedang terbuka.",
      targetLabel: `${t.name} (${t.account || "-"})`,
      paramLabel: `Level ${t.adminLevel || 0} -> ${labelMap[check.level]}`,
    });
  });

  els.confirmCancelBtn.addEventListener("click", closeConfirmDialog);
  els.confirmProceedBtn.addEventListener("click", () => {
    const p = state.pendingConfirm;
    if (!p) return;
    closeConfirmDialog();
    dispatchPlayerAction(p.action, p.target, p.numParam, p.reason);
    els.moneyAmountInput.value = "";
    els.actionReasonInput.value = "";
    syncActionButtons();
  });

  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      if (!els.confirmOverlay.classList.contains("hidden")) {
        closeConfirmDialog();
      } else {
        closePanel();
      }
    }
  });

  // CEF Server Listeners
  onCef("admin:init", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (!parsed) return;
    if (parsed.self) state.self = { ...state.self, ...parsed.self };
    if (parsed.capabilities) state.capabilities = { ...parsed.capabilities, itemActionsReady: false };
    renderHeader();
    renderInspector();
  });

  onCef("admin:players", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    state.players = Array.isArray(parsed?.players) ? parsed.players : [];
    // Jika target yang dipilih sudah keluar / berganti charId, bersihkan pilihan
    if (state.selectedId !== null && !getSelectedPlayer()) {
      state.selectedId = null;
      state.selectedCharId = 0;
      state.playerInfo = null;
    }
    renderPlayersList();
    renderInspector();
  });

  onCef("admin:player_info", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (!parsed) return;
    if (parsed.id === state.selectedId && parsed.charId === state.selectedCharId) {
      state.playerInfo = parsed;
      renderPlayerInfoFields();
    }
  });

  onCef("admin:dashboard", (jsonStr) => {
    const parsed = safeJsonParse(jsonStr, null);
    if (parsed) renderDashboard(parsed);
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
        self: {
          id: 0,
          charId: 1,
          userId: 1,
          name: "Raka Mahendra",
          account: "owner_raka",
          adminLevel: 5,
          rankName: "Owner",
          rankColor: "#EAB308",
          duty: true,
          spectating: false,
          specTargetId: -1,
          specTargetName: "",
        },
        capabilities: {
          openPanel: true,
          aduty: true,
          viewDashboard: true,
          viewPlayers: true,
          goto: true,
          bring: true,
          spectate: true,
          healPlayer: true,
          dm: true,
          freeze: true,
          warn: true,
          kick: true,
          moneyAdjust: true,
          setAdmin: true,
          itemPanel: false,
          itemActionsReady: false,
        },
      })
    );
    simulateServerEvent(
      "admin:players",
      JSON.stringify({
        players: [
          { id: 0, charId: 1, userId: 1, name: "Raka Mahendra", account: "owner_raka", ping: 18, distance: 0, playtimeSec: 84200, sessionSec: 3200, adminLevel: 5, rankName: "Owner", duty: true, frozen: false, ko: false, spectating: false },
          { id: 3, charId: 14, userId: 9, name: "Budi Santoso", account: "budi_rp", ping: 42, distance: 45, playtimeSec: 12600, sessionSec: 1400, adminLevel: 0, rankName: "Pemain", duty: false, frozen: false, ko: false, spectating: false },
          { id: 7, charId: 21, userId: 15, name: "Sari Wijaya", account: "sari_mod", ping: 31, distance: 120, playtimeSec: 39600, sessionSec: 2100, adminLevel: 2, rankName: "Moderator", duty: true, frozen: false, ko: false, spectating: false },
        ],
      })
    );
    simulateServerEvent(
      "admin:dashboard",
      JSON.stringify({
        online: 3,
        maxPlayers: 100,
        dutyAdmins: 2,
        uptimeSec: 5400,
        tickRate: 200,
        dbOk: true,
        econDbOk: true,
        txStats: { ready: false, activeAtms: 5, note: "Fallback aman — statistik inventory menunggu verifikasi port-inventory" },
        mod24h: { kicks: 1, warns: 2, bans: 0, dms: 4 },
        recentLogs: [
          { id: 42, category: "admin", action: "aduty_on", summary: "Admin Raka Mahendra (Owner) mulai On Duty", ts: "26/11 18:10" },
          { id: 41, category: "admin", action: "admin_dm", summary: "Admin DM ke Budi Santoso (budi_rp): Mohon jaga etika roleplay", ts: "26/11 18:05" },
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
