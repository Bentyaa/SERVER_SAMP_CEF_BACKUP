/* ==========================================================================
   Sky Banking Application — Signature Teal-Navy Aurora UI, Chart & Transfers
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var tab = 'home'; // 'home' | 'activity'
  var txFilter = 'all'; // 'all' | 'income' | 'expense'
  var selectedTx = null;
  var showTransferSheet = false;
  var transferBusy = false;
  var transferTimeout = null;
  var transferFeedback = null; // { ok, message }

  Sky.Bridge.on('phone:bank:transferResult', function (res) {
    transferBusy = false;
    if (transferTimeout) { global.clearTimeout(transferTimeout); transferTimeout = null; }
    if (!res) return;
    transferFeedback = { ok: Boolean(res.ok), message: res.message || (res.ok ? 'Transfer berhasil.' : 'Transfer gagal.') };
    if (res.ok) {
      Sky.State.mutate(function (st) {
        if (typeof res.newBalance === 'number') st.banking.balance = res.newBalance;
        if (res.transaction) st.banking.transactions.unshift(res.transaction);
      }, 'banking');
      Sky.Notifications.push({ appId: 'banking', title: 'Transfer Berhasil', body: transferFeedback.message });
    } else if (Sky.Audio) {
      Sky.Audio.error();
    }
    if (Sky.State.get().activeApp && Sky.State.get().activeApp.id === 'banking') {
      Sky.Router.rerender();
    }
  });

  function renderChart(stats) {
    var maxVal = 1000;
    stats.forEach(function (d) {
      if (d.in > maxVal) maxVal = d.in;
      if (d.out > maxVal) maxVal = d.out;
    });
    return (
      '<div class="sky-card" style="padding:12px 10px 8px;margin-bottom:14px;">' +
        '<div style="display:flex;justify-content:space-between;align-items:center;padding:0 6px 4px;">' +
          '<span style="font-size:12px;font-weight:700;">7-Day Cashflow</span>' +
          '<span style="font-size:10.5px;color:rgba(255,255,255,0.65);"><span style="color:#30d158;">●</span> In &nbsp;<span style="color:#ff453a;">●</span> Out</span>' +
        '</div>' +
        '<div class="bank-chart">' +
          stats.map(function (d) {
            var hIn = Math.max(6, Math.round((d.in / maxVal) * 72));
            var hOut = Math.max(6, Math.round((d.out / maxVal) * 72));
            return '<div class="bank-chart__col">' +
              '<div class="bank-chart__bars">' +
                '<div class="bank-chart__bar bank-chart__bar--in" style="height:' + hIn + 'px;" title="In: $' + d.in + '"></div>' +
                '<div class="bank-chart__bar bank-chart__bar--out" style="height:' + hOut + 'px;" title="Out: $' + d.out + '"></div>' +
              '</div>' +
              '<span style="font-size:10px;color:rgba(255,255,255,0.6);">' + d.day + '</span>' +
            '</div>';
          }).join('') +
        '</div>' +
      '</div>'
    );
  }

  function renderTxList(txs) {
    if (!txs.length) {
      return '<div class="sky-empty-state"><div class="sky-empty-state__icon">' + Sky.Icons.ui('bank', 22) + '</div><h4>Belum ada transaksi</h4><p>Riwayat mutasi rekening Anda akan tampil di sini.</p></div>';
    }
    return '<div class="sky-card">' + txs.map(function (tx) {
      var isPos = tx.amount >= 0;
      return '<div class="sky-list-row sky-list-row--clickable" data-open-tx="' + tx.id + '">' +
        '<div style="display:flex;align-items:center;gap:11px;min-width:0;">' +
          '<div class="sky-avatar" style="width:36px;height:36px;background:' + (isPos ? 'rgba(48,209,88,0.18);color:#30d158' : 'rgba(255,69,58,0.18);color:#ff453a') + ';">' +
            Sky.Icons.ui(isPos ? 'arrowDownLeft' : 'arrowUpRight', 17) +
          '</div>' +
          '<div style="min-width:0;">' +
            '<div style="font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(tx.title) + '</div>' +
            '<div style="font-size:11px;color:rgba(255,255,255,0.6);">' + Sky.State.escapeHtml(tx.timestamp) + '</div>' +
          '</div>' +
        '</div>' +
        '<strong class="tabular" style="color:' + (isPos ? '#30d158' : '#ff453a') + ';flex-shrink:0;">' + (isPos ? '+' : '') + Sky.State.formatMoney(tx.amount) + '</strong>' +
      '</div>';
    }).join('') + '</div>';
  }

  function renderTransferSheet(s) {
    if (!showTransferSheet) return '';
    return (
      '<div class="sky-sheet-backdrop" data-bank-close="1">' +
        '<div class="sky-sheet" style="background:#0c1c2c;color:#fff;" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header">' +
            '<span class="sky-sheet__title">Send Money</span>' +
            '<button class="app-icon-btn" data-bank-close="1">' + Sky.Icons.ui('close', 16) + '</button>' +
          '</div>' +
          (transferFeedback
            ? '<div class="' + (transferFeedback.ok ? 'sky-inline-success' : 'sky-inline-error') + '">' +
                Sky.Icons.ui(transferFeedback.ok ? 'check' : 'alert', 16) + ' ' + Sky.State.escapeHtml(transferFeedback.message) +
              '</div>'
            : '') +
          '<div style="font-size:12px;color:rgba(255,255,255,0.65);">Saldo tersedia: <strong style="color:#64d2ff;">' + Sky.State.formatMoney(s.banking.balance) + '</strong></div>' +
          '<input class="sky-input" id="bk-acc" placeholder="No. Rekening (mis. LS-3109-4421)" style="background:rgba(255,255,255,0.08);" />' +
          '<input class="sky-input" id="bk-name" placeholder="Nama Penerima (opsional)" style="background:rgba(255,255,255,0.08);" />' +
          '<input class="sky-input" id="bk-amount" type="number" min="1" placeholder="Nominal ($)" style="background:rgba(255,255,255,0.08);" />' +
          '<input class="sky-input" id="bk-note" placeholder="Catatan transfer" style="background:rgba(255,255,255,0.08);" />' +
          '<button class="sky-btn sky-btn--primary sky-btn--full" data-bk-submit="1" ' + (transferBusy ? 'disabled' : '') + '>' +
            (transferBusy ? '<span class="sky-spinner"></span> Memproses...' : 'Kirim Dana Sekarang') +
          '</button>' +
        '</div>' +
      '</div>'
    );
  }

  function renderTxDetailSheet() {
    if (!selectedTx) return '';
    var isPos = selectedTx.amount >= 0;
    return (
      '<div class="sky-sheet-backdrop" data-bank-close="1">' +
        '<div class="sky-sheet" style="background:#0c1c2c;color:#fff;" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header">' +
            '<span class="sky-sheet__title">Transaction Detail</span>' +
            '<button class="app-icon-btn" data-bank-close="1">' + Sky.Icons.ui('close', 16) + '</button>' +
          '</div>' +
          '<div style="text-align:center;padding:8px 0;">' +
            '<div class="tabular" style="font-size:32px;font-weight:700;color:' + (isPos ? '#30d158' : '#ff453a') + ';">' + (isPos ? '+' : '') + Sky.State.formatMoney(selectedTx.amount) + '</div>' +
            '<div style="font-size:14px;font-weight:600;margin-top:4px;">' + Sky.State.escapeHtml(selectedTx.title) + '</div>' +
          '</div>' +
          '<div class="sky-card">' +
            '<div class="sky-list-row"><span style="opacity:.65;">Pihak</span><strong>' + Sky.State.escapeHtml(selectedTx.counterparty) + '</strong></div>' +
            '<div class="sky-list-row"><span style="opacity:.65;">Rekening</span><span class="tabular">' + Sky.State.escapeHtml(selectedTx.account) + '</span></div>' +
            '<div class="sky-list-row"><span style="opacity:.65;">Kategori</span><span>' + Sky.State.escapeHtml(selectedTx.category) + '</span></div>' +
            '<div class="sky-list-row"><span style="opacity:.65;">Waktu</span><span>' + Sky.State.escapeHtml(selectedTx.timestamp) + '</span></div>' +
            '<div class="sky-list-row"><span style="opacity:.65;">Catatan</span><span style="text-align:right;max-width:190px;">' + Sky.State.escapeHtml(selectedTx.note || '—') + '</span></div>' +
          '</div>' +
        '</div>' +
      '</div>'
    );
  }

  function render(container) {
    var s = Sky.State.get();
    var bk = s.banking;
    var filteredTx = (bk.transactions || []).filter(function (tx) {
      if (txFilter === 'income') return tx.amount >= 0;
      if (txFilter === 'expense') return tx.amount < 0;
      return true;
    });

    var contentHtml = '';
    if (tab === 'home') {
      contentHtml =
        '<div class="bank-hero-card">' +
          '<div style="display:flex;justify-content:space-between;align-items:center;">' +
            '<span style="font-size:11px;text-transform:uppercase;letter-spacing:0.6px;color:#64d2ff;font-weight:700;">Sky Bank • Platinum</span>' +
            '<span class="tabular" style="font-size:11px;opacity:0.75;">' + Sky.State.escapeHtml(bk.accountNumber) + '</span>' +
          '</div>' +
          '<div class="bank-balance">' + Sky.State.formatMoney(bk.balance) + '</div>' +
          '<div style="display:flex;justify-content:space-between;align-items:center;">' +
            '<div><div style="font-size:10px;opacity:0.65;">CASH ON HAND</div><strong class="tabular" style="font-size:14px;">' + Sky.State.formatMoney(bk.cash) + '</strong></div>' +
            '<button class="sky-btn sky-btn--primary" style="padding:8px 16px;border-radius:999px;" data-open-transfer="1">' + Sky.Icons.ui('send', 14) + ' Transfer</button>' +
          '</div>' +
        '</div>' +
        renderChart(bk.weeklyStats || []) +
        '<div style="font-size:12px;font-weight:700;margin:0 4px 8px;opacity:0.75;">RECENT ACTIVITY</div>' +
        renderTxList((bk.transactions || []).slice(0, 4));
    } else {
      contentHtml =
        '<div class="sky-segment" style="margin-bottom:12px;background:rgba(255,255,255,0.1);">' +
          '<button class="sky-segment__btn ' + (txFilter === 'all' ? 'is-active' : '') + '" data-txf="all">All</button>' +
          '<button class="sky-segment__btn ' + (txFilter === 'income' ? 'is-active' : '') + '" data-txf="income">Income</button>' +
          '<button class="sky-segment__btn ' + (txFilter === 'expense' ? 'is-active' : '') + '" data-txf="expense">Expense</button>' +
        '</div>' +
        renderTxList(filteredTx);
    }

    container.innerHTML =
      '<div class="app-shell app-shell--banking">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">Sky Bank</h1>' +
          '<button class="app-icon-btn" style="background:rgba(255,255,255,0.12);color:#64d2ff;" data-bk-refresh="1" title="Refresh Balance">' + Sky.Icons.ui('refresh', 16) + '</button>' +
        '</div>' +
        '<div class="app-content scroll-y">' + contentHtml + '</div>' +
        '<nav class="app-tabbar" style="background:rgba(6,12,22,0.92);border-color:rgba(100,210,255,0.14);">' +
          '<button class="app-tab ' + (tab === 'home' ? 'is-active' : '') + '" data-btab="home">' + Sky.Icons.ui('bank', 18) + '<span>Home</span></button>' +
          '<button class="app-tab ' + (tab === 'activity' ? 'is-active' : '') + '" data-btab="activity">' + Sky.Icons.ui('clock', 18) + '<span>Activity</span></button>' +
        '</nav>' +
        renderTransferSheet(s) +
        renderTxDetailSheet() +
      '</div>';

    container.onclick = function (e) {
      if (e.target.closest('[data-bank-close]')) {
        showTransferSheet = false;
        selectedTx = null;
        transferFeedback = null;
        render(container);
        return;
      }

      var btab = e.target.closest('[data-btab]');
      if (btab) {
        tab = btab.getAttribute('data-btab');
        render(container);
        return;
      }

      var txf = e.target.closest('[data-txf]');
      if (txf) {
        txFilter = txf.getAttribute('data-txf');
        render(container);
        return;
      }

      if (e.target.closest('[data-open-transfer]')) {
        showTransferSheet = true;
        transferFeedback = null;
        render(container);
        return;
      }

      if (e.target.closest('[data-bk-refresh]')) {
        Sky.Bridge.emit('phone:bank:refresh', '');
        Sky.Notifications.push({ appId: 'banking', title: 'Sky Bank', body: 'Data rekening disinkronkan (' + (Sky.Bridge.isCef() ? 'Server' : 'Mock') + ').' });
        return;
      }

      var openTx = e.target.closest('[data-open-tx]');
      if (openTx) {
        var tid = openTx.getAttribute('data-open-tx');
        selectedTx = (Sky.State.get().banking.transactions || []).find(function (x) { return x.id === tid; }) || null;
        render(container);
        return;
      }

      if (e.target.closest('[data-bk-submit]')) {
        var acc = (container.querySelector('#bk-acc').value || '').trim();
        var name = (container.querySelector('#bk-name').value || '').trim();
        var amount = Number(container.querySelector('#bk-amount').value || 0);
        var note = (container.querySelector('#bk-note').value || '').trim();
        if (!acc || amount <= 0) {
          transferFeedback = { ok: false, message: 'Masukkan nomor rekening tujuan dan nominal valid (> $0).' };
          if (Sky.Audio) Sky.Audio.error();
          render(container);
          return;
        }
        transferBusy = true;
        transferFeedback = null;
        render(container);
        if (transferTimeout) global.clearTimeout(transferTimeout);
        transferTimeout = global.setTimeout(function () {
          if (!transferBusy) return;
          transferBusy = false;
          transferFeedback = { ok: false, message: 'Server tidak merespons (timeout). Pastikan handler phone:bank:transfer aktif di gamemode.' };
          if (Sky.State.get().activeApp && Sky.State.get().activeApp.id === 'banking') Sky.Router.rerender();
        }, 6000);
        Sky.Bridge.emit('phone:bank:transfer', { recipientAccount: acc, recipientName: name || acc, amount: amount, note: note });
      }
    };
  }

  Sky.Router.register('banking', {
    render: render,
    onDestroy: function () {
      showTransferSheet = false;
      selectedTx = null;
      transferFeedback = null;
    }
  });
})(window);
