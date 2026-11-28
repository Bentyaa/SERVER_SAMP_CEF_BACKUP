/**
 * Notifications Center & Push Notification Banner System
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var bannerTimer = null;

  function push(payload) {
    var st = NS.State.get();
    var item = {
      id: NS.Format.uid('n'),
      app: (payload && payload.app) || 'home',
      title: (payload && payload.title) || 'Notification',
      body: (payload && payload.body) || '',
      time: 'now',
      icon: (payload && payload.icon) || 'assets/images/apps/messages.png'
    };

    st.notifications.unshift(item);
    if (st.notifications.length > 30) st.notifications.pop();
    NS.State.notify('notifications');

    if (st.device.notificationsEnabled === false || st.device.focusMode) {
      return;
    }

    var banner = document.getElementById('push-banner');
    if (!banner) return;
    var Fmt = NS.Format;

    banner.innerHTML =
      '<div class="push-banner-icon"><img src="' + Fmt.escapeHtml(item.icon) + '" alt=""></div>' +
      '<div class="push-banner-body">' +
        '<div class="push-banner-top">' +
          '<span class="push-banner-title">' + Fmt.escapeHtml(item.title) + '</span>' +
          '<span class="push-banner-time">now</span>' +
        '</div>' +
        '<div class="push-banner-text">' + Fmt.escapeHtml(item.body) + '</div>' +
      '</div>';

    banner.classList.remove('hidden');
    banner.onclick = function () {
      banner.classList.add('hidden');
      clearTimeout(bannerTimer);
      if (item.app && item.app !== 'home') {
        NS.State.patch({ locked: false }, 'overlay');
        NS.Router.open(item.app);
      }
    };

    clearTimeout(bannerTimer);
    bannerTimer = setTimeout(function () {
      banner.classList.add('hidden');
    }, 4200);
  }

  function renderCenter() {
    var el = document.getElementById('notification-center');
    if (!el) return;
    var st = NS.State.get();
    if (!st.notifCenterOpen) {
      el.classList.add('hidden');
      return;
    }

    var list = st.notifications || [];
    var Fmt = NS.Format;
    el.classList.remove('hidden');

    var itemsHtml = list.length ? list.map(function (n) {
      return (
        '<div class="lock-notif-card" data-nc-open="' + Fmt.escapeHtml(n.app) + '" data-nc-id="' + Fmt.escapeHtml(n.id) + '">' +
          '<div class="push-banner-icon"><img src="' + Fmt.escapeHtml(n.icon) + '" alt=""></div>' +
          '<div class="push-banner-body">' +
            '<div class="push-banner-top">' +
              '<span class="push-banner-title">' + Fmt.escapeHtml(n.title) + '</span>' +
              '<span class="push-banner-time">' + Fmt.escapeHtml(n.time) + '</span>' +
            '</div>' +
            '<div class="push-banner-text">' + Fmt.escapeHtml(n.body) + '</div>' +
          '</div>' +
        '</div>'
      );
    }).join('') : '<div class="app-empty-state"><h3>No Older Notifications</h3><p>You are all caught up.</p></div>';

    el.innerHTML =
      '<div class="nc-header">' +
        '<span class="nc-title">Notifications</span>' +
        '<div style="display:flex;gap:8px">' +
          (list.length ? '<button type="button" class="nc-clear-btn" id="nc-clear-all">Clear</button>' : '') +
          '<button type="button" class="nc-clear-btn" id="nc-close-btn">Done</button>' +
        '</div>' +
      '</div>' +
      '<div class="nc-list scroll-y">' + itemsHtml + '</div>';

    el.querySelector('#nc-close-btn').addEventListener('click', function () {
      NS.State.patch({ notifCenterOpen: false }, 'overlay');
    });

    var clearBtn = el.querySelector('#nc-clear-all');
    if (clearBtn) {
      clearBtn.addEventListener('click', function () {
        st.notifications = [];
        NS.State.notify('notifications');
        renderCenter();
      });
    }

    el.querySelectorAll('[data-nc-open]').forEach(function (card) {
      card.addEventListener('click', function () {
        var target = card.getAttribute('data-nc-open');
        NS.State.patch({ notifCenterOpen: false, locked: false }, 'overlay');
        if (target && target !== 'home') NS.Router.open(target);
        else NS.Router.home();
      });
    });
  }

  NS.Notifications = {
    push: push,
    renderCenter: renderCenter
  };
})(window);
