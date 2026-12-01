/* ==========================================================================
   Mock Data Loader & Offline Fallback (Works on both http/cef:// and file://)
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var DEFAULT_MOCK_DATA = {
    meta: {
      version: '1.0.0',
      mode: 'live',
      serverName: 'Kota Impian Roleplay'
    },
    device: {
      ownerName: 'Warga Kota Impian',
      phoneNumber: '-',
      carrier: 'Kota Impian 5G',
      simSerial: '-',
      imei: '-',
      model: 'Sky Series Pro',
      osVersion: 'SkyOS 18 (Kota Impian CEF)',
      battery: 92,
      charging: false,
      signal: 4,
      time: { hour: 12, minute: 0, day: 'Senin', date: 'Kota Impian' }
    },
    settings: {
      theme: 'dark',
      performanceMode: false,
      wallpaperHome: 'aurora',
      wallpaperLock: 'midnight',
      frameColor: 'black',
      scale: 1.0,
      brightness: 92,
      volume: 72,
      muted: false,
      airplaneMode: false,
      wifi: true,
      cellular: true,
      bluetooth: true,
      focusMode: false,
      streamerMode: false,
      flashlight: false,
      passcodeEnabled: false,
      passcode: '1234',
      ringtone: 'Sky Glass'
    },
    installedOptionalApps: [],
    contacts: [],
    recents: [],
    messages: [],
    banking: {
      accountNumber: '-',
      balance: 0,
      cash: 0,
      cardHolder: 'Warga Kota Impian',
      weeklyStats: [],
      transactions: []
    },
    gps: {
      player: { x: 1481.2, y: -1772.0, z: 18.7, zone: 'Kota Impian', street: 'Balai Kota' },
      activeWaypoint: null,
      mapStyle: 'default',
      pois: [],
      markers: []
    },
    gallery: [],
    weather: {
      currentRegion: 'Kota Impian',
      regions: [
        {
          name: 'Kota Impian', temp: 27, high: 31, low: 22, condition: 'clear', label: 'Cerah',
          feelsLike: 28, wind: '10 km/h', humidity: '60%', rain: '5%',
          hourly: []
        }
      ]
    },
    clock: {
      worldClocks: [],
      alarms: []
    },
    notes: [],
    music: {
      tracks: []
    },
    radio: {
      connected: false,
      frequency: '100.0',
      secondaryFrequency: '',
      volume: 80,
      speaker: true,
      callsign: 'WARGA',
      badge: 'KOTA',
      history: [],
      members: []
    },
    notifications: [],
    appStore: []
  };

  function clone(obj) {
    return JSON.parse(JSON.stringify(obj));
  }

  Sky.DEFAULT_MOCK_DATA = DEFAULT_MOCK_DATA;

  Sky.loadMockData = function () {
    var proto = global.location ? global.location.protocol : 'file:';
    if (proto === 'file:' || typeof global.fetch !== 'function') {
      return Promise.resolve(clone(DEFAULT_MOCK_DATA));
    }
    return global.fetch('data/mock-data.json')
      .then(function (res) {
        if (!res.ok) throw new Error('HTTP ' + res.status);
        return res.json();
      })
      .catch(function () {
        return clone(DEFAULT_MOCK_DATA);
      });
  };
})(window);
