/**
 * Home Screen (Figma 1:1190), Widgets Page (Figma 1:1079) & Control Center (Figma 1:690)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  // Aplikasi Terpadu Kota Impian (Baris 1: 4 Inti + Baris 2: 4 Native Fase 2C)
  var HOME_APPS = [
    { id: 'social', label: 'Kicau & Iklan', icon: 'assets/images/apps/instagram.png' },
    { id: 'services', label: 'Layanan Kota', icon: 'assets/images/apps/appstore.png' },
    { id: 'maps', label: 'Maps GPS', icon: 'assets/images/apps/maps.png' },
    { id: 'calculator', label: 'Kalkulator', icon: 'assets/images/apps/calculator.png' },
    {
      id: 'garage',
      label: 'Garasi',
      svgBg: 'linear-gradient(180deg,#6d5dfc 0%,#3c2fd4 100%)',
      svg: '<path d="M5 16.5h14v-4.2l-2.1-4.3H7.1L5 12.3v4.2z" fill="none" stroke="#fff" stroke-width="1.9" stroke-linejoin="round"/><circle cx="8" cy="14.2" r="1.25" fill="#fff"/><circle cx="16" cy="14.2" r="1.25" fill="#fff"/><path d="M5.5 16.5v1.8M18.5 16.5v1.8" stroke="#fff" stroke-width="1.9" stroke-linecap="round"/>'
    },
    {
      id: 'ride',
      label: 'Ojek & GoPay',
      svgBg: 'linear-gradient(180deg,#34d399 0%,#059669 100%)',
      svg: '<circle cx="6.5" cy="16" r="2.5" fill="none" stroke="#fff" stroke-width="1.9"/><circle cx="17.5" cy="16" r="2.5" fill="none" stroke="#fff" stroke-width="1.9"/><path d="M9 16h3.8l2-5.5H11l-2 5.5zM14.5 10.5H17" fill="none" stroke="#fff" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"/>'
    },
    {
      id: 'airdrop',
      label: 'Airdrop',
      svgBg: 'linear-gradient(180deg,#38bdf8 0%,#007aff 100%)',
      svg: '<circle cx="12" cy="14" r="2" fill="#fff"/><path d="M8.5 17.5a5.2 5.2 0 1 1 7 0M5.5 20a9.2 9.2 0 1 1 13 0" fill="none" stroke="#fff" stroke-width="1.9" stroke-linecap="round"/>'
    },
    {
      id: 'contacts_plus',
      label: 'Kontak+',
      badge: 'unread',
      svgBg: 'linear-gradient(180deg,#6366f1 0%,#4338ca 100%)',
      svg: '<circle cx="12" cy="8.5" r="3.2" fill="#fff"/><path d="M5.5 19c.7-3.3 3.2-5 6.5-5s5.8 1.7 6.5 5" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round"/>'
    }
  ];

  var DOCK_APPS = [
    { id: 'phone', label: 'Telepon', icon: 'assets/images/apps/phone.png' },
    { id: 'messages', label: 'Pesan', icon: 'assets/images/apps/messages.png', badge: 'messages' },
    { id: 'banking', label: 'M-Banking', icon: 'assets/images/apps/mastercard.png', mastercard: true },
    { id: 'settings', label: 'Pengaturan', icon: 'assets/icons/app-settings.svg' }
  ];

  function weatherIcon(type) {
    var I = NS.Icons;
    if (type === 'moon') return I.moon(17);
    if (type === 'sunset') return I.sunset(17);
    if (type === 'sunrise') return I.sunrise(17);
    return I.sun(17);
  }

  function renderHomeScreen(container) {
    var st = NS.State.get();
    var Fmt = NS.Format;
    var Icons = NS.Icons;
    var w = st.weather || {};
    var hourly = w.hourly || [];
    var gallery = st.gallery || [];
    var p2cUnread = (global.KotaPhoneP2C && global.KotaPhoneP2C.computeUnreadTotal)
      ? global.KotaPhoneP2C.computeUnreadTotal(global.KotaPhoneP2C.getState().server)
      : 0;
    var unreadMsgs = Math.max(NS.State.getUnreadMessagesCount(), p2cUnread);
    var activePage = st.homePage || 'home';

    var hourlyHtml = hourly.map(function (h) {
      return (
        '<div class="ww-hour-item">' +
          '<span class="ww-hour-label">' + Fmt.escapeHtml(h.time) + '</span>' +
          weatherIcon(h.icon) +
          '<span class="ww-hour-temp">' + h.temp + '°</span>' +
        '</div>'
      );
    }).join('');

    var photoThumbs = [
      { src: (gallery[0] && gallery[0].src) || 'assets/images/gallery/photo-01.jpg', circle: false },
      { src: (gallery[6] && gallery[6].src) || 'assets/images/gallery/photo-07.jpg', circle: false },
      { src: (gallery[10] && gallery[10].src) || 'assets/images/gallery/photo-11.jpg', circle: true },
      { src: (gallery[7] && gallery[7].src) || 'assets/images/gallery/photo-08.jpg', circle: false }
    ].map(function (p) {
      return '<img class="wp-thumb' + (p.circle ? ' is-circle' : '') + '" src="' + p.src + '" alt="">';
    }).join('');

    var appsHtml = HOME_APPS.map(function (a) {
      var tileBadge = a.badge === 'unread' ? unreadMsgs : 0;
      var iconInner = a.svg
        ? '<svg width="32" height="32" viewBox="0 0 24 24" aria-hidden="true">' + a.svg + '</svg>'
        : '<img src="' + a.icon + '" alt="' + a.label + '">';
      var boxStyle = a.svgBg ? ' style="background:' + a.svgBg + ';display:flex;align-items:center;justify-content:center"' : '';
      return (
        '<button type="button" class="app-tile" data-open-app="' + a.id + '">' +
          '<div class="app-icon-box' + (a.mastercard ? ' is-mastercard' : '') + '"' + boxStyle + '>' +
            iconInner +
          '</div>' +
          (tileBadge > 0 ? '<span class="app-badge">' + (tileBadge > 99 ? '99+' : tileBadge) + '</span>' : '') +
          '<span class="app-label">' + a.label + '</span>' +
        '</button>'
      );
    }).join('');

    var dockHtml = DOCK_APPS.map(function (a) {
      var badgeCount = a.badge === 'messages' ? unreadMsgs : 0;
      return (
        '<button type="button" class="dock-tile" data-open-app="' + a.id + '" aria-label="' + a.label + '">' +
          '<div class="app-icon-box">' +
            '<img src="' + a.icon + '" alt="' + a.label + '">' +
          '</div>' +
          (badgeCount > 0 ? '<span class="app-badge">' + badgeCount + '</span>' : '') +
        '</button>'
      );
    }).join('');

    // Widgets Page (Figma 1:1079)
    var widgetsPageHtml =
      '<div class="home-page scroll-y">' +
        '<div class="widgets-page-scroll">' +
          '<div class="widgets-row-2">' +
            '<div class="widget-mini-weather" data-open-app="weather">' +
              '<div>' +
                '<div class="ww-city">' + Fmt.escapeHtml(w.city || 'Los Santos') + ' ' + Icons.locationArrow(11) + '</div>' +
                '<div class="ww-temp" style="font-size:40px">' + (w.miniTemp || 19) + '°</div>' +
              '</div>' +
              '<div>' +
                Icons.sun(16) +
                '<div style="font-size:12px;font-weight:700;margin-top:2px">Sunny</div>' +
                '<div style="font-size:11.5px;opacity:.9">H:' + (w.high || 20) + '° L:' + (w.low || 4) + '°</div>' +
              '</div>' +
            '</div>' +
            '<div class="widget-battery" data-open-app="settings">' +
              '<div class="bat-ring is-phone" title="Battery ' + (st.device.battery || 83) + '%">' + Icons.smartphone(22) + '</div>' +
              '<div class="bat-ring"></div>' +
              '<div class="bat-ring"></div>' +
              '<div class="bat-ring"></div>' +
            '</div>' +
          '</div>' +
          '<div class="widget-appstore-card" data-open-app="appstore">' +
            '<img class="bg-car" src="assets/images/widgets/appstore-car.jpg" alt="">' +
            '<div class="widget-appstore-overlay">' +
              '<div class="widget-appstore-top"><img src="assets/images/apps/appstore.png" style="width:24px;height:24px;border-radius:6px" alt=""></div>' +
              '<div>' +
                '<div class="widget-appstore-tag">APP STORE</div>' +
                '<div class="widget-appstore-title">Must-Have Apps<br>for iPhone</div>' +
              '</div>' +
            '</div>' +
          '</div>' +
          '<div class="widget-maps-card" data-open-app="maps">' +
            '<img src="assets/images/maps/satellite.jpg" alt="San Andreas Map">' +
            '<div class="widget-maps-nav">' + Icons.locationArrow(13) + '</div>' +
            '<div class="widget-maps-pill">' +
              '<span style="background:#9ca3af">' + Icons.search(16) + '</span>' +
              '<span style="background:#2563eb">' + Icons.gas(16) + '</span>' +
            '</div>' +
          '</div>' +
          '<div class="widget-gallery-card" data-open-app="gallery">' +
            '<img src="assets/images/gallery/photo-02.jpg" alt="Featured photo">' +
          '</div>' +
          '<button type="button" class="widgets-new-btn" id="widgets-edit-btn">New</button>' +
        '</div>' +
      '</div>';

    // Primary Home Page (Figma 1:1190)
    var mainPageHtml =
      '<div class="home-page">' +
        '<div class="widget-weather" data-open-app="weather">' +
          '<div class="ww-top">' +
            '<div>' +
              '<div class="ww-city">' + Fmt.escapeHtml(w.city || 'Los Santos') + ' ' + Icons.locationArrow(11) + '</div>' +
              '<div class="ww-temp">' + (w.temp || 27) + '°</div>' +
            '</div>' +
            '<div class="ww-right">' +
              Icons.sun(18) +
              '<div class="ww-cond">' + Fmt.escapeHtml(w.condition || 'Mostly Sunny') + '</div>' +
              '<div class="ww-hl">H:' + (w.high || 31) + '° L:' + (w.low || 11) + '°</div>' +
            '</div>' +
          '</div>' +
          '<div class="ww-hourly">' + hourlyHtml + '</div>' +
        '</div>' +
        '<div class="widget-caption">Weather</div>' +
        '<div class="widget-photos" data-open-app="gallery">' +
          '<div class="wp-header">' +
            '<div class="wp-header-left">' +
              '<img class="wp-avatar" src="assets/images/gallery/photo-06.jpg" alt="">' +
              '<span class="wp-title">PHOTOS</span>' +
            '</div>' +
            '<span class="wp-flower">' + Icons.flower(22) + '</span>' +
          '</div>' +
          '<div class="wp-thumbs">' + photoThumbs + '</div>' +
        '</div>' +
        '<div class="widget-caption">Photos</div>' +
        '<div class="home-app-grid">' + appsHtml + '</div>' +
      '</div>';

    container.innerHTML =
      '<section class="homescreen-wrap anim-app-open">' +
        '<div class="home-pages-viewport" id="home-pages-viewport">' +
          '<div class="home-pages-track page-' + activePage + '" id="home-pages-track">' +
            widgetsPageHtml +
            mainPageHtml +
          '</div>' +
        '</div>' +
        '<div class="home-page-dots">' +
          '<button type="button" class="page-dot' + (activePage === 'widgets' ? ' is-active' : '') + '" data-page="widgets" aria-label="Widgets Page"></button>' +
          '<button type="button" class="page-dot' + (activePage === 'home' ? ' is-active' : '') + '" data-page="home" aria-label="Home Screen"></button>' +
        '</div>' +
        '<nav class="home-dock" aria-label="Dock">' + dockHtml + '</nav>' +
      '</section>';

    // App launchers
    container.querySelectorAll('[data-open-app]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        NS.Router.open(btn.getAttribute('data-open-app'));
      });
    });

    // Page dot switchers
    container.querySelectorAll('[data-page]').forEach(function (dot) {
      dot.addEventListener('click', function () {
        var page = dot.getAttribute('data-page');
        NS.State.patch({ homePage: page }, 'home');
        var track = container.querySelector('#home-pages-track');
        if (track) track.className = 'home-pages-track page-' + page;
        container.querySelectorAll('.page-dot').forEach(function (d) {
          d.classList.toggle('is-active', d.getAttribute('data-page') === page);
        });
      });
    });

    // Horizontal swipe gesture between Widgets and Home
    var vp = container.querySelector('#home-pages-viewport');
    var startX = null;
    vp.addEventListener('pointerdown', function (e) { startX = e.clientX; });
    vp.addEventListener('pointerup', function (e) {
      if (startX === null) return;
      var dx = e.clientX - startX;
      startX = null;
      if (Math.abs(dx) > 55) {
        var nextPage = dx > 0 ? 'widgets' : 'home';
        NS.State.patch({ homePage: nextPage }, 'home');
        var track = container.querySelector('#home-pages-track');
        if (track) track.className = 'home-pages-track page-' + nextPage;
        container.querySelectorAll('.page-dot').forEach(function (d) {
          d.classList.toggle('is-active', d.getAttribute('data-page') === nextPage);
        });
      }
    });

    var editBtn = container.querySelector('#widgets-edit-btn');
    if (editBtn) {
      editBtn.addEventListener('click', function () {
        NS.Toast('Widgets synced with SA-MP character data');
      });
    }
  }

  // Control Center Overlay (Figma UpSettings 1:690)
  function renderControlCenter() {
    var el = document.getElementById('control-center');
    if (!el) return;
    var st = NS.State.get();
    if (!st.controlCenterOpen) {
      el.classList.add('hidden');
      return;
    }

    var d = st.device || {};
    var m = st.music || {};
    var tr = (m.tracks || [])[m.trackIndex || 0];
    var Icons = NS.Icons;
    var Fmt = NS.Format;

    el.classList.remove('hidden');
    el.innerHTML =
      '<div class="cc-top-status">' +
        '<span>' + Fmt.escapeHtml(d.carrier || 'KI 5G') + ' ' + (d.wifi ? Icons.wifi(14) : '') + '</span>' +
        '<span>' + (d.battery || 83) + '%</span>' +
      '</div>' +
      '<div class="cc-grid">' +
        '<div class="cc-tile cc-connectivity">' +
          '<button type="button" class="cc-conn-btn' + (d.airplaneMode ? ' active-orange' : '') + '" data-cc-toggle="airplaneMode" title="Airplane Mode">' + Icons.airplane(22) + '</button>' +
          '<button type="button" class="cc-conn-btn' + (!d.airplaneMode ? ' active-green' : '') + '" data-cc-toggle="cellular" title="Cellular">' + Icons.cellular(22) + '</button>' +
          '<button type="button" class="cc-conn-btn' + (d.wifi && !d.airplaneMode ? ' active-blue' : '') + '" data-cc-toggle="wifi" title="Wi-Fi">' + Icons.wifi(22) + '</button>' +
          '<button type="button" class="cc-conn-btn' + (d.bluetooth ? ' active-blue' : '') + '" data-cc-toggle="bluetooth" title="Bluetooth">' + Icons.bluetooth(21) + '</button>' +
        '</div>' +
        '<div class="cc-tile cc-music">' +
          '<div class="cc-music-head">' + Icons.airplay(16) + '</div>' +
          '<div class="cc-music-title">' + (m.playing && tr ? Fmt.escapeHtml(tr.title) : 'Not Playing') + '</div>' +
          '<div class="cc-music-btns">' +
            '<button type="button" data-cc-music="prev" aria-label="Previous">' + Icons.prev(17) + '</button>' +
            '<button type="button" data-cc-music="toggle" aria-label="Play">' + (m.playing ? Icons.pause(22) : Icons.play(22)) + '</button>' +
            '<button type="button" data-cc-music="next" aria-label="Next">' + Icons.next(17) + '</button>' +
          '</div>' +
        '</div>' +
        '<button type="button" class="cc-tile cc-square-btn' + (d.orientationLock ? ' is-active' : '') + '" data-cc-toggle="orientationLock" title="Orientation Lock">' + Icons.rotateLock(24) + '</button>' +
        '<button type="button" class="cc-tile cc-square-btn" id="cc-mirror-btn" title="Screen Mirroring">' + Icons.mirror(24) + '</button>' +
        '<div class="cc-slider-wrap" data-cc-slider="brightness" title="Brightness">' +
          '<div class="cc-slider-fill" style="height:' + (d.brightness || 100) + '%"></div>' +
          '<div class="cc-slider-icon">' + Icons.sun(24) + '</div>' +
        '</div>' +
        '<div class="cc-slider-wrap" data-cc-slider="volume" title="Volume">' +
          '<div class="cc-slider-fill" style="height:' + (d.volume || 35) + '%"></div>' +
          '<div class="cc-slider-icon">' + Icons.volume(22) + '</div>' +
        '</div>' +
        '<button type="button" class="cc-tile cc-focus-btn' + (d.focusMode ? ' is-active' : '') + '" data-cc-toggle="focusMode">' +
          '<span class="cc-focus-circle">' + Icons.moon(18) + '</span>' +
          '<span style="font-size:14px;font-weight:700">Focus</span>' +
        '</button>' +
        '<button type="button" class="cc-tile cc-shortcut-btn' + (st.flashlightOn ? ' is-active' : '') + '" data-cc-action="flashlight" title="Senter">' + Icons.flashlight(24) + '</button>' +
        '<button type="button" class="cc-tile cc-shortcut-btn" data-cc-action="calculator" title="Kalkulator">' + Icons.calculator(24) + '</button>' +
        '<button type="button" class="cc-tile cc-shortcut-btn" data-cc-action="maps" title="Maps GPS">' + Icons.pin(24) + '</button>' +
        '<button type="button" class="cc-tile cc-shortcut-btn" data-cc-action="services" title="Layanan Kota">' + Icons.phone(22) + '</button>' +
      '</div>' +
      '<button type="button" class="cc-close-hint" id="cc-close-btn">Tap here or press Home bar to close</button>';

    el.querySelector('#cc-close-btn').addEventListener('click', function () {
      NS.State.patch({ controlCenterOpen: false }, 'overlay');
    });

    el.querySelectorAll('[data-cc-toggle]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var key = btn.getAttribute('data-cc-toggle');
        if (key === 'cellular') {
          var nextAir = !d.airplaneMode;
          NS.State.patchDevice({ airplaneMode: nextAir, cellular: nextAir ? 'Off' : 'Connected' });
        } else if (key === 'airplaneMode') {
          var nextA = !d.airplaneMode;
          NS.State.patchDevice({ airplaneMode: nextA, cellular: nextA ? 'Off' : 'Connected' });
        } else {
          var patch = {};
          patch[key] = !d[key];
          NS.State.patchDevice(patch);
        }
        NS.Bridge.send('phone:settings:update', NS.State.get().device);
        renderControlCenter();
      });
    });

    el.querySelectorAll('[data-cc-music]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        if (NS.MusicController) NS.MusicController.handle(btn.getAttribute('data-cc-music'));
        renderControlCenter();
      });
    });

    el.querySelectorAll('[data-cc-action]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var act = btn.getAttribute('data-cc-action');
        if (act === 'flashlight') {
          var nextF = !NS.State.get().flashlightOn;
          NS.State.patch({ flashlightOn: nextF }, 'device');
          NS.Bridge.send('phone:device:flashlight', { enabled: nextF });
          NS.Toast(nextF ? 'Flashlight On' : 'Flashlight Off');
          renderControlCenter();
          return;
        }
        NS.State.patch({ controlCenterOpen: false }, 'overlay');
        NS.Router.open(act);
      });
    });

    var mirrorBtn = el.querySelector('#cc-mirror-btn');
    if (mirrorBtn) {
      mirrorBtn.addEventListener('click', function () {
        NS.Toast('No external displays detected');
      });
    }

    // Vertical slider drag/click handling
    el.querySelectorAll('[data-cc-slider]').forEach(function (slider) {
      var key = slider.getAttribute('data-cc-slider');
      function applyFromEvent(ev) {
        var rect = slider.getBoundingClientRect();
        var pct = Math.round(Math.max(10, Math.min(100, ((rect.bottom - ev.clientY) / rect.height) * 100)));
        var patch = {};
        patch[key] = pct;
        NS.State.patchDevice(patch);
        slider.querySelector('.cc-slider-fill').style.height = pct + '%';
      }
      slider.addEventListener('pointerdown', function (ev) {
        slider.setPointerCapture(ev.pointerId);
        applyFromEvent(ev);
        function onMove(mEv) { applyFromEvent(mEv); }
        function onUp() {
          slider.removeEventListener('pointermove', onMove);
          slider.removeEventListener('pointerup', onUp);
          NS.Bridge.send('phone:settings:update', NS.State.get().device);
        }
        slider.addEventListener('pointermove', onMove);
        slider.addEventListener('pointerup', onUp);
      });
    });
  }

  NS.ControlCenter = { render: renderControlCenter };
  NS.Router.register('home', { render: renderHomeScreen });
})(window);
