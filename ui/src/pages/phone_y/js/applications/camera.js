/**
 * Camera Application
 * Stylized offline Los Santos viewfinder canvas with Zoom (1x / 2x / 5x),
 * Grid overlay, Flash toggle, Rear/Selfie lens switch, and real capture into Photos!
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let zoomLevel = 1;
    let showGrid = true;
    let flashOn = false;
    let selfie = false;
    let sceneSeed = 0;

    function drawViewfinder(canvas, st) {
        const ctx = canvas.getContext('2d');
        const w = canvas.width;
        const h = canvas.height;
        ctx.save();
        ctx.clearRect(0, 0, w, h);

        // Apply digital zoom around center
        ctx.translate(w / 2, h / 2);
        ctx.scale(zoomLevel, zoomLevel);
        ctx.translate(-w / 2, -h / 2);

        // Sky gradient (rear = Sunset skyline, selfie = Neon portrait backdrop)
        const grad = ctx.createLinearGradient(0, 0, 0, h);
        if (selfie) {
            grad.addColorStop(0, '#1e1b4b');
            grad.addColorStop(0.55, '#3b1d5e');
            grad.addColorStop(1, '#111827');
        } else {
            grad.addColorStop(0, '#0f2042');
            grad.addColorStop(0.45, '#593368');
            grad.addColorStop(0.75, '#df6d52');
            grad.addColorStop(1, '#181822');
        }
        ctx.fillStyle = grad;
        ctx.fillRect(0, 0, w, h);

        // Sun / Moon
        ctx.fillStyle = selfie ? 'rgba(167, 139, 250, 0.35)' : 'rgba(255, 214, 102, 0.88)';
        ctx.beginPath();
        ctx.arc(w * (0.65 - sceneSeed * 0.05 % 0.3), h * 0.36, 42, 0, Math.PI * 2);
        ctx.fill();

        // Vinewood hills silhouette
        ctx.fillStyle = '#151926';
        ctx.beginPath();
        ctx.moveTo(0, h * 0.72);
        ctx.quadraticCurveTo(w * 0.25, h * 0.56, w * 0.52, h * 0.68);
        ctx.quadraticCurveTo(w * 0.8, h * 0.52, w, h * 0.66);
        ctx.lineTo(w, h);
        ctx.lineTo(0, h);
        ctx.closePath();
        ctx.fill();

        // Downtown Los Santos skyline towers
        const towers = [
            [40, 140, 42], [95, 190, 36], [150, 260, 48], [210, 220, 40],
            [265, 175, 44], [320, 240, 38], [372, 160, 44]
        ];
        towers.forEach(function (t, i) {
            const x = t[0], th = t[1], tw = t[2];
            ctx.fillStyle = '#0d111a';
            ctx.fillRect(x, h - th, tw, th);
            // Lit office windows
            ctx.fillStyle = i % 2 === 0 ? 'rgba(255, 220, 130, 0.5)' : 'rgba(120, 200, 255, 0.4)';
            for (let wy = h - th + 12; wy < h - 20; wy += 16) {
                for (let wx = x + 6; wx < x + tw - 8; wx += 10) {
                    if ((wx + wy + sceneSeed) % 3 !== 0) {
                        ctx.fillRect(wx, wy, 5, 7);
                    }
                }
            }
        });

        ctx.restore();

        // HUD Stamp overlay
        ctx.fillStyle = 'rgba(255,255,255,0.65)';
        ctx.font = '600 11px Inter, sans-serif';
        ctx.fillText((st.player && st.player.coords && st.player.coords.zone) || 'Los Santos · SA-MP', 14, 24);
        ctx.fillText((selfie ? 'FRONT' : 'WIDE') + ' · ' + zoomLevel + '×', w - 88, 24);
    }

    function render(root, st) {
        const lastPhoto = (st.photos && st.photos[0]) ? st.photos[0].url : '';

        root.innerHTML =
            '<div class="app-view camera-app">' +
                '<div class="app-header" style="background:#000;padding-bottom:8px;">' +
                    '<div class="app-topbar">' +
                        '<button type="button" id="cam-flash" style="padding:6px 12px;border-radius:99px;font-size:12px;font-weight:700;background:' + (flashOn ? '#ffd60a' : 'rgba(255,255,255,0.14)') + ';color:' + (flashOn ? '#000' : '#fff') + ';">⚡ ' + (flashOn ? 'ON' : 'OFF') + '</button>' +
                        '<span style="font-size:12px;font-weight:700;color:#ffd60a;letter-spacing:0.06em;">PHOTO</span>' +
                        '<button type="button" id="cam-grid" style="padding:6px 12px;border-radius:99px;font-size:12px;font-weight:700;background:' + (showGrid ? 'rgba(255,255,255,0.24)' : 'rgba(255,255,255,0.1)') + ';color:#fff;">GRID</button>' +
                    '</div>' +
                '</div>' +
                '<div class="camera-viewfinder">' +
                    '<canvas id="camera-canvas" class="camera-canvas" width="440" height="620"></canvas>' +
                    (showGrid ? '<div class="camera-grid-lines"></div>' : '') +
                    '<div class="camera-zoom-pills">' +
                        [1, 2, 5].map(function (z) {
                            return '<button type="button" class="camera-zoom-btn ' + (zoomLevel === z ? 'active' : '') + '" data-cam-zoom="' + z + '">' + z + '×</button>';
                        }).join('') +
                    '</div>' +
                '</div>' +
                '<div class="camera-controls">' +
                    '<div style="display:flex;align-items:center;justify-content:space-between;">' +
                        '<button type="button" id="cam-thumb" style="width:52px;height:52px;border-radius:12px;background:#222;background-size:cover;background-position:center;border:1.5px solid rgba(255,255,255,0.3);' + (lastPhoto ? 'background-image:url(\'' + State.escapeHtml(lastPhoto) + '\');' : '') + '" title="Open Gallery"></button>' +
                        '<button type="button" class="camera-shutter" id="cam-shutter" aria-label="Take Photo"><span class="camera-shutter-inner"></span></button>' +
                        '<button type="button" id="cam-flip" style="width:52px;height:52px;border-radius:50%;background:rgba(255,255,255,0.16);color:#fff;font-size:18px;font-weight:700;" title="Flip Camera">⇄</button>' +
                    '</div>' +
                    '<div style="text-align:center;font-size:11px;color:rgba(255,255,255,0.5);">SA-MP CEF Camera Preview · Captures save directly to Photos</div>' +
                '</div>' +
            '</div>';

        const canvas = root.querySelector('#camera-canvas');
        drawViewfinder(canvas, st);

        root.querySelector('#cam-flash').addEventListener('click', function () {
            flashOn = !flashOn;
            render(root, State.get());
        });
        root.querySelector('#cam-grid').addEventListener('click', function () {
            showGrid = !showGrid;
            render(root, State.get());
        });
        root.querySelector('#cam-flip').addEventListener('click', function () {
            selfie = !selfie;
            sceneSeed += 1;
            render(root, State.get());
        });
        root.querySelectorAll('[data-cam-zoom]').forEach(function (b) {
            b.addEventListener('click', function () {
                zoomLevel = Number(b.getAttribute('data-cam-zoom'));
                render(root, State.get());
            });
        });
        root.querySelector('#cam-thumb').addEventListener('click', function () {
            Router.openApp('photos');
        });
        root.querySelector('#cam-shutter').addEventListener('click', function () {
            Sound.playShutter();
            const flashMask = document.getElementById('screen-flash-mask');
            if (flashMask) {
                flashMask.classList.remove('flashing');
                void flashMask.offsetWidth;
                flashMask.classList.add('flashing');
            }
            const dataUrl = canvas.toDataURL('image/jpeg', 0.85);
            sceneSeed += 1;
            Bridge.request('phone:photoSave', {
                title: (selfie ? 'Selfie · ' : 'Los Santos · ') + zoomLevel + 'x',
                url: dataUrl
            }).then(function (res) {
                if (res && res.ok && res.photo) {
                    const updated = [res.photo].concat(State.get().photos || []);
                    State.set({ photos: updated }, 'photos');
                }
            });
        });
    }

    Router.registerApp({ id: 'camera', render: render });
})(window);
