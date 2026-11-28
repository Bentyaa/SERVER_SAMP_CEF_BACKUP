/**
 * Kota Impian Roleplay — SA-MP / open.mp CEF Bridge Adapter (iPhone 14 Pro Max Default)
 * Menghubungkan UI Smartphone Default ke backend MariaDB `lifestyle_phone.inc` via `window.cef`.
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function mapGpsCode(labelOrIdx) {
    if (typeof labelOrIdx === 'number' && labelOrIdx >= 1 && labelOrIdx <= 8) return labelOrIdx;
    var s = String(labelOrIdx || '').toLowerCase();
    if (s.indexOf('bandara') !== -1 || s.indexOf('airport') !== -1) return 1;
    if (s.indexOf('balai') !== -1 || s.indexOf('disnaker') !== -1 || s.indexOf('city') !== -1) return 2;
    if (s.indexOf('showroom') !== -1 || s.indexOf('dealer') !== -1) return 3;
    if (s.indexOf('pol') !== -1 || s.indexOf('sapd') !== -1) return 4;
    if (s.indexOf('rs') !== -1 || s.indexOf('hospital') !== -1 || s.indexOf('ems') !== -1) return 5;
    if (s.indexOf('bengkel') !== -1 || s.indexOf('mech') !== -1) return 6;
    if (s.indexOf('baju') !== -1 || s.indexOf('cloth') !== -1) return 7;
    return 2;
  }

  function createSampCefAdapter() {
    var handlers = {};
    var boundNative = false;
    var lastServerState = null;

    function parsePayload(raw) {
      if (typeof raw === 'string') {
        try { return JSON.parse(raw); } catch (e) { return raw; }
      }
      return raw;
    }

    function dispatchIncoming(eventName, payload) {
      var list = handlers[eventName] || [];
      var data = parsePayload(payload);
      for (var i = 0; i < list.length; i++) {
        try { list[i](data); } catch (err) { console.error('[SAMP-CEF] Handler error for', eventName, err); }
      }
    }

    function buildThreadsFromServer(myNum, rawMsgs) {
      var map = {};
      var order = [];
      var arr = Array.isArray(rawMsgs) ? rawMsgs.slice().reverse() : [];
      for (var i = 0; i < arr.length; i++) {
        var m = arr[i];
        var isMe = String(m.from || '') === String(myNum || '');
        var peer = isMe ? String(m.to || '') : String(m.from || '');
        if (!peer) continue;
        if (!map[peer]) {
          map[peer] = {
            id: 't-' + peer,
            contactName: isMe ? peer : (m.fromName || peer),
            number: peer,
            avatar: 'assets/images/gallery/photo-08.jpg',
            unread: 0,
            lastTime: m.ts || '',
            messages: []
          };
          order.push(map[peer]);
        }
        map[peer].lastTime = m.ts || map[peer].lastTime;
        map[peer].messages.push({
          id: 'm-' + i,
          sender: isMe ? 'me' : 'them',
          text: String(m.body || ''),
          time: String(m.ts || '')
        });
      }
      return order;
    }

    function bindServerEventsOnce() {
      if (boundNative || !global.cef || typeof global.cef.on !== 'function') return;
      boundNative = true;

      global.cef.on('phone:state', function (rawJson) {
        var st = parsePayload(rawJson);
        if (!st || typeof st !== 'object') return;
        lastServerState = st;

        var base = JSON.parse(JSON.stringify(NS.MockDataFallback || {}));
        var cur = NS.State ? NS.State.get() : null;
        var curDev = (cur && cur.device) || base.device || {};
        base.device = Object.assign({}, curDev, {
          ownerName: st.name || curDev.ownerName || 'Warga Kota Impian',
          phoneNumber: st.phone || '555-0000',
          appleId: (st.factionTag || 'Warga') + ' · Kota Impian ID',
          carrier: 'KI 5G',
          uiStyle: typeof st.uiStyle === 'number' ? st.uiStyle : 0
        });
        base.contacts = Array.isArray(st.contacts) ? st.contacts.map(function (c, idx) {
          return {
            id: 'c-' + idx,
            name: c.name || c.number,
            number: c.number || '',
            avatar: 'assets/images/gallery/photo-08.jpg',
            favorite: idx < 2,
            online: Boolean(c.online)
          };
        }) : [];
        base.banking = Object.assign({}, (cur && cur.banking) || base.banking || {}, {
          balance: Number(st.bank) || 0,
          cash: Number(st.cash) || 0,
          cardHolder: st.name || 'Warga Kota Impian',
          cardNumber: st.bankAcc || '10000000'
        });
        if (cur && Array.isArray(cur.messages) && cur.messages.length > 0) {
          base.messages = cur.messages;
        }
        if (cur && cur.maps) base.maps = cur.maps;
        if (cur && cur.gallery && cur.gallery.length) base.gallery = cur.gallery;
        if (cur && cur.music && cur.music.tracks) base.music = cur.music;
        if (cur && cur.weather && cur.weather.city) base.weather = cur.weather;

        if (NS.State) {
          NS.State.hydrate(base);
          if (NS.Router && !NS.Router.getCurrent()) NS.Router.home();
          else if (NS.Router) NS.Router.refresh();
        }

        // Sync status telepon dari server
        if (st.callState === 2 && st.callPeerNum) {
          dispatchIncoming('phone:call:incoming', { name: st.callPeerName || st.callPeerNum, number: st.callPeerNum });
        } else if (st.callState === 3) {
          dispatchIncoming('phone:call:connected', {});
        } else if (st.callState === 0 && NS.State && NS.State.get().activeCall) {
          dispatchIncoming('phone:call:ended', {});
        }
      });

      global.cef.on('phone:messages', function (rawJson) {
        var data = parsePayload(rawJson);
        if (!data || !Array.isArray(data.messages) || !NS.State) return;
        var myNum = (lastServerState && lastServerState.phone) || (NS.State.get().device && NS.State.get().device.phoneNumber) || '';
        var threads = buildThreadsFromServer(myNum, data.messages);
        NS.State.patch({ messages: threads }, 'messages');
        if (NS.Router && NS.Router.getCurrent() === 'messages') NS.Router.refresh();
      });

      global.cef.on('phone:feedback', function (ok, msg) {
        if (NS.Toast && msg) NS.Toast(String(msg));
      });

      global.cef.on('cef:escape_menu', function (visible) {
        if (!visible) {
          global.cef.emit('phone:close');
        }
      });
    }

    global.SAMPPhoneReceive = function (eventName, payload) {
      dispatchIncoming(eventName, payload);
    };

    return {
      mode: 'samp-cef',

      isAvailable: function () {
        return Boolean(global.cef && typeof global.cef.emit === 'function');
      },

      on: function (eventName, callback) {
        if (!handlers[eventName]) handlers[eventName] = [];
        handlers[eventName].push(callback);
        bindServerEventsOnce();
      },

      emit: function (eventName, payload) {
        if (!global.cef || typeof global.cef.emit !== 'function') return false;
        var p = payload || {};
        if (eventName === 'phone:close') {
          global.cef.emit('phone:close');
          return true;
        }
        if (eventName === 'phone:switch_ui') {
          global.cef.emit('phone:switch_ui', Number(typeof payload === 'object' ? payload.style : payload) || 0);
          return true;
        }
        if (eventName === 'phone:call:start') {
          global.cef.emit('phone:dial', String(p.number || ''));
          return true;
        }
        if (eventName === 'phone:call:accept') {
          global.cef.emit('phone:call_action', 'answer');
          return true;
        }
        if (eventName === 'phone:call:end' || eventName === 'phone:call:decline') {
          global.cef.emit('phone:call_action', 'hangup');
          return true;
        }
        if (eventName === 'phone:message:send') {
          global.cef.emit('phone:send_sms', String(p.number || ''), String(p.text || ''));
          return true;
        }
        if (eventName === 'phone:contact:add') {
          global.cef.emit('phone:add_contact', String(p.name || ''), String(p.number || ''));
          return true;
        }
        if (eventName === 'phone:gps:setWaypoint') {
          global.cef.emit('phone:gps', mapGpsCode(p.code || p.label || p.name));
          return true;
        }
        if (eventName === 'phone:service_call') {
          global.cef.emit('phone:service_call', String(p.service || '911'), String(p.note || ''));
          return true;
        }
        return true;
      },

      setFocus: function () {},

      loadInitialData: function (callback) {
        bindServerEventsOnce();
        if (typeof callback === 'function') {
          callback(JSON.parse(JSON.stringify(NS.MockDataFallback || {})));
        }
        if (global.cef && typeof global.cef.emit === 'function') {
          global.cef.emit('phone:ui_ready');
        }
      }
    };
  }

  NS.createSampCefAdapter = createSampCefAdapter;
})(window);
