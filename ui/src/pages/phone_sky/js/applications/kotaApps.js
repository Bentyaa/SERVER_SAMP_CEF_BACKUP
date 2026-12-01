/* ==========================================================================
   Sky Series Harmonized Kota Impian Apps:
   - Kicau & Iklan (`social`): Real DB Kicau Kota (twit gratis) & Iklan Baris (ad $100)
   - Layanan Kota (`services`): Real Dispatch 911 (SAPD & EMS), Gojek Kota, Taksi Trans
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var socialTab = 'twit';
  var socialDraft = '';
  var svcNote = '';

  function renderSocial(container) {
    var s = Sky.State.get();
    var cit = s.citizen || {};
    var adPrice = Number(cit.adPrice) || 100;
    var posts = (s.social && s.social[socialTab]) || [];

    var listHtml = posts.length
      ? '<div class="sky-card">' + posts.map(function (p) {
          return '<div class="sky-list-row" style="flex-direction:column;align-items:stretch;gap:5px;">' +
            '<div style="display:flex;justify-content:space-between;align-items:center;">' +
              '<strong>' + Sky.State.escapeHtml(p.author || 'Warga') + '</strong>' +
              '<span style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(p.ts || '') + '</span>' +
            '</div>' +
            '<div style="font-size:13px;line-height:1.38;word-break:break-word;">' + Sky.State.escapeHtml(p.content || '') + '</div>' +
            '<div style="display:flex;justify-content:space-between;align-items:center;">' +
              '<span style="font-size:11px;color:#38bdf8;font-weight:700;">' + Sky.State.escapeHtml(p.number || '') + '</span>' +
              (p.number ? '<button class="sky-btn sky-btn--primary" style="padding:4px 10px;font-size:11px;" data-sky-dial="' + Sky.State.escapeHtml(p.number) + '">Hubungi</button>' : '') +
            '</div>' +
          '</div>';
        }).join('') + '</div>'
      : '<div class="sky-empty-state"><p>Belum ada ' + (socialTab === 'ad' ? 'iklan baris' : 'kicauan warga') + ' saat ini.</p></div>';

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title" style="font-size:24px;">Kicau &amp; Iklan</h1>' +
          '<button class="app-icon-btn" data-soc-refresh="1" title="Muat Ulang">' + Sky.Icons.ui('refresh', 16) + '</button>' +
        '</div>' +
        '<div class="app-content scroll-y">' +
          '<div class="sky-segment" style="margin-bottom:10px;">' +
            '<button class="sky-segment__btn ' + (socialTab === 'twit' ? 'is-active' : '') + '" data-soc-tab="twit">Kicau (Gratis)</button>' +
            '<button class="sky-segment__btn ' + (socialTab === 'ad' ? 'is-active' : '') + '" data-soc-tab="ad">Iklan ($' + adPrice + ')</button>' +
          '</div>' +
          '<div class="sky-card" style="padding:10px;margin-bottom:12px;display:flex;flex-direction:column;gap:8px;">' +
            '<textarea class="sky-input" id="sky-soc-input" rows="2" maxlength="140" placeholder="' + (socialTab === 'ad' ? 'Tulis iklan baris (min 5 kar, biaya $' + adPrice + ' tunai)...' : 'Tulis kicauan untuk warga Kota Impian (min 5 kar)...') + '">' + Sky.State.escapeHtml(socialDraft) + '</textarea>' +
            '<button class="sky-btn sky-btn--primary sky-btn--full" data-soc-send="1">' + (socialTab === 'ad' ? 'Tayangkan Iklan ($' + adPrice + ')' : 'Kirim Kicauan Kota') + '</button>' +
          '</div>' +
          listHtml +
        '</div>' +
      '</div>';

    var inp = container.querySelector('#sky-soc-input');
    if (inp) {
      inp.addEventListener('input', function () { socialDraft = inp.value; });
    }

    container.onclick = function (e) {
      var tabBtn = e.target.closest('[data-soc-tab]');
      if (tabBtn) {
        socialTab = tabBtn.getAttribute('data-soc-tab') === 'ad' ? 'ad' : 'twit';
        Sky.Bridge.emit('phone:posts:req', { postType: socialTab });
        renderSocial(container);
        return;
      }
      if (e.target.closest('[data-soc-refresh]')) {
        Sky.Bridge.emit('phone:posts:req', { postType: socialTab });
        return;
      }
      if (e.target.closest('[data-soc-send]')) {
        var txt = (inp ? inp.value : '').trim();
        if (txt.length < 5) {
          if (Sky.Notifications) Sky.Notifications.push({ appId: 'social', title: 'Kicau & Iklan', body: 'Isi kiriman minimal 5 karakter.' });
          return;
        }
        Sky.Bridge.emit('phone:posts:create', { postType: socialTab, content: txt });
        socialDraft = '';
        if (inp) inp.value = '';
        return;
      }
      var dialBtn = e.target.closest('[data-sky-dial]');
      if (dialBtn) {
        Sky.Bridge.emit('phone:call:start', { number: dialBtn.getAttribute('data-sky-dial') });
      }
    };
  }

  function renderServices(container) {
    var svcs = [
      { id: '911', name: 'Darurat 911 (SAPD & EMS)', desc: 'Panggil Polisi & Ambulans darurat ke lokasi', color: '#ff453a' },
      { id: 'gojek', name: 'Gojek Kota Impian', desc: 'Pesan ojek online ke driver ON DUTY', color: '#30d158' },
      { id: 'taksi', name: 'Taksi Trans Kota', desc: 'Pesan armada taksi resmi Kota Impian', color: '#ff9f0a' }
    ];

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title" style="font-size:24px;">Layanan Kota</h1>' +
        '</div>' +
        '<div class="app-content scroll-y">' +
          '<div class="settings-group-label">Catatan Lokasi / Keluhan</div>' +
          '<input class="sky-input" id="sky-svc-note" maxlength="90" value="' + Sky.State.escapeHtml(svcNote) + '" placeholder="Mis. Jemput di Bandara / butuh pertolongan..." style="margin-bottom:12px;" />' +
          '<div class="sky-card">' +
            svcs.map(function (svc) {
              return '<div class="sky-list-row" style="gap:10px;">' +
                '<div style="width:36px;height:36px;border-radius:10px;background:' + svc.color + ';color:#fff;display:flex;align-items:center;justify-content:center;flex-shrink:0;">' + Sky.Icons.ui('phone', 17) + '</div>' +
                '<div style="flex:1;min-width:0;">' +
                  '<div style="font-weight:700;font-size:13.5px;">' + svc.name + '</div>' +
                  '<div style="font-size:11px;color:var(--sky-muted);">' + svc.desc + '</div>' +
                '</div>' +
                '<button class="sky-btn" style="background:' + svc.color + ';color:#fff;padding:7px 11px;font-size:11.5px;" data-sky-svc="' + svc.id + '">Panggil</button>' +
              '</div>';
            }).join('') +
          '</div>' +
        '</div>' +
      '</div>';

    var noteInp = container.querySelector('#sky-svc-note');
    if (noteInp) {
      noteInp.addEventListener('input', function () { svcNote = noteInp.value; });
    }
    container.onclick = function (e) {
      var btn = e.target.closest('[data-sky-svc]');
      if (!btn) return;
      var svcId = btn.getAttribute('data-sky-svc');
      var note = (noteInp ? noteInp.value : '').trim() || 'Butuh bantuan di lokasi saya';
      Sky.Bridge.emit('phone:service_call', { service: svcId, note: note });
      if (Sky.Audio) Sky.Audio.tap();
    };
  }

  Sky.Router.register('social', {
    title: 'Kicau & Iklan',
    accent: '#38bdf8',
    render: renderSocial
  });

  Sky.Router.register('services', {
    title: 'Layanan Kota',
    accent: '#ff453a',
    render: renderServices
  });
})(window);
