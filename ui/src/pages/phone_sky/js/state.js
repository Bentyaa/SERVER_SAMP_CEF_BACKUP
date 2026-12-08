/* ==========================================================================
   Sky Series Smartphone — Centralized Reactive State Store
   Manages Mock/CEF Data, Settings Persistence, Badges & Background Tickers
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var STORAGE_KEY = 'sky_series_phone_prefs_v2';

  // Aplikasi Terpadu Kota Impian (Dock 4 + Grid 8 Native)
  var APP_CATALOG = [
    { id: 'phone', name: 'Telepon', category: 'Komunikasi', core: true, dock: true },
    { id: 'messages', name: 'Pesan', category: 'Komunikasi', core: true, dock: true },
    { id: 'banking', name: 'M-Banking', category: 'Keuangan', core: true, dock: true },
    { id: 'settings', name: 'Pengaturan', category: 'Sistem', core: true, dock: true },
    { id: 'social', name: 'Kicau & Iklan', category: 'Sosial', core: true, dock: false },
    { id: 'services', name: 'Layanan Kota', category: 'Darurat', core: true, dock: false },
    { id: 'maps', name: 'Maps GPS', category: 'Navigasi', core: true, dock: false },
    { id: 'calculator', name: 'Kalkulator', category: 'Utilitas', core: true, dock: false },
    { id: 'garage', name: 'Garasi', category: 'Kendaraan', core: true, dock: false },
    { id: 'ride', name: 'Ojek & GoPay', category: 'Transportasi', core: true, dock: false },
    { id: 'airdrop', name: 'Airdrop', category: 'Berbagi', core: true, dock: false },
    { id: 'contacts_plus', name: 'Kontak+', category: 'Komunikasi', core: true, dock: false }
  ];

  var WALLPAPERS = [
    'midnight', 'aurora', 'ember', 'ocean', 'sunrise', 'violet',
    'forest', 'cobalt', 'rose', 'sand', 'graphite', 'prism'
  ];

  var FRAME_COLORS = [
    { id: 'black', swatch: '#1d1e22' },
    { id: 'white', swatch: '#e5e6ec' },
    { id: 'graphite', swatch: '#4a4c54' },
    { id: 'blue', swatch: '#284c7c' },
    { id: 'green', swatch: '#2a5a44' },
    { id: 'lavender', swatch: '#9c8dca' },
    { id: 'red', swatch: '#b52828' },
    { id: 'orange', swatch: '#d6782a' },
    { id: 'yellow', swatch: '#dcbb48' },
    { id: 'lime', swatch: '#7db73c' },
    { id: 'teal', swatch: '#28818a' },
    { id: 'cyan', swatch: '#3aa4d1' },
    { id: 'purple', swatch: '#643a8a' },
    { id: 'pink', swatch: '#d16a93' },
    { id: 'gold', swatch: '#d4b780' },
    { id: 'rgb', swatch: 'linear-gradient(135deg,#ff375f,#0a84ff,#30d158)' }
  ];

  var state = null;
  var listeners = [];
  var tickTimer = null;

  function loadSavedPrefs() {
    try {
      var raw = global.localStorage.getItem(STORAGE_KEY);
      return raw ? JSON.parse(raw) : null;
    } catch (e) {
      return null;
    }
  }

  function savePrefs() {
    if (!state) return;
    try {
      var payload = {
        settings: state.settings,
        installedOptionalApps: state.installedOptionalApps,
        notes: state.notes,
        alarms: state.clock ? state.clock.alarms : [],
        markers: state.gps ? state.gps.markers : []
      };
      global.localStorage.setItem(STORAGE_KEY, JSON.stringify(payload));
    } catch (e) {}
  }

  function emitChange(scope) {
    for (var i = 0; i < listeners.length; i++) {
      try {
        listeners[i](state, scope || 'all');
      } catch (err) {
        console.error('[State] Listener error:', err);
      }
    }
  }

  function pad2(n) {
    return n < 10 ? '0' + n : String(n);
  }

  function formatDuration(sec) {
    var s = Math.max(0, Math.floor(sec || 0));
    var m = Math.floor(s / 60);
    var r = s % 60;
    return pad2(m) + ':' + pad2(r);
  }

  function startTicker() {
    if (tickTimer) global.clearInterval(tickTimer);
    tickTimer = global.setInterval(function () {
      if (!state) return;
      var ticked = false;

      if (state.activeCall && state.activeCall.status === 'connected') {
        state.activeCall.duration += 1;
        ticked = true;
      }

      if (state.timer.running) {
        if (state.timer.remaining > 0) {
          state.timer.remaining -= 1;
          ticked = true;
          if (state.timer.remaining === 0) {
            state.timer.running = false;
            if (Sky.Notifications) {
              Sky.Notifications.push({
                appId: 'clock',
                title: 'Timer Selesai',
                body: 'Hitung mundur timer Anda telah selesai.'
              });
            }
          }
        }
      }

      if (state.stopwatch.running) {
        state.stopwatch.elapsed += 1;
        ticked = true;
      }

      if (state.musicPlayer.playing && state.music && state.music.tracks.length > 0) {
        var track = state.music.tracks[state.musicPlayer.currentIndex] || state.music.tracks[0];
        state.musicPlayer.progress += 1;
        if (state.musicPlayer.progress >= track.duration) {
          state.musicPlayer.progress = 0;
          state.musicPlayer.currentIndex = (state.musicPlayer.currentIndex + 1) % state.music.tracks.length;
        }
        ticked = true;
      }

      if (ticked) {
        emitChange('tick');
      }
    }, 1000);
  }

  Sky.State = {
    APP_CATALOG: APP_CATALOG,
    WALLPAPERS: WALLPAPERS,
    FRAME_COLORS: FRAME_COLORS,

    init: function (initialData) {
      var saved = loadSavedPrefs();
      state = JSON.parse(JSON.stringify(initialData));

      if (saved && saved.settings) {
        Object.assign(state.settings, saved.settings);
      }
      if (saved && Array.isArray(saved.installedOptionalApps)) {
        state.installedOptionalApps = saved.installedOptionalApps;
      }
      if (saved && Array.isArray(saved.notes)) {
        state.notes = saved.notes;
      }
      if (saved && Array.isArray(saved.alarms) && state.clock) {
        state.clock.alarms = saved.alarms;
      }
      if (saved && Array.isArray(saved.markers) && state.gps) {
        state.gps.markers = saved.markers;
      }

      // Runtime shell state
      state.visible = true;
      state.locked = true;
      state.passcodePrompt = false;
      state.controlCenterOpen = false;
      state.homePage = 1;
      state.editMode = false;
      state.activeApp = null;
      state.activeCall = null;
      state.islandExpanded = false;
      state.timer = { total: 180, remaining: 180, running: false };
      state.stopwatch = { elapsed: 0, running: false, laps: [] };
      state.musicPlayer = { currentIndex: 0, playing: false, progress: 42 };
      state.calcHistory = [];

      startTicker();
      emitChange('init');
      return state;
    },

    get: function () {
      return state;
    },

    subscribe: function (fn) {
      listeners.push(fn);
      return function () {
        listeners = listeners.filter(function (item) { return item !== fn; });
      };
    },

    mutate: function (updater, scope, persist) {
      if (!state) return;
      updater(state);
      if (persist) savePrefs();
      emitChange(scope || 'all');
    },

    updateSettings: function (patch) {
      if (!state) return;
      Object.assign(state.settings, patch);
      savePrefs();
      if (Sky.Bridge) {
        Sky.Bridge.emit('phone:settings:save', state.settings);
      }
      emitChange('settings');
    },

    resetFactory: function () {
      try { global.localStorage.removeItem(STORAGE_KEY); } catch (e) {}
      Sky.loadMockData().then(function (fresh) {
        Sky.State.init(fresh);
        state.locked = false;
        if (Sky.Router) Sky.Router.goHome();
        emitChange('all');
      });
    },

    getBadges: function () {
      if (!state) return {};
      var localSms = (state.messages || []).reduce(function (acc, t) { return acc + (t.unread || 0); }, 0);
      var p2cUnread = (global.KotaPhoneP2C && global.KotaPhoneP2C.computeUnreadTotal)
        ? global.KotaPhoneP2C.computeUnreadTotal(global.KotaPhoneP2C.getState().server)
        : 0;
      var unreadSms = Math.max(localSms, p2cUnread);
      var missedCalls = (state.recents || []).filter(function (r) { return r.missed; }).length;
      return {
        messages: unreadSms,
        contacts_plus: unreadSms,
        phone: missedCalls,
        notifications: (state.notifications || []).length
      };
    },

    getInstalledApps: function () {
      if (!state) return [];
      var opt = state.installedOptionalApps || [];
      return APP_CATALOG.filter(function (app) {
        return app.core || opt.indexOf(app.id) !== -1;
      });
    },

    formatClock: function () {
      if (!state || !state.device || !state.device.time) return '21:42';
      return pad2(state.device.time.hour) + ':' + pad2(state.device.time.minute);
    },

    formatDuration: formatDuration,

    formatMoney: function (n) {
      var val = Number(n || 0);
      var sign = val < 0 ? '-' : '';
      return sign + '$' + Math.abs(val).toLocaleString('en-US');
    },

    getInitials: function (name) {
      if (!name) return '#';
      var parts = String(name).trim().split(/\s+/);
      if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
      return (parts[0][0] + parts[1][0]).toUpperCase();
    },

    escapeHtml: function (str) {
      return String(str == null ? '' : str)
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;')
        .replace(/'/g, '&#39;');
    }
  };
})(window);
