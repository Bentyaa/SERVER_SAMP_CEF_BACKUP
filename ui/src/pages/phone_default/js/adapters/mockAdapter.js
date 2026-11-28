/**
 * Mock Development Adapter
 * Active automatically when running outside SA-MP CEF (standard browser preview/testing).
 * Clearly labelled as MOCK — never claims live database or SA-MP server connectivity.
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function clone(obj) {
    return JSON.parse(JSON.stringify(obj));
  }

  function createMockAdapter() {
    var handlers = {};

    function emitIncoming(eventName, payload) {
      var list = handlers[eventName] || [];
      for (var i = 0; i < list.length; i++) {
        try { list[i](payload); } catch (err) { console.error('[MockAdapter]', eventName, err); }
      }
    }

    function loadJson(callback) {
      var fallback = clone(NS.MockDataFallback);
      if (typeof global.fetch !== 'function' || global.location.protocol === 'file:') {
        callback(fallback);
        return;
      }
      global.fetch('data/mock-data.json')
        .then(function (r) {
          if (!r.ok) throw new Error('HTTP ' + r.status);
          return r.json();
        })
        .then(function (data) { callback(data); })
        .catch(function () { callback(fallback); });
    }

    return {
      mode: 'mock',

      isAvailable: function () { return true; },

      on: function (eventName, callback) {
        if (!handlers[eventName]) handlers[eventName] = [];
        handlers[eventName].push(callback);
      },

      // Simulate gamemode responses for outbound phone events
      emit: function (eventName, payload) {
        console.info('[MockAdapter → Gamemode]', eventName, payload || {});

        if (eventName === 'phone:call:start' && payload && payload.number) {
          setTimeout(function () {
            emitIncoming('phone:call:connected', { number: payload.number });
          }, 1600);
        }

        if (eventName === 'phone:message:send' && payload && payload.number) {
          setTimeout(function () {
            emitIncoming('phone:message:receive', {
              number: payload.number,
              contactName: payload.contactName || payload.number,
              text: 'Copy that! (Mock auto-reply from ' + (payload.contactName || payload.number) + ')'
            });
          }, 2200);
        }

        if (eventName === 'phone:bank:transfer' && payload) {
          setTimeout(function () {
            emitIncoming('phone:bank:transferResult', {
              ok: true,
              to: payload.to,
              amount: Number(payload.amount),
              note: payload.note || 'Bank Transfer'
            });
          }, 450);
        }

        if (eventName === 'phone:gps:setWaypoint' && payload) {
          setTimeout(function () {
            emitIncoming('phone:notification:push', {
              app: 'maps',
              title: 'GPS Waypoint Set',
              body: 'Route plotted to ' + (payload.name || 'Custom Pin') + ' (' + Math.round(payload.sampX || 0) + ', ' + Math.round(payload.sampY || 0) + ')',
              icon: 'assets/images/apps/maps.png'
            });
          }, 200);
        }

        return true;
      },

      setFocus: function () {},

      simulate: function (eventName, payload) {
        emitIncoming(eventName, payload);
      },

      loadInitialData: function (callback) {
        loadJson(callback);
      }
    };
  }

  NS.createMockAdapter = createMockAdapter;
})(window);
