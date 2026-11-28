/**
 * Photos / Gallery Application
 * Features: Albums filter (All, Favorites, Camera Roll), 3-column square grid,
 * Fullscreen Lightbox viewer with Favorite, Set as Wallpaper, and Delete actions.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let album = 'all';
    let viewingId = null;

    function render(root, st) {
        const allPhotos = st.photos || [];
        const filtered = allPhotos.filter(function (p) {
            if (album === 'favorites') return p.favorite;
            if (album === 'camera') return p.album === 'Camera Roll';
            return true;
        });

        const gridHtml = filtered.length
            ? '<div class="photo-grid">' + filtered.map(function (p) {
                return (
                    '<button type="button" class="photo-cell" data-photo-id="' + State.escapeHtml(p.id) + '" style="background-image:url(\'' + State.escapeHtml(p.url) + '\');" aria-label="' + State.escapeHtml(p.title) + '">' +
                        (p.favorite ? '<span class="photo-fav-dot">' + Icons.UI.heart + '</span>' : '') +
                    '</button>'
                );
            }).join('') + '</div>'
            : '<div class="ios-empty-state"><div class="ios-empty-icon">' + Icons.APP_SVGS.photos + '</div><div class="ios-empty-title">No Photos</div><div class="ios-empty-sub">Open the Camera app to capture new shots of Los Santos.</div></div>';

        const activePhoto = viewingId ? allPhotos.find(function (p) { return p.id === viewingId; }) : null;
        let lightboxHtml = '';
        if (activePhoto) {
            lightboxHtml =
                '<div class="photo-lightbox">' +
                    '<div class="app-header" style="background:rgba(0,0,0,0.85);">' +
                        '<div class="app-topbar">' +
                            '<button type="button" class="ios-link-btn" id="lb-close">' + Icons.UI.back + '<span>Photos</span></button>' +
                            '<div style="text-align:center;">' +
                                '<div style="font-size:15px;font-weight:700;color:#fff;">' + State.escapeHtml(activePhoto.title) + '</div>' +
                                '<div style="font-size:11.5px;color:rgba(255,255,255,0.65);">' + State.escapeHtml(activePhoto.location) + ' · ' + State.escapeHtml(activePhoto.date) + '</div>' +
                            '</div>' +
                            '<div style="width:58px;"></div>' +
                        '</div>' +
                    '</div>' +
                    '<div class="photo-lightbox-img" style="background-image:url(\'' + State.escapeHtml(activePhoto.url) + '\');"></div>' +
                    '<div style="padding:12px 24px calc(16px + var(--safe-bottom));display:flex;justify-content:space-between;align-items:center;background:rgba(0,0,0,0.88);">' +
                        '<button type="button" id="lb-fav" style="display:flex;flex-direction:column;align-items:center;gap:4px;font-size:11px;color:' + (activePhoto.favorite ? '#ff375f' : '#ffffff') + ';">' + Icons.UI.heart + '<span>Favorite</span></button>' +
                        '<button type="button" id="lb-wp" style="padding:8px 16px;border-radius:99px;background:rgba(255,255,255,0.16);color:#fff;font-size:13px;font-weight:600;">Set Wallpaper</button>' +
                        '<button type="button" id="lb-del" style="display:flex;flex-direction:column;align-items:center;gap:4px;font-size:11px;color:#ff453a;">' + Icons.UI.trash + '<span>Delete</span></button>' +
                    '</div>' +
                '</div>';
        }

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title"></div>' +
                    '<button type="button" class="ios-icon-btn" id="photos-open-cam" title="Open Camera">' + Icons.APP_SVGS.camera + '</button>' +
                '</div>' +
                '<h1 class="app-large-title">Photos</h1>' +
                '<div class="ios-segmented" style="margin-top:10px;">' +
                    '<button type="button" data-ph-album="all" class="' + (album === 'all' ? 'active' : '') + '">All (' + allPhotos.length + ')</button>' +
                    '<button type="button" data-ph-album="favorites" class="' + (album === 'favorites' ? 'active' : '') + '">Favorites</button>' +
                    '<button type="button" data-ph-album="camera" class="' + (album === 'camera' ? 'active' : '') + '">Camera Roll</button>' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' + gridHtml + '</div>' +
            lightboxHtml;

        root.querySelector('#photos-open-cam').addEventListener('click', function () { Router.openApp('camera'); });
        root.querySelectorAll('[data-ph-album]').forEach(function (b) {
            b.addEventListener('click', function () {
                album = b.getAttribute('data-ph-album');
                render(root, State.get());
            });
        });
        root.querySelectorAll('[data-photo-id]').forEach(function (cell) {
            cell.addEventListener('click', function () {
                viewingId = cell.getAttribute('data-photo-id');
                render(root, State.get());
            });
        });

        if (activePhoto) {
            root.querySelector('#lb-close').addEventListener('click', function () {
                viewingId = null;
                render(root, State.get());
            });
            root.querySelector('#lb-fav').addEventListener('click', function () {
                Sound.playTap();
                Bridge.request('phone:photoFavorite', { id: activePhoto.id }).then(function () {
                    const updated = State.get().photos.map(function (p) {
                        return p.id === activePhoto.id ? Object.assign({}, p, { favorite: !p.favorite }) : p;
                    });
                    State.set({ photos: updated }, 'photos');
                });
            });
            root.querySelector('#lb-wp').addEventListener('click', function () {
                State.updateSettings({ wallpaper: activePhoto.url, lockWallpaper: activePhoto.url });
                global.SDPhoneUI.pushNotification({ app: 'photos', title: 'Wallpaper Applied', message: activePhoto.title + ' set as wallpaper.' }, false);
            });
            root.querySelector('#lb-del').addEventListener('click', function () {
                global.SDPhoneUI.openAlert('Delete Photo?', 'This photo will be permanently removed from your gallery.', [
                    { label: 'Cancel' },
                    {
                        label: 'Delete',
                        danger: true,
                        onClick: function () {
                            Bridge.request('phone:photoDelete', { id: activePhoto.id }).then(function () {
                                const updated = State.get().photos.filter(function (p) { return p.id !== activePhoto.id; });
                                viewingId = null;
                                State.set({ photos: updated }, 'photos');
                            });
                        }
                    }
                ]);
            });
        }
    }

    Router.registerApp({ id: 'photos', render: render });
})(window);
