/**
 * Banking / MasterCard Application (HomeScreen App Icon 1:1220)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var txFilter = 'all'; // 'all' | 'in' | 'out'

  function openTransferModal() {
    var modalRoot = document.getElementById('modal-root');
    if (!modalRoot) return;
    var bank = NS.State.get().banking;

    modalRoot.classList.remove('hidden');
    modalRoot.innerHTML =
      '<div class="ios-sheet" style="padding:0 0 32px">' +
        '<div class="sheet-header">' +
          '<button type="button" class="ios-nav-btn" id="tr-cancel">Cancel</button>' +
          '<span class="ios-nav-title">Transfer Money</span>' +
          '<span style="width:48px"></span>' +
        '</div>' +
        '<div style="padding:0 18px 10px;font-size:12.5px;color:var(--text-muted)">Available: <strong style="color:#fff">' + NS.Format.formatCurrency(bank.bankBalance) + '</strong></div>' +
        '<div id="tr-error" class="app-error-box hidden"></div>' +
        '<div class="sheet-form-group">' +
          '<input class="sheet-input" id="tr-to" placeholder="Target Account or Player ID (e.g. LS-1881)" autocomplete="off">' +
          '<input class="sheet-input" id="tr-amount" type="number" min="1" placeholder="Amount ($)" autocomplete="off">' +
          '<input class="sheet-input" id="tr-note" placeholder="Note (optional)" autocomplete="off">' +
        '</div>' +
        '<div style="padding:18px 18px 0">' +
          '<button type="button" class="primary-cta" id="tr-submit">Send Transfer</button>' +
        '</div>' +
      '</div>';

    function close() {
      modalRoot.classList.add('hidden');
      modalRoot.innerHTML = '';
    }

    modalRoot.querySelector('#tr-cancel').addEventListener('click', close);
    modalRoot.querySelector('#tr-submit').addEventListener('click', function () {
      var to = modalRoot.querySelector('#tr-to').value.trim();
      var amount = Number(modalRoot.querySelector('#tr-amount').value);
      var note = modalRoot.querySelector('#tr-note').value.trim();
      var errEl = modalRoot.querySelector('#tr-error');
      var btn = modalRoot.querySelector('#tr-submit');

      if (!to) {
        errEl.textContent = 'Enter a target account number or player ID.';
        errEl.classList.remove('hidden');
        return;
      }
      if (!amount || amount <= 0) {
        errEl.textContent = 'Enter a valid transfer amount greater than $0.';
        errEl.classList.remove('hidden');
        return;
      }
      if (amount > bank.bankBalance) {
        errEl.textContent = 'Insufficient bank balance for this transfer.';
        errEl.classList.remove('hidden');
        return;
      }

      errEl.classList.add('hidden');
      btn.disabled = true;
      btn.textContent = 'Processing…';

      NS.Bridge.send('phone:bank:transfer', { to: to, amount: amount, note: note || 'Transfer to ' + to });
      setTimeout(close, 500);
    });
  }

  function renderBanking(container) {
    var st = NS.State.get();
    var bank = st.banking || {};
    var Fmt = NS.Format;
    var Icons = NS.Icons;

    var txs = (bank.transactions || []).filter(function (tx) {
      return txFilter === 'all' || tx.type === txFilter;
    });

    var txHtml = txs.length ? txs.map(function (tx) {
      return (
        '<div class="tx-row">' +
          '<div>' +
            '<div style="font-size:14.5px;font-weight:700">' + Fmt.escapeHtml(tx.title) + '</div>' +
            '<div style="font-size:12px;color:var(--text-muted);margin-top:2px">' + Fmt.escapeHtml(tx.account) + ' • ' + Fmt.escapeHtml(tx.time) + '</div>' +
          '</div>' +
          '<span class="tx-amount ' + (tx.type === 'in' ? 'in' : 'out') + '">' + Fmt.formatSignedCurrency(tx.amount) + '</span>' +
        '</div>'
      );
    }).join('') : '<div class="app-empty-state"><h3>No Transactions</h3><p>No banking activity matches this filter yet.</p></div>';

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="bank-back">' + Icons.chevronLeft(18) + ' Home</button>' +
          '<span class="ios-nav-title">MasterCard</span>' +
          '<span style="font-size:11px;color:var(--text-muted);font-weight:700">' + (NS.Bridge.isMock() ? 'MOCK' : 'LIVE') + '</span>' +
        '</div>' +
        '<div class="scroll-y" style="flex:1">' +
          '<div class="bank-card-visual">' +
            '<div class="bank-card-top">' +
              '<span style="font-size:12px;font-weight:700;opacity:.85">LOS SANTOS BANK</span>' +
              '<img src="assets/images/apps/mastercard.png" style="width:34px;height:24px;object-fit:contain" alt="MasterCard">' +
            '</div>' +
            '<div class="bank-balance">' + Fmt.formatCurrency(bank.bankBalance) + '</div>' +
            '<div class="bank-acct">' + Fmt.escapeHtml(bank.accountNumber || 'LS-4820-0332') + '</div>' +
            '<div style="display:flex;justify-content:space-between;margin-top:14px;font-size:11.5px;opacity:.82">' +
              '<span>' + Fmt.escapeHtml(bank.cardHolder || st.device.ownerName) + '</span>' +
              '<span>Cash: ' + Fmt.formatCurrency(bank.cashBalance) + '</span>' +
            '</div>' +
          '</div>' +
          '<div class="bank-quick-row">' +
            '<button type="button" class="bank-action-btn" id="bank-transfer-btn">' + Icons.transfer(20) + '<span>Transfer</span></button>' +
            '<button type="button" class="bank-action-btn" id="bank-copy-btn">' + Icons.copy(20) + '<span>Copy IBAN</span></button>' +
            '<button type="button" class="bank-action-btn" id="bank-refresh-btn">' + Icons.download(20) + '<span>Sync</span></button>' +
          '</div>' +
          '<div style="display:flex;align-items:center;justify-content:space-between;padding:0 18px 10px">' +
            '<span style="font-size:17px;font-weight:800">Transactions</span>' +
            '<div style="display:flex;gap:6px">' +
              ['all', 'in', 'out'].map(function (f) {
                return '<button type="button" data-tx-filter="' + f + '" style="padding:4px 10px;border-radius:10px;font-size:11.5px;font-weight:700;background:' + (txFilter === f ? 'var(--accent-blue)' : 'var(--surface-card)') + ';color:#fff;text-transform:capitalize">' + f + '</button>';
              }).join('') +
            '</div>' +
          '</div>' +
          '<div class="ios-card-group">' + txHtml + '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#bank-back').addEventListener('click', function () { NS.Router.home(); });
    container.querySelector('#bank-transfer-btn').addEventListener('click', openTransferModal);
    container.querySelector('#bank-copy-btn').addEventListener('click', function () {
      var acct = bank.accountNumber || 'LS-4820-0332';
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(acct).catch(function () {});
      }
      NS.Toast('Account copied: ' + acct);
    });
    container.querySelector('#bank-refresh-btn').addEventListener('click', function () {
      NS.Bridge.send('phone:bank:sync', {});
      NS.Toast(NS.Bridge.isMock() ? 'Synced mock balance' : 'Sync requested from server');
    });

    container.querySelectorAll('[data-tx-filter]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        txFilter = btn.getAttribute('data-tx-filter');
        NS.Router.refresh();
      });
    });
  }

  NS.BankingActions = {
    applyTransferResult: function (res) {
      if (!res) return;
      var bank = NS.State.get().banking;
      if (!res.ok) {
        NS.Toast(res.error || 'Transfer failed');
        return;
      }
      bank.bankBalance = Math.max(0, (bank.bankBalance || 0) - Number(res.amount || 0));
      bank.transactions.unshift({
        id: NS.Format.uid('tx'),
        title: res.note || ('Transfer to ' + res.to),
        account: res.to,
        amount: -Math.abs(Number(res.amount || 0)),
        type: 'out',
        time: 'Just now'
      });
      NS.State.notify('banking');
      NS.Toast('Sent ' + NS.Format.formatCurrency(res.amount) + ' to ' + res.to);
      if (NS.Router.getCurrent() === 'banking') NS.Router.refresh();
    },
    receiveDeposit: function (amount, title, account) {
      var bank = NS.State.get().banking;
      bank.bankBalance = (bank.bankBalance || 0) + Number(amount || 0);
      bank.transactions.unshift({
        id: NS.Format.uid('tx'),
        title: title || 'Incoming Transfer',
        account: account || 'LS-BANK',
        amount: Math.abs(Number(amount || 0)),
        type: 'in',
        time: 'Just now'
      });
      NS.State.notify('banking');
      if (NS.Router.getCurrent() === 'banking') NS.Router.refresh();
    }
  };

  NS.Router.register('banking', { render: renderBanking });
})(window);
