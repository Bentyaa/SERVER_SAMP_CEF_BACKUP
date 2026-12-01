/* Clean empty default state for iPhone 14 Pro Max UI (Kota Impian Roleplay — zero dummy data) */
(function (global) {
  'use strict';
  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  NS.MockDataFallback = {
    device: {
      ownerName: 'Warga Kota Impian',
      appleId: 'Warga · Kota Impian ID',
      phoneNumber: '-',
      carrier: 'KI 5G',
      battery: 92,
      charging: false,
      caseColor: 'purple',
      wallpaper: 'assets/images/wallpapers/wp-1.jpg',
      lockWallpaper: 'assets/images/wallpapers/wp-lock.jpg',
      brightness: 100,
      volume: 50,
      airplaneMode: false,
      notificationsEnabled: true,
      soundEnabled: true,
      cellular: 'Connected',
      wifi: true,
      bluetooth: true,
      focusMode: false,
      orientationLock: true,
      faceId: 'On',
      avatar: 'assets/images/gallery/photo-07.jpg'
    },
    weather: {
      city: 'Kota Impian',
      temp: 27,
      condition: 'Cerah',
      high: 31,
      low: 22,
      miniTemp: 27,
      mapTemp: 27,
      hourly: []
    },
    contacts: [],
    recents: [],
    messages: [],
    banking: {
      accountNumber: '-',
      bankBalance: 0,
      cashBalance: 0,
      cardHolder: 'Warga Kota Impian',
      transactions: []
    },
    maps: {
      style: 'atlas',
      playerPos: { x: 74, y: 79 },
      waypoint: null,
      pois: []
    },
    gallery: [],
    music: {
      playing: false,
      trackIndex: 0,
      elapsed: 0,
      tracks: []
    },
    notifications: []
  };
})(window);
