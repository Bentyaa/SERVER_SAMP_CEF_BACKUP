/* ==========================================================================
   Radio Console Application — MHz Frequency, Members, History & Callsign
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var errorMsg = '';
  var connecting = false;
  var connectTimeout = null;

  Sky.Bridge.on('phone:radio:sync', function (res) {
    connecting = false;
    if (connectTimeout) { global.clearTimeout(connectTimeout); connectTimeout = null; }
    if (!res) return;
    if (res.ok === false) {
      errorMsg = res.error || 'Gagal menghubungkan ke frekuensi radio.';
      if (Sky.Audio) Sky.Audio.error();
    } else {
      errorMsg = '';
      Sky.State.mutate(function (st) {
        st.radio.connected = Boolean(res.connected);
        if (res.frequency) {
          st.radio.frequency = String(res.frequency);
          if (st.radio.history.indexOf(st.radio.frequency) === -1) {
            st.radio.history.unshift(st.radio.frequency);
            if (st.radio.history.length > 6) st.radio.history.pop();
          }
        }
        if (Array.isArray(res.members)) st.radio.members = res.members;
      }, 'radio');
    }
    if (Sky.State.get().activeApp && Sky.State.get().activeApp.id === 'radio') {
      Sky.Router.rerender();
    }
  });

  function render(container) {
    var s = Sky.State.get();
    var r = s.radio;

    container.innerHTML =
      '<div class="app-shell" style="background:#0c0f15;color:#fff;">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">Radio</h1>' +
          '<span style="font-size:11px;font-weight:700;padding:4px 10px;border-radius:999px;background:' + (r.connected ? 'rgba(48,209,88,0.2);color:#30d158' : 'rgba(255,255,255,0.1);color:rgba(255,255,255,0.65)') + ';">' +
            (r.connected ? 'CONNECTED' : 'STANDBY') +
          '</span>' +
        '</div>' +

        '<div class="app-content scroll-y">' +
          '<div class="radio-freq-display">' +
            '<div style="font-size:11px;opacity:0.65;letter-spacing:0.8px;">PRIMARY FREQUENCY</div>' +
            '<div class="radio-freq-val ' + (r.connected ? '' : 'is-disconnected') + '">' + Sky.State.escapeHtml(r.frequency) + ' <span style="font-size:16px;opacity:0.7;">MHz</span></div>' +
            '<div style="font-size:11.5px;opacity:0.7;margin-top:4px;">Callsign: <strong>' + Sky.State.escapeHtml(r.callsign) + '</strong> • ' + Sky.State.escapeHtml(r.badge) + '</div>' +
          '</div>' +

          (errorMsg ? '<div class="sky-inline-error" style="margin-bottom:10px;">' + Sky.Icons.ui('alert', 15) + ' ' + Sky.State.escapeHtml(errorMsg) + '</div>' : '') +

          '<div class="sky-card" style="padding:12px;margin-bottom:12px;display:flex;flex-direction:column;gap:10px;">' +
            '<div style="display:flex;gap:8px;">' +
              '<input class="sky-input tabular" id="rad-freq" value="' + Sky.State.escapeHtml(r.frequency) + '" placeholder="0.1 - 999.9 MHz" />' +
              '<button class="sky-btn ' + (r.connected ? 'sky-btn--danger' : 'sky-btn--success') + '" style="flex-shrink:0;" data-rad="connect" ' + (connecting ? 'disabled' : '') + '>' +
                (connecting ? '<span class="sky-spinner"></span>' : (r.connected ? 'Disconnect' : 'Connect')) +
              '</button>' +
            '</div>' +
            '<div style="display:flex;justify-content:space-between;align-items:center;font-size:12px;">' +
              '<span>Volume Radio (<strong class="tabular" id="rad-vol-val">' + r.volume + '%</strong>)</span>' +
              '<button class="springboard-pill-btn" data-rad="speaker">Speaker: ' + (r.speaker ? 'ON' : 'OFF') + '</button>' +
            '</div>' +
            '<input type="range" id="rad-vol" min="0" max="100" value="' + r.volume + '" />' +
          '</div>' +

          '<div style="font-size:11px;font-weight:700;opacity:0.65;margin:0 4px 6px;">FREKUENSI TERAKHIR</div>' +
          '<div style="display:flex;gap:6px;flex-wrap:wrap;margin-bottom:14px;">' +
            (r.history || []).map(function (f) {
              return '<button class="springboard-pill-btn" data-rad-pick="' + Sky.State.escapeHtml(f) + '">' + Sky.State.escapeHtml(f) + ' MHz</button>';
            }).join('') +
          '</div>' +

          '<div style="font-size:11px;font-weight:700;opacity:0.65;margin:0 4px 6px;">ANGGOTA KANAL (' + (r.connected ? r.members.length : 0) + ')</div>' +
          (!r.connected
            ? '<div class="sky-empty-state" style="padding:20px;"><p>Hubungkan ke frekuensi untuk melihat anggota aktif.</p></div>'
            : '<div class="sky-card">' + r.members.map(function (m) {
                return '<div class="sky-list-row">' +
                  '<div><strong>' + Sky.State.escapeHtml(m.name) + '</strong><div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(m.callsign) + '</div></div>' +
                  '<span style="font-size:11px;font-weight:700;color:' + (m.talking ? '#30d158' : 'var(--sky-muted)') + ';">' + (m.talking ? '● Talking' : 'Idle') + '</span>' +
                '</div>';
              }).join('') + '</div>') +
        '</div>' +
      '</div>';

    var volInp = container.querySelector('#rad-vol');
    if (volInp) {
      volInp.addEventListener('input', function (e) {
        var v = Number(e.target.value);
        var lbl = container.querySelector('#rad-vol-val');
        if (lbl) lbl.textContent = v + '%';
        Sky.State.get().radio.volume = v;
        Sky.Bridge.emit('phone:radio:volume', v);
      });
    }

    container.onclick = function (e) {
      var pick = e.target.closest('[data-rad-pick]');
      if (pick) {
        var inp = container.querySelector('#rad-freq');
        if (inp) inp.value = pick.getAttribute('data-rad-pick');
        return;
      }
      var act = e.target.closest('[data-rad]');
      if (!act) return;
      var a = act.getAttribute('data-rad');
      if (a === 'speaker') {
        Sky.State.mutate(function (st) { st.radio.speaker = !st.radio.speaker; }, 'radio');
        render(container);
      } else if (a === 'connect') {
        if (r.connected) {
          Sky.State.mutate(function (st) { st.radio.connected = false; }, 'radio');
          Sky.Bridge.emit('phone:radio:disconnect', 'primary');
          render(container);
        } else {
          var freq = (container.querySelector('#rad-freq').value || '').trim();
          connecting = true;
          errorMsg = '';
          render(container);
          if (connectTimeout) global.clearTimeout(connectTimeout);
          connectTimeout = global.setTimeout(function () {
            if (!connecting) return;
            connecting = false;
            errorMsg = 'Timeout koneksi radio. Pastikan server merespons phone:radio:sync.';
            if (Sky.State.get().activeApp && Sky.State.get().activeApp.id === 'radio') Sky.Router.rerender();
          }, 6000);
          Sky.Bridge.emit('phone:radio:connect', { frequency: freq, slot: 'primary', callsign: r.callsign });
        }
      }
    };
  }

  Sky.Router.register('radio', { render: render });
})(window);
