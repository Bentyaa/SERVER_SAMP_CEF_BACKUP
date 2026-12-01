/**
 * Unified Communication Bridge Facade
 * UI components and applications ONLY interact with SAMPPhone.Bridge.
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  var cefAdapter = NS.createSampCefAdapter();
  var mockAdapter = NS.createMockAdapter();
  var activeAdapter = cefAdapter.isAvailable() ? cefAdapter : mockAdapter;

  var Bridge = {
    getMode: function () {
      return activeAdapter.mode;
    },

    isMock: function () {
      return activeAdapter.mode === 'mock';
    },

    on: function (eventName, handler) {
      activeAdapter.on(eventName, handler);
    },

    send: function (eventName, payload) {
      return activeAdapter.emit(eventName, payload);
    },

    setFocus: function (focused) {
      activeAdapter.setFocus(focused);
    },

    loadInitialData: function (cb) {
      activeAdapter.loadInitialData(cb);
    },

    simulateIncoming: function (eventName, payload) {
      if (activeAdapter.mode === 'mock' && typeof activeAdapter.simulate === 'function') {
        activeAdapter.simulate(eventName, payload);
      }
    }
  };

  NS.Bridge = Bridge;
})(window);
