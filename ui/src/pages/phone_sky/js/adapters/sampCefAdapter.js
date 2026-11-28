/* ==========================================================================
   Kota Impian Roleplay — SA-MP CEF Bridge Adapter (Sky Series UI)
   Menghubungkan Sky Series ke backend MariaDB `lifestyle_phone.inc` via `window.cef`.
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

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
            iban: st.bankAcc || '10000000',
            owner: st.name || 'Warga Kota Impian'
          }
        });

        if (Sky.State && Sky.State.get()) {
          Sky.State.mutate(function (s) {
            s.locked = false;
            s.visible = true;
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

      global.cef.on('phone:feedback', function (ok, msg) {
        if (Sky.Notifications && msg) {
          Sky.Notifications.push({ appId: 'settings', title: ok ? 'Smartphone' : 'Info', body: String(msg) });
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
          if (eventName === 'phone:ready') {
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
          }
        } catch (err) {
          console.error('[SkyCefAdapter] Emit error:', eventName, err);
        }
      }
    };
  }

  Sky.createSampCefAdapter = createSampCefAdapter;
})(window);
