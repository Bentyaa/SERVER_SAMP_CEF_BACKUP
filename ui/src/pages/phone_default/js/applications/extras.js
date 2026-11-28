/**
 * Additional Home Screen & Control Center Apps:
 * Weather, App Store, WhatsApp, Instagram, Snapchat, Spotify Music Player
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  var STORE_APPS = [
    { id: 'maps', name: 'San Andreas GPS', cat: 'Navigation', icon: 'assets/images/apps/maps.png', installed: true },
    { id: 'banking', name: 'MasterCard LS', cat: 'Finance', icon: 'assets/images/apps/mastercard.png', installed: true },
    { id: 'spotify', name: 'Spotify Radio', cat: 'Music', icon: 'assets/images/widgets/spotify-jetgiller.jpg', installed: true },
    { id: 'instagram', name: 'Snapgram LS', cat: 'Social', icon: 'assets/images/apps/instagram.png', installed: true }
  ];

  var IG_POSTS = [
    { user: 'gritdsgn', avatar: 'assets/images/gallery/photo-08.jpg', img: 'assets/images/gallery/photo-04.jpg', likes: 314, liked: false, caption: 'Midnight drift session at Vinewood Hills.' },
    { user: 'pablo.lsc', avatar: 'assets/images/gallery/photo-03.jpg', img: 'assets/images/gallery/photo-09.jpg', likes: 198, liked: true, caption: 'Fresh green LED build out of Los Santos Customs.' }
  ];

  // Music Controller shared with Dynamic Island & Control Center
  NS.MusicController = {
    handle: function (action) {
      var m = NS.State.get().music;
      if (!m || !m.tracks || !m.tracks.length) return;
      if (action === 'toggle') {
        m.playing = !m.playing;
        NS.State.patch({ diMode: m.playing ? 'music-compact' : 'idle' }, 'music');
      } else if (action === 'next') {
        m.trackIndex = (m.trackIndex + 1) % m.tracks.length;
        m.elapsed = 0;
        m.playing = true;
        NS.State.notify('music');
      } else if (action === 'prev') {
        m.trackIndex = (m.trackIndex - 1 + m.tracks.length) % m.tracks.length;
        m.elapsed = 0;
        m.playing = true;
        NS.State.notify('music');
      }
      NS.Bridge.send('phone:music:state', { playing: m.playing, track: m.tracks[m.trackIndex] });
    }
  };

  // Weather Detail
  NS.Router.register('weather', {
    render: function (container) {
      var w = NS.State.get().weather || {};
      var Fmt = NS.Format;
      container.innerHTML =
        '<section class="app-screen anim-app-open" style="background:var(--grad-weather)">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" style="color:#fff" id="wx-back">' + NS.Icons.chevronLeft(18) + ' Home</button><span></span><span></span></div>' +
          '<div style="text-align:center;padding:24px 18px">' +
            '<div style="font-size:28px;font-weight:700">' + Fmt.escapeHtml(w.city || 'Los Santos') + '</div>' +
            '<div style="font-size:86px;font-weight:200;line-height:1.05">' + (w.temp || 27) + '°</div>' +
            '<div style="font-size:18px;font-weight:600">' + Fmt.escapeHtml(w.condition || 'Mostly Sunny') + '</div>' +
            '<div style="font-size:15px;opacity:.88;margin-top:4px">H:' + (w.high || 31) + '°  L:' + (w.low || 11) + '°</div>' +
          '</div>' +
          '<div class="extra-card" style="background:rgba(0,0,0,0.22)">' +
            '<div style="font-size:12px;font-weight:700;opacity:.75;margin-bottom:10px">HOURLY FORECAST</div>' +
            '<div class="ww-hourly">' +
              (w.hourly || []).map(function (h) {
                return '<div class="ww-hour-item"><span class="ww-hour-label">' + Fmt.escapeHtml(h.time) + '</span>' + NS.Icons.sun(18) + '<span class="ww-hour-temp">' + h.temp + '°</span></div>';
              }).join('') +
            '</div>' +
          '</div>' +
        '</section>';
      container.querySelector('#wx-back').addEventListener('click', function () { NS.Router.home(); });
    }
  });

  // Spotify / Music Player
  NS.Router.register('spotify', {
    render: function (container) {
      var m = NS.State.get().music;
      var tr = m.tracks[m.trackIndex || 0];
      var Icons = NS.Icons;
      var Fmt = NS.Format;

      container.innerHTML =
        '<section class="app-screen anim-app-open" style="background:linear-gradient(180deg,#2c1e52 0%,#0b0b0e 60%)">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" style="color:#fff" id="sp-back">' + Icons.chevronLeft(18) + ' Home</button><span class="ios-nav-title">Music</span><span></span></div>' +
          '<div style="padding:18px 26px;text-align:center">' +
            '<img src="' + Fmt.escapeHtml(tr.cover) + '" style="width:240px;height:240px;border-radius:18px;object-fit:cover;margin:8px auto 18px;box-shadow:0 16px 34px rgba(0,0,0,0.55)" alt="">' +
            '<div style="font-size:22px;font-weight:800">' + Fmt.escapeHtml(tr.title) + '</div>' +
            '<div style="font-size:15px;color:var(--text-secondary);margin-top:4px">' + Fmt.escapeHtml(tr.artist) + '</div>' +
            '<div style="display:flex;justify-content:center;align-items:center;gap:30px;margin-top:24px">' +
              '<button type="button" data-sp="prev" style="color:#fff">' + Icons.prev(26) + '</button>' +
              '<button type="button" data-sp="toggle" style="width:62px;height:62px;border-radius:50%;background:var(--accent-spotify);color:#000;display:flex;align-items:center;justify-content:center">' + (m.playing ? Icons.pause(26) : Icons.play(26)) + '</button>' +
              '<button type="button" data-sp="next" style="color:#fff">' + Icons.next(26) + '</button>' +
            '</div>' +
          '</div>' +
          '<div class="scroll-y" style="flex:1;padding:0 18px">' +
            m.tracks.map(function (t, i) {
              return '<div class="ios-row is-clickable" data-track-idx="' + i + '" style="border-radius:12px;background:' + (i === m.trackIndex ? 'rgba(255,255,255,0.1)' : 'transparent') + '">' +
                '<img src="' + t.cover + '" style="width:40px;height:40px;border-radius:8px;object-fit:cover" alt="">' +
                '<div style="flex:1"><div style="font-size:14px;font-weight:700">' + Fmt.escapeHtml(t.title) + '</div><div style="font-size:12px;color:var(--text-muted)">' + Fmt.escapeHtml(t.artist) + '</div></div>' +
                '<span style="font-size:12px;color:var(--text-muted)">' + Fmt.formatDuration(t.duration) + '</span>' +
              '</div>';
            }).join('') +
          '</div>' +
        '</section>';

      container.querySelector('#sp-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelectorAll('[data-sp]').forEach(function (b) {
        b.addEventListener('click', function () { NS.MusicController.handle(b.getAttribute('data-sp')); NS.Router.refresh(); });
      });
      container.querySelectorAll('[data-track-idx]').forEach(function (row) {
        row.addEventListener('click', function () {
          m.trackIndex = Number(row.getAttribute('data-track-idx'));
          m.elapsed = 0;
          m.playing = true;
          NS.State.patch({ diMode: 'music-compact' }, 'music');
          NS.Router.refresh();
        });
      });
    }
  });

  // App Store
  NS.Router.register('appstore', {
    render: function (container) {
      var Fmt = NS.Format;
      container.innerHTML =
        '<section class="app-screen anim-app-open">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" id="as-back">' + NS.Icons.chevronLeft(18) + ' Home</button><span class="ios-nav-title">App Store</span><span></span></div>' +
          '<div class="ios-large-title">Apps</div>' +
          '<div class="scroll-y" style="flex:1">' +
            '<div class="extra-card" style="padding:0;overflow:hidden">' +
              '<img src="assets/images/widgets/appstore-car.jpg" style="width:100%;height:132px;object-fit:cover" alt="">' +
              '<div style="padding:12px 14px"><div style="font-size:11px;font-weight:800;color:var(--accent-blue)">FEATURED FOR SA-MP</div><div style="font-size:18px;font-weight:800;margin-top:2px">Must-Have Apps for Los Santos</div></div>' +
            '</div>' +
            '<div class="ios-card-group">' +
              STORE_APPS.map(function (a) {
                return '<div class="ios-row">' +
                  '<img src="' + a.icon + '" style="width:44px;height:44px;border-radius:11px;object-fit:cover" alt="">' +
                  '<div style="flex:1"><div style="font-size:14.5px;font-weight:700">' + Fmt.escapeHtml(a.name) + '</div><div style="font-size:12px;color:var(--text-muted)">' + a.cat + '</div></div>' +
                  '<button type="button" data-launch-app="' + a.id + '" style="padding:6px 14px;border-radius:16px;background:rgba(89,154,248,0.2);color:var(--accent-blue);font-size:12.5px;font-weight:800">OPEN</button>' +
                '</div>';
              }).join('') +
            '</div>' +
          '</div>' +
        '</section>';
      container.querySelector('#as-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelectorAll('[data-launch-app]').forEach(function (b) {
        b.addEventListener('click', function () { NS.Router.open(b.getAttribute('data-launch-app')); });
      });
    }
  });

  // Instagram
  NS.Router.register('instagram', {
    render: function (container) {
      var Fmt = NS.Format;
      container.innerHTML =
        '<section class="app-screen anim-app-open">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" style="color:#fff" id="ig-back">' + NS.Icons.chevronLeft(18) + '</button><span class="ios-nav-title">Instagram</span><button type="button" class="ios-nav-btn" style="color:#fff" id="ig-cam">' + NS.Icons.plus(20) + '</button></div>' +
          '<div class="scroll-y" style="flex:1">' +
            IG_POSTS.map(function (p, i) {
              return '<article style="border-top:1px solid rgba(255,255,255,0.08);padding-bottom:16px">' +
                '<div style="display:flex;align-items:center;gap:10px;padding:10px 14px"><img src="' + p.avatar + '" style="width:32px;height:32px;border-radius:50%;object-fit:cover" alt=""><strong style="font-size:13.5px">' + Fmt.escapeHtml(p.user) + '</strong></div>' +
                '<img src="' + p.img + '" style="width:100%;height:240px;object-fit:cover" alt="">' +
                '<div style="padding:10px 14px 4px;display:flex;align-items:center;gap:12px">' +
                  '<button type="button" data-ig-like="' + i + '" style="color:' + (p.liked ? 'var(--accent-red)' : '#fff') + '">' + NS.Icons.heart(22) + '</button>' +
                  '<span style="font-size:13px;font-weight:700">' + p.likes + ' likes</span>' +
                '</div>' +
                '<div style="padding:0 14px;font-size:13px;color:rgba(255,255,255,0.88)"><strong>' + Fmt.escapeHtml(p.user) + '</strong> ' + Fmt.escapeHtml(p.caption) + '</div>' +
              '</article>';
            }).join('') +
          '</div>' +
        '</section>';
      container.querySelector('#ig-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelector('#ig-cam').addEventListener('click', function () { NS.Router.open('camera'); });
      container.querySelectorAll('[data-ig-like]').forEach(function (btn) {
        btn.addEventListener('click', function () {
          var post = IG_POSTS[Number(btn.getAttribute('data-ig-like'))];
          post.liked = !post.liked;
          post.likes += post.liked ? 1 : -1;
          NS.Router.refresh();
        });
      });
    }
  });

  // WhatsApp (links cleanly to shared contacts/messages)
  NS.Router.register('whatsapp', {
    render: function (container) {
      var threads = NS.State.get().messages || [];
      var Fmt = NS.Format;
      container.innerHTML =
        '<section class="app-screen anim-app-open" style="background:#0b141a">' +
          '<div class="ios-nav"><button type="button" class="ios-nav-btn" style="color:#25d366" id="wa-back">' + NS.Icons.chevronLeft(18) + ' Home</button><span class="ios-nav-title">WhatsApp</span><span></span></div>' +
          '<div class="ios-large-title" style="color:#e9edef">Chats</div>' +
          '<div class="scroll-y" style="flex:1">' +
            threads.map(function (t) {
              var last = t.items[t.items.length - 1];
              return '<div class="msg-thread-row" data-wa-open="' + Fmt.escapeHtml(t.number) + '">' +
                '<img class="msg-avatar" src="' + Fmt.escapeHtml(t.avatar) + '" alt="">' +
                '<div class="msg-meta"><div class="msg-meta-top"><span class="msg-name">' + Fmt.escapeHtml(t.contactName) + '</span><span class="msg-time">' + Fmt.escapeHtml(t.time) + '</span></div>' +
                '<div class="msg-preview">' + Fmt.escapeHtml(last ? (last.text || 'Media attachment') : '') + '</div></div>' +
              '</div>';
            }).join('') +
          '</div>' +
        '</section>';
      container.querySelector('#wa-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelectorAll('[data-wa-open]').forEach(function (r) {
        r.addEventListener('click', function () { NS.Router.open('messages', { openNumber: r.getAttribute('data-wa-open') }); });
      });
    }
  });

  // Snapchat (Quick Snap Story view + launch Camera)
  NS.Router.register('snapchat', {
    render: function (container) {
      var gal = NS.State.get().gallery || [];
      var story = (gal[0] && gal[0].src) || 'assets/images/gallery/photo-01.jpg';
      container.innerHTML =
        '<section class="app-screen no-pad-top no-pad-bottom anim-app-open" style="background:#000">' +
          '<img src="' + story + '" style="width:100%;height:100%;object-fit:cover;opacity:.85" alt="">' +
          '<div style="position:absolute;top:58px;left:16px;right:16px;display:flex;justify-content:space-between;align-items:center">' +
            '<button type="button" id="sc-back" style="padding:7px 14px;border-radius:18px;background:rgba(0,0,0,0.55);color:#fff;font-weight:700;font-size:13px">← Home</button>' +
            '<span style="padding:5px 12px;border-radius:16px;background:#fffc00;color:#000;font-weight:800;font-size:12px">Los Santos Story</span>' +
          '</div>' +
          '<div style="position:absolute;bottom:42px;left:24px;right:24px">' +
            '<button type="button" class="primary-cta" style="background:#fffc00;color:#000" id="sc-cam">Open Snap Camera</button>' +
          '</div>' +
        '</section>';
      container.querySelector('#sc-back').addEventListener('click', function () { NS.Router.home(); });
      container.querySelector('#sc-cam').addEventListener('click', function () { NS.Router.open('camera'); });
    }
  });
})(window);
