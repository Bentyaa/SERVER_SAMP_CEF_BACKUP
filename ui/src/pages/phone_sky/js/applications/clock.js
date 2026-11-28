/* ==========================================================================
   Clock Application — World Clock, Alarms, Stopwatch & SVG Ring Timer
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var tab = 'world'; // 'world' | 'alarm' | 'stopwatch' | 'timer'
  var showAlarmModal = false;

  function renderWorld(s) {
    return '<div class="sky-card">' +
      (s.clock.worldClocks || []).map(function (c) {
        return '<div class="sky-list-row">' +
          '<div><div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(c.offset) + '</div><div style="font-size:17px;font-weight:600;">' + Sky.State.escapeHtml(c.city) + '</div></div>' +
          '<div class="tabular" style="font-size:28px;font-weight:300;">' + Sky.State.escapeHtml(c.time) + '</div>' +
        '</div>';
      }).join('') +
    '</div>';
  }

  function renderAlarms(s) {
    var list = s.clock.alarms || [];
    if (!list.length) {
      return '<div class="sky-empty-state"><div class="sky-empty-state__icon">' + Sky.Icons.ui('clock', 22) + '</div><h4>Belum ada alarm</h4><p>Tekan tombol + di kanan atas untuk menambah alarm.</p></div>';
    }
    return '<div class="sky-card">' + list.map(function (a) {
      return '<div class="sky-list-row">' +
        '<div>' +
          '<div class="tabular" style="font-size:28px;font-weight:300;line-height:1.1;opacity:' + (a.enabled ? '1' : '0.45') + ';">' + Sky.State.escapeHtml(a.time) + '</div>' +
          '<div style="font-size:12px;color:var(--sky-muted);">' + Sky.State.escapeHtml(a.label + ' • ' + a.repeat) + '</div>' +
        '</div>' +
        '<div style="display:flex;align-items:center;gap:10px;">' +
          '<button style="color:var(--sky-danger);" data-al-del="' + a.id + '">' + Sky.Icons.ui('trash', 15) + '</button>' +
          '<div class="sky-switch ' + (a.enabled ? 'is-on' : '') + '" data-al-tog="' + a.id + '"></div>' +
        '</div>' +
      '</div>';
    }).join('') + '</div>';
  }

  function renderStopwatch(s) {
    var sw = s.stopwatch;
    return (
      '<div style="text-align:center;padding:22px 0;">' +
        '<div class="tabular" id="sw-readout" style="font-size:56px;font-weight:200;letter-spacing:-1px;">' + Sky.State.formatDuration(sw.elapsed) + '</div>' +
      '</div>' +
      '<div style="display:flex;justify-content:space-around;margin-bottom:18px;">' +
        '<button class="sky-btn sky-btn--muted" style="width:110px;border-radius:999px;" data-sw="' + (sw.running ? 'lap' : 'reset') + '">' + (sw.running ? 'Lap' : 'Reset') + '</button>' +
        '<button class="sky-btn ' + (sw.running ? 'sky-btn--danger' : 'sky-btn--success') + '" style="width:110px;border-radius:999px;" data-sw="toggle">' + (sw.running ? 'Stop' : 'Start') + '</button>' +
      '</div>' +
      (sw.laps.length > 0
        ? '<div class="sky-card">' + sw.laps.map(function (l, i) {
            return '<div class="sky-list-row"><span>Lap ' + (sw.laps.length - i) + '</span><strong class="tabular">' + Sky.State.formatDuration(l) + '</strong></div>';
          }).join('') + '</div>'
        : '')
    );
  }

  function renderTimer(s) {
    var tm = s.timer;
    var pct = tm.total > 0 ? tm.remaining / tm.total : 0;
    var circ = 2 * Math.PI * 94;
    var offset = circ * (1 - pct);

    return (
      '<div class="timer-ring-wrap">' +
        '<svg width="212" height="212" viewBox="0 0 212 212" style="transform:rotate(-90deg);">' +
          '<circle cx="106" cy="106" r="94" fill="none" stroke="var(--sky-surface-variant)" stroke-width="8"/>' +
          '<circle id="timer-ring-circle" cx="106" cy="106" r="94" fill="none" stroke="#ff9f0a" stroke-width="8" stroke-linecap="round" stroke-dasharray="' + circ.toFixed(1) + '" stroke-dashoffset="' + offset.toFixed(1) + '"/>' +
        '</svg>' +
        '<div class="timer-ring-time" id="timer-readout">' + Sky.State.formatDuration(tm.remaining) + '</div>' +
      '</div>' +
      '<div style="display:flex;justify-content:center;gap:8px;margin-bottom:14px;">' +
        [60, 180, 300, 600].map(function (sec) {
          return '<button class="sky-btn sky-btn--muted" style="padding:7px 11px;font-size:12px;" data-tm-set="' + sec + '">' + (sec / 60) + 'm</button>';
        }).join('') +
      '</div>' +
      '<div style="display:flex;justify-content:space-around;">' +
        '<button class="sky-btn sky-btn--muted" style="width:110px;border-radius:999px;" data-tm="reset">Reset</button>' +
        '<button class="sky-btn ' + (tm.running ? 'sky-btn--danger' : 'sky-btn--success') + '" style="width:110px;border-radius:999px;" data-tm="toggle">' + (tm.running ? 'Pause' : 'Start') + '</button>' +
      '</div>'
    );
  }

  function render(container, params) {
    if (params && params.tab) {
      tab = params.tab;
      params.tab = null;
    }
    var s = Sky.State.get();
    var titles = { world: 'World Clock', alarm: 'Alarms', stopwatch: 'Stopwatch', timer: 'Timer' };
    var body = tab === 'world' ? renderWorld(s)
      : (tab === 'alarm' ? renderAlarms(s)
      : (tab === 'stopwatch' ? renderStopwatch(s) : renderTimer(s)));

    var alarmModal = !showAlarmModal ? '' : (
      '<div class="sky-sheet-backdrop" data-cl-close="1">' +
        '<div class="sky-sheet" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header"><span class="sky-sheet__title">Add Alarm</span><button class="app-icon-btn" data-cl-close="1">' + Sky.Icons.ui('close', 16) + '</button></div>' +
          '<input class="sky-input" id="al-time" type="time" value="08:00" />' +
          '<input class="sky-input" id="al-label" placeholder="Label alarm (mis. Shift Pagi)" />' +
          '<button class="sky-btn sky-btn--primary sky-btn--full" data-al-save="1">Simpan Alarm</button>' +
        '</div>' +
      '</div>'
    );

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">' + titles[tab] + '</h1>' +
          (tab === 'alarm' ? '<button class="app-icon-btn" data-al-new="1">' + Sky.Icons.ui('plus', 18) + '</button>' : '') +
        '</div>' +
        '<div class="app-content scroll-y">' + body + '</div>' +
        '<nav class="app-tabbar">' +
          ['world', 'alarm', 'stopwatch', 'timer'].map(function (t) {
            return '<button class="app-tab ' + (tab === t ? 'is-active' : '') + '" data-cltab="' + t + '" style="text-transform:capitalize;">' + Sky.Icons.ui('clock', 17) + '<span>' + t + '</span></button>';
          }).join('') +
        '</nav>' +
        alarmModal +
      '</div>';

    container.onclick = function (e) {
      if (e.target.closest('[data-cl-close]')) { showAlarmModal = false; render(container); return; }
      var tBtn = e.target.closest('[data-cltab]');
      if (tBtn) { tab = tBtn.getAttribute('data-cltab'); render(container); return; }

      if (e.target.closest('[data-al-new]')) { showAlarmModal = true; render(container); return; }
      if (e.target.closest('[data-al-save]')) {
        var time = container.querySelector('#al-time').value || '08:00';
        var label = (container.querySelector('#al-label').value || '').trim() || 'Alarm';
        Sky.State.mutate(function (st) {
          st.clock.alarms.push({ id: 'al-' + Date.now(), time: time, label: label, enabled: true, repeat: 'Daily' });
        }, 'clock', true);
        showAlarmModal = false;
        render(container);
        return;
      }
      var alTog = e.target.closest('[data-al-tog]');
      if (alTog) {
        var id = alTog.getAttribute('data-al-tog');
        Sky.State.mutate(function (st) {
          var a = st.clock.alarms.find(function (x) { return x.id === id; });
          if (a) a.enabled = !a.enabled;
        }, 'clock', true);
        render(container);
        return;
      }
      var alDel = e.target.closest('[data-al-del]');
      if (alDel) {
        var did = alDel.getAttribute('data-al-del');
        Sky.State.mutate(function (st) {
          st.clock.alarms = st.clock.alarms.filter(function (x) { return x.id !== did; });
        }, 'clock', true);
        render(container);
        return;
      }

      var swBtn = e.target.closest('[data-sw]');
      if (swBtn) {
        var sa = swBtn.getAttribute('data-sw');
        Sky.State.mutate(function (st) {
          if (sa === 'toggle') st.stopwatch.running = !st.stopwatch.running;
          else if (sa === 'lap') st.stopwatch.laps.unshift(st.stopwatch.elapsed);
          else if (sa === 'reset') { st.stopwatch.elapsed = 0; st.stopwatch.laps = []; }
        }, 'clock');
        render(container);
        return;
      }

      var tmSet = e.target.closest('[data-tm-set]');
      if (tmSet) {
        var sec = Number(tmSet.getAttribute('data-tm-set'));
        Sky.State.mutate(function (st) {
          st.timer.total = sec;
          st.timer.remaining = sec;
          st.timer.running = false;
        }, 'clock');
        render(container);
        return;
      }

      var tmBtn = e.target.closest('[data-tm]');
      if (tmBtn) {
        var ta = tmBtn.getAttribute('data-tm');
        Sky.State.mutate(function (st) {
          if (ta === 'toggle') {
            if (st.timer.remaining <= 0) st.timer.remaining = st.timer.total || 60;
            st.timer.running = !st.timer.running;
          } else if (ta === 'reset') {
            st.timer.running = false;
            st.timer.remaining = st.timer.total;
          }
        }, 'clock');
        render(container);
      }
    };
  }

  Sky.Router.register('clock', {
    render: render,
    onTick: function () {
      var s = Sky.State.get();
      var swEl = document.getElementById('sw-readout');
      if (swEl) swEl.textContent = Sky.State.formatDuration(s.stopwatch.elapsed);
      var tmEl = document.getElementById('timer-readout');
      var ring = document.getElementById('timer-ring-circle');
      if (tmEl) tmEl.textContent = Sky.State.formatDuration(s.timer.remaining);
      if (ring && s.timer.total > 0) {
        var circ = 2 * Math.PI * 94;
        ring.setAttribute('stroke-dashoffset', (circ * (1 - (s.timer.remaining / s.timer.total))).toFixed(1));
      }
    }
  });
})(window);
