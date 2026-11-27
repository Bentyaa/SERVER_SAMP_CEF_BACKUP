/**
 * Panel Faksi CEF Controller — Kota Impian Roleplay (Fase M6 / BROWSER_ID_FACTION = 1012)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent), 0 <select> native.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

const FACTION_COMMAND_HINTS = Object.freeze({
  1: "/duty · /brankas · /fveh · /r · /borgol · /geledah · /tilang · /penjara · /bebaskan · /buatsim · /mdc",
  2: "/duty · /brankas · /fveh · /r · /tolong [id] · /obati [id] · /buatbpjs [id]",
  3: "/duty · /brankas · /fveh · /r · /buatizinburu [id] · /invite [id]",
  4: "/duty · /brankas · /fveh · /r · /repair · /repaint [c1] [c2] · /belikomponen [qty]",
  5: "/duty · /brankas · /fveh · /r · /invite [id]",
  6: "/duty · /brankas · /fveh · /r · /invite [id]",
  7: "/duty · /brankas · /fveh · /r · /invite [id]",
  8: "/duty · /brankas · /fveh · /r · /rampok · /panen · /olahkanabis · /ambiluranium · /olahuranium · /jualgelap",
});

export function formatUsd(amount) {
  const num = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(num);
  const formatted = abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${num < 0 ? "-" : ""}$${formatted}`;
}

export function validateVaultAmount(rawVal, maxAllowed = 5000000) {
  const parsed = Number.parseInt(String(rawVal ?? "").trim(), 10);
  if (!Number.isInteger(parsed) || parsed < 100) {
    return { ok: false, amount: 0, error: "Minimal nominal kas faksi adalah $100." };
  }
  if (parsed > maxAllowed) {
    return { ok: false, amount: 0, error: `Nominal melebihi batas (${formatUsd(maxAllowed)}).` };
  }
  return { ok: true, amount: parsed, error: "" };
}

export function parseFactionStatePayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const p = JSON.parse(rawJson);
    if (!p || typeof p !== "object") return null;
    return {
      factionId: Number(p.factionId) || 0,
      name: String(p.name || "Faksi Kota Impian"),
      tag: String(p.tag || "FAKSI"),
      color: String(p.color || "#38BDF8"),
      vault: Number(p.vault) || 0,
      selfPid: Number(p.selfPid) ?? -1,
      rank: Number(p.rank) || 0,
      rankName: String(p.rankName || "Anggota"),
      duty: Boolean(p.duty),
      canManage: Boolean(p.canManage),
      cash: Number(p.cash) || 0,
      bank: Number(p.bank) || 0,
      onlineTotal: Number(p.onlineTotal) || 0,
      onlineDuty: Number(p.onlineDuty) || 0,
      members: Array.isArray(p.members) ? p.members : [],
    };
  } catch {
    return null;
  }
}

export function renderFactionMemberRow(doc, member, { canManage, selfPid, selfRank, onAction }) {
  const row = doc.createElement("div");
  row.className = "member-row";

  const info = doc.createElement("div");
  info.className = "member-info";

  const nameEl = doc.createElement("span");
  nameEl.className = "member-name";
  nameEl.textContent = `[ID ${member.pid}] ${member.name}`;

  const metaEl = doc.createElement("span");
  metaEl.className = "member-meta";
  metaEl.textContent = `Rank ${member.rank} · ${member.rankName}`;
  info.append(nameEl, metaEl);

  const actions = doc.createElement("div");
  actions.className = "member-actions";

  const badge = doc.createElement("span");
  badge.className = `status-badge ${member.duty ? "is-ok" : "is-warn"}`;
  badge.textContent = member.duty ? "ON DUTY" : "OFF";
  actions.appendChild(badge);

  if (canManage && member.pid !== selfPid && member.rank < selfRank) {
    if (member.rank + 1 < selfRank) {
      const pBtn = doc.createElement("button");
      pBtn.type = "button";
      pBtn.className = "mini-btn";
      pBtn.textContent = "Naik";
      if (onAction) pBtn.addEventListener("click", () => onAction("promote", member.pid));
      actions.appendChild(pBtn);
    }
    if (member.rank > 1) {
      const dBtn = doc.createElement("button");
      dBtn.type = "button";
      dBtn.className = "mini-btn";
      dBtn.textContent = "Turun";
      if (onAction) dBtn.addEventListener("click", () => onAction("demote", member.pid));
      actions.appendChild(dBtn);
    }
    const kBtn = doc.createElement("button");
    kBtn.type = "button";
    kBtn.className = "mini-btn is-danger";
    kBtn.textContent = "Kick";
    if (onAction) kBtn.addEventListener("click", () => onAction("kick", member.pid));
    actions.appendChild(kBtn);
  }

  row.append(info, actions);
  return row;
}

function initFactionApp() {
  const titleEl = document.getElementById("facTitle");
  const subtitleEl = document.getElementById("facSubtitle");
  const vaultValEl = document.getElementById("facVaultVal");
  const sideVaultValEl = document.getElementById("sideVaultVal");
  const selfCashValEl = document.getElementById("selfCashVal");
  const dutyPillEl = document.getElementById("facDutyPill");
  const onlineSummaryEl = document.getElementById("onlineSummary");
  const membersListEl = document.getElementById("membersList");
  const feedbackEl = document.getElementById("feedbackBanner");
  const closeBtn = document.getElementById("closeBtn");
  const toggleDutyBtn = document.getElementById("toggleDutyBtn");
  const vaultAmountInput = document.getElementById("vaultAmountInput");
  const vaultDepBtn = document.getElementById("vaultDepBtn");
  const vaultWdBtn = document.getElementById("vaultWdBtn");
  const commandsHintEl = document.getElementById("facCommandsHint");

  let state = null;
  let feedbackTimer = null;

  function showFeedback(ok, text) {
    const msg = String(text || "").trim();
    if (feedbackTimer) {
      clearTimeout(feedbackTimer);
      feedbackTimer = null;
    }
    feedbackEl.textContent = msg;
    feedbackEl.classList.remove("is-ok", "is-err");
    if (!msg) {
      feedbackEl.classList.add("hidden");
      return;
    }
    feedbackEl.classList.add(ok ? "is-ok" : "is-err");
    feedbackEl.classList.remove("hidden");
    feedbackTimer = setTimeout(() => feedbackEl.classList.add("hidden"), 4500);
  }

  function requestClose() {
    emitCef("faction:close");
  }

  function handleMemberAction(action, targetPid) {
    emitCef("faction:member_action", action, targetPid);
  }

  function render() {
    if (!state) return;
    titleEl.textContent = `${state.name.toUpperCase()} [${state.tag}]`;
    subtitleEl.textContent = `Pangkat Anda: Rank ${state.rank} (${state.rankName})`;
    vaultValEl.textContent = formatUsd(state.vault);
    sideVaultValEl.textContent = formatUsd(state.vault);
    selfCashValEl.textContent = formatUsd(state.cash);

    dutyPillEl.textContent = state.duty ? "ON DUTY" : "OFF DUTY";
    dutyPillEl.className = `status-badge ${state.duty ? "is-ok" : "is-warn"}`;
    toggleDutyBtn.textContent = state.duty ? "Akhiri Shift (Off Duty)" : "Mulai Shift (On Duty)";
    onlineSummaryEl.textContent = `${state.onlineTotal} Online · ${state.onlineDuty} On Duty`;
    vaultWdBtn.disabled = !state.canManage;
    commandsHintEl.textContent = FACTION_COMMAND_HINTS[state.factionId] || "/duty · /brankas · /fveh · /r";

    membersListEl.replaceChildren();
    if (state.members.length === 0) {
      const empty = document.createElement("div");
      empty.className = "empty-state";
      empty.textContent = "Tidak ada anggota faksi yang sedang online.";
      membersListEl.appendChild(empty);
    } else {
      for (const m of state.members) {
        membersListEl.appendChild(renderFactionMemberRow(document, m, {
          canManage: state.canManage,
          selfPid: state.selfPid,
          selfRank: state.rank,
          onAction: handleMemberAction,
        }));
      }
    }
  }

  closeBtn.addEventListener("click", requestClose);
  toggleDutyBtn.addEventListener("click", () => emitCef("faction:toggle_duty"));

  for (const btn of document.querySelectorAll("[data-gps]")) {
    btn.addEventListener("click", () => {
      const code = Number.parseInt(btn.getAttribute("data-gps") || "0", 10);
      if (code > 0) emitCef("faction:gps", code);
    });
  }

  vaultDepBtn.addEventListener("click", () => {
    const chk = validateVaultAmount(vaultAmountInput.value, state ? state.cash : 5000000);
    if (!chk.ok) {
      showFeedback(false, chk.error);
      return;
    }
    emitCef("faction:vault_action", "deposit", chk.amount);
  });

  vaultWdBtn.addEventListener("click", () => {
    if (!state || !state.canManage) return;
    const chk = validateVaultAmount(vaultAmountInput.value, state.vault);
    if (!chk.ok) {
      showFeedback(false, chk.error);
      return;
    }
    emitCef("faction:vault_action", "withdraw", chk.amount);
  });

  onCef("faction:state", (rawJson) => {
    const parsed = parseFactionStatePayload(rawJson);
    if (!parsed) return;
    state = parsed;
    render();
  });

  onCef("faction:feedback", (ok, message) => {
    showFeedback(Boolean(ok), String(message || ""));
  });

  onCef("cef:escape_menu", requestClose);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      requestClose();
    }
  });

  emitCef("faction:ui_ready");

  if (!isCefRuntime()) {
    simulateServerEvent("faction:state", JSON.stringify({
      factionId: 1,
      name: "Kepolisian Kota Impian",
      tag: "SAPD",
      color: "#38BDF8",
      vault: 500000,
      selfPid: 0,
      rank: 6,
      rankName: "Kapolres",
      duty: true,
      canManage: true,
      cash: 8500,
      bank: 30000,
      onlineTotal: 2,
      onlineDuty: 1,
      members: [
        { pid: 0, name: "Bent Cassano", rank: 6, rankName: "Kapolres", duty: true },
        { pid: 3, name: "Raka Pratama", rank: 2, rankName: "Bripka", duty: false },
      ],
    }));
  }
}

if (typeof document !== "undefined") {
  initFactionApp();
}
