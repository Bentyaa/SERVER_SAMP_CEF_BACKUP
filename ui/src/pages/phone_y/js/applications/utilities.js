/**
 * Harmonized Y-Series Titanium Apps Bundle:
 * - Kalkulator (`calculator`)
 * - Kicau & Iklan (`social`): Real DB Kicau Kota (twit gratis) & Iklan Baris (ad $100)
 * - Layanan Kota (`services`): Real Dispatch 911 (SAPD & EMS), Gojek Kota, Taksi Trans
 * - Weather (`weather` untuk widget cuaca Home Screen)
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    /* ======================================================================
       1. KALKULATOR
       ====================================================================== */
    (function registerCalculator() {
        let display = '0';
        let stored = null;
        let operator = null;
        let freshInput = true;
        let exprText = '';

        function compute(a, op, b) {
            if (op === '+') return a + b;
            if (op === '-') return a - b;
            if (op === '*') return a * b;
            if (op === '/') return b === 0 ? NaN : a / b;
            return b;
        }

        function formatNum(n) {
            if (!Number.isFinite(n)) return 'Error';
            const s = Number(n.toPrecision(10)).toString();
            return s.length > 11 ? n.toExponential(4) : s;
        }

        function render(root) {
            const buttons = [
                { k: 'C', lbl: display !== '0' ? 'C' : 'AC', cls: 'fn' },
                { k: 'sign', lbl: '±', cls: 'fn' },
                { k: 'pct', lbl: '%', cls: 'fn' },
                { k: '/', lbl: '÷', cls: 'op' },
                { k: '7', lbl: '7' }, { k: '8', lbl: '8' }, { k: '9', lbl: '9' }, { k: '*', lbl: '×', cls: 'op' },
                { k: '4', lbl: '4' }, { k: '5', lbl: '5' }, { k: '6', lbl: '6' }, { k: '-', lbl: '−', cls: 'op' },
                { k: '1', lbl: '1' }, { k: '2', lbl: '2' }, { k: '3', lbl: '3' }, { k: '+', lbl: '+', cls: 'op' },
                { k: '0', lbl: '0', cls: 'zero' }, { k: '.', lbl: '.' }, { k: '=', lbl: '=', cls: 'op' }
            ];

            root.innerHTML =
                '<div class="app-view calc-app">' +
                    '<div class="calc-display">' +
                        '<div class="calc-expr tabular-nums">' + State.escapeHtml(exprText) + '</div>' +
                        '<div class="calc-value tabular-nums">' + State.escapeHtml(display) + '</div>' +
                    '</div>' +
                    '<div class="calc-grid">' +
                        buttons.map(function (b) {
                            const activeOp = operator === b.k && freshInput ? ' active' : '';
                            return '<button type="button" class="calc-btn ' + (b.cls || '') + activeOp + '" data-ck="' + b.k + '">' + b.lbl + '</button>';
                        }).join('') +
                    '</div>' +
                '</div>';

            root.querySelectorAll('[data-ck]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    const k = btn.getAttribute('data-ck');
                    Sound.playTap();
                    if (k === 'C') {
                        display = '0'; stored = null; operator = null; freshInput = true; exprText = '';
                    } else if (k === 'sign') {
                        display = formatNum(Number(display) * -1);
                    } else if (k === 'pct') {
                        display = formatNum(Number(display) / 100);
                    } else if (k === '+' || k === '-' || k === '*' || k === '/') {
                        const val = Number(display);
                        if (stored !== null && operator && !freshInput) {
                            stored = compute(stored, operator, val);
                            display = formatNum(stored);
                        } else {
                            stored = val;
                        }
                        operator = k;
                        exprText = formatNum(stored) + ' ' + ({ '+': '+', '-': '−', '*': '×', '/': '÷' }[k]);
                        freshInput = true;
                    } else if (k === '=') {
                        if (operator !== null && stored !== null) {
                            const res = compute(stored, operator, Number(display));
                            exprText = formatNum(stored) + ' ' + ({ '+': '+', '-': '−', '*': '×', '/': '÷' }[operator]) + ' ' + display + ' =';
                            display = formatNum(res);
                            stored = null;
                            operator = null;
                            freshInput = true;
                        }
                    } else if (k === '.') {
                        if (freshInput) { display = '0.'; freshInput = false; }
                        else if (display.indexOf('.') === -1) display += '.';
                    } else {
                        if (freshInput || display === '0' || display === 'Error') {
                            display = k;
                            freshInput = false;
                        } else if (display.length < 11) {
                            display += k;
                        }
                    }
                    render(root);
                });
            });
        }

        Router.registerApp({ id: 'calculator', render: render });
    })();

    /* ======================================================================
       2. KICAU & IKLAN (Real DB `phone_posts`)
       ====================================================================== */
    (function registerSocial() {
        let activeTab = 'twit';
        let draft = '';

        function render(root, st) {
            const adPrice = (st.citizen && st.citizen.adPrice) || 100;
            const posts = (st.social && st.social[activeTab]) || [];

            root.innerHTML =
                '<div class="app-header">' +
                    '<div class="app-topbar">' +
                        '<div style="width:34px;"></div>' +
                        '<div class="app-nav-title">Kicau &amp; Iklan</div>' +
                        '<button type="button" class="ios-icon-btn" id="y-soc-refresh" title="Muat Ulang">' + Icons.UI.send + '</button>' +
                    '</div>' +
                    '<div style="padding:0 16px 8px;">' +
                        '<div class="ios-segmented">' +
                            '<button type="button" data-ysoc-tab="twit" class="' + (activeTab === 'twit' ? 'active' : '') + '">Kicau (Gratis)</button>' +
                            '<button type="button" data-ysoc-tab="ad" class="' + (activeTab === 'ad' ? 'active' : '') + '">Iklan ($' + adPrice + ')</button>' +
                        '</div>' +
                    '</div>' +
                '</div>' +
                '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' +
                    '<div class="ios-group" style="padding:12px;">' +
                        '<textarea id="y-soc-input" rows="2" maxlength="140" placeholder="' + (activeTab === 'ad' ? 'Tulis iklan baris (min 5 kar, biaya $' + adPrice + ' tunai)...' : 'Bagikan kabar terbaru di Kota Impian (min 5 kar)...') + '" style="width:100%;padding:10px;border-radius:10px;background:rgba(255,255,255,0.06);border:1px solid rgba(255,255,255,0.12);color:rgb(var(--label));font-size:13.5px;resize:none;margin-bottom:8px;">' + State.escapeHtml(draft) + '</textarea>' +
                        '<button type="button" class="ios-btn primary" id="y-soc-send" style="width:100%;height:38px;font-size:13.5px;">' + (activeTab === 'ad' ? 'Tayangkan Iklan ($' + adPrice + ')' : 'Kirim Kicauan Kota') + '</button>' +
                    '</div>' +
                    (posts.length
                        ? '<div class="ios-group">' + posts.map(function (p) {
                            return (
                                '<div class="ios-row" style="flex-direction:column;align-items:stretch;gap:5px;">' +
                                    '<div style="display:flex;justify-content:space-between;align-items:center;">' +
                                        '<div class="ios-row-title">' + State.escapeHtml(p.author || 'Warga') + '</div>' +
                                        '<span class="ios-row-sub">' + State.escapeHtml(p.ts || '') + '</span>' +
                                    '</div>' +
                                    '<div style="font-size:13.5px;line-height:1.38;word-break:break-word;">' + State.escapeHtml(p.content || '') + '</div>' +
                                    '<div style="display:flex;justify-content:space-between;align-items:center;margin-top:2px;">' +
                                        '<span style="font-size:12px;color:var(--blue);font-weight:700;">' + State.escapeHtml(p.number || '') + '</span>' +
                                        (p.number ? '<button type="button" class="ios-btn" style="height:28px;padding:0 10px;font-size:11.5px;background:rgba(48,209,88,0.2);color:#30d158;" data-y-dial="' + State.escapeHtml(p.number) + '">Hubungi</button>' : '') +
                                    '</div>' +
                                '</div>'
                            );
                        }).join('') + '</div>'
                        : '<div class="ios-empty-state"><div class="ios-empty-title">Belum Ada Kiriman</div><div class="ios-empty-sub">Jadilah warga pertama yang menulis ' + (activeTab === 'ad' ? 'iklan baris' : 'kicauan') + '.</div></div>') +
                '</div>';

            const inp = root.querySelector('#y-soc-input');
            if (inp) inp.addEventListener('input', function () { draft = inp.value; });

            root.querySelectorAll('[data-ysoc-tab]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    Sound.playTap();
                    activeTab = btn.getAttribute('data-ysoc-tab') === 'ad' ? 'ad' : 'twit';
                    Bridge.emit('phone:reqPosts', { postType: activeTab });
                    render(root, State.get());
                });
            });

            const refBtn = root.querySelector('#y-soc-refresh');
            if (refBtn) {
                refBtn.addEventListener('click', function () {
                    Sound.playTap();
                    Bridge.emit('phone:reqPosts', { postType: activeTab });
                });
            }

            const sendBtn = root.querySelector('#y-soc-send');
            if (sendBtn) {
                sendBtn.addEventListener('click', function () {
                    const txt = (inp ? inp.value : '').trim();
                    if (txt.length < 5) {
                        if (global.SDPhoneUI) global.SDPhoneUI.pushNotification({ app: 'social', title: 'Kicau & Iklan', message: 'Isi kiriman minimal 5 karakter.' });
                        return;
                    }
                    Sound.playTap();
                    Bridge.emit('phone:createPost', { postType: activeTab, content: txt });
                    draft = '';
                    if (inp) inp.value = '';
                });
            }

            root.querySelectorAll('[data-y-dial]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    Sound.playTap();
                    Bridge.request('phone:callStart', { number: btn.getAttribute('data-y-dial') });
                });
            });
        }

        Router.registerApp({ id: 'social', render: render });
    })();

    /* ======================================================================
       3. LAYANAN KOTA (911 SAPD/EMS, Gojek, Taksi Trans)
       ====================================================================== */
    (function registerServices() {
        let noteDraft = '';

        function render(root) {
            const svcs = [
                { id: '911', name: 'Darurat 911 (SAPD & EMS)', desc: 'Panggil Polisi & Ambulans darurat ke lokasi Anda', color: '#ef4444' },
                { id: 'gojek', name: 'Gojek Kota Impian', desc: 'Pesan ojek cepat ke driver ON DUTY', color: '#22c55e' },
                { id: 'taksi', name: 'Taksi Trans Kota', desc: 'Pesan armada taksi resmi Kota Impian', color: '#f59e0b' }
            ];

            root.innerHTML =
                '<div class="app-header">' +
                    '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title"></div><div style="width:34px;"></div></div>' +
                    '<h1 class="app-large-title">Layanan Kota</h1>' +
                '</div>' +
                '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' +
                    '<div class="ios-section-title">Catatan Lokasi / Keluhan</div>' +
                    '<div class="ios-group" style="padding:10px 12px;">' +
                        '<input type="text" id="y-svc-note" maxlength="90" value="' + State.escapeHtml(noteDraft) + '" placeholder="Mis. Jemput di Bandara / butuh pertolongan..." style="width:100%;padding:9px 10px;border-radius:10px;background:rgba(255,255,255,0.06);border:1px solid rgba(255,255,255,0.12);color:rgb(var(--label));font-size:13.5px;" />' +
                    '</div>' +
                    '<div class="ios-section-title">Panggil Layanan Resmi</div>' +
                    '<div class="ios-group">' +
                        svcs.map(function (s) {
                            return (
                                '<div class="ios-row">' +
                                    '<div style="width:36px;height:36px;border-radius:10px;background:' + s.color + ';color:#fff;display:flex;align-items:center;justify-content:center;flex-shrink:0;">' + Icons.APP_SVGS.phone + '</div>' +
                                    '<div class="ios-row-content">' +
                                        '<div class="ios-row-title">' + s.name + '</div>' +
                                        '<div class="ios-row-sub">' + s.desc + '</div>' +
                                    '</div>' +
                                    '<button type="button" class="ios-btn" style="height:32px;padding:0 12px;font-size:12px;background:' + s.color + ';color:#fff;" data-y-svc="' + s.id + '">Panggil</button>' +
                                '</div>'
                            );
                        }).join('') +
                    '</div>' +
                '</div>';

            const noteInp = root.querySelector('#y-svc-note');
            if (noteInp) noteInp.addEventListener('input', function () { noteDraft = noteInp.value; });

            root.querySelectorAll('[data-y-svc]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    Sound.playTap();
                    const svcId = btn.getAttribute('data-y-svc');
                    const note = (noteInp ? noteInp.value : '').trim() || 'Butuh bantuan di lokasi saya';
                    Bridge.request('phone:callService', { service: svcId, note: note });
                    if (global.SDPhoneUI) {
                        global.SDPhoneUI.pushNotification({ app: 'services', title: 'Layanan Kota', message: 'Panggilan ' + svcId.toUpperCase() + ' dikirim!' });
                    }
                });
            });
        }

        Router.registerApp({ id: 'services', render: render });
    })();

    /* ======================================================================
       4. WEATHER (untuk Widget Cuaca di Home Screen)
       ====================================================================== */
    (function registerWeather() {
        function render(root, st) {
            const w = st.weather || { city: 'Kota Impian', temp: 27, condition: 'Cerah', high: 30, low: 19 };
            root.innerHTML =
                '<div class="app-view weather-app">' +
                    '<div class="ios-scroll" style="flex:1;padding:calc(var(--safe-top) + 32px) 16px 36px;text-align:center;">' +
                        '<div style="font-size:28px;font-weight:600;">' + State.escapeHtml(w.city) + '</div>' +
                        '<div class="tabular-nums" style="font-size:84px;font-weight:200;line-height:1.05;margin:4px 0;">' + w.temp + '°</div>' +
                        '<div style="font-size:17px;font-weight:500;opacity:0.9;">' + State.escapeHtml(w.condition) + '</div>' +
                        '<div style="font-size:15px;opacity:0.8;margin-top:3px;">H:' + w.high + '°  L:' + w.low + '°</div>' +
                    '</div>' +
                '</div>';
        }
        Router.registerApp({ id: 'weather', render: render });
    })();
})(window);
