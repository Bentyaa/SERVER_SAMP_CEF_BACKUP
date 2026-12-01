/**
 * Reactive Lightweight State Store (Zero Dependencies)
 */
(function (global) {
    'use strict';

    const subscribers = new Set();

    let state = {
        visible: true,
        locked: true,
        activeApp: null,
        activeRouteParams: null,
        controlCenterOpen: false,
        notifCenterOpen: false,
        appSwitcherOpen: false,
        recentApps: [],
        islandExpanded: false,
        toast: null,
        modal: null,
        call: null, // { callId, name, number, direction, state: 'incoming'|'ringing'|'connected', startedAt, muted, speaker, minimized }
        timer: { running: false, remainingSec: 0, totalSec: 0 },
        nowPlaying: { playing: false, title: 'Midnight City Drive', artist: 'Los Santos FM', duration: 214, progress: 68 },
        player: { id: 0, name: 'Loading...', phoneNumber: '5550194821', carrier: 'LS Mobile 5G', simSlot: 'SIM 1', coords: { x: 1481, y: -1742, z: 13.5, zone: 'Los Santos' } },
        settings: {
            theme: 'dark',
            darkTheme: 'default',
            frameColor: 'titanium',
            shellStyle: 'classic',
            wallpaper: 'assets/images/wallpapers/wp-homescreen.jpg',
            lockWallpaper: 'assets/images/wallpapers/wp-lockscreen.jpg',
            phoneScale: 85,
            phoneAlign: 'bottom-right',
            brightness: 100,
            volume: 75,
            silent: false,
            dnd: false,
            airplane: false,
            wifi: true,
            flashlight: false,
            passcodeEnabled: false,
            passcode: '1234',
            reducedMotion: false,
            hideBalances: false,
            installedApps: ['phone', 'messages', 'bank', 'settings', 'social', 'services', 'maps', 'calculator']
        },
        citizen: { ktp: false, sim: false, bpjs: false, hunt: false, factionTag: 'Warga', adPrice: 100 },
        social: { twit: [], ad: [] },
        wallpapers: [],
        contacts: [],
        callHistory: [],
        voicemails: [],
        messages: [],
        banking: { cash: 0, accounts: [], transactions: [], invoices: [] },
        maps: { activeWaypoint: null, pois: [], friends: [] },
        photos: [],
        notes: [],
        notifications: [],
        weather: { city: 'Los Santos', temp: 27, condition: 'Clear', icon: 'sun', high: 30, low: 19, humidity: 46, wind: 14, uv: 6, hourly: [], daily: [] },
        alarms: [],
        services: [],
        loaded: false
    };

    function get() {
        return state;
    }

    function set(patch, reason) {
        state = Object.assign({}, state, patch);
        notify(reason || 'update');
    }

    function updateSettings(partial) {
        state = Object.assign({}, state, {
            settings: Object.assign({}, state.settings, partial)
        });
        if (global.SDPhoneBridge) {
            global.SDPhoneBridge.emit('phone:saveSettings', state.settings);
        }
        notify('settings');
    }

    function subscribe(fn) {
        subscribers.add(fn);
        return function unsubscribe() {
            subscribers.delete(fn);
        };
    }

    function notify(reason) {
        subscribers.forEach(function (fn) {
            try {
                fn(state, reason);
            } catch (err) {
                console.error('[SDPhoneState] Subscriber error:', err);
            }
        });
    }

    function formatPhoneNumber(raw) {
        const digits = String(raw || '').replace(/\D/g, '');
        if (digits.length === 10) {
            return '(' + digits.slice(0, 3) + ') ' + digits.slice(3, 6) + '-' + digits.slice(6);
        }
        if (digits.length === 7) {
            return digits.slice(0, 3) + '-' + digits.slice(3);
        }
        return String(raw || '');
    }

    function formatMoney(amount) {
        const n = Number(amount) || 0;
        const abs = Math.abs(n).toLocaleString('en-US', { maximumFractionDigits: 0 });
        return (n < 0 ? '-$' : '$') + abs;
    }

    function escapeHtml(str) {
        return String(str == null ? '' : str)
            .replace(/&/g, '&amp;')
            .replace(/</g, '&lt;')
            .replace(/>/g, '&gt;')
            .replace(/"/g, '&quot;')
            .replace(/'/g, '&#39;');
    }

    global.SDPhoneState = {
        get: get,
        set: set,
        updateSettings: updateSettings,
        subscribe: subscribe,
        formatPhoneNumber: formatPhoneNumber,
        formatMoney: formatMoney,
        escapeHtml: escapeHtml
    };
})(window);
