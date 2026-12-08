/**
 * SD-Phone SA-MP CEF — Main OS Shell Controller
 * Manages viewport auto-scale, lock/home screen, Dynamic Island, Control Center,
 * Notification Center, active calls, modals, hardware buttons, and CEF bridge events.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    const DOM = {
        stage: document.getElementById('viewport-stage'),
        scaler: document.getElementById('phone-scaler'),
        chassis: document.getElementById('phone-chassis'),
        screen: document.getElementById('phone-screen'),
        wallpaper: document.getElementById('phone-wallpaper'),
        statusBar: document.getElementById('status-bar'),
        sbTime: document.getElementById('sb-time'),
        sbSignal: document.getElementById('sb-signal'),
        sbNetwork: document.getElementById('sb-network'),
        sbWifi: document.getElementById('sb-wifi'),
        sbLeft: document.getElementById('sb-left'),
        sbRight: document.getElementById('sb-right'),
        island: document.getElementById('dynamic-island'),
        homeScreen: document.getElementById('home-screen'),
        appHost: document.getElementById('app-host'),
        lockScreen: document.getElementById('lock-screen'),
        callOverlay: document.getElementById('call-overlay'),
        drawerHost: document.getElementById('system-drawer-host'),
        toastHost: document.getElementById('notif-toast-host'),
        modalHost: document.getElementById('modal-host'),
        homeIndicator: document.getElementById('home-indicator'),
        brightnessMask: document.getElementById('screen-brightness-mask'),
        flashMask: document.getElementById('screen-flash-mask')
    };

    let toastTimer = null;
    let ringInterval = null;
    let callTickInterval = null;
    let passcodeEntry = '';
    let showPasscodePad = false;
    let lastHomeClickAt = 0;

    /* ======================================================================
       Responsive Viewport Scaling (Exact sd-phone 1080p reference formula)
       ====================================================================== */
    function updateScale() {
        const st = State.get();
        const phoneScale = Number(st.settings.phoneScale || 85);
        const align = st.settings.phoneAlign || 'bottom-right';
        DOM.stage.className = 'viewport-stage align-' + align;

        const baseScale = (0.4 + (phoneScale / 100) * 0.6) * (global.innerHeight / 1080);
        // Guarantee phone never overflows small viewports (e.g., 720p or narrow browser)
        const maxFitH = (global.innerHeight - 40) / 974;
        const maxFitW = (global.innerWidth - 40) / 458;
        const finalScale = Math.max(0.35, Math.min(baseScale, maxFitH, maxFitW));

        DOM.scaler.style.transform = 'scale(' + finalScale.toFixed(4) + ')';
    }

    /* ======================================================================
       Clock & Time Formatting
       ====================================================================== */
    function getClockParts() {
        const d = new Date();
        const hh = String(d.getHours()).padStart(2, '0');
        const mm = String(d.getMinutes()).padStart(2, '0');
        const days = ['Sunday', 'Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday'];
        const months = ['January', 'February', 'March', 'April', 'May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'];
        return {
            time: hh + ':' + mm,
            date: days[d.getDay()] + ', ' + months[d.getMonth()] + ' ' + d.getDate()
        };
    }

    function formatDuration(sec) {
        const s = Math.max(0, Math.floor(sec));
        const m = Math.floor(s / 60);
        const r = s % 60;
        return String(m).padStart(2, '0') + ':' + String(r).padStart(2, '0');
    }

    /* ======================================================================
       Global UI Helpers (Toast, Modal Sheet, Alert, Screenshot, Call)
       ====================================================================== */
    function pushNotification(notif, playChime) {
        const st = State.get();
        const item = {
            id: notif.id || ('nt-' + Date.now()),
            app: notif.app || 'settings',
            title: notif.title || 'Notification',
            message: notif.message || '',
            time: notif.time || 'Just now',
            read: false
        };
        const updated = [item].concat(st.notifications).slice(0, 30);
        State.set({ notifications: updated, toast: item }, 'notification');

        if (playChime !== false && !st.settings.dnd) {
            Sound.playNotification();
        }
        if (toastTimer) global.clearTimeout(toastTimer);
        toastTimer = global.setTimeout(function () {
            State.set({ toast: null }, 'toast');
        }, 4200);
    }

    function openSheet(title, bodyHtml, onBind) {
        DOM.modalHost.innerHTML =
            '<div class="modal-backdrop" id="modal-backdrop">' +
                '<div class="modal-sheet">' +
                    '<div class="modal-sheet-handle"></div>' +
                    '<div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:14px;">' +
                        '<h3 style="margin:0;font-size:19px;font-weight:700;">' + State.escapeHtml(title) + '</h3>' +
                        '<button type="button" class="ios-icon-btn" id="modal-close-btn">' + Icons.UI.close + '</button>' +
                    '</div>' +
                    '<div id="modal-sheet-body">' + bodyHtml + '</div>' +
                '</div>' +
            '</div>';

        const backdrop = document.getElementById('modal-backdrop');
        const closeBtn = document.getElementById('modal-close-btn');
        backdrop.addEventListener('click', function (e) {
            if (e.target === backdrop) closeModal();
        });
        closeBtn.addEventListener('click', closeModal);
        if (typeof onBind === 'function') {
            onBind(document.getElementById('modal-sheet-body'));
        }
    }

    function openAlert(title, message, actions) {
        const btns = (actions || [{ label: 'OK' }]).map(function (a, i) {
            return '<button type="button" data-alert-idx="' + i + '" class="' + (a.danger ? 'danger' : '') + '">' + State.escapeHtml(a.label) + '</button>';
        }).join('');

        DOM.modalHost.innerHTML =
            '<div class="modal-backdrop center" id="modal-backdrop">' +
                '<div class="modal-alert">' +
                    '<div class="modal-alert-body">' +
                        '<div style="font-size:17px;font-weight:700;margin-bottom:6px;">' + State.escapeHtml(title) + '</div>' +
                        '<div style="font-size:13.5px;color:rgb(var(--ios-gray));line-height:1.4;">' + State.escapeHtml(message) + '</div>' +
                    '</div>' +
                    '<div class="modal-alert-actions">' + btns + '</div>' +
                '</div>' +
            '</div>';

        DOM.modalHost.querySelectorAll('[data-alert-idx]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const idx = Number(btn.getAttribute('data-alert-idx'));
                closeModal();
                if (actions && actions[idx] && typeof actions[idx].onClick === 'function') {
                    actions[idx].onClick();
                }
            });
        });
    }

    function closeModal() {
        DOM.modalHost.innerHTML = '';
    }

    function triggerScreenshot() {
        Sound.playShutter();
        DOM.flashMask.classList.remove('flashing');
        void DOM.flashMask.offsetWidth;
        DOM.flashMask.classList.add('flashing');
        pushNotification({
            app: 'photos',
            title: 'Screenshot Saved',
            message: 'Screen capture saved to Photos → Screenshots.'
        }, false);
    }

    function startCall(number, name) {
        const st = State.get();
        if (st.settings.airplane) {
            openAlert('Airplane Mode Active', 'Disable Airplane Mode in Settings or Control Center to place a call.');
            return;
        }
        const digits = String(number || '').replace(/\D/g, '');
        if (!digits) return;

        Bridge.request('phone:callStart', { number: digits, name: name || '' }).then(function (res) {
            if (!res || res.ok === false) {
                openAlert('Call Failed', (res && res.error) || 'Could not reach the network.');
                return;
            }
            const callObj = {
                callId: res.callId || ('call-' + Date.now()),
                name: res.name || name || State.formatPhoneNumber(digits),
                number: digits,
                direction: 'outgoing',
                state: res.state || 'ringing',
                startedAt: null,
                duration: 0,
                muted: false,
                speaker: false,
                minimized: false
            };
            const history = [{
                id: callObj.callId,
                name: callObj.name,
                number: digits,
                direction: 'outgoing',
                missed: false,
                duration: 0,
                time: 'Just now'
            }].concat(st.callHistory);
            State.set({ call: callObj, callHistory: history }, 'call');
            startCallTicker();
        }).catch(function (err) {
            openAlert('Call Error', err.message || 'Network timeout.');
        });
    }

    function startCallTicker() {
        stopCallTicker();
        callTickInterval = global.setInterval(function () {
            const st = State.get();
            if (!st.call) {
                stopCallTicker();
                return;
            }
            if (st.call.state === 'connected' && st.call.startedAt) {
                const dur = Math.floor((Date.now() - st.call.startedAt) / 1000);
                State.set({ call: Object.assign({}, st.call, { duration: dur }) }, 'call-tick');
            }
        }, 1000);
    }

    function stopCallTicker() {
        if (callTickInterval) {
            global.clearInterval(callTickInterval);
            callTickInterval = null;
        }
        if (ringInterval) {
            global.clearInterval(ringInterval);
            ringInterval = null;
        }
    }

    function endActiveCall() {
        const st = State.get();
        if (!st.call) return;
        const callId = st.call.callId;
        const dur = st.call.duration || 0;
        stopCallTicker();
        State.set({ call: null }, 'call');
        Bridge.request('phone:callEnd', { callId: callId, duration: dur }).catch(function () {});
    }

    /* ======================================================================
       Renderers: Shell, Status Bar, Dynamic Island, Lock, Home, Drawers, Call
       ====================================================================== */
    function renderShellAppearance(st) {
        const s = st.settings;
        DOM.chassis.setAttribute('data-frame', s.frameColor || 'titanium');
        DOM.chassis.classList.toggle('shell-slate', s.shellStyle === 'slate');
        DOM.screen.classList.toggle('dark', s.theme !== 'light');
        DOM.screen.setAttribute('data-dark-theme', s.darkTheme || 'default');
        DOM.screen.classList.toggle('reduced-motion', Boolean(s.reducedMotion));

        const wp = st.locked ? (s.lockWallpaper || s.wallpaper) : s.wallpaper;
        DOM.wallpaper.style.backgroundImage = 'url("' + wp + '")';

        const dimOpacity = Math.max(0, Math.min(0.75, (100 - (s.brightness || 100)) / 100 * 0.78));
        DOM.brightnessMask.style.opacity = String(dimOpacity);

        // Visibility toggle with smooth open/close animation
        if (st.visible) {
            DOM.stage.classList.remove('hidden');
            DOM.scaler.classList.remove('phone-leaving');
        } else {
            DOM.stage.classList.add('hidden');
        }

        // Hide Home Screen completely while Lock Screen or an App is active so nothing bleeds through
        DOM.homeScreen.classList.toggle('hidden', Boolean(st.locked || st.activeApp));

        // Status bar & Home indicator contrast
        const lightSurfaceApps = ['phone', 'messages', 'bank', 'garage', 'ride', 'airdrop', 'contacts_plus', 'settings', 'notes', 'photos', 'services', 'appstore', 'clock'];
        const isLightApp = !st.locked && st.activeApp && s.theme === 'light' && lightSurfaceApps.indexOf(st.activeApp) !== -1;
        DOM.statusBar.classList.toggle('on-light', Boolean(isLightApp));
        DOM.homeIndicator.classList.toggle('on-light', Boolean(isLightApp));

        // Status bar icons
        DOM.sbSignal.innerHTML = s.airplane ? Icons.UI.airplane : Icons.UI.signal;
        DOM.sbNetwork.textContent = s.airplane ? '' : '5G';
        DOM.sbWifi.innerHTML = (!s.airplane && s.wifi) ? Icons.UI.wifi : '';

        updateScale();
    }

    function renderDynamicIsland(st) {
        const el = DOM.island;
        el.className = 'dynamic-island';

        if (st.islandExpanded) {
            el.classList.add('state-expanded');
            const np = st.nowPlaying;
            el.innerHTML =
                '<div style="display:flex;align-items:center;gap:12px;">' +
                    '<div style="width:48px;height:48px;border-radius:12px;background:linear-gradient(135deg,#fa233b,#ff6b81);display:flex;align-items:center;justify-content:center;font-weight:800;font-size:18px;">FM</div>' +
                    '<div style="flex:1;min-width:0;text-align:left;">' +
                        '<div style="font-size:15px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + State.escapeHtml(np.title) + '</div>' +
                        '<div style="font-size:12.5px;opacity:0.68;">' + State.escapeHtml(np.artist) + '</div>' +
                    '</div>' +
                    '<button type="button" id="di-play-toggle" style="width:36px;height:36px;border-radius:50%;background:rgba(255,255,255,0.16);font-size:14px;font-weight:700;">' + (np.playing ? '❚❚' : '▶') + '</button>' +
                '</div>' +
                '<div style="display:flex;align-items:center;justify-content:space-between;font-size:11.5px;opacity:0.75;">' +
                    '<span>' + State.escapeHtml(st.player.carrier || 'Kota Impian 5G') + '</span>' +
                    '<span>' + (Bridge.isCef ? 'SA-MP CEF Connected' : 'Mock Dev Mode') + '</span>' +
                '</div>';
            const playBtn = document.getElementById('di-play-toggle');
            if (playBtn) {
                playBtn.addEventListener('click', function (e) {
                    e.stopPropagation();
                    State.set({ nowPlaying: Object.assign({}, np, { playing: !np.playing }) }, 'island');
                });
            }
            return;
        }

        if (st.call && st.call.minimized) {
            el.classList.add('state-call');
            el.innerHTML =
                '<div class="di-pill-row">' +
                    '<span style="display:inline-flex;align-items:center;gap:6px;min-width:0;">' +
                        '<span class="di-dot-live"></span>' +
                        '<span style="overflow:hidden;text-overflow:ellipsis;white-space:nowrap;max-width:110px;">' + State.escapeHtml(st.call.name) + '</span>' +
                    '</span>' +
                    '<span class="tabular-nums" style="color:#30d158;">' + (st.call.state === 'connected' ? formatDuration(st.call.duration) : 'Calling') + '</span>' +
                '</div>';
            return;
        }

        if (st.timer && st.timer.running && st.timer.remainingSec > 0) {
            el.classList.add('state-timer');
            el.innerHTML =
                '<div class="di-pill-row">' +
                    '<span style="display:inline-flex;align-items:center;gap:6px;"><span class="di-dot-live warn"></span>Timer</span>' +
                    '<span class="tabular-nums" style="color:#ff9f0a;">' + formatDuration(st.timer.remainingSec) + '</span>' +
                '</div>';
            return;
        }

        el.classList.add('state-idle');
        el.innerHTML = '<span class="di-camera-lens"></span>';
    }

    function renderLockScreen(st) {
        DOM.lockScreen.classList.toggle('unlocked', !st.locked);
        if (!st.locked) {
            showPasscodePad = false;
            passcodeEntry = '';
            return;
        }

        const clk = getClockParts();
        const notifsHtml = st.notifications.slice(0, 3).map(function (n) {
            return (
                '<button type="button" class="lock-notif-card" data-lock-notif="' + State.escapeHtml(n.app) + '">' +
                    Icons.renderMiniAppIcon(n.app) +
                    '<div style="flex:1;min-width:0;">' +
                        '<div style="display:flex;justify-content:space-between;gap:8px;font-size:13.5px;font-weight:700;">' +
                            '<span>' + State.escapeHtml(n.title) + '</span>' +
                            '<span style="font-size:11px;opacity:0.65;font-weight:500;">' + State.escapeHtml(n.time) + '</span>' +
                        '</div>' +
                        '<div style="font-size:13px;opacity:0.86;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px;">' + State.escapeHtml(n.message) + '</div>' +
                    '</div>' +
                '</button>'
            );
        }).join('');

        let passcodeHtml = '';
        if (showPasscodePad) {
            const dots = [0, 1, 2, 3].map(function (idx) {
                return '<span class="passcode-dot ' + (idx < passcodeEntry.length ? 'filled' : '') + '"></span>';
            }).join('');
            const keys = [
                ['1', ''], ['2', 'ABC'], ['3', 'DEF'],
                ['4', 'GHI'], ['5', 'JKL'], ['6', 'MNO'],
                ['7', 'PQRS'], ['8', 'TUV'], ['9', 'WXYZ'],
                ['', ''], ['0', ''], ['⌫', '']
            ];
            passcodeHtml =
                '<div class="passcode-overlay">' +
                    '<div style="font-size:19px;font-weight:600;">Enter Passcode</div>' +
                    '<div style="font-size:12px;opacity:0.65;margin-top:4px;">Default PIN: ' + State.escapeHtml(st.settings.passcode || '1234') + '</div>' +
                    '<div class="passcode-dots" id="passcode-dots">' + dots + '</div>' +
                    '<div class="passcode-grid">' +
                        keys.map(function (k) {
                            if (!k[0]) return '<div></div>';
                            return '<button type="button" class="passcode-key" data-pin-key="' + k[0] + '">' + k[0] + (k[1] ? '<span>' + k[1] + '</span>' : '') + '</button>';
                        }).join('') +
                    '</div>' +
                    '<button type="button" id="passcode-cancel" style="margin-top:28px;font-size:15px;font-weight:600;opacity:0.85;">Cancel</button>' +
                '</div>';
        }

        DOM.lockScreen.innerHTML =
            '<div class="lock-badge">' + Icons.UI.lock + '<span>' + State.escapeHtml(st.player.carrier || 'Kota Impian 5G') + '</span></div>' +
            '<div class="lock-date">' + clk.date + '</div>' +
            '<div class="lock-time tabular-nums">' + clk.time + '</div>' +
            '<div class="lock-notifications">' + notifsHtml + '</div>' +
            '<div class="lock-bottom-actions">' +
                '<button type="button" class="lock-circle-btn ' + (st.settings.flashlight ? 'active' : '') + '" id="lock-btn-flash" title="Flashlight">' + Icons.UI.flashlight + '</button>' +
                '<button type="button" class="lock-unlock-hint" id="lock-btn-unlock">Tap to Unlock</button>' +
                '<button type="button" class="lock-circle-btn" id="lock-btn-cam" title="Camera">' + Icons.APP_SVGS.camera + '</button>' +
            '</div>' +
            passcodeHtml;

        document.getElementById('lock-btn-unlock').addEventListener('click', attemptUnlock);
        document.getElementById('lock-btn-flash').addEventListener('click', function () {
            Sound.playTap();
            State.updateSettings({ flashlight: !st.settings.flashlight });
        });
        document.getElementById('lock-btn-cam').addEventListener('click', function () {
            Sound.playTap();
            Router.openApp('camera');
        });
        DOM.lockScreen.querySelectorAll('[data-lock-notif]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const appId = btn.getAttribute('data-lock-notif');
                if (st.settings.passcodeEnabled) {
                    attemptUnlock();
                } else {
                    Router.openApp(appId);
                }
            });
        });

        if (showPasscodePad) {
            document.getElementById('passcode-cancel').addEventListener('click', function () {
                showPasscodePad = false;
                passcodeEntry = '';
                renderLockScreen(State.get());
            });
            DOM.lockScreen.querySelectorAll('[data-pin-key]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    const key = btn.getAttribute('data-pin-key');
                    Sound.playTap();
                    if (key === '⌫') {
                        passcodeEntry = passcodeEntry.slice(0, -1);
                        renderLockScreen(State.get());
                        return;
                    }
                    if (passcodeEntry.length < 4) {
                        passcodeEntry += key;
                        renderLockScreen(State.get());
                        if (passcodeEntry.length === 4) {
                            const expected = st.settings.passcode || '1234';
                            if (passcodeEntry === expected) {
                                showPasscodePad = false;
                                passcodeEntry = '';
                                State.set({ locked: false }, 'unlock');
                            } else {
                                const dotsEl = document.getElementById('passcode-dots');
                                if (dotsEl) dotsEl.classList.add('shake');
                                global.setTimeout(function () {
                                    passcodeEntry = '';
                                    renderLockScreen(State.get());
                                }, 420);
                            }
                        }
                    }
                });
            });
        }
    }

    function attemptUnlock() {
        const st = State.get();
        Sound.playTap();
        if (st.settings.passcodeEnabled) {
            showPasscodePad = true;
            passcodeEntry = '';
            renderLockScreen(st);
        } else {
            State.set({ locked: false }, 'unlock');
        }
    }

    function renderHomeScreen(st) {
        const localUnread = st.messages.reduce(function (acc, t) { return acc + (t.unread || 0); }, 0);
        const p2cState = (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.getState === 'function') ? global.KotaPhoneP2C.getState() : null;
        const p2cUnread = (p2cState && p2cState.server) ? Number(p2cState.server.totalUnread || 0) : 0;
        const unreadMsgs = Math.max(localUnread, p2cUnread);
        const missedCalls = st.callHistory.filter(function (c) { return c.missed; }).length;
        const unpaidInvoices = (st.banking.invoices || []).filter(function (i) { return !i.paid; }).length;

        const badges = {
            messages: unreadMsgs,
            contacts_plus: unreadMsgs,
            phone: missedCalls,
            bank: unpaidInvoices
        };

        const dockIds = ['phone', 'messages', 'bank', 'settings'];
        const gridIds = ['social', 'services', 'maps', 'calculator', 'garage', 'ride', 'airdrop', 'contacts_plus'].filter(function (id) {
            return Boolean(Icons.APP_META[id]);
        });

        const primaryBal = (st.banking.accounts && st.banking.accounts[0]) ? st.banking.accounts[0].balance : 0;
        const balStr = st.settings.hideBalances ? '••••••' : State.formatMoney(primaryBal);
        const w = st.weather || { city: 'Los Santos', temp: 27, condition: 'Clear', high: 30, low: 19 };

        DOM.homeScreen.innerHTML =
            '<div class="home-widgets-row">' +
                '<button type="button" class="home-widget weather-widget" data-open-app="weather">' +
                    '<div class="widget-kicker"><span>' + State.escapeHtml(w.city) + '</span><span>' + Icons.UI.sun + '</span></div>' +
                    '<div class="widget-big-num tabular-nums">' + w.temp + '°</div>' +
                    '<div class="widget-foot">' + State.escapeHtml(w.condition) + ' · H:' + w.high + '° L:' + w.low + '°</div>' +
                '</button>' +
                '<button type="button" class="home-widget wallet-widget" data-open-app="bank">' +
                    '<div class="widget-kicker"><span>Bank Kota Impian</span><span style="color:#30d158;">●</span></div>' +
                    '<div class="widget-wallet-bal tabular-nums">' + balStr + '</div>' +
                    '<div class="widget-foot">Tunai: ' + State.formatMoney(st.banking.cash || 0) + '</div>' +
                '</button>' +
            '</div>' +
            '<div class="home-app-grid ios-scroll">' +
                gridIds.map(function (id) { return Icons.renderAppIconTile(id, badges[id] || 0); }).join('') +
            '</div>' +
            '<div class="home-search-pill-row">' +
                '<button type="button" class="home-search-pill" id="home-spotlight-btn">' + Icons.UI.search + '<span>Search</span></button>' +
            '</div>' +
            '<div class="home-dock">' +
                dockIds.map(function (id) { return Icons.renderAppIconTile(id, badges[id] || 0); }).join('') +
            '</div>';

        DOM.homeScreen.querySelectorAll('[data-open-app]').forEach(function (el) {
            el.addEventListener('click', function () {
                Sound.playTap();
                Router.openApp(el.getAttribute('data-open-app'));
            });
        });

        const spotBtn = document.getElementById('home-spotlight-btn');
        if (spotBtn) {
            spotBtn.addEventListener('click', openSpotlightSearch);
        }
    }

    function openSpotlightSearch() {
        const allIds = State.get().settings.installedApps || Object.keys(Icons.APP_META);
        openSheet('Spotlight Search',
            '<div class="ios-search-wrap" style="margin-top:0;margin-bottom:14px;">' +
                Icons.UI.search +
                '<input type="text" id="spotlight-input" class="ios-search-input" placeholder="Search apps or contacts..." autocomplete="off" />' +
            '</div>' +
            '<div id="spotlight-results"></div>',
            function (body) {
                const input = body.querySelector('#spotlight-input');
                const results = body.querySelector('#spotlight-results');
                function draw(q) {
                    const term = String(q || '').trim().toLowerCase();
                    const apps = allIds.filter(function (id) {
                        const m = Icons.APP_META[id];
                        return m && (!term || m.label.toLowerCase().indexOf(term) !== -1);
                    });
                    if (!apps.length) {
                        results.innerHTML = '<div class="ios-empty-state" style="padding:24px;"><div class="ios-empty-sub">No matching apps found.</div></div>';
                        return;
                    }
                    results.innerHTML = '<div style="display:grid;grid-template-columns:repeat(4,1fr);gap:14px;">' +
                        apps.map(function (id) { return Icons.renderAppIconTile(id, 0); }).join('') +
                        '</div>';
                    results.querySelectorAll('[data-open-app]').forEach(function (el) {
                        el.addEventListener('click', function () {
                            closeModal();
                            Router.openApp(el.getAttribute('data-open-app'));
                        });
                    });
                }
                draw('');
                input.focus();
                input.addEventListener('input', function () { draw(input.value); });
            }
        );
    }

    function renderActiveApp(st, reason) {
        if (!st.activeApp) {
            if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.unmountNativeApp === 'function') {
                global.KotaPhoneP2C.unmountNativeApp();
            }
            DOM.appHost.classList.add('hidden');
            DOM.appHost.innerHTML = '';
            return;
        }
        const appDef = Router.getApp(st.activeApp);
        if (!appDef) {
            if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.unmountNativeApp === 'function') {
                global.KotaPhoneP2C.unmountNativeApp();
            }
            DOM.appHost.classList.add('hidden');
            return;
        }
        // Skip unnecessary full app re-renders on unrelated background ticks
        if (reason === 'clock-tick' || reason === 'toast' || reason === 'call-tick') {
            return;
        }
        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.unmountNativeApp === 'function') {
            global.KotaPhoneP2C.unmountNativeApp();
        }
        DOM.appHost.classList.remove('hidden');
        DOM.appHost.innerHTML = '<div class="app-view ' + (reason === 'route' ? 'anim-app-open' : '') + '" id="active-app-root"></div>';
        const root = document.getElementById('active-app-root');
        appDef.render(root, st, st.activeRouteParams);
    }

    function renderSystemDrawers(st) {
        if (!st.controlCenterOpen && !st.notifCenterOpen && !st.appSwitcherOpen) {
            DOM.drawerHost.classList.add('hidden');
            DOM.drawerHost.innerHTML = '';
            return;
        }
        DOM.drawerHost.classList.remove('hidden');

        if (st.controlCenterOpen) {
            const s = st.settings;
            DOM.drawerHost.innerHTML =
                '<div class="system-drawer" id="drawer-cc">' +
                    '<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:8px;">' +
                        '<span style="font-size:20px;font-weight:700;">Control Center</span>' +
                        '<button type="button" class="ios-icon-btn" id="drawer-close" style="background:rgba(255,255,255,0.16);color:#fff;">' + Icons.UI.close + '</button>' +
                    '</div>' +
                    '<div class="cc-grid">' +
                        '<div class="cc-card cc-toggles-quad">' +
                            '<button type="button" class="cc-round-toggle ' + (s.airplane ? 'on-orange' : '') + '" data-cc="airplane" title="Airplane Mode">' + Icons.UI.airplane + '</button>' +
                            '<button type="button" class="cc-round-toggle ' + (!s.airplane && s.wifi ? 'on-blue' : '') + '" data-cc="wifi" title="Wi-Fi">' + Icons.UI.wifi + '</button>' +
                            '<button type="button" class="cc-round-toggle ' + (s.dnd ? 'on-purple' : '') + '" data-cc="dnd" title="Do Not Disturb">' + Icons.UI.moon + '</button>' +
                            '<button type="button" class="cc-round-toggle ' + (s.silent ? 'on-red' : '') + '" data-cc="silent" title="Silent Mode">' + Icons.UI.bell + '</button>' +
                        '</div>' +
                        '<div class="cc-card" style="display:flex;flex-direction:column;justify-content:space-between;">' +
                            '<div style="font-size:11px;opacity:0.7;text-transform:uppercase;font-weight:700;">Now Playing</div>' +
                            '<div>' +
                                '<div style="font-size:14px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + State.escapeHtml(st.nowPlaying.title) + '</div>' +
                                '<div style="font-size:12px;opacity:0.7;">' + State.escapeHtml(st.nowPlaying.artist) + '</div>' +
                            '</div>' +
                            '<button type="button" id="cc-music-btn" style="height:32px;border-radius:10px;background:rgba(255,255,255,0.16);font-weight:700;font-size:13px;">' + (st.nowPlaying.playing ? '❚❚ Pause' : '▶ Play') + '</button>' +
                        '</div>' +
                    '</div>' +
                    '<div class="cc-slider-group">' +
                        '<div class="cc-slider-box">' + Icons.UI.sun + '<input type="range" id="cc-brightness" min="35" max="100" value="' + s.brightness + '" /><span class="tabular-nums" style="width:36px;text-align:right;font-size:12px;">' + s.brightness + '%</span></div>' +
                        '<div class="cc-slider-box">' + Icons.UI.volume + '<input type="range" id="cc-volume" min="0" max="100" value="' + s.volume + '" /><span class="tabular-nums" style="width:36px;text-align:right;font-size:12px;">' + s.volume + '%</span></div>' +
                    '</div>' +
                    '<div class="cc-grid">' +
                        '<button type="button" class="cc-card" data-cc="theme" style="display:flex;align-items:center;gap:10px;font-weight:600;font-size:14px;">' +
                            (s.theme === 'dark' ? Icons.UI.moon : Icons.UI.sun) +
                            '<span>' + (s.theme === 'dark' ? 'Dark Mode' : 'Light Mode') + '</span>' +
                        '</button>' +
                        '<button type="button" class="cc-card" data-cc="flashlight" style="display:flex;align-items:center;gap:10px;font-weight:600;font-size:14px;' + (s.flashlight ? 'background:#fff;color:#000;' : '') + '">' +
                            Icons.UI.flashlight +
                            '<span>Flashlight</span>' +
                        '</button>' +
                    '</div>' +
                '</div>';

            document.getElementById('drawer-close').addEventListener('click', Router.goHome);
            DOM.drawerHost.querySelectorAll('[data-cc]').forEach(function (btn) {
                btn.addEventListener('click', function () {
                    const key = btn.getAttribute('data-cc');
                    Sound.playTap();
                    if (key === 'theme') {
                        State.updateSettings({ theme: s.theme === 'dark' ? 'light' : 'dark' });
                    } else {
                        const patch = {};
                        patch[key] = !s[key];
                        State.updateSettings(patch);
                    }
                });
            });
            document.getElementById('cc-music-btn').addEventListener('click', function () {
                State.set({ nowPlaying: Object.assign({}, st.nowPlaying, { playing: !st.nowPlaying.playing }) }, 'drawer');
            });
            document.getElementById('cc-brightness').addEventListener('input', function (e) {
                State.updateSettings({ brightness: Number(e.target.value) });
            });
            document.getElementById('cc-volume').addEventListener('input', function (e) {
                State.updateSettings({ volume: Number(e.target.value) });
            });
            return;
        }

        if (st.notifCenterOpen) {
            const listHtml = st.notifications.length
                ? st.notifications.map(function (n) {
                    return (
                        '<div class="lock-notif-card" style="cursor:pointer;" data-nc-app="' + State.escapeHtml(n.app) + '">' +
                            Icons.renderMiniAppIcon(n.app) +
                            '<div style="flex:1;min-width:0;">' +
                                '<div style="display:flex;justify-content:space-between;font-size:13.5px;font-weight:700;">' +
                                    '<span>' + State.escapeHtml(n.title) + '</span>' +
                                    '<span style="font-size:11px;opacity:0.65;">' + State.escapeHtml(n.time) + '</span>' +
                                '</div>' +
                                '<div style="font-size:13px;opacity:0.86;margin-top:2px;">' + State.escapeHtml(n.message) + '</div>' +
                            '</div>' +
                        '</div>'
                    );
                }).join('')
                : '<div class="ios-empty-state" style="margin-top:60px;color:rgba(255,255,255,0.65);"><div class="ios-empty-title" style="color:#fff;">No Notifications</div><div class="ios-empty-sub">You are all caught up.</div></div>';

            DOM.drawerHost.innerHTML =
                '<div class="system-drawer">' +
                    '<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:16px;">' +
                        '<span style="font-size:24px;font-weight:700;">Notifications</span>' +
                        '<div style="display:flex;gap:8px;">' +
                            (st.notifications.length ? '<button type="button" id="nc-clear-all" style="padding:6px 12px;border-radius:99px;background:rgba(255,255,255,0.16);font-size:12.5px;font-weight:600;">Clear All</button>' : '') +
                            '<button type="button" class="ios-icon-btn" id="drawer-close" style="background:rgba(255,255,255,0.16);color:#fff;">' + Icons.UI.close + '</button>' +
                        '</div>' +
                    '</div>' +
                    '<div class="ios-scroll" style="flex:1;display:flex;flex-direction:column;gap:10px;">' + listHtml + '</div>' +
                '</div>';

            document.getElementById('drawer-close').addEventListener('click', Router.goHome);
            const clearBtn = document.getElementById('nc-clear-all');
            if (clearBtn) {
                clearBtn.addEventListener('click', function () {
                    State.set({ notifications: [] }, 'notification');
                });
            }
            DOM.drawerHost.querySelectorAll('[data-nc-app]').forEach(function (el) {
                el.addEventListener('click', function () {
                    Router.openApp(el.getAttribute('data-nc-app'));
                });
            });
            return;
        }

        if (st.appSwitcherOpen) {
            const cards = st.recentApps.length
                ? st.recentApps.map(function (id) {
                    const meta = Icons.APP_META[id];
                    if (!meta) return '';
                    return (
                        '<div class="cc-card" style="display:flex;align-items:center;justify-content:space-between;padding:14px 16px;">' +
                            '<button type="button" data-sw-open="' + id + '" style="display:flex;align-items:center;gap:12px;flex:1;text-align:left;">' +
                                Icons.renderMiniAppIcon(id) +
                                '<span style="font-size:16px;font-weight:600;">' + meta.label + '</span>' +
                            '</button>' +
                            '<button type="button" data-sw-close="' + id + '" class="ios-icon-btn" style="background:rgba(255,59,48,0.22);color:#ff453a;">' + Icons.UI.close + '</button>' +
                        '</div>'
                    );
                }).join('')
                : '<div class="ios-empty-state" style="margin-top:60px;color:rgba(255,255,255,0.65);"><div class="ios-empty-title" style="color:#fff;">No Recent Apps</div></div>';

            DOM.drawerHost.innerHTML =
                '<div class="system-drawer">' +
                    '<div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:16px;">' +
                        '<span style="font-size:22px;font-weight:700;">App Switcher</span>' +
                        '<button type="button" class="ios-icon-btn" id="drawer-close" style="background:rgba(255,255,255,0.16);color:#fff;">' + Icons.UI.close + '</button>' +
                    '</div>' +
                    '<div style="display:flex;flex-direction:column;gap:10px;">' + cards + '</div>' +
                '</div>';

            document.getElementById('drawer-close').addEventListener('click', Router.goHome);
            DOM.drawerHost.querySelectorAll('[data-sw-open]').forEach(function (el) {
                el.addEventListener('click', function () { Router.openApp(el.getAttribute('data-sw-open')); });
            });
            DOM.drawerHost.querySelectorAll('[data-sw-close]').forEach(function (el) {
                el.addEventListener('click', function () { Router.closeRecentApp(el.getAttribute('data-sw-close')); });
            });
        }
    }

    function renderToast(st) {
        if (!st.toast) {
            DOM.toastHost.innerHTML = '';
            return;
        }
        const n = st.toast;
        DOM.toastHost.innerHTML =
            '<div class="notif-toast" id="active-notif-toast">' +
                Icons.renderMiniAppIcon(n.app) +
                '<div style="flex:1;min-width:0;">' +
                    '<div style="display:flex;justify-content:space-between;font-size:13.5px;font-weight:700;">' +
                        '<span>' + State.escapeHtml(n.title) + '</span>' +
                        '<span style="font-size:11px;opacity:0.65;">now</span>' +
                    '</div>' +
                    '<div style="font-size:13px;opacity:0.86;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + State.escapeHtml(n.message) + '</div>' +
                '</div>' +
            '</div>';

        const el = document.getElementById('active-notif-toast');
        el.addEventListener('click', function () {
            State.set({ toast: null }, 'toast');
            if (!st.locked) Router.openApp(n.app);
        });
    }

    function renderCallOverlay(st) {
        const c = st.call;
        if (!c || c.minimized) {
            DOM.callOverlay.classList.add('hidden');
            DOM.callOverlay.innerHTML = '';
            return;
        }
        DOM.callOverlay.classList.remove('hidden');
        const initials = (c.name || '?').split(' ').map(function (p) { return p[0]; }).join('').slice(0, 2).toUpperCase();
        const statusText = c.state === 'incoming'
            ? 'Incoming Call · ' + State.formatPhoneNumber(c.number)
            : c.state === 'connected'
                ? formatDuration(c.duration || 0)
                : 'Calling...';

        const bottomControls = c.state === 'incoming'
            ? '<div style="margin-top:auto;display:flex;align-items:center;justify-content:space-around;width:100%;padding:0 24px 20px;">' +
                  '<div style="text-align:center;"><button type="button" class="call-end-btn" id="call-decline-btn">' + Icons.UI.phoneEnd + '</button><div style="margin-top:8px;font-size:13px;">Decline</div></div>' +
                  '<div style="text-align:center;"><button type="button" class="call-answer-btn" id="call-answer-btn">' + Icons.APP_SVGS.phone + '</button><div style="margin-top:8px;font-size:13px;">Accept</div></div>' +
              '</div>'
            : '<div class="call-actions-grid">' +
                  '<button type="button" class="call-ctrl-btn ' + (c.muted ? 'active' : '') + '" id="call-mute-btn"><div class="call-ctrl-circle">' + Icons.UI.micOff + '</div><span>Mute</span></button>' +
                  '<button type="button" class="call-ctrl-btn" id="call-min-btn"><div class="call-ctrl-circle">' + Icons.UI.chevron + '</div><span>Minimize</span></button>' +
                  '<button type="button" class="call-ctrl-btn ' + (c.speaker ? 'active' : '') + '" id="call-spk-btn"><div class="call-ctrl-circle">' + Icons.UI.volume + '</div><span>Speaker</span></button>' +
              '</div>' +
              '<button type="button" class="call-end-btn" id="call-end-btn">' + Icons.UI.phoneEnd + '</button>';

        DOM.callOverlay.innerHTML =
            '<div class="call-avatar-lg" style="background:linear-gradient(135deg,#0a84ff,#5e5ce6);">' + State.escapeHtml(initials) + '</div>' +
            '<div style="font-size:28px;font-weight:700;text-align:center;">' + State.escapeHtml(c.name) + '</div>' +
            '<div class="tabular-nums" style="font-size:16px;color:rgba(255,255,255,0.72);margin-top:6px;">' + State.escapeHtml(statusText) + '</div>' +
            bottomControls;

        const endBtn = document.getElementById('call-end-btn') || document.getElementById('call-decline-btn');
        if (endBtn) endBtn.addEventListener('click', endActiveCall);

        const ansBtn = document.getElementById('call-answer-btn');
        if (ansBtn) {
            ansBtn.addEventListener('click', function () {
                if (ringInterval) { global.clearInterval(ringInterval); ringInterval = null; }
                State.set({ call: Object.assign({}, c, { state: 'connected', startedAt: Date.now() }) }, 'call');
                startCallTicker();
                Bridge.request('phone:callAnswer', { callId: c.callId }).catch(function () {});
            });
        }
        const muteBtn = document.getElementById('call-mute-btn');
        if (muteBtn) {
            muteBtn.addEventListener('click', function () {
                State.set({ call: Object.assign({}, c, { muted: !c.muted }) }, 'call');
            });
        }
        const spkBtn = document.getElementById('call-spk-btn');
        if (spkBtn) {
            spkBtn.addEventListener('click', function () {
                State.set({ call: Object.assign({}, c, { speaker: !c.speaker }) }, 'call');
            });
        }
        const minBtn = document.getElementById('call-min-btn');
        if (minBtn) {
            minBtn.addEventListener('click', function () {
                State.set({ call: Object.assign({}, c, { minimized: true }) }, 'call');
            });
        }
    }

    /* ======================================================================
       Subscribe to Store & Render
       ====================================================================== */
    State.subscribe(function (st, reason) {
        renderShellAppearance(st);
        renderDynamicIsland(st);
        renderToast(st);
        renderCallOverlay(st);
        renderSystemDrawers(st);

        if (reason !== 'toast' && reason !== 'call-tick' && reason !== 'clock-tick') {
            renderLockScreen(st);
            renderHomeScreen(st);
            renderActiveApp(st, reason);
        }
    });

    /* ======================================================================
       Event Wiring (Status Bar, Dynamic Island, Home Indicator, Hardware, Keys)
       ====================================================================== */
    function bindShellEvents() {
        DOM.sbLeft.addEventListener('click', function () {
            const st = State.get();
            if (st.locked) return;
            State.set({ notifCenterOpen: !st.notifCenterOpen, controlCenterOpen: false, appSwitcherOpen: false }, 'overlay');
        });
        DOM.sbRight.addEventListener('click', function () {
            const st = State.get();
            if (st.locked) return;
            State.set({ controlCenterOpen: !st.controlCenterOpen, notifCenterOpen: false, appSwitcherOpen: false }, 'overlay');
        });
        DOM.island.addEventListener('click', function () {
            const st = State.get();
            if (st.call && st.call.minimized) {
                State.set({ call: Object.assign({}, st.call, { minimized: false }) }, 'call');
                return;
            }
            if (st.timer && st.timer.running && !st.islandExpanded) {
                Router.openApp('clock');
                return;
            }
            State.set({ islandExpanded: !st.islandExpanded }, 'island');
        });
        DOM.homeIndicator.addEventListener('click', function () {
            const st = State.get();
            if (st.locked) {
                attemptUnlock();
                return;
            }
            const now = Date.now();
            if (now - lastHomeClickAt < 320 && !st.activeApp) {
                State.set({ appSwitcherOpen: !st.appSwitcherOpen, controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
            } else {
                Router.goHome();
            }
            lastHomeClickAt = now;
        });

        // Hardware side buttons
        document.getElementById('hw-btn-action').addEventListener('click', triggerScreenshot);
        document.getElementById('hw-btn-volup').addEventListener('click', function () {
            const vol = Math.min(100, (State.get().settings.volume || 70) + 10);
            State.updateSettings({ volume: vol, silent: false });
            Sound.playTap();
        });
        document.getElementById('hw-btn-voldown').addEventListener('click', function () {
            const vol = Math.max(0, (State.get().settings.volume || 70) - 10);
            State.updateSettings({ volume: vol });
            Sound.playTap();
        });
        document.getElementById('hw-btn-power').addEventListener('click', function () {
            const st = State.get();
            if (!st.locked) {
                State.set({ locked: true, activeApp: null, controlCenterOpen: false, notifCenterOpen: false }, 'lock');
            } else {
                Bridge.emit('phone:close');
            }
        });

        // Keyboard ESC closes modal -> drawer -> app -> phone
        global.addEventListener('keydown', function (e) {
            if (e.key !== 'Escape') return;
            if (DOM.modalHost.innerHTML) {
                closeModal();
                return;
            }
            const st = State.get();
            if (st.controlCenterOpen || st.notifCenterOpen || st.appSwitcherOpen) {
                Router.goHome();
                return;
            }
            if (st.activeApp) {
                Router.goHome();
                return;
            }
            Bridge.emit('phone:close');
        });

        global.addEventListener('resize', updateScale);

        // Dev toolbar controls (only active in browser mode)
        const btnToggle = document.getElementById('dev-btn-toggle');
        if (btnToggle) {
            btnToggle.addEventListener('click', function () {
                const st = State.get();
                State.set({ visible: !st.visible }, 'visibility');
            });
            document.getElementById('dev-btn-lock').addEventListener('click', function () {
                const st = State.get();
                State.set({ locked: !st.locked, activeApp: null }, 'lock');
            });
            document.getElementById('dev-btn-notif').addEventListener('click', function () {
                pushNotification({
                    app: 'messages',
                    title: 'DeShawn Reed',
                    message: 'Meetup starts in 10 mins at Santa Maria Pier!'
                });
            });
            document.getElementById('dev-btn-call').addEventListener('click', function () {
                if (global.SDPhoneDev) global.SDPhoneDev.simulateIncomingCall('Elena Vance', '5550142930');
            });
            document.getElementById('dev-btn-reset').addEventListener('click', function () {
                if (global.SDPhoneDev) global.SDPhoneDev.resetMockStorage();
            });
        }
    }

    /* ======================================================================
       Bridge Listeners (SA-MP CEF <-> UI)
       ====================================================================== */
    function bindBridgeEvents() {
        Bridge.on('phone:init', function (payload) {
            if (!payload || typeof payload !== 'object') return;
            State.set(Object.assign({}, payload, { loaded: true }), 'init');
        });

        Bridge.on('phone:setVisible', function (visible) {
            State.set({ visible: Boolean(visible) }, 'visibility');
        });

        Bridge.on('cef:escape_menu', function (visible) {
            if (!visible && State.get().visible) {
                Bridge.emit('phone:close');
            }
        });

        Bridge.on('phone:notify', function (notif) {
            if (notif) pushNotification(notif, true);
        });

        Bridge.on('phone:incomingCall', function (data) {
            if (!data) return;
            const callObj = {
                callId: data.callId || ('inc-' + Date.now()),
                name: data.name || State.formatPhoneNumber(data.number),
                number: String(data.number || ''),
                direction: 'incoming',
                state: 'incoming',
                startedAt: null,
                duration: 0,
                muted: false,
                speaker: false,
                minimized: false
            };
            State.set({ visible: true, call: callObj }, 'call');
            Sound.playRingPulse();
            if (ringInterval) global.clearInterval(ringInterval);
            ringInterval = global.setInterval(function () {
                const cur = State.get().call;
                if (!cur || cur.state !== 'incoming') {
                    global.clearInterval(ringInterval);
                    ringInterval = null;
                    return;
                }
                Sound.playRingPulse();
            }, 2400);
        });

        Bridge.on('phone:callState', function (data) {
            const st = State.get();
            if (!st.call || !data) return;
            if (data.state === 'connected') {
                State.set({
                    call: Object.assign({}, st.call, { state: 'connected', startedAt: Date.now() })
                }, 'call');
                startCallTicker();
            } else if (data.state === 'ended' || data.state === 'busy') {
                stopCallTicker();
                State.set({ call: null }, 'call');
            }
        });

        Bridge.on('phone:messageReceive', function (data) {
            if (!data || !data.number || !data.message) return;
            const st = State.get();
            const list = st.messages.map(function (t) { return Object.assign({}, t, { items: t.items.slice() }); });
            let thread = list.find(function (t) { return t.number === data.number; });
            if (!thread) {
                thread = { number: data.number, name: data.name || data.number, unread: 0, items: [] };
                list.unshift(thread);
            }
            thread.items.push(data.message);
            if (st.activeApp !== 'messages') {
                thread.unread = (thread.unread || 0) + 1;
            }
            State.set({ messages: list }, 'messages');
            pushNotification({
                app: 'messages',
                title: thread.name,
                message: data.message.text
            });
        });

        Bridge.on('phone:bankUpdate', function (banking) {
            if (banking) State.set({ banking: banking }, 'banking');
        });

        Bridge.on('phone:updateStatus', function (info) {
            if (!info) return;
            const st = State.get();
            const patch = {};
            if (info.coords) {
                patch.player = Object.assign({}, st.player, { coords: info.coords });
            }
            if (info.weather) {
                patch.weather = Object.assign({}, st.weather, info.weather);
            }
            State.set(patch, 'status');
        });
    }

    // Export shared UI API for apps
    global.SDPhoneUI = {
        pushNotification: pushNotification,
        openSheet: openSheet,
        openAlert: openAlert,
        closeModal: closeModal,
        triggerScreenshot: triggerScreenshot,
        startCall: startCall,
        endActiveCall: endActiveCall,
        formatDuration: formatDuration
    };

    /* ======================================================================
       Bootstrap
       ====================================================================== */
    function boot() {
        document.body.classList.add(Bridge.isCef ? 'env-cef' : 'env-browser');
        const badge = document.getElementById('dev-mode-badge');
        if (badge) badge.textContent = Bridge.isCef ? 'SA-MP CEF' : 'Mock Mode';

        bindShellEvents();
        bindBridgeEvents();

        // Live clock ticker
        function tickClock() {
            const clk = getClockParts();
            DOM.sbTime.textContent = clk.time;
            const st = State.get();
            if (st.locked) {
                const lockTimeEl = DOM.lockScreen.querySelector('.lock-time');
                if (lockTimeEl) lockTimeEl.textContent = clk.time;
            }
        }
        tickClock();
        global.setInterval(tickClock, 15000);

        // Notify adapter/Pawn that UI is ready to receive initial state
        Bridge.emit('phone:ready');
    }

    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', boot);
    } else {
        boot();
    }
})(window);
