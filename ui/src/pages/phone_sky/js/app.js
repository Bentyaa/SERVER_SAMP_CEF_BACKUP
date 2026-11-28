/* ==========================================================================
   Sky Series Smartphone — Main Shell Controller & SA-MP CEF Lifecycle
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var volHudTimer = null;

  function applyResponsiveScale() {
    var state = Sky.State.get();
    var userScale = state && state.settings ? Number(state.settings.scale || 1) : 1;
    var vh = global.innerHeight || 900;
    var vw = global.innerWidth || 1280;
    var maxScaleH = (vh - 36) / 844;
    var maxScaleW = (vw - 36) / 390;
    var safeScale = Math.min(userScale, maxScaleH, maxScaleW, 1.15);
    safeScale = Math.max(0.55, Number(safeScale.toFixed(3)));
    document.documentElement.style.setProperty('--phone-scale', String(safeScale));
  }

  function renderStatusBar() {
    var s = Sky.State.get();
    var timeEl = document.getElementById('sb-time');
    var sigEl = document.getElementById('sb-signal');
    var wifiEl = document.getElementById('sb-wifi');
    var batPct = document.getElementById('sb-bat-pct');
    var batFill = document.getElementById('sb-bat-fill');
    if (!s || !timeEl) return;

    var inCall = Boolean(s.activeCall && s.activeCall.status === 'connected');
    timeEl.textContent = inCall ? Sky.State.formatDuration(s.activeCall.duration) : Sky.State.formatClock();
    timeEl.classList.toggle('is-in-call', inCall);

    if (sigEl) {
      sigEl.innerHTML = s.settings.airplaneMode
        ? Sky.Icons.ui('plane', 13)
        : (s.settings.cellular ? Sky.Icons.ui('signal', 13) : '<span style="opacity:.4;">✕</span>');
    }
    if (wifiEl) {
      wifiEl.innerHTML = (!s.settings.airplaneMode && s.settings.wifi) ? Sky.Icons.ui('wifi', 13) : '';
    }
    if (batPct) batPct.textContent = s.device.battery + '%';
    if (batFill) {
      batFill.style.width = Math.max(8, Math.min(100, s.device.battery)) + '%';
      batFill.classList.toggle('is-low', s.device.battery <= 20);
    }
  }

  function applyShellVisuals() {
    var s = Sky.State.get();
    var appEl = document.getElementById('phone-app');
    var frameEl = document.getElementById('phone-frame');
    var wpEl = document.getElementById('phone-wallpaper');
    if (!s || !appEl || !frameEl || !wpEl) return;

    appEl.classList.toggle('is-hidden', !s.visible);
    appEl.setAttribute('data-theme', s.settings.theme === 'light' ? 'light' : 'dark');
    appEl.classList.toggle('phone-app--performance', Boolean(s.settings.performanceMode));
    frameEl.setAttribute('data-frame', s.settings.frameColor || 'black');

    var activeWp = s.locked ? s.settings.wallpaperLock : s.settings.wallpaperHome;
    wpEl.className = 'phone-wallpaper wp-' + (activeWp || 'aurora');

    var brightnessRatio = 0.45 + (Math.max(10, Math.min(100, s.settings.brightness || 88)) / 100) * 0.55;
    document.documentElement.style.setProperty('--phone-brightness', brightnessRatio.toFixed(2));
    applyResponsiveScale();
  }

  function showVolumeHud() {
    var hud = document.getElementById('volume-hud');
    var fill = document.getElementById('volume-hud-fill');
    var icon = document.getElementById('volume-hud-icon');
    var s = Sky.State.get();
    if (!hud || !fill || !s) return;

    var pct = s.settings.muted ? 0 : s.settings.volume;
    fill.style.height = pct + '%';
    if (icon) icon.innerHTML = Sky.Icons.ui(s.settings.muted ? 'volumeOff' : 'volume', 13);

    hud.classList.add('is-visible');
    if (volHudTimer) global.clearTimeout(volHudTimer);
    volHudTimer = global.setTimeout(function () {
      hud.classList.remove('is-visible');
    }, 1500);
  }

  function bindHardwareAndShell() {
    // Status Bar Interactions
    var sbLeft = document.getElementById('status-bar-left');
    var sbRight = document.getElementById('status-bar-right');
    var homeBar = document.getElementById('home-indicator-zone');

    if (sbLeft) {
      sbLeft.addEventListener('click', function () {
        var s = Sky.State.get();
        if (s.activeCall && s.activeCall.minimized) {
          Sky.State.mutate(function (st) { st.activeCall.minimized = false; }, 'call');
        }
      });
    }

    if (sbRight) {
      sbRight.addEventListener('click', function () {
        Sky.State.mutate(function (st) {
          st.controlCenterOpen = !st.controlCenterOpen;
        }, 'cc');
      });
    }

    if (homeBar) {
      homeBar.addEventListener('click', function () {
        var s = Sky.State.get();
        if (s.locked) {
          Sky.LockScreen.unlock(null);
        } else if (s.controlCenterOpen) {
          Sky.State.mutate(function (st) { st.controlCenterOpen = false; }, 'cc');
        } else {
          Sky.Router.goHome();
        }
      });
    }

    // Hardware Side Buttons
    var btnMute = document.getElementById('hw-mute');
    var btnVolUp = document.getElementById('hw-vol-up');
    var btnVolDown = document.getElementById('hw-vol-down');
    var btnPower = document.getElementById('hw-power');

    if (btnMute) {
      btnMute.addEventListener('click', function () {
        var s = Sky.State.get();
        Sky.State.updateSettings({ muted: !s.settings.muted });
        showVolumeHud();
      });
    }
    if (btnVolUp) {
      btnVolUp.addEventListener('click', function () {
        var s = Sky.State.get();
        Sky.State.updateSettings({ volume: Math.min(100, (s.settings.volume || 0) + 10), muted: false });
        if (Sky.Audio) Sky.Audio.tap();
        showVolumeHud();
      });
    }
    if (btnVolDown) {
      btnVolDown.addEventListener('click', function () {
        var s = Sky.State.get();
        var next = Math.max(0, (s.settings.volume || 0) - 10);
        Sky.State.updateSettings({ volume: next, muted: next === 0 });
        if (Sky.Audio) Sky.Audio.tap();
        showVolumeHud();
      });
    }
    if (btnPower) {
      btnPower.addEventListener('click', function () {
        var s = Sky.State.get();
        if (Sky.Audio) Sky.Audio.lock();
        if (!s.locked) {
          Sky.Router.goHome();
          Sky.State.mutate(function (st) { st.locked = true; st.passcodePrompt = false; }, 'lock');
        } else {
          Sky.Bridge.emit('phone:close', 'power');
          if (Sky.Bridge.isCef()) {
            Sky.State.mutate(function (st) { st.visible = false; }, 'shell');
          } else {
            Sky.LockScreen.unlock(null);
          }
        }
      });
    }

    // ESC key support (standard SA-MP CEF close behavior)
    document.addEventListener('keydown', function (e) {
      if (e.key === 'Escape') {
        var s = Sky.State.get();
        if (!s || !s.visible) return;
        if (s.controlCenterOpen) {
          Sky.State.mutate(function (st) { st.controlCenterOpen = false; }, 'cc');
        } else if (s.activeApp) {
          Sky.Router.goHome();
        } else {
          Sky.Bridge.emit('phone:close', 'esc');
          if (Sky.Bridge.isCef()) {
            Sky.State.mutate(function (st) { st.visible = false; }, 'shell');
          }
        }
      }
    });

    global.addEventListener('resize', applyResponsiveScale);
  }

  function bindBridgeEvents() {
    var B = Sky.Bridge;

    B.on('phone:visibility', function (vis) {
      Sky.State.mutate(function (st) { st.visible = Boolean(vis); }, 'shell');
    });

    // Built-in cef.inc escape menu event
    B.on('cef:escape_menu', function (menuVisible) {
      if (menuVisible) {
        Sky.Bridge.emit('phone:close', 'esc');
        Sky.State.mutate(function (st) { st.visible = false; }, 'shell');
      }
    });

    B.on('phone:init', function (payload) {
      if (payload && typeof payload === 'object') {
        Sky.State.mutate(function (st) {
          if (payload.device) Object.assign(st.device, payload.device);
          if (payload.contacts) st.contacts = payload.contacts;
          if (payload.messages) st.messages = payload.messages;
          if (payload.banking) Object.assign(st.banking, payload.banking);
          if (payload.gps) Object.assign(st.gps, payload.gps);
          if (payload.weather) Object.assign(st.weather, payload.weather);
          if (payload.gallery) st.gallery = payload.gallery;
          if (payload.radio) Object.assign(st.radio, payload.radio);
        }, 'all');
      }
    });

    B.on('phone:syncTime', function (data) {
      if (!data) return;
      Sky.State.mutate(function (st) {
        if (typeof data.hour === 'number') st.device.time.hour = data.hour;
        if (typeof data.minute === 'number') st.device.time.minute = data.minute;
        if (data.day) st.device.time.day = data.day;
        if (data.date) st.device.time.date = data.date;
        if (typeof data.battery === 'number') st.device.battery = data.battery;
        if (typeof data.signal === 'number') st.device.signal = data.signal;
      }, 'shell');
    });

    B.on('phone:syncLocation', function (loc) {
      if (!loc) return;
      Sky.State.mutate(function (st) {
        Object.assign(st.gps.player, loc);
      }, 'maps');
    });

    B.on('phone:call:incoming', function (data) {
      if (!data) return;
      var s = Sky.State.get();
      if (s.settings.airplaneMode) return;
      Sky.State.mutate(function (st) {
        st.visible = true;
        st.activeCall = {
          callId: data.callId || ('call-' + Date.now()),
          number: data.number || 'Unknown',
          name: data.name || data.number || 'Unknown Caller',
          direction: 'incoming',
          status: 'incoming',
          duration: 0,
          muted: false,
          speaker: false,
          hold: false,
          minimized: false
        };
      }, 'call');
      if (Sky.Audio) Sky.Audio.startRingtone();
    });

    B.on('phone:call:connected', function (data) {
      if (Sky.Audio) Sky.Audio.stopRingtone();
      Sky.State.mutate(function (st) {
        if (st.activeCall) {
          st.activeCall.status = 'connected';
          st.activeCall.duration = 0;
        }
      }, 'call');
    });

    B.on('phone:call:ended', function () {
      if (Sky.PhoneActions) Sky.PhoneActions.finalizeCall('ended');
    });

    B.on('phone:sms:received', function (msg) {
      if (!msg) return;
      Sky.State.mutate(function (st) {
        var thread = st.messages.find(function (t) { return t.number === msg.number; });
        var item = {
          id: msg.id || ('m-' + Date.now()),
          sender: 'them',
          text: msg.text || '',
          timestamp: msg.timestamp || Sky.State.formatClock(),
          attachment: msg.attachment || null
        };
        if (thread) {
          thread.messages.push(item);
          thread.unread = (thread.unread || 0) + 1;
          st.messages = [thread].concat(st.messages.filter(function (t) { return t.id !== thread.id; }));
        } else {
          st.messages.unshift({
            id: 't-' + Date.now(),
            number: msg.number || 'Unknown',
            name: msg.name || msg.number || 'Unknown',
            unread: 1,
            messages: [item]
          });
        }
      }, 'messages');

      Sky.Notifications.push({
        appId: 'messages',
        title: msg.name || msg.number || 'New Message',
        body: msg.text || 'Attachment received'
      });
    });

    B.on('phone:bank:update', function (data) {
      if (!data) return;
      Sky.State.mutate(function (st) {
        if (typeof data.balance === 'number') st.banking.balance = data.balance;
        if (typeof data.cash === 'number') st.banking.cash = data.cash;
        if (data.transaction) st.banking.transactions.unshift(data.transaction);
        if (Array.isArray(data.transactions)) st.banking.transactions = data.transactions;
      }, 'banking');
    });

    B.on('phone:notify', function (data) {
      if (data) Sky.Notifications.push(data);
    });
  }

  function bootstrap() {
    Sky.Bridge.init();
    Sky.loadMockData().then(function (data) {
      Sky.State.init(data);

      Sky.DynamicIsland.init();
      Sky.ControlCenter.init();
      Sky.LockScreen.init();
      Sky.Home.init();
      bindHardwareAndShell();
      bindBridgeEvents();

      Sky.State.subscribe(function (state, scope) {
        applyShellVisuals();
        renderStatusBar();
        Sky.DynamicIsland.render();
        Sky.ControlCenter.render();
        Sky.LockScreen.render();
        if (Sky.PhoneActions && typeof Sky.PhoneActions.renderCallOverlay === 'function') {
          Sky.PhoneActions.renderCallOverlay();
        }
        if (scope === 'tick') {
          Sky.Router.onTick();
          return;
        }
        Sky.Home.render();
        if (scope === 'settings' || scope === 'messages' || scope === 'banking' || scope === 'notifications' || scope === 'maps' || scope === 'music' || scope === 'all' || (scope === 'call' && state.activeApp && state.activeApp.id === 'phone')) {
          Sky.Router.rerender();
        } else {
          Sky.Router.syncChromeContrast();
        }
      });

      // Initial render pass
      applyShellVisuals();
      renderStatusBar();
      Sky.DynamicIsland.render();
      Sky.ControlCenter.render();
      Sky.LockScreen.render();
      Sky.Home.render();

      Sky.Bridge.emit('phone:ready', {
        version: '1.0.0',
        runtime: Sky.Bridge.getMode()
      });
    });
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', bootstrap);
  } else {
    bootstrap();
  }
})(window);
