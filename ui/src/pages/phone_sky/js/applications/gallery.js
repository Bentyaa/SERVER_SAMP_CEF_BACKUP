/* ==========================================================================
   Gallery (Photos) Application — Grid, Favorites, Multi-Select & Viewer
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var filter = 'all'; // 'all' | 'favorites'
  var selectMode = false;
  var selectedIds = {};
  var viewingId = null;

  function renderViewer(photo) {
    return (
      '<div class="sky-sheet-backdrop" style="background:#000;justify-content:space-between;padding:58px 16px 28px;" data-gclose="1">' +
        '<div style="display:flex;align-items:center;justify-content:space-between;color:#fff;" onclick="event.stopPropagation()">' +
          '<button class="app-icon-btn" style="background:rgba(255,255,255,0.16);color:#fff;" data-gclose="1">' + Sky.Icons.ui('back', 18) + '</button>' +
          '<div style="text-align:center;">' +
            '<div style="font-size:14px;font-weight:700;">' + Sky.State.escapeHtml(photo.title) + '</div>' +
            '<div style="font-size:11px;opacity:0.65;">' + Sky.State.escapeHtml(photo.location + ' • ' + photo.timestamp) + '</div>' +
          '</div>' +
          '<div style="width:34px;"></div>' +
        '</div>' +
        '<div style="flex:1;display:flex;align-items:center;justify-content:center;padding:16px 0;" onclick="event.stopPropagation()">' +
          '<img src="' + Sky.Icons.sceneUri(photo.scene) + '" alt="' + Sky.State.escapeHtml(photo.title) + '" style="width:100%;max-height:460px;object-fit:contain;border-radius:18px;" />' +
        '</div>' +
        '<div style="display:flex;justify-content:space-around;padding:8px 0;" onclick="event.stopPropagation()">' +
          '<button class="sky-btn sky-btn--muted" style="background:rgba(255,255,255,0.14);color:' + (photo.favorite ? '#ff375f' : '#fff') + ';" data-gfav="' + photo.id + '">' +
            Sky.Icons.ui('heart', 17) + (photo.favorite ? ' Favorited' : ' Favorite') +
          '</button>' +
          '<button class="sky-btn sky-btn--danger" data-gdel-one="' + photo.id + '">' + Sky.Icons.ui('trash', 16) + ' Delete</button>' +
        '</div>' +
      '</div>'
    );
  }

  function render(container) {
    var s = Sky.State.get();
    var photos = (s.gallery || []).filter(function (p) {
      return filter === 'favorites' ? p.favorite : true;
    });
    var viewingPhoto = viewingId ? (s.gallery || []).find(function (p) { return p.id === viewingId; }) : null;
    var selectedCount = Object.keys(selectedIds).length;

    var gridHtml = photos.length === 0
      ? '<div class="sky-empty-state" style="margin-top:32px;"><div class="sky-empty-state__icon">' + Sky.Icons.ui('image', 24) + '</div><h4>Belum ada foto</h4><p>Ambil foto baru melalui aplikasi Kamera.</p><button class="sky-btn sky-btn--primary" data-gcam="1">Buka Kamera</button></div>'
      : '<div class="gallery-grid">' + photos.map(function (p) {
          var isSel = Boolean(selectedIds[p.id]);
          return '<div class="gallery-tile ' + (isSel ? 'is-selected' : '') + '" data-gphoto="' + p.id + '">' +
            '<img src="' + Sky.Icons.sceneUri(p.scene) + '" alt="' + Sky.State.escapeHtml(p.title) + '" />' +
            (selectMode
              ? '<div class="gallery-tile__check">' + (isSel ? '✓' : '') + '</div>'
              : (p.favorite ? '<span style="position:absolute;bottom:5px;right:6px;color:#ff375f;font-size:12px;">♥</span>' : '')) +
          '</div>';
        }).join('') + '</div>';

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">Photos</h1>' +
          '<button class="springboard-pill-btn" style="background:var(--sky-surface-variant);color:var(--sky-app-accent);" data-gselect="1">' + (selectMode ? 'Cancel' : 'Select') + '</button>' +
        '</div>' +
        '<div style="padding:0 16px 10px;">' +
          '<div class="sky-segment">' +
            '<button class="sky-segment__btn ' + (filter === 'all' ? 'is-active' : '') + '" data-gfilter="all">All (' + s.gallery.length + ')</button>' +
            '<button class="sky-segment__btn ' + (filter === 'favorites' ? 'is-active' : '') + '" data-gfilter="favorites">Favorites</button>' +
          '</div>' +
        '</div>' +
        '<div class="app-content scroll-y">' + gridHtml + '</div>' +
        (selectMode
          ? '<div class="app-tabbar" style="justify-content:space-between;padding:10px 18px;">' +
              '<span style="font-size:13px;font-weight:600;">' + selectedCount + ' dipilih</span>' +
              '<button class="sky-btn sky-btn--danger" style="padding:7px 14px;font-size:12px;" data-gdel-batch="1" ' + (selectedCount === 0 ? 'disabled' : '') + '>Hapus Terpilih</button>' +
            '</div>'
          : '') +
        (viewingPhoto ? renderViewer(viewingPhoto) : '') +
      '</div>';

    container.onclick = function (e) {
      if (e.target.closest('[data-gclose]')) {
        viewingId = null;
        render(container);
        return;
      }
      if (e.target.closest('[data-gcam]')) {
        Sky.Router.open('camera');
        return;
      }
      var fBtn = e.target.closest('[data-gfilter]');
      if (fBtn) {
        filter = fBtn.getAttribute('data-gfilter');
        render(container);
        return;
      }
      if (e.target.closest('[data-gselect]')) {
        selectMode = !selectMode;
        selectedIds = {};
        render(container);
        return;
      }
      var fav = e.target.closest('[data-gfav]');
      if (fav) {
        var fid = fav.getAttribute('data-gfav');
        Sky.State.mutate(function (st) {
          var p = st.gallery.find(function (x) { return x.id === fid; });
          if (p) p.favorite = !p.favorite;
        }, 'gallery');
        render(container);
        return;
      }
      var delOne = e.target.closest('[data-gdel-one]');
      if (delOne) {
        var did = delOne.getAttribute('data-gdel-one');
        Sky.State.mutate(function (st) {
          st.gallery = st.gallery.filter(function (x) { return x.id !== did; });
        }, 'gallery');
        Sky.Bridge.emit('phone:gallery:delete', did);
        viewingId = null;
        render(container);
        return;
      }
      if (e.target.closest('[data-gdel-batch]')) {
        var ids = Object.keys(selectedIds);
        Sky.State.mutate(function (st) {
          st.gallery = st.gallery.filter(function (x) { return !selectedIds[x.id]; });
        }, 'gallery');
        ids.forEach(function (id) { Sky.Bridge.emit('phone:gallery:delete', id); });
        selectMode = false;
        selectedIds = {};
        render(container);
        return;
      }
      var tile = e.target.closest('[data-gphoto]');
      if (tile) {
        var pid = tile.getAttribute('data-gphoto');
        if (selectMode) {
          if (selectedIds[pid]) delete selectedIds[pid];
          else selectedIds[pid] = true;
          render(container);
        } else {
          viewingId = pid;
          render(container);
        }
      }
    };
  }

  Sky.Router.register('gallery', {
    render: render,
    onDestroy: function () { viewingId = null; selectMode = false; selectedIds = {}; }
  });
})(window);
