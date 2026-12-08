/* ==========================================================================
   Kota Impian Roleplay — SA-MP CEF Bridge Adapter (Sky Series UI)
   Menghubungkan Sky Series ke backend MariaDB `lifestyle_phone.inc` via `window.cef`.
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var KOTA_POIS = [
    { id: '1', code: 1, name: 'Bandara Internasional LS', category: 'Transportasi', x: 1698, y: -2329, color: '#38bdf8' },
    { id: '2', code: 2, name: 'Balai Kota & Disnaker', category: 'Pemerintah', x: 1481, y: -1772, color: '#f5c842' },
    { id: '3', code: 3, name: 'Showroom Kendaraan Kota', category: 'Dealer', x: 381, y: -1323, color: '#30d158' },
    { id: '4', code: 4, name: 'Kantor Polda SAPD', category: 'Kepolisian', x: 1554, y: -1675, color: '#0a84ff' },
    { id: '5', code: 5, name: 'Rumah Sakit EMS', category: 'Medis', x: 1172, y: -1323, color: '#ff453a' },
    { id: '6', code: 6, name: 'Bengkel Kota', category: 'Mekanik', x: 1041, y: -1026, color: '#ff9f0a' },
    { id: '7', code: 7, name: 'Toko Baju Bandara LS', category: 'Fashion', x: 1741, y: -2489, color: '#bf5af2' },
    { id: '8', code: 8, name: 'Toko Baju Commerce Kota', category: 'Fashion', x: 1293, y: -1874, color: '#bf5af2' }
  ];

  function createSampCefAdapter() {
    var handlers = {};
    var boundNative = false;
    var lastState = null;
    var mode = (typeof global.cef === 'object' && global.cef !== null &&
      typeof global.cef.on === 'function' && typeof global.cef.emit === 'function')
      ? 'samp-cef-v2'
      : 'none';

    function safeParse(val) {
      if (typeof val !== 'string') return val;
      var trimmed = val.trim();
      if ((trimmed.charAt(0) === '{' && trimmed.charAt(trimmed.length - 1) === '}') ||
          (trimmed.charAt(0) === '[' && trimmed.charAt(trimmed.length - 1) === ']')) {
        try { return JSON.parse(trimmed); } catch (e) { return val; }
      }
      return val;
    }

    function dispatch(eventName, payload) {
      var list = handlers[eventName] || [];
      for (var i = 0; i < list.length; i++) {
        try { list[i](payload); } catch (err) { console.error('[SkyCefAdapter] Handler error:', eventName, err); }
      }
    }

    function bindServerEventsOnce() {
      if (boundNative || mode !== 'samp-cef-v2') return;
      boundNative = true;

      global.cef.on('phone:state', function (rawJson) {
        var st = safeParse(rawJson);
        if (!st || typeof st !== 'object') return;
        lastState = st;

        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.onServerState === 'function') {
          global.KotaPhoneP2C.onServerState(st);
        }

        var contacts = Array.isArray(st.contacts) ? st.contacts.map(function (c, idx) {
          return {
            id: 'c-' + idx,
            name: c.name || c.number,
            number: c.number || '',
            company: c.online ? 'Online' : 'Offline',
            favorite: idx < 2
          };
        }) : [];

        dispatch('phone:init', {
          device: {
            ownerName: st.name || 'Warga Kota Impian',
            phoneNumber: st.phone || '555-0000',
            carrier: 'Kota Impian 5G',
            model: 'Sky Series Pro',
            uiStyle: typeof st.uiStyle === 'number' ? st.uiStyle : 1
          },
          contacts: contacts,
          banking: {
            balance: Number(st.bank) || 0,
            cash: Number(st.cash) || 0,
            accountNumber: st.bankAcc || '10000000',
            iban: st.bankAcc || '10000000',
            owner: st.name || 'Warga Kota Impian'
          }
        });

        if (Sky.State && Sky.State.get()) {
          Sky.State.mutate(function (s) {
            s.locked = false;
            s.visible = true;
            s.citizen = {
              ktp: Boolean(st.ktp),
              sim: Boolean(st.sim),
              bpjs: Boolean(st.bpjs),
              hunt: Boolean(st.hunt),
              factionTag: st.factionTag || 'Warga',
              adPrice: Number(st.adPrice) || 100
            };
            if (!s.social) s.social = { twit: [], ad: [] };
            if (s.gps) s.gps.pois = KOTA_POIS.slice();
          }, 'shell');
        }

        if (st.callState === 2 && st.callPeerNum) {
          dispatch('phone:call:incoming', { name: st.callPeerName || st.callPeerNum, number: st.callPeerNum });
        } else if (st.callState === 3) {
          dispatch('phone:call:connected', {});
        } else if (st.callState === 0 && Sky.State && Sky.State.get() && Sky.State.get().activeCall) {
          dispatch('phone:call:ended', {});
        }
      });

      global.cef.on('phone:messages', function (rawJson) {
        var data = safeParse(rawJson);
        if (!data || !Array.isArray(data.messages) || !Sky.State || !Sky.State.get()) return;
        var myNum = (lastState && lastState.phone) || Sky.State.get().device.phoneNumber || '';
        var map = {};
        var threads = [];
        var arr = data.messages.slice().reverse();
        for (var i = 0; i < arr.length; i++) {
          var m = arr[i];
          var isMe = String(m.from || '') === String(myNum || '');
          var peer = isMe ? String(m.to || '') : String(m.from || '');
          if (!peer) continue;
          if (!map[peer]) {
            map[peer] = {
              id: 't-' + peer,
              number: peer,
              name: isMe ? peer : (m.fromName || peer),
              unread: 0,
              messages: []
            };
            threads.push(map[peer]);
          }
          map[peer].messages.push({
            id: 'm-' + i,
            sender: isMe ? 'me' : 'them',
            text: String(m.body || ''),
            timestamp: String(m.ts || '')
          });
        }
        Sky.State.mutate(function (s) {
          s.messages = threads;
        }, 'messages');
      });

      global.cef.on('phone:posts', function (rawJson) {
        var data = safeParse(rawJson);
        if (!data || !Array.isArray(data.posts) || !Sky.State || !Sky.State.get()) return;
        var key = data.postType === 'ad' ? 'ad' : 'twit';
        Sky.State.mutate(function (s) {
          if (!s.social) s.social = { twit: [], ad: [] };
          s.social[key] = data.posts;
        }, 'social');
        if (Sky.Router && Sky.State.get().activeApp && Sky.State.get().activeApp.id === 'social') {
          Sky.Router.rerender();
        }
      });

      global.cef.on('phone:feedback', function (ok, msg) {
        if (Sky.Notifications && msg) {
          Sky.Notifications.push({ appId: 'settings', title: ok ? 'Smartphone' : 'Info', body: String(msg) });
        }
        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.onFeedback === 'function') {
          global.KotaPhoneP2C.onFeedback(Boolean(ok), msg);
        }
      });

      global.cef.on('cef:escape_menu', function (menuVisible) {
        if (!menuVisible) {
          global.cef.emit('phone:close');
        }
      });
    }

    global.SAMPPhoneReceive = function (eventName, payload) {
      dispatch(eventName, safeParse(payload));
    };

    return {
      name: 'samp-cef',
      runtimeMode: mode,
      isAvailable: function () {
        return mode !== 'none';
      },
      on: function (eventName, cb) {
        if (!handlers[eventName]) handlers[eventName] = [];
        handlers[eventName].push(cb);
        bindServerEventsOnce();
      },
      emit: function (eventName, payload) {
        if (mode !== 'samp-cef-v2') return;
        bindServerEventsOnce();
        var p = payload || {};
        try {
          if (eventName === 'phone:ready' || eventName === 'phone:bank:refresh') {
            global.cef.emit('phone:ui_ready');
          } else if (eventName === 'phone:close') {
            global.cef.emit('phone:close');
          } else if (eventName === 'phone:switch_ui') {
            global.cef.emit('phone:switch_ui', Number(typeof payload === 'object' ? payload.style : payload) || 0);
          } else if (eventName === 'phone:call:start' || eventName === 'phone:call:dial') {
            global.cef.emit('phone:dial', String(p.number || payload || ''));
          } else if (eventName === 'phone:call:accept' || eventName === 'phone:call:answer') {
            global.cef.emit('phone:call_action', 'answer');
          } else if (eventName === 'phone:call:end' || eventName === 'phone:call:decline') {
            global.cef.emit('phone:call_action', 'hangup');
          } else if (eventName === 'phone:sms:send' || eventName === 'phone:message:send') {
            global.cef.emit('phone:send_sms', String(p.number || p.to || ''), String(p.text || p.body || ''));
          } else if (eventName === 'phone:contact:add') {
            global.cef.emit('phone:add_contact', String(p.name || ''), String(p.number || ''));
          } else if (eventName === 'phone:gps:setWaypoint') {
            global.cef.emit('phone:gps', Number(p.code) || 2);
          } else if (eventName === 'phone:service_call') {
            global.cef.emit('phone:service_call', String(p.service || '911'), String(p.note || ''));
          } else if (eventName === 'phone:posts:req') {
            global.cef.emit('phone:req_posts', String(p.postType || 'twit'));
          } else if (eventName === 'phone:posts:create') {
            global.cef.emit('phone:create_post', String(p.postType || 'twit'), String(p.content || ''));
          }
        } catch (err) {
          console.error('[SkyCefAdapter] Emit error:', eventName, err);
        }
      }
    };
  }

  Sky.createSampCefAdapter = createSampCefAdapter;
})(window);
