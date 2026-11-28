/**
 * Reactive Smartphone State Store
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  var listeners = {};
  var state = {
    visible: true,
    locked: false,
    homePage: 'home', // 'widgets' | 'home'
    controlCenterOpen: false,
    notifCenterOpen: false,
    flashlightOn: false,
    activeCall: null, // { status: 'incoming'|'dialing'|'active', name, number, avatar, startedAt, muted, speaker }
    diMode: 'idle',   // idle | lock | unlock | music-compact | music-expanded | call-compact | call-expanded | power
    device: {},
    weather: {},
    contacts: [],
    recents: [],
    messages: [],
    banking: {},
    maps: {},
    gallery: [],
    music: {},
    notifications: []
  };

  function emit(topic) {
    var list = listeners[topic] || [];
    for (var i = 0; i < list.length; i++) {
      try { list[i](state); } catch (err) { console.error('[State] listener error:', topic, err); }
    }
    if (topic !== '*') {
      var all = listeners['*'] || [];
      for (var j = 0; j < all.length; j++) {
        try { all[j](state, topic); } catch (err2) { console.error('[State] * error:', err2); }
      }
    }
  }

  function hydrate(data) {
    if (!data) return;
    var keys = ['device', 'weather', 'contacts', 'recents', 'messages', 'banking', 'maps', 'gallery', 'music', 'notifications'];
    for (var i = 0; i < keys.length; i++) {
      if (data[keys[i]] !== undefined) {
        state[keys[i]] = data[keys[i]];
      }
    }
    emit('hydrate');
  }

  function get() {
    return state;
  }

  function patch(partial, topic) {
    var keys = Object.keys(partial || {});
    for (var i = 0; i < keys.length; i++) {
      state[keys[i]] = partial[keys[i]];
    }
    emit(topic || 'change');
  }

  function patchDevice(partial) {
    Object.assign(state.device, partial || {});
    emit('device');
  }

  function subscribe(topic, fn) {
    if (!listeners[topic]) listeners[topic] = [];
    listeners[topic].push(fn);
    return function unsubscribe() {
      listeners[topic] = (listeners[topic] || []).filter(function (f) { return f !== fn; });
    };
  }

  function notify(topic) {
    emit(topic || 'change');
  }

  function getUnreadMessagesCount() {
    return (state.messages || []).reduce(function (acc, t) { return acc + (Number(t.unread) || 0); }, 0);
  }

  function findContactByNumber(num) {
    var target = String(num || '').replace(/\s+/g, '');
    return (state.contacts || []).find(function (c) {
      return String(c.number || '').replace(/\s+/g, '') === target;
    }) || null;
  }

  NS.State = {
    get: get,
    hydrate: hydrate,
    patch: patch,
    patchDevice: patchDevice,
    subscribe: subscribe,
    notify: notify,
    getUnreadMessagesCount: getUnreadMessagesCount,
    findContactByNumber: findContactByNumber
  };
})(window);
