/**
 * Kota Impian Harmonized Apps for iPhone 14 Pro Max Default:
 * - Kicau & Iklan (`social`): Real DB Kicau Kota (twit gratis) & Iklan Baris (ad $100)
 * - Layanan Kota (`services`): Real Dispatch 911 (SAPD & EMS), Gojek Kota, Taksi Trans
 * - Weather & Music Controller (untuk Widget & Control Center)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var socialTab = 'twit'; // 'twit' | 'ad'
  var socialDraft = '';
  var svcNote = '';

  NS.MusicController = {
    handle: function (action) {
      var m = NS.State.get().music;
      if (!m || !m.tracks || !m.tracks.length) return;
      if (action === 'toggle') {
        m.playing = !m.playing;
        NS.State.patch({ diMode: m.playing ? 'music-compact' : 'idle' }, 'music');
      } else if (action === 'next') {
        m.trackIndex = (m.trackIndex + 1) % m.tracks.length;
        m.playing = true;
        NS.State.notify('music');
      } else if (action === 'prev') {
        m.trackIndex = (m.trackIndex - 1 + m.tracks.length) % m.tracks.length;
        m.playing = true;
        NS.State.notify('music');
      }
    }
  };

  // 1. Kicau Kota & Iklan Baris (Real DB `phone_posts`)
  NS.Router.register('social', {
    render: function (container) {
      var st = NS.State.get();
      var Fmt = NS.Format;
      var Icons = NS.Icons;
      var adPrice = (st.citizen && st.citizen.adPrice) || 100;
      var list = (st.social && st.social[socialTab]) || [];

      var postsHtml = list.length ? list.map(function (p) {
        return (
          '<div class="ios-row" style="flex-direction:column;align-items:stretch;gap:5px;padding:12px 14px">' +
            '<div style="display:flex;justify-content:space-between;align-items:center;gap:6px">' +
              '<strong style="font-size:13.5px;color:#fff">' + Fmt.escapeHtml(p.author || 'Warga') + '</strong>' +
              '<span style="font-size:11px;color:var(--text-muted)">' + Fmt.escapeHtml(p.ts || '') + '</span>' +
            '</div>' +
            '<div style="font-size:13px;color:rgba(255,255,255,0.9);line-height:1.38;word-break:break-word">' + Fmt.escapeHtml(p.content || '') + '</div>' +
            '<div style="display:flex;justify-content:space-between;align-items:center;margin-top:2px">' +
              '<span style="font-size:11px;color:var(--accent-blue);font-weight:700">' + Fmt.escapeHtml(p.number || '') + '</span>' +
              (p.number ? '<button type="button" data-call-author="' + Fmt.escapeHtml(p.number) + '" style="padding:3px 9px;border-radius:8px;background:rgba(52,199,89,0.2);color:#34c759;font-size:11px;font-weight:700">Hubungi</button>' : '') +
            '</div>' +
          '</div>'
        );
      }).join('') : '<div class="app-empty-state" style="padding:28px 18px"><p>Belum ada ' + (socialTab === 'ad' ? 'iklan baris' : 'kicauan warga') + ' saat ini.</p></div>';

      container.innerHTML =
        '<section class="app-screen anim-app-open">' +
          '<div class="ios-nav">' +
            '<button type="button" class="ios-nav-btn" id="soc-back">' + Icons.chevronLeft(18) + ' Home</button>' +
            '<span class="ios-nav-title">Kicau &amp; Iklan</span>' +
            '<button type="button" class="ios-nav-btn" id="soc-refresh">Muat</button>' +
          '</div>' +
          '<div style="display:flex;gap:8px;padding:6px 14px 10px">' +
            '<button type="button" data-soc-tab="twit" style="flex:1;padding:8px;border-radius:10px;font-size:12.5px;font-weight:700;background:' + (socialTab === 'twit' ? 'var(--accent-blue-vivid)' : 'var(--surface-card)') + ';color:#fff">Kicau Kota (Gratis)</button>' +
            '<button type="button" data-soc-tab="ad" style="flex:1;padding:8px;border-radius:10px;font-size:12.5px;font-weight:700;background:' + (socialTab === 'ad' ? '#d97706' : 'var(--surface-card)') + ';color:#fff">Iklan Baris ($' + adPrice + ')</button>' +
          '</div>' +
          '<div style="padding:0 14px 10px;display:flex;flex-direction:column;gap:8px">' +
            '<textarea id="soc-input" maxlength="140" rows="2" placeholder="' + (socialTab === 'ad' ? 'Tulis iklan jual/beli (min 5 kar, biaya $' + adPrice + ' tunai)...' : 'Bagikan kabar terbaru di Kota Impian (min 5 kar)...') + '" style="width:100%;padding:10px 12px;border-radius:12px;background:rgba(255,255,255,0.08);border:1px solid rgba(255,255,255,0.12);color:#fff;font-size:13px;resize:none">' + Fmt.escapeHtml(socialDraft) + '</textarea>' +
            '<button type="button" id="soc-send" class="primary-cta" style="padding:10px;font-size:13px">' + (socialTab === 'ad' ? 'Tayangkan Iklan ($' + adPrice + ')' : 'Kirim Kicauan Kota') + '</button>' +
          '</div>' +
          '<div class="scroll-y" style="flex:1"><div class="ios-card-group">' + postsHtml + '</div></div>' +
        '</section>';

      container.querySelector('#soc-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelector('#soc-refresh').addEventListener('click', function () {
        NS.Bridge.send('phone:posts:req', { postType: socialTab });
        NS.Toast('Memuat kiriman terbaru...');
      });
      container.querySelectorAll('[data-soc-tab]').forEach(function (btn) {
        btn.addEventListener('click', function () {
          socialTab = btn.getAttribute('data-soc-tab') === 'ad' ? 'ad' : 'twit';
          NS.Bridge.send('phone:posts:req', { postType: socialTab });
          NS.Router.refresh();
        });
      });
      var inp = container.querySelector('#soc-input');
      inp.addEventListener('input', function () { socialDraft = inp.value; });
      container.querySelector('#soc-send').addEventListener('click', function () {
        var txt = inp.value.trim();
        if (txt.length < 5) {
          NS.Toast('Isi kiriman minimal 5 karakter.');
          return;
        }
        NS.Bridge.send('phone:posts:create', { postType: socialTab, content: txt });
        socialDraft = '';
        inp.value = '';
      });
      container.querySelectorAll('[data-call-author]').forEach(function (btn) {
        btn.addEventListener('click', function () {
          var num = btn.getAttribute('data-call-author');
          NS.Bridge.send('phone:call:start', { number: num });
        });
      });
    }
  });

  // 2. Layanan Kota (Real Dispatch: 911 SAPD/EMS, Gojek Kota, Taksi Trans)
  NS.Router.register('services', {
    render: function (container) {
      var Fmt = NS.Format;
      var Icons = NS.Icons;
      var svcs = [
        { id: '911', name: 'Darurat 911 (SAPD & EMS)', desc: 'Kirim sinyal darurat polisi & ambulans ke lokasi Anda', color: '#ef4444' },
        { id: 'gojek', name: 'Gojek Kota Impian', desc: 'Pesan ojek cepat ke driver Gojek yang sedang ON DUTY', color: '#22c55e' },
        { id: 'taksi', name: 'Taksi Trans Kota', desc: 'Pesan armada taksi resmi Kota Impian', color: '#f59e0b' }
      ];

      container.innerHTML =
        '<section class="app-screen anim-app-open">' +
          '<div class="ios-nav">' +
            '<button type="button" class="ios-nav-btn" id="svc-back">' + Icons.chevronLeft(18) + ' Home</button>' +
            '<span class="ios-nav-title">Layanan Kota</span>' +
            '<span></span>' +
          '</div>' +
          '<div class="scroll-y" style="flex:1;padding:6px 0 20px">' +
            '<div style="padding:0 14px 12px">' +
              '<label style="display:block;font-size:11.5px;font-weight:700;color:var(--text-muted);margin-bottom:6px;text-transform:uppercase">Catatan Lokasi / Keluhan</label>' +
              '<input id="svc-note" maxlength="90" value="' + Fmt.escapeHtml(svcNote) + '" placeholder="Mis. Butuh jemput di Bandara / kecelakaan..." style="width:100%;padding:11px 12px;border-radius:12px;background:rgba(255,255,255,0.08);border:1px solid rgba(255,255,255,0.12);color:#fff;font-size:13px">' +
            '</div>' +
            '<div class="ios-card-group">' +
              svcs.map(function (s) {
                return (
                  '<div class="ios-row" style="gap:12px;padding:12px 14px">' +
                    '<span class="settings-icon-badge" style="background:' + s.color + ';flex-shrink:0">' + Icons.phone(16) + '</span>' +
                    '<div style="flex:1;min-width:0">' +
                      '<div style="font-size:14px;font-weight:700;color:#fff">' + s.name + '</div>' +
                      '<div style="font-size:11.5px;color:var(--text-muted);margin-top:2px">' + s.desc + '</div>' +
                    '</div>' +
                    '<button type="button" data-call-svc="' + s.id + '" style="padding:7px 12px;border-radius:10px;background:' + s.color + ';color:#fff;font-size:12px;font-weight:800;flex-shrink:0">Panggil</button>' +
                  '</div>'
                );
              }).join('') +
            '</div>' +
          '</div>' +
        '</section>';

      container.querySelector('#svc-back').addEventListener('click', function () { NS.Router.home(); });
      var noteInp = container.querySelector('#svc-note');
      noteInp.addEventListener('input', function () { svcNote = noteInp.value; });
      container.querySelectorAll('[data-call-svc]').forEach(function (btn) {
        btn.addEventListener('click', function () {
          var svcId = btn.getAttribute('data-call-svc');
          var note = (noteInp.value || '').trim() || 'Butuh bantuan di lokasi saya';
          NS.Bridge.send('phone:service_call', { service: svcId, note: note });
          NS.Toast('Mengirim panggilan ' + svcId.toUpperCase() + '...');
        });
      });
    }
  });

  // Weather Detail (untuk widget cuaca Home Screen)
  NS.Router.register('weather', {
    render: function (container) {
      var w = NS.State.get().weather || {};
      var Fmt = NS.Format;
      container.innerHTML =
        '<section class="app-screen anim-app-open" style="background:var(--grad-weather)">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" style="color:#fff" id="wx-back">' + NS.Icons.chevronLeft(18) + ' Home</button><span></span><span></span></div>' +
          '<div style="text-align:center;padding:24px 18px">' +
            '<div style="font-size:28px;font-weight:700">' + Fmt.escapeHtml(w.city || 'Kota Impian') + '</div>' +
            '<div style="font-size:86px;font-weight:200;line-height:1.05">' + (w.temp || 27) + '°</div>' +
            '<div style="font-size:18px;font-weight:600">' + Fmt.escapeHtml(w.condition || 'Cerah') + '</div>' +
          '</div>' +
        '</section>';
      container.querySelector('#wx-back').addEventListener('click', function () { NS.Router.home(); });
    }
  });
})(window);
