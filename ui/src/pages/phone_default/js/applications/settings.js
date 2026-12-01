/**
 * Settings (Figma 1:868) & Wallpaper Picker (Figma 1:1010)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var subView = 'main'; // 'main' | 'wallpaper'
  var searchText = '';

  var WALLPAPERS = [
    { id: 'wp-1', src: 'assets/images/wallpapers/wp-1.jpg', label: 'Deep Purple' },
    { id: 'wp-2', src: 'assets/images/wallpapers/wp-2.jpg', label: 'Prism Mod' },
    { id: 'wp-3', src: 'assets/images/wallpapers/wp-3.jpg', label: 'Obsidian Bronze' },
    { id: 'wp-4', src: 'assets/images/wallpapers/wp-4.jpg', label: 'Silver Blue' },
    { id: 'wp-5', src: 'assets/images/wallpapers/wp-5.jpg', label: 'Pro Gold' },
    { id: 'wp-6', src: 'assets/images/wallpapers/wp-6.jpg', label: 'Sunset Horizon' }
  ];

  var CASE_COLORS = [
    { id: 'purple', hex: '#524854', name: 'Deep Purple' },
    { id: 'gold', hex: '#f1d7b1', name: 'Gold' },
    { id: 'silver', hex: '#c4c4c4', name: 'Silver' },
    { id: 'black', hex: '#585653', name: 'Space Black' }
  ];

  function renderMain(container) {
    var st = NS.State.get();
    var d = st.device || {};
    var Icons = NS.Icons;
    var Fmt = NS.Format;

    var rows = [
      { id: 'airplaneMode', label: 'Airplane Mode', color: '#f09a37', icon: Icons.airplane(17), type: 'switch', val: d.airplaneMode },
      { id: 'notificationsEnabled', label: 'Notifications', color: '#eb4d3d', icon: Icons.bell(17), type: 'switch', val: d.notificationsEnabled },
      { id: 'soundEnabled', label: 'Sound', color: '#ea4459', icon: Icons.volume(17), type: 'switch', val: d.soundEnabled },
      { id: 'cellular', label: 'Cellular', color: '#65c466', icon: Icons.cellular(17), type: 'value', val: d.airplaneMode ? 'Off' : (d.cellular || 'Connected') },
      { id: 'faceId', label: 'Face ID', color: '#35c759', icon: Icons.faceId(17), type: 'value', val: d.faceId || 'On' },
      { id: 'wallpaper', label: 'Wallpaper', color: '#3aacc6', icon: Icons.flower(17), type: 'nav' }
    ].filter(function (r) {
      return !searchText || r.label.toLowerCase().indexOf(searchText.toLowerCase()) !== -1;
    });

    var rowsHtml = rows.length ? rows.map(function (r) {
      var right = '';
      if (r.type === 'switch') {
        right = '<button type="button" class="ios-switch' + (r.val ? ' is-on' : '') + '" data-toggle-key="' + r.id + '" aria-pressed="' + Boolean(r.val) + '"></button>';
      } else if (r.type === 'value') {
        right = '<span class="ios-row-val">' + Fmt.escapeHtml(r.val) + '</span>';
      } else {
        right = '<span style="color:#919197">' + Icons.chevronRight(16) + '</span>';
      }
      return (
        '<div class="ios-row' + (r.type !== 'switch' ? ' is-clickable' : '') + '" data-setting-row="' + r.id + '">' +
          '<span class="settings-icon-badge" style="background:' + r.color + '">' + r.icon + '</span>' +
          '<span class="ios-row-label">' + r.label + '</span>' +
          right +
        '</div>'
      );
    }).join('') : '<div class="app-empty-state" style="padding:24px"><p>No settings match "' + Fmt.escapeHtml(searchText) + '"</p></div>';

    var swatchesHtml = CASE_COLORS.map(function (c) {
      return '<button type="button" class="case-swatch' + (d.caseColor === c.id ? ' is-selected' : '') + '" data-case-color="' + c.id + '" style="background:' + c.hex + '" title="' + c.name + '"></button>';
    }).join('');

    var uiStyleOptions = [
      { id: 0, label: 'iPhone 14 Pro Max', sub: 'Default · Dynamic Island' },
      { id: 1, label: 'Sky Series', sub: 'Glass Modern · 16 Frame' },
      { id: 2, label: 'Y-Series Titanium', sub: 'Pro Titanium · Multi-Theme' }
    ];
    var uiStyleHtml = uiStyleOptions.map(function (opt) {
      var active = (Number(d.uiStyle) || 0) === opt.id;
      return (
        '<button type="button" class="ios-row is-clickable" data-switch-ui="' + opt.id + '" style="width:100%;text-align:left;background:transparent;border:0;color:inherit">' +
          '<span class="settings-icon-badge" style="background:' + (active ? '#34c759' : '#3a3a42') + '">' + Icons.smartphone(17) + '</span>' +
          '<span class="ios-row-label">' + opt.label + '<div style="font-size:11px;color:#9898a0;font-weight:400">' + opt.sub + '</div></span>' +
          '<span class="ios-row-val" style="color:' + (active ? '#34c759' : '#8e8e93') + ';font-weight:700">' + (active ? 'Aktif' : 'Pilih') + '</span>' +
        '</button>'
      );
    }).join('');

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-large-title" style="padding-top:10px">Settings</div>' +
        '<div class="ios-search-wrap">' + Icons.search(16) + '<input id="settings-search" placeholder="Search" value="' + Fmt.escapeHtml(searchText) + '"></div>' +
        '<div class="scroll-y" style="flex:1">' +
          '<div class="ios-card-group">' +
            '<div class="settings-profile-row">' +
              '<img class="settings-avatar" src="' + Fmt.escapeHtml(d.avatar || 'assets/images/gallery/photo-07.jpg') + '" alt="">' +
              '<div>' +
                '<div class="settings-nick">' + Fmt.escapeHtml(d.ownerName || 'Warga Kota Impian') + '</div>' +
                '<div class="settings-sub">' + Fmt.escapeHtml(d.appleId || 'Kota Impian ID') + '</div>' +
              '</div>' +
            '</div>' +
            '<div class="ios-row full-sep">' +
              '<span class="ios-row-label">Nomor HP</span>' +
              '<span class="ios-row-val" style="color:#fff;font-weight:700">' + Fmt.escapeHtml(d.phoneNumber || '555-0000') + '</span>' +
            '</div>' +
          '</div>' +
          '<div class="ios-card-group">' +
            '<div class="ios-row"><span class="ios-row-label" style="font-size:12px;letter-spacing:.06em;text-transform:uppercase;color:#9898a0">Model UI Smartphone</span></div>' +
            uiStyleHtml +
          '</div>' +
          '<div class="ios-card-group">' + rowsHtml + '</div>' +
          '<div class="ios-card-group">' +
            '<div class="ios-row">' +
              '<span class="settings-icon-badge" style="background:var(--grad-case-icon)">' + Icons.smartphone(17) + '</span>' +
              '<span class="ios-row-label">iPhone 14 Pro Max Case</span>' +
            '</div>' +
            '<div class="case-swatches">' + swatchesHtml + '</div>' +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelectorAll('[data-switch-ui]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var styleId = Number(btn.getAttribute('data-switch-ui')) || 0;
        if (styleId === (Number(d.uiStyle) || 0)) {
          NS.Toast('Model UI ini sedang aktif');
          return;
        }
        NS.Toast('Mengganti tampilan UI Smartphone...');
        NS.Bridge.send('phone:switch_ui', styleId);
      });
    });

    var searchEl = container.querySelector('#settings-search');
    searchEl.addEventListener('input', function () {
      searchText = searchEl.value;
      NS.Router.refresh();
      var ref = document.getElementById('settings-search');
      if (ref) { ref.focus(); ref.setSelectionRange(searchText.length, searchText.length); }
    });

    container.querySelectorAll('[data-toggle-key]').forEach(function (sw) {
      sw.addEventListener('click', function () {
        var key = sw.getAttribute('data-toggle-key');
        var next = !NS.State.get().device[key];
        var p = {};
        p[key] = next;
        if (key === 'airplaneMode') p.cellular = next ? 'Off' : 'Connected';
        NS.State.patchDevice(p);
        NS.Bridge.send('phone:settings:update', NS.State.get().device);
        NS.Router.refresh();
      });
    });

    var wpRow = container.querySelector('[data-setting-row="wallpaper"]');
    if (wpRow) {
      wpRow.addEventListener('click', function () {
        subView = 'wallpaper';
        NS.Router.refresh();
      });
    }

    var faceRow = container.querySelector('[data-setting-row="faceId"]');
    if (faceRow) {
      faceRow.addEventListener('click', function () {
        var next = d.faceId === 'On' ? 'Off' : 'On';
        NS.State.patchDevice({ faceId: next });
        NS.Toast('Face ID ' + next);
        NS.Router.refresh();
      });
    }

    container.querySelectorAll('[data-case-color]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var color = btn.getAttribute('data-case-color');
        NS.State.patchDevice({ caseColor: color });
        NS.Bridge.send('phone:settings:update', { caseColor: color });
        NS.Toast('Case finish updated');
        NS.Router.refresh();
      });
    });
  }

  function renderWallpaper(container) {
    var d = NS.State.get().device || {};
    var Icons = NS.Icons;

    var gridHtml = WALLPAPERS.map(function (wp) {
      return (
        '<button type="button" class="wp-choice' + (d.wallpaper === wp.src ? ' is-selected' : '') + '" data-wp-src="' + wp.src + '" title="' + wp.label + '">' +
          '<img src="' + wp.src + '" alt="' + wp.label + '">' +
        '</button>'
      );
    }).join('');

    container.innerHTML =
      '<section class="app-screen anim-slide-in">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="wp-back-btn">' + Icons.chevronLeft(20) + ' Settings</button>' +
          '<span class="ios-nav-title">Wallpaper</span>' +
          '<span style="width:72px"></span>' +
        '</div>' +
        '<div class="scroll-y" style="flex:1;padding-top:10px">' +
          '<div class="ios-card-group">' +
            '<div class="wp-section-header"><span>Choose a New Wallpaper</span>' + Icons.chevronDown(16) + '</div>' +
            '<div class="wp-grid">' + gridHtml + '</div>' +
          '</div>' +
          '<div class="ios-card-group">' +
            '<div class="wp-section-header"><span>New Wallpaper Link</span>' + Icons.chevronDown(16) + '</div>' +
            '<div id="wp-err" class="app-error-box hidden"></div>' +
            '<div class="wp-link-box">' +
              '<input class="wp-link-input" id="wp-custom-url" placeholder="https://example.com/wallpaper.jpg">' +
              '<button type="button" class="wp-apply-btn" id="wp-apply-btn">Set</button>' +
            '</div>' +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#wp-back-btn').addEventListener('click', function () {
      subView = 'main';
      NS.Router.refresh();
    });

    container.querySelectorAll('[data-wp-src]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var src = btn.getAttribute('data-wp-src');
        NS.State.patchDevice({ wallpaper: src, lockWallpaper: src });
        NS.Bridge.send('phone:settings:update', { wallpaper: src });
        NS.Toast('Wallpaper updated');
        NS.Router.refresh();
      });
    });

    container.querySelector('#wp-apply-btn').addEventListener('click', function () {
      var url = container.querySelector('#wp-custom-url').value.trim();
      var err = container.querySelector('#wp-err');
      if (!/^https?:\/\/.+/i.test(url)) {
        err.textContent = 'Enter a valid http:// or https:// image URL.';
        err.classList.remove('hidden');
        return;
      }
      err.classList.add('hidden');
      NS.State.patchDevice({ wallpaper: url, lockWallpaper: url });
      NS.Bridge.send('phone:settings:update', { wallpaper: url });
      NS.Toast('Custom wallpaper applied');
    });
  }

  function renderSettings(container, params) {
    if (params && params.subView) {
      subView = params.subView;
      params.subView = null;
    }
    if (subView === 'wallpaper') renderWallpaper(container);
    else renderMain(container);
  }

  NS.Router.register('settings', { render: renderSettings });
})(window);
