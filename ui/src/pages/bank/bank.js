/**
 * Bank & ATM UI Controller — Kota Impian Roleplay (Vanilla ES Modules)
 * Seluruh data server dirender murni dengan textContent (0 innerHTML untuk data dinamis).
 * Fungsi parser, state tombol, hitung mundur, dan renderer baris diekspor untuk unit test Node.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const DEFAULT_MAX_TX = 50000000;
export const ACCOUNT_LENGTH = 8;

const TX_LABELS = {
  deposit: "Setor Tunai",
  withdraw: "Tarik Tunai",
  transfer_out: "Transfer Keluar",
  transfer_in: "Transfer Masuk",
  payday: "Klaim Payday",
  admin_adjust: "Penyesuaian Admin",
  shop_buy: "Belanja Toko",
  vehicle_buy: "Pembelian Kendaraan",
  job_pay: "Upah Pekerjaan",
};

const DEBIT_TYPES = new Set(["withdraw", "transfer_out", "shop_buy", "vehicle_buy", "charge"]);

export function formatUsd(amount) {
  const num = Number.isFinite(Number(amount)) ? Math.trunc(Number(amount)) : 0;
  const sign = num < 0 ? "-" : "";
  const absStr = String(Math.abs(num)).replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${sign}$${absStr}`;
}

export function parsePositiveIntInput(raw) {
  if (typeof raw === "number") {
    if (!Number.isInteger(raw) || raw < 1 || raw > 999999999) return null;
    return raw;
  }
  if (typeof raw !== "string") return null;
  const trimmed = raw.trim();
  if (!/^[0-9]{1,9}$/.test(trimmed)) return null;
  const parsed = Number.parseInt(trimmed, 10);
  if (!Number.isInteger(parsed) || parsed < 1) return null;
  return parsed;
}

export function isValidAccountInput(raw) {
  return typeof raw === "string" && /^[0-9]{8}$/.test(raw.trim());
}

export function getTxLabel(txType) {
  if (typeof txType !== "string" || !txType) return "Transaksi";
  return TX_LABELS[txType] || txType;
}

export function getTxDirection(txType) {
  return DEBIT_TYPES.has(txType) ? "debit" : "credit";
}

/**
 * Mengurai payload riwayat mutasi dari Pawn:
 *   "id~type~wallet~amount~balanceAfter~counterparty~note~createdAt|..."
 */
export function parseHistoryPayload(serialized) {
  if (!serialized || typeof serialized !== "string") return [];
  const rows = [];
  for (const rawRow of serialized.split("|")) {
    if (!rawRow) continue;
    const parts = rawRow.split("~");
    if (parts.length < 8) continue;
    const id = Number.parseInt(parts[0], 10);
    const txType = parts[1] || "unknown";
    const wallet = parts[2] === "cash" ? "cash" : "bank";
    const amount = Number.parseInt(parts[3], 10);
    const balanceAfter = Number.parseInt(parts[4], 10);
    const counterparty = parts[5] || "";
    const note = parts[6] || "";
    const createdAt = parts[7] || "";

    if (!Number.isInteger(id) || id <= 0 || !Number.isInteger(amount) || amount < 0) {
      continue;
    }

    rows.push({
      id,
      txType,
      label: getTxLabel(txType),
      direction: getTxDirection(txType),
      wallet,
      amount,
      balanceAfter: Number.isInteger(balanceAfter) ? balanceAfter : 0,
      counterparty,
      note,
      createdAt,
    });
  }
  return rows;
}

/**
 * Menghitung status tombol aktif/nonaktif secara deterministik (dapat diuji langsung).
 */
