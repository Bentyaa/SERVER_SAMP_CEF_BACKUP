/* ==========================================================================
   Control Center Overlay Service
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function render() {
    var el = document.getElementById('control-center');
    if (!el || !Sky.State || !Sky.State.get()) return;
    var s = Sky.State.get();
    var cfg = s.settings;
    var track = s.music && s.music.tracks ? s.music.tracks[s.musicPlayer.currentIndex] : null;

    el.classList.toggle('is-open', Boolean(s.controlCenterOpen));
    if (!s.controlCenterOpen) return;

    el.innerHTML =
      '<div style="display:flex;align-items:center;justify-content:space-between;padding:0 4px;">' +
        '<span style="font-size:13px;font-weight:700;color:rgba(255,255,255,0.8);">Control Center</span>' +
        '<button class="springboard-pill-btn" data-cc="close">Done</button>' +
      '</div>' +

      '<div class="cc-grid-top">' +
        '<div class="cc-card cc-conn-grid">' +
          '<button class="cc-circle ' + (cfg.airplaneMode ? 'is-orange' : '') + '" data-cc="airplane" title="Airplane Mode">' + Sky.Icons.ui('plane', 20) + '</button>' +
          '<button class="cc-circle ' + (!cfg.airplaneMode && cfg.cellular ? 'is-green' : '') + '" data-cc="cellular" title="Cellular">' + Sky.Icons.ui('signal', 20) + '</button>' +
          '<button class="cc-circle ' + (!cfg.airplaneMode && cfg.wifi ? 'is-blue' : '') + '" data-cc="wifi" title="Wi-Fi">' + Sky.Icons.ui('wifi', 20) + '</button>' +
          '<button class="cc-circle ' + (cfg.bluetooth ? 'is-blue' : '') + '" data-cc="bluetooth" title="Bluetooth">' + Sky.Icons.ui('bluetooth', 20) + '</button>' +
        '</div>' +

        '<div class="cc-card cc-media">' +
          '<div>' +
            '<div style="font-size:11px;color:rgba(255,255,255,0.6);">' + (s.musicPlayer.playing ? 'Now Playing' : 'Sky Music') + '</div>' +
            '<div style="font-size:13px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(track ? track.title : 'Not Playing') + '</div>' +
            '<div style="font-size:11px;color:rgba(255,255,255,0.6);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(track ? track.artist : '—') + '</div>' +
          '</div>' +
          '<div class="cc-media__controls">' +
            '<button data-cc="music-prev">' + Sky.Icons.ui('prev', 18) + '</button>' +
            '<button data-cc="music-toggle">' + Sky.Icons.ui(s.musicPlayer.playing ? 'pause' : 'play', 22) + '</button>' +
            '<button data-cc="music-next">' + Sky.Icons.ui('next', 18) + '</button>' +
          '</div>' +
        '</div>' +
      '</div>' +

      '<div class="cc-mid">' +
        '<div class="cc-focus-stack">' +
          '<button class="cc-pill-toggle ' + (cfg.focusMode ? 'is-active' : '') + '" data-cc="focus">' +
            Sky.Icons.ui('moon', 18) + '<span>' + (cfg.focusMode ? 'Do Not Disturb' : 'Focus Off') + '</span>' +
          '</button>' +
          '<button class="cc-pill-toggle ' + (cfg.muted ? 'is-active' : '') + '" style="' + (cfg.muted ? 'background:#ff453a;' : '') + '" data-cc="mute">' +
            Sky.Icons.ui(cfg.muted ? 'volumeOff' : 'volume', 18) + '<span>' + (cfg.muted ? 'Silent Mode' : 'Ring Active') + '</span>' +
          '</button>' +
        '</div>' +

        '<div class="cc-vslider" data-cc-slider="brightness" title="Brightness (' + cfg.brightness + '%)">' +
          '<div class="cc-vslider__fill cc-vslider__fill--bright" style="height:' + cfg.brightness + '%;"></div>' +
          '<div class="cc-vslider__icon">' + Sky.Icons.ui('sun', 20) + '</div>' +
        '</div>' +

        '<div class="cc-vslider" data-cc-slider="volume" title="Volume (' + cfg.volume + '%)">' +
          '<div class="cc-vslider__fill cc-vslider__fill--vol" style="height:' + (cfg.muted ? 0 : cfg.volume) + '%;"></div>' +
          '<div class="cc-vslider__icon">' + Sky.Icons.ui(cfg.muted ? 'volumeOff' : 'volume', 20) + '</div>' +
        '</div>' +
      '</div>' +

      '<div class="cc-quick-row">' +
        '<button class="cc-quick-btn ' + (cfg.flashlight ? 'is-active' : '') + '" data-cc="flashlight">' + Sky.Icons.ui('flashlight', 20) + '<span>Torch</span></button>' +
        '<button class="cc-quick-btn" data-cc="timer">' + Sky.Icons.ui('clock', 20) + '<span>Timer</span></button>' +
        '<button class="cc-quick-btn" data-cc="camera">' + Sky.Icons.ui('camera', 20) + '<span>Camera</span></button>' +
        '<button class="cc-quick-btn" data-cc="calculator">' + Sky.Icons.ui('calculator', 20) + '<span>Calc</span></button>' +
      '</div>' +

      '<div class="cc-card" style="display:flex;align-items:center;justify-content:space-between;padding:12px 14px;">' +
        '<div><div style="font-size:13px;font-weight:600;">Performance Mode (CEF)</div><div style="font-size:11px;color:rgba(255,255,255,0.6);">Matikan blur untuk FPS maksimal</div></div>' +
        '<div class="sky-switch ' + (cfg.performanceMode ? 'is-on' : '') + '" data-cc="perf"></div>' +
      '</div>';
  }

  function bindEvents() {
    var el = document.getElementById('control-center');
    if (!el) return;

    el.addEventListener('click', function (e) {
      var slider = e.target.closest('[data-cc-slider]');
      if (slider) {
        var rect = slider.getBoundingClientRect();
        var ratio = 1 - ((e.clientY - rect.top) / rect.height);
        var pct = Math.max(10, Math.min(100, Math.round(ratio * 100)));
        var kind = slider.getAttribute('data-cc-slider');
        if (kind === 'brightness') {
          Sky.State.updateSettings({ brightness: pct });
        } else if (kind === 'volume') {
          Sky.State.updateSettings({ volume: pct, muted: false });
        }
        return;
      }

      var btn = e.target.closest('[data-cc]');
      if (!btn) {
        if (e.target === el) {
          Sky.State.mutate(function (s) { s.controlCenterOpen = false; }, 'cc');
        }
        return;
      }

      var act = btn.getAttribute('data-cc');
      var cfg = Sky.State.get().settings;
      if (Sky.Audio) Sky.Audio.tap();

      if (act === 'close') {
        Sky.State.mutate(function (s) { s.controlCenterOpen = false; }, 'cc');
      } else if (act === 'airplane') {
        Sky.State.updateSettings({ airplaneMode: !cfg.airplaneMode });
      } else if (act === 'cellular') {
        Sky.State.updateSettings({ cellular: !cfg.cellular, airplaneMode: false });
      } else if (act === 'wifi') {
        Sky.State.updateSettings({ wifi: !cfg.wifi, airplaneMode: false });
      } else if (act === 'bluetooth') {
        Sky.State.updateSettings({ bluetooth: !cfg.bluetooth });
      } else if (act === 'focus') {
        Sky.State.updateSettings({ focusMode: !cfg.focusMode });
      } else if (act === 'mute') {
        Sky.State.updateSettings({ muted: !cfg.muted });
      } else if (act === 'flashlight') {
        Sky.State.updateSettings({ flashlight: !cfg.flashlight });
      } else if (act === 'perf') {
        Sky.State.updateSettings({ performanceMode: !cfg.performanceMode });
      } else if (act === 'timer') {
        Sky.Router.open('clock', { tab: 'timer' });
      } else if (act === 'camera') {
        Sky.Router.open('camera');
      } else if (act === 'calculator') {
        Sky.Router.open('calculator');
      } else if (act === 'music-toggle') {
        Sky.State.mutate(function (s) { s.musicPlayer.playing = !s.musicPlayer.playing; }, 'music');
      } else if (act === 'music-prev') {
        Sky.State.mutate(function (s) {
          var len = s.music.tracks.length;
          s.musicPlayer.currentIndex = (s.musicPlayer.currentIndex - 1 + len) % len;
          s.musicPlayer.progress = 0;
        }, 'music');
      } else if (act === 'music-next') {
        Sky.State.mutate(function (s) {
          var len = s.music.tracks.length;
          s.musicPlayer.currentIndex = (s.musicPlayer.currentIndex + 1) % len;
          s.musicPlayer.progress = 0;
        }, 'music');
      }
    });
  }

  Sky.ControlCenter = {
    init: bindEvents,
    render: render
  };
})(window);
