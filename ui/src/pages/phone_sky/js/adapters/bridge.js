/* ==========================================================================
   Decoupled Communication Bridge Facade
   Isolates UI & Application Logic from SA-MP CEF vs Mock Runtime
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var sampAdapter = Sky.createSampCefAdapter();
  var mockAdapter = Sky.createMockAdapter();
  var activeAdapter = sampAdapter.isAvailable() ? sampAdapter : mockAdapter;

  Sky.Bridge = {
    isCef: function () {
      return activeAdapter.name === 'samp-cef';
    },
    getMode: function () {
      return activeAdapter.runtimeMode;
    },
    init: function () {
      if (!this.isCef() && typeof mockAdapter.initUi === 'function') {
        mockAdapter.initUi();
      }
    },
    on: function (eventName, handler) {
      activeAdapter.on(eventName, handler);
    },
    emit: function (eventName, payload) {
      activeAdapter.emit(eventName, payload);
    },
    // Helper for dev console testing
    simulate: function (eventName, payload) {
      if (typeof mockAdapter.simulate === 'function') {
        mockAdapter.simulate(eventName, payload);
      }
    }
  };
})(window);
