(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function svg(body, size, extra) {
    var s = size || 20;
    return '<svg xmlns="http://www.w3.org/2000/svg" width="' + s + '" height="' + s + '" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" ' + (extra || '') + '>' + body + '</svg>';
  }

  var Icons = {
    chevronLeft: function (s) { return svg('<polyline points="15 18 9 12 15 6"></polyline>', s || 20); },
    chevronRight: function (s) { return svg('<polyline points="9 18 15 12 9 6"></polyline>', s || 16); },
    chevronDown: function (s) { return svg('<polyline points="6 9 12 15 18 9"></polyline>', s || 18); },
    chevronUp: function (s) { return svg('<polyline points="18 15 12 9 6 15"></polyline>', s || 18); },
    close: function (s) { return svg('<line x1="18" y1="6" x2="6" y2="18"></line><line x1="6" y1="6" x2="18" y2="18"></line>', s || 16); },
    plus: function (s) { return svg('<line x1="12" y1="5" x2="12" y2="19"></line><line x1="5" y1="12" x2="19" y2="12"></line>', s || 20); },
    search: function (s) { return svg('<circle cx="11" cy="11" r="7"></circle><line x1="20" y1="20" x2="16.2" y2="16.2"></line>', s || 16); },
    locationArrow: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 13) + '" height="' + (s || 13) + '" viewBox="0 0 24 24" fill="currentColor"><polygon points="3 11 22 2 13 21 11 13 3 11"></polygon></svg>'; },
    lock: function (s) { return svg('<rect x="5" y="11" width="14" height="10" rx="2"></rect><path d="M8 11V7a4 4 0 0 1 8 0v4"></path>', s || 16); },
    unlock: function (s) { return svg('<rect x="5" y="11" width="14" height="10" rx="2"></rect><path d="M8 11V7a4 4 0 0 1 7.6-1.7"></path>', s || 16); },
    phone: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 22) + '" height="' + (s || 22) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M22 16.92v3a2 2 0 0 1-2.18 2 19.86 19.86 0 0 1-8.63-3.07 19.5 19.5 0 0 1-6-6 19.86 19.86 0 0 1-3.07-8.67A2 2 0 0 1 4.11 2h3a2 2 0 0 1 2 1.72c.13.96.36 1.9.7 2.81a2 2 0 0 1-.45 2.11L8.09 9.91a16 16 0 0 0 6 6l1.27-1.27a2 2 0 0 1 2.11-.45c.91.34 1.85.57 2.81.7A2 2 0 0 1 22 16.92z"/></svg>'; },
    phoneOff: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 22) + '" height="' + (s || 22) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M21 15.46l-5.27-.61-2.52 2.52a15.05 15.05 0 0 1-6.59-6.59l2.53-2.53L8.54 3H3.03C2.45 13.18 10.82 21.55 21 20.97v-5.51z" transform="rotate(135 12 12)"/></svg>'; },
    message: function (s) { return svg('<path d="M21 11.5a8.38 8.38 0 0 1-.9 3.8 8.5 8.5 0 0 1-7.6 4.7 8.38 8.38 0 0 1-3.8-.9L3 21l1.9-5.7a8.38 8.38 0 0 1-.9-3.8 8.5 8.5 0 0 1 4.7-7.6 8.38 8.38 0 0 1 3.8-.9h.5a8.48 8.48 0 0 1 8 8v.5z"></path>', s || 18); },
    compose: function (s) { return svg('<path d="M11 4H4a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h14a2 2 0 0 0 2-2v-7"></path><path d="M18.5 2.5a2.12 2.12 0 0 1 3 3L12 15l-4 1 1-4 9.5-9.5z"></path>', s || 20); },
    moreCircle: function (s) { return svg('<circle cx="12" cy="12" r="9"></circle><circle cx="8.5" cy="12" r="1" fill="currentColor"></circle><circle cx="12" cy="12" r="1" fill="currentColor"></circle><circle cx="15.5" cy="12" r="1" fill="currentColor"></circle>', s || 21); },
    sun: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="#f7ce45" stroke="#f7ce45" stroke-width="2" stroke-linecap="round"><circle cx="12" cy="12" r="4.5"/><line x1="12" y1="2" x2="12" y2="4.5"/><line x1="12" y1="19.5" x2="12" y2="22"/><line x1="4.22" y1="4.22" x2="6" y2="6"/><line x1="18" y1="18" x2="19.78" y2="19.78"/><line x1="2" y1="12" x2="4.5" y2="12"/><line x1="19.5" y1="12" x2="22" y2="12"/><line x1="4.22" y1="19.78" x2="6" y2="18"/><line x1="18" y1="6" x2="19.78" y2="4.22"/></svg>'; },
    moon: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="#ffffff"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg>'; },
    sunset: function (s) { return svg('<path d="M17 18a5 5 0 0 0-10 0" stroke="#f7ce45" fill="#f7ce45"></path><line x1="12" y1="9" x2="12" y2="2"></line><polyline points="9 6 12 9 15 6"></polyline><line x1="2" y1="18" x2="22" y2="18"></line>', s || 18); },
    sunrise: function (s) { return svg('<path d="M17 18a5 5 0 0 0-10 0" stroke="#f7ce45" fill="#f7ce45"></path><line x1="12" y1="2" x2="12" y2="9"></line><polyline points="9 5 12 2 15 5"></polyline><line x1="2" y1="18" x2="22" y2="18"></line>', s || 18); },
    airplane: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 20) + '" height="' + (s || 20) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M21 16v-2l-8-5V3.5a1.5 1.5 0 0 0-3 0V9l-8 5v2l8-2.5V19l-2 1.5V22l3.5-1 3.5 1v-1.5L13 19v-5.5l8 2.5z"/></svg>'; },
    cellular: function (s) { return svg('<path d="M12 20v-8"></path><path d="M8.5 15.5a5 5 0 0 1 0-7"></path><path d="M15.5 8.5a5 5 0 0 1 0 7"></path><path d="M5.5 18.5a9 9 0 0 1 0-13"></path><path d="M18.5 5.5a9 9 0 0 1 0 13"></path><circle cx="12" cy="12" r="1.2" fill="currentColor"></circle>', s || 20); },
    wifi: function (s) { return svg('<path d="M5 12.55a11 11 0 0 1 14.08 0"></path><path d="M8.53 16.11a6 6 0 0 1 6.95 0"></path><circle cx="12" cy="19.5" r="1" fill="currentColor"></circle>', s || 20); },
    bluetooth: function (s) { return svg('<polyline points="6.5 6.5 17.5 17.5 12 23 12 1 17.5 6.5 6.5 17.5"></polyline>', s || 19); },
    bell: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M18 8A6 6 0 0 0 6 8c0 7-3 9-3 9h18s-3-2-3-9"/><path d="M13.73 21a2 2 0 0 1-3.46 0"/></svg>'; },
    volume: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 20) + '" height="' + (s || 20) + '" viewBox="0 0 24 24" fill="currentColor"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/></svg>'; },
    faceId: function (s) { return svg('<path d="M7 3H5a2 2 0 0 0-2 2v2"></path><path d="M17 3h2a2 2 0 0 1 2 2v2"></path><path d="M21 17v2a2 2 0 0 1-2 2h-2"></path><path d="M3 17v2a2 2 0 0 0 2 2h2"></path><path d="M9 9v1"></path><path d="M15 9v1"></path><path d="M12 9v3h-1"></path><path d="M9 15c.8 1 1.8 1.5 3 1.5s2.2-.5 3-1.5"></path>', s || 19); },
    flower: function (s) { return svg('<circle cx="12" cy="12" r="3"></circle><circle cx="12" cy="6" r="2.2"></circle><circle cx="12" cy="18" r="2.2"></circle><circle cx="6" cy="12" r="2.2"></circle><circle cx="18" cy="12" r="2.2"></circle>', s || 19); },
    flashlight: function (s) { return svg('<path d="M9 2h6l1 4-2 3v12a1 1 0 0 1-1 1h-2a1 1 0 0 1-1-1V9L8 6l1-4z"></path><line x1="12" y1="12" x2="12" y2="14"></line>', s || 22); },
    camera: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 22) + '" height="' + (s || 22) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M23 19a2 2 0 0 1-2 2H3a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h4l2-3h6l2 3h4a2 2 0 0 1 2 2z"/><circle cx="12" cy="13" r="4" fill="#1c1c1e"/></svg>'; },
    calculator: function (s) { return svg('<rect x="4" y="2" width="16" height="20" rx="2"></rect><line x1="8" y1="6" x2="16" y2="6"></line><circle cx="8.5" cy="11" r="1" fill="currentColor"></circle><circle cx="12" cy="11" r="1" fill="currentColor"></circle><circle cx="15.5" cy="11" r="1" fill="currentColor"></circle><circle cx="8.5" cy="15" r="1" fill="currentColor"></circle><circle cx="12" cy="15" r="1" fill="currentColor"></circle><circle cx="15.5" cy="15" r="1" fill="currentColor"></circle><circle cx="8.5" cy="18.5" r="1" fill="currentColor"></circle><circle cx="12" cy="18.5" r="1" fill="currentColor"></circle><circle cx="15.5" cy="18.5" r="1" fill="currentColor"></circle>', s || 22); },
    spotify: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 22) + '" height="' + (s || 22) + '" viewBox="0 0 24 24" fill="currentColor"><circle cx="12" cy="12" r="10"/><path d="M7.5 10.2c3-1 6.8-.8 9.4.8" fill="none" stroke="#111" stroke-width="1.8" stroke-linecap="round"/><path d="M8.3 13.2c2.4-.7 5.5-.5 7.6.7" fill="none" stroke="#111" stroke-width="1.6" stroke-linecap="round"/><path d="M9.2 16c1.9-.5 4.2-.4 5.9.5" fill="none" stroke="#111" stroke-width="1.4" stroke-linecap="round"/></svg>'; },
    play: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 20) + '" height="' + (s || 20) + '" viewBox="0 0 24 24" fill="currentColor"><polygon points="6 4 20 12 6 20 6 4"/></svg>'; },
    pause: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 20) + '" height="' + (s || 20) + '" viewBox="0 0 24 24" fill="currentColor"><rect x="6" y="4" width="4" height="16" rx="1"/><rect x="14" y="4" width="4" height="16" rx="1"/></svg>'; },
    prev: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="currentColor"><polygon points="11 19 2 12 11 5 11 19"/><polygon points="22 19 13 12 22 5 22 19"/></svg>'; },
    next: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="currentColor"><polygon points="13 19 22 12 13 5 13 19"/><polygon points="2 19 11 12 2 5 2 19"/></svg>'; },
    airplay: function (s) { return svg('<path d="M5 17H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2h-1"></path><polygon points="12 15 17 21 7 21 12 15" fill="currentColor"></polygon>', s || 18); },
    rotateLock: function (s) { return svg('<path d="M21 12a9 9 0 1 1-3-6.7"></path><polyline points="21 3 21 9 15 9"></polyline><rect x="9.5" y="11" width="5" height="4.5" rx="1"></rect><path d="M10.5 11V9.8a1.5 1.5 0 0 1 3 0V11"></path>', s || 22); },
    mirror: function (s) { return svg('<rect x="3" y="5" width="12" height="9" rx="1.5"></rect><rect x="9" y="10" width="12" height="9" rx="1.5"></rect>', s || 22); },
    clock: function (s) { return svg('<circle cx="12" cy="12" r="9"></circle><polyline points="12 7 12 12 15.5 14"></polyline>', s || 20); },
    user: function (s) { return svg('<path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"></path><circle cx="12" cy="7" r="4"></circle>', s || 20); },
    keypad: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 20) + '" height="' + (s || 20) + '" viewBox="0 0 24 24" fill="currentColor"><circle cx="6" cy="5" r="2"/><circle cx="12" cy="5" r="2"/><circle cx="18" cy="5" r="2"/><circle cx="6" cy="11" r="2"/><circle cx="12" cy="11" r="2"/><circle cx="18" cy="11" r="2"/><circle cx="6" cy="17" r="2"/><circle cx="12" cy="17" r="2"/><circle cx="18" cy="17" r="2"/></svg>'; },
    backspace: function (s) { return svg('<path d="M21 4H8l-7 8 7 8h13a2 2 0 0 0 2-2V6a2 2 0 0 0-2-2z"></path><line x1="18" y1="9" x2="12" y2="15"></line><line x1="12" y1="9" x2="18" y2="15"></line>', s || 22); },
    mic: function (s) { return svg('<path d="M12 1a3 3 0 0 0-3 3v8a3 3 0 0 0 6 0V4a3 3 0 0 0-3-3z"></path><path d="M19 10v2a7 7 0 0 1-14 0v-2"></path><line x1="12" y1="19" x2="12" y2="23"></line>', s || 18); },
    send: function (s) { return svg('<line x1="12" y1="19" x2="12" y2="5"></line><polyline points="5 12 12 5 19 12"></polyline>', s || 16); },
    flip: function (s) { return svg('<polyline points="17 1 21 5 17 9"></polyline><path d="M3 11V9a4 4 0 0 1 4-4h14"></path><polyline points="7 23 3 19 7 15"></polyline><path d="M21 13v2a4 4 0 0 1-4 4H3"></path>', s || 20); },
    zap: function (s) { return svg('<polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"></polygon>', s || 16); },
    car: function (s) { return svg('<path d="M5 17h14v-5l-2-5H7l-2 5v5z"></path><circle cx="7.5" cy="17" r="1.5"></circle><circle cx="16.5" cy="17" r="1.5"></circle>', s || 19); },
    gas: function (s) { return svg('<path d="M3 22V5a2 2 0 0 1 2-2h8a2 2 0 0 1 2 2v17"></path><path d="M15 10h2a2 2 0 0 1 2 2v5a2 2 0 0 0 2 2v-9l-3-3"></path><rect x="6" y="6" width="6" height="5"></rect>', s || 17); },
    cloud: function (s) { return '<svg xmlns="http://www.w3.org/2000/svg" width="' + (s || 18) + '" height="' + (s || 18) + '" viewBox="0 0 24 24" fill="currentColor"><path d="M18 10h-1.26A8 8 0 1 0 9 20h9a5 5 0 0 0 0-10z"/></svg>'; },
    albums: function (s) { return svg('<rect x="3" y="8" width="18" height="13" rx="2"></rect><line x1="6" y1="5" x2="18" y2="5"></line><line x1="9" y1="2.5" x2="15" y2="2.5"></line>', s || 20); },
    image: function (s) { return svg('<rect x="3" y="3" width="18" height="18" rx="2"></rect><circle cx="8.5" cy="8.5" r="1.5"></circle><polyline points="21 15 16 10 5 21"></polyline>', s || 20); },
    heart: function (s) { return svg('<path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"></path>', s || 18); },
    trash: function (s) { return svg('<polyline points="3 6 5 6 21 6"></polyline><path d="M19 6l-1 14a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2L5 6"></path><path d="M10 11v6"></path><path d="M14 11v6"></path>', s || 18); },
    transfer: function (s) { return svg('<line x1="7" y1="17" x2="17" y2="7"></line><polyline points="7 7 17 7 17 17"></polyline>', s || 19); },
    download: function (s) { return svg('<path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"></path><polyline points="7 10 12 15 17 10"></polyline><line x1="12" y1="15" x2="12" y2="3"></line>', s || 19); },
    copy: function (s) { return svg('<rect x="9" y="9" width="13" height="13" rx="2"></rect><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"></path>', s || 18); },
    smartphone: function (s) { return svg('<rect x="6" y="2" width="12" height="20" rx="2"></rect><line x1="12" y1="18" x2="12.01" y2="18"></line>', s || 22); },
    check: function (s) { return svg('<polyline points="20 6 9 17 4 12"></polyline>', s || 16); },
    shield: function (s) { return svg('<path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"></path>', s || 17); },
    pin: function (s) { return svg('<path d="M21 10c0 7-9 13-9 13s-9-6-9-13a9 9 0 0 1 18 0z"></path><circle cx="12" cy="10" r="3"></circle>', s || 17); }
  };

  NS.Icons = Icons;
})(window);
