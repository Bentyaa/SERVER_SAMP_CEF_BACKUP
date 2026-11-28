/**
 * Camera Application (Figma iPhone Camera 1:1456)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var zoomLevel = '1x';
  var flashOn = false;
  var nightOn = false;
  var liveOn = true;
  var frontCamera = false;

  var REAR_SCENES = [
    'assets/images/gallery/photo-07.jpg',
    'assets/images/gallery/photo-04.jpg',
    'assets/images/gallery/photo-10.jpg',
    'assets/images/gallery/photo-16.jpg'
  ];
  var FRONT_SCENES = [
    'assets/images/gallery/photo-05.jpg',
    'assets/images/gallery/photo-01.jpg'
  ];
  var sceneIdx = 0;

  function renderCamera(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var scenes = frontCamera ? FRONT_SCENES : REAR_SCENES;
    var activeSrc = scenes[sceneIdx % scenes.length];
    var latestPhoto = (st.gallery && st.gallery[0] && st.gallery[0].src) || 'assets/images/gallery/photo-04.jpg';

    var scaleVal = zoomLevel === '0.5' ? '1' : '1.14';
    var filterVal = nightOn ? 'brightness(1.22) contrast(1.08)' : 'none';

    container.innerHTML =
      '<section class="camera-screen anim-app-open">' +
        '<div class="camera-top-bar">' +
          '<div class="camera-top-group">' +
            '<button type="button" class="cam-tool-btn' + (flashOn ? ' is-active' : '') + '" id="cam-flash" title="Flash">' + Icons.zap(15) + '</button>' +
            '<button type="button" class="cam-tool-btn' + (nightOn ? ' is-active' : '') + '" id="cam-night" title="Night Mode">' + Icons.moon(14) + '</button>' +
          '</div>' +
          '<button type="button" class="cam-tool-btn' + (liveOn ? ' is-active' : '') + '" id="cam-live" title="Live Photo">◎</button>' +
        '</div>' +
        '<div class="camera-viewfinder">' +
          '<img class="camera-preview-img" id="cam-preview" src="' + activeSrc + '" style="transform:scale(' + scaleVal + ');filter:' + filterVal + '" alt="Viewfinder">' +
          '<div class="camera-grid-lines"><span></span><span></span><span></span><span></span><span></span><span></span><span></span><span></span><span></span></div>' +
          '<div class="camera-zoom-pill">' +
            '<button type="button" class="cam-zoom-btn' + (zoomLevel === '0.5' ? ' is-active' : '') + '" data-zoom="0.5">0,5</button>' +
            '<button type="button" class="cam-zoom-btn' + (zoomLevel === '1x' ? ' is-active' : '') + '" data-zoom="1x">1x</button>' +
          '</div>' +
          '<div class="camera-flash-fx" id="cam-flash-fx"></div>' +
        '</div>' +
        '<div class="camera-bottom-bar">' +
          '<div class="camera-mode-label">PHOTO</div>' +
          '<div class="camera-controls-row">' +
            '<button type="button" class="cam-thumb-btn" id="cam-open-gal" title="Open Gallery"><img src="' + NS.Format.escapeHtml(latestPhoto) + '" alt=""></button>' +
            '<button type="button" class="cam-shutter-btn" id="cam-shutter" aria-label="Take Photo"></button>' +
            '<button type="button" class="cam-flip-btn" id="cam-flip" title="Flip Camera">' + Icons.flip(22) + '</button>' +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#cam-flash').addEventListener('click', function () { flashOn = !flashOn; NS.Router.refresh(); });
    container.querySelector('#cam-night').addEventListener('click', function () { nightOn = !nightOn; NS.Router.refresh(); });
    container.querySelector('#cam-live').addEventListener('click', function () { liveOn = !liveOn; NS.Router.refresh(); });

    container.querySelectorAll('[data-zoom]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        zoomLevel = btn.getAttribute('data-zoom');
        NS.Router.refresh();
      });
    });

    container.querySelector('#cam-flip').addEventListener('click', function () {
      frontCamera = !frontCamera;
      sceneIdx++;
      NS.Router.refresh();
    });

    container.querySelector('#cam-open-gal').addEventListener('click', function () {
      NS.Router.open('gallery', { album: 'Recents' });
    });

    container.querySelector('#cam-shutter').addEventListener('click', function () {
      var fx = container.querySelector('#cam-flash-fx');
      if (fx) {
        fx.classList.remove('is-flashing');
        void fx.offsetWidth;
        fx.classList.add('is-flashing');
      }
      var newPhoto = {
        id: NS.Format.uid('g'),
        src: activeSrc,
        album: 'Recents',
        favorite: false,
        date: 'Just now'
      };
      st.gallery.unshift(newPhoto);
      NS.Bridge.send('phone:camera:capture', { id: newPhoto.id, zoom: zoomLevel, front: frontCamera, flash: flashOn });
      NS.Toast('Saved to Gallery');
      sceneIdx++;
      setTimeout(function () {
        if (NS.Router.getCurrent() === 'camera') NS.Router.refresh();
      }, 240);
    });
  }

  NS.Router.register('camera', { render: renderCamera });
})(window);
