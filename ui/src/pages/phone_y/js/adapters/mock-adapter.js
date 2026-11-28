/**
 * Mock Development Adapter
 *
 * Used automatically when running outside SA-MP CEF (regular Chromium/browser).
 * Loads initial fixtures from `data/mock-data.json`, persists changes locally
 * via `localStorage`, and simulates realistic server RPC responses, SMS replies,
 * incoming calls, and notifications.
 */
(function (global) {
    'use strict';

    const STORAGE_KEY = 'sd_phone_samp_mock_v1';

    function clone(obj) {
        return JSON.parse(JSON.stringify(obj));
    }

    function nowTimeStr() {
        const d = new Date();
        return String(d.getHours()).padStart(2, '0') + ':' + String(d.getMinutes()).padStart(2, '0');
    }

    function createMockAdapter() {
        const listeners = new Map();
        let db = null;
        let readyPromise = null;

        function dispatch(eventName, payload) {
            const set = listeners.get(eventName);
            if (!set) return;
            set.forEach(function (fn) {
                try {
                    fn(payload);
                } catch (err) {
                    console.error('[MockAdapter] Listener error for', eventName, err);
                }
            });
        }

        function saveDb() {
            if (!db) return;
            try {
                global.localStorage.setItem(STORAGE_KEY, JSON.stringify(db));
            } catch (_err) {
                // Storage quota or private mode; ignore gracefully
            }
        }

        function loadDb() {
            if (readyPromise) return readyPromise;
            readyPromise = fetch('data/mock-data.json')
                .then(function (res) {
                    if (!res.ok) throw new Error('Failed to load mock-data.json (' + res.status + ')');
                    return res.json();
                })
                .then(function (fixture) {
                    let stored = null;
                    try {
                        const raw = global.localStorage.getItem(STORAGE_KEY);
                        if (raw) stored = JSON.parse(raw);
                    } catch (_e) {
                        stored = null;
                    }
                    db = stored ? Object.assign({}, fixture, stored) : fixture;
                    // Ensure required nested keys always exist
                    db.settings = Object.assign({}, fixture.settings, db.settings || {});
                    db.wallpapers = fixture.wallpapers;
                    return db;
                })
                .catch(function (err) {
                    console.warn('[MockAdapter] Fetch fallback used:', err.message);
                    db = getEmergencyFallbackData();
                    return db;
                });
            return readyPromise;
        }

        function on(eventName, callback) {
            let set = listeners.get(eventName);
            if (!set) {
                set = new Set();
                listeners.set(eventName, set);
            }
            set.add(callback);
            return function unsubscribe() {
                set.delete(callback);
            };
        }

        function emit(eventName, payload) {
            if (eventName === 'phone:ready') {
                loadDb().then(function (data) {
                    dispatch('phone:init', clone(data));
                    dispatch('phone:setVisible', true);
                });
                return true;
            }

            if (eventName === 'phone:saveSettings' && db && payload) {
                db.settings = Object.assign({}, db.settings, payload);
                saveDb();
                return true;
            }

            if (eventName === 'phone:setWaypoint' && db && payload) {
                db.maps.activeWaypoint = payload;
                saveDb();
                return true;
            }

            if (eventName === 'phone:clearWaypoint' && db) {
                db.maps.activeWaypoint = null;
                saveDb();
                return true;
            }

            if (eventName === 'phone:close') {
                dispatch('phone:setVisible', false);
                return true;
            }

            return true;
        }

        function request(action, payload) {
            const eventName = action.indexOf(':') === -1 ? ('phone:' + action) : action;
            return loadDb().then(function () {
                return new Promise(function (resolve) {
                    // Slight realistic delay so loading states can be observed & verified
                    global.setTimeout(function () {
                        resolve(handleRpc(eventName, payload || {}));
                    }, 120);
                });
            });
        }

        function handleRpc(eventName, data) {
            switch (eventName) {
                case 'phone:contactSave': {
                    const name = String(data.name || '').trim();
                    const number = String(data.number || '').replace(/\D/g, '');
                    if (!name || number.length < 3) {
                        return { ok: false, error: 'Name and a valid phone number (min 3 digits) are required.' };
                    }
                    const palette = ['#34c759', '#0a84ff', '#ff375f', '#ff9f0a', '#bf5af2', '#5ac8fa'];
                    if (data.id) {
                        const existing = db.contacts.find(function (c) { return c.id === data.id; });
                        if (existing) {
                            existing.name = name;
                            existing.number = number;
                            existing.note = String(data.note || '').trim();
                            existing.favorite = Boolean(data.favorite);
                            saveDb();
                            return { ok: true, contact: clone(existing) };
                        }
                    }
                    const contact = {
                        id: 'c-' + Date.now(),
                        name: name,
                        number: number,
                        note: String(data.note || '').trim(),
                        favorite: Boolean(data.favorite),
                        color: palette[db.contacts.length % palette.length]
                    };
                    db.contacts.push(contact);
                    saveDb();
                    return { ok: true, contact: clone(contact) };
                }

                case 'phone:contactDelete': {
                    db.contacts = db.contacts.filter(function (c) { return c.id !== data.id; });
                    saveDb();
                    return { ok: true };
                }

                case 'phone:callStart': {
                    const num = String(data.number || '').replace(/\D/g, '');
                    if (!num) return { ok: false, error: 'Invalid phone number.' };
                    const callId = 'call-' + Date.now();
                    const matched = db.contacts.find(function (c) { return c.number === num; });
                    const displayName = data.name || (matched ? matched.name : num);

                    db.callHistory.unshift({
                        id: callId,
                        name: displayName,
                        number: num,
                        direction: 'outgoing',
                        missed: false,
                        duration: 0,
                        time: 'Just now'
                    });
                    saveDb();

                    // Auto-connect simulated call after 1.6s
                    global.setTimeout(function () {
                        dispatch('phone:callState', { callId: callId, state: 'connected' });
                    }, 1600);

                    return { ok: true, callId: callId, name: displayName, number: num, state: 'ringing' };
                }

                case 'phone:callAnswer': {
                    dispatch('phone:callState', { callId: data.callId, state: 'connected' });
                    return { ok: true };
                }

                case 'phone:callEnd': {
                    if (data.callId && typeof data.duration === 'number') {
                        const rec = db.callHistory.find(function (r) { return r.id === data.callId; });
                        if (rec) rec.duration = data.duration;
                        saveDb();
                    }
                    dispatch('phone:callState', { callId: data.callId, state: 'ended' });
                    return { ok: true };
                }

                case 'phone:messageSend': {
                    const num = String(data.number || '').replace(/\D/g, '');
                    const text = String(data.text || '').trim();
                    if (!num || !text) {
                        return { ok: false, error: 'Recipient and message cannot be empty.' };
                    }
                    let thread = db.messages.find(function (t) { return t.number === num; });
                    if (!thread) {
                        const matched = db.contacts.find(function (c) { return c.number === num; });
                        thread = {
                            number: num,
                            name: matched ? matched.name : (data.name || num),
                            unread: 0,
                            items: []
                        };
                        db.messages.unshift(thread);
                    }
                    const msg = {
                        id: 'm-' + Date.now(),
                        fromMe: true,
                        type: data.type || 'text',
                        text: text,
                        meta: data.meta || null,
                        time: nowTimeStr()
                    };
                    thread.items.push(msg);
                    saveDb();

                    // Simulate realistic reply in mock mode after 1.8s
                    global.setTimeout(function () {
                        const replies = [
                            'Copy that, see you in a few!',
                            'Got it! Let me know when you get here.',
                            'Sounds solid. Heading over now.',
                            'Roger that, I am near Pershing Square.'
                        ];
                        const replyText = data.type === 'location'
                            ? 'Got your GPS pin, setting my waypoint now!'
                            : data.type === 'money'
                                ? 'Received! Thanks for sending that over.'
                                : replies[Math.floor(Math.random() * replies.length)];
                        const incoming = {
                            id: 'm-' + Date.now(),
                            fromMe: false,
                            type: 'text',
                            text: replyText,
                            meta: null,
                            time: nowTimeStr()
                        };
                        thread.items.push(incoming);
                        saveDb();
                        dispatch('phone:messageReceive', {
                            number: thread.number,
                            name: thread.name,
                            message: incoming
                        });
                    }, 1800);

                    return { ok: true, message: clone(msg), thread: clone(thread) };
                }

                case 'phone:messageDeleteThread': {
                    db.messages = db.messages.filter(function (t) { return t.number !== data.number; });
                    saveDb();
                    return { ok: true };
                }

                case 'phone:bankTransfer': {
                    const amount = Number(data.amount);
                    const target = String(data.targetAccount || '').trim();
                    const note = String(data.note || 'Bank Transfer').trim();
                    const accId = data.accountId || db.banking.accounts[0].id;
                    const account = db.banking.accounts.find(function (a) { return a.id === accId; }) || db.banking.accounts[0];

                    if (!target || target.length < 3) {
                        return { ok: false, error: 'Enter a valid recipient IBAN or Player ID.' };
                    }
                    if (!Number.isFinite(amount) || amount <= 0) {
                        return { ok: false, error: 'Enter an amount greater than $0.' };
                    }
                    if (amount > account.balance) {
                        return { ok: false, error: 'Insufficient funds in ' + account.label + '.' };
                    }

                    account.balance -= amount;
                    const tx = {
                        id: 'tx-' + Date.now(),
                        title: 'Transfer to ' + target + (note ? ' Â· ' + note : ''),
                        category: 'transfer',
                        amount: -amount,
                        date: 'Today, ' + nowTimeStr(),
                        account: account.id
                    };
                    db.banking.transactions.unshift(tx);
                    saveDb();
                    return { ok: true, banking: clone(db.banking), transaction: clone(tx) };
                }

                case 'phone:bankPayInvoice': {
                    const inv = db.banking.invoices.find(function (i) { return i.id === data.invoiceId; });
                    if (!inv || inv.paid) return { ok: false, error: 'Invoice already paid or not found.' };
                    const checking = db.banking.accounts[0];
                    if (inv.amount > checking.balance) {
                        return { ok: false, error: 'Insufficient balance in Checking account.' };
                    }
                    checking.balance -= inv.amount;
                    inv.paid = true;
                    const tx = {
                        id: 'tx-' + Date.now(),
                        title: inv.sender + ' Â· ' + inv.reason,
                        category: 'bills',
                        amount: -inv.amount,
                        date: 'Today, ' + nowTimeStr(),
                        account: checking.id
                    };
                    db.banking.transactions.unshift(tx);
                    saveDb();
                    return { ok: true, banking: clone(db.banking), transaction: clone(tx) };
                }

                case 'phone:photoSave': {
                    const photo = {
                        id: 'ph-' + Date.now(),
                        title: data.title || 'Captured Photo',
                        location: (db.player && db.player.coords && db.player.coords.zone) || 'Los Santos',
                        date: 'Today, ' + nowTimeStr(),
                        favorite: false,
                        album: 'Camera Roll',
                        url: data.url
                    };
                    db.photos.unshift(photo);
                    saveDb();
                    return { ok: true, photo: clone(photo) };
                }

                case 'phone:photoDelete': {
                    db.photos = db.photos.filter(function (p) { return p.id !== data.id; });
                    saveDb();
                    return { ok: true };
                }

                case 'phone:photoFavorite': {
                    const ph = db.photos.find(function (p) { return p.id === data.id; });
                    if (ph) ph.favorite = !ph.favorite;
                    saveDb();
                    return { ok: true, photo: ph ? clone(ph) : null };
                }

                case 'phone:noteSave': {
                    const title = String(data.title || '').trim() || 'Untitled Note';
                    const body = String(data.body || '');
                    if (data.id) {
                        const existing = db.notes.find(function (n) { return n.id === data.id; });
                        if (existing) {
                            existing.title = title;
                            existing.body = body;
                            existing.pinned = Boolean(data.pinned);
                            existing.updatedAt = 'Today, ' + nowTimeStr();
                            saveDb();
                            return { ok: true, note: clone(existing) };
                        }
                    }
                    const note = {
                        id: 'n-' + Date.now(),
                        title: title,
                        body: body,
                        pinned: Boolean(data.pinned),
                        updatedAt: 'Today, ' + nowTimeStr()
                    };
                    db.notes.unshift(note);
                    saveDb();
                    return { ok: true, note: clone(note) };
                }

                case 'phone:noteDelete': {
                    db.notes = db.notes.filter(function (n) { return n.id !== data.id; });
                    saveDb();
                    return { ok: true };
                }

                case 'phone:serviceDispatch': {
                    if (!data.message || String(data.message).trim().length < 4) {
                        return { ok: false, error: 'Please describe your location or situation (min 4 chars).' };
                    }
                    global.setTimeout(function () {
                        dispatch('phone:notify', {
                            id: 'nt-' + Date.now(),
                            app: 'services',
                            title: data.serviceName || 'City Dispatch',
                            message: 'Unit acknowledged your dispatch at ' + (db.player.coords.zone || 'Los Santos') + '.',
                            time: 'Just now'
                        });
                    }, 1200);
                    return { ok: true };
                }

                case 'phone:resetData': {
                    try {
                        global.localStorage.removeItem(STORAGE_KEY);
                    } catch (_e) {}
                    readyPromise = null;
                    db = null;
                    return { ok: true };
                }

                default:
                    return { ok: true };
            }
        }

        function getEmergencyFallbackData() {
            return {
                player: { id: 0, name: 'Player', phoneNumber: '5550100001', carrier: 'LS Mobile 5G', simSlot: 'SIM 1', coords: { x: 1481, y: -1742, z: 13.5, zone: 'Los Santos' } },
                settings: { theme: 'dark', darkTheme: 'default', frameColor: 'titanium', shellStyle: 'classic', wallpaper: 'assets/images/wallpapers/wp-homescreen.jpg', lockWallpaper: 'assets/images/wallpapers/wp-lockscreen.jpg', phoneScale: 85, phoneAlign: 'bottom-right', brightness: 100, volume: 75, silent: false, dnd: false, airplane: false, wifi: true, flashlight: false, passcodeEnabled: false, passcode: '1234', reducedMotion: false, hideBalances: false, installedApps: ['phone', 'messages', 'camera', 'photos', 'bank', 'maps', 'settings', 'notes', 'calculator', 'weather', 'clock', 'services', 'appstore'] },
                wallpapers: [{ id: 'wp-homescreen', name: 'iOS Aurora', url: 'assets/images/wallpapers/wp-homescreen.jpg' }],
                contacts: [], callHistory: [], voicemails: [], messages: [],
                banking: { cash: 0, accounts: [{ id: 'maze-checking', label: 'Maze Bank Â· Checking', iban: 'LS-0000-0001', last4: '0001', balance: 5000, holder: 'PLAYER', style: 'titanium' }], transactions: [], invoices: [] },
                maps: { activeWaypoint: null, pois: [], friends: [] },
                photos: [], notes: [], notifications: [],
                weather: { city: 'Los Santos', temp: 26, condition: 'Clear', icon: 'sun', high: 29, low: 19, humidity: 50, wind: 10, uv: 5, hourly: [], daily: [] },
                alarms: [], services: []
            };
        }

        // Expose dev simulator helpers for testing in browser
        global.SDPhoneDev = {
            pushNotification: function (app, title, message) {
                dispatch('phone:notify', {
                    id: 'nt-' + Date.now(),
                    app: app || 'messages',
                    title: title || 'Los Santos Alert',
                    message: message || 'Test notification triggered from Dev Console.',
                    time: 'Just now'
                });
            },
            simulateIncomingCall: function (name, number) {
                dispatch('phone:incomingCall', {
                    callId: 'inc-' + Date.now(),
                    name: name || 'Elena Vance',
                    number: number || '5550142930'
                });
            },
            toggleVisible: function (vis) {
                dispatch('phone:setVisible', typeof vis === 'boolean' ? vis : true);
            },
            resetMockStorage: function () {
                global.localStorage.removeItem(STORAGE_KEY);
                global.location.reload();
            }
        };

        return {
            mode: 'mock',
            isAvailable: function () { return true; },
            on: on,
            emit: emit,
            request: request
        };
    }

    global.SDPhoneMockAdapter = {
        create: createMockAdapter
    };
})(window);
