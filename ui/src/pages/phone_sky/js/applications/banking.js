/* ==========================================================================
   Sky M-Banking Application — Signature Teal-Navy Aurora UI (Live Kota Impian)
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function render(container) {
    var s = Sky.State.get();
    var bk = s.banking || {};
    var cit = s.citizen || {};
    var acctNo = bk.accountNumber || bk.iban || '10000000';
    var docs = [
      { label: 'KTP Kota Impian', ok: Boolean(cit.ktp) },
      { label: 'SIM Kendaraan', ok: Boolean(cit.sim) },
      { label: 'Kartu Kesehatan BPJS', ok: Boolean(cit.bpjs) },
      { label: 'Lisensi Berburu', ok: Boolean(cit.hunt) }
    ];

    container.innerHTML =
      '<div class="app-shell app-shell--banking">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">M-Banking</h1>' +
          '<button class="app-icon-btn" style="background:rgba(255,255,255,0.12);color:#64d2ff;" data-bk-refresh="1" title="Segarkan Saldo">' + Sky.Icons.ui('refresh', 16) + '</button>' +
        '</div>' +
        '<div class="app-content scroll-y">' +
          '<div class="bank-hero-card">' +
            '<div style="display:flex;justify-content:space-between;align-items:center;">' +
              '<span style="font-size:11px;text-transform:uppercase;letter-spacing:0.6px;color:#64d2ff;font-weight:700;">Bank Kota Impian • Sky</span>' +
              '<span class="tabular" style="font-size:11px;opacity:0.8;">Rek: ' + Sky.State.escapeHtml(acctNo) + '</span>' +
            '</div>' +
            '<div class="bank-balance">' + Sky.State.formatMoney(bk.balance || 0) + '</div>' +
            '<div style="display:flex;justify-content:space-between;align-items:center;">' +
              '<div><div style="font-size:10px;opacity:0.68;">UANG TUNAI</div><strong class="tabular" style="font-size:14px;">' + Sky.State.formatMoney(bk.cash || 0) + '</strong></div>' +
              '<button class="sky-btn sky-btn--primary" style="padding:7px 14px;border-radius:999px;font-size:12px;" data-bk-copy="1">Salin Rek</button>' +
            '</div>' +
          '</div>' +

          '<div class="settings-group-label" style="color:rgba(255,255,255,0.7);">Ringkasan Rekening</div>' +
          '<div class="sky-card" style="margin-bottom:12px;">' +
            '<div class="sky-list-row"><span style="opacity:.7;">Pemilik</span><strong>' + Sky.State.escapeHtml(bk.owner || s.device.ownerName) + '</strong></div>' +
            '<div class="sky-list-row"><span style="opacity:.7;">No. Rekening</span><strong class="tabular">' + Sky.State.escapeHtml(acctNo) + '</strong></div>' +
            '<div class="sky-list-row"><span style="opacity:.7;">Instansi</span><strong>' + Sky.State.escapeHtml(cit.factionTag || 'Warga') + '</strong></div>' +
          '</div>' +

          '<div class="settings-group-label" style="color:rgba(255,255,255,0.7);">Status Dokumen Warga</div>' +
          '<div class="sky-card" style="margin-bottom:12px;">' +
            docs.map(function (doc) {
              return '<div class="sky-list-row"><span>' + doc.label + '</span><strong style="color:' + (doc.ok ? '#30d158' : 'rgba(255,255,255,0.5)') + ';">' + (doc.ok ? 'Aktif' : 'Belum Ada') + '</strong></div>';
            }).join('') +
          '</div>' +

          '<div style="font-size:11.5px;color:rgba(255,255,255,0.65);line-height:1.4;padding:0 4px 16px;">Untuk setor, tarik, atau transfer rekening, gunakan ATM atau Bank Kota Impian terdekat (/atm).</div>' +
        '</div>' +
      '</div>';

    container.onclick = function (e) {
      if (e.target.closest('[data-bk-refresh]')) {
        Sky.Bridge.emit('phone:bank:refresh', '');
        if (Sky.Notifications) Sky.Notifications.push({ appId: 'banking', title: 'M-Banking', body: 'Menyegarkan data saldo dari server...' });
        return;
      }
      if (e.target.closest('[data-bk-copy]')) {
        if (navigator.clipboard && navigator.clipboard.writeText) {
          navigator.clipboard.writeText(acctNo).catch(function () {});
        }
        if (Sky.Notifications) Sky.Notifications.push({ appId: 'banking', title: 'Rekening Disalin', body: 'No. Rekening: ' + acctNo });
      }
    };
  }

  Sky.Router.register('banking', {
    title: 'M-Banking',
    accent: '#64d2ff',
    render: render
  });
})(window);
