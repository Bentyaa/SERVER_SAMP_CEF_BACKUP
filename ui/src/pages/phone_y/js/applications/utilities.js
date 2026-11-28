/**
 * Additional sd-phone Applications Bundle:
 * - Calculator (iOS Dark Calculator)
 * - Weather (Los Santos Hourly & 5-Day Forecast)
 * - Clock (Alarms, Stopwatch, Countdown Timer with Dynamic Island sync)
 * - Services (LSPD / EMS / Mechanic / Taxi / Weazel Dispatch)
 * - App Store (Dynamic App Install / Uninstall on Home Screen)
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    /* ======================================================================
       1. CALCULATOR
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
       2. WEATHER
       ====================================================================== */
    (function registerWeather() {
        const iconMap = { sun: '☀️', partly: '⛅', cloud: '☁️', rain: '🌧️', sunset: '🌇', moon: '🌙' };

        function render(root, st) {
            const w = st.weather || { city: 'Los Santos', temp: 27, condition: 'Clear', high: 30, low: 19, humidity: 46, wind: 14, uv: 6, hourly: [], daily: [] };

            root.innerHTML =
                '<div class="app-view weather-app">' +
                    '<div class="ios-scroll" style="flex:1;padding:calc(var(--safe-top) + 22px) 0 36px;">' +
                        '<div style="text-align:center;padding:8px 20px 24px;">' +
                            '<div style="font-size:28px;font-weight:600;">' + State.escapeHtml(w.city) + '</div>' +
                            '<div class="tabular-nums" style="font-size:84px;font-weight:200;line-height:1.05;margin:4px 0;">' + w.temp + '°</div>' +
                            '<div style="font-size:17px;font-weight:500;opacity:0.9;">' + State.escapeHtml(w.condition) + '</div>' +
                            '<div style="font-size:15px;opacity:0.8;margin-top:3px;">H:' + w.high + '°  L:' + w.low + '°</div>' +
                        '</div>' +
                        '<div class="weather-glass-card">' +
                            '<div style="font-size:11.5px;font-weight:700;opacity:0.72;text-transform:uppercase;letter-spacing:0.05em;">Hourly Forecast</div>' +
                            '<div class="weather-hourly">' +
                                (w.hourly || []).map(function (h) {
                                    return '<div class="weather-hour-col"><span>' + State.escapeHtml(h.time) + '</span><span style="font-size:20px;">' + (iconMap[h.icon] || '☀️') + '</span><span>' + h.temp + '°</span></div>';
                                }).join('') +
                            '</div>' +
                        '</div>' +
                        '<div class="weather-glass-card">' +
                            '<div style="font-size:11.5px;font-weight:700;opacity:0.72;text-transform:uppercase;letter-spacing:0.05em;margin-bottom:8px;">5-Day Forecast</div>' +
                            (w.daily || []).map(function (d) {
                                return (
                                    '<div style="display:flex;align-items:center;justify-content:space-between;padding:8px 0;border-top:1px solid rgba(255,255,255,0.12);font-size:15px;font-weight:600;">' +
                                        '<span style="width:62px;">' + State.escapeHtml(d.day) + '</span>' +
                                        '<span style="font-size:18px;">' + (iconMap[d.icon] || '☀️') + '</span>' +
                                        '<span style="opacity:0.7;width:36px;text-align:right;">' + d.low + '°</span>' +
                                        '<div style="flex:1;height:5px;border-radius:99px;background:rgba(255,255,255,0.2);margin:0 10px;overflow:hidden;"><div style="height:100%;width:' + Math.min(100, Math.max(25, (d.high - 12) * 4)) + '%;background:linear-gradient(90deg,#5ac8fa,#ffd60a);"></div></div>' +
                                        '<span style="width:36px;text-align:right;">' + d.high + '°</span>' +
                                    '</div>'
                                );
                            }).join('') +
                        '</div>' +
                        '<div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:10px;padding:0 16px;">' +
                            '<div class="weather-glass-card" style="margin:0;text-align:center;"><div style="font-size:11px;opacity:0.72;font-weight:700;">UV INDEX</div><div style="font-size:24px;font-weight:700;margin-top:4px;">' + w.uv + '</div></div>' +
                            '<div class="weather-glass-card" style="margin:0;text-align:center;"><div style="font-size:11px;opacity:0.72;font-weight:700;">WIND</div><div style="font-size:22px;font-weight:700;margin-top:4px;">' + w.wind + '<small style="font-size:12px;"> km/h</small></div></div>' +
                            '<div class="weather-glass-card" style="margin:0;text-align:center;"><div style="font-size:11px;opacity:0.72;font-weight:700;">HUMIDITY</div><div style="font-size:24px;font-weight:700;margin-top:4px;">' + w.humidity + '%</div></div>' +
                        '</div>' +
                    '</div>' +
                '</div>';
        }

        Router.registerApp({ id: 'weather', render: render });
    })();

    /* ======================================================================
       3. CLOCK (Alarms, Stopwatch, Timer -> Dynamic Island)
       ====================================================================== */
    (function registerClock() {
        let tab = 'alarms';
        let swRunning = false;
        let swMs = 0;
        let swLast = 0;
        let swLaps = [];
        let swInterval = null;
        let timerInterval = null;
        let timerPickMin = 2;

        function fmtSw(ms) {
            const totalSec = Math.floor(ms / 1000);
            const m = Math.floor(totalSec / 60);
            const s = totalSec % 60;
            const cs = Math.floor((ms % 1000) / 10);
            return String(m).padStart(2, '0') + ':' + String(s).padStart(2, '0') + '.' + String(cs).padStart(2, '0');
        }

        function ensureTimerLoop() {
            if (timerInterval) return;
            timerInterval = global.setInterval(function () {
                const t = State.get().timer;
                if (!t || !t.running) {
                    global.clearInterval(timerInterval);
                    timerInterval = null;
                    return;
                }
                if (t.remainingSec <= 1) {
                    global.clearInterval(timerInterval);
                    timerInterval = null;
                    State.set({ timer: { running: false, remainingSec: 0, totalSec: 0 } }, 'timer');
                    global.SDPhoneUI.pushNotification({ app: 'clock', title: 'Timer Finished', message: 'Your countdown timer has completed.' });
                } else {
                    State.set({ timer: Object.assign({}, t, { remainingSec: t.remainingSec - 1 }) }, 'timer');
                }
            }, 1000);
        }

        function render(root, st) {
            let body = '';

            if (tab === 'alarms') {
                const alarms = st.alarms || [];
                body = alarms.length
                    ? '<div class="ios-group" style="margin-top:8px;">' + alarms.map(function (al) {
                        return (
                            '<div class="ios-row">' +
                                '<div class="ios-row-content">' +
                                    '<div class="tabular-nums" style="font-size:32px;font-weight:300;line-height:1.1;">' + State.escapeHtml(al.time) + '</div>' +
                                    '<div class="ios-row-sub">' + State.escapeHtml(al.label) + ' · ' + State.escapeHtml(al.repeat) + '</div>' +
                                '</div>' +
                                '<button type="button" class="ios-switch ' + (al.enabled ? 'on' : '') + '" data-al-tog="' + State.escapeHtml(al.id) + '"></button>' +
                            '</div>'
                        );
                    }).join('') + '</div>'
                    : '<div class="ios-empty-state"><div class="ios-empty-title">No Alarms</div></div>';
            } else if (tab === 'stopwatch') {
                body =
                    '<div class="stopwatch-face tabular-nums" id="sw-face">' + fmtSw(swMs) + '</div>' +
                    '<div style="display:flex;justify-content:space-around;padding:0 28px 20px;">' +
                        '<button type="button" id="sw-lap" style="width:78px;height:78px;border-radius:50%;background:rgb(var(--elevated));font-weight:600;">' + (swRunning ? 'Lap' : 'Reset') + '</button>' +
                        '<button type="button" id="sw-start" style="width:78px;height:78px;border-radius:50%;background:' + (swRunning ? 'rgba(255,59,48,0.22);color:#ff453a;' : 'rgba(48,209,88,0.22);color:#30d158;') + 'font-weight:700;">' + (swRunning ? 'Stop' : 'Start') + '</button>' +
                    '</div>' +
                    (swLaps.length
                        ? '<div class="ios-group">' + swLaps.map(function (l, i) {
                            return '<div class="ios-row"><div class="ios-row-title">Lap ' + (swLaps.length - i) + '</div><span class="ios-row-value tabular-nums">' + l + '</span></div>';
                        }).join('') + '</div>'
                        : '');
            } else {
                const t = st.timer || { running: false, remainingSec: 0 };
                body =
                    '<div class="stopwatch-face tabular-nums">' + global.SDPhoneUI.formatDuration(t.running ? t.remainingSec : timerPickMin * 60) + '</div>' +
                    '<div style="display:flex;justify-content:center;gap:10px;margin-bottom:24px;">' +
                        [1, 2, 5, 10].map(function (m) {
                            return '<button type="button" data-tm-min="' + m + '" style="padding:8px 16px;border-radius:99px;font-weight:700;background:' + (timerPickMin === m ? '#ff9f0a' : 'rgb(var(--elevated))') + ';color:' + (timerPickMin === m ? '#000' : 'rgb(var(--label))') + ';">' + m + 'm</button>';
                        }).join('') +
                    '</div>' +
                    '<div style="padding:0 36px;">' +
                        (t.running
                            ? '<button type="button" class="ios-btn danger" id="tm-cancel">Cancel Timer</button>'
                            : '<button type="button" class="ios-btn success" id="tm-start">Start Timer (Live in Island)</button>') +
                    '</div>';
            }

            root.innerHTML =
                '<div class="app-header">' +
                    '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title"></div>' +
                    (tab === 'alarms' ? '<button type="button" class="ios-icon-btn" style="color:#ff9f0a;" id="al-add">' + Icons.UI.plus + '</button>' : '<div style="width:34px;"></div>') +
                    '</div>' +
                    '<h1 class="app-large-title">' + (tab === 'alarms' ? 'Alarm' : tab === 'stopwatch' ? 'Stopwatch' : 'Timer') + '</h1>' +
                '</div>' +
                '<div class="ios-scroll" style="flex:1;">' + body + '</div>' +
                '<nav class="app-tabbar">' +
                    '<button type="button" class="app-tab-btn ' + (tab === 'alarms' ? 'active' : '') + '" data-clk-tab="alarms">' + Icons.UI.bell + '<span>Alarms</span></button>' +
                    '<button type="button" class="app-tab-btn ' + (tab === 'stopwatch' ? 'active' : '') + '" data-clk-tab="stopwatch">' + Icons.APP_SVGS.clock + '<span>Stopwatch</span></button>' +
                    '<button type="button" class="app-tab-btn ' + (tab === 'timer' ? 'active' : '') + '" data-clk-tab="timer">' + Icons.UI.sun + '<span>Timer</span></button>' +
                '</nav>';

            root.querySelectorAll('[data-clk-tab]').forEach(function (b) {
                b.addEventListener('click', function () {
                    tab = b.getAttribute('data-clk-tab');
                    render(root, State.get());
                });
            });

            root.querySelectorAll('[data-al-tog]').forEach(function (b) {
                b.addEventListener('click', function () {
                    const id = b.getAttribute('data-al-tog');
                    const updated = State.get().alarms.map(function (a) {
                        return a.id === id ? Object.assign({}, a, { enabled: !a.enabled }) : a;
                    });
                    State.set({ alarms: updated }, 'clock');
                });
            });

            const addAl = root.querySelector('#al-add');
            if (addAl) {
                addAl.addEventListener('click', function () {
                    global.SDPhoneUI.openSheet('Add Alarm',
                        '<div class="ios-field"><label>Time (HH:MM)</label><input type="time" id="nal-time" class="ios-input" value="08:00" /></div>' +
                        '<div class="ios-field"><label>Label</label><input type="text" id="nal-label" class="ios-input" placeholder="Meeting, Shift..." /></div>' +
                        '<button type="button" class="ios-btn primary" id="nal-save">Save Alarm</button>',
                        function (sheetBody) {
                            sheetBody.querySelector('#nal-save').addEventListener('click', function () {
                                const time = sheetBody.querySelector('#nal-time').value || '08:00';
                                const label = sheetBody.querySelector('#nal-label').value.trim() || 'Alarm';
                                const updated = State.get().alarms.concat([{ id: 'al-' + Date.now(), time: time, label: label, repeat: 'Once', enabled: true }]);
                                global.SDPhoneUI.closeModal();
                                State.set({ alarms: updated }, 'clock');
                            });
                        }
                    );
                });
            }

            const swStart = root.querySelector('#sw-start');
            if (swStart) {
                swStart.addEventListener('click', function () {
                    swRunning = !swRunning;
                    if (swRunning) {
                        swLast = Date.now();
                        swInterval = global.setInterval(function () {
                            swMs += Date.now() - swLast;
                            swLast = Date.now();
                            const face = document.getElementById('sw-face');
                            if (face) face.textContent = fmtSw(swMs);
                        }, 50);
                    } else if (swInterval) {
                        global.clearInterval(swInterval);
                        swInterval = null;
                    }
                    render(root, State.get());
                });
                root.querySelector('#sw-lap').addEventListener('click', function () {
                    if (swRunning) {
                        swLaps.unshift(fmtSw(swMs));
                    } else {
                        swMs = 0;
                        swLaps = [];
                    }
                    render(root, State.get());
                });
            }

            root.querySelectorAll('[data-tm-min]').forEach(function (b) {
                b.addEventListener('click', function () {
                    timerPickMin = Number(b.getAttribute('data-tm-min'));
                    render(root, State.get());
                });
            });
            const tmStart = root.querySelector('#tm-start');
            if (tmStart) {
                tmStart.addEventListener('click', function () {
                    State.set({ timer: { running: true, remainingSec: timerPickMin * 60, totalSec: timerPickMin * 60 } }, 'timer');
                    ensureTimerLoop();
                });
            }
            const tmCancel = root.querySelector('#tm-cancel');
            if (tmCancel) {
                tmCancel.addEventListener('click', function () {
                    if (timerInterval) { global.clearInterval(timerInterval); timerInterval = null; }
                    State.set({ timer: { running: false, remainingSec: 0, totalSec: 0 } }, 'timer');
                });
            }
        }

        Router.registerApp({ id: 'clock', render: render });
    })();

    /* ======================================================================
       4. SERVICES / CITY DISPATCH
       ====================================================================== */
    (function registerServices() {
        function render(root, st) {
            const list = st.services || [];
            root.innerHTML =
                '<div class="app-header">' +
                    '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title"></div><div style="width:34px;"></div></div>' +
                    '<h1 class="app-large-title">Services</h1>' +
                '</div>' +
                '<div class="ios-scroll" style="flex:1;padding-bottom:28px;">' +
                    '<div class="ios-group" style="margin-top:8px;">' +
                        list.map(function (svc) {
                            return (
                                '<div class="ios-row" style="flex-direction:column;align-items:stretch;gap:10px;">' +
                                    '<div style="display:flex;align-items:center;gap:12px;">' +
                                        '<div class="ios-avatar" style="border-radius:12px;background:' + State.escapeHtml(svc.color) + ';">' + State.escapeHtml(svc.name.slice(0, 2).toUpperCase()) + '</div>' +
                                        '<div class="ios-row-content">' +
                                            '<div class="ios-row-title">' + State.escapeHtml(svc.name) + '</div>' +
                                            '<div class="ios-row-sub">' + State.escapeHtml(svc.tag) + ' · <span style="color:var(--green);font-weight:600;">' + svc.online + ' on duty</span></div>' +
                                        '</div>' +
                                    '</div>' +
                                    '<div style="font-size:13px;color:rgb(var(--ios-gray));line-height:1.4;">' + State.escapeHtml(svc.desc) + '</div>' +
                                    '<div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;">' +
                                        '<button type="button" class="ios-btn success" style="height:38px;font-size:13.5px;" data-svc-call="' + State.escapeHtml(svc.number) + '" data-svc-name="' + State.escapeHtml(svc.name) + '">Call ' + State.escapeHtml(svc.number) + '</button>' +
                                        '<button type="button" class="ios-btn primary" style="height:38px;font-size:13.5px;" data-svc-disp="' + State.escapeHtml(svc.id) + '">Dispatch</button>' +
                                    '</div>' +
                                '</div>'
                            );
                        }).join('') +
                    '</div>' +
                '</div>';

            root.querySelectorAll('[data-svc-call]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    global.SDPhoneUI.startCall(btn.getAttribute('data-svc-call'), btn.getAttribute('data-svc-name'));
                });
            });
            root.querySelectorAll('[data-svc-disp]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    const svc = list.find(function (x) { return x.id === btn.getAttribute('data-svc-disp'); });
                    if (!svc) return;
                    global.SDPhoneUI.openSheet('Dispatch · ' + svc.name,
                        '<div id="dp-err" class="ios-error-banner hidden"></div>' +
                        '<div style="font-size:13px;color:rgb(var(--ios-gray));margin-bottom:10px;">Your live GPS coordinates (' + State.escapeHtml((st.player.coords && st.player.coords.zone) || 'Los Santos') + ') will be attached automatically.</div>' +
                        '<div class="ios-field"><label>Situation Details</label><textarea id="dp-msg" class="ios-textarea" placeholder="Describe your emergency or service request..."></textarea></div>' +
                        '<button type="button" class="ios-btn primary" id="dp-send">Send Dispatch</button>',
                        function (body) {
                            body.querySelector('#dp-send').addEventListener('click', function () {
                                const msg = body.querySelector('#dp-msg').value;
                                const errEl = body.querySelector('#dp-err');
                                const coords = st.player.coords || { x: 0, y: 0 };
                                Bridge.request('phone:serviceDispatch', {
                                    serviceId: svc.id,
                                    serviceName: svc.name,
                                    message: msg,
                                    x: coords.x,
                                    y: coords.y
                                }).then(function (res) {
                                    if (!res || res.ok === false) {
                                        errEl.textContent = (res && res.error) || 'Failed to send dispatch.';
                                        errEl.classList.remove('hidden');
                                        return;
                                    }
                                    global.SDPhoneUI.closeModal();
                                    global.SDPhoneUI.pushNotification({ app: 'services', title: 'Dispatch Sent', message: 'Waiting for ' + svc.name + ' to respond...' });
                                });
                            });
                        }
                    );
                });
            });
        }

        Router.registerApp({ id: 'services', render: render });
    })();

    /* ======================================================================
       5. APP STORE
       ====================================================================== */
    (function registerAppStore() {
        function render(root, st) {
            const installed = st.settings.installedApps || [];
            const catalog = Object.keys(Icons.APP_META).map(function (id) { return Icons.APP_META[id]; });

            root.innerHTML =
                '<div class="app-header">' +
                    '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title"></div><div style="width:34px;"></div></div>' +
                    '<h1 class="app-large-title">App Store</h1>' +
                '</div>' +
                '<div class="ios-scroll" style="flex:1;padding-bottom:28px;">' +
                    '<div class="ios-section-label">SD-Series SA-MP Catalog</div>' +
                    '<div class="ios-group">' +
                        catalog.map(function (app) {
                            const isInst = installed.indexOf(app.id) !== -1;
                            const actionHtml = app.base
                                ? '<button type="button" data-as-open="' + app.id + '" style="padding:6px 14px;border-radius:99px;background:rgba(var(--ios-blue),0.15);color:rgb(var(--ios-blue));font-size:13px;font-weight:700;">OPEN</button>'
                                : isInst
                                    ? '<button type="button" data-as-toggle="' + app.id + '" style="padding:6px 12px;border-radius:99px;background:rgba(255,59,48,0.16);color:var(--red);font-size:12.5px;font-weight:700;">REMOVE</button>'
                                    : '<button type="button" data-as-toggle="' + app.id + '" style="padding:6px 14px;border-radius:99px;background:rgb(var(--ios-blue));color:#fff;font-size:13px;font-weight:700;">GET</button>';
                            return (
                                '<div class="ios-row">' +
                                    Icons.renderMiniAppIcon(app.id) +
                                    '<div class="ios-row-content">' +
                                        '<div class="ios-row-title">' + State.escapeHtml(app.label) + '</div>' +
                                        '<div class="ios-row-sub">' + (app.base ? 'Built-in System App' : 'Optional City App') + '</div>' +
                                    '</div>' +
                                    actionHtml +
                                '</div>'
                            );
                        }).join('') +
                    '</div>' +
                '</div>';

            root.querySelectorAll('[data-as-open]').forEach(function (b) {
                b.addEventListener('click', function () { Router.openApp(b.getAttribute('data-as-open')); });
            });
            root.querySelectorAll('[data-as-toggle]').forEach(function (b) {
                b.addEventListener('click', function () {
                    const id = b.getAttribute('data-as-toggle');
                    Sound.playTap();
                    const cur = (State.get().settings.installedApps || []).slice();
                    const idx = cur.indexOf(id);
                    if (idx >= 0) cur.splice(idx, 1);
                    else cur.push(id);
                    State.updateSettings({ installedApps: cur });
                });
            });
        }

        Router.registerApp({ id: 'appstore', render: render });
    })();
})(window);
