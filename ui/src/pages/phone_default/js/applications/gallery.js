/**
 * Gallery / Photos Application (Figma Gallery 1:1549 & Gallery In 1:1636)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var view = 'albums'; // 'albums' | 'grid'
  var activeAlbum = 'Recents';
  var activeTab = 'albums'; // 'library' | 'foryou' | 'albums' | 'search'
  var selectMode = false;
  var selectedIds = {};

  function openLightbox(photo) {
    var modalRoot = document.getElementById('modal-root');
    if (!modalRoot || !photo) return;
    var Icons = NS.Icons;

    modalRoot.classList.remove('hidden');
    modalRoot.innerHTML =
      '<div style="width:100%;height:100%;background:rgba(0,0,0,0.96);display:flex;flex-direction:column;padding:58px 0 34px">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="lb-close">' + Icons.chevronLeft(18) + ' Back</button>' +
          '<span class="ios-nav-title">' + NS.Format.escapeHtml(photo.album || 'Photo') + '</span>' +
          '<button type="button" class="ios-nav-btn" id="lb-fav" style="color:' + (photo.favorite ? 'var(--accent-red)' : '#fff') + '">' + Icons.heart(20) + '</button>' +
        '</div>' +
        '<div style="flex:1;display:flex;align-items:center;justify-content:center;padding:12px">' +
          '<img src="' + NS.Format.escapeHtml(photo.src) + '" style="max-height:100%;max-width:100%;border-radius:12px;object-fit:contain" alt="">' +
        '</div>' +
        '<div style="display:flex;justify-content:space-around;padding:10px 18px 0">' +
          '<button type="button" class="ios-nav-btn" id="lb-wallpaper">Set Wallpaper</button>' +
          '<button type="button" class="ios-nav-btn" style="color:var(--accent-red)" id="lb-delete">' + Icons.trash(18) + ' Delete</button>' +
        '</div>' +
      '</div>';

    function close() {
      modalRoot.classList.add('hidden');
      modalRoot.innerHTML = '';
    }

    modalRoot.querySelector('#lb-close').addEventListener('click', close);
    modalRoot.querySelector('#lb-fav').addEventListener('click', function () {
      photo.favorite = !photo.favorite;
      NS.Toast(photo.favorite ? 'Added to Favorites' : 'Removed from Favorites');
      openLightbox(photo);
    });
    modalRoot.querySelector('#lb-wallpaper').addEventListener('click', function () {
      NS.State.patchDevice({ wallpaper: photo.src, lockWallpaper: photo.src });
      NS.Bridge.send('phone:settings:update', { wallpaper: photo.src });
      NS.Toast('Wallpaper updated from Gallery');
      close();
    });
    modalRoot.querySelector('#lb-delete').addEventListener('click', function () {
      var st = NS.State.get();
      st.gallery = st.gallery.filter(function (g) { return g.id !== photo.id; });
      NS.Bridge.send('phone:gallery:delete', { id: photo.id });
      NS.Toast('Photo deleted');
      close();
      NS.Router.refresh();
    });
  }

  function renderAlbums(container) {
    var st = NS.State.get();
    var photos = st.gallery || [];
    var Icons = NS.Icons;

    var albums = [
      { name: 'Recents', count: photos.length, cover: (photos[0] && photos[0].src) || 'assets/images/gallery/photo-01.jpg' },
      { name: 'GRITDSGN', count: photos.filter(function (p) { return p.album === 'GRITDSGN'; }).length, cover: 'assets/images/gallery/photo-02.jpg' },
      { name: 'Favorites', count: photos.filter(function (p) { return p.favorite; }).length, cover: 'assets/images/gallery/photo-03.jpg' },
      { name: 'FIGMA PROJECT', count: photos.filter(function (p) { return p.album === 'FIGMA PROJECT'; }).length, cover: 'assets/images/gallery/photo-04.jpg' }
    ];

    var people = [
      'assets/images/gallery/photo-05.jpg',
      'assets/images/gallery/photo-03.jpg',
      'assets/images/gallery/photo-06.jpg',
      'assets/images/gallery/photo-01.jpg'
    ];

    var cardsHtml = albums.map(function (a) {
      return (
        '<button type="button" class="album-card" data-open-album="' + a.name + '">' +
          '<img src="' + a.cover + '" alt="' + a.name + '">' +
          '<div class="album-card-title">' + a.name + '</div>' +
          '<div class="album-card-count">' + a.count + '</div>' +
        '</button>'
      );
    }).join('');

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="gal-add-cam" title="Take New Photo">' + Icons.plus(22) + '</button>' +
          '<span></span><span></span>' +
        '</div>' +
        '<div class="ios-large-title" style="border-bottom:1px solid var(--border-hairline);padding-bottom:10px">Albums</div>' +
        '<div class="scroll-y" style="flex:1">' +
          '<div style="display:flex;justify-content:space-between;align-items:baseline;padding:12px 18px 2px">' +
            '<span style="font-size:20px;font-weight:800">My Albums</span>' +
            '<button type="button" class="ios-nav-btn" style="font-size:14.5px" id="gal-see-all">See All</button>' +
          '</div>' +
          '<div class="albums-grid">' + cardsHtml + '</div>' +
          '<div style="border-top:1px solid var(--border-hairline);padding:12px 18px 2px;font-size:20px;font-weight:800">People &amp; Places</div>' +
          '<div class="people-row">' +
            people.map(function (src) { return '<img class="people-avatar" src="' + src + '" data-open-album="Recents" alt="">'; }).join('') +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#gal-add-cam').addEventListener('click', function () { NS.Router.open('camera'); });
    container.querySelector('#gal-see-all').addEventListener('click', function () {
      activeAlbum = 'Recents';
      view = 'grid';
      NS.Router.refresh();
    });
    container.querySelectorAll('[data-open-album]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        activeAlbum = btn.getAttribute('data-open-album');
        view = 'grid';
        selectMode = false;
        selectedIds = {};
        NS.Router.refresh();
      });
    });
  }

  function renderGrid(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var photos = (st.gallery || []).filter(function (p) {
      if (activeTab === 'library' || activeAlbum === 'Recents') return true;
      if (activeAlbum === 'Favorites' || activeTab === 'foryou') return p.favorite;
      return p.album === activeAlbum;
    });

    var gridHtml = photos.length ? (
      '<div class="gallery-photo-grid">' +
        photos.map(function (p) {
          var isSel = Boolean(selectedIds[p.id]);
          return (
            '<div class="gallery-grid-item' + (isSel ? ' is-selected' : '') + '" data-photo-id="' + p.id + '">' +
              '<img src="' + NS.Format.escapeHtml(p.src) + '" loading="lazy" alt="">' +
              (selectMode ? '<span class="gallery-select-check">' + (isSel ? '✓' : '') + '</span>' : '') +
            '</div>'
          );
        }).join('') +
      '</div>'
    ) : '<div class="app-empty-state"><h3>No Photos</h3><p>Take photos with the Camera app to populate this album.</p></div>';

    var selCount = Object.keys(selectedIds).length;

    container.innerHTML =
      '<section class="app-screen no-pad-bottom anim-slide-in">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" style="color:#fff" id="gal-back-albums">' + Icons.chevronLeft(20) + ' ' + NS.Format.escapeHtml(activeAlbum) + '</button>' +
          '<div style="display:flex;gap:8px;align-items:center">' +
            (selectMode && selCount > 0 ? '<button type="button" class="ios-nav-btn" style="color:var(--accent-red);font-size:13.5px" id="gal-del-sel">Delete (' + selCount + ')</button>' : '') +
            '<button type="button" id="gal-select-btn" style="padding:5px 12px;border-radius:16px;background:rgba(255,255,255,0.16);color:#fff;font-size:13px;font-weight:700">' + (selectMode ? 'Cancel' : 'Select') + '</button>' +
          '</div>' +
        '</div>' +
        '<div class="scroll-y" style="flex:1">' + gridHtml + '</div>' +
        '<nav class="gallery-tabbar">' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'library' ? ' is-active' : '') + '" data-gal-tab="library">' + Icons.image(19) + '<span>Library</span></button>' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'foryou' ? ' is-active' : '') + '" data-gal-tab="foryou">' + Icons.heart(19) + '<span>For You</span></button>' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'albums' ? ' is-active' : '') + '" data-gal-tab="albums">' + Icons.albums(19) + '<span>Albums</span></button>' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'search' ? ' is-active' : '') + '" data-gal-tab="search">' + Icons.search(19) + '<span>Search</span></button>' +
        '</nav>' +
      '</section>';

    container.querySelector('#gal-back-albums').addEventListener('click', function () {
      view = 'albums';
      selectMode = false;
      selectedIds = {};
      NS.Router.refresh();
    });

    container.querySelector('#gal-select-btn').addEventListener('click', function () {
      selectMode = !selectMode;
      selectedIds = {};
      NS.Router.refresh();
    });

    var delBtn = container.querySelector('#gal-del-sel');
    if (delBtn) {
      delBtn.addEventListener('click', function () {
        st.gallery = st.gallery.filter(function (p) { return !selectedIds[p.id]; });
        NS.Toast('Deleted ' + selCount + ' photo(s)');
        selectMode = false;
        selectedIds = {};
        NS.Router.refresh();
      });
    }

    container.querySelectorAll('[data-photo-id]').forEach(function (el) {
      el.addEventListener('click', function () {
        var pid = el.getAttribute('data-photo-id');
        if (selectMode) {
          if (selectedIds[pid]) delete selectedIds[pid];
          else selectedIds[pid] = true;
          NS.Router.refresh();
        } else {
          var photo = st.gallery.find(function (p) { return p.id === pid; });
          openLightbox(photo);
        }
      });
    });

    container.querySelectorAll('[data-gal-tab]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var tab = btn.getAttribute('data-gal-tab');
        activeTab = tab;
        if (tab === 'albums') { view = 'albums'; }
        else if (tab === 'library') { activeAlbum = 'Recents'; view = 'grid'; }
        else if (tab === 'foryou') { activeAlbum = 'Favorites'; view = 'grid'; }
        else if (tab === 'search') { NS.Toast('Showing all ' + st.gallery.length + ' photos'); activeAlbum = 'Recents'; }
        NS.Router.refresh();
      });
    });
  }

  function renderGallery(container, params) {
    if (params && params.album) {
      activeAlbum = params.album;
      view = 'grid';
      params.album = null;
    }
    if (view === 'grid') renderGrid(container);
    else renderAlbums(container);
  }

  NS.Router.register('gallery', { render: renderGallery });
})(window);
