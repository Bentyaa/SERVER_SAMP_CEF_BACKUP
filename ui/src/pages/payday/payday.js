import { emitCef, onCef } from "../../bridge/cef-bridge.js";

function formatUsd(amount) {
  const n = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(n).toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return n < 0 ? `-$${abs}` : `$${abs}`;
}

if (typeof document !== "undefined") {
  const state = {
    name: "-",
    account: "-",
    bank: 0,
    accrued: 0,
    minutes: 0,
    interval: 60,
    estimate: 0,
    busy: false
  };

  const elAccrued = document.getElementById("pdAccrued");
  const elName = document.getElementById("pdPlayerName");
  const elAccount = document.getElementById("pdAccountNo");
  const elMinutes = document.getElementById("pdMinutesText");
  const elFill = document.getElementById("pdProgressFill");
  const elBank = document.getElementById("pdBankBalance");
  const elEst = document.getElementById("pdEstimate");
  const elFb = document.getElementById("pdFeedback");
  const btnClaim = document.getElementById("btnClaimNow");

  function showFeedback(ok, msg) {
    if (!elFb) return;
    elFb.textContent = String(msg || "");
    elFb.className = "pd-feedback" + (ok ? "" : " is-error");
  }

  function render() {
    elAccrued.textContent = formatUsd(state.accrued);
    elName.textContent = state.name || "-";
    elAccount.textContent = `Rek: ${state.account || "-"}`;
    const interval = Math.max(1, state.interval || 60);
    const pct = Math.min(100, Math.max(0, (state.minutes / interval) * 100));
    elMinutes.textContent = `${state.minutes} / ${interval} menit`;
    elFill.style.width = `${pct.toFixed(1)}%`;
    elBank.textContent = formatUsd(state.bank);
    elEst.textContent = formatUsd(state.estimate);
    btnClaim.disabled = state.busy || state.accrued <= 0;
  }

  btnClaim.addEventListener("click", () => {
    if (state.busy || state.accrued <= 0) return;
    state.busy = true;
    render();
    emitCef("payday:claim");
  });

  document.getElementById("btnClosePayday").addEventListener("click", () => emitCef("payday:close"));
  document.getElementById("btnCancelPayday").addEventListener("click", () => emitCef("payday:close"));
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") emitCef("payday:close");
  });

  onCef("payday:state", (name, acc, bank, accrued, mins, interval, estimate) => {
    state.name = String(name || "-");
    state.account = String(acc || "-");
    state.bank = Number(bank) || 0;
    state.accrued = Number(accrued) || 0;
    state.minutes = Number(mins) || 0;
    state.interval = Number(interval) || 60;
    state.estimate = Number(estimate) || 0;
    state.busy = false;
    render();
  });

  onCef("payday:result", (ok, msg) => {
    state.busy = false;
    showFeedback(Boolean(ok), msg);
    render();
  });

  onCef("cef:escape_menu", (visible) => {
    if (visible === true || visible === "1" || visible === 1) emitCef("payday:close");
  });

  render();
  emitCef("payday:ui_ready");
}
