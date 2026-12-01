/**
 * Maps GPS Application — Y-Series Titanium Style (8 Destinasi Resmi Kota Impian `phone:gps` 1..8)
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    const KOTA_DESTINATIONS = [
        { id: '1', code: 1, name: 'Bandara Internasional LS', category: 'Transportasi', x: 1698, y: -2329, color: '#38bdf8' },
        { id: '2', code: 2, name: 'Balai Kota & Disnaker', category: 'Pemerintah', x: 1481, y: -1772, color: '#f5c842' },
        { id: '3', code: 3, name: 'Showroom Kendaraan Kota', category: 'Dealer', x: 381, y: -1323, color: '#30d158' },
        { id: '4', code: 4, name: 'Kantor Polda SAPD', category: 'Kepolisian', x: 1554, y: -1675, color: '#0a84ff' },
        { id: '5', code: 5, name: 'Rumah Sakit EMS', category: 'Medis', x: 1172, y: -1323, color: '#ff453a' },
        { id: '6', code: 6, name: 'Bengkel Kota', category: 'Mekanik', x: 1041, y: -1026, color: '#ff9f0a' },
        { id: '7', code: 7, name: 'Toko Baju Bandara LS', category: 'Fashion', x: 1741, y: -2489, color: '#bf5af2' },
        { id: '8', code: 8, name: 'Toko Baju Commerce Kota', category: 'Fashion', x: 1293, y: -1874, color: '#bf5af2' }
    ];

    let searchQuery = '';

    function drawMiniMap(canvas, activeWp) {
        const ctx = canvas.getContext('2d');
        const w = canvas.width;
        const h = canvas.height;
        ctx.fillStyle = '#0e2238';
        ctx.fillRect(0, 0, w, h);

        function proj(wx, wy) {
            return {
                x: ((wx + 3000) / 6000) * w,
                y: ((3000 - wy) / 6000) * h
            };
        }

        ctx.fillStyle = '#1f332c';
        ctx.fillRect(w * 0.14, h * 0.12, w * 0.74, h * 0.78);
        ctx.fillStyle = '#2b3640';
        ctx.fillRect(w * 0.52, h * 0.58, w * 0.34, h * 0.28);

        KOTA_DESTINATIONS.forEach(function (poi) {
            const p = proj(poi.x, poi.y);
            const isSel = activeWp && activeWp.code === poi.code;
            ctx.fillStyle = poi.color;
            ctx.beginPath();
            ctx.arc(p.x, p.y, isSel ? 7 : 4.5, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = '#ffffff';
            ctx.lineWidth = isSel ? 2.5 : 1.2;
            ctx.stroke();
        });
    }

    function render(root, st) {
        const activeWp = (st.maps && st.maps.activeWaypoint) || null;
        const q = searchQuery.trim().toLowerCase();
        const filtered = KOTA_DESTINATIONS.filter(function (loc) {
            return !q || loc.name.toLowerCase().indexOf(q) !== -1 || loc.category.toLowerCase().indexOf(q) !== -1;
        });

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title">Maps GPS</div><div style="width:34px;"></div></div>' +
                '<div class="ios-search-wrap" style="margin-top:4px;margin-bottom:8px;">' +
                    Icons.UI.search +
                    '<input type="text" id="y-map-search" class="ios-search-input" placeholder="Cari 8 lokasi Kota Impian..." value="' + State.escapeHtml(searchQuery) + '" autocomplete="off" />' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' +
                '<div style="margin:4px 16px 12px;border-radius:16px;overflow:hidden;border:1px solid rgba(255,255,255,0.12);">' +
                    '<canvas id="y-map-canvas" width="380" height="150" style="width:100%;height:150px;display:block;"></canvas>' +
                '</div>' +
                (activeWp
                    ? '<div class="ios-group" style="margin-bottom:10px;"><div class="ios-row"><div class="ios-row-content"><div class="ios-row-sub" style="color:var(--green);font-weight:700;">WAYPOINT AKTIF</div><div class="ios-row-title">' + State.escapeHtml(activeWp.name) + '</div></div></div></div>'
                    : '') +
                '<div class="ios-group">' +
                    filtered.map(function (loc) {
                        return (
                            '<button type="button" class="ios-row clickable" data-y-gps="' + loc.code + '" style="width:100%;text-align:left;">' +
                                '<span style="width:10px;height:10px;border-radius:50%;background:' + loc.color + ';flex-shrink:0;"></span>' +
                                '<div class="ios-row-content">' +
                                    '<div class="ios-row-title">' + State.escapeHtml(loc.name) + '</div>' +
                                    '<div class="ios-row-sub">' + State.escapeHtml(loc.category) + '</div>' +
                                '</div>' +
                                '<span style="font-size:12px;font-weight:700;color:var(--blue);">GPS</span>' +
                            '</button>'
                        );
                    }).join('') +
                '</div>' +
            '</div>';

        const canvas = root.querySelector('#y-map-canvas');
        if (canvas) drawMiniMap(canvas, activeWp);

        const searchEl = root.querySelector('#y-map-search');
        if (searchEl) {
            searchEl.addEventListener('input', function () {
                searchQuery = searchEl.value;
                render(root, State.get());
                const next = root.querySelector('#y-map-search');
                if (next) { next.focus(); next.setSelectionRange(searchQuery.length, searchQuery.length); }
            });
        }

        root.querySelectorAll('[data-y-gps]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                Sound.playTap();
                const code = Number(btn.getAttribute('data-y-gps')) || 2;
                const found = KOTA_DESTINATIONS.find(function (d) { return d.code === code; });
                if (!found) return;
                State.set({
                    maps: Object.assign({}, State.get().maps || {}, { activeWaypoint: found })
                }, 'maps');
                Bridge.emit('phone:setWaypoint', { code: found.code, id: found.id, name: found.name, x: found.x, y: found.y });
                if (global.SDPhoneUI) {
                    global.SDPhoneUI.pushNotification({ app: 'maps', title: 'GPS Kota Impian', message: 'Arah GPS diatur ke ' + found.name });
                }
                render(root, State.get());
            });
        });
    }

    Router.registerApp({ id: 'maps', render: render });
})(window);
