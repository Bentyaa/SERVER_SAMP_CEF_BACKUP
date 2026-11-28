/**
 * GPS / Maps Application (Interactive San Andreas Vector Canvas Map)
 * 100% offline canvas map using GTA San Andreas coordinate system (-3000..+3000).
 * Supports pan, zoom, search, category filter, POI selection, custom tap pins,
 * live player blip, friends blips, and SA-MP waypoint emission (`phone:setWaypoint`).
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let zoom = 1.15;
    let panX = -95; // Centered initially around Los Santos
    let panY = 95;
    let category = 'all';
    let searchQuery = '';
    let selectedPoi = null;

    // San Andreas world (-3000..+3000) -> canvas pixels
    function worldToScreen(wx, wy, w, h) {
        const baseScale = Math.min(w, h) / 6200 * zoom;
        return {
            sx: w / 2 + wx * baseScale + panX,
            sy: h / 2 - wy * baseScale + panY
        };
    }

    function screenToWorld(sx, sy, w, h) {
        const baseScale = Math.min(w, h) / 6200 * zoom;
        return {
            wx: (sx - w / 2 - panX) / baseScale,
            wy: -(sy - h / 2 - panY) / baseScale
        };
    }

    function drawMapCanvas(canvas, st) {
        const ctx = canvas.getContext('2d');
        const w = canvas.width;
        const h = canvas.height;
        ctx.clearRect(0, 0, w, h);

        // Ocean background
        ctx.fillStyle = '#0e2238';
        ctx.fillRect(0, 0, w, h);

        // Subtle grid
        ctx.strokeStyle = 'rgba(255,255,255,0.04)';
        ctx.lineWidth = 1;
        for (let gx = -3000; gx <= 3000; gx += 600) {
            const p1 = worldToScreen(gx, 3000, w, h);
            const p2 = worldToScreen(gx, -3000, w, h);
            ctx.beginPath(); ctx.moveTo(p1.sx, p1.sy); ctx.lineTo(p2.sx, p2.sy); ctx.stroke();
        }
        for (let gy = -3000; gy <= 3000; gy += 600) {
            const p1 = worldToScreen(-3000, gy, w, h);
            const p2 = worldToScreen(3000, gy, w, h);
            ctx.beginPath(); ctx.moveTo(p1.sx, p1.sy); ctx.lineTo(p2.sx, p2.sy); ctx.stroke();
        }

        // Stylized San Andreas landmass islands (LS, SF, LV, Red County, Chiliad)
        function drawPoly(pts, fill, stroke) {
            ctx.beginPath();
            pts.forEach(function (pt, idx) {
                const p = worldToScreen(pt[0], pt[1], w, h);
                if (idx === 0) ctx.moveTo(p.sx, p.sy);
                else ctx.lineTo(p.sx, p.sy);
            });
            ctx.closePath();
            ctx.fillStyle = fill;
            ctx.fill();
            if (stroke) {
                ctx.strokeStyle = stroke;
                ctx.lineWidth = 2;
                ctx.stroke();
            }
        }

        // Main San Andreas landmass silhouette
        drawPoly([
            [-2900, 1450], [-1400, 1600], [-600, 2750], [2750, 2750],
            [2900, 500], [2850, -2550], [200, -2650], [-800, -2200],
            [-2750, -2450], [-2920, -400]
        ], '#1f332c', 'rgba(100, 210, 255, 0.25)');

        // Los Santos urban block
        drawPoly([
            [150, -850], [2800, -850], [2800, -2500], [200, -2400]
        ], '#2b3640');

        // San Fierro urban block
        drawPoly([
            [-2860, 1380], [-1600, 1380], [-1650, -900], [-2880, -850]
        ], '#2a3742');

        // Las Venturas desert & strip
        drawPoly([
            [700, 2650], [2700, 2650], [2750, 580], [750, 620]
        ], '#3b372c');

        // Major Highways
        ctx.strokeStyle = 'rgba(255, 185, 65, 0.55)';
        ctx.lineWidth = 2.6;
        const highways = [
            [[384, -2088], [1481, -1742], [2495, -1687], [2550, -600], [2022, 1007], [2022, 2300]],
            [[-2765, 375], [-1900, 350], [-500, 200], [1462, -1012], [1481, -1742]],
            [[-2765, 375], [-2320, -1625], [384, -2088]]
        ];
        highways.forEach(function (road) {
            ctx.beginPath();
            road.forEach(function (pt, idx) {
                const p = worldToScreen(pt[0], pt[1], w, h);
                if (idx === 0) ctx.moveTo(p.sx, p.sy);
                else ctx.lineTo(p.sx, p.sy);
            });
            ctx.stroke();
        });

        // City Labels
        ctx.fillStyle = 'rgba(255,255,255,0.45)';
        ctx.font = '700 12px Inter, sans-serif';
        ctx.textAlign = 'center';
        [['LOS SANTOS', 1500, -1450], ['SAN FIERRO', -2200, 300], ['LAS VENTURAS', 1800, 1650], ['MT. CHILIAD', -2200, -1800]].forEach(function (lbl) {
            const p = worldToScreen(lbl[1], lbl[2], w, h);
            ctx.fillText(lbl[0], p.sx, p.sy);
        });

        // Active Waypoint route line
        const playerCoords = (st.player && st.player.coords) || { x: 1481, y: -1742 };
        const pMe = worldToScreen(playerCoords.x, playerCoords.y, w, h);

        if (st.maps && st.maps.activeWaypoint) {
            const wp = st.maps.activeWaypoint;
            const pWp = worldToScreen(wp.x, wp.y, w, h);
            ctx.strokeStyle = '#0a84ff';
            ctx.lineWidth = 3.5;
            ctx.setLineDash([7, 5]);
            ctx.beginPath();
            ctx.moveTo(pMe.sx, pMe.sy);
            ctx.lineTo(pWp.sx, pWp.sy);
            ctx.stroke();
            ctx.setLineDash([]);

            // Waypoint marker
            ctx.fillStyle = '#ff3b30';
            ctx.beginPath();
            ctx.arc(pWp.sx, pWp.sy, 8, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = '#ffffff';
            ctx.lineWidth = 2.5;
            ctx.stroke();
        }

        // POI Pins
        const pois = getFilteredPois(st);
        pois.forEach(function (poi) {
            const p = worldToScreen(poi.x, poi.y, w, h);
            const isSel = selectedPoi && selectedPoi.id === poi.id;
            ctx.fillStyle = poi.color || '#0a84ff';
            ctx.beginPath();
            ctx.arc(p.sx, p.sy, isSel ? 9.5 : 6.5, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = '#ffffff';
            ctx.lineWidth = isSel ? 3 : 1.8;
            ctx.stroke();

            if (zoom >= 1.65 || isSel) {
                ctx.fillStyle = '#ffffff';
                ctx.font = (isSel ? '700 11.5px' : '600 10px') + ' Inter, sans-serif';
                ctx.fillText(poi.name, p.sx, p.sy - 12);
            }
        });

        // Friends blips
        ((st.maps && st.maps.friends) || []).forEach(function (fr) {
            const p = worldToScreen(fr.x, fr.y, w, h);
            ctx.fillStyle = fr.color || '#30d158';
            ctx.beginPath();
            ctx.arc(p.sx, p.sy, 6, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = '#ffffff';
            ctx.lineWidth = 2;
            ctx.stroke();
        });

        // Player live location pulse
        ctx.fillStyle = 'rgba(10, 132, 255, 0.28)';
        ctx.beginPath();
        ctx.arc(pMe.sx, pMe.sy, 15, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = '#0a84ff';
        ctx.beginPath();
        ctx.arc(pMe.sx, pMe.sy, 7, 0, Math.PI * 2);
        ctx.fill();
        ctx.strokeStyle = '#ffffff';
        ctx.lineWidth = 2.5;
        ctx.stroke();
    }

    function getFilteredPois(st) {
        const all = (st.maps && st.maps.pois) || [];
        const q = searchQuery.trim().toLowerCase();
        return all.filter(function (p) {
            const catOk = category === 'all' || p.category === category;
            const qOk = !q || p.name.toLowerCase().indexOf(q) !== -1 || (p.zone || '').toLowerCase().indexOf(q) !== -1;
            return catOk && qOk;
        });
    }

    function render(root, st) {
        const pois = getFilteredPois(st);
        const wp = st.maps && st.maps.activeWaypoint;

        const sheetHtml = selectedPoi
            ? '<div style="display:flex;justify-content:space-between;align-items:flex-start;margin-bottom:10px;">' +
                  '<div>' +
                      '<div style="font-size:17px;font-weight:700;">' + State.escapeHtml(selectedPoi.name) + '</div>' +
                      '<div style="font-size:12.5px;color:rgb(var(--ios-gray));">' + State.escapeHtml(selectedPoi.zone || '') + ' · X:' + Math.round(selectedPoi.x) + ' Y:' + Math.round(selectedPoi.y) + '</div>' +
                      (selectedPoi.desc ? '<div style="font-size:12.5px;margin-top:4px;opacity:0.85;">' + State.escapeHtml(selectedPoi.desc) + '</div>' : '') +
                  '</div>' +
                  '<button type="button" class="ios-icon-btn" id="maps-deselect">' + Icons.UI.close + '</button>' +
              '</div>' +
              '<div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">' +
                  '<button type="button" class="ios-btn primary" style="height:40px;font-size:14px;" id="maps-set-wp">Set Waypoint</button>' +
                  '<button type="button" class="ios-btn secondary" style="height:40px;font-size:14px;" id="maps-center-poi">Center Map</button>' +
              '</div>'
            : '<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">' +
                  '<span style="font-size:14px;font-weight:700;">' + (wp ? 'GPS Active: ' + State.escapeHtml(wp.label) : 'San Andreas Locations') + '</span>' +
                  (wp ? '<button type="button" class="ios-link-btn danger" style="font-size:13px;" id="maps-clear-wp">Clear GPS</button>' : '<span style="font-size:11.5px;color:rgb(var(--ios-gray));">Tap map to drop pin</span>') +
              '</div>' +
              (pois.length
                  ? '<div style="display:flex;flex-direction:column;gap:6px;">' + pois.slice(0, 6).map(function (p) {
                      return (
                          '<button type="button" data-pick-poi="' + State.escapeHtml(p.id) + '" style="display:flex;align-items:center;gap:10px;padding:7px 8px;border-radius:10px;background:rgb(var(--elevated));text-align:left;">' +
                              '<span style="width:10px;height:10px;border-radius:50%;background:' + State.escapeHtml(p.color) + ';flex-shrink:0;"></span>' +
                              '<div style="flex:1;min-width:0;"><div style="font-size:13.5px;font-weight:600;">' + State.escapeHtml(p.name) + '</div><div style="font-size:11.5px;color:rgb(var(--ios-gray));">' + State.escapeHtml(p.zone) + '</div></div>' +
                              Icons.UI.chevron +
                          '</button>'
                      );
                  }).join('') + '</div>'
                  : '<div style="font-size:13px;color:rgb(var(--ios-gray));padding:10px 0;">No locations match your search.</div>');

        root.innerHTML =
            '<div class="maps-viewport">' +
                '<canvas id="maps-canvas" class="maps-canvas" width="440" height="956"></canvas>' +
                '<div class="maps-floating-top">' +
                    '<div class="maps-search-pill">' +
                        Icons.UI.search +
                        '<input type="text" id="maps-search" placeholder="Search San Andreas..." value="' + State.escapeHtml(searchQuery) + '" />' +
                    '</div>' +
                    '<div class="maps-chips">' +
                        ['all', 'emergency', 'finance', 'garage', 'landmark', 'transport'].map(function (cat) {
                            const lbl = cat.charAt(0).toUpperCase() + cat.slice(1);
                            return '<button type="button" class="maps-chip ' + (category === cat ? 'active' : '') + '" data-map-cat="' + cat + '">' + lbl + '</button>';
                        }).join('') +
                    '</div>' +
                '</div>' +
                '<div class="maps-controls">' +
                    '<button type="button" class="maps-ctrl-btn" id="maps-zin" title="Zoom In">+</button>' +
                    '<button type="button" class="maps-ctrl-btn" id="maps-zout" title="Zoom Out">−</button>' +
                    '<button type="button" class="maps-ctrl-btn" id="maps-me" title="Center on Me">◎</button>' +
                '</div>' +
                '<div class="maps-bottom-sheet ios-scroll">' + sheetHtml + '</div>' +
            '</div>';

        const canvas = root.querySelector('#maps-canvas');
        drawMapCanvas(canvas, st);

        // Pan & Tap-to-pin on canvas
        let dragging = false;
        let moved = false;
        let startX = 0, startY = 0;

        canvas.addEventListener('pointerdown', function (e) {
            dragging = true;
            moved = false;
            startX = e.clientX;
            startY = e.clientY;
        });
        canvas.addEventListener('pointermove', function (e) {
            if (!dragging) return;
            const dx = e.clientX - startX;
            const dy = e.clientY - startY;
            if (Math.abs(dx) > 3 || Math.abs(dy) > 3) moved = true;
            panX += dx;
            panY += dy;
            startX = e.clientX;
            startY = e.clientY;
            drawMapCanvas(canvas, State.get());
        });
        canvas.addEventListener('pointerup', function (e) {
            if (!dragging) return;
            dragging = false;
            if (!moved) {
                const rect = canvas.getBoundingClientRect();
                const sx = (e.clientX - rect.left) * (canvas.width / rect.width);
                const sy = (e.clientY - rect.top) * (canvas.height / rect.height);
                // Check if user tapped near an existing POI
                const hit = pois.find(function (p) {
                    const pt = worldToScreen(p.x, p.y, canvas.width, canvas.height);
                    return Math.hypot(pt.sx - sx, pt.sy - sy) < 18;
                });
                if (hit) {
                    selectedPoi = hit;
                } else {
                    const world = screenToWorld(sx, sy, canvas.width, canvas.height);
                    selectedPoi = {
                        id: 'custom-pin',
                        name: 'Custom Pin',
                        zone: 'San Andreas',
                        x: Math.round(world.wx),
                        y: Math.round(world.wy),
                        desc: 'Dropped map marker'
                    };
                }
                Sound.playTap();
                render(root, State.get());
            }
        });

        // Search & Filter
        const searchEl = root.querySelector('#maps-search');
        searchEl.addEventListener('input', function () {
            searchQuery = searchEl.value;
            render(root, State.get());
            const ref = root.querySelector('#maps-search');
            if (ref) { ref.focus(); ref.setSelectionRange(searchQuery.length, searchQuery.length); }
        });

        root.querySelectorAll('[data-map-cat]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                category = btn.getAttribute('data-map-cat');
                render(root, State.get());
            });
        });

        root.querySelector('#maps-zin').addEventListener('click', function () {
            zoom = Math.min(3.5, zoom * 1.25);
            drawMapCanvas(canvas, State.get());
        });
        root.querySelector('#maps-zout').addEventListener('click', function () {
            zoom = Math.max(0.65, zoom / 1.25);
            drawMapCanvas(canvas, State.get());
        });
        root.querySelector('#maps-me').addEventListener('click', function () {
            const me = State.get().player.coords || { x: 1481, y: -1742 };
            const baseScale = Math.min(canvas.width, canvas.height) / 6200 * zoom;
            panX = -me.x * baseScale;
            panY = me.y * baseScale;
            drawMapCanvas(canvas, State.get());
        });

        root.querySelectorAll('[data-pick-poi]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const pid = btn.getAttribute('data-pick-poi');
                selectedPoi = pois.find(function (p) { return p.id === pid; }) || null;
                render(root, State.get());
            });
        });

        const clearBtn = root.querySelector('#maps-clear-wp');
        if (clearBtn) {
            clearBtn.addEventListener('click', function () {
                Bridge.emit('phone:clearWaypoint');
                State.set({ maps: Object.assign({}, State.get().maps, { activeWaypoint: null }) }, 'maps');
            });
        }

        const deselBtn = root.querySelector('#maps-deselect');
        if (deselBtn) {
            deselBtn.addEventListener('click', function () {
                selectedPoi = null;
                render(root, State.get());
            });
        }

        const setWpBtn = root.querySelector('#maps-set-wp');
        if (setWpBtn && selectedPoi) {
            setWpBtn.addEventListener('click', function () {
                const waypoint = { x: selectedPoi.x, y: selectedPoi.y, label: selectedPoi.name };
                Bridge.emit('phone:setWaypoint', waypoint);
                State.set({ maps: Object.assign({}, State.get().maps, { activeWaypoint: waypoint }) }, 'maps');
                global.SDPhoneUI.pushNotification({ app: 'maps', title: 'GPS Route Started', message: 'Waypoint set to ' + waypoint.label + '.' });
            });
        }

        const centerBtn = root.querySelector('#maps-center-poi');
        if (centerBtn && selectedPoi) {
            centerBtn.addEventListener('click', function () {
                const baseScale = Math.min(canvas.width, canvas.height) / 6200 * zoom;
                panX = -selectedPoi.x * baseScale;
                panY = selectedPoi.y * baseScale;
                drawMapCanvas(canvas, State.get());
            });
        }
    }

    Router.registerApp({ id: 'maps', render: render });
})(window);