export function computeButtonStates(state) {
  const busy = Boolean(state.busy);
  const cash = Number(state.cash) || 0;
  const bank = Number(state.bank) || 0;
  const paydayAccrued = Number(state.paydayAccrued) || 0;
  const maxTx = Number(state.maxTx) || DEFAULT_MAX_TX;

  const depAmt = parsePositiveIntInput(state.depositInput ?? "");
  const wdAmt = parsePositiveIntInput(state.withdrawInput ?? "");
  const xferAmt = parsePositiveIntInput(state.transferAmount ?? "");
  const xferAcc = typeof state.transferAccount === "string" ? state.transferAccount.trim() : "";
  const ownAcc = typeof state.accountNo === "string" ? state.accountNo.trim() : "";

  const canDeposit = !busy && depAmt !== null && depAmt <= maxTx && depAmt <= cash;
  const canWithdraw = !busy && wdAmt !== null && wdAmt <= maxTx && wdAmt <= bank;
  const canLookup =
    !busy &&
    isValidAccountInput(xferAcc) &&
    xferAcc !== ownAcc &&
    xferAmt !== null &&
    xferAmt <= maxTx &&
    xferAmt <= bank;

  const pending = state.pendingTransfer || null;
  const countdownSec = Number(state.countdownSec) || 0;
  const canConfirm =
    !busy &&
    Boolean(pending && pending.token) &&
    countdownSec > 0 &&
    Number(pending.amount) <= bank;

  const canClaimPayday = !busy && paydayAccrued > 0;

  return {
    depositDisabled: !canDeposit,
    withdrawDisabled: !canWithdraw,
    transferLookupDisabled: !canLookup,
    transferConfirmDisabled: !canConfirm,
    claimPaydayDisabled: !canClaimPayday,
  };
}

/**
 * Pengendali hitung mundur token konfirmasi transfer (default 30 detik).
 * Dependensi timer dapat disuntikkan untuk pengujian deterministik tanpa sleep nyata.
 */
export function createCountdownController({
  onTick = () => {},
  onExpire = () => {},
  setIntervalFn = globalThis.setInterval,
  clearIntervalFn = globalThis.clearInterval,
} = {}) {
  let timerId = null;
  let remaining = 0;

  function stop() {
    if (timerId !== null) {
      clearIntervalFn(timerId);
      timerId = null;
    }
    remaining = 0;
  }

  function start(seconds) {
    stop();
    const initial = Math.max(0, Math.trunc(Number(seconds) || 0));
    remaining = initial;
    onTick(remaining);
    if (remaining <= 0) {
      onExpire();
      return;
    }
    timerId = setIntervalFn(() => {
      remaining -= 1;
      if (remaining <= 0) {
        stop();
        onTick(0);
        onExpire();
      } else {
        onTick(remaining);
      }
    }, 1000);
  }

  function getRemaining() {
    return remaining;
  }

  return { start, stop, getRemaining };
}

/**
 * Membuat elemen DOM satu baris riwayat mutasi secara 100% XSS-safe (hanya textContent).
 */
export function renderHistoryRowElement(doc, row) {
  const item = doc.createElement("div");
  item.className = "history-row";
  item.setAttribute("role", "listitem");

  const timeEl = doc.createElement("span");
  timeEl.className = "history-time";
  timeEl.textContent = row.createdAt || "--/-- --:--";
  item.appendChild(timeEl);

  const mainEl = doc.createElement("div");
  mainEl.className = "history-main";

  const titleEl = doc.createElement("span");
  titleEl.className = "history-title";
  titleEl.textContent = row.counterparty ? `${row.label} · ${row.counterparty}` : row.label;
  mainEl.appendChild(titleEl);

  if (row.note) {
    const noteEl = doc.createElement("span");
    noteEl.className = "history-note";
    noteEl.textContent = row.note;
    mainEl.appendChild(noteEl);
  }
  item.appendChild(mainEl);

  const figEl = doc.createElement("div");
  figEl.className = "history-figures";

  const amtEl = doc.createElement("strong");
  const isDebit = row.direction === "debit";
  amtEl.className = `history-amount ${isDebit ? "is-debit" : "is-credit"}`;
  amtEl.textContent = `${isDebit ? "-" : "+"}${formatUsd(row.amount)}`;
  figEl.appendChild(amtEl);

  const balEl = doc.createElement("span");
  balEl.className = "history-balance";
  const walletLabel = row.wallet === "cash" ? "Tunai" : "Bank";
  balEl.textContent = `${walletLabel}: ${formatUsd(row.balanceAfter)}`;
  figEl.appendChild(balEl);

  item.appendChild(figEl);
  return item;
}

