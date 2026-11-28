/* ==========================================================================
   Mock Data Loader & Offline Fallback (Works on both http/cef:// and file://)
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var DEFAULT_MOCK_DATA = {
    meta: {
      version: '1.0.0',
      mode: 'mock',
      serverName: 'Los Santos Roleplay CEF',
      note: 'Mock development dataset — tidak terhubung ke database server SA-MP.'
    },
    device: {
      ownerName: 'Daren Pratama',
      phoneNumber: '555-0148',
      carrier: 'SkyTel 5G',
      simSerial: '8962-0109-4482-9012',
      imei: '35-894110-482910-7',
      model: 'Sky Series 15 Pro Max',
      osVersion: 'SkyOS 18.2 (SA-MP CEF)',
      battery: 86,
      charging: false,
      signal: 4,
      time: { hour: 21, minute: 42, day: 'Friday', date: 'Nov 28' }
    },
    settings: {
      theme: 'dark',
      performanceMode: false,
      wallpaperHome: 'aurora',
      wallpaperLock: 'midnight',
      frameColor: 'black',
      scale: 1.0,
      brightness: 88,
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
    installedOptionalApps: ['weather', 'clock', 'calculator', 'notes', 'music', 'radio'],
    contacts: [
      { id: 'c-1', name: 'Raka Wijaya', number: '555-0192', role: 'Mechanic — Idlewood', notes: 'Langganan servis Sultan & Infernus', favorite: true, color: '#0a84ff' },
      { id: 'c-2', name: 'Nadia Kusuma', number: '555-0134', role: 'LS Medical Center', notes: 'Dokter jaga ASGH', favorite: true, color: '#ff375f' },
      { id: 'c-3', name: 'Bima Santoso', number: '555-0177', role: 'Sky Logistics', notes: 'Partner hauling Ocean Docks', favorite: true, color: '#30d158' },
      { id: 'c-4', name: 'LSPD Dispatch', number: '911', role: 'Emergency Service', notes: 'Pershing Square HQ', favorite: false, color: '#5e5ce6' },
      { id: 'c-5', name: 'Siti Rahma', number: '555-0165', role: 'SAN News', notes: 'Produser siaran malam', favorite: false, color: '#ff9f0a' },
      { id: 'c-6', name: 'Vino Mahendra', number: '555-0120', role: 'Vinewood Dealer', notes: 'Showroom kendaraan sport', favorite: true, color: '#64d2ff' }
    ],
    recents: [
      { id: 'r-1', name: 'Raka Wijaya', number: '555-0192', type: 'incoming', duration: 148, timestamp: '21:18', missed: false },
      { id: 'r-2', name: 'Nadia Kusuma', number: '555-0134', type: 'missed', duration: 0, timestamp: '20:05', missed: true },
      { id: 'r-3', name: 'Bima Santoso', number: '555-0177', type: 'outgoing', duration: 312, timestamp: '18:40', missed: false },
      { id: 'r-4', name: '555-0999', number: '555-0999', type: 'missed', duration: 0, timestamp: 'Yesterday', missed: true }
    ],
    messages: [
      {
        id: 't-1',
        number: '555-0192',
        name: 'Raka Wijaya',
        unread: 1,
        messages: [
          { id: 'm-101', sender: 'them', text: 'Bro, mobil Sultan kamu udah selesai repaint di Idlewood.', timestamp: '21:10' },
          { id: 'm-102', sender: 'me', text: 'Mantap! Total biaya berapa Rak?', timestamp: '21:12' },
          { id: 'm-103', sender: 'them', text: 'Cuma $1,250 aja. Langsung ke garasi ya sebelum tutup jam 10.', timestamp: '21:15' }
        ]
      },
      {
        id: 't-2',
        number: '555-0134',
        name: 'Nadia Kusuma',
        unread: 0,
        messages: [
          { id: 'm-201', sender: 'them', text: 'Jangan lupa mampir Santa Maria Beach nanti malam ya.', timestamp: '19:45' },
          { id: 'm-202', sender: 'me', text: 'Siap, aku berangkat habis jemput mobil dari bengkel.', timestamp: '19:50' }
        ]
      },
      {
        id: 't-3',
        number: '555-0177',
        name: 'Bima Santoso',
        unread: 0,
        messages: [
          { id: 'm-301', sender: 'them', text: 'Konvoi hauling ke Las Venturas besok jam 8 pagi, masuk frekuensi 104.5 MHz.', timestamp: '17:30' }
        ]
      }
    ],
    banking: {
      accountNumber: 'LS-4820-9914',
      balance: 84650,
      cash: 4250,
      cardHolder: 'DAREN PRATAMA',
      weeklyStats: [
        { day: 'Sat', in: 4200, out: 1800 },
        { day: 'Sun', in: 6800, out: 2400 },
        { day: 'Mon', in: 3100, out: 1500 },
        { day: 'Tue', in: 9200, out: 3900 },
        { day: 'Wed', in: 5400, out: 2100 },
        { day: 'Thu', in: 7900, out: 4600 },
        { day: 'Fri', in: 6350, out: 1250 }
      ],
      transactions: [
        { id: 'tx-1', title: 'Paycheck — Sky Logistics', counterparty: 'LS Treasury', account: 'LS-0001-0000', amount: 6350, type: 'income', category: 'Salary', timestamp: 'Today, 20:00', note: 'Hauling bonus Ocean Docks -> Bayside' },
        { id: 'tx-2', title: 'Idlewood Auto Workshop', counterparty: 'Raka Wijaya', account: 'LS-3109-4421', amount: -1250, type: 'expense', category: 'Automotive', timestamp: 'Today, 18:15', note: 'Engine tune-up & titanium paint' },
        { id: 'tx-3', title: 'Transfer from Vino', counterparty: 'Vino Mahendra', account: 'LS-7721-1088', amount: 4500, type: 'income', category: 'Transfer', timestamp: 'Yesterday, 22:10', note: 'Komisi penjualan kendaraan' },
        { id: 'tx-4', title: '24/7 Market Market St.', counterparty: '24/7 Retail', account: 'LS-9002-1182', amount: -320, type: 'expense', category: 'Shopping', timestamp: 'Yesterday, 14:40', note: 'Snack, air mineral & pulsa' },
        { id: 'tx-5', title: 'ASGH Medical Insurance', counterparty: 'LS Health Dept', account: 'LS-0002-0911', amount: -750, type: 'expense', category: 'Health', timestamp: 'Nov 25, 11:05', note: 'Premi bulanan' }
      ]
    },
    gps: {
      player: { x: 1481.2, y: -1742.5, z: 13.5, zone: 'Pershing Square', street: 'Commerce Blvd, Los Santos' },
      activeWaypoint: null,
      mapStyle: 'default',
      pois: [
        { id: 'poi-1', name: 'City Hall (Pershing Square)', category: 'Government', x: 1481.0, y: -1770.0, z: 18.8, color: '#0a84ff' },
        { id: 'poi-2', name: 'LSPD Headquarters', category: 'Emergency', x: 1554.5, y: -1675.6, z: 16.2, color: '#5e5ce6' },
        { id: 'poi-3', name: 'All Saints General Hospital', category: 'Emergency', x: 1172.8, y: -1323.3, z: 15.4, color: '#ff453a' },
        { id: 'poi-4', name: 'Santa Maria Beach Pier', category: 'Leisure', x: 389.8, y: -2028.4, z: 7.8, color: '#30d158' },
        { id: 'poi-5', name: 'Vinewood Sign', category: 'Landmark', x: 1415.2, y: -808.5, z: 85.0, color: '#ff9f0a' },
        { id: 'poi-6', name: 'San Fierro Downtown', category: 'City', x: -1988.4, y: 137.8, z: 27.6, color: '#64d2ff' },
        { id: 'poi-7', name: 'Las Venturas The Strip', category: 'City', x: 2024.1, y: 1007.9, z: 10.8, color: '#bf5af2' },
        { id: 'poi-8', name: 'Mount Chiliad Peak', category: 'Landmark', x: -2233.6, y: -1737.4, z: 480.8, color: '#30d158' }
      ],
      markers: [
        { id: 'mk-1', name: 'Bengkel Raka (Idlewood)', x: 1911.4, y: -1776.2, color: '#ff9f0a' },
        { id: 'mk-2', name: 'Gudang Ocean Docks', x: 2480.2, y: -2118.4, color: '#0a84ff' }
      ]
    },
    gallery: [
      { id: 'ph-1', title: 'Los Santos Skyline', location: 'Vinewood Hills', timestamp: 'Nov 28, 19:20', favorite: true, scene: 'skyline' },
      { id: 'ph-2', title: 'Santa Maria Sunset', location: 'Santa Maria Beach', timestamp: 'Nov 27, 18:04', favorite: true, scene: 'beach' },
      { id: 'ph-3', title: 'Mount Chiliad Mist', location: 'Whetstone', timestamp: 'Nov 26, 07:15', favorite: false, scene: 'chiliad' },
      { id: 'ph-4', title: 'Las Venturas Neon', location: 'The Strip', timestamp: 'Nov 24, 23:41', favorite: true, scene: 'venturas' },
      { id: 'ph-5', title: 'Pershing Square Night', location: 'Downtown LS', timestamp: 'Nov 22, 21:09', favorite: false, scene: 'downtown' },
      { id: 'ph-6', title: 'Gant Bridge Fog', location: 'San Fierro', timestamp: 'Nov 20, 06:50', favorite: false, scene: 'bridge' }
    ],
    weather: {
      currentRegion: 'Los Santos',
      regions: [
        {
          name: 'Los Santos', temp: 26, high: 29, low: 21, condition: 'clear', label: 'Clear Night',
          feelsLike: 27, wind: '11 km/h', humidity: '62%', rain: '5%',
          hourly: [
            { time: 'Now', icon: 'moon', temp: 26 }, { time: '22:00', icon: 'moon', temp: 25 },
            { time: '23:00', icon: 'cloud', temp: 24 }, { time: '00:00', icon: 'cloud', temp: 23 },
            { time: '01:00', icon: 'moon', temp: 22 }, { time: '02:00', icon: 'moon', temp: 21 }
          ]
        },
        {
          name: 'San Fierro', temp: 18, high: 21, low: 14, condition: 'rain', label: 'Coastal Rain',
          feelsLike: 16, wind: '24 km/h', humidity: '88%', rain: '75%',
          hourly: [
            { time: 'Now', icon: 'rain', temp: 18 }, { time: '22:00', icon: 'rain', temp: 17 },
            { time: '23:00', icon: 'cloud', temp: 16 }, { time: '00:00', icon: 'fog', temp: 15 },
            { time: '01:00', icon: 'fog', temp: 15 }, { time: '02:00', icon: 'cloud', temp: 14 }
          ]
        },
        {
          name: 'Las Venturas', temp: 33, high: 38, low: 25, condition: 'sunny', label: 'Desert Clear',
          feelsLike: 34, wind: '8 km/h', humidity: '24%', rain: '0%',
          hourly: [
            { time: 'Now', icon: 'sun', temp: 33 }, { time: '22:00', icon: 'moon', temp: 31 },
            { time: '23:00', icon: 'moon', temp: 29 }, { time: '00:00', icon: 'moon', temp: 27 },
            { time: '01:00', icon: 'moon', temp: 26 }, { time: '02:00', icon: 'moon', temp: 25 }
          ]
        },
        {
          name: 'Mount Chiliad', temp: 12, high: 15, low: 7, condition: 'thunder', label: 'Mountain Storm',
          feelsLike: 9, wind: '38 km/h', humidity: '92%', rain: '90%',
          hourly: [
            { time: 'Now', icon: 'thunder', temp: 12 }, { time: '22:00', icon: 'thunder', temp: 11 },
            { time: '23:00', icon: 'rain', temp: 10 }, { time: '00:00', icon: 'rain', temp: 9 },
            { time: '01:00', icon: 'fog', temp: 8 }, { time: '02:00', icon: 'fog', temp: 7 }
          ]
        }
      ]
    },
    clock: {
      worldClocks: [
        { city: 'Los Santos', offset: 'Local', time: '21:42' },
        { city: 'Jakarta (WIB)', offset: '+7 HRS', time: '04:42' },
        { city: 'Tokyo', offset: '+9 HRS', time: '06:42' },
        { city: 'London', offset: 'UTC+0', time: '21:42' }
      ],
      alarms: [
        { id: 'al-1', time: '07:30', label: 'Shift Sky Logistics', enabled: true, repeat: 'Mon - Fri' },
        { id: 'al-2', time: '20:00', label: 'Rapat Komunitas Mobil', enabled: false, repeat: 'Saturday' }
      ]
    },
    notes: [
      { id: 'n-1', title: 'Jadwal Hauling & Frekuensi', body: 'Konvoi jam 08:00 dari Ocean Docks menuju Bayside.\nFrekuensi utama: 104.5 MHz\nCadangan: 88.2 MHz\nBawa repair kit & jerigen bensin.', updatedAt: 'Today, 20:15', pinned: true },
      { id: 'n-2', title: 'Daftar Modifikasi Sultan', body: '- Twin Turbo stage 2\n- Velg Shadow\n- Nitrous x5\n- Cat Titanium Midnight (Bengkel Raka)', updatedAt: 'Yesterday, 16:40', pinned: false }
    ],
    music: {
      tracks: [
        { id: 'tr-1', title: 'Midnight Vinewood', artist: 'Synthwave LS', album: 'Neon Boulevard', duration: 214, accent: '#0a84ff', bpm: 108 },
        { id: 'tr-2', title: 'Santa Maria Breeze', artist: 'Pacific Lo-Fi', album: 'West Coast Waves', duration: 186, accent: '#30d158', bpm: 92 },
        { id: 'tr-3', title: 'Venturas Drift', artist: 'K-Rose Remixed', album: 'Desert Nights', duration: 242, accent: '#bf5af2', bpm: 124 },
        { id: 'tr-4', title: 'Idlewood Rain', artist: 'Grove Beats', album: 'South Central Tape', duration: 198, accent: '#ff9f0a', bpm: 86 }
      ]
    },
    radio: {
      connected: false,
      frequency: '104.5',
      secondaryFrequency: '88.2',
      volume: 80,
      speaker: true,
      callsign: 'SKY-14',
      badge: 'LOGISTICS',
      history: ['104.5', '88.2', '91.1', '420.0'],
      members: [
        { id: 'rm-1', name: 'Bima Santoso', callsign: 'LOG-01', talking: false },
        { id: 'rm-2', name: 'Raka Wijaya', callsign: 'MECH-07', talking: true },
        { id: 'rm-3', name: 'Daren Pratama', callsign: 'SKY-14', talking: false }
      ]
    },
    notifications: [
      { id: 'nt-1', appId: 'messages', title: 'Raka Wijaya', body: 'Cuma $1,250 aja. Langsung ke garasi ya sebelum tutup jam 10.', timestamp: '2m ago' },
      { id: 'nt-2', appId: 'banking', title: 'Sky Bank', body: 'Dana masuk +$6,350 dari LS Treasury (Paycheck).', timestamp: '1h ago' },
      { id: 'nt-3', appId: 'phone', title: 'Missed Call', body: 'Nadia Kusuma mencoba menghubungi Anda.', timestamp: '1h ago' }
    ],
    appStore: [
      { id: 'weather', name: 'Weather', category: 'Utilities', rating: '4.9', size: '14 MB', desc: 'Prakiraan cuaca real-time seluruh wilayah San Andreas.', required: false },
      { id: 'clock', name: 'Clock', category: 'Utilities', rating: '4.8', size: '9 MB', desc: 'Jam dunia, alarm, stopwatch, dan timer terintegrasi Dynamic Island.', required: false },
      { id: 'calculator', name: 'Calculator', category: 'Utilities', rating: '4.7', size: '6 MB', desc: 'Kalkulator dasar dan ilmiah lengkap dengan riwayat hitung.', required: false },
      { id: 'notes', name: 'Notes', category: 'Productivity', rating: '4.9', size: '11 MB', desc: 'Catat koordinat, jadwal konvoi, dan daftar tugas harian Anda.', required: false },
      { id: 'music', name: 'Music', category: 'Media', rating: '4.8', size: '22 MB', desc: 'Pemutar musik lokal terintegrasi Dynamic Island & Control Center.', required: false },
      { id: 'radio', name: 'Radio', category: 'Communication', rating: '4.9', size: '12 MB', desc: 'Komunikasi frekuensi MHz multi-kanal untuk tim & fraksi SA-MP.', required: false }
    ]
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
