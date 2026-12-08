/**
 * Kota Impian Roleplay — SA-MP / open.mp CEF Adapter (Y-Series Titanium UI)
 * Menghubungkan Y-Series Titanium ke backend MariaDB `lifestyle_phone.inc` via `window.cef`.
 */
(function (global) {
    'use strict';

    const WALLPAPERS_JPG = [
        { id: 'home', name: 'Default', url: 'assets/images/wallpapers/wp-homescreen.jpg' },
        { id: 'lock', name: 'Lock', url: 'assets/images/wallpapers/wp-lockscreen.jpg' },
        { id: 'aurora', name: 'Aurora', url: 'assets/images/wallpapers/wp-aurora.jpg' },
        { id: 'dusk', name: 'Dusk', url: 'assets/images/wallpapers/wp-dusk.jpg' },
        { id: 'frost', name: 'Frost', url: 'assets/images/wallpapers/wp-frost.jpg' },
        { id: 'midnight', name: 'Midnight', url: 'assets/images/wallpapers/wp-midnight.jpg' },
        { id: 'nebula', name: 'Nebula', url: 'assets/images/wallpapers/wp-nebula.jpg' },
        { id: 'ocean', name: 'Ocean', url: 'assets/images/wallpapers/wp-ocean.jpg' },
        { id: 'prism', name: 'Prism', url: 'assets/images/wallpapers/wp-prism.jpg' },
        { id: 'silk', name: 'Silk', url: 'assets/images/wallpapers/wp-silk.jpg' },
        { id: 'sunset', name: 'Sunset', url: 'assets/images/wallpapers/wp-sunset.jpg' },
        { id: 'velvet', name: 'Velvet', url: 'assets/images/wallpapers/wp-velvet.jpg' }
    ];

    const KOTA_POIS = [
        { id: '1', code: 1, name: 'Bandara Internasional LS', category: 'Transportasi', x: 1698, y: -2329, color: '#38bdf8' },
        { id: '2', code: 2, name: 'Balai Kota & Disnaker', category: 'Pemerintah', x: 1481, y: -1772, color: '#f5c842' },
        { id: '3', code: 3, name: 'Showroom Kendaraan Kota', category: 'Dealer', x: 381, y: -1323, color: '#30d158' },
        { id: '4', code: 4, name: 'Kantor Polda SAPD', category: 'Kepolisian', x: 1554, y: -1675, color: '#0a84ff' },
        { id: '5', code: 5, name: 'Rumah Sakit EMS', category: 'Medis', x: 1172, y: -1323, color: '#ff453a' },
        { id: '6', code: 6, name: 'Bengkel Kota', category: 'Mekanik', x: 1041, y: -1026, color: '#ff9f0a' },
        { id: '7', code: 7, name: 'Toko Baju Bandara LS', category: 'Fashion', x: 1741, y: -2489, color: '#bf5af2' },
        { id: '8', code: 8, name: 'Toko Baju Commerce Kota', category: 'Fashion', x: 1293, y: -1874, color: '#bf5af2' }
    ];

    function safeJsonParse(raw) {
        if (typeof raw !== 'string') return raw;
        try { return JSON.parse(raw); } catch (_err) { return raw; }
    }

    function createCefAdapter() {
        const listeners = new Map();
        let attached = false;
        let lastServerState = null;

        function hasNativeCef() {
            return typeof global.cef !== 'undefined' &&
                typeof global.cef.on === 'function' &&
                typeof global.cef.emit === 'function';
        }

        function dispatchLocal(eventName, payload) {
            const set = listeners.get(eventName);
            if (!set) return;
            set.forEach(function (cb) {
                try { cb(payload); } catch (err) { console.error('[YCefAdapter] Listener error:', eventName, err); }
            });
        }

        function attachNativeListeners() {
            if (attached || !hasNativeCef()) return;
            attached = true;

            global.cef.on('phone:state', function (rawJson) {
                const st = safeJsonParse(rawJson);
                if (!st || typeof st !== 'object') return;
                lastServerState = st;

                if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.onServerState === 'function') {
                    global.KotaPhoneP2C.onServerState(st);
                }

                const contacts = Array.isArray(st.contacts) ? st.contacts.map(function (c, i) {
                    return {
                        id: 'c-' + i,
                        name: c.name || c.number,
                        number: String(c.number || ''),
                        favorite: i < 2,
                        notes: c.online ? 'Online di Kota' : 'Offline'
                    };
                }) : [];

                const accNum = String(st.bankAcc || '10000000');
                const last4 = accNum.length >= 4 ? accNum.slice(-4) : accNum;

                dispatchLocal('phone:init', {
                    visible: true,
                    locked: false,
                    player: {
                        id: 0,
                        name: st.name || 'Warga Kota Impian',
                        phoneNumber: String(st.phone || '555-0000'),
                        carrier: 'Kota Impian 5G',
                        simSlot: st.factionTag || 'Warga',
                        uiStyle: typeof st.uiStyle === 'number' ? st.uiStyle : 2,
                        coords: { x: 1481, y: -1772, z: 18.7, zone: 'Kota Impian' }
                    },
                    citizen: {
                        ktp: Boolean(st.ktp),
                        sim: Boolean(st.sim),
                        bpjs: Boolean(st.bpjs),
                        hunt: Boolean(st.hunt),
                        factionTag: st.factionTag || 'Warga',
                        adPrice: Number(st.adPrice) || 100
                    },
                    wallpapers: WALLPAPERS_JPG,
                    contacts: contacts,
                    banking: {
                        cash: Number(st.cash) || 0,
                        accounts: [{
                            id: 'acc-main',
                            label: 'Bank Kota Impian',
                            holder: st.name || 'Warga Kota Impian',
                            iban: accNum,
                            last4: last4,
                            balance: Number(st.bank) || 0,
                            style: 'titanium'
                        }],
                        transactions: [],
                        invoices: []
                    },
                    maps: { activeWaypoint: null, pois: KOTA_POIS, friends: [] },
                    services: [
                        { id: '911', name: 'Darurat 911 (SAPD & EMS)', desc: 'Polisi & Ambulans darurat', color: '#ef4444' },
                        { id: 'gojek', name: 'Gojek Kota Impian', desc: 'Ojek cepat driver ON DUTY', color: '#22c55e' },
                        { id: 'taksi', name: 'Taksi Trans Kota', desc: 'Armada taksi resmi kota', color: '#f59e0b' }
                    ]
                });
                dispatchLocal('phone:setVisible', true);

                if (st.callState === 2 && st.callPeerNum) {
                    dispatchLocal('phone:incomingCall', { name: st.callPeerName || st.callPeerNum, number: st.callPeerNum });
                } else if (st.callState === 3) {
                    dispatchLocal('phone:callState', { state: 'connected' });
                } else if (st.callState === 0) {
                    dispatchLocal('phone:callState', { state: 'ended' });
                }
            });

            global.cef.on('phone:messages', function (rawJson) {
                const data = safeJsonParse(rawJson);
                if (!data || !Array.isArray(data.messages) || !global.SDPhoneState) return;
                const myNum = (lastServerState && lastServerState.phone) || global.SDPhoneState.get().player.phoneNumber || '';
                const map = {};
                const list = [];
                const arr = data.messages.slice().reverse();
                for (let i = 0; i < arr.length; i++) {
                    const m = arr[i];
                    const isMe = String(m.from || '') === String(myNum || '');
                    const peer = isMe ? String(m.to || '') : String(m.from || '');
                    if (!peer) continue;
                    if (!map[peer]) {
                        map[peer] = {
                            number: peer,
                            name: isMe ? peer : (m.fromName || peer),
                            unread: 0,
                            items: []
                        };
                        list.push(map[peer]);
                    }
                    map[peer].items.push({
                        id: 'm-' + i,
                        fromMe: isMe,
                        text: String(m.body || ''),
                        time: String(m.ts || '')
                    });
                }
                global.SDPhoneState.set({ messages: list }, 'messages');
            });

            global.cef.on('phone:posts', function (rawJson) {
                const data = safeJsonParse(rawJson);
                if (!data || !Array.isArray(data.posts) || !global.SDPhoneState) return;
                const key = data.postType === 'ad' ? 'ad' : 'twit';
                const prev = global.SDPhoneState.get().social || { twit: [], ad: [] };
                const next = Object.assign({ twit: [], ad: [] }, prev);
                next[key] = data.posts;
                global.SDPhoneState.set({ social: next }, 'social');
            });

            global.cef.on('phone:feedback', function (_ok, msg) {
                if (msg) {
                    dispatchLocal('phone:notify', { app: 'settings', title: 'Smartphone', message: String(msg) });
                }
                if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.onFeedback === 'function') {
                    global.KotaPhoneP2C.onFeedback(Boolean(_ok), msg);
                }
            });

            global.cef.on('cef:escape_menu', function (visible) {
                dispatchLocal('cef:escape_menu', Boolean(visible));
            });
        }

        function on(eventName, callback) {
            let set = listeners.get(eventName);
            if (!set) {
                set = new Set();
                listeners.set(eventName, set);
            }
            set.add(callback);
            attachNativeListeners();
            return function unsubscribe() { set.delete(callback); };
        }

        function emit(eventName, payload) {
            if (!hasNativeCef()) return false;
            attachNativeListeners();
            const p = payload || {};
            if (eventName === 'phone:ready' || eventName === 'phone:sync') {
                global.cef.emit('phone:ui_ready');
                return true;
            }
            if (eventName === 'phone:close') {
                global.cef.emit('phone:close');
                return true;
            }
            if (eventName === 'phone:switch_ui') {
                global.cef.emit('phone:switch_ui', Number(typeof payload === 'object' ? payload.style : payload) || 0);
                return true;
            }
            if (eventName === 'phone:setWaypoint') {
                const code = Number(p.code || p.id) || 2;
                global.cef.emit('phone:gps', code);
                return true;
            }
            if (eventName === 'phone:reqPosts') {
                global.cef.emit('phone:req_posts', String(p.postType || 'twit'));
                return true;
            }
            if (eventName === 'phone:createPost') {
                global.cef.emit('phone:create_post', String(p.postType || 'twit'), String(p.content || ''));
                return true;
            }
            if (eventName === 'phone:callService') {
                global.cef.emit('phone:service_call', String(p.service || p.id || '911'), String(p.note || 'Butuh bantuan'));
                return true;
            }
            return true;
        }

        function request(action, payload) {
            if (!hasNativeCef()) return Promise.reject(new Error('CEF not available'));
            const p = payload || {};
            if (action === 'phone:callStart') {
                global.cef.emit('phone:dial', String(p.number || ''));
                return Promise.resolve({ ok: true, state: 'ringing', number: String(p.number || ''), name: p.name || String(p.number || '') });
            }
            if (action === 'phone:callAccept') {
                global.cef.emit('phone:call_action', 'answer');
                return Promise.resolve({ ok: true });
            }
            if (action === 'phone:callEnd' || action === 'phone:callDecline') {
                global.cef.emit('phone:call_action', 'hangup');
                return Promise.resolve({ ok: true });
            }
            if (action === 'phone:messageSend' || action === 'phone:sendMessage') {
                const targetNum = String(p.number || p.to || '').trim();
                const msgText = String(p.text || '').trim();
                global.cef.emit('phone:send_sms', targetNum, msgText);
                const msgObj = { id: 'm-' + Date.now(), fromMe: true, text: msgText, time: 'Baru saja' };
                const existing = (global.SDPhoneState && global.SDPhoneState.get().messages || []).find(function (t) {
                    return String(t.number) === targetNum;
                });
                const threadObj = existing
                    ? Object.assign({}, existing, { items: (existing.items || []).concat([msgObj]) })
                    : { number: targetNum, name: p.name || targetNum, unread: 0, items: [msgObj] };
                return Promise.resolve({ ok: true, message: msgObj, thread: threadObj });
            }
            if (action === 'phone:addContact' || action === 'phone:saveContact') {
                global.cef.emit('phone:add_contact', String(p.name || ''), String(p.number || ''));
                return Promise.resolve({ ok: true, contact: { id: 'c-' + Date.now(), name: p.name || '', number: p.number || '' } });
            }
            if (action === 'phone:callService') {
                global.cef.emit('phone:service_call', String(p.service || p.id || '911'), String(p.note || 'Butuh bantuan'));
                return Promise.resolve({ ok: true });
            }
            return Promise.resolve({ ok: true });
        }

        attachNativeListeners();

        return {
            mode: 'cef',
            isAvailable: hasNativeCef,
            on: on,
            emit: emit,
            request: request
        };
    }

    global.SDPhoneCefAdapter = { create: createCefAdapter };
})(window);