function initBankApp() {
  const els = {
    mockBanner: document.getElementById("mockBanner"),
    charName: document.getElementById("charNameDisplay"),
    accountNo: document.getElementById("accountNoDisplay"),
    copyAccountBtn: document.getElementById("copyAccountBtn"),
    closeBtn: document.getElementById("closeBtn"),
    cashValue: document.getElementById("cashValue"),
    bankValue: document.getElementById("bankValue"),
    paydayValue: document.getElementById("paydayValue"),
    paydayProgressText: document.getElementById("paydayProgressText"),
    paydayBarMeta: document.getElementById("paydayBarMeta"),
    paydayBarFill: document.getElementById("paydayBarFill"),
    feedback: document.getElementById("feedback"),
    depositAmount: document.getElementById("depositAmount"),
    depositSubmit: document.getElementById("depositSubmit"),
    withdrawAmount: document.getElementById("withdrawAmount"),
    withdrawSubmit: document.getElementById("withdrawSubmit"),
    transferAccount: document.getElementById("transferAccount"),
    transferAmount: document.getElementById("transferAmount"),
    transferNote: document.getElementById("transferNote"),
    transferLookupBtn: document.getElementById("transferLookupBtn"),
    transferConfirmCard: document.getElementById("transferConfirmCard"),
    transferCountdown: document.getElementById("transferCountdown"),
    confirmTargetDisplay: document.getElementById("confirmTargetDisplay"),
    confirmAmountDisplay: document.getElementById("confirmAmountDisplay"),
    confirmNoteDisplay: document.getElementById("confirmNoteDisplay"),
    transferCancelBtn: document.getElementById("transferCancelBtn"),
    transferConfirmBtn: document.getElementById("transferConfirmBtn"),
    claimPaydayBtn: document.getElementById("claimPaydayBtn"),
    refreshHistoryBtn: document.getElementById("refreshHistoryBtn"),
    historyList: document.getElementById("historyList"),
  };

  const state = {
    charName: "",
    accountNo: "",
    cash: 0,
    bank: 0,
    paydayAccrued: 0,
    paydayMinutes: 0,
    paydayInterval: 60,
    maxTx: DEFAULT_MAX_TX,
    busy: false,
    pendingTransfer: null,
    countdownSec: 0,
  };

  const countdown = createCountdownController({
    onTick(sec) {
      state.countdownSec = sec;
      els.transferCountdown.textContent = sec > 0 ? `Berlaku ${sec} detik` : "Token kedaluwarsa";
      els.transferCountdown.classList.toggle("is-urgent", sec <= 10);
      syncButtons();
    },
    onExpire() {
      if (state.pendingTransfer) {
        state.pendingTransfer = null;
        els.transferConfirmCard.classList.add("hidden");
        showFeedback("Token konfirmasi transfer kedaluwarsa. Silakan cek penerima ulang.", "error");
        syncButtons();
      }
    },
  });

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

  function clearPendingTransfer(notifyServer = false) {
    const hadPending = Boolean(state.pendingTransfer);
    state.pendingTransfer = null;
    state.countdownSec = 0;
    countdown.stop();
    els.transferConfirmCard.classList.add("hidden");
    if (notifyServer && hadPending) {
      emitCef("bank:transfer_cancel");
    }
    syncButtons();
  }

  function syncButtons() {
    const btnStates = computeButtonStates({
      ...state,
      depositInput: els.depositAmount.value,
      withdrawInput: els.withdrawAmount.value,
      transferAccount: els.transferAccount.value,
      transferAmount: els.transferAmount.value,
    });
    els.depositSubmit.disabled = btnStates.depositDisabled;
    els.withdrawSubmit.disabled = btnStates.withdrawDisabled;
    els.transferLookupBtn.disabled = btnStates.transferLookupDisabled;
    els.transferConfirmBtn.disabled = btnStates.transferConfirmDisabled;
    els.claimPaydayBtn.disabled = btnStates.claimPaydayDisabled;
  }

  function renderState() {
    els.charName.textContent = state.charName || "Nasabah Kota Impian";
    els.accountNo.textContent = state.accountNo || "Menyiapkan...";
    els.cashValue.textContent = formatUsd(state.cash);
    els.bankValue.textContent = formatUsd(state.bank);
    els.paydayValue.textContent = formatUsd(state.paydayAccrued);

    const interval = Math.max(1, state.paydayInterval || 60);
    const mins = Math.max(0, Math.min(interval, state.paydayMinutes || 0));
    const pct = Math.round((mins / interval) * 100);
    els.paydayProgressText.textContent = `${mins}/${interval} mnt`;
    els.paydayBarMeta.textContent = `${mins} / ${interval} menit`;
    els.paydayBarFill.style.width = `${pct}%`;

    els.claimPaydayBtn.textContent =
      state.paydayAccrued > 0 ? `Klaim Payday ${formatUsd(state.paydayAccrued)}` : "Klaim Payday";
    syncButtons();
  }

  function renderHistory(rows) {
    els.historyList.replaceChildren();
    if (!rows.length) {
      const emptyEl = document.createElement("div");
      emptyEl.className = "history-empty";
      emptyEl.textContent = "Belum ada riwayat transaksi pada rekening Anda.";
      els.historyList.appendChild(emptyEl);
      return;
    }
    for (const row of rows) {
      els.historyList.appendChild(renderHistoryRowElement(document, row));
    }
  }

  function sanitizeDigitsOnly(inputEl, maxLen) {
    const cleaned = inputEl.value.replace(/[^0-9]/g, "").slice(0, maxLen);
    if (inputEl.value !== cleaned) {
      inputEl.value = cleaned;
    }
  }

  // Tab switching
  document.querySelectorAll(".bank-tabs .ki-tab").forEach((tabBtn) => {
    tabBtn.addEventListener("click", () => {
      const target = tabBtn.dataset.tab;
      document.querySelectorAll(".bank-tabs .ki-tab").forEach((b) => {
        const active = b === tabBtn;
        b.classList.toggle("is-active", active);
        b.setAttribute("aria-selected", active ? "true" : "false");
      });
      document.querySelectorAll(".bank-tab-panel").forEach((panel) => {
        panel.classList.toggle("is-active", panel.id === `panel-${target}`);
      });
      if (target === "history") {
        emitCef("bank:history");
      }
    });
  });

  // Quick nominal chips
  document.querySelectorAll(".quick-chips").forEach((group) => {
    const targetName = group.dataset.target;
    const inputMap = {
      deposit: els.depositAmount,
      withdraw: els.withdrawAmount,
      transfer: els.transferAmount,
    };
    const inputEl = inputMap[targetName];
    if (!inputEl) return;

    group.querySelectorAll(".chip-btn").forEach((chip) => {
      chip.addEventListener("click", () => {
        if (state.busy) return;
        if (chip.dataset.all === "cash") {
          inputEl.value = String(Math.min(state.cash, state.maxTx));
        } else if (chip.dataset.all === "bank") {
          inputEl.value = String(Math.min(state.bank, state.maxTx));
        } else if (chip.dataset.add) {
          const cur = parsePositiveIntInput(inputEl.value) || 0;
          const next = Math.min(cur + Number.parseInt(chip.dataset.add, 10), state.maxTx);
          inputEl.value = String(next);
        }
        if (targetName === "transfer" && state.pendingTransfer) {
          clearPendingTransfer(true);
        } else {
          syncButtons();
        }
      });
    });
  });

  // Input listeners
  els.depositAmount.addEventListener("input", () => {
    sanitizeDigitsOnly(els.depositAmount, 9);
    syncButtons();
  });
  els.withdrawAmount.addEventListener("input", () => {
    sanitizeDigitsOnly(els.withdrawAmount, 9);
    syncButtons();
  });
  els.transferAccount.addEventListener("input", () => {
    sanitizeDigitsOnly(els.transferAccount, ACCOUNT_LENGTH);
    if (state.pendingTransfer) clearPendingTransfer(true);
    else syncButtons();
  });
  els.transferAmount.addEventListener("input", () => {
    sanitizeDigitsOnly(els.transferAmount, 9);
    if (state.pendingTransfer) clearPendingTransfer(true);
    else syncButtons();
  });
  els.transferNote.addEventListener("input", () => {
    if (state.pendingTransfer) clearPendingTransfer(true);
  });

  // Actions
  els.depositSubmit.addEventListener("click", () => {
    const amt = parsePositiveIntInput(els.depositAmount.value);
    if (!amt || state.busy) return;
    state.busy = true;
    showFeedback("Memproses setor tunai...", "info");
    syncButtons();
    emitCef("bank:deposit", String(amt));
    if (!isCefRuntime()) {
      setTimeout(() => {
        state.cash -= amt;
        state.bank += amt;
        simulateServerEvent("bank:state", state.charName, state.accountNo, state.cash, state.bank, state.paydayAccrued, state.paydayMinutes, state.paydayInterval, state.maxTx);
        simulateServerEvent("bank:result", true, "deposit", `Berhasil menyetor ${formatUsd(amt)} ke rekening bank.`);
      }, 250);
    }
  });

  els.withdrawSubmit.addEventListener("click", () => {
    const amt = parsePositiveIntInput(els.withdrawAmount.value);
    if (!amt || state.busy) return;
    state.busy = true;
    showFeedback("Memproses tarik tunai...", "info");
    syncButtons();
    emitCef("bank:withdraw", String(amt));
    if (!isCefRuntime()) {
      setTimeout(() => {
        state.bank -= amt;
        state.cash += amt;
        simulateServerEvent("bank:state", state.charName, state.accountNo, state.cash, state.bank, state.paydayAccrued, state.paydayMinutes, state.paydayInterval, state.maxTx);
        simulateServerEvent("bank:result", true, "withdraw", `Berhasil menarik ${formatUsd(amt)} tunai dari bank.`);
      }, 250);
    }
  });

  els.transferLookupBtn.addEventListener("click", () => {
    const acc = els.transferAccount.value.trim();
    const amt = parsePositiveIntInput(els.transferAmount.value);
    const note = els.transferNote.value.trim();
    if (!isValidAccountInput(acc) || !amt || state.busy) return;
    clearPendingTransfer(false);
    state.busy = true;
    showFeedback("Memeriksa rekening tujuan...", "info");
    syncButtons();
    emitCef("bank:transfer_lookup", acc, String(amt), note);
    if (!isCefRuntime()) {
      setTimeout(() => {
        simulateServerEvent("bank:transfer_preview", true, "MOCK_TOKEN_64HEX_001", acc, "Siti Rahma", amt, 0, note, 30, "Periksa penerima sebelum konfirmasi.");
      }, 250);
    }
  });

  els.transferCancelBtn.addEventListener("click", () => {
    clearPendingTransfer(true);
    showFeedback("Konfirmasi transfer dibatalkan.", "info");
  });

  els.transferConfirmBtn.addEventListener("click", () => {
    const pending = state.pendingTransfer;
    if (!pending || state.busy || state.countdownSec <= 0) return;
    state.busy = true;
    showFeedback("Mengirim transfer...", "info");
    syncButtons();
    emitCef("bank:transfer_confirm", pending.token, pending.targetAccount, String(pending.amount));
    if (!isCefRuntime()) {
      setTimeout(() => {
        state.bank -= pending.amount;
        simulateServerEvent("bank:state", state.charName, state.accountNo, state.cash, state.bank, state.paydayAccrued, state.paydayMinutes, state.paydayInterval, state.maxTx);
        simulateServerEvent("bank:result", true, "transfer", `Transfer ${formatUsd(pending.amount)} ke ${pending.targetName} berhasil.`);
      }, 300);
    }
  });

  els.claimPaydayBtn.addEventListener("click", () => {
    if (state.busy || state.paydayAccrued <= 0) return;
    state.busy = true;
    showFeedback("Mengklaim payday...", "info");
    syncButtons();
    emitCef("bank:claim_payday");
    if (!isCefRuntime()) {
      setTimeout(() => {
        const claimed = state.paydayAccrued;
        state.bank += claimed;
        state.paydayAccrued = 0;
        simulateServerEvent("bank:state", state.charName, state.accountNo, state.cash, state.bank, 0, state.paydayMinutes, state.paydayInterval, state.maxTx);
        simulateServerEvent("bank:result", true, "payday", `Berhasil mengklaim payday ${formatUsd(claimed)}.`);
      }, 250);
    }
  });

  els.refreshHistoryBtn.addEventListener("click", () => {
    emitCef("bank:history");
  });

  els.copyAccountBtn.addEventListener("click", () => {
    if (!state.accountNo) return;
    if (navigator.clipboard && typeof navigator.clipboard.writeText === "function") {
      navigator.clipboard.writeText(state.accountNo).catch(() => {});
    }
    showFeedback(`Nomor rekening ${state.accountNo} disalin.`, "success");
  });

  function closeBank() {
    clearPendingTransfer(false);
    emitCef("bank:close");
  }

  els.closeBtn.addEventListener("click", closeBank);
  window.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      closeBank();
    }
  });

  // CEF Server Listeners
  onCef("bank:state", (charName, accountNo, cash, bank, paydayAccrued, paydayMinutes, paydayInterval, maxTx) => {
    state.charName = String(charName ?? "");
    state.accountNo = String(accountNo ?? "");
    state.cash = Number(cash) || 0;
    state.bank = Number(bank) || 0;
    state.paydayAccrued = Number(paydayAccrued) || 0;
    state.paydayMinutes = Number(paydayMinutes) || 0;
    state.paydayInterval = Number(paydayInterval) || 60;
    state.maxTx = Number(maxTx) || DEFAULT_MAX_TX;
    renderState();
  });

  onCef("bank:transfer_preview", (ok, token, targetAccount, targetName, amount, fee, note, ttlSec, message) => {
    state.busy = false;
    if (!ok || !token) {
      clearPendingTransfer(false);
      showFeedback(message || "Rekening tujuan tidak ditemukan.", "error");
      return;
    }

    state.pendingTransfer = {
      token: String(token),
      targetAccount: String(targetAccount),
      targetName: String(targetName),
      amount: Number(amount) || 0,
      fee: Number(fee) || 0,
      note: String(note || ""),
    };

    els.confirmTargetDisplay.textContent = `${state.pendingTransfer.targetName} (Rek. ${state.pendingTransfer.targetAccount})`;
    els.confirmAmountDisplay.textContent = `${formatUsd(state.pendingTransfer.amount)} (Biaya ${formatUsd(state.pendingTransfer.fee)})`;
    els.confirmNoteDisplay.textContent = state.pendingTransfer.note || "(Tanpa catatan)";
    els.transferConfirmBtn.textContent = `Konfirmasi Kirim ${formatUsd(state.pendingTransfer.amount)}`;
    els.transferConfirmCard.classList.remove("hidden");
    showFeedback(message || "Periksa data penerima sebelum mengonfirmasi.", "info");
    countdown.start(Number(ttlSec) || 30);
  });

  onCef("bank:history_data", (rowsEncoded) => {
    const parsed = parseHistoryPayload(rowsEncoded);
    renderHistory(parsed);
  });

  onCef("bank:result", (ok, action, message) => {
    state.busy = false;
    if (action === "deposit" && ok) {
      els.depositAmount.value = "";
    } else if (action === "withdraw" && ok) {
      els.withdrawAmount.value = "";
    } else if (action === "transfer") {
      clearPendingTransfer(false);
      if (ok) {
        els.transferAccount.value = "";
        els.transferAmount.value = "";
        els.transferNote.value = "";
      }
    } else if (action === "transfer_cancel") {
      clearPendingTransfer(false);
    }
    showFeedback(message || (ok ? "Transaksi berhasil." : "Transaksi gagal."), ok ? "success" : "error");
    syncButtons();
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) closeBank();
  });

  // Boot
  if (isCefRuntime()) {
    emitCef("bank:ui_ready");
  } else {
    els.mockBanner.classList.remove("hidden");
    simulateServerEvent("bank:state", "Budi Santoso", "10000001", 5000, 25000, 1525, 42, 60, DEFAULT_MAX_TX);
    simulateServerEvent(
      "bank:history_data",
      [
        "12~transfer_out~bank~10000~15000~Siti Rahma~Pembayaran sewa bengkel~26/11 12:10",
        "11~payday~bank~1525~25000~Pemerintah Kota~Klaim Payday~26/11 12:00",
        "10~deposit~bank~2000~23475~ATM Setor Tunai~Setor tunai via ATM~26/11 11:45",
      ].join("|")
    );
  }
}

if (typeof document !== "undefined" && document.getElementById("bankApp")) {
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initBankApp);
  } else {
    initBankApp();
  }
}
