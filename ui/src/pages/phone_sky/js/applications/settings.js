/* ==========================================================================
   Settings Application — Appearance, Performance Mode, 12 Wallpapers, 16 Frames
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var subPage = 'main'; // 'main' | 'wallpapers' | 'frame' | 'about'
  var wpTarget = 'wallpaperHome'; // 'wallpaperHome' | 'wallpaperLock'

  function renderMain(s) {
    var cfg = s.settings;
    return (
      /* Sky Cloud Profile Card */
      '<div class="sky-card" style="margin-bottom:12px;">' +
        '<div class="sky-list-row">' +
          '<div style="display:flex;align-items:center;gap:12px;">' +
            '<div class="sky-avatar" style="width:48px;height:48px;font-size:17px;background:linear-gradient(145deg,#0a84ff,#5e5ce6);">' + Sky.State.getInitials(s.device.ownerName) + '</div>' +
            '<div>' +
              '<div style="font-size:16px;font-weight:700;">' + Sky.State.escapeHtml(s.device.ownerName) + '</div>' +
              '<div style="font-size:12px;color:var(--sky-muted);">Sky Cloud • ' + Sky.State.escapeHtml(s.device.phoneNumber) + '</div>' +
            '</div>' +
          '</div>' +
        '</div>' +
      '</div>' +

      '<div class="settings-group-label">Model UI Smartphone</div>' +
      '<div class="sky-card">' +
        '<div class="sky-list-row sky-list-row--clickable" data-switch-ui="0"><div><div>iPhone 14 Pro Max</div><div style="font-size:11px;color:var(--sky-muted);">Default · Dynamic Island</div></div><span style="color:var(--sky-muted);font-weight:600;">Pilih</span></div>' +
        '<div class="sky-list-row sky-list-row--clickable" data-switch-ui="1"><div><div>Sky Series</div><div style="font-size:11px;color:var(--sky-muted);">Glass Modern · 16 Frame</div></div><span style="color:#30d158;font-weight:700;">Aktif</span></div>' +
        '<div class="sky-list-row sky-list-row--clickable" data-switch-ui="2"><div><div>Y-Series Titanium</div><div style="font-size:11px;color:var(--sky-muted);">Pro Titanium · Multi-Theme</div></div><span style="color:var(--sky-muted);font-weight:600;">Pilih</span></div>' +
      '</div>' +

      '<div class="settings-group-label">Connectivity & Modes</div>' +
      '<div class="sky-card">' +
        '<div class="sky-list-row"><span>Airplane Mode</span><div class="sky-switch ' + (cfg.airplaneMode ? 'is-on' : '') + '" data-stoggle="airplaneMode"></div></div>' +
        '<div class="sky-list-row"><span>Do Not Disturb (Focus)</span><div class="sky-switch ' + (cfg.focusMode ? 'is-on' : '') + '" data-stoggle="focusMode"></div></div>' +
        '<div class="sky-list-row"><span>Silent / Mute</span><div class="sky-switch ' + (cfg.muted ? 'is-on' : '') + '" data-stoggle="muted"></div></div>' +
        '<div class="sky-list-row"><span>Streamer Mode</span><div class="sky-switch ' + (cfg.streamerMode ? 'is-on' : '') + '" data-stoggle="streamerMode"></div></div>' +
      '</div>' +

      '<div class="settings-group-label">Display & SA-MP CEF Graphics</div>' +
      '<div class="sky-card">' +
        '<div class="sky-list-row">' +
          '<span>Theme</span>' +
          '<div class="sky-segment" style="width:140px;">' +
            '<button class="sky-segment__btn ' + (cfg.theme === 'dark' ? 'is-active' : '') + '" data-set-theme="dark">Dark</button>' +
            '<button class="sky-segment__btn ' + (cfg.theme === 'light' ? 'is-active' : '') + '" data-set-theme="light">Light</button>' +
          '</div>' +
        '</div>' +
        '<div class="sky-list-row">' +
          '<div><div>Performance Mode (CEF)</div><div style="font-size:11px;color:var(--sky-muted);">Matikan blur untuk FPS lebih tinggi</div></div>' +
          '<div class="sky-switch ' + (cfg.performanceMode ? 'is-on' : '') + '" data-stoggle="performanceMode"></div>' +
        '</div>' +
        '<div class="sky-list-row" style="flex-direction:column;align-items:stretch;gap:6px;">' +
          '<div style="display:flex;justify-content:space-between;font-size:13px;"><span>Phone Scale</span><strong class="tabular" id="st-scale-val">' + Math.round((cfg.scale || 1) * 100) + '%</strong></div>' +
          '<input type="range" id="st-scale" min="75" max="115" value="' + Math.round((cfg.scale || 1) * 100) + '" />' +
        '</div>' +
        '<div class="sky-list-row" style="flex-direction:column;align-items:stretch;gap:6px;">' +
          '<div style="display:flex;justify-content:space-between;font-size:13px;"><span>Brightness</span><strong class="tabular" id="st-bright-val">' + cfg.brightness + '%</strong></div>' +
          '<input type="range" id="st-bright" min="20" max="100" value="' + cfg.brightness + '" />' +
        '</div>' +
      '</div>' +

      '<div class="settings-group-label">Personalization</div>' +
      '<div class="sky-card">' +
        '<div class="sky-list-row sky-list-row--clickable" data-spage="wallpapers"><span>Wallpaper (12 Sky Themes)</span><span style="color:var(--sky-muted);display:flex;align-items:center;gap:4px;text-transform:capitalize;">' + cfg.wallpaperHome + Sky.Icons.ui('chevronRight', 16) + '</span></div>' +
        '<div class="sky-list-row sky-list-row--clickable" data-spage="frame"><span>Phone Frame Color (16)</span><span style="color:var(--sky-muted);display:flex;align-items:center;gap:4px;text-transform:capitalize;">' + cfg.frameColor + Sky.Icons.ui('chevronRight', 16) + '</span></div>' +
      '</div>' +

      '<div class="settings-group-label">Security & Device</div>' +
      '<div class="sky-card">' +
        '<div class="sky-list-row"><div><div>Passcode Lock</div><div style="font-size:11px;color:var(--sky-muted);">PIN saat ini: ' + Sky.State.escapeHtml(cfg.passcode) + '</div></div><div class="sky-switch ' + (cfg.passcodeEnabled ? 'is-on' : '') + '" data-stoggle="passcodeEnabled"></div></div>' +
        '<div class="sky-list-row sky-list-row--clickable" data-spage="about"><span>About Device & CEF Bridge</span>' + Sky.Icons.ui('chevronRight', 16) + '</div>' +
      '</div>' +

      '<button class="sky-btn sky-btn--danger sky-btn--full" style="margin-top:14px;" data-sact="reset">Factory Reset Preferences</button>'
    );
  }

  function renderWallpapers(s) {
    var current = s.settings[wpTarget];
    return (
      '<div class="sky-segment" style="margin-bottom:14px;">' +
        '<button class="sky-segment__btn ' + (wpTarget === 'wallpaperHome' ? 'is-active' : '') + '" data-wptarget="wallpaperHome">Home Screen</button>' +
        '<button class="sky-segment__btn ' + (wpTarget === 'wallpaperLock' ? 'is-active' : '') + '" data-wptarget="wallpaperLock">Lock Screen</button>' +
      '</div>' +
      '<div class="wallpaper-grid">' +
        Sky.State.WALLPAPERS.map(function (wp) {
          return '<div class="wallpaper-swatch wp-' + wp + ' ' + (current === wp ? 'is-selected' : '') + '" data-pick-wp="' + wp + '">' +
            '<span class="wallpaper-swatch__name">' + wp + '</span>' +
          '</div>';
        }).join('') +
      '</div>'
    );
  }

  function renderFrames(s) {
    return (
      '<div class="sky-card" style="padding:14px;">' +
        '<div style="font-size:12px;color:var(--sky-muted);margin-bottom:12px;">Pilih warna bezel rangka Sky Series (16 variasi):</div>' +
        '<div class="frame-swatch-grid">' +
          Sky.State.FRAME_COLORS.map(function (f) {
            return '<button class="frame-swatch ' + (s.settings.frameColor === f.id ? 'is-selected' : '') + '" style="background:' + f.swatch + ';" title="' + f.id + '" data-pick-frame="' + f.id + '"></button>';
          }).join('') +
        '</div>' +
      '</div>'
    );
  }

  function renderAbout(s) {
    return (
      '<div class="sky-card">' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">Model</span><strong>' + Sky.State.escapeHtml(s.device.model) + '</strong></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">OS Version</span><span>' + Sky.State.escapeHtml(s.device.osVersion) + '</span></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">Carrier</span><span>' + Sky.State.escapeHtml(s.device.carrier) + '</span></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">Phone Number</span><span class="tabular">' + Sky.State.escapeHtml(s.device.phoneNumber) + '</span></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">IMEI</span><span class="tabular" style="font-size:12px;">' + Sky.State.escapeHtml(s.device.imei) + '</span></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">SIM Serial</span><span class="tabular" style="font-size:12px;">' + Sky.State.escapeHtml(s.device.simSerial) + '</span></div>' +
        '<div class="sky-list-row"><span style="color:var(--sky-muted);">Bridge Runtime</span><strong style="color:var(--sky-app-accent);">' + Sky.State.escapeHtml(Sky.Bridge.getMode()) + '</strong></div>' +
      '</div>'
    );
  }

  function render(container) {
    var s = Sky.State.get();
    var titles = { main: 'Settings', wallpapers: 'Wallpapers', frame: 'Phone Frame', about: 'About' };
    var body = subPage === 'wallpapers' ? renderWallpapers(s)
      : (subPage === 'frame' ? renderFrames(s)
      : (subPage === 'about' ? renderAbout(s) : renderMain(s)));

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          (subPage !== 'main'
            ? '<button class="app-icon-btn" data-spage="main">' + Sky.Icons.ui('back', 18) + '</button><h1 class="app-header__title--sm">' + titles[subPage] + '</h1><div style="width:34px;"></div>'
            : '<h1 class="app-header__title">Settings</h1>') +
        '</div>' +
        '<div class="app-content scroll-y">' + body + '</div>' +
      '</div>';

    var scaleInp = container.querySelector('#st-scale');
    if (scaleInp) {
      scaleInp.addEventListener('input', function (e) {
        var val = Number(e.target.value);
        var lbl = container.querySelector('#st-scale-val');
        if (lbl) lbl.textContent = val + '%';
        document.documentElement.style.setProperty('--phone-scale', String(val / 100));
      });
      scaleInp.addEventListener('change', function (e) {
        Sky.State.updateSettings({ scale: Number(e.target.value) / 100 });
      });
    }
    var brightInp = container.querySelector('#st-bright');
    if (brightInp) {
      brightInp.addEventListener('input', function (e) {
        var val = Number(e.target.value);
        var lbl = container.querySelector('#st-bright-val');
        if (lbl) lbl.textContent = val + '%';
        var ratio = 0.45 + (Math.max(10, Math.min(100, val)) / 100) * 0.55;
        document.documentElement.style.setProperty('--phone-brightness', ratio.toFixed(2));
      });
      brightInp.addEventListener('change', function (e) {
        Sky.State.updateSettings({ brightness: Number(e.target.value) });
      });
    }

    container.onclick = function (e) {
      var swUi = e.target.closest('[data-switch-ui]');
      if (swUi) {
        var targetUi = Number(swUi.getAttribute('data-switch-ui')) || 0;
        if (targetUi === 1) return;
        Sky.Bridge.emit('phone:switch_ui', targetUi);
        return;
      }

      var sp = e.target.closest('[data-spage]');
      if (sp) {
        subPage = sp.getAttribute('data-spage');
        render(container);
        return;
      }

      var tog = e.target.closest('[data-stoggle]');
      if (tog) {
        var key = tog.getAttribute('data-stoggle');
        var patch = {};
        patch[key] = !Sky.State.get().settings[key];
        Sky.State.updateSettings(patch);
        return;
      }

      var th = e.target.closest('[data-set-theme]');
      if (th) {
        Sky.State.updateSettings({ theme: th.getAttribute('data-set-theme') });
        return;
      }

      var wpt = e.target.closest('[data-wptarget]');
      if (wpt) {
        wpTarget = wpt.getAttribute('data-wptarget');
        render(container);
        return;
      }

      var pickWp = e.target.closest('[data-pick-wp]');
      if (pickWp) {
        var p = {};
        p[wpTarget] = pickWp.getAttribute('data-pick-wp');
        Sky.State.updateSettings(p);
        return;
      }

      var pickFrame = e.target.closest('[data-pick-frame]');
      if (pickFrame) {
        Sky.State.updateSettings({ frameColor: pickFrame.getAttribute('data-pick-frame') });
        return;
      }

      var act = e.target.closest('[data-sact]');
      if (act && act.getAttribute('data-sact') === 'reset') {
        Sky.State.resetFactory();
      }
    };
  }

  Sky.Router.register('settings', {
    render: render,
    onDestroy: function () { subPage = 'main'; }
  });
})(window);
