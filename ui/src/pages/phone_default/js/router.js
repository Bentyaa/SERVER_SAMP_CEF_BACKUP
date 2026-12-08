/**
 * Lightweight Screen Router for Smartphone NUI
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  var routes = {};
  var stack = [];
  var current = null;
  var viewportEl = null;

  function init(container) {
    viewportEl = container;
  }

  function register(name, handler) {
    routes[name] = handler;
  }

  function renderCurrent() {
    if (!viewportEl || !current) return;
    if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.unmountNativeApp === 'function') {
      global.KotaPhoneP2C.unmountNativeApp();
    }
    var handler = routes[current.name];
    if (!handler) {
      console.warn('[Router] Unknown route:', current.name);
      return;
    }
    viewportEl.innerHTML = '';
    handler.render(viewportEl, current.params || {});

    // Update Home Indicator contrast
    var hi = document.getElementById('home-indicator');
    if (hi) {
      hi.classList.toggle('is-dark', Boolean(handler.darkHomeIndicator));
    }
  }

  function open(name, params, options) {
    var opts = options || {};
    if (current && !opts.replace) {
      stack.push(current);
    }
    current = { name: name, params: params || {} };
    NS.State.patch({ controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
    renderCurrent();
    NS.State.notify('route');
  }

  function back() {
    if (stack.length > 0) {
      current = stack.pop();
      renderCurrent();
      NS.State.notify('route');
      return true;
    }
    home();
    return false;
  }

  function home() {
    stack = [];
    current = { name: 'home', params: {} };
    NS.State.patch({ locked: false, controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
    renderCurrent();
    NS.State.notify('route');
  }

  function lock() {
    stack = [];
    current = { name: 'lockscreen', params: {} };
    NS.State.patch({ locked: true, controlCenterOpen: false, notifCenterOpen: false }, 'overlay');
    renderCurrent();
    NS.State.notify('route');
  }

  function refresh() {
    renderCurrent();
  }

  function getCurrent() {
    return current ? current.name : null;
  }

  NS.Router = {
    init: init,
    register: register,
    open: open,
    back: back,
    home: home,
    lock: lock,
    refresh: refresh,
    getCurrent: getCurrent
  };
})(window);
