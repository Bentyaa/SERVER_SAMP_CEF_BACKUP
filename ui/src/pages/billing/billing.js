/**
 * Kota Impian Billing Finance Tablet — 0 innerHTML, 100% XSS-safe
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

function formatMoney(num) {
  return "$" + Math.abs(Math.round(Number(num) || 0)).toLocaleString("en-US");
}

if (typeof document !== "undefined") {
  const cef = createCefBridge();
  const state = {
    playerName: "",
    accountTag: "WARGA",
    bills: [],
    activeFilter: "all",
    currentPage: 1,
    perPage: 7
  };

  function renderOverview() {
    document.getElementById("welcomeTitle").textContent = state.playerName ? `Welcome, ${state.playerName}` : "Welcome";
    document.getElementById("accountTag").textContent = state.accountTag || "WARGA";

    const paid = state.bills.filter((b) => b.status === "paid");
    const unpaid = state.bills.filter((b) => b.status === "unpaid");
    const canceled = state.bills.filter((b) => b.status === "canceled");

    const paidSum = paid.reduce((a, b) => a + (Number(b.amount) || 0), 0);
    const unpaidSum = unpaid.reduce((a, b) => a + (Number(b.amount) || 0), 0);
    const canceledSum = canceled.reduce((a, b) => a + (Number(b.amount) || 0), 0);

    document.getElementById("ovPaidCount").textContent = String(paid.length);
    document.getElementById("ovPaidAmount").textContent = formatMoney(paidSum);
    document.getElementById("ovUnpaidCount").textContent = String(unpaid.length);
    document.getElementById("ovUnpaidAmount").textContent = formatMoney(unpaidSum);
    document.getElementById("ovCanceledCount").textContent = String(canceled.length);
    document.getElementById("ovCanceledAmount").textContent = formatMoney(canceledSum);

    const total = state.bills.length;
    const circ = 238.76;
    document.getElementById("donutTotalCount").textContent = String(total);
    document.getElementById("legPaidCount").textContent = String(paid.length);
    document.getElementById("legUnpaidCount").textContent = String(unpaid.length);
    document.getElementById("legCanceledCount").textContent = String(canceled.length);

    const segPaid = document.getElementById("segPaid");
    const segUnpaid = document.getElementById("segUnpaid");
    const segCanceled = document.getElementById("segCanceled");

    if (total === 0) {
      segPaid.setAttribute("stroke-dasharray", `0 ${circ}`);
      segUnpaid.setAttribute("stroke-dasharray", `0 ${circ}`);
      segCanceled.setAttribute("stroke-dasharray", `0 ${circ}`);
    } else {
      const pLen = (paid.length / total) * circ;
      const uLen = (unpaid.length / total) * circ;
      const cLen = (canceled.length / total) * circ;
      segPaid.setAttribute("stroke-dasharray", `${pLen} ${circ}`);
      segPaid.setAttribute("stroke-dashoffset", "0");
      segUnpaid.setAttribute("stroke-dasharray", `${uLen} ${circ}`);
      segUnpaid.setAttribute("stroke-dashoffset", `-${pLen}`);
      segCanceled.setAttribute("stroke-dasharray", `${cLen} ${circ}`);
      segCanceled.setAttribute("stroke-dashoffset", `-${pLen + uLen}`);
    }

    const totalBilled = paidSum + unpaidSum + canceledSum;
    const activeTotal = paidSum + unpaidSum;
    const rate = activeTotal > 0 ? Math.round((paidSum / activeTotal) * 100) : 0;
    document.getElementById("phTotalBilled").textContent = formatMoney(totalBilled);
    document.getElementById("phCollected").textContent = formatMoney(paidSum);
    document.getElementById("phOutstanding").textContent = formatMoney(unpaidSum);
    document.getElementById("phRate").textContent = `${rate}%`;
    document.getElementById("healthBarFill").style.width = `${rate}%`;
  }

  function openBillModal(bill) {
    document.getElementById("modalBillTitle").textContent = `Bill #${bill.id}`;
    const details = document.getElementById("modalBillDetails");
    details.textContent = "";
    const rows = [
      ["From", `${bill.sender || "-"} (${bill.society || "-"})`],
      ["Amount", formatMoney(bill.amount)],
      ["Payment Method", bill.payMethod || "Bank"],
      ["Status", bill.autoDeducted ? "PAID (AUTO-POTONG)" : String(bill.status || "unpaid").toUpperCase()],
      ["Date", bill.date || "-"],
      ["Jatuh Tempo", bill.dueDate ? bill.dueDate : "Tanpa batas waktu"],
      ["Reason", bill.reason || "-"]
    ];
    rows.forEach(([k, v]) => {
      const row = document.createElement("div");
      row.className = "modal-row";
      const s1 = document.createElement("span");
      s1.textContent = k;
      const s2 = document.createElement("span");
      s2.textContent = v;
      row.appendChild(s1);
      row.appendChild(s2);
      details.appendChild(row);
    });

    const actions = document.getElementById("modalBillActions");
    actions.textContent = "";
    if (bill.status === "unpaid") {
      const btnCancel = document.createElement("button");
      btnCancel.type = "button";
      btnCancel.className = "btn-modal";
      btnCancel.textContent = "Cancel Bill";
      btnCancel.addEventListener("click", () => {
        document.getElementById("billModalBackdrop").classList.remove("open");
        cef.emit("billing:cancel", Number(bill.id));
      });

      const btnPay = document.createElement("button");
      btnPay.type = "button";
      btnPay.className = "btn-modal pay";
      btnPay.textContent = `Pay ${formatMoney(bill.amount)}`;
      btnPay.addEventListener("click", () => {
        document.getElementById("billModalBackdrop").classList.remove("open");
        cef.emit("billing:pay", Number(bill.id));
      });
      actions.appendChild(btnCancel);
      actions.appendChild(btnPay);
    } else {
      const btnClose = document.createElement("button");
      btnClose.type = "button";
      btnClose.className = "btn-modal";
      btnClose.textContent = "Close";
      btnClose.addEventListener("click", () => document.getElementById("billModalBackdrop").classList.remove("open"));
      actions.appendChild(btnClose);
    }
    document.getElementById("billModalBackdrop").classList.add("open");
  }

  function renderTable() {
    const filtered = state.activeFilter === "all"
      ? state.bills
      : state.bills.filter((b) => b.status === state.activeFilter);
    document.getElementById("filteredCountLabel").textContent = `${filtered.length} bills`;

    const totalPages = Math.max(1, Math.ceil(filtered.length / state.perPage));
    if (state.currentPage > totalPages) state.currentPage = totalPages;
    document.getElementById("pageIndicator").textContent = `${state.currentPage} / ${totalPages}`;
    document.getElementById("btnPrevPage").disabled = state.currentPage <= 1;
    document.getElementById("btnNextPage").disabled = state.currentPage >= totalPages;

    const headEl = document.getElementById("billsTableHead");
    const bodyEl = document.getElementById("billsTableBody");
    bodyEl.textContent = "";

    if (filtered.length === 0) {
      headEl.style.display = "none";
      const empty = document.createElement("div");
      empty.className = "empty-state";
      empty.textContent = "Tidak ada tagihan.";
      bodyEl.appendChild(empty);
      return;
    }

    headEl.style.display = "grid";
    const start = (state.currentPage - 1) * state.perPage;
    const pageItems = filtered.slice(start, start + state.perPage);

    pageItems.forEach((bill) => {
      const row = document.createElement("div");
      row.className = "bill-row";

      const cFrom = document.createElement("div");
      cFrom.className = "bill-from";
      const s1 = document.createElement("span");
      s1.className = "bill-sender";
      s1.textContent = bill.sender || "-";
      const s2 = document.createElement("span");
      s2.className = "bill-society";
      s2.textContent = bill.society || "-";
      cFrom.appendChild(s1);
      cFrom.appendChild(s2);

      const cAmt = document.createElement("div");
      cAmt.className = "bill-amount";
      cAmt.textContent = formatMoney(bill.amount);

      const cPay = document.createElement("div");
      cPay.className = "bill-pay-method";
      cPay.textContent = bill.payMethod || "Bank";

      const cStat = document.createElement("div");
      const pill = document.createElement("span");
      pill.className = `status-pill ${bill.status || "unpaid"}`;
      pill.textContent = String(bill.status || "unpaid").toUpperCase();
      cStat.appendChild(pill);

      const cDate = document.createElement("div");
      cDate.className = "bill-date";
      cDate.textContent = bill.date || "-";

      const cAct = document.createElement("div");
      cAct.className = "row-actions";
      const btnView = document.createElement("button");
      btnView.type = "button";
      btnView.className = "btn-view";
      btnView.textContent = "View";
      btnView.addEventListener("click", () => openBillModal(bill));
      cAct.appendChild(btnView);

      if (bill.status === "unpaid") {
        const btnPay = document.createElement("button");
        btnPay.type = "button";
        btnPay.className = "btn-pay-row";
        btnPay.textContent = "Bayar";
        btnPay.addEventListener("click", () => cef.emit("billing:pay", Number(bill.id)));
        cAct.appendChild(btnPay);
      }

      row.appendChild(cFrom);
      row.appendChild(cAmt);
      row.appendChild(cPay);
      row.appendChild(cStat);
      row.appendChild(cDate);
      row.appendChild(cAct);
      bodyEl.appendChild(row);
    });
  }

  function refreshAll() {
    renderOverview();
    renderTable();
  }

  document.querySelectorAll(".nav-item").forEach((nav) => {
    nav.addEventListener("click", () => {
      document.querySelectorAll(".nav-item").forEach((n) => n.classList.remove("active"));
      document.querySelectorAll(".view-section").forEach((s) => s.classList.remove("active"));
      nav.classList.add("active");
      const sec = document.getElementById(`view-${nav.dataset.tab}`);
      if (sec) sec.classList.add("active");
    });
  });

  document.querySelectorAll(".filter-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
      document.querySelectorAll(".filter-btn").forEach((b) => b.classList.remove("active"));
      btn.classList.add("active");
      state.activeFilter = btn.dataset.filter || "all";
      state.currentPage = 1;
      renderTable();
    });
  });

  document.getElementById("btnPrevPage").addEventListener("click", () => {
    if (state.currentPage > 1) { state.currentPage--; renderTable(); }
  });
  document.getElementById("btnNextPage").addEventListener("click", () => {
    state.currentPage++; renderTable();
  });
  document.getElementById("btnCloseModal").addEventListener("click", () => {
    document.getElementById("billModalBackdrop").classList.remove("open");
  });
  document.getElementById("btnCloseBilling").addEventListener("click", () => cef.emit("billing:close"));

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      const m = document.getElementById("billModalBackdrop");
      if (m.classList.contains("open")) m.classList.remove("open");
      else cef.emit("billing:close");
    }
  });

  cef.on("billing:state", (raw) => {
    try {
      const d = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (d && typeof d === "object") {
        if (d.playerName !== undefined) state.playerName = d.playerName;
        if (d.accountTag !== undefined) state.accountTag = d.accountTag;
        if (Array.isArray(d.bills)) state.bills = d.bills;
        refreshAll();
      }
    } catch (_err) {}
  });

  refreshAll();
  cef.emit("billing:ui_ready");
}
