/**
 * Lock Screen & Dynamic Island (All 8 Figma States — Section 1:2)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var diTimer = null;

  function renderDynamicIsland() {
    var el = document.getElementById('dynamic-island');
    var content = document.getElementById('di-content');
    if (!el || !content) return;

    var st = NS.State.get();
    var mode = st.diMode || 'idle';
    var Icons = NS.Icons;
    var Fmt = NS.Format;

    // Auto-derive compact modes if idle while call or music active
    if (mode === 'idle') {
      if (st.activeCall && st.activeCall.status === 'incoming') {
        mode = 'call-expanded';
      } else if (st.activeCall && st.activeCall.status === 'active') {
        mode = 'call-compact';
      } else if (st.music && st.music.playing) {
        mode = 'music-compact';
      }
    }

    el.className = 'dynamic-island state-' + mode;

    if (mode === 'idle') {
      content.innerHTML = '';
      return;
    }

    if (mode === 'lock') {
      content.innerHTML = '<div class="di-lock-badge">' + Icons.lock(14) + '<span>Locked</span></div><span></span>';
      return;
    }

    if (mode === 'unlock') {
      content.innerHTML = '<div class="di-lock-badge is-unlocked">' + Icons.unlock(14) + '<span>Face ID</span></div><span></span>';
      return;
    }

    if (mode === 'power') {
      var bat = st.device.battery || 75;
      content.innerHTML =
        '<div class="di-power-row">' +
          '<span>Charging</span>' +
          '<div class="di-power-right">' +
            '<span>' + bat + '%</span>' +
            '<div class="battery-indicator is-charging"><div class="battery-body"><div class="battery-fill" style="width:' + bat + '%"></div></div><div class="battery-cap"></div></div>' +
          '</div>' +
        '</div>';
      return;
    }

    if (mode === 'music-compact') {
      var track = (st.music.tracks || [])[st.music.trackIndex || 0] || { cover: 'assets/images/gallery/photo-02.jpg' };
      content.innerHTML =
        '<div class="di-compact-left"><img class="di-mini-cover" src="' + Fmt.escapeHtml(track.cover) + '" alt="Cover"></div>' +
        '<div class="di-waveform is-music"><span></span><span></span><span></span><span></span><span></span></div>';
      return;
    }

    if (mode === 'music-expanded') {
      var tr = (st.music.tracks || [])[st.music.trackIndex || 0] || { title: 'Come Get Her', artist: 'Rae Sremmurd', duration: 212, cover: 'assets/images/gallery/photo-02.jpg' };
      var elapsed = Math.min(tr.duration, st.music.elapsed || 0);
      var pct = tr.duration ? Math.round((elapsed / tr.duration) * 100) : 0;
      content.innerHTML =
        '<div class="di-music-exp">' +
          '<div class="di-music-top">' +
            '<img class="di-music-cover" src="' + Fmt.escapeHtml(tr.cover) + '" alt="">' +
            '<div class="di-music-info">' +
              '<div class="di-music-title">' + Fmt.escapeHtml(tr.title) + '</div>' +
              '<div class="di-music-artist">' + Fmt.escapeHtml(tr.artist) + '</div>' +
            '</div>' +
            '<div class="di-waveform is-music"><span></span><span></span><span></span><span></span></div>' +
          '</div>' +
          '<div class="di-music-progress">' +
            '<span>' + Fmt.formatDuration(elapsed) + '</span>' +
            '<div class="di-progress-track" data-di-seek="1"><div class="di-progress-fill" style="width:' + pct + '%"></div></div>' +
            '<span>' + Fmt.formatDuration(tr.duration) + '</span>' +
          '</div>' +
          '<div class="di-music-controls">' +
            '<button type="button" data-di-music="prev" aria-label="Previous">' + Icons.prev(18) + '</button>' +
            '<button type="button" data-di-music="toggle" aria-label="Play or Pause">' + (st.music.playing ? Icons.pause(22) : Icons.play(22)) + '</button>' +
            '<button type="button" data-di-music="next" aria-label="Next">' + Icons.next(18) + '</button>' +
          '</div>' +
        '</div>';
      return;
    }

    if (mode === 'call-compact' && st.activeCall) {
      var secs = st.activeCall.startedAt ? Math.floor((Date.now() - st.activeCall.startedAt) / 1000) : 0;
      content.innerHTML =
        '<div class="di-compact-left" style="color:var(--accent-green)">' +
          Icons.phone(14) +
          '<span class="di-call-timer">' + Fmt.formatDuration(secs) + '</span>' +
        '</div>' +
        '<div class="di-waveform"><span></span><span></span><span></span><span></span><span></span></div>';
      return;
    }

    if (mode === 'call-expanded' && st.activeCall) {
      var c = st.activeCall;
      var isIncoming = c.status === 'incoming';
      var subLabel = isIncoming ? 'mobile' : (c.status === 'dialing' ? 'calling…' : Fmt.formatDuration(c.startedAt ? Math.floor((Date.now() - c.startedAt) / 1000) : 0));
      content.innerHTML =
        '<div class="di-call-exp">' +
          '<div class="di-caller-meta">' +
            '<img class="di-caller-avatar" src="' + Fmt.escapeHtml(c.avatar || 'assets/images/gallery/photo-03.jpg') + '" alt="">' +
            '<div>' +
              '<div class="di-caller-sub">' + Fmt.escapeHtml(subLabel) + '</div>' +
              '<div class="di-caller-name">' + Fmt.escapeHtml(c.name || c.number) + '</div>' +
            '</div>' +
          '</div>' +
          '<div class="di-call-actions">' +
            '<button type="button" class="di-call-btn decline" data-di-call="end" aria-label="Decline or End Call">' + Icons.phoneOff(19) + '</button>' +
            (isIncoming ? '<button type="button" class="di-call-btn accept" data-di-call="accept" aria-label="Accept Call">' + Icons.phone(19) + '</button>' : '') +
          '</div>' +
        '</div>';
      return;
    }

    content.innerHTML = '';
  }

  function flashMode(mode, durationMs) {
    clearTimeout(diTimer);
    NS.State.patch({ diMode: mode }, 'di');
    if (durationMs) {
      diTimer = setTimeout(function () {
        if (NS.State.get().diMode === mode) {
          NS.State.patch({ diMode: 'idle' }, 'di');
        }
      }, durationMs);
    }
  }

  function bindDynamicIslandEvents() {
    var el = document.getElementById('dynamic-island');
    if (!el) return;

    el.addEventListener('click', function (e) {
      var musicBtn = e.target.closest('[data-di-music]');
      if (musicBtn) {
        e.stopPropagation();
        var action = musicBtn.getAttribute('data-di-music');
        if (NS.MusicController) NS.MusicController.handle(action);
        return;
      }

      var callBtn = e.target.closest('[data-di-call]');
      if (callBtn) {
        e.stopPropagation();
        var act = callBtn.getAttribute('data-di-call');
        if (act === 'accept' && NS.PhoneActions) NS.PhoneActions.acceptCall();
        if (act === 'end' && NS.PhoneActions) NS.PhoneActions.endCall();
        return;
      }

      // Toggle compact <-> expanded
      var st = NS.State.get();
      if (st.activeCall) {
        if (st.diMode === 'call-expanded' && st.activeCall.status !== 'incoming') {
          NS.State.patch({ diMode: 'call-compact' }, 'di');
        } else {
          NS.State.patch({ diMode: 'call-expanded' }, 'di');
        }
        return;
      }

      if (st.music && (st.music.playing || st.diMode === 'music-expanded')) {
        NS.State.patch({ diMode: st.diMode === 'music-expanded' ? 'idle' : 'music-expanded' }, 'di');
      } else {
        flashMode(st.locked ? 'lock' : 'unlock', 1400);
      }
    });
  }

  // Lock Screen View (Figma 1:4)
  function renderLockScreen(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var notifs = st.notifications || [];

    var notifHtml = notifs.slice(0, 3).map(function (n) {
      return (
        '<div class="lock-notif-card" data-open-notif="' + Fmt.escapeHtml(n.app || 'home') + '">' +
          '<div class="push-banner-icon"><img src="' + Fmt.escapeHtml(n.icon || 'assets/images/apps/messages.png') + '" alt=""></div>' +
          '<div class="push-banner-body">' +
            '<div class="push-banner-top">' +
              '<span class="push-banner-title">' + Fmt.escapeHtml(n.title) + '</span>' +
              '<span class="push-banner-time">' + Fmt.escapeHtml(n.time || 'now') + '</span>' +
            '</div>' +
            '<div class="push-banner-text">' + Fmt.escapeHtml(n.body) + '</div>' +
          '</div>' +
        '</div>'
      );
    }).join('');

    container.innerHTML =
      '<section class="lockscreen anim-app-open">' +
        '<div class="lock-date-weather">' +
          '<span>' + Fmt.formatLockDate() + '</span>' +
          Icons.sun(18) +
          '<span>' + (st.weather.temp || 27) + '°</span>' +
        '</div>' +
        '<div class="lock-clock" id="lock-clock-val">' + Fmt.formatClock() + '</div>' +
        '<div class="lock-notif-stack scroll-y">' + notifHtml + '</div>' +
        '<div class="lock-bottom-actions">' +
          '<button type="button" class="lock-circle-btn' + (st.flashlightOn ? ' is-active' : '') + '" id="lock-flash-btn" aria-label="Flashlight">' + Icons.flashlight(22) + '</button>' +
          '<button type="button" class="lock-unlock-hint" id="lock-unlock-btn">Tap to unlock</button>' +
          '<button type="button" class="lock-circle-btn" id="lock-cam-btn" aria-label="Camera">' + Icons.camera(22) + '</button>' +
        '</div>' +
      '</section>';

    container.querySelector('#lock-unlock-btn').addEventListener('click', function () {
      flashMode('unlock', 1200);
      NS.Router.home();
    });

    container.querySelector('#lock-flash-btn').addEventListener('click', function () {
      var next = !NS.State.get().flashlightOn;
      NS.State.patch({ flashlightOn: next }, 'device');
      NS.Bridge.send('phone:device:flashlight', { enabled: next });
      NS.Toast(next ? 'Flashlight On' : 'Flashlight Off');
      NS.Router.refresh();
    });

    container.querySelector('#lock-cam-btn').addEventListener('click', function () {
      NS.State.patch({ locked: false }, 'overlay');
      NS.Router.open('camera');
    });

    container.querySelectorAll('[data-open-notif]').forEach(function (card) {
      card.addEventListener('click', function () {
        var targetApp = card.getAttribute('data-open-notif');
        flashMode('unlock', 1000);
        NS.State.patch({ locked: false }, 'overlay');
        if (targetApp && targetApp !== 'home') {
          NS.Router.open(targetApp);
        } else {
          NS.Router.home();
        }
      });
    });
  }

  NS.DynamicIsland = {
    render: renderDynamicIsland,
    flashMode: flashMode,
    bindEvents: bindDynamicIslandEvents
  };

  NS.Router.register('lockscreen', { render: renderLockScreen });
})(window);
