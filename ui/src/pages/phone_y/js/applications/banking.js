/**
 * M-Banking, Garasi, Ojek & GoPay, Airdrop, Kontak+ — Native Y-Series Titanium Apps
 * Menggunakan skin native `y` dari shared `phone-p2c.js` (selaras Dark/Light mode Y-Series).
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Router = global.SDPhoneRouter;

    function isYLight() {
        const st = State && typeof State.get === 'function' ? State.get() : null;
        return Boolean(st && st.settings && st.settings.theme === 'light');
    }

    function registerNativeP2CApp(appId, p2cKey, title) {
        Router.registerApp({
            id: appId,
            render: function (root) {
                if (!global.KotaPhoneP2C || typeof global.KotaPhoneP2C.renderNativeApp !== 'function') {
                    const box = document.createElement('div');
                    box.className = 'ios-empty-state';
                    box.textContent = title + ' tidak tersedia.';
                    root.appendChild(box);
                    return;
                }
                global.KotaPhoneP2C.renderNativeApp(root, p2cKey, {
                    theme: 'y',
                    title: title,
                    getIsLight: isYLight,
                    onBack: function () {
                        Router.goHome();
                    }
                });
            }
        });
    }

    registerNativeP2CApp('bank', 'bank', 'M-Banking');
    registerNativeP2CApp('garage', 'garage', 'Garasi');
    registerNativeP2CApp('ride', 'ride', 'Ojek & GoPay');
    registerNativeP2CApp('airdrop', 'airdrop', 'Airdrop');
    registerNativeP2CApp('contacts_plus', 'contacts', 'Kontak+');

    if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.mountAirdropHost === 'function') {
        global.KotaPhoneP2C.mountAirdropHost('y', isYLight);
    }
})(window);
