/* ==========================================================================
   Sky Maps GPS Application — Interactive San Andreas Map + 8 Destinasi Resmi
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var searchQuery = '';

  var KOTA_DESTINATIONS = [
    { code: 1, name: 'Bandara Internasional LS', category: 'Transportasi', x: 1698, y: -2329, color: '#38bdf8' },
    { code: 2, name: 'Balai Kota & Disnaker', category: 'Pemerintah', x: 1481, y: -1772, color: '#f5c842' },
    { code: 3, name: 'Showroom Kendaraan Kota', category: 'Dealer', x: 381, y: -1323, color: '#30d158' },
    { code: 4, name: 'Kantor Polda SAPD', category: 'Kepolisian', x: 1554, y: -1675, color: '#0a84ff' },
    { code: 5, name: 'Rumah Sakit EMS', category: 'Medis', x: 1172, y: -1323, color: '#ff453a' },
    { code: 6, name: 'Bengkel Kota', category: 'Mekanik', x: 1041, y: -1026, color: '#ff9f0a' },
    { code: 7, name: 'Toko Baju Bandara LS', category: 'Fashion', x: 1741, y: -2489, color: '#bf5af2' },
    { code: 8, name: 'Toko Baju Commerce Kota', category: 'Fashion', x: 1293, y: -1874, color: '#bf5af2' }
  ];

  function worldToMap(wx, wy) {
    return {
      x: ((wx + 3000) / 6000) * 520,
      y: ((3000 - wy) / 6000) * 520
    };
  }

  function buildSanAndreasSvg() {
    return '<svg viewBox="0 0 520 520" width="520" height="520" style="display:block;">' +
      '<rect width="520" height="520" fill="#0d2236"/>' +
      '<path d="M240 270 L465 265 L485 450 L290 470 L235 390 Z" fill="#1c3329"/>' +
      '<rect x="295" y="345" width="155" height="95" rx="14" fill="#28323d"/>' +
      '<path d="M40 315 L210 315 L220 460 L60 455 Z" fill="#1c3329"/>' +
      '<path d="M48 145 L185 150 L195 295 L55 295 Z" fill="#28323d"/>' +
      '<path d="M60 48 L475 55 L465 245 L215 245 L190 130 L60 120 Z" fill="#3a3423"/>' +
      '<path d="M375 395 L375 155 L118 155 L118 395 L375 395" fill="none" stroke="#ff9f0a" stroke-width="3" opacity="0.75"/>' +
      '<text x="372" y="400" fill="rgba(255,255,255,0.68)" font-size="13" font-weight="700" text-anchor="middle">KOTA IMPIAN</text>' +
    '</svg>';
  }

  function routeTo(loc) {
    Sky.State.mutate(function (st) {
      st.gps.activeWaypoint = { x: loc.x, y: loc.y, z: 0, label: loc.name, code: loc.code };
    }, 'maps');
    Sky.Bridge.emit('phone:gps:setWaypoint', { code: loc.code, x: loc.x, y: loc.y, label: loc.name });
    if (Sky.Audio) Sky.Audio.tap();
  }

  function render(container) {
    var s = Sky.State.get();
    var gps = s.gps || {};
    var q = searchQuery.trim().toLowerCase();
    var filtered = KOTA_DESTINATIONS.filter(function (loc) {
      return !q || loc.name.toLowerCase().indexOf(q) !== -1 || loc.category.toLowerCase().indexOf(q) !== -1;
    });

    var pinsHtml = KOTA_DESTINATIONS.map(function (p) {
      var pos = worldToMap(p.x, p.y);
      return '<div class="map-pin" style="left:' + pos.x + 'px;top:' + pos.y + 'px;background:' + p.color + ';" title="' + Sky.State.escapeHtml(p.name) + '" data-gps-code="' + p.code + '"></div>';
    }).join('');

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<div>' +
            '<h1 class="app-header__title" style="font-size:24px;">Maps GPS</h1>' +
            '<div style="font-size:11px;color:var(--sky-muted);">8 Lokasi Resmi Kota Impian</div>' +
          '</div>' +
        '</div>' +
        '<div class="app-content scroll-y">' +
          '<div class="map-viewport" style="height:165px;">' +
            '<div class="map-canvas-layer" style="transform:translate(calc(-50% - 105px), calc(-50% - 135px)) scale(1.45);">' +
              buildSanAndreasSvg() +
              pinsHtml +
            '</div>' +
          '</div>' +
          (gps.activeWaypoint
            ? '<div class="sky-card" style="padding:10px 12px;margin-bottom:10px;border-color:rgba(48,209,88,0.45);">' +
                '<div style="font-size:10.5px;color:#30d158;font-weight:700;">WAYPOINT AKTIF</div>' +
                '<strong style="font-size:13px;">' + Sky.State.escapeHtml(gps.activeWaypoint.label) + '</strong>' +
              '</div>'
            : '') +
          '<input class="sky-input" id="map-search" placeholder="Cari lokasi Kota Impian..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:10px;" />' +
          '<div class="sky-card">' +
            filtered.map(function (loc) {
              return '<div class="sky-list-row sky-list-row--clickable" data-gps-code="' + loc.code + '">' +
                '<div style="display:flex;align-items:center;gap:10px;min-width:0;">' +
                  '<span style="width:10px;height:10px;border-radius:50%;background:' + loc.color + ';flex-shrink:0;"></span>' +
                  '<div style="min-width:0;">' +
                    '<div style="font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(loc.name) + '</div>' +
                    '<div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(loc.category) + '</div>' +
                  '</div>' +
                '</div>' +
                '<span style="font-size:11.5px;font-weight:700;color:var(--sky-app-accent);">GPS</span>' +
              '</div>';
            }).join('') +
          '</div>' +
        '</div>' +
      '</div>';

    var searchEl = container.querySelector('#map-search');
    if (searchEl) {
      searchEl.addEventListener('input', function (e) {
        searchQuery = e.target.value;
        render(container);
        var n = container.querySelector('#map-search');
        if (n) { n.focus(); n.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }

    container.onclick = function (e) {
      var target = e.target.closest('[data-gps-code]');
      if (!target) return;
      var code = Number(target.getAttribute('data-gps-code')) || 2;
      var found = KOTA_DESTINATIONS.find(function (d) { return d.code === code; });
      if (found) routeTo(found);
    };
  }

  Sky.Router.register('maps', {
    title: 'Maps GPS',
    accent: '#30d158',
    render: render
  });
})(window);
