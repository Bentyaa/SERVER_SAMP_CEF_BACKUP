/**
 * Settings Application
 * Covers Profile/SIM, Connectivity, Appearance & Dark Themes, Frame Color & Shell Style,
 * Wallpapers, Display/Scale/Position/Reduced Motion, Passcode Security, and About/Reset.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let subPage = null; // null | 'appearance' | 'wallpaper' | 'display' | 'security' | 'about'

    const FRAME_COLORS = [
        { id: 'titanium', hex: '#beb6aa', name: 'Titanium' },
        { id: 'black',    hex: '#292e28', name: 'Black' },
        { id: 'graphite', hex: '#4b4d52', name: 'Graphite' },
        { id: 'silver',   hex: '#d5d8db', name: 'Silver' },
        { id: 'gold',     hex: '#ecd6aa', name: 'Gold' },
        { id: 'rosegold', hex: '#ecc4ba', name: 'Rose Gold' },
        { id: 'blue',     hex: '#3a9bc8', name: 'Blue' },
        { id: 'navy',     hex: '#18244c', name: 'Navy' },
        { id: 'forest',   hex: '#1e4e36', name: 'Forest' },
        { id: 'burgundy', hex: '#6e1828', name: 'Burgundy' },
        { id: 'purple',   hex: '#a689b7', name: 'Purple' },
        { id: 'jetblack', hex: '#0c0d10', name: 'Jet Black' }
    ];

    function render(root, st) {
        if (subPage) {
            renderSubPage(root, st);
            return;
        }

        const s = st.settings;
        const initials = (st.player.name || 'P').split(' ').map(function (p) { return p[0]; }).join('').slice(0, 2).toUpperCase();

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar"><div style="width:34px;"></div><div class="app-nav-title"></div><div style="width:34px;"></div></div>' +
                '<h1 class="app-large-title">Settings</h1>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:32px;">' +
                '<div class="ios-group" style="margin-top:8px;">' +
                    '<div class="ios-row">' +
                        '<div class="ios-avatar" style="width:54px;height:54px;font-size:20px;background:linear-gradient(135deg,#0a84ff,#5e5ce6);">' + State.escapeHtml(initials) + '</div>' +
                        '<div class="ios-row-content">' +
                            '<div class="ios-row-title" style="font-size:18px;font-weight:700;">' + State.escapeHtml(st.player.name) + '</div>' +
                            '<div class="ios-row-sub">' + State.escapeHtml(State.formatPhoneNumber(st.player.phoneNumber)) + ' · ' + State.escapeHtml(st.player.simSlot || 'SIM 1') + '</div>' +
                        '</div>' +
                    '</div>' +
                '</div>' +

                '<div class="ios-section-label">Model UI Smartphone</div>' +
                '<div class="ios-group">' +
                    '<button type="button" class="ios-row clickable" data-switch-ui="0">' +
                        '<div class="settings-icon-badge" style="background:#3a3a42;">' + Icons.APP_SVGS.settings + '</div>' +
                        '<div class="ios-row-content"><div class="ios-row-title">iPhone 14 Pro Max</div><div class="ios-row-sub">Default · Dynamic Island</div></div>' +
                        '<span class="ios-row-value">Pilih</span>' +
                    '</button>' +
                    '<button type="button" class="ios-row clickable" data-switch-ui="1">' +
                        '<div class="settings-icon-badge" style="background:#0a84ff;">' + Icons.APP_SVGS.settings + '</div>' +
                        '<div class="ios-row-content"><div class="ios-row-title">Sky Series</div><div class="ios-row-sub">Glass Modern · 16 Frame</div></div>' +
                        '<span class="ios-row-value">Pilih</span>' +
                    '</button>' +
                    '<button type="button" class="ios-row clickable" data-switch-ui="2">' +
                        '<div class="settings-icon-badge" style="background:#34c759;">' + Icons.APP_SVGS.settings + '</div>' +
                        '<div class="ios-row-content"><div class="ios-row-title">Y-Series Titanium</div><div class="ios-row-sub">Pro Titanium · Multi-Theme</div></div>' +
                        '<span class="ios-row-value" style="color:#34c759;font-weight:700;">Aktif</span>' +
                    '</button>' +
                '</div>' +

                '<div class="ios-section-label">Connectivity</div>' +
                '<div class="ios-group">' +
                    renderToggleRow('airplane', 'Airplane Mode', '#ff9f0a', Icons.UI.airplane, s.airplane) +
                    renderToggleRow('wifi', 'Wi-Fi', '#0a84ff', Icons.UI.wifi, s.wifi) +
                    renderToggleRow('dnd', 'Do Not Disturb', '#5e5ce6', Icons.UI.moon, s.dnd) +
                    renderToggleRow('silent', 'Silent Mode', '#ff3b30', Icons.UI.bell, s.silent) +
                '</div>' +

                '<div class="ios-section-label">Personalization</div>' +
                '<div class="ios-group">' +
                    renderNavRow('appearance', 'Appearance & Frame', s.theme === 'dark' ? 'Dark · ' + s.frameColor : 'Light · ' + s.frameColor, '#5e5ce6', Icons.UI.sun) +
                    renderNavRow('wallpaper', 'Wallpaper', 'Home & Lock', '#32ade6', Icons.APP_SVGS.photos) +
                    renderNavRow('display', 'Display & Scaling', s.phoneScale + '% · ' + s.phoneAlign, '#0a84ff', Icons.UI.eye) +
                '</div>' +

                '<div class="ios-section-label">System</div>' +
                '<div class="ios-group">' +
                    renderNavRow('security', 'Passcode & Privacy', s.passcodeEnabled ? 'On' : 'Off', '#34c759', Icons.UI.lock) +
                    renderNavRow('about', 'About Device', Bridge.isCef ? 'SA-MP CEF' : 'Mock Dev', '#8e8e93', Icons.APP_SVGS.settings) +
                '</div>' +
            '</div>';

        root.querySelectorAll('[data-switch-ui]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const targetUi = Number(btn.getAttribute('data-switch-ui')) || 0;
                if (targetUi === 2) return;
                Sound.playTap();
                Bridge.emit('phone:switch_ui', targetUi);
            });
        });

        root.querySelectorAll('[data-set-toggle]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const k = btn.getAttribute('data-set-toggle');
                Sound.playTap();
                const patch = {};
                patch[k] = !State.get().settings[k];
                State.updateSettings(patch);
            });
        });

        root.querySelectorAll('[data-set-sub]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                subPage = btn.getAttribute('data-set-sub');
                render(root, State.get());
            });
        });
    }

    function renderToggleRow(key, label, color, iconSvg, value) {
        return (
            '<div class="ios-row">' +
                '<div class="settings-icon-badge" style="background:' + color + ';">' + iconSvg + '</div>' +
                '<div class="ios-row-content"><div class="ios-row-title">' + label + '</div></div>' +
                '<button type="button" class="ios-switch ' + (value ? 'on' : '') + '" data-set-toggle="' + key + '" aria-label="' + label + '"></button>' +
            '</div>'
        );
    }

    function renderNavRow(sub, label, val, color, iconSvg) {
        return (
            '<button type="button" class="ios-row clickable" data-set-sub="' + sub + '">' +
                '<div class="settings-icon-badge" style="background:' + color + ';">' + iconSvg + '</div>' +
                '<div class="ios-row-content"><div class="ios-row-title">' + label + '</div></div>' +
                '<span class="ios-row-value" style="text-transform:capitalize;">' + State.escapeHtml(val) + '</span>' +
                '<span class="ios-chevron">' + Icons.UI.chevron + '</span>' +
            '</button>'
        );
    }

    function renderSubPage(root, st) {
        const s = st.settings;
        const titles = {
            appearance: 'Appearance & Frame',
            wallpaper: 'Wallpaper',
            display: 'Display & Scaling',
            security: 'Passcode & Privacy',
            about: 'About Device'
        };

        let body = '';

        if (subPage === 'appearance') {
            body =
                '<div class="ios-section-label">Theme Mode</div>' +
                '<div class="ios-group" style="padding:12px;">' +
                    '<div class="ios-segmented">' +
                        '<button type="button" data-theme-mode="light" class="' + (s.theme === 'light' ? 'active' : '') + '">Light</button>' +
                        '<button type="button" data-theme-mode="dark" class="' + (s.theme === 'dark' ? 'active' : '') + '">Dark</button>' +
                    '</div>' +
                '</div>' +
                '<div class="ios-section-label">Dark Theme Accent</div>' +
                '<div class="ios-group" style="padding:12px;display:flex;flex-wrap:wrap;gap:8px;">' +
                    ['default', 'black', 'midnight', 'ocean', 'slate', 'plum'].map(function (dt) {
                        const active = (s.darkTheme || 'default') === dt;
                        return '<button type="button" data-dark-preset="' + dt + '" style="padding:7px 12px;border-radius:10px;font-size:13px;font-weight:600;text-transform:capitalize;background:' + (active ? 'rgb(var(--ios-blue))' : 'rgb(var(--elevated))') + ';color:' + (active ? '#fff' : 'rgb(var(--label))') + ';">' + dt + '</button>';
                    }).join('') +
                '</div>' +
                '<div class="ios-section-label">Shell Style</div>' +
                '<div class="ios-group" style="padding:12px;">' +
                    '<div class="ios-segmented">' +
                        '<button type="button" data-shell-style="classic" class="' + (s.shellStyle !== 'slate' ? 'active' : '') + '">Classic (14 Pro Max)</button>' +
                        '<button type="button" data-shell-style="slate" class="' + (s.shellStyle === 'slate' ? 'active' : '') + '">Slate (Punch-Hole)</button>' +
                    '</div>' +
                '</div>' +
                '<div class="ios-section-label">Frame Color (' + State.escapeHtml(s.frameColor) + ')</div>' +
                '<div class="ios-group"><div class="swatch-grid">' +
                    FRAME_COLORS.map(function (fc) {
                        return '<button type="button" class="swatch-btn ' + (s.frameColor === fc.id ? 'active' : '') + '" data-frame-col="' + fc.id + '" title="' + fc.name + '" style="background:' + fc.hex + ';"></button>';
                    }).join('') +
                '</div></div>';
        } else if (subPage === 'wallpaper') {
            body =
                '<div class="ios-section-label">Choose Wallpaper</div>' +
                '<div class="ios-group"><div class="wallpaper-grid">' +
                    (st.wallpapers || []).map(function (wp) {
                        const isCur = s.wallpaper === wp.url;
                        return '<button type="button" class="wallpaper-card ' + (isCur ? 'active' : '') + '" data-wp-url="' + State.escapeHtml(wp.url) + '" style="background-image:url(\'' + State.escapeHtml(wp.url) + '\');"><span>' + State.escapeHtml(wp.name) + '</span></button>';
                    }).join('') +
                '</div></div>';
        } else if (subPage === 'display') {
            body =
                '<div class="ios-section-label">Phone Scale (' + s.phoneScale + '%)</div>' +
                '<div class="ios-group" style="padding:14px 16px;">' +
                    '<input type="range" id="set-scale" min="50" max="100" value="' + s.phoneScale + '" style="width:100%;accent-color:rgb(var(--ios-blue));" />' +
                '</div>' +
                '<div class="ios-section-label">Screen Brightness (' + s.brightness + '%)</div>' +
                '<div class="ios-group" style="padding:14px 16px;">' +
                    '<input type="range" id="set-bright" min="40" max="100" value="' + s.brightness + '" style="width:100%;accent-color:rgb(var(--ios-blue));" />' +
                '</div>' +
                '<div class="ios-section-label">Screen Alignment</div>' +
                '<div class="ios-group" style="padding:12px;">' +
                    '<div class="ios-segmented">' +
                        [['bottom-left', 'Left'], ['bottom-center', 'Center'], ['bottom-right', 'Right']].map(function (al) {
                            return '<button type="button" data-align="' + al[0] + '" class="' + (s.phoneAlign === al[0] ? 'active' : '') + '">' + al[1] + '</button>';
                        }).join('') +
                    '</div>' +
                '</div>' +
                '<div class="ios-section-label">CEF Performance</div>' +
                '<div class="ios-group">' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Reduced Motion</div><div class="ios-row-sub">Minimizes animations for low-end PCs</div></div>' +
                        '<button type="button" class="ios-switch ' + (s.reducedMotion ? 'on' : '') + '" id="set-motion"></button>' +
                    '</div>' +
                '</div>';
        } else if (subPage === 'security') {
            body =
                '<div class="ios-group" style="margin-top:10px;">' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Passcode Lock</div><div class="ios-row-sub">Require 4-digit PIN on unlock</div></div>' +
                        '<button type="button" class="ios-switch ' + (s.passcodeEnabled ? 'on' : '') + '" id="set-pin-toggle"></button>' +
                    '</div>' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Hide Bank Balances</div><div class="ios-row-sub">Mask Wallet figures for streamers</div></div>' +
                        '<button type="button" class="ios-switch ' + (s.hideBalances ? 'on' : '') + '" id="set-hide-bal"></button>' +
                    '</div>' +
                '</div>' +
                '<div class="ios-group" style="padding:14px 16px;">' +
                    '<div class="ios-field" style="margin-bottom:10px;"><label>4-Digit Passcode</label><input type="text" maxlength="4" id="set-pin-val" class="ios-input tabular-nums" value="' + State.escapeHtml(s.passcode || '1234') + '" /></div>' +
                    '<button type="button" class="ios-btn primary" id="set-pin-save">Update Passcode</button>' +
                '</div>';
        } else if (subPage === 'about') {
            body =
                '<div class="ios-group" style="margin-top:10px;">' +
                    '<div class="ios-row"><div class="ios-row-content"><div class="ios-row-title">Model</div></div><span class="ios-row-value">SD-Series 14 Pro Max</span></div>' +
                    '<div class="ios-row"><div class="ios-row-content"><div class="ios-row-title">Runtime Bridge</div></div><span class="ios-row-value">' + (Bridge.isCef ? 'open.mp omp-cef' : 'Browser Mock Adapter') + '</span></div>' +
                    '<div class="ios-row"><div class="ios-row-content"><div class="ios-row-title">Phone Number</div></div><span class="ios-row-value tabular-nums">' + State.escapeHtml(State.formatPhoneNumber(st.player.phoneNumber)) + '</span></div>' +
                    '<div class="ios-row"><div class="ios-row-content"><div class="ios-row-title">Carrier</div></div><span class="ios-row-value">' + State.escapeHtml(st.player.carrier) + '</span></div>' +
                '</div>' +
                '<div style="padding:6px 16px;">' +
                    '<button type="button" class="ios-btn danger" id="set-reset-all">Reset Local Mock Data</button>' +
                '</div>';
        }

        root.innerHTML =
            '<div class="app-header translucent">' +
                '<div class="app-topbar">' +
                    '<button type="button" class="ios-link-btn" id="set-back">' + Icons.UI.back + '<span>Settings</span></button>' +
                    '<div class="app-nav-title">' + titles[subPage] + '</div>' +
                    '<div style="width:68px;"></div>' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll anim-push" style="flex:1;padding-bottom:32px;">' + body + '</div>';

        root.querySelector('#set-back').addEventListener('click', function () {
            subPage = null;
            render(root, State.get());
        });

        root.querySelectorAll('[data-theme-mode]').forEach(function (b) {
            b.addEventListener('click', function () { State.updateSettings({ theme: b.getAttribute('data-theme-mode') }); });
        });
        root.querySelectorAll('[data-dark-preset]').forEach(function (b) {
            b.addEventListener('click', function () { State.updateSettings({ theme: 'dark', darkTheme: b.getAttribute('data-dark-preset') }); });
        });
        root.querySelectorAll('[data-shell-style]').forEach(function (b) {
            b.addEventListener('click', function () { State.updateSettings({ shellStyle: b.getAttribute('data-shell-style') }); });
        });
        root.querySelectorAll('[data-frame-col]').forEach(function (b) {
            b.addEventListener('click', function () { State.updateSettings({ frameColor: b.getAttribute('data-frame-col') }); });
        });
        root.querySelectorAll('[data-wp-url]').forEach(function (b) {
            b.addEventListener('click', function () {
                const url = b.getAttribute('data-wp-url');
                State.updateSettings({ wallpaper: url, lockWallpaper: url });
                global.SDPhoneUI.pushNotification({ app: 'settings', title: 'Wallpaper Updated', message: 'Applied to Home & Lock Screen.' }, false);
            });
        });

        const scaleEl = root.querySelector('#set-scale');
        if (scaleEl) scaleEl.addEventListener('input', function () { State.updateSettings({ phoneScale: Number(scaleEl.value) }); });
        const brightEl = root.querySelector('#set-bright');
        if (brightEl) brightEl.addEventListener('input', function () { State.updateSettings({ brightness: Number(brightEl.value) }); });
        root.querySelectorAll('[data-align]').forEach(function (b) {
            b.addEventListener('click', function () { State.updateSettings({ phoneAlign: b.getAttribute('data-align') }); });
        });
        const motEl = root.querySelector('#set-motion');
        if (motEl) motEl.addEventListener('click', function () { State.updateSettings({ reducedMotion: !s.reducedMotion }); });

        const pinTog = root.querySelector('#set-pin-toggle');
        if (pinTog) pinTog.addEventListener('click', function () { State.updateSettings({ passcodeEnabled: !s.passcodeEnabled }); });
        const hideBal = root.querySelector('#set-hide-bal');
        if (hideBal) hideBal.addEventListener('click', function () { State.updateSettings({ hideBalances: !s.hideBalances }); });
        const pinSave = root.querySelector('#set-pin-save');
        if (pinSave) {
            pinSave.addEventListener('click', function () {
                const val = root.querySelector('#set-pin-val').value.replace(/\D/g, '');
                if (val.length !== 4) {
                    global.SDPhoneUI.openAlert('Invalid PIN', 'Passcode must be exactly 4 numeric digits.');
                    return;
                }
                State.updateSettings({ passcode: val, passcodeEnabled: true });
                global.SDPhoneUI.openAlert('Passcode Saved', 'Your 4-digit passcode has been updated.');
            });
        }

        const resetBtn = root.querySelector('#set-reset-all');
        if (resetBtn) {
            resetBtn.addEventListener('click', function () {
                global.SDPhoneUI.openAlert('Reset All Mock Data?', 'Restores default contacts, messages, bank balance, and settings.', [
                    { label: 'Cancel' },
                    {
                        label: 'Reset',
                        danger: true,
                        onClick: function () {
                            Bridge.request('phone:resetData', {}).then(function () {
                                global.location.reload();
                            });
                        }
                    }
                ]);
            });
        }
    }

    Router.registerApp({ id: 'settings', render: render });
})(window);
