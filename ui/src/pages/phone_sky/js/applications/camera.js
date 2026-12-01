/* ==========================================================================
   Camera Application — Viewfinder, Zoom, Flash, Mode & Live Gallery Save
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var SCENES = ['skyline', 'beach', 'downtown', 'venturas', 'chiliad', 'bridge'];
  var sceneIdx = 0;
  var zoomLevel = 1;
  var flashOn = false;
  var mode = 'photo'; // 'photo' | 'video'
  var recording = false;

  function render(container) {
    var s = Sky.State.get();
    var scene = SCENES[sceneIdx % SCENES.length];
    var latest = (s.gallery || [])[0];

    container.innerHTML =
      '<div class="app-shell" style="background:#000;color:#fff;">' +
        '<div class="app-header">' +
          '<button class="app-icon-btn" style="background:rgba(255,255,255,0.14);color:' + (flashOn ? '#ffd60a' : '#fff') + ';" data-cam="flash" title="Flash">' + Sky.Icons.ui('sun', 17) + '</button>' +
          '<span style="font-size:12px;font-weight:700;letter-spacing:0.6px;color:' + (recording ? '#ff453a' : 'rgba(255,255,255,0.75)') + ';">' +
            (recording ? '● REC' : (mode === 'video' ? 'VIDEO HD 60' : 'PHOTO 48MP')) +
          '</span>' +
          '<button class="app-icon-btn" style="background:rgba(255,255,255,0.14);color:#fff;" data-cam="flip" title="Switch Scene / Lens">' + Sky.Icons.ui('flip', 17) + '</button>' +
        '</div>' +

        '<div class="camera-viewfinder">' +
          '<img src="' + Sky.Icons.sceneUri(scene) + '" alt="Camera Viewfinder" style="width:100%;height:100%;object-fit:cover;transform:scale(' + zoomLevel + ');transition:transform 0.22s ease;" />' +
          '<div class="camera-flash" id="cam-flash"></div>' +
          '<div style="position:absolute;bottom:14px;display:flex;gap:6px;background:rgba(0,0,0,0.48);padding:4px 8px;border-radius:999px;">' +
            [0.8, 1, 1.5].map(function (z, idx) {
              var lbl = idx === 0 ? '0.5x' : (idx === 1 ? '1x' : '2x');
              return '<button data-cam-zoom="' + z + '" style="width:30px;height:30px;border-radius:50%;font-size:11px;font-weight:700;background:' + (zoomLevel === z ? '#ffd60a;color:#000' : 'transparent;color:#fff') + ';">' + lbl + '</button>';
            }).join('') +
          '</div>' +
        '</div>' +

        '<div style="display:flex;justify-content:center;gap:18px;padding-top:12px;font-size:12px;font-weight:700;letter-spacing:0.6px;">' +
          '<button data-cam-mode="photo" style="color:' + (mode === 'photo' ? '#ffd60a' : 'rgba(255,255,255,0.55)') + ';">PHOTO</button>' +
          '<button data-cam-mode="video" style="color:' + (mode === 'video' ? '#ffd60a' : 'rgba(255,255,255,0.55)') + ';">VIDEO</button>' +
        '</div>' +

        '<div class="camera-controls">' +
          '<button data-cam="open-gallery" style="width:46px;height:46px;border-radius:12px;overflow:hidden;border:1.5px solid rgba(255,255,255,0.35);background:#1c1c1e;">' +
            (latest ? '<img src="' + Sky.Icons.sceneUri(latest.scene) + '" style="width:100%;height:100%;object-fit:cover;" />' : '') +
          '</button>' +
          '<button class="shutter-btn ' + (mode === 'video' ? 'is-video' : '') + ' ' + (recording ? 'is-recording' : '') + '" data-cam="shutter" title="Capture"><div class="shutter-btn__core"></div></button>' +
          '<button class="app-icon-btn" style="width:46px;height:46px;background:rgba(255,255,255,0.14);color:#fff;" data-cam="flip">' + Sky.Icons.ui('refresh', 18) + '</button>' +
        '</div>' +
      '</div>';

    container.onclick = function (e) {
      var zBtn = e.target.closest('[data-cam-zoom]');
      if (zBtn) {
        zoomLevel = Number(zBtn.getAttribute('data-cam-zoom'));
        render(container);
        return;
      }
      var mBtn = e.target.closest('[data-cam-mode]');
      if (mBtn) {
        mode = mBtn.getAttribute('data-cam-mode');
        recording = false;
        render(container);
        return;
      }
      var actEl = e.target.closest('[data-cam]');
      if (!actEl) return;
      var act = actEl.getAttribute('data-cam');

      if (act === 'flash') {
        flashOn = !flashOn;
        render(container);
      } else if (act === 'flip') {
        sceneIdx = (sceneIdx + 1) % SCENES.length;
        render(container);
      } else if (act === 'open-gallery') {
        Sky.Router.open('gallery');
      } else if (act === 'shutter') {
        if (mode === 'video') {
          recording = !recording;
          if (Sky.Audio) Sky.Audio.tap();
          render(container);
          return;
        }
        if (Sky.Audio) Sky.Audio.shutter();
        var flashEl = container.querySelector('#cam-flash');
        if (flashEl) {
          flashEl.classList.remove('is-flashing');
          void flashEl.offsetWidth;
          flashEl.classList.add('is-flashing');
        }
        var p = Sky.State.get().gps.player;
        var photo = {
          id: 'ph-' + Date.now(),
          title: 'Capture — ' + (p.zone || 'Los Santos'),
          location: p.zone || 'Los Santos',
          timestamp: 'Today, ' + Sky.State.formatClock(),
          favorite: false,
          scene: scene
        };
        Sky.State.mutate(function (st) { st.gallery.unshift(photo); }, 'gallery');
        Sky.Bridge.emit('phone:camera:capture', photo);
        global.setTimeout(function () { render(container); }, 260);
      }
    };
  }

  Sky.Router.register('camera', { render: render });
})(window);
