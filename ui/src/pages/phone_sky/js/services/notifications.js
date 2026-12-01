/* ==========================================================================
   Notification Center & Top Push Banner Service
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var hideTimers = {};

  function showBanner(notif) {
    var host = document.getElementById('notif-banner-host');
    if (!host) return;

    var state = Sky.State.get();
    if (state && state.settings && state.settings.focusMode) return;

    var el = document.createElement('div');
    el.className = 'notif-banner';
    el.innerHTML =
      '<div class="notif-banner__icon">' + Sky.Icons.app(notif.appId || 'notifications', 36) + '</div>' +
      '<div class="notif-banner__body">' +
        '<div class="notif-banner__head">' +
          '<span class="notif-banner__title">' + Sky.State.escapeHtml(notif.title) + '</span>' +
          '<span class="notif-banner__time">now</span>' +
        '</div>' +
        '<div class="notif-banner__text">' + Sky.State.escapeHtml(notif.body) + '</div>' +
      '</div>';

    el.addEventListener('click', function () {
      if (el.parentNode) el.parentNode.removeChild(el);
      if (notif.appId && Sky.Router) {
        Sky.Router.open(notif.appId);
      }
    });

    // Keep max 2 banners visible simultaneously
    while (host.children.length >= 2) {
      host.removeChild(host.lastChild);
    }
    host.insertBefore(el, host.firstChild);

    hideTimers[notif.id] = global.setTimeout(function () {
      if (el.parentNode) el.parentNode.removeChild(el);
      delete hideTimers[notif.id];
    }, 4200);
  }

  Sky.Notifications = {
    push: function (payload) {
      var item = {
        id: 'nt-' + Date.now() + '-' + Math.floor(Math.random() * 1000),
        appId: payload.appId || 'notifications',
        title: payload.title || 'SkyOS',
        body: payload.body || '',
        timestamp: 'Just now'
      };
      Sky.State.mutate(function (s) {
        s.notifications.unshift(item);
        if (s.notifications.length > 30) s.notifications.pop();
      }, 'notifications');

      if (Sky.Audio) Sky.Audio.notify();
      showBanner(item);
    },

    remove: function (id) {
      Sky.State.mutate(function (s) {
        s.notifications = s.notifications.filter(function (n) { return n.id !== id; });
      }, 'notifications');
    },

    clearAll: function () {
      Sky.State.mutate(function (s) {
        s.notifications = [];
      }, 'notifications');
    }
  };
})(window);
