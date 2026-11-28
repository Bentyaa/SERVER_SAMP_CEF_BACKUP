/* ==========================================================================
   Home Screen (Springboard): Page 0 Widgets, Page 1 Apps Grid, Page 2 Library
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var librarySearch = '';

  function renderAppTile(app, badges, editMode) {
    var count = badges[app.id] || 0;
    var removeBtn = (editMode && !app.core)
      ? '<button class="springboard-app__remove" data-uninstall="' + app.id + '" title="Uninstall">−</button>'
      : '';
    var badgeHtml = count > 0
      ? '<span class="springboard-app__badge">' + (count > 99 ? '99+' : count) + '</span>'
      : '';

    return (
      '<div class="springboard-app ' + (editMode ? 'is-jiggle' : '') + '" data-open-app="' + app.id + '">' +
        removeBtn +
        '<div class="springboard-app__icon">' + Sky.Icons.app(app.id, 56) + '</div>' +
        badgeHtml +
        '<span class="springboard-app__label">' + Sky.State.escapeHtml(app.name) + '</span>' +
      '</div>'
    );
  }

  function renderWidgetsPage(s) {
    var recentTx = (s.banking.transactions || []).slice(0, 3);
    var favContacts = (s.contacts || []).filter(function (c) { return c.favorite; }).slice(0, 4);
    var reg = (s.weather.regions || [])[0] || { name: 'Los Santos', temp: 26, label: 'Clear' };

    return (
      '<div class="widget-grid">' +
        '<div class="sky-widget" data-open-app="clock">' +
          '<div class="sky-widget__label">' + Sky.State.escapeHtml(s.device.time.day) + '</div>' +
          '<div class="sky-widget__big">' + Sky.State.escapeHtml(s.device.time.date) + '</div>' +
          '<div style="font-size:11px;opacity:0.75;margin-top:6px;">' + Sky.State.formatClock() + ' • ' + Sky.State.escapeHtml(s.device.carrier) + '</div>' +
        '</div>' +

        '<div class="sky-widget sky-widget--weather" data-open-app="weather">' +
          '<div class="sky-widget__label">' + Sky.State.escapeHtml(reg.name) + '</div>' +
          '<div class="sky-widget__big">' + reg.temp + '°</div>' +
          '<div style="font-size:11px;opacity:0.85;margin-top:6px;">' + Sky.State.escapeHtml(reg.label) + '</div>' +
        '</div>' +

        '<div class="sky-widget sky-widget--wide sky-widget--bank" data-open-app="banking">' +
          '<div style="display:flex;justify-content:space-between;align-items:center;">' +
            '<span class="sky-widget__label">Sky Bank Balance</span>' +
            '<span style="font-size:11px;opacity:0.7;">' + Sky.State.escapeHtml(s.banking.accountNumber) + '</span>' +
          '</div>' +
          '<div class="sky-widget__big" style="color:#64d2ff;">' + Sky.State.formatMoney(s.banking.balance) + '</div>' +
          '<div style="font-size:11px;opacity:0.72;margin-top:4px;">Cash on hand: ' + Sky.State.formatMoney(s.banking.cash) + '</div>' +
        '</div>' +

        '<div class="sky-widget sky-widget--wide" data-open-app="banking">' +
          '<div class="sky-widget__label" style="margin-bottom:8px;">Recent Transactions</div>' +
          recentTx.map(function (tx) {
            return '<div style="display:flex;justify-content:space-between;padding:5px 0;border-bottom:1px solid rgba(255,255,255,0.08);font-size:12px;">' +
              '<span style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:190px;">' + Sky.State.escapeHtml(tx.title) + '</span>' +
              '<strong class="tabular" style="color:' + (tx.amount >= 0 ? '#30d158' : '#ff453a') + ';">' + (tx.amount >= 0 ? '+' : '') + Sky.State.formatMoney(tx.amount) + '</strong>' +
            '</div>';
          }).join('') +
        '</div>' +

        '<div class="sky-widget sky-widget--wide" data-open-app="phone">' +
          '<div class="sky-widget__label" style="margin-bottom:10px;">Favorite Contacts</div>' +
          '<div style="display:grid;grid-template-columns:repeat(4,1fr);gap:8px;text-align:center;">' +
            favContacts.map(function (c) {
              return '<div style="display:flex;flex-direction:column;align-items:center;gap:4px;">' +
                '<div class="sky-avatar" style="width:42px;height:42px;background:' + (c.color || '#0a84ff') + ';">' + Sky.State.getInitials(c.name) + '</div>' +
                '<span style="font-size:10px;opacity:0.85;max-width:64px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;">' + Sky.State.escapeHtml(c.name.split(' ')[0]) + '</span>' +
              '</div>';
            }).join('') +
          '</div>' +
        '</div>' +
      '</div>'
    );
  }

  function renderMainHomePage(s, installed, badges) {
    var nonDock = installed.filter(function (a) { return !a.dock; });
    var reg = (s.weather.regions || [])[0] || { name: 'Los Santos', temp: 26, label: 'Clear Night' };
    var track = s.music.tracks[s.musicPlayer.currentIndex] || s.music.tracks[0];

    return (
      '<div class="widget-grid">' +
        '<div class="sky-widget sky-widget--weather" data-open-app="weather">' +
          '<div style="display:flex;justify-content:space-between;align-items:center;">' +
            '<span class="sky-widget__label">' + Sky.State.escapeHtml(reg.name) + '</span>' +
            Sky.Icons.ui(reg.condition === 'rain' ? 'rain' : (reg.condition === 'sunny' ? 'sun' : 'moon'), 16) +
          '</div>' +
          '<div class="sky-widget__big">' + reg.temp + '°</div>' +
          '<div style="font-size:11px;opacity:0.82;">' + Sky.State.escapeHtml(reg.label) + '</div>' +
        '</div>' +

        '<div class="sky-widget" style="background:linear-gradient(155deg,rgba(46,24,42,0.82),rgba(20,16,30,0.88));" data-open-app="music">' +
          '<div class="sky-widget__label">' + (s.musicPlayer.playing ? 'Now Playing' : 'Sky Music') + '</div>' +
          '<div style="font-size:14px;font-weight:700;margin-top:6px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(track ? track.title : 'Music') + '</div>' +
          '<div style="font-size:11px;opacity:0.75;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(track ? track.artist : 'Tap to listen') + '</div>' +
        '</div>' +
      '</div>' +

      '<div class="springboard-grid">' +
        nonDock.map(function (app) { return renderAppTile(app, badges, s.editMode); }).join('') +
      '</div>'
    );
  }

  function renderAppLibraryPage(installed) {
    var q = librarySearch.trim().toLowerCase();
    var filtered = installed.filter(function (a) {
      return !q || a.name.toLowerCase().indexOf(q) !== -1 || a.category.toLowerCase().indexOf(q) !== -1;
    });

    var contentHtml = '';
    if (q) {
      if (filtered.length === 0) {
        contentHtml = '<div class="sky-empty-state" style="color:rgba(255,255,255,0.75);"><p>Tidak ada aplikasi cocok dengan "' + Sky.State.escapeHtml(q) + '".</p></div>';
      } else {
        contentHtml = '<div class="sky-card" style="background:rgba(24,24,30,0.65);border-color:rgba(255,255,255,0.14);">' +
          filtered.map(function (a) {
            return '<div class="sky-list-row sky-list-row--clickable" data-open-app="' + a.id + '" style="color:#fff;border-color:rgba(255,255,255,0.1);">' +
              '<div style="display:flex;align-items:center;gap:12px;">' +
                '<div style="width:36px;height:36px;border-radius:10px;overflow:hidden;">' + Sky.Icons.app(a.id, 36) + '</div>' +
                '<div><div style="font-weight:600;">' + Sky.State.escapeHtml(a.name) + '</div><div style="font-size:11px;opacity:0.65;">' + Sky.State.escapeHtml(a.category) + '</div></div>' +
              '</div>' +
              Sky.Icons.ui('chevronRight', 16) +
            '</div>';
          }).join('') +
        '</div>';
      }
    } else {
      var groups = {};
      installed.forEach(function (a) {
        if (!groups[a.category]) groups[a.category] = [];
        groups[a.category].push(a);
      });
      contentHtml = '<div class="app-library-cats">' +
        Object.keys(groups).map(function (cat) {
          var apps = groups[cat].slice(0, 4);
          return '<div class="app-library-cat">' +
            '<div class="app-library-cat__grid">' +
              apps.map(function (a) {
                return '<div class="app-library-cat__mini" data-open-app="' + a.id + '" title="' + Sky.State.escapeHtml(a.name) + '">' + Sky.Icons.app(a.id, 56) + '</div>';
              }).join('') +
            '</div>' +
            '<div class="app-library-cat__name">' + Sky.State.escapeHtml(cat) + '</div>' +
          '</div>';
        }).join('') +
      '</div>';
    }

    return (
      '<div class="app-library-search">' +
        Sky.Icons.ui('search', 16) +
        '<input type="text" id="library-search-input" placeholder="App Library" value="' + Sky.State.escapeHtml(librarySearch) + '" />' +
      '</div>' +
      contentHtml
    );
  }

  function render() {
    var root = document.getElementById('springboard');
    if (!root || !Sky.State || !Sky.State.get()) return;
    var s = Sky.State.get();
    var installed = Sky.State.getInstalledApps();
    var badges = Sky.State.getBadges();
    var dockApps = installed.filter(function (a) { return a.dock; });
    var offsetPct = -(s.homePage * 33.3333);

    root.innerHTML =
      '<div class="springboard-edit-bar">' +
        '<span style="font-size:11px;color:rgba(255,255,255,0.72);font-weight:600;">' +
          (s.homePage === 0 ? 'Widgets' : (s.homePage === 2 ? 'App Library' : s.device.carrier)) +
        '</span>' +
        '<button class="springboard-pill-btn" data-home-act="edit">' + (s.editMode ? 'Done' : 'Edit') + '</button>' +
      '</div>' +

      '<div class="springboard__viewport">' +
        '<div class="springboard__track" style="transform:translateX(' + offsetPct + '%);">' +
          '<div class="springboard__page scroll-y">' + renderWidgetsPage(s) + '</div>' +
          '<div class="springboard__page scroll-y">' + renderMainHomePage(s, installed, badges) + '</div>' +
          '<div class="springboard__page scroll-y">' + renderAppLibraryPage(installed) + '</div>' +
        '</div>' +
      '</div>' +

      '<div class="springboard__dots">' +
        [0, 1, 2].map(function (idx) {
          return '<button class="springboard__dot ' + (s.homePage === idx ? 'is-active' : '') + '" data-home-page="' + idx + '" title="Page ' + (idx + 1) + '"></button>';
        }).join('') +
      '</div>' +

      '<div class="springboard-dock">' +
        dockApps.map(function (app) { return renderAppTile(app, badges, false); }).join('') +
      '</div>';

    var searchInput = root.querySelector('#library-search-input');
    if (searchInput) {
      var onLibrarySearch = function (e) {
        librarySearch = e.target.value;
        var pages = root.querySelectorAll('.springboard__page');
        if (pages[2]) {
          pages[2].innerHTML = renderAppLibraryPage(Sky.State.getInstalledApps());
          var nextInput = pages[2].querySelector('#library-search-input');
          if (nextInput) {
            nextInput.focus();
            nextInput.setSelectionRange(librarySearch.length, librarySearch.length);
            nextInput.addEventListener('input', onLibrarySearch);
          }
        }
      };
      searchInput.addEventListener('input', onLibrarySearch);
    }
  }

  function bindEvents() {
    var root = document.getElementById('springboard');
    if (!root) return;

    var dragStartX = null;

    root.addEventListener('mousedown', function (e) {
      if (e.target.closest('input, button')) return;
      dragStartX = e.clientX;
    });

    root.addEventListener('mouseup', function (e) {
      if (dragStartX === null) return;
      var delta = e.clientX - dragStartX;
      dragStartX = null;
      if (Math.abs(delta) > 48) {
        var cur = Sky.State.get().homePage;
        var next = delta < 0 ? Math.min(2, cur + 1) : Math.max(0, cur - 1);
        if (next !== cur) {
          Sky.State.mutate(function (st) { st.homePage = next; }, 'home');
        }
      }
    });

    root.addEventListener('click', function (e) {
      var uninstall = e.target.closest('[data-uninstall]');
      if (uninstall) {
        e.stopPropagation();
        var rmId = uninstall.getAttribute('data-uninstall');
        Sky.State.mutate(function (st) {
          st.installedOptionalApps = st.installedOptionalApps.filter(function (id) { return id !== rmId; });
        }, 'home', true);
        Sky.Bridge.emit('phone:appstore:toggle', { appId: rmId, installed: false });
        return;
      }

      var dot = e.target.closest('[data-home-page]');
      if (dot) {
        var p = Number(dot.getAttribute('data-home-page'));
        Sky.State.mutate(function (st) { st.homePage = p; }, 'home');
        return;
      }

      var act = e.target.closest('[data-home-act]');
      if (act && act.getAttribute('data-home-act') === 'edit') {
        Sky.State.mutate(function (st) { st.editMode = !st.editMode; }, 'home');
        return;
      }

      var appEl = e.target.closest('[data-open-app]');
      if (appEl) {
        if (Sky.State.get().editMode) return;
        Sky.Router.open(appEl.getAttribute('data-open-app'));
      }
    });
  }

  Sky.Home = {
    init: bindEvents,
    render: render
  };
})(window);
