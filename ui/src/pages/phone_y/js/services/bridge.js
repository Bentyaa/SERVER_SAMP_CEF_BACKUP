/**
 * Unified Bridge Service
 *
 * Automatically chooses `CefAdapter` inside SA-MP / open.mp CEF (`window.cef`)
 * and falls back cleanly to `MockAdapter` in a standalone browser.
 */
(function (global) {
    'use strict';

    const cefAdapter = global.SDPhoneCefAdapter.create();
    const activeAdapter = cefAdapter.isAvailable()
        ? cefAdapter
        : global.SDPhoneMockAdapter.create();

    global.SDPhoneBridge = {
        mode: activeAdapter.mode,
        isCef: activeAdapter.mode === 'cef',
        on: activeAdapter.on,
        emit: activeAdapter.emit,
        request: activeAdapter.request
    };
})(window);
