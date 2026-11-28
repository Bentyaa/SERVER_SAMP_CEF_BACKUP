/* ==========================================================================
   Lock Screen & 4-Digit Passcode Gate
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var enteredCode = '';

  function renderPasscode(el, state) {
    var dots = '';
    for (var i = 0; i < 4; i++) {
      dots += '<div class="passcode-dot ' + (i < enteredCode.length ? 'is-filled' : '') + '"></div>';
    }
    var keys = ['1', '2', '3', '4', '5', '6', '7', '8', '9', 'Cancel', '0', 'Del'];
    var padHtml = keys.map(function (k) {
      if (k === 'Cancel' || k === 'Del') {
        return '<button class="passcode-key" style="background:transparent;font-size:14px;font-weight:600;" data-pin="' + k + '">' + k + '</button>';
      }
      return '<button class="passcode-key" data-pin="' + k + '">' + k + '</button>';
    }).join('');

    el.innerHTML =
      '<div class="passcode-screen" id="passcode-screen">' +
        '<div style="text-align:center;">' +
          '<div style="margin-bottom:6px;opacity:0.85;">' + Sky.Icons.ui('lock', 22) + '</div>' +
          '<div style="font-size:16px;font-weight:600;">Enter Passcode</div>' +
          '<div style="font-size:11px;opacity:0.6;margin-top:2px;">Default: ' + Sky.State.escapeHtml(state.settings.passcode) + '</div>' +
        '</div>' +
        '<div class="passcode-dots" id="passcode-dots">' + dots + '</div>' +
        '<div class="passcode-pad">' + padHtml + '</div>' +
      '</div>';
  }

  function render() {
    var el = document.getElementById('lock-screen');
    if (!el || !Sky.State || !Sky.State.get()) return;
    var s = Sky.State.get();

    el.classList.toggle('is-unlocked', !s.locked);
    if (!s.locked) {
      enteredCode = '';
      return;
    }

    if (s.passcodePrompt) {
      renderPasscode(el, s);
      return;
    }

    var notifs = s.notifications || [];
    var notifHtml = '';
    if (notifs.length > 0) {
      notifHtml +=
        '<div class="lock-notifs-bar">' +
          '<span>Notification Center (' + notifs.length + ')</span>' +
          '<button class="lock-notifs-clear" data-lock="clear-notifs">Clear All</button>' +
        '</div>';
      for (var i = 0; i < Math.min(notifs.length, 6); i++) {
        var n = notifs[i];
        notifHtml +=
          '<div class="lock-notif-card" data-lock-open="' + Sky.State.escapeHtml(n.appId) + '">' +
            '<div class="notif-banner__icon" style="width:34px;height:34px;">' + Sky.Icons.app(n.appId, 34) + '</div>' +
            '<div class="notif-banner__body">' +
              '<div class="notif-banner__head">' +
                '<span class="notif-banner__title" style="color:#fff;">' + Sky.State.escapeHtml(n.title) + '</span>' +
                '<span class="notif-banner__time" style="color:rgba(255,255,255,0.65);">' + Sky.State.escapeHtml(n.timestamp) + '</span>' +
              '</div>' +
              '<div class="notif-banner__text" style="color:rgba(255,255,255,0.8);">' + Sky.State.escapeHtml(n.body) + '</div>' +
            '</div>' +
            '<button class="lock-notif-card__close" data-lock-del="' + Sky.State.escapeHtml(n.id) + '">' + Sky.Icons.ui('close', 12) + '</button>' +
          '</div>';
      }
    }

    el.innerHTML =
      '<div class="lock-screen__hero">' +
        '<div class="lock-screen__date">' + Sky.State.escapeHtml(s.device.time.day + ', ' + s.device.time.date) + '</div>' +
        '<div class="lock-screen__clock">' + Sky.State.formatClock() + '</div>' +
      '</div>' +
      '<div class="lock-screen__notifs scroll-y">' + notifHtml + '</div>' +
      '<div class="lock-screen__footer">' +
        '<button class="lock-quick-btn ' + (s.settings.flashlight ? 'is-active' : '') + '" data-lock="flashlight" title="Flashlight">' + Sky.Icons.ui('flashlight', 20) + '</button>' +
        '<button class="lock-unlock-cta" data-lock="unlock">Swipe up / Tap to open</button>' +
        '<button class="lock-quick-btn" data-lock="camera" title="Camera">' + Sky.Icons.ui('camera', 20) + '</button>' +
      '</div>';
  }

  function attemptUnlock(openAppAfter) {
    var s = Sky.State.get();
    if (s.settings.passcodeEnabled) {
      enteredCode = '';
      Sky.State.mutate(function (st) { st.passcodePrompt = true; }, 'lock');
    } else {
      if (Sky.Audio) Sky.Audio.lock();
      Sky.State.mutate(function (st) { st.locked = false; st.passcodePrompt = false; }, 'lock');
      if (openAppAfter) Sky.Router.open(openAppAfter);
    }
  }

  function bindEvents() {
    var el = document.getElementById('lock-screen');
    if (!el) return;

    el.addEventListener('click', function (e) {
      var pinBtn = e.target.closest('[data-pin]');
      if (pinBtn) {
        var val = pinBtn.getAttribute('data-pin');
        if (Sky.Audio) Sky.Audio.tap();
        if (val === 'Cancel') {
          enteredCode = '';
          Sky.State.mutate(function (st) { st.passcodePrompt = false; }, 'lock');
          return;
        }
        if (val === 'Del') {
          enteredCode = enteredCode.slice(0, -1);
          render();
          return;
        }
        if (enteredCode.length < 4) {
          enteredCode += val;
          render();
          if (enteredCode.length === 4) {
            var expected = Sky.State.get().settings.passcode || '1234';
            if (enteredCode === expected) {
              enteredCode = '';
              Sky.State.mutate(function (st) { st.locked = false; st.passcodePrompt = false; }, 'lock');
            } else {
              if (Sky.Audio) Sky.Audio.error();
              var dots = document.getElementById('passcode-dots');
              if (dots) dots.classList.add('anim-shake');
              global.setTimeout(function () {
                enteredCode = '';
                render();
              }, 380);
            }
          }
        }
        return;
      }

      var delBtn = e.target.closest('[data-lock-del]');
      if (delBtn) {
        e.stopPropagation();
        Sky.Notifications.remove(delBtn.getAttribute('data-lock-del'));
        return;
      }

      var openCard = e.target.closest('[data-lock-open]');
      if (openCard) {
        attemptUnlock(openCard.getAttribute('data-lock-open'));
        return;
      }

      var lockBtn = e.target.closest('[data-lock]');
      if (!lockBtn) return;
      var act = lockBtn.getAttribute('data-lock');
      if (act === 'unlock') {
        attemptUnlock(null);
      } else if (act === 'flashlight') {
        Sky.State.updateSettings({ flashlight: !Sky.State.get().settings.flashlight });
      } else if (act === 'camera') {
        attemptUnlock('camera');
      } else if (act === 'clear-notifs') {
        Sky.Notifications.clearAll();
      }
    });
  }

  Sky.LockScreen = {
    init: bindEvents,
    render: render,
    unlock: attemptUnlock
  };
})(window);
