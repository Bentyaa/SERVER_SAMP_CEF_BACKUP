/**
 * M-Banking Kota Impian — iPhone 14 Pro Max Default Style
 * Menampilkan saldo Bank, Tunai, No. Rekening, dan status dokumen warga secara live.
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function renderBanking(container) {
    var st = NS.State.get();
    var bank = st.banking || {};
    var cit = st.citizen || {};
    var Fmt = NS.Format;
    var Icons = NS.Icons;

    var bankBal = Number(bank.bankBalance != null ? bank.bankBalance : bank.balance) || 0;
    var cashBal = Number(bank.cashBalance != null ? bank.cashBalance : bank.cash) || 0;
    var acctNo = bank.accountNumber || bank.cardNumber || '10000000';

    var docs = [
      { label: 'KTP Kota Impian', ok: Boolean(cit.ktp) },
      { label: 'SIM Kendaraan', ok: Boolean(cit.sim) },
      { label: 'Kartu Kesehatan BPJS', ok: Boolean(cit.bpjs) },
      { label: 'Lisensi Berburu', ok: Boolean(cit.hunt) }
    ];

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="bank-back">' + Icons.chevronLeft(18) + ' Home</button>' +
          '<span class="ios-nav-title">M-Banking</span>' +
          '<button type="button" class="ios-nav-btn" id="bank-refresh-top">Sync</button>' +
        '</div>' +
        '<div class="scroll-y" style="flex:1">' +
          '<div class="bank-card-visual">' +
            '<div class="bank-card-top">' +
              '<span style="font-size:12px;font-weight:700;opacity:.88">BANK KOTA IMPIAN</span>' +
              '<img src="assets/images/apps/mastercard.png" style="width:34px;height:24px;object-fit:contain" alt="Card">' +
            '</div>' +
            '<div class="bank-balance">' + Fmt.formatCurrency(bankBal) + '</div>' +
            '<div class="bank-acct">Rek: ' + Fmt.escapeHtml(acctNo) + '</div>' +
            '<div style="display:flex;justify-content:space-between;margin-top:14px;font-size:12px;opacity:.88">' +
              '<span>' + Fmt.escapeHtml(bank.cardHolder || st.device.ownerName || 'Warga') + '</span>' +
              '<span>Tunai: ' + Fmt.formatCurrency(cashBal) + '</span>' +
            '</div>' +
          '</div>' +
          '<div class="bank-quick-row">' +
            '<button type="button" class="bank-action-btn" id="bank-copy-btn">' + Icons.copy(20) + '<span>Salin Rek</span></button>' +
            '<button type="button" class="bank-action-btn" id="bank-refresh-btn">' + Icons.download(20) + '<span>Segarkan</span></button>' +
            '<button type="button" class="bank-action-btn" id="bank-gps-btn">' + Icons.pin(20) + '<span>Balai Kota</span></button>' +
          '</div>' +
          '<div style="padding:2px 18px 8px;font-size:13px;font-weight:800;color:var(--text-muted);text-transform:uppercase;letter-spacing:.05em">Ringkasan Keuangan</div>' +
          '<div class="ios-card-group">' +
            '<div class="ios-row"><span class="ios-row-label">Saldo Bank</span><span class="ios-row-val" style="color:#4ade80;font-weight:700">' + Fmt.formatCurrency(bankBal) + '</span></div>' +
            '<div class="ios-row"><span class="ios-row-label">Uang Tunai</span><span class="ios-row-val" style="color:#fff;font-weight:700">' + Fmt.formatCurrency(cashBal) + '</span></div>' +
            '<div class="ios-row"><span class="ios-row-label">Nomor Rekening</span><span class="ios-row-val">' + Fmt.escapeHtml(acctNo) + '</span></div>' +
            '<div class="ios-row"><span class="ios-row-label">Status Instansi</span><span class="ios-row-val">' + Fmt.escapeHtml(cit.factionTag || 'Warga') + '</span></div>' +
          '</div>' +
          '<div style="padding:4px 18px 8px;font-size:13px;font-weight:800;color:var(--text-muted);text-transform:uppercase;letter-spacing:.05em">Status Dokumen Warga</div>' +
          '<div class="ios-card-group">' +
            docs.map(function (doc) {
              return '<div class="ios-row"><span class="ios-row-label">' + doc.label + '</span>' +
                '<span class="ios-row-val" style="color:' + (doc.ok ? '#34c759' : '#9ca3af') + ';font-weight:700">' + (doc.ok ? 'Aktif' : 'Belum Ada') + '</span></div>';
            }).join('') +
          '</div>' +
          '<div style="padding:8px 18px 20px;font-size:11.5px;color:var(--text-muted);line-height:1.4">Untuk setor, tarik tunai, atau transfer antar rekening, kunjungi ATM atau Bank Kota Impian terdekat (/atm).</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#bank-back').addEventListener('click', function () { NS.Router.home(); });
    container.querySelector('#bank-copy-btn').addEventListener('click', function () {
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(acctNo).catch(function () {});
      }
      NS.Toast('No. Rekening disalin: ' + acctNo);
    });
    var syncFn = function () {
      NS.Bridge.send('phone:bank:sync', {});
      NS.Toast('Menyegarkan saldo dari server...');
    };
    container.querySelector('#bank-refresh-btn').addEventListener('click', syncFn);
    container.querySelector('#bank-refresh-top').addEventListener('click', syncFn);
    container.querySelector('#bank-gps-btn').addEventListener('click', function () {
      NS.Bridge.send('phone:gps:setWaypoint', { code: 2, label: 'Balai Kota & Disnaker' });
      NS.Toast('GPS diarahkan ke Balai Kota & Disnaker');
    });
  }

  NS.BankingActions = { applyTransferResult: function () {}, receiveDeposit: function () {} };
  NS.Router.register('banking', { render: renderBanking });
})(window);
