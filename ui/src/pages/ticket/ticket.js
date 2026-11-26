/**
 * Panel Tiket Bantuan Controller — Kota Impian Roleplay (Vanilla ES Modules)
 * - 100% XSS-safe: 0 innerHTML untuk data server (hanya textContent & createElement).
 * - Hanya admin yang dapat menutup sesi; player hanya dapat menyembunyikan panel (ESC).
 * - Fungsi murni diekspor untuk unit test Node.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const TICKET_MIN_LEN = 8;
export const TICKET_MAX_LEN = 220;

export function sanitizeTicketText(raw) {
  if (typeof raw !== "string") return "";
  return raw
    .replace(/[\u0000-\u001F\u007F]/g, " ")
    .replace(/\s+/g, " ")
    .trim();
}

export function validateTicketCreate(kind, targetStr, rawMsg) {
  const safeKind = kind === "ask" ? "ask" : "report";
  const cleanTarget = String(targetStr ?? "").trim();
  if (safeKind === "report" && cleanTarget !== "" && !/^[0-9]{1,4}$/.test(cleanTarget)) {
    return { ok: false, kind: safeKind, target: "", message: "", error: "ID pemain terlapor harus berupa angka valid (atau kosongkan)." };
  }
  const cleanMsg = sanitizeTicketText(rawMsg);
  if (cleanMsg.length < TICKET_MIN_LEN || cleanMsg.length > TICKET_MAX_LEN) {
    return { ok: false, kind: safeKind, target: cleanTarget, message: cleanMsg, error: `Pesan tiket wajib ${TICKET_MIN_LEN}-${TICKET_MAX_LEN} karakter.` };
  }
  return { ok: true, kind: safeKind, target: safeKind === "report" ? cleanTarget : "", message: cleanMsg, error: "" };
}

export function validateTicketChatMsg(rawMsg) {
  const cleanMsg = sanitizeTicketText(rawMsg);
  if (cleanMsg.length < 1 || cleanMsg.length > TICKET_MAX_LEN) {
    return { ok: false, message: cleanMsg, error: `Pesan harus 1-${TICKET_MAX_LEN} karakter.` };
  }
  return { ok: true, message: cleanMsg, error: "" };
}

export function formatCountdownMmSs(totalSec) {
  const sec = Math.max(0, Math.trunc(Number(totalSec) || 0));
  const mins = Math.floor(sec / 60);
  const rem = sec % 60;
  return `${String(mins).padStart(2, "0")}:${String(rem).padStart(2, "0")}`;
}

export function renderTicketMessageElement(doc, msg) {
  const isAdmin = Boolean(msg?.isAdmin);
  const wrap = doc.createElement("div");
  wrap.className = isAdmin ? "tk-msg tk-msg--admin" : "tk-msg tk-msg--player";

  const head = doc.createElement("div");
  head.className = "tk-msg-head";

  const sender = doc.createElement("span");
  sender.className = "tk-msg-sender";
  sender.textContent = isAdmin ? `[STAF] ${msg?.sender || "Admin"}` : String(msg?.sender || "Anda");
  head.appendChild(sender);

  const ts = doc.createElement("span");
  ts.className = "tk-msg-ts";
  ts.textContent = String(msg?.ts || "--:--");
  head.appendChild(ts);

  const body = doc.createElement("div");
  body.className = "tk-msg-body";
  body.textContent = String(msg?.message || "");

  wrap.appendChild(head);
  wrap.appendChild(body);
  return wrap;
}

function safeParseJson(raw) {
  if (typeof raw !== "string" || !raw.trim()) return null;
  try {
    return JSON.parse(raw);
  } catch {
    return null;
  }
}

function initTicketApp() {
  const els = {
    mockBanner: document.getElementById("mockBanner"),
    headerSub: document.getElementById("tkHeaderSub"),
    closeBtn: document.getElementById("tkCloseBtn"),
    feedback: document.getElementById("tkFeedback"),
    createView: document.getElementById("tkCreateView"),
    chatView: document.getElementById("tkChatView"),
    kindGroup: document.getElementById("tkKindGroup"),
    targetGroup: document.getElementById("tkTargetGroup"),
    targetInput: document.getElementById("tkTargetInput"),
    createMsg: document.getElementById("tkCreateMsg"),
    createCounter: document.getElementById("tkCreateCounter"),
    createSubmitBtn: document.getElementById("tkCreateSubmitBtn"),
    activeId: document.getElementById("tkActiveId"),
    activeKind: document.getElementById("tkActiveKind"),
    activeStatus: document.getElementById("tkActiveStatus"),
    activeTime: document.getElementById("tkActiveTime"),
    sessionInfo: document.getElementById("tkSessionInfo"),
    timeoutBar: document.getElementById("tkTimeoutBar"),
    timeoutCountdown: document.getElementById("tkTimeoutCountdown"),
    chatList: document.getElementById("tkChatList"),
    chatInput: document.getElementById("tkChatInput"),
    chatSendBtn: document.getElementById("tkChatSendBtn"),
  };

  const state = {
    kind: "report",
    active: null,
    messages: [],
    timeoutRemSec: 0,
    timerId: null,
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

  function stopCountdown() {
    if (state.timerId !== null) {
      clearInterval(state.timerId);
      state.timerId = null;
    }
  }

  function startCountdownIfNeeded() {
    stopCountdown();
    if (!state.active || state.active.status !== "open") {
      els.timeoutBar.classList.add("hidden");
      return;
    }
    els.timeoutBar.classList.remove("hidden");
    els.timeoutCountdown.textContent = formatCountdownMmSs(state.timeoutRemSec);
    state.timerId = setInterval(() => {
      if (state.timeoutRemSec > 0) {
        state.timeoutRemSec -= 1;
      }
      els.timeoutCountdown.textContent = formatCountdownMmSs(state.timeoutRemSec);
      if (state.timeoutRemSec <= 0) {
        stopCountdown();
      }
    }, 1000);
  }

  function setKind(nextKind) {
    state.kind = nextKind === "ask" ? "ask" : "report";
    els.kindGroup.querySelectorAll(".tk-pill").forEach((btn) => {
      btn.classList.toggle("is-active", btn.dataset.kind === state.kind);
    });
    els.targetGroup.classList.toggle("hidden", state.kind !== "report");
    syncCreateButton();
  }

  function syncCreateButton() {
    const clean = sanitizeTicketText(els.createMsg.value);
    els.createCounter.textContent = `${clean.length} / ${TICKET_MIN_LEN} min`;
    els.createCounter.classList.toggle("is-ok", clean.length >= TICKET_MIN_LEN);
    const check = validateTicketCreate(state.kind, els.targetInput.value, els.createMsg.value);
    els.createSubmitBtn.disabled = !check.ok;
  }

  function syncChatButton() {
    const check = validateTicketChatMsg(els.chatInput.value);
    els.chatSendBtn.disabled = !state.active || !check.ok;
  }

  function renderState() {
    if (!state.active) {
      stopCountdown();
      els.createView.classList.remove("hidden");
      els.chatView.classList.add("hidden");
      els.headerSub.textContent = "Ajukan Report atau Ask untuk berkomunikasi langsung dengan staf";
      syncCreateButton();
      return;
    }

    els.createView.classList.add("hidden");
    els.chatView.classList.remove("hidden");

    const tk = state.active;
    const isAsk = tk.kind === "ask";
    const isClaimed = tk.status === "claimed";

    els.headerSub.textContent = isClaimed
      ? `Sesi aktif bersama ${tk.handledBy || "Staf"} · Chat 2 arah`
      : "Tiket terkirim · Menunggu staf mengambil sesi Anda";

    els.activeId.textContent = `#${tk.id}`;
    els.activeKind.textContent = isAsk ? "ASK" : "REPORT";
    els.activeKind.className = isAsk ? "tk-badge tk-badge--ask" : "tk-badge tk-badge--report";

    els.activeStatus.textContent = isClaimed ? `DITANGANI: ${tk.handledBy || "STAF"}` : "MENUNGGU ADMIN";
    els.activeStatus.className = isClaimed ? "tk-badge tk-badge--claimed" : "tk-badge tk-badge--open";
    els.activeTime.textContent = String(tk.ts || "");

    const targetSuffix = tk.targetName ? ` · Terlapor: ${tk.targetName}` : "";
    els.sessionInfo.textContent = isClaimed
      ? `Staf ${tk.handledBy || "Admin"} sedang menangani tiket Anda${targetSuffix}.`
      : `Menunggu staf mengambil tiket Anda${targetSuffix}. Anda tetap dapat mengirim detail tambahan di bawah.`;

    startCountdownIfNeeded();

    els.chatList.replaceChildren();
    if (!state.messages.length) {
      const empty = document.createElement("div");
      empty.className = "tk-chat-empty";
      empty.textContent = "Belum ada percakapan.";
      els.chatList.appendChild(empty);
    } else {
      for (const m of state.messages) {
        els.chatList.appendChild(renderTicketMessageElement(document, m));
      }
      els.chatList.scrollTop = els.chatList.scrollHeight;
    }
    syncChatButton();
  }

  function closePanel() {
    emitCef("ticket:close");
  }

  function submitChatMessage() {
    if (!state.active) return;
    const check = validateTicketChatMsg(els.chatInput.value);
    if (!check.ok) return showFeedback(check.error, "error");
    emitCef("ticket:send_msg", check.message);
    if (!isCefRuntime()) {
      state.messages.push({ id: Date.now(), sender: "Anda", isAdmin: false, message: check.message, ts: "Baru saja" });
      renderState();
    }
    els.chatInput.value = "";
    syncChatButton();
  }

  // Event bindings
  els.closeBtn.addEventListener("click", closePanel);
  els.kindGroup.querySelectorAll(".tk-pill").forEach((btn) => {
    btn.addEventListener("click", () => setKind(btn.dataset.kind));
  });
  els.targetInput.addEventListener("input", () => {
    els.targetInput.value = els.targetInput.value.replace(/[^0-9]/g, "").slice(0, 4);
    syncCreateButton();
  });
  els.createMsg.addEventListener("input", syncCreateButton);
  els.createSubmitBtn.addEventListener("click", () => {
    const check = validateTicketCreate(state.kind, els.targetInput.value, els.createMsg.value);
    if (!check.ok) return showFeedback(check.error, "error");
    showFeedback("Mengirim tiket Anda ke antrean staf...", "info");
    emitCef("ticket:create", check.kind, check.target, check.message);
    if (!isCefRuntime()) {
      simulateServerEvent(
        "ticket:state",
        JSON.stringify({
          active: { id: 101, kind: check.kind, reporterName: "Budi Santoso", targetName: check.target ? `ID ${check.target}` : "", message: check.message, status: "open", handledBy: "", ts: "27/11 03:25", timeoutRemSec: 600 },
          defaultKind: check.kind,
          timeoutTotalSec: 600,
          messages: [{ id: 1, sender: "Budi Santoso", isAdmin: false, message: check.message, ts: "03:25" }],
        })
      );
    }
    els.createMsg.value = "";
    els.targetInput.value = "";
  });

  els.chatInput.addEventListener("input", syncChatButton);
  els.chatInput.addEventListener("keydown", (e) => {
    if (e.key === "Enter" && !e.shiftKey) {
      e.preventDefault();
      submitChatMessage();
    }
  });
  els.chatSendBtn.addEventListener("click", submitChatMessage);

  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      closePanel();
    }
  });

  onCef("ticket:state", (jsonStr) => {
    const parsed = safeParseJson(jsonStr);
    if (!parsed) return;
    state.active = parsed.active || null;
    state.messages = Array.isArray(parsed.messages) ? parsed.messages : [];
    state.timeoutRemSec = Number(state.active?.timeoutRemSec) || 0;
    if (!state.active && parsed.defaultKind) {
      setKind(parsed.defaultKind);
    }
    renderState();
  });

  onCef("ticket:feedback", (ok, msg) => {
    showFeedback(msg || (ok ? "Berhasil." : "Gagal memproses tiket."), ok ? "success" : "error");
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) closePanel();
  });

  if (isCefRuntime()) {
    emitCef("ticket:ready");
  } else {
    els.mockBanner.classList.remove("hidden");
    setKind("report");
    renderState();
  }
}

if (typeof document !== "undefined" && document.getElementById("ticketApp")) {
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initTicketApp);
  } else {
    initTicketApp();
  }
}
