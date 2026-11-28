/* Synchronous fallback mirror of data/mock-data.json for local file:// & offline CEF previews */
(function (global) {
  'use strict';
  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  NS.MockDataFallback = {
    device: {
      ownerName: 'Nick Name',
      appleId: 'Apple ID, iCloud, Media & Purchases',
      phoneNumber: '0332',
      carrier: 'SMP',
      battery: 83,
      charging: false,
      caseColor: 'purple',
      wallpaper: 'assets/images/wallpapers/wp-1.jpg',
      lockWallpaper: 'assets/images/wallpapers/wp-lock.jpg',
      brightness: 100,
      volume: 35,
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
      city: 'Los Santos',
      temp: 27,
      condition: 'Mostly Sunny',
      high: 31,
      low: 11,
      miniTemp: 19,
      mapTemp: 6,
      hourly: [
        { time: '18', icon: 'sun', temp: 26 },
        { time: '19', icon: 'sun', temp: 24 },
        { time: '19:35', icon: 'sunset', temp: 21 },
        { time: '20', icon: 'moon', temp: 21 },
        { time: '21', icon: 'moon', temp: 19 },
        { time: '22', icon: 'sunrise', temp: 18 }
      ]
    },
    contacts: [
      { id: 'c-1', name: 'Jack Sun', number: '9110', job: 'Police', company: 'LSPD HQ', avatar: 'assets/images/gallery/photo-08.jpg' },
      { id: 'c-2', name: 'Pablo Mechanic', number: '5541', job: 'Mechanic', company: 'Los Santos Customs', avatar: 'assets/images/gallery/photo-03.jpg' },
      { id: 'c-3', name: 'GRIT DSGN', number: '1881', job: 'Civilian', company: 'Vinewood Studio', avatar: 'assets/images/gallery/photo-01.jpg' },
      { id: 'c-4', name: 'Dr. Sarah Vance', number: '9112', job: 'EMS', company: 'All Saints General', avatar: 'assets/images/gallery/photo-15.jpg' },
      { id: 'c-5', name: 'Carlos Cab', number: '3200', job: 'Taxi', company: 'Downtown Cab Co.', avatar: 'assets/images/gallery/photo-05.jpg' }
    ],
    recents: [
      { id: 'r-1', name: 'GRIT DSGN', number: '1881', type: 'incoming', time: '16:18', duration: '02:14' },
      { id: 'r-2', name: 'Jack Sun', number: '9110', type: 'missed', time: '14:42', duration: '00:00' },
      { id: 'r-3', name: 'Pablo Mechanic', number: '5541', type: 'outgoing', time: 'Yesterday', duration: '01:05' }
    ],
    messages: [
      {
        id: 't-1',
        contactName: 'GRIT DSGN',
        number: '1881',
        avatar: 'assets/images/gallery/photo-08.jpg',
        unread: 2,
        muted: false,
        time: '16:18',
        items: [
          { id: 'm-1', from: 'them', text: 'Welcome to Los Santos! Your SA-MP iPhone 14 Pro Max is ready. Number 1881 — call me anytime.', time: '16:15', reaction: null },
          { id: 'm-2', from: 'them', text: 'Check out our car meet at Santa Maria Beach tonight!\nhttps://los-santos.rp/meet', time: '16:17', reaction: null },
          { id: 'm-3', from: 'them', photo: 'assets/images/gallery/photo-12.jpg', time: '16:18', reaction: '❤️' },
          {
            id: 'm-4',
            from: 'them',
            spotify: {
              url: 'open.spotify.com',
              title: 'Jetgiller',
              artist: 'Young Ouzo',
              year: '2022',
              duration: '1:56',
              cover: 'assets/images/widgets/spotify-jetgiller.jpg'
            },
            time: '16:18',
            reaction: null
          }
        ]
      },
      {
        id: 't-2',
        contactName: 'Pablo Mechanic',
        number: '5541',
        avatar: 'assets/images/gallery/photo-01.jpg',
        unread: 1,
        muted: false,
        time: '15:04',
        items: [
          { id: 'm-5', from: 'them', text: 'Sultan RS engine tune is done. Pick it up at Los Santos Customs before 19:00.', time: '15:04', reaction: null },
          { id: 'm-6', from: 'me', text: 'On my way! Sending bank transfer now.', time: '15:06', reaction: '👍' }
        ]
      }
    ],
    banking: {
      accountNumber: 'LS-4820-0332',
      bankBalance: 48750,
      cashBalance: 3420,
      cardHolder: 'NICK NAME',
      transactions: [
        { id: 'tx-1', title: 'Paycheck — City Hall', account: 'GOV-0001', amount: 4200, type: 'in', time: 'Today, 16:00' },
        { id: 'tx-2', title: 'Los Santos Customs', account: 'LSC-5541', amount: -1850, type: 'out', time: 'Today, 14:22' },
        { id: 'tx-3', title: 'Transfer from GRIT DSGN', account: 'LS-1881', amount: 2500, type: 'in', time: 'Yesterday, 21:10' },
        { id: 'tx-4', title: '24/7 Market Vinewood', account: 'MKT-0247', amount: -145, type: 'out', time: 'Yesterday, 18:05' }
      ]
    },
    maps: {
      style: 'atlas',
      playerPos: { x: 38, y: 62 },
      waypoint: null,
      pois: [
        { id: 'p-1', name: 'Vinewood Gas Station', category: 'gas', x: 46, y: 54, samp: { x: 1004.2, y: -939.6, z: 42.1 } },
        { id: 'p-2', name: 'Downtown Cab Co.', category: 'taxi', x: 52, y: 59, samp: { x: 1776.4, y: -1894.1, z: 13.4 } },
        { id: 'p-3', name: 'LSPD Headquarters', category: 'police', x: 42, y: 67, samp: { x: 1554.6, y: -1675.6, z: 16.2 } },
        { id: 'p-4', name: 'All Saints Hospital', category: 'hospital', x: 34, y: 58, samp: { x: 1172.9, y: -1323.4, z: 15.4 } },
        { id: 'p-5', name: 'Los Santos Central Bank', category: 'bank', x: 44, y: 63, samp: { x: 1462.3, y: -1011.2, z: 26.8 } }
      ]
    },
    gallery: [
      { id: 'g-01', src: 'assets/images/gallery/photo-01.jpg', album: 'Recents', favorite: true, date: 'Today' },
      { id: 'g-02', src: 'assets/images/gallery/photo-02.jpg', album: 'GRITDSGN', favorite: false, date: 'Today' },
      { id: 'g-03', src: 'assets/images/gallery/photo-03.jpg', album: 'Favorites', favorite: true, date: 'Today' },
      { id: 'g-04', src: 'assets/images/gallery/photo-04.jpg', album: 'FIGMA PROJECT', favorite: true, date: 'Yesterday' },
      { id: 'g-05', src: 'assets/images/gallery/photo-05.jpg', album: 'Recents', favorite: false, date: 'Yesterday' },
      { id: 'g-06', src: 'assets/images/gallery/photo-06.jpg', album: 'Recents', favorite: false, date: 'Yesterday' },
      { id: 'g-07', src: 'assets/images/gallery/photo-07.jpg', album: 'GRITDSGN', favorite: true, date: '2d ago' },
      { id: 'g-08', src: 'assets/images/gallery/photo-08.jpg', album: 'GRITDSGN', favorite: false, date: '2d ago' },
      { id: 'g-09', src: 'assets/images/gallery/photo-09.jpg', album: 'FIGMA PROJECT', favorite: false, date: '3d ago' },
      { id: 'g-10', src: 'assets/images/gallery/photo-10.jpg', album: 'FIGMA PROJECT', favorite: false, date: '3d ago' },
      { id: 'g-11', src: 'assets/images/gallery/photo-11.jpg', album: 'Recents', favorite: false, date: '4d ago' },
      { id: 'g-12', src: 'assets/images/gallery/photo-12.jpg', album: 'Favorites', favorite: true, date: '4d ago' },
      { id: 'g-13', src: 'assets/images/gallery/photo-13.jpg', album: 'Recents', favorite: false, date: '5d ago' },
      { id: 'g-14', src: 'assets/images/gallery/photo-14.jpg', album: 'Recents', favorite: false, date: '6d ago' },
      { id: 'g-15', src: 'assets/images/gallery/photo-15.jpg', album: 'Recents', favorite: false, date: '1w ago' },
      { id: 'g-16', src: 'assets/images/gallery/photo-16.jpg', album: 'FIGMA PROJECT', favorite: true, date: '1w ago' }
    ],
    music: {
      playing: false,
      trackIndex: 0,
      elapsed: 110,
      tracks: [
        { title: 'Come Get Her', artist: 'Rae Sremmurd', duration: 212, cover: 'assets/images/gallery/photo-02.jpg' },
        { title: 'Jetgiller', artist: 'Young Ouzo', duration: 116, cover: 'assets/images/widgets/spotify-jetgiller.jpg' },
        { title: 'Los Santos Nights', artist: 'Radio Mirror Park', duration: 195, cover: 'assets/images/gallery/photo-04.jpg' }
      ]
    },
    notifications: [
      { id: 'n-1', app: 'messages', title: 'GRIT DSGN', body: 'Check out our car meet at Santa Maria Beach tonight!', time: '2m ago', icon: 'assets/images/apps/messages.png' },
      { id: 'n-2', app: 'banking', title: 'MasterCard Bank', body: 'Paycheck received: +$4,200 credited to LS-4820-0332.', time: '18m ago', icon: 'assets/images/apps/mastercard.png' }
    ]
  };
})(window);
