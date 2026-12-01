/* ==========================================================================
   Sky Series Smartphone — App Router & Lifecycle Manager
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var registry = {};
  var hostEl = null;

  var DARK_ONLY_APPS = {
    banking: true,
    camera: true,
    weather: true,
    calculator: true,
    radio: true
  };

  function getHost() {
    if (!hostEl) hostEl = document.getElementById('app-host');
    return hostEl;
  }

  function syncChromeContrast() {
    var state = Sky.State.get();
    var statusBar = document.getElementById('status-bar');
    var homeBar = document.getElementById('home-indicator-bar');
    if (!statusBar || !homeBar || !state) return;

    var isAppOpen = Boolean(state.activeApp) && !state.locked && !state.controlCenterOpen;
    var isLightApp = isAppOpen && state.settings.theme === 'light' && !DARK_ONLY_APPS[state.activeApp.id];

    statusBar.classList.toggle('is-light-surface', isLightApp);
    homeBar.classList.toggle('is-dark-bar', isLightApp);
  }

  Sky.Router = {
    register: function (appId, moduleObj) {
      registry[appId] = moduleObj;
    },

    open: function (appId, params) {
      var mod = registry[appId];
      if (!mod) {
        console.warn('[Router] Unknown app:', appId);
        return;
      }
      var state = Sky.State.get();
      if (state.editMode) {
        Sky.State.mutate(function (s) { s.editMode = false; }, 'home');
      }
      if (state.controlCenterOpen) {
        Sky.State.mutate(function (s) { s.controlCenterOpen = false; }, 'cc');
      }
      if (state.locked) {
        Sky.State.mutate(function (s) { s.locked = false; s.passcodePrompt = false; }, 'lock');
      }

      if (state.activeApp && registry[state.activeApp.id] && typeof registry[state.activeApp.id].onDestroy === 'function') {
        try { registry[state.activeApp.id].onDestroy(); } catch (e) {}
      }

      Sky.State.mutate(function (s) {
        s.activeApp = { id: appId, params: params || {} };
        s.islandExpanded = false;
      }, 'router');

      var host = getHost();
      if (!host) return;
      host.classList.remove('is-empty');
      host.innerHTML = '';

      var wrapper = document.createElement('div');
      wrapper.className = 'anim-app-enter';
      wrapper.style.width = '100%';
      wrapper.style.height = '100%';
      host.appendChild(wrapper);

      try {
        mod.render(wrapper, params || {});
      } catch (err) {
        console.error('[Router] Render failed for ' + appId, err);
        wrapper.innerHTML =
          '<div class="app-shell"><div class="sky-error-state" style="margin:auto;">' +
          '<div class="sky-error-state__icon">' + Sky.Icons.ui('alert', 24) + '</div>' +
          '<h4>Gagal memuat aplikasi</h4><p>' + Sky.State.escapeHtml(err.message) + '</p>' +
          '<button class="sky-btn sky-btn--primary" id="err-go-home">Kembali ke Home</button></div></div>';
        var btn = wrapper.querySelector('#err-go-home');
        if (btn) btn.addEventListener('click', function () { Sky.Router.goHome(); });
      }

      if (Sky.Audio) Sky.Audio.tap();
      syncChromeContrast();
    },

    rerender: function () {
      var state = Sky.State.get();
      if (!state || !state.activeApp) {
        syncChromeContrast();
        return;
      }
      var mod = registry[state.activeApp.id];
      var host = getHost();
      if (!mod || !host) return;
      host.innerHTML = '';
      var wrapper = document.createElement('div');
      wrapper.style.width = '100%';
      wrapper.style.height = '100%';
      host.appendChild(wrapper);
      mod.render(wrapper, state.activeApp.params || {});
      syncChromeContrast();
    },

    onTick: function () {
      var state = Sky.State.get();
      if (!state || !state.activeApp) return;
      var mod = registry[state.activeApp.id];
      if (mod && typeof mod.onTick === 'function') {
        try { mod.onTick(); } catch (e) {}
      }
    },

    goHome: function () {
      var state = Sky.State.get();
      if (!state) return;

      if (state.activeCall && !state.activeCall.minimized && state.activeCall.status !== 'incoming') {
        Sky.State.mutate(function (s) { s.activeCall.minimized = true; }, 'call');
      }

      if (state.activeApp && registry[state.activeApp.id] && typeof registry[state.activeApp.id].onDestroy === 'function') {
        try { registry[state.activeApp.id].onDestroy(); } catch (e) {}
      }

      Sky.State.mutate(function (s) {
        s.activeApp = null;
        s.controlCenterOpen = false;
        s.islandExpanded = false;
      }, 'router');

      var host = getHost();
      if (host) {
        host.innerHTML = '';
        host.classList.add('is-empty');
      }
      syncChromeContrast();
    },

    syncChromeContrast: syncChromeContrast
  };
})(window);
