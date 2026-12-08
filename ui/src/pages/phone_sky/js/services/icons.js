/* ==========================================================================
   Sky Series Icons & Local SVG Artwork Generator (100% Offline, Zero CDN)
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var UI_PATHS = {
    wifi: '<path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><circle cx="12" cy="20" r="1" fill="currentColor"/>',
    signal: '<path d="M2 20h.01"/><path d="M7 20v-4"/><path d="M12 20v-8"/><path d="M17 20V8"/><path d="M22 20V4"/>',
    plane: '<path d="M17.8 19.2 16 11l3.5-3.5C21 6 21.5 4 21 3c-1-.5-3 0-4.5 1.5L13 8 4.8 6.2c-.5-.1-.9.1-1.1.5l-.3.5c-.2.5-.1 1 .3 1.3L9 12l-2 3H4l-1 1 3 2 2 3 1-1v-3l3-2 3.5 5.3c.3.4.8.5 1.3.3l.5-.2c.4-.3.6-.7.5-1.2z"/>',
    bluetooth: '<path d="m7 7 10 10-5 5V2l5 5L7 17"/>',
    phone: '<path d="M22 16.92v3a2 2 0 0 1-2.18 2 19.79 19.79 0 0 1-8.63-3.07 19.5 19.5 0 0 1-6-6 19.79 19.79 0 0 1-3.07-8.67A2 2 0 0 1 4.11 2h3a2 2 0 0 1 2 1.72 12.84 12.84 0 0 0 .7 2.81 2 2 0 0 1-.45 2.11L8.09 9.91a16 16 0 0 0 6 6l1.27-1.27a2 2 0 0 1 2.11-.45 12.84 12.84 0 0 0 2.81.7A2 2 0 0 1 22 16.92z"/>',
    phoneOff: '<path d="M10.68 13.31a16 16 0 0 0 3.41 2.6l1.27-1.27a2 2 0 0 1 2.11-.45 12.84 12.84 0 0 0 2.81.7 2 2 0 0 1 1.72 2v3a2 2 0 0 1-2.18 2 19.79 19.79 0 0 1-8.63-3.07"/><path d="M14.5 2.5 2 15"/><path d="M6.05 6.05A19.79 19.79 0 0 0 2.12 4.11 2 2 0 0 1 4.11 2h3a2 2 0 0 1 2 1.72 12.84 12.84 0 0 0 .7 2.81 2 2 0 0 1-.45 2.11L8.09 9.91"/>',
    message: '<path d="M21 11.5a8.38 8.38 0 0 1-.9 3.8 8.5 8.5 0 0 1-7.6 4.7 8.38 8.38 0 0 1-3.8-.9L3 21l1.9-5.7a8.38 8.38 0 0 1-.9-3.8 8.5 8.5 0 0 1 4.7-7.6 8.38 8.38 0 0 1 3.8-.9h.5a8.48 8.48 0 0 1 8 8v.5z"/>',
    search: '<circle cx="11" cy="11" r="8"/><path d="m21 21-4.3-4.3"/>',
    plus: '<path d="M12 5v14"/><path d="M5 12h14"/>',
    back: '<path d="m15 18-6-6 6-6"/>',
    chevronRight: '<path d="m9 18 6-6-6-6"/>',
    close: '<path d="M18 6 6 18"/><path d="m6 6 12 12"/>',
    trash: '<path d="M3 6h18"/><path d="M19 6v14c0 1-1 2-2 2H7c-1 0-2-1-2-2V6"/><path d="M8 6V4c0-1 1-2 2-2h4c1 0 2 1 2 2v2"/>',
    send: '<path d="m22 2-7 20-4-9-9-4Z"/><path d="M22 2 11 13"/>',
    mic: '<path d="M12 2a3 3 0 0 0-3 3v7a3 3 0 0 0 6 0V5a3 3 0 0 0-3-3Z"/><path d="M19 10v2a7 7 0 0 1-14 0v-2"/><line x1="12" x2="12" y1="19" y2="22"/>',
    micOff: '<line x1="2" x2="22" y1="2" y2="22"/><path d="M18.89 13.23A7.12 7.12 0 0 0 19 12v-2"/><path d="M5 10v2a7 7 0 0 0 12 5"/><path d="M15 9.34V5a3 3 0 0 0-5.68-1.33"/><path d="M9 9v3a3 3 0 0 0 5.12 2.12"/>',
    volume: '<polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/>',
    volumeOff: '<polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><line x1="22" x2="16" y1="9" y2="15"/><line x1="16" x2="22" y1="9" y2="15"/>',
    sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2"/><path d="M12 20v2"/><path d="m4.93 4.93 1.41 1.41"/><path d="m17.66 17.66 1.41 1.41"/><path d="M2 12h2"/><path d="M20 12h2"/><path d="m6.34 17.66-1.41 1.41"/><path d="m19.07 4.93-1.41 1.41"/>',
    moon: '<path d="M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9Z"/>',
    cloud: '<path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9Z"/>',
    rain: '<path d="M4 14.899A7 7 0 1 1 15.71 8h1.79a4.5 4.5 0 0 1 2.5 8.242"/><path d="M16 14v6"/><path d="M8 14v6"/><path d="M12 16v6"/>',
    thunder: '<path d="M6 16.326A7 7 0 1 1 15.71 8h1.79a4.5 4.5 0 0 1 .5 8.973"/><path d="m13 12-3 5h4l-3 5"/>',
    fog: '<path d="M4 14.899A7 7 0 1 1 15.71 8h1.79a4.5 4.5 0 0 1 2.5 8.242"/><path d="M5 19h14"/><path d="M7 22h10"/>',
    flashlight: '<path d="M18 6c0 2-2 2-2 4v10a2 2 0 0 1-2 2h-4a2 2 0 0 1-2-2V10c0-2-2-2-2-4V2h12z"/><line x1="6" x2="18" y1="6" y2="6"/>',
    camera: '<path d="M14.5 4h-5L7 7H4a2 2 0 0 0-2 2v9a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2V9a2 2 0 0 0-2-2h-3l-2.5-3z"/><circle cx="12" cy="13" r="3"/>',
    clock: '<circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/>',
    calculator: '<rect width="16" height="20" x="4" y="2" rx="2"/><line x1="8" x2="16" y1="6" y2="6"/><line x1="8" x2="8.01" y1="10" y2="10"/><line x1="12" x2="12.01" y1="10" y2="10"/><line x1="16" x2="16.01" y1="10" y2="10"/><line x1="8" x2="8.01" y1="14" y2="14"/><line x1="12" x2="12.01" y1="14" y2="14"/><line x1="16" x2="16.01" y1="14" y2="14"/>',
    play: '<polygon points="6 3 20 12 6 21 6 3" fill="currentColor"/>',
    pause: '<rect x="6" y="4" width="4" height="16" fill="currentColor"/><rect x="14" y="4" width="4" height="16" fill="currentColor"/>',
    prev: '<polygon points="19 20 9 12 19 4 19 20" fill="currentColor"/><line x1="5" x2="5" y1="19" y2="5"/>',
    next: '<polygon points="5 4 15 12 5 20 5 4" fill="currentColor"/><line x1="19" x2="19" y1="5" y2="19"/>',
    heart: '<path d="M19 14c1.49-1.46 3-3.21 3-5.5A5.5 5.5 0 0 0 16.5 3c-1.76 0-3 .5-4.5 2-1.5-1.5-2.74-2-4.5-2A5.5 5.5 0 0 0 2 8.5c0 2.3 1.5 4.05 3 5.5l7 7Z"/>',
    star: '<polygon points="12 2 15.09 8.26 22 9.27 17 14.14 18.18 21.02 12 17.77 5.82 21.02 7 14.14 2 9.27 8.91 8.26 12 2"/>',
    mapPin: '<path d="M20 10c0 6-8 12-8 12s-8-6-8-12a8 8 0 0 1 16 0Z"/><circle cx="12" cy="10" r="3"/>',
    navigation: '<polygon points="3 11 22 2 13 21 11 13 3 11"/>',
    radio: '<path d="M4.9 19.1C1 15.2 1 8.8 4.9 4.9"/><path d="M7.8 16.2c-2.3-2.3-2.3-6.1 0-8.5"/><circle cx="12" cy="12" r="2"/><path d="M16.2 7.8c2.3 2.3 2.3 6.1 0 8.5"/><path d="M19.1 4.9C23 8.8 23 15.1 19.1 19"/>',
    bank: '<rect width="20" height="14" x="2" y="5" rx="2"/><line x1="2" x2="22" y1="10" y2="10"/>',
    arrowUpRight: '<path d="M7 7h10v10"/><path d="M7 17 17 7"/>',
    arrowDownLeft: '<path d="M17 7 7 17"/><path d="M17 17H7V7"/>',
    user: '<path d="M19 21v-2a4 4 0 0 0-4-4H9a4 4 0 0 0-4 4v2"/><circle cx="12" cy="7" r="4"/>',
    grid: '<rect width="7" height="7" x="3" y="3" rx="1"/><rect width="7" height="7" x="14" y="3" rx="1"/><rect width="7" height="7" x="14" y="14" rx="1"/><rect width="7" height="7" x="3" y="14" rx="1"/>',
    lock: '<rect width="18" height="11" x="3" y="11" rx="2" ry="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/>',
    bell: '<path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9"/><path d="M10.3 21a1.94 1.94 0 0 0 3.4 0"/>',
    pin: '<line x1="12" x2="12" y1="17" y2="22"/><path d="M5 17h14v-1.76a2 2 0 0 0-1.11-1.79l-1.78-.9A2 2 0 0 1 15 10.76V6h1a2 2 0 0 0 0-4H8a2 2 0 0 0 0 4h1v4.76a2 2 0 0 1-1.11 1.79l-1.78.9A2 2 0 0 0 5 15.24Z"/>',
    refresh: '<path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8"/><path d="M3 3v5h5"/>',
    check: '<polyline points="20 6 9 17 4 12"/>',
    alert: '<circle cx="12" cy="12" r="10"/><line x1="12" x2="12" y1="8" y2="12"/><line x1="12" x2="12.01" y1="16" y2="16"/>',
    image: '<rect width="18" height="18" x="3" y="3" rx="2" ry="2"/><circle cx="9" cy="9" r="2"/><path d="m21 15-3.086-3.086a2 2 0 0 0-2.828 0L6 21"/>',
    backspace: '<path d="M21 4H8l-7 8 7 8h13a2 2 0 0 0 2-2V6a2 2 0 0 0-2-2z"/><line x1="18" x2="12" y1="9" y2="15"/><line x1="12" x2="18" y1="9" y2="15"/>',
    flip: '<path d="M11 19H4a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2h5"/><path d="M13 5h7a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2h-5"/><circle cx="12" cy="12" r="3"/>'
  };

  function uiIcon(name, size, extraClass) {
    var s = size || 18;
    var path = UI_PATHS[name] || UI_PATHS.alert;
    return '<svg class="sky-svg ' + (extraClass || '') + '" width="' + s + '" height="' + s +
      '" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">' +
      path + '</svg>';
  }

  /* Sky Phone iOS-Style App Icons (Crisp Vector Tiles) */
  var APP_ICONS = {
    phone: { bg: 'linear-gradient(180deg, #5ef078 0%, #24b94b 100%)', svg: '<path d="M22 16.92v3a2 2 0 0 1-2.18 2 19.79 19.79 0 0 1-8.63-3.07 19.5 19.5 0 0 1-6-6 19.79 19.79 0 0 1-3.07-8.67A2 2 0 0 1 4.11 2h3a2 2 0 0 1 2 1.72 12.84 12.84 0 0 0 .7 2.81 2 2 0 0 1-.45 2.11L8.09 9.91a16 16 0 0 0 6 6l1.27-1.27a2 2 0 0 1 2.11-.45 12.84 12.84 0 0 0 2.81.7A2 2 0 0 1 22 16.92z" fill="#fff"/>' },
    messages: { bg: 'linear-gradient(180deg, #5ef078 0%, #1db954 100%)', svg: '<path d="M12 3C6.5 3 2 6.8 2 11.5c0 2.2 1 4.2 2.7 5.7-.3 1.4-1.2 2.7-1.9 3.3 1.8 0 3.7-.6 5-1.4 1.3.4 2.7.6 4.2.6 5.5 0 10-3.8 10-8.2S17.5 3 12 3z" fill="#fff"/>' },
    banking: { bg: 'linear-gradient(160deg, #0d4a6e 0%, #071d30 100%)', svg: '<rect x="3" y="6" width="18" height="12" rx="3" fill="none" stroke="#64d2ff" stroke-width="2"/><path d="M3 10h18" stroke="#64d2ff" stroke-width="2"/><circle cx="16.5" cy="14.5" r="1.5" fill="#30d158"/>' },
    maps: { bg: 'linear-gradient(160deg, #30d158 0%, #0a84ff 60%, #5e5ce6 100%)', svg: '<path d="M12 22s7-6.2 7-12a7 7 0 1 0-14 0c0 5.8 7 12 7 12z" fill="#fff"/><circle cx="12" cy="10" r="2.6" fill="#0a84ff"/>' },
    settings: { bg: 'linear-gradient(180deg, #a8abb2 0%, #63666e 100%)', svg: '<circle cx="12" cy="12" r="3.2" fill="none" stroke="#fff" stroke-width="2.2"/><path d="M12 2v3M12 19v3M4.93 4.93l2.12 2.12M16.95 16.95l2.12 2.12M2 12h3M19 12h3M4.93 19.07l2.12-2.12M16.95 7.05l2.12-2.12" stroke="#fff" stroke-width="2.2" stroke-linecap="round"/>' },
    gallery: { bg: 'linear-gradient(160deg, #ffffff 0%, #ebedf2 100%)', svg: '<circle cx="12" cy="7" r="3" fill="#ff9f0a" opacity=".88"/><circle cx="16.5" cy="10.5" r="3" fill="#ff375f" opacity=".85"/><circle cx="15" cy="16" r="3" fill="#bf5af2" opacity=".85"/><circle cx="9" cy="16" r="3" fill="#0a84ff" opacity=".85"/><circle cx="7.5" cy="10.5" r="3" fill="#30d158" opacity=".85"/>' },
    camera: { bg: 'linear-gradient(180deg, #3c3d42 0%, #1c1d21 100%)', svg: '<path d="M5 8h2.5l1.5-2h6l1.5 2H19a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-8a2 2 0 0 1 2-2z" fill="#d1d1d6"/><circle cx="12" cy="13.5" r="3.5" fill="#1c1d21" stroke="#0a84ff" stroke-width="1.6"/>' },
    weather: { bg: 'linear-gradient(180deg, #43a4ff 0%, #185bd6 100%)', svg: '<circle cx="15.5" cy="8.5" r="3.5" fill="#ffd60a"/><path d="M7 18h10a3.5 3.5 0 0 0 .4-6.98A5 5 0 0 0 7.6 9.8 3.5 3.5 0 0 0 7 18z" fill="#fff"/>' },
    clock: { bg: 'linear-gradient(180deg, #1c1c1e 0%, #09090b 100%)', svg: '<circle cx="12" cy="12" r="8.5" fill="#fff"/><path d="M12 7v5l3.5 2" stroke="#000" stroke-width="2" stroke-linecap="round"/><circle cx="12" cy="12" r="1.3" fill="#ff9f0a"/>' },
    calculator: { bg: 'linear-gradient(180deg, #2c2c2e 0%, #141416 100%)', svg: '<rect x="5" y="4" width="14" height="4" rx="1.5" fill="#8e8e93"/><circle cx="7" cy="12" r="1.6" fill="#fff"/><circle cx="12" cy="12" r="1.6" fill="#fff"/><circle cx="17" cy="12" r="1.6" fill="#ff9f0a"/><circle cx="7" cy="17" r="1.6" fill="#fff"/><circle cx="12" cy="17" r="1.6" fill="#fff"/><circle cx="17" cy="17" r="1.6" fill="#ff9f0a"/>' },
    notes: { bg: 'linear-gradient(180deg, #ffd60a 0%, #ff9f0a 28%, #ffffff 28.5%, #f5f5f7 100%)', svg: '<line x1="6" y1="11" x2="18" y2="11" stroke="#c7c7cc" stroke-width="1.6"/><line x1="6" y1="15" x2="18" y2="15" stroke="#c7c7cc" stroke-width="1.6"/><line x1="6" y1="19" x2="14" y2="19" stroke="#c7c7cc" stroke-width="1.6"/>' },
    music: { bg: 'linear-gradient(160deg, #ff375f 0%, #d91b42 100%)', svg: '<path d="M9 17.5V7l10-2v10.5" fill="none" stroke="#fff" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/><circle cx="6.5" cy="17.5" r="2.5" fill="#fff"/><circle cx="16.5" cy="15.5" r="2.5" fill="#fff"/>' },
    radio: { bg: 'linear-gradient(160deg, #ff9f0a 0%, #d65a00 100%)', svg: '<circle cx="12" cy="13" r="2.2" fill="#fff"/><path d="M8.5 9.5a5 5 0 0 0 0 7M15.5 9.5a5 5 0 0 1 0 7M5.5 6.5a9.2 9.2 0 0 0 0 13M18.5 6.5a9.2 9.2 0 0 1 0 13" fill="none" stroke="#fff" stroke-width="1.9" stroke-linecap="round"/>' },
    social: { bg: 'linear-gradient(160deg, #38bdf8 0%, #2563eb 100%)', svg: '<path d="M21 11.5a8.4 8.4 0 0 1-.9 3.8 8.5 8.5 0 0 1-7.6 4.7 8.4 8.4 0 0 1-3.8-.9L3 21l1.9-5.7a8.4 8.4 0 0 1-.9-3.8 8.5 8.5 0 0 1 4.7-7.6 8.4 8.4 0 0 1 3.8-.9h.5a8.5 8.5 0 0 1 8 8v.5z" fill="#fff"/>' },
    services: { bg: 'linear-gradient(160deg, #ef4444 0%, #b91c1c 100%)', svg: '<path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z" fill="none" stroke="#fff" stroke-width="2.1"/><path d="M9 12h6M12 9v6" stroke="#fff" stroke-width="2.1" stroke-linecap="round"/>' },
    garage: { bg: 'linear-gradient(160deg, #5e5ce6 0%, #2c2a7a 100%)', svg: '<path d="M5 16.5h14v-4.2l-2-4.3H7l-2 4.3v4.2z" fill="none" stroke="#fff" stroke-width="2" stroke-linejoin="round"/><circle cx="8" cy="14.2" r="1.2" fill="#64d2ff"/><circle cx="16" cy="14.2" r="1.2" fill="#64d2ff"/>' },
    ride: { bg: 'linear-gradient(160deg, #30d158 0%, #0d7a36 100%)', svg: '<circle cx="6.5" cy="16" r="2.4" fill="none" stroke="#fff" stroke-width="2"/><circle cx="17.5" cy="16" r="2.4" fill="none" stroke="#fff" stroke-width="2"/><path d="M9 16h3.8l2-5.5H11l-2 5.5zM14.5 10.5H17" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>' },
    airdrop: { bg: 'linear-gradient(160deg, #38bdf8 0%, #0a84ff 100%)', svg: '<circle cx="12" cy="14" r="2" fill="#fff"/><path d="M8.5 17.5a5.2 5.2 0 1 1 7 0M5.5 20a9.2 9.2 0 1 1 13 0" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round"/>' },
    contacts_plus: { bg: 'linear-gradient(160deg, #6366f1 0%, #3730a3 100%)', svg: '<circle cx="12" cy="8.5" r="3.2" fill="#fff"/><path d="M5.5 19c.7-3.3 3.2-5 6.5-5s5.8 1.7 6.5 5" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round"/>' },
    appstore: { bg: 'linear-gradient(180deg, #2ea8ff 0%, #0066e6 100%)', svg: '<path d="M12 5.5 6.5 16.5M12 5.5l5.5 11M5.5 14h13" stroke="#fff" stroke-width="2.3" stroke-linecap="round"/>' },
    notifications: { bg: 'linear-gradient(160deg, #ff453a 0%, #bf1b15 100%)', svg: '<path d="M18 8a6 6 0 0 0-12 0c0 6-2 8-2 8h16s-2-2-2-8" fill="#fff"/><circle cx="12" cy="19.5" r="1.8" fill="#fff"/>' }
  };

  function appIcon(appId, size) {
    var def = APP_ICONS[appId] || APP_ICONS.settings;
    var s = size || 56;
    return '<div style="width:' + s + 'px;height:' + s + 'px;background:' + def.bg +
      ';display:flex;align-items:center;justify-content:center;border-radius:inherit;">' +
      '<svg width="' + Math.round(s * 0.6) + '" height="' + Math.round(s * 0.6) + '" viewBox="0 0 24 24">' +
      def.svg + '</svg></div>';
  }

  /* Local San Andreas SVG Artwork Generator (Offline Gallery & Camera Captures) */
  function getSceneDataUri(scene) {
    var palettes = {
      skyline: { top: '#0c1b3a', mid: '#3a2d6b', bot: '#ff7b54', shapes: '<rect x="18" y="88" width="22" height="72" fill="#11172a"/><rect x="44" y="60" width="26" height="100" fill="#0d1324"/><rect x="75" y="76" width="20" height="84" fill="#141c33"/><rect x="100" y="46" width="28" height="114" fill="#0b1020"/><rect x="132" y="82" width="24" height="78" fill="#151d36"/><circle cx="128" cy="36" r="14" fill="#ffd60a" opacity=".85"/>' },
      beach: { top: '#2b1e4a', mid: '#c84b6b', bot: '#ff9f43', shapes: '<circle cx="90" cy="86" r="26" fill="#ffd60a" opacity=".9"/><rect x="0" y="102" width="180" height="58" fill="#143a5c"/><path d="M0 112 Q45 106 90 112 T180 112" stroke="#ffd60a" stroke-width="2" fill="none" opacity=".6"/><path d="M22 140 L30 92 L38 140" stroke="#0d1522" stroke-width="4" fill="none"/>' },
      chiliad: { top: '#192a3e', mid: '#3b5978', bot: '#8fb4c9', shapes: '<polygon points="0,160 66,56 130,160" fill="#1e2d3b"/><polygon points="62,160 128,74 180,160" fill="#16222d"/><polygon points="55,74 66,56 77,74" fill="#e8f1f5"/><rect x="0" y="122" width="180" height="16" fill="#ffffff" opacity=".2"/>' },
      venturas: { top: '#090617', mid: '#2c1147', bot: '#6e1958', shapes: '<rect x="20" y="64" width="32" height="96" fill="#190e2e" stroke="#ff375f" stroke-width="2"/><rect x="64" y="48" width="44" height="112" fill="#150b29" stroke="#64d2ff" stroke-width="2"/><rect x="120" y="72" width="38" height="88" fill="#1b0e30" stroke="#ffd60a" stroke-width="2"/><circle cx="86" cy="70" r="8" fill="#ffd60a"/>' },
      downtown: { top: '#070f1f', mid: '#122645', bot: '#1b3f66', shapes: '<rect x="16" y="70" width="30" height="90" fill="#0d1b30"/><rect x="54" y="44" width="36" height="116" fill="#0a1628"/><rect x="98" y="62" width="30" height="98" fill="#0e1e36"/><rect x="134" y="84" width="32" height="76" fill="#10223d"/><circle cx="72" cy="60" r="2" fill="#64d2ff"/><circle cx="72" cy="74" r="2" fill="#64d2ff"/><circle cx="112" cy="80" r="2" fill="#ffd60a"/>' },
      bridge: { top: '#1d2d3a', mid: '#486073', bot: '#7a8f9e', shapes: '<rect x="0" y="114" width="180" height="46" fill="#1b3244"/><line x1="0" y1="108" x2="180" y2="108" stroke="#c8372d" stroke-width="5"/><line x1="48" y1="42" x2="48" y2="128" stroke="#c8372d" stroke-width="6"/><line x1="132" y1="42" x2="132" y2="128" stroke="#c8372d" stroke-width="6"/><path d="M0 90 Q48 44 90 96 T180 90" fill="none" stroke="#d9453a" stroke-width="2.5"/>' }
    };
    var p = palettes[scene] || palettes.skyline;
    var svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 180 160">' +
      '<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1">' +
      '<stop offset="0%" stop-color="' + p.top + '"/>' +
      '<stop offset="55%" stop-color="' + p.mid + '"/>' +
      '<stop offset="100%" stop-color="' + p.bot + '"/>' +
      '</linearGradient></defs>' +
      '<rect width="180" height="160" fill="url(#g)"/>' + p.shapes + '</svg>';
    return 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent(svg);
  }

  Sky.Icons = {
    ui: uiIcon,
    app: appIcon,
    sceneUri: getSceneDataUri
  };
})(window);
