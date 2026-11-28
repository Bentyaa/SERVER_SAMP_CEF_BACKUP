/* ==========================================================================
   Dynamic Island Live Activity Renderer
   Supports: Incoming Call, Active Call, Countdown Timer, Music Player & Idle
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function render() {
    var el = document.getElementById('dynamic-island');
    var bannerHost = document.getElementById('notif-banner-host');
    if (!el || !Sky.State || !Sky.State.get()) return;

    var s = Sky.State.get();
    var call = s.activeCall;
    var timer = s.timer;
    var music = s.musicPlayer;
    var track = s.music && s.music.tracks ? s.music.tracks[music.currentIndex] : null;

    el.className = 'dynamic-island';
    if (bannerHost) bannerHost.classList.remove('is-shifted');

    // Priority 1: Incoming Call
    if (call && call.status === 'incoming') {
      el.classList.add('is-expanded-call');
      if (bannerHost) bannerHost.classList.add('is-shifted');
      el.innerHTML =
        '<div class="di-row">' +
          '<div class="di-avatar" style="background:#0a84ff;">' + Sky.State.getInitials(call.name) + '</div>' +
          '<div class="di-info">' +
            '<div class="di-info__sub">Incoming Call</div>' +
            '<div class="di-info__title">' + Sky.State.escapeHtml(call.name || call.number) + '</div>' +
          '</div>' +
          '<div class="di-actions">' +
            '<button class="di-circle-btn di-circle-btn--danger" data-di="decline" title="Decline">' + Sky.Icons.ui('phoneOff', 17) + '</button>' +
            '<button class="di-circle-btn di-circle-btn--success" data-di="accept" title="Answer">' + Sky.Icons.ui('phone', 17) + '</button>' +
          '</div>' +
        '</div>';
      return;
    }

    // Priority 2: Active Call (Minimized)
    if (call && call.minimized && (call.status === 'connected' || call.status === 'dialing')) {
      if (s.islandExpanded) {
        el.classList.add('is-expanded-call');
        if (bannerHost) bannerHost.classList.add('is-shifted');
        el.innerHTML =
          '<div class="di-row">' +
            '<div class="di-avatar" style="background:#30d158;">' + Sky.State.getInitials(call.name) + '</div>' +
            '<div class="di-info">' +
              '<div class="di-info__sub" style="color:#30d158;">' + (call.status === 'dialing' ? 'Calling...' : Sky.State.formatDuration(call.duration)) + '</div>' +
              '<div class="di-info__title">' + Sky.State.escapeHtml(call.name || call.number) + '</div>' +
            '</div>' +
            '<div class="di-actions">' +
              '<button class="di-circle-btn di-circle-btn--muted" data-di="open-call">' + Sky.Icons.ui('phone', 16) + '</button>' +
              '<button class="di-circle-btn di-circle-btn--danger" data-di="end-call">' + Sky.Icons.ui('phoneOff', 16) + '</button>' +
            '</div>' +
          '</div>';
      } else {
        el.classList.add('is-compact');
        el.innerHTML =
          '<span style="display:flex;align-items:center;gap:6px;color:#30d158;font-size:12px;font-weight:700;">' +
            Sky.Icons.ui('phone', 13) + ' ' + Sky.State.escapeHtml((call.name || call.number).split(' ')[0]) +
          '</span>' +
          '<span class="tabular" style="font-size:12px;font-weight:600;color:#30d158;">' +
            (call.status === 'dialing' ? '...' : Sky.State.formatDuration(call.duration)) +
          '</span>';
      }
      return;
    }

    // Priority 3: Running Timer
    if (timer && timer.running) {
      el.classList.add('is-compact');
      el.innerHTML =
        '<span style="display:flex;align-items:center;gap:6px;color:#ff9f0a;font-size:12px;font-weight:700;">' +
          Sky.Icons.ui('clock', 13) + ' Timer' +
        '</span>' +
        '<span class="tabular" style="font-size:13px;font-weight:700;color:#ff9f0a;">' +
          Sky.State.formatDuration(timer.remaining) +
        '</span>';
      return;
    }

    // Priority 4: Music Playing
    if (music && music.playing && track) {
      if (s.islandExpanded) {
        var pct = Math.min(100, Math.round((music.progress / track.duration) * 100));
        el.classList.add('is-expanded-music');
        if (bannerHost) bannerHost.classList.add('is-shifted');
        el.innerHTML =
          '<div class="di-row">' +
            '<div class="di-avatar" style="border-radius:10px;background:' + track.accent + ';">' + Sky.Icons.ui('play', 16) + '</div>' +
            '<div class="di-info">' +
              '<div class="di-info__title">' + Sky.State.escapeHtml(track.title) + '</div>' +
              '<div class="di-info__sub">' + Sky.State.escapeHtml(track.artist) + '</div>' +
            '</div>' +
            '<button class="di-circle-btn di-circle-btn--muted" data-di="open-music" style="width:30px;height:30px;">' + Sky.Icons.ui('chevronRight', 15) + '</button>' +
          '</div>' +
          '<div class="di-progress"><div class="di-progress__fill" style="width:' + pct + '%;"></div></div>' +
          '<div class="di-row" style="justify-content:center;gap:22px;">' +
            '<button style="color:#fff;" data-di="music-prev">' + Sky.Icons.ui('prev', 18) + '</button>' +
            '<button style="color:#fff;" data-di="music-toggle">' + Sky.Icons.ui('pause', 20) + '</button>' +
            '<button style="color:#fff;" data-di="music-next">' + Sky.Icons.ui('next', 18) + '</button>' +
          '</div>';
      } else {
        el.classList.add('is-compact');
        el.innerHTML =
          '<span style="display:flex;align-items:center;gap:6px;font-size:11.5px;font-weight:600;max-width:130px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;">' +
            '<span style="width:8px;height:8px;border-radius:50%;background:' + track.accent + ';flex-shrink:0;"></span>' +
            Sky.State.escapeHtml(track.title) +
          '</span>' +
          '<span style="color:' + track.accent + ';font-size:11px;font-weight:700;">Playing</span>';
      }
      return;
    }

    // Idle Pill
    el.innerHTML = '<div class="dynamic-island__camera"></div>';
  }

  function bindEvents() {
    var el = document.getElementById('dynamic-island');
    if (!el) return;
    el.addEventListener('click', function (e) {
      var btn = e.target.closest('[data-di]');
      var s = Sky.State.get();
      if (!s) return;

      if (btn) {
        e.stopPropagation();
        var act = btn.getAttribute('data-di');
        if (act === 'accept' && Sky.PhoneActions) Sky.PhoneActions.acceptCall();
        else if (act === 'decline' && Sky.PhoneActions) Sky.PhoneActions.declineCall();
        else if (act === 'end-call' && Sky.PhoneActions) Sky.PhoneActions.endCall();
        else if (act === 'open-call') {
          Sky.State.mutate(function (st) {
            if (st.activeCall) st.activeCall.minimized = false;
            st.islandExpanded = false;
          }, 'call');
        } else if (act === 'open-music') {
          Sky.Router.open('music');
        } else if (act === 'music-toggle') {
          Sky.State.mutate(function (st) { st.musicPlayer.playing = !st.musicPlayer.playing; }, 'music');
        } else if (act === 'music-prev') {
          Sky.State.mutate(function (st) {
            var len = st.music.tracks.length;
            st.musicPlayer.currentIndex = (st.musicPlayer.currentIndex - 1 + len) % len;
            st.musicPlayer.progress = 0;
          }, 'music');
        } else if (act === 'music-next') {
          Sky.State.mutate(function (st) {
            var len = st.music.tracks.length;
            st.musicPlayer.currentIndex = (st.musicPlayer.currentIndex + 1) % len;
            st.musicPlayer.progress = 0;
          }, 'music');
        }
        return;
      }

      // Clicking body of Dynamic Island toggles expansion or opens timer
      if (s.activeCall && s.activeCall.minimized) {
        Sky.State.mutate(function (st) { st.islandExpanded = !st.islandExpanded; }, 'island');
      } else if (s.timer && s.timer.running) {
        Sky.Router.open('clock', { tab: 'timer' });
      } else if (s.musicPlayer && s.musicPlayer.playing) {
        Sky.State.mutate(function (st) { st.islandExpanded = !st.islandExpanded; }, 'island');
      }
    });
  }

  Sky.DynamicIsland = {
    init: bindEvents,
    render: render
  };
})(window);
