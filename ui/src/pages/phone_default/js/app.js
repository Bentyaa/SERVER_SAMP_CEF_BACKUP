/**
 * SA-MP CEF Smartphone Main Bootstrapper
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var toastTimer = null;

  function showToast(message) {
    var host = document.getElementById('toast-host');
    if (!host) return;
    host.innerHTML = '<div class="toast-pill">' + NS.Format.escapeHtml(message) + '</div>';
    clearTimeout(toastTimer);
    toastTimer = setTimeout(function () {
      host.innerHTML = '';
    }, 2200);
  }
  NS.Toast = showToast;

  function updatePhoneScale() {
    var vw = global.innerWidth || 1280;
    var vh = global.innerHeight || 720;
    var scaleH = (vh - 34) / 870;
    var scaleW = (vw - 34) / 420;
    var scale = Math.max(0.55, Math.min(1, scaleH, scaleW));
    document.documentElement.style.setProperty('--phone-scale', scale.toFixed(3));
  }

  function syncChrome() {
    var st = NS.State.get();
    var d = st.device || {};
    var root = document.getElementById('cef-root');
    var chassis = document.getElementById('iphone-chassis');
    var wpLayer = document.getElementById('wallpaper-layer');
    var brightEl = document.getElementById('brightness-overlay');
    var carrierEl = document.getElementById('status-carrier');
    var signalEl = document.getElementById('status-signal');
    var batEl = document.getElementById('status-battery');
    var batFill = document.getElementById('status-battery-fill');
    var locEl = document.getElementById('status-location-icon');

    if (root) root.classList.toggle('is-visible', Boolean(st.visible));

    if (chassis) {
      chassis.className = 'iphone-chassis case-' + (d.caseColor || 'purple');
    }

    if (wpLayer) {
      var wp = st.locked ? (d.lockWallpaper || d.wallpaper) : d.wallpaper;
      wpLayer.style.backgroundImage = wp ? 'url("' + wp + '")' : '';
    }

    if (brightEl) {
      var b = Math.max(10, Math.min(100, Number(d.brightness) || 100));
      brightEl.style.opacity = ((100 - b) / 140).toFixed(2);
    }

    if (carrierEl) carrierEl.textContent = d.airplaneMode ? 'OFF' : (d.carrier || 'EVO 5G');
    if (signalEl) signalEl.classList.toggle('is-airplane', Boolean(d.airplaneMode));
    if (locEl) locEl.innerHTML = NS.Icons.locationArrow(11);

    if (batEl && batFill) {
      var pct = Math.max(5, Math.min(100, Number(d.battery) || 83));
      batFill.style.width = pct + '%';
      batEl.classList.toggle('is-charging', Boolean(d.charging));
      batEl.classList.toggle('is-low', pct <= 20 && !d.charging);
    }

    if (NS.DynamicIsland) NS.DynamicIsland.render();
    if (NS.ControlCenter) NS.ControlCenter.render();
    if (NS.Notifications) NS.Notifications.renderCenter();
  }

  function tickClockAndMedia() {
    var now = NS.Format.formatClock();
    var statusTime = document.getElementById('status-time');
    if (statusTime) statusTime.textContent = now;
    var lockClock = document.getElementById('lock-clock-val');
    if (lockClock) lockClock.textContent = now;

    var st = NS.State.get();
    var needsDiRefresh = false;

    if (st.music && st.music.playing && st.music.tracks && st.music.tracks.length) {
      var tr = st.music.tracks[st.music.trackIndex || 0];
      st.music.elapsed = (st.music.elapsed || 0) + 1;
      if (st.music.elapsed >= tr.duration) {
        st.music.trackIndex = (st.music.trackIndex + 1) % st.music.tracks.length;
        st.music.elapsed = 0;
      }
      if (st.diMode === 'music-expanded') needsDiRefresh = true;
    }

    if (st.activeCall && st.activeCall.status === 'active') {
      needsDiRefresh = true;
      var callStatus = document.getElementById('active-call-status');
      if (callStatus && st.activeCall.startedAt) {
        callStatus.textContent = NS.Format.formatDuration(Math.floor((Date.now() - st.activeCall.startedAt) / 1000));
      }
    }

    if (needsDiRefresh && NS.DynamicIsland) NS.DynamicIsland.render();
  }

  function bindBridgeEvents() {
    var B = NS.Bridge;

    B.on('phone:init', function (payload) {
      NS.State.hydrate(payload);
      NS.Router.home();
    });

    B.on('phone:show', function (payload) {
      NS.State.patch({ visible: true }, 'visibility');
      B.setFocus(true);
      if (payload && payload.app) NS.Router.open(payload.app);
    });

    B.on('phone:hide', function () {
      NS.State.patch({ visible: false, controlCenterOpen: false, notifCenterOpen: false }, 'visibility');
      B.setFocus(false);
    });

    B.on('phone:call:incoming', function (payload) {
      var p = payload || {};
      var matched = NS.State.findContactByNumber(p.number);
      NS.State.patch({
        activeCall: {
          status: 'incoming',
          number: p.number || '-',
          name: p.name || (matched && matched.name) || 'Tidak Dikenal',
          avatar: p.avatar || (matched && matched.avatar) || 'assets/images/gallery/photo-03.jpg',
          startedAt: null,
          muted: false,
          speaker: false
        },
        diMode: 'call-expanded'
      }, 'call');
    });

    B.on('phone:call:connected', function () {
      var st = NS.State.get();
      if (st.activeCall) {
        st.activeCall.status = 'active';
        st.activeCall.startedAt = Date.now();
        NS.State.patch({ activeCall: st.activeCall, diMode: 'call-compact' }, 'call');
        if (NS.Router.getCurrent() === 'phone') NS.Router.refresh();
      }
    });

    B.on('phone:call:ended', function () {
      NS.State.patch({ activeCall: null, diMode: 'idle' }, 'call');
      if (NS.Router.getCurrent() === 'phone') NS.Router.refresh();
    });

    B.on('phone:message:receive', function (payload) {
      if (NS.MessagesActions) NS.MessagesActions.receiveMessage(payload);
      NS.Notifications.push({
        app: 'messages',
        title: (payload && (payload.contactName || payload.number)) || 'New Message',
        body: (payload && payload.text) || 'Sent a message',
        icon: 'assets/images/apps/messages.png'
      });
    });

    B.on('phone:bank:transferResult', function (res) {
      if (NS.BankingActions) NS.BankingActions.applyTransferResult(res);
    });

    B.on('phone:bank:update', function (payload) {
      if (!payload) return;
      if (payload.credit) {
        NS.BankingActions.receiveDeposit(payload.credit, payload.title, payload.account);
        NS.Notifications.push({
          app: 'banking',
          title: 'MasterCard Bank',
          body: 'Received ' + NS.Format.formatSignedCurrency(payload.credit) + ' — ' + (payload.title || 'Transfer'),
          icon: 'assets/images/apps/mastercard.png'
        });
      }
    });

    B.on('phone:notification:push', function (payload) {
      NS.Notifications.push(payload);
    });

    B.on('phone:weather:update', function (payload) {
      if (payload) {
        Object.assign(NS.State.get().weather, payload);
        NS.State.notify('weather');
        if (NS.Router.getCurrent() === 'home' || NS.Router.getCurrent() === 'weather') NS.Router.refresh();
      }
    });

    B.on('phone:gps:playerPos', function (payload) {
      if (payload && typeof payload.x === 'number' && typeof payload.y === 'number') {
        NS.State.get().maps.playerPos = { x: payload.x, y: payload.y };
        if (NS.Router.getCurrent() === 'maps') NS.Router.refresh();
      }
    });
  }

  function bindHardwareAndGestures() {
    var homeZone = document.getElementById('home-indicator-zone');
    if (homeZone) {
      homeZone.addEventListener('click', function () {
        var st = NS.State.get();
        var modal = document.getElementById('modal-root');
        if (modal && !modal.classList.contains('hidden')) {
          modal.classList.add('hidden');
          modal.innerHTML = '';
          return;
        }
        if (st.controlCenterOpen || st.notifCenterOpen) {
          NS.State.patch({ controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
          return;
        }
        if (st.locked) {
          NS.DynamicIsland.flashMode('unlock', 1100);
          NS.Router.home();
          return;
        }
        NS.Router.home();
      });
    }

    var powerBtn = document.getElementById('hw-power-btn');
    if (powerBtn) {
      powerBtn.addEventListener('click', function () {
        if (NS.State.get().locked) {
          NS.DynamicIsland.flashMode('unlock', 1100);
          NS.Router.home();
        } else {
          NS.DynamicIsland.flashMode('lock', 1400);
          NS.Router.lock();
        }
      });
    }

    var rightTrigger = document.getElementById('status-right-trigger');
    if (rightTrigger) {
      rightTrigger.addEventListener('click', function () {
        var st = NS.State.get();
        NS.State.patch({ controlCenterOpen: !st.controlCenterOpen, notifCenterOpen: false }, 'overlay');
      });
    }

    var leftTrigger = document.querySelector('.status-left');
    if (leftTrigger) {
      leftTrigger.addEventListener('click', function () {
        var st = NS.State.get();
        NS.State.patch({ notifCenterOpen: !st.notifCenterOpen, controlCenterOpen: false }, 'overlay');
      });
    }

    // Keyboard shortcuts (CEF-safe: ignore while typing in inputs)
    document.addEventListener('keydown', function (e) {
      var tag = (e.target && e.target.tagName) || '';
      var isTyping = tag === 'INPUT' || tag === 'TEXTAREA';

      if (e.key === 'Escape') {
        var modal = document.getElementById('modal-root');
        if (modal && !modal.classList.contains('hidden')) {
          modal.classList.add('hidden');
          modal.innerHTML = '';
          return;
        }
        var st = NS.State.get();
        if (st.controlCenterOpen || st.notifCenterOpen) {
          NS.State.patch({ controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
          return;
        }
        if (!NS.Bridge.isMock()) {
          NS.State.patch({ visible: false }, 'visibility');
          NS.Bridge.send('phone:close', {});
          NS.Bridge.setFocus(false);
        } else {
          NS.Router.home();
        }
      }

      if (!isTyping && (e.key === 'm' || e.key === 'M') && NS.Bridge.isMock()) {
        NS.State.patch({ visible: !NS.State.get().visible }, 'visibility');
      }
    });
  }

  function setupDevToolbar() {
    if (!NS.Bridge.isMock()) return;
    document.body.classList.add('dev-preview-bg');
    var bar = document.getElementById('dev-toolbar');
    if (!bar) return;
    bar.classList.remove('hidden');

    var toggleBtn = document.getElementById('dev-toggle-collapse');
    if (toggleBtn) {
      toggleBtn.addEventListener('click', function () {
        bar.classList.toggle('is-collapsed');
        toggleBtn.textContent = bar.classList.contains('is-collapsed') ? '+' : '−';
      });
    }

    bar.querySelectorAll('[data-sim]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var act = btn.getAttribute('data-sim');
        var st = NS.State.get();
        if (act === 'toggle-phone') {
          NS.State.patch({ visible: !st.visible }, 'visibility');
        } else if (act === 'lock') {
          if (st.locked) { NS.DynamicIsland.flashMode('unlock', 1100); NS.Router.home(); }
          else { NS.DynamicIsland.flashMode('lock', 1400); NS.Router.lock(); }
        } else if (act === 'incoming-call') {
          NS.Bridge.simulateIncoming('phone:call:incoming', { name: 'GRITDSGN', number: '1881', avatar: 'assets/images/gallery/photo-03.jpg' });
        } else if (act === 'incoming-sms') {
          NS.Bridge.simulateIncoming('phone:message:receive', { contactName: 'Jack Sun', number: '9110', text: 'LSPD dispatch: Meet near Pershing Square in 5 mins.' });
        } else if (act === 'bank-credit') {
          NS.Bridge.simulateIncoming('phone:bank:update', { credit: 2500, title: 'Bonus Payout', account: 'LS-9001' });
        } else if (act === 'toggle-music') {
          var nextMode = st.diMode === 'music-expanded' ? 'idle' : 'music-expanded';
          st.music.playing = nextMode === 'music-expanded';
          NS.State.patch({ diMode: nextMode }, 'music');
        } else if (act === 'charging') {
          var nextC = !st.device.charging;
          NS.State.patchDevice({ charging: nextC, battery: nextC ? 75 : 83 });
          if (nextC) NS.DynamicIsland.flashMode('power', 3200);
        } else if (act === 'control-center') {
          NS.State.patch({ controlCenterOpen: !st.controlCenterOpen, notifCenterOpen: false }, 'overlay');
        } else if (act === 'open-notif') {
          NS.State.patch({ notifCenterOpen: !st.notifCenterOpen, controlCenterOpen: false }, 'overlay');
        } else if (act === 'toggle-bg') {
          document.body.classList.toggle('dev-game-bg');
        }
      });
    });
  }

  function bootstrap() {
    updatePhoneScale();
    global.addEventListener('resize', updatePhoneScale);

    NS.Router.init(document.getElementById('screen-viewport'));
    NS.DynamicIsland.bindEvents();
    bindBridgeEvents();
    bindHardwareAndGestures();
    NS.State.subscribe('*', syncChrome);

    NS.Bridge.loadInitialData(function (data) {
      if (data) {
        NS.State.hydrate(data);
      } else {
        // Fallback default structure until SA-MP gamemode pushes `phone:init`
        NS.State.hydrate(NS.MockDataFallback);
      }
      setupDevToolbar();
      NS.Router.home();
      syncChrome();
      tickClockAndMedia();
      setInterval(tickClockAndMedia, 1000);
    });
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', bootstrap);
  } else {
    bootstrap();
  }
})(window);
