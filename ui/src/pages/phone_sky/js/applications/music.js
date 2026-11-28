/* ==========================================================================
   Music Application — Library, Mini Player & Now Playing (Synced to Island)
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var searchQuery = '';
  var showNowPlaying = false;

  function renderNowPlaying(track, player) {
    var pct = track.duration > 0 ? Math.min(100, Math.round((player.progress / track.duration) * 100)) : 0;
    return (
      '<div class="sky-sheet-backdrop" data-mclose="1">' +
        '<div class="sky-sheet" style="background:linear-gradient(175deg,' + track.accent + '44, #141418 52%);color:#fff;" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div style="width:180px;height:180px;border-radius:24px;margin:8px auto;background:linear-gradient(145deg,' + track.accent + ',#121216);display:flex;align-items:center;justify-content:center;box-shadow:0 16px 40px rgba(0,0,0,0.45);">' +
            Sky.Icons.ui('play', 48) +
          '</div>' +
          '<div style="text-align:center;">' +
            '<div style="font-size:20px;font-weight:700;">' + Sky.State.escapeHtml(track.title) + '</div>' +
            '<div style="font-size:13px;opacity:0.7;">' + Sky.State.escapeHtml(track.artist + ' • ' + track.album) + '</div>' +
          '</div>' +
          '<div>' +
            '<div class="di-progress" style="height:5px;"><div id="np-bar" class="di-progress__fill" style="width:' + pct + '%;background:' + track.accent + ';"></div></div>' +
            '<div style="display:flex;justify-content:space-between;font-size:11px;opacity:0.65;margin-top:6px;" class="tabular">' +
              '<span id="np-cur">' + Sky.State.formatDuration(player.progress) + '</span>' +
              '<span>' + Sky.State.formatDuration(track.duration) + '</span>' +
            '</div>' +
          '</div>' +
          '<div style="display:flex;align-items:center;justify-content:center;gap:28px;padding:8px 0;">' +
            '<button data-mact="prev" style="color:#fff;">' + Sky.Icons.ui('prev', 26) + '</button>' +
            '<button data-mact="toggle" style="width:60px;height:60px;border-radius:50%;background:#fff;color:#000;display:flex;align-items:center;justify-content:center;">' + Sky.Icons.ui(player.playing ? 'pause' : 'play', 26) + '</button>' +
            '<button data-mact="next" style="color:#fff;">' + Sky.Icons.ui('next', 26) + '</button>' +
          '</div>' +
        '</div>' +
      '</div>'
    );
  }

  function render(container) {
    var s = Sky.State.get();
    var tracks = (s.music && s.music.tracks) || [];
    var player = s.musicPlayer;
    var activeTrack = tracks[player.currentIndex] || tracks[0];

    var q = searchQuery.trim().toLowerCase();
    var filtered = tracks.filter(function (t) {
      return !q || t.title.toLowerCase().indexOf(q) !== -1 || t.artist.toLowerCase().indexOf(q) !== -1;
    });

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header"><h1 class="app-header__title">Music</h1></div>' +
        '<div class="app-content scroll-y">' +
          '<input class="sky-input" id="music-search" placeholder="Cari lagu atau artis..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' +
          (activeTrack
            ? '<div class="sky-card" style="padding:16px;margin-bottom:14px;background:linear-gradient(145deg,' + activeTrack.accent + '55, var(--sky-surface));cursor:pointer;" data-mopen-np="1">' +
                '<div style="font-size:11px;font-weight:700;opacity:0.75;text-transform:uppercase;">Featured Track</div>' +
                '<div style="font-size:20px;font-weight:700;margin-top:4px;">' + Sky.State.escapeHtml(activeTrack.title) + '</div>' +
                '<div style="font-size:12.5px;opacity:0.75;">' + Sky.State.escapeHtml(activeTrack.artist) + ' • ' + Sky.State.formatDuration(activeTrack.duration) + '</div>' +
              '</div>'
            : '') +
          (filtered.length === 0
            ? '<div class="sky-empty-state"><p>Lagu tidak ditemukan.</p></div>'
            : '<div class="sky-card">' + filtered.map(function (t) {
                var idx = tracks.indexOf(t);
                var isCur = idx === player.currentIndex;
                return '<div class="sky-list-row sky-list-row--clickable" data-mplay="' + idx + '">' +
                  '<div style="display:flex;align-items:center;gap:11px;min-width:0;">' +
                    '<div class="sky-avatar" style="width:40px;height:40px;border-radius:10px;background:' + t.accent + ';">' + Sky.Icons.ui(isCur && player.playing ? 'pause' : 'play', 16) + '</div>' +
                    '<div style="min-width:0;">' +
                      '<div style="font-weight:600;color:' + (isCur ? 'var(--sky-app-accent)' : 'var(--sky-text)') + ';white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(t.title) + '</div>' +
                      '<div style="font-size:11.5px;color:var(--sky-muted);">' + Sky.State.escapeHtml(t.artist) + '</div>' +
                    '</div>' +
                  '</div>' +
                  '<span class="tabular" style="font-size:12px;color:var(--sky-muted);">' + Sky.State.formatDuration(t.duration) + '</span>' +
                '</div>';
              }).join('') + '</div>') +
        '</div>' +
        (activeTrack
          ? '<div class="music-mini-bar" data-mopen-np="1">' +
              '<div class="sky-avatar" style="width:36px;height:36px;border-radius:9px;background:' + activeTrack.accent + ';">' + Sky.Icons.ui('play', 14) + '</div>' +
              '<div style="flex:1;min-width:0;"><div style="font-weight:600;font-size:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(activeTrack.title) + '</div><div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(activeTrack.artist) + '</div></div>' +
              '<button class="app-icon-btn" data-mact="toggle">' + Sky.Icons.ui(player.playing ? 'pause' : 'play', 16) + '</button>' +
            '</div>'
          : '') +
        (showNowPlaying && activeTrack ? renderNowPlaying(activeTrack, player) : '') +
      '</div>';

    var searchEl = container.querySelector('#music-search');
    if (searchEl) {
      searchEl.addEventListener('input', function (e) {
        searchQuery = e.target.value;
        render(container);
        var n = container.querySelector('#music-search');
        if (n) { n.focus(); n.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }

    container.onclick = function (e) {
      if (e.target.closest('[data-mclose]')) { showNowPlaying = false; render(container); return; }
      var act = e.target.closest('[data-mact]');
      if (act) {
        e.stopPropagation();
        var a = act.getAttribute('data-mact');
        Sky.State.mutate(function (st) {
          var len = st.music.tracks.length;
          if (a === 'toggle') st.musicPlayer.playing = !st.musicPlayer.playing;
          else if (a === 'prev') { st.musicPlayer.currentIndex = (st.musicPlayer.currentIndex - 1 + len) % len; st.musicPlayer.progress = 0; }
          else if (a === 'next') { st.musicPlayer.currentIndex = (st.musicPlayer.currentIndex + 1) % len; st.musicPlayer.progress = 0; }
        }, 'music');
        return;
      }
      if (e.target.closest('[data-mopen-np]')) {
        showNowPlaying = true;
        render(container);
        return;
      }
      var playBtn = e.target.closest('[data-mplay]');
      if (playBtn) {
        var idx = Number(playBtn.getAttribute('data-mplay'));
        Sky.State.mutate(function (st) {
          if (st.musicPlayer.currentIndex === idx) st.musicPlayer.playing = !st.musicPlayer.playing;
          else { st.musicPlayer.currentIndex = idx; st.musicPlayer.progress = 0; st.musicPlayer.playing = true; }
        }, 'music');
      }
    };
  }

  Sky.Router.register('music', {
    render: render,
    onTick: function () {
      var s = Sky.State.get();
      var track = s.music.tracks[s.musicPlayer.currentIndex];
      var curEl = document.getElementById('np-cur');
      var barEl = document.getElementById('np-bar');
      if (curEl && track) curEl.textContent = Sky.State.formatDuration(s.musicPlayer.progress);
      if (barEl && track && track.duration > 0) {
        barEl.style.width = Math.min(100, Math.round((s.musicPlayer.progress / track.duration) * 100)) + '%';
      }
    }
  });
})(window);
