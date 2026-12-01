/**
 * Kota Impian Bank & ATM UI Controller — Dual-Mode (Bank Branch vs ATM Withdraw-Only)
 * 0 innerHTML (100% DOM textContent), 0 backdrop-filter.
 * Mempertahankan seluruh pure helper export agar kompatibel penuh dengan ui/tests/bank.test.mjs.
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";

const TX_LABELS = {
  deposit: "Setor Tunai",
  withdraw: "Tarik Tunai",
  transfer_out: "Transfer Keluar",
  transfer_in: "Transfer Masuk",
  payday: "Klaim Payday",
  shop_buy: "Belanja Toko",
  billing_pay: "Bayar Tagihan"
};

export function formatUsd(amount) {
  const n = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(n);
  const formatted = abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return n < 0 ? `-$${formatted}` : `$${formatted}`;
}

export function parsePositiveIntInput(raw) {
  const s = String(raw ?? "").trim();
  if (!/^\d{1,9}$/.test(s)) return null;
  const val = Number(s);
  if (!Number.isSafeInteger(val) || val <= 0) return null;
  return val;
}

export function isValidAccountInput(raw) {
  return /^\d{8}$/.test(String(raw ?? "").trim());
}

export function parseHistoryPayload(raw) {
  if (!raw || typeof raw !== "string") return [];
  const rows = [];
  for (const line of raw.split("|")) {
    const parts = line.split("~");
    if (parts.length < 8) continue;
    const id = Number(parts[0]);
    const txType = String(parts[1] || "");
    const wallet = String(parts[2] || "bank");
    const amount = Number(parts[3]);
    const balanceAfter = Number(parts[4]);
    if (!Number.isInteger(id) || id <= 0 || !Number.isFinite(amount) || amount <= 0) continue;
    const isCredit = txType === "deposit" || txType === "transfer_in" || txType === "payday";
    rows.push({
      id,
      txType,
      label: TX_LABELS[txType] || txType,
      direction: isCredit ? "credit" : "debit",
      wallet,
      amount,
      balanceAfter: Number.isFinite(balanceAfter) ? balanceAfter : 0,
      counterparty: String(parts[5] || ""),
      note: String(parts[6] || ""),
      timestamp: String(parts[7] || "")
    });
  }
  return rows;
}

export function computeButtonStates(ctx) {
  const s = ctx || {};
  const busy = Boolean(s.busy);
  const cash = Number(s.cash) || 0;
  const bank = Number(s.bank) || 0;
  const maxTx = Number(s.maxTx) || 50000000;
  const payday = Number(s.paydayAccrued) || 0;
  const depAmt = parsePositiveIntInput(s.depositInput);
  const wdAmt = parsePositiveIntInput(s.withdrawInput);
  const trAmt = parsePositiveIntInput(s.transferAmount ?? s.transferAmountInput);
  const trAcc = String(s.transferAccount ?? s.transferAccountInput ?? "").trim();
  const trAccOk = isValidAccountInput(trAcc) && trAcc !== String(s.accountNo || "").trim();
  const hasToken = Boolean(s.pendingTransfer && s.pendingTransfer.token && (Number(s.countdownSec) || 0) > 0);
  const isAtmOnly = s.accessMode === "atm";

  return {
    depositDisabled: busy || isAtmOnly || !depAmt || depAmt > cash || depAmt > maxTx,
    withdrawDisabled: busy || !wdAmt || wdAmt > bank || wdAmt > maxTx,
    transferLookupDisabled: busy || isAtmOnly || !trAccOk || !trAmt || trAmt > bank || trAmt > maxTx,
    transferConfirmDisabled: busy || isAtmOnly || !hasToken,
    claimPaydayDisabled: busy || payday <= 0
  };
}

export function createCountdownController(options) {
  const opts = options || {};
  const onTick = opts.onTick;
  const onExpire = opts.onExpire;
  const setInt = opts.setIntervalFn || setInterval;
  const clrInt = opts.clearIntervalFn || clearInterval;
  let timer = null;
  let remaining = 0;

  function stop() {
    if (timer !== null) {
      clrInt(timer);
      timer = null;
    }
    remaining = 0;
  }

  function start(seconds) {
    stop();
    remaining = Math.max(0, Math.floor(Number(seconds) || 0));
    if (typeof onTick === "function") onTick(remaining);
    if (remaining <= 0) {
      if (typeof onExpire === "function") onExpire();
      return;
    }
    timer = setInt(() => {
      remaining -= 1;
      if (remaining <= 0) {
        stop();
        if (typeof onTick === "function") onTick(0);
        if (typeof onExpire === "function") onExpire();
      } else if (typeof onTick === "function") {
        onTick(remaining);
      }
    }, 1000);
  }

  return { start, stop, getRemaining: () => remaining };
}

export function renderHistoryRowElement(doc, row) {
  const el = doc.createElement("div");
  const isCredit = row.direction === "credit";
  el.className = `history-row ${isCredit ? "history-row--credit" : "history-row--debit"}`;

  const badge = doc.createElement("div");
  badge.className = "history-row__badge";
  badge.textContent = isCredit ? "IN" : "OUT";

  const main = doc.createElement("div");
  main.className = "history-row__left";

  const title = doc.createElement("div");
  title.className = "history-row__title";
  title.textContent = row.counterparty ? `${row.label} · ${row.counterparty}` : row.label;

  const note = doc.createElement("div");
  note.className = "history-row__meta";
  note.textContent = row.note || row.timestamp || "";

  main.appendChild(title);
  main.appendChild(note);

  const right = doc.createElement("div");
  right.className = "history-row__right";

  const amt = doc.createElement("div");
  amt.className = "history-row__amount";
  amt.textContent = `${isCredit ? "+" : "-"}${formatUsd(row.amount)}`;

  const bal = doc.createElement("div");
  bal.className = "history-row__balance";
  bal.textContent = `Saldo: ${formatUsd(row.balanceAfter)}`;

  right.appendChild(amt);
  right.appendChild(bal);

  el.appendChild(badge);
  el.appendChild(main);
  el.appendChild(right);
  return el;
}

if (typeof document !== "undefined") {
  const state = {
    accessMode: "bank",
    playerName: "-",
    account: "-",
    cash: 0,
    bank: 0,
    paydayAccrued: 0,
    paydayMinutes: 0,
    paydayInterval: 60,
    busy: false,
    history: [],
    transferToken: "",
    transferTargetAcc: "",
    transferAmount: 0,
    transferNote: ""
  };

  let toastTimer = null;
  function showToast(msg, isError = false) {
    const box = document.getElementById("toastBox");
    if (!box) return;
    box.textContent = String(msg || "");
    box.className = "toast-box show" + (isError ? " error" : "");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => box.classList.remove("show"), 2800);
  }

  const countdown = createCountdownController({
    onTick: (rem) => {
      const el = document.getElementById("transferTimerText");
      if (el) el.textContent = `${rem}s`;
    },
    onExpire: () => {
      state.transferToken = "";
      const card = document.getElementById("transferConfirmCard");
      if (card) card.classList.add("is-hidden");
    }
  });

  function renderChart() {
    const line = document.getElementById("chartLine");
    const area = document.getElementById("chartArea");
    if (!line || !area) return;
    const pts = state.history.slice(0, 10).reverse().map((r) => r.balanceAfter);
    if (pts.length <= 1) {
      line.setAttribute("points", "0,48 360,48");
      line.setAttribute("stroke", "rgba(255,255,255,0.08)");
      area.setAttribute("points", "0,48 360,48");
      return;
    }
    const maxV = Math.max(...pts, 100);
    const minV = Math.min(...pts, 0);
    const range = maxV - minV || 1;
    const coords = pts.map((v, idx) => {
      const x = (idx / (pts.length - 1)) * 360;
      const y = 48 - ((v - minV) / range) * 42;
      return `${x.toFixed(1)},${y.toFixed(1)}`;
    });
    line.setAttribute("points", coords.join(" "));
    line.setAttribute("stroke", "#c93b3b");
    area.setAttribute("points", `0,48 ${coords.join(" ")} 360,48`);
  }

  function renderAll() {
    const isAtm = state.accessMode === "atm";
    document.getElementById("atmNui").classList.toggle("is-hidden", !isAtm);
    document.getElementById("bankNui").classList.toggle("is-hidden", isAtm);

    const bankTxt = formatUsd(state.bank);
    const cashTxt = formatUsd(state.cash);
    document.getElementById("atmBankBalance").textContent = bankTxt;
    document.getElementById("atmCashBalance").textContent = cashTxt;
    document.getElementById("bankBalance").textContent = bankTxt;
    document.getElementById("cashBalance").textContent = cashTxt;
    document.getElementById("playerName").textContent = state.playerName || "-";
    document.getElementById("playerAccount").textContent = `Rek: ${state.account || "-"}`;

    document.getElementById("paydayAmount").textContent = formatUsd(state.paydayAccrued);
    document.getElementById("paydayMeta").textContent = `${state.paydayMinutes} / ${state.paydayInterval} menit`;
    document.getElementById("btnClaimPayday").disabled = state.busy || state.paydayAccrued <= 0;

    // Cash flow summary from history
    let inc = 0;
    let spd = 0;
    for (const r of state.history) {
      if (r.direction === "credit") inc += r.amount;
      else spd += r.amount;
    }
    const net = inc - spd;
    document.getElementById("cfIncome").textContent = formatUsd(inc);
    document.getElementById("cfSpending").textContent = formatUsd(spd);
    const netEl = document.getElementById("cfNet");
    netEl.textContent = net > 0 ? `+${formatUsd(net)}` : formatUsd(net);
    netEl.classList.toggle("negative", net < 0);

    const totalFlow = inc + spd;
    document.getElementById("barIncome").style.width = totalFlow > 0 ? `${(inc / totalFlow) * 100}%` : "0%";
    document.getElementById("barSpending").style.width = totalFlow > 0 ? `${(spd / totalFlow) * 100}%` : "0%";
    document.getElementById("legendIncome").textContent = `Income ${formatUsd(inc)}`;
    document.getElementById("legendSpending").textContent = `Spending ${formatUsd(spd)}`;

    renderChart();

    const listEl = document.getElementById("activityList");
    listEl.textContent = "";
    state.history.slice(0, 8).forEach((row) => {
      listEl.appendChild(renderHistoryRowElement(document, row));
    });
  }

  document.querySelectorAll(".nav-item").forEach((nav) => {
    nav.addEventListener("click", () => {
      document.querySelectorAll(".nav-item").forEach((n) => n.classList.remove("active"));
      document.querySelectorAll(".view-section").forEach((s) => s.classList.remove("active"));
      nav.classList.add("active");
      const sec = document.getElementById(`tab-${nav.dataset.tab}`);
      if (sec) sec.classList.add("active");
    });
  });

  function doWithdraw(inputId) {
    const el = document.getElementById(inputId);
    const amt = parsePositiveIntInput(el.value);
    if (!amt) return showToast("Masukkan nominal penarikan yang valid.", true);
    if (amt > state.bank) return showToast("Saldo Bank tidak mencukupi.", true);
    state.busy = true;
    emitCef("bank:withdraw", String(amt));
    el.value = "";
  }

  document.getElementById("btnAtmWithdraw").addEventListener("click", () => doWithdraw("atmWithdrawAmount"));
  document.getElementById("atmWithdrawAmount").addEventListener("keydown", (e) => {
    if (e.key === "Enter") doWithdraw("atmWithdrawAmount");
  });
  document.getElementById("btnWithdraw").addEventListener("click", () => doWithdraw("withdrawAmount"));

  document.getElementById("btnDeposit").addEventListener("click", () => {
    if (state.accessMode !== "bank") return showToast("Setor tunai hanya bisa dilakukan di Kantor Bank.", true);
    const el = document.getElementById("depositAmount");
    const amt = parsePositiveIntInput(el.value);
    if (!amt) return showToast("Masukkan nominal setor yang valid.", true);
    if (amt > state.cash) return showToast("Uang tunai Anda tidak mencukupi.", true);
    state.busy = true;
    emitCef("bank:deposit", String(amt));
    el.value = "";
  });

  document.getElementById("btnClaimPayday").addEventListener("click", () => {
    if (state.paydayAccrued <= 0) return;
    state.busy = true;
    emitCef("bank:claim_payday");
  });

  document.getElementById("btnTransferLookup").addEventListener("click", () => {
    const acc = document.getElementById("transferAccount").value.trim();
    const amt = parsePositiveIntInput(document.getElementById("transferAmount").value);
    const note = document.getElementById("transferNote").value.trim();
    if (!isValidAccountInput(acc)) return showToast("Nomor rekening harus 8 digit angka.", true);
    if (!amt) return showToast("Masukkan nominal transfer yang valid.", true);
    if (amt > state.bank) return showToast("Saldo Bank tidak mencukupi.", true);
    state.transferTargetAcc = acc;
    state.transferAmount = amt;
    state.transferNote = note;
    state.busy = true;
    emitCef("bank:transfer_lookup", acc, String(amt), note);
  });

  document.getElementById("btnTransferConfirm").addEventListener("click", () => {
    if (!state.transferToken) return;
    state.busy = true;
    emitCef("bank:transfer_confirm", state.transferToken, state.transferTargetAcc, String(state.transferAmount));
  });

  document.getElementById("btnTransferCancel").addEventListener("click", () => {
    countdown.stop();
    state.transferToken = "";
    document.getElementById("transferConfirmCard").classList.add("is-hidden");
  });

  document.getElementById("btnCloseAtm").addEventListener("click", () => emitCef("bank:close"));
  document.getElementById("btnCloseBank").addEventListener("click", () => emitCef("bank:close"));
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") emitCef("bank:close");
  });

  onCef("bank:state", (name, acc, cash, bank, payday, pMin, pInt) => {
    state.playerName = String(name || "-");
    state.account = String(acc || "-");
    state.cash = Number(cash) || 0;
    state.bank = Number(bank) || 0;
    state.paydayAccrued = Number(payday) || 0;
    state.paydayMinutes = Number(pMin) || 0;
    state.paydayInterval = Number(pInt) || 60;
    state.busy = false;
    renderAll();
  });

  onCef("bank:mode", (mode) => {
    state.accessMode = String(mode) === "atm" ? "atm" : "bank";
    renderAll();
  });

  onCef("cef:escape_menu", (visible) => {
    if (!visible) emitCef("bank:close");
  });

  onCef("bank:history", (payload) => {
    state.history = parseHistoryPayload(payload);
    renderAll();
  });

  onCef("bank:transfer_preview", (ok, targetName, acc, amt, token, ttlSec, errMsg) => {
    state.busy = false;
    if (!ok) {
      showToast(errMsg || "Rekening tujuan tidak ditemukan.", true);
      return;
    }
    state.transferToken = String(token || "");
    state.transferTargetAcc = String(acc || "");
    state.transferAmount = Number(amt) || 0;
    document.getElementById("transferConfirmInfo").textContent =
      `Kirim ${formatUsd(amt)} ke ${targetName} (Rek: ${acc})`;
    document.getElementById("transferConfirmCard").classList.remove("is-hidden");
    countdown.start(Number(ttlSec) || 30);
  });

  onCef("bank:result", (ok, action, message) => {
    state.busy = false;
    showToast(message || (ok ? "Transaksi berhasil." : "Transaksi gagal."), !ok);
    if (ok && action === "transfer") {
      countdown.stop();
      state.transferToken = "";
      document.getElementById("transferConfirmCard").classList.add("is-hidden");
      document.getElementById("transferAccount").value = "";
      document.getElementById("transferAmount").value = "";
      document.getElementById("transferNote").value = "";
    }
    renderAll();
  });

  renderAll();
  emitCef("bank:ui_ready");
}
