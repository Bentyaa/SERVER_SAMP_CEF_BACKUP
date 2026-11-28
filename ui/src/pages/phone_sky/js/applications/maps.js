/* ==========================================================================
   GPS / Maps Application — Interactive San Andreas Vector Map, Pins & Waypoint
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var panX = -45;
  var panY = -55;
  var zoom = 1.25;
  var addMarkerMode = false;
  var markerColor = '#ff9f0a';
  var searchQuery = '';

  // Convert SA-MP world coordinates (-3000..+3000) to 520x520 map pixel space
  function worldToMap(wx, wy) {
    var px = ((wx + 3000) / 6000) * 520;
    var py = ((3000 - wy) / 6000) * 520;
    return { x: px, y: py };
  }

  function mapToWorld(px, py) {
    var wx = (px / 520) * 6000 - 3000;
    var wy = 3000 - (py / 520) * 6000;
    return { x: Math.round(wx), y: Math.round(wy) };
  }

  function buildSanAndreasSvg(style) {
    var themes = {
      default:   { sea: '#0d2236', land: '#1c3329', desert: '#3a3423', city: '#28323d', road: '#5d6b7a', hwy: '#ff9f0a' },
      satellite: { sea: '#081826', land: '#1f3622', desert: '#4d412a', city: '#32383e', road: '#7b8794', hwy: '#ffd60a' },
      atlas:     { sea: '#17375e', land: '#2e5942', desert: '#70603e', city: '#465463', road: '#cbd5e1', hwy: '#f97316' },
      roads:     { sea: '#0a0e14', land: '#141920', desert: '#1a1d24', city: '#1f2630', road: '#4a5568', hwy: '#0a84ff' }
    };
    var t = themes[style] || themes.default;

    return '<svg viewBox="0 0 520 520" width="520" height="520" style="display:block;">' +
      '<rect width="520" height="520" fill="' + t.sea + '"/>' +
      /* Los Santos & Red County (South-East) */
      '<path d="M240 270 L465 265 L485 450 L290 470 L235 390 Z" fill="' + t.land + '"/>' +
      '<rect x="295" y="345" width="155" height="95" rx="14" fill="' + t.city + '"/>' +
      /* Whetstone & Mount Chiliad (South-West) */
      '<path d="M40 315 L210 315 L220 460 L60 455 Z" fill="' + t.land + '"/>' +
      '<polygon points="62,425 110,348 158,425" fill="#2d4a3b" opacity="0.9"/>' +
      /* San Fierro (West) */
      '<path d="M48 145 L185 150 L195 295 L55 295 Z" fill="' + t.city + '"/>' +
      /* Tierra Robada & Bone County / Las Venturas (North) */
      '<path d="M60 48 L475 55 L465 245 L215 245 L190 130 L60 120 Z" fill="' + t.desert + '"/>' +
      '<rect x="315" y="92" width="135" height="125" rx="14" fill="' + t.city + '"/>' +
      /* Major San Andreas Highways */
      '<path d="M375 395 L375 155 L118 155 L118 395 L375 395" fill="none" stroke="' + t.hwy + '" stroke-width="3.5" opacity="0.8"/>' +
      '<path d="M118 225 L375 225 M250 155 L250 395 M320 350 L440 430" fill="none" stroke="' + t.road + '" stroke-width="2" opacity="0.65"/>' +
      /* City Labels */
      '<text x="372" y="400" fill="rgba(255,255,255,0.68)" font-size="13" font-weight="700" text-anchor="middle">LOS SANTOS</text>' +
      '<text x="120" y="220" fill="rgba(255,255,255,0.68)" font-size="12" font-weight="700" text-anchor="middle">SAN FIERRO</text>' +
      '<text x="382" y="156" fill="rgba(255,255,255,0.68)" font-size="12" font-weight="700" text-anchor="middle">LAS VENTURAS</text>' +
      '<text x="112" y="405" fill="rgba(255,255,255,0.55)" font-size="10" font-weight="600" text-anchor="middle">MT. CHILIAD</text>' +
    '</svg>';
  }

  function setWaypoint(x, y, z, label) {
    Sky.State.mutate(function (st) {
      st.gps.activeWaypoint = { x: x, y: y, z: z || 0, label: label };
    }, 'maps');
    Sky.Bridge.emit('phone:gps:setWaypoint', { x: x, y: y, z: z || 0, label: label });
    if (Sky.Audio) Sky.Audio.tap();
  }

  function render(container) {
    var s = Sky.State.get();
    var gps = s.gps;
    var playerPos = worldToMap(gps.player.x, gps.player.y);

    var allPins = (gps.pois || []).concat(gps.markers || []);
    var pinsHtml = allPins.map(function (p) {
      var pos = worldToMap(p.x, p.y);
      return '<div class="map-pin" style="left:' + pos.x + 'px;top:' + pos.y + 'px;background:' + (p.color || '#0a84ff') + ';" ' +
        'title="' + Sky.State.escapeHtml(p.name) + '" data-wp-x="' + p.x + '" data-wp-y="' + p.y + '" data-wp-label="' + Sky.State.escapeHtml(p.name) + '"></div>';
    }).join('');

    var wpDotHtml = '';
    if (gps.activeWaypoint) {
      var wpPos = worldToMap(gps.activeWaypoint.x, gps.activeWaypoint.y);
      wpDotHtml = '<div class="map-pin" style="left:' + wpPos.x + 'px;top:' + wpPos.y + 'px;width:18px;height:18px;background:#ff375f;z-index:5;"></div>';
    }

    var q = searchQuery.trim().toLowerCase();
    var filteredList = allPins.filter(function (p) {
      return !q || p.name.toLowerCase().indexOf(q) !== -1 || (p.category && p.category.toLowerCase().indexOf(q) !== -1);
    });

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<div>' +
            '<h1 class="app-header__title" style="font-size:24px;">San Andreas GPS</h1>' +
            '<div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(gps.player.zone + ' • ' + Math.round(gps.player.x) + ', ' + Math.round(gps.player.y)) + '</div>' +
          '</div>' +
          '<button class="app-icon-btn" data-map-act="add-pin" title="Tambah Pin" style="' + (addMarkerMode ? 'background:var(--sky-orange);color:#fff;' : '') + '">' + Sky.Icons.ui('pin', 16) + '</button>' +
        '</div>' +

        '<div class="app-content scroll-y">' +
          '<div class="map-viewport" id="map-viewport">' +
            '<div class="map-canvas-layer" id="map-layer" style="transform:translate(calc(-50% + ' + panX + 'px), calc(-50% + ' + panY + 'px)) scale(' + zoom + ');">' +
              buildSanAndreasSvg(gps.mapStyle) +
              pinsHtml +
              wpDotHtml +
              '<div class="map-player-dot" style="left:' + playerPos.x + 'px;top:' + playerPos.y + 'px;" title="Lokasi Anda"></div>' +
            '</div>' +
            (addMarkerMode ? '<div class="map-crosshair">' + Sky.Icons.ui('mapPin', 28) + '</div>' : '') +
            '<div class="map-float-tools">' +
              '<button class="map-tool-btn" data-map-act="zoom-in">+</button>' +
              '<button class="map-tool-btn" data-map-act="zoom-out">−</button>' +
              '<button class="map-tool-btn" data-map-act="center" title="Center Player">' + Sky.Icons.ui('navigation', 15) + '</button>' +
            '</div>' +
          '</div>' +

          /* Map Style Selector */
          '<div class="sky-segment" style="margin-bottom:10px;">' +
            ['default', 'satellite', 'atlas', 'roads'].map(function (st) {
              return '<button class="sky-segment__btn ' + (gps.mapStyle === st ? 'is-active' : '') + '" data-map-style="' + st + '" style="text-transform:capitalize;">' + st + '</button>';
            }).join('') +
          '</div>' +

          /* Active Waypoint Banner */
          (gps.activeWaypoint
            ? '<div class="sky-card" style="padding:11px 14px;margin-bottom:10px;display:flex;align-items:center;justify-content:space-between;border-color:rgba(48,209,88,0.4);">' +
                '<div><div style="font-size:11px;color:var(--sky-success);font-weight:700;">ACTIVE WAYPOINT</div><strong>' + Sky.State.escapeHtml(gps.activeWaypoint.label) + '</strong></div>' +
                '<button class="sky-btn sky-btn--danger" style="padding:6px 10px;font-size:11px;" data-map-act="clear-wp">Clear</button>' +
              '</div>'
            : '') +

          /* Add Custom Pin Form */
          (addMarkerMode
            ? '<div class="sky-card" style="padding:12px;margin-bottom:10px;display:flex;flex-direction:column;gap:8px;">' +
                '<div style="font-size:12px;font-weight:700;">Geser peta ke target lalu simpan Pin:</div>' +
                '<input class="sky-input" id="map-pin-name" placeholder="Nama lokasi kustom..." />' +
                '<div style="display:flex;gap:8px;align-items:center;">' +
                  ['#0a84ff', '#30d158', '#ff9f0a', '#bf5af2', '#ff453a'].map(function (col) {
                    return '<button data-pin-col="' + col + '" style="width:24px;height:24px;border-radius:50%;background:' + col + ';border:' + (markerColor === col ? '2.5px solid #fff' : 'none') + ';"></button>';
                  }).join('') +
                  '<button class="sky-btn sky-btn--primary" style="margin-left:auto;padding:7px 14px;font-size:12px;" data-map-act="save-pin">Simpan Pin</button>' +
                '</div>' +
              '</div>'
            : '') +

          '<input class="sky-input" id="map-search" placeholder="Cari lokasi San Andreas..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:10px;" />' +

          (filteredList.length === 0
            ? '<div class="sky-empty-state"><p>Lokasi tidak ditemukan.</p></div>'
            : '<div class="sky-card">' + filteredList.map(function (loc) {
                return '<div class="sky-list-row sky-list-row--clickable" data-wp-x="' + loc.x + '" data-wp-y="' + loc.y + '" data-wp-label="' + Sky.State.escapeHtml(loc.name) + '">' +
                  '<div style="display:flex;align-items:center;gap:10px;min-width:0;">' +
                    '<span style="width:11px;height:11px;border-radius:50%;background:' + (loc.color || '#0a84ff') + ';flex-shrink:0;"></span>' +
                    '<div style="min-width:0;">' +
                      '<div style="font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(loc.name) + '</div>' +
                      '<div style="font-size:11px;color:var(--sky-muted);">' + (loc.category || 'Custom Pin') + ' • ' + Math.round(loc.x) + ', ' + Math.round(loc.y) + '</div>' +
                    '</div>' +
                  '</div>' +
                  '<span style="font-size:11px;font-weight:700;color:var(--sky-app-accent);">Route</span>' +
                '</div>';
              }).join('') + '</div>') +
        '</div>' +
      '</div>';

    // Pan Drag Handler on Map Viewport
    var vp = container.querySelector('#map-viewport');
    var layer = container.querySelector('#map-layer');
    if (vp && layer) {
      var dragging = false;
      var sx = 0, sy = 0, ox = panX, oy = panY;
      vp.onmousedown = function (e) {
        if (e.target.closest('button')) return;
        dragging = true;
        sx = e.clientX;
        sy = e.clientY;
        ox = panX;
        oy = panY;
      };
      vp.onmousemove = function (e) {
        if (!dragging) return;
        panX = Math.max(-220, Math.min(220, ox + (e.clientX - sx)));
        panY = Math.max(-220, Math.min(220, oy + (e.clientY - sy)));
        layer.style.transform = 'translate(calc(-50% + ' + panX + 'px), calc(-50% + ' + panY + 'px)) scale(' + zoom + ')';
      };
      vp.onmouseup = vp.onmouseleave = function () { dragging = false; };
    }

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
      var styleBtn = e.target.closest('[data-map-style]');
      if (styleBtn) {
        Sky.State.mutate(function (st) { st.gps.mapStyle = styleBtn.getAttribute('data-map-style'); }, 'maps');
        return;
      }

      var colBtn = e.target.closest('[data-pin-col]');
      if (colBtn) {
        markerColor = colBtn.getAttribute('data-pin-col');
        render(container);
        return;
      }

      var wpEl = e.target.closest('[data-wp-x]');
      if (wpEl) {
        setWaypoint(Number(wpEl.getAttribute('data-wp-x')), Number(wpEl.getAttribute('data-wp-y')), 0, wpEl.getAttribute('data-wp-label'));
        return;
      }

      var actBtn = e.target.closest('[data-map-act]');
      if (!actBtn) return;
      var act = actBtn.getAttribute('data-map-act');
      if (act === 'zoom-in') {
        zoom = Math.min(2.4, Number((zoom + 0.25).toFixed(2)));
        render(container);
      } else if (act === 'zoom-out') {
        zoom = Math.max(0.75, Number((zoom - 0.25).toFixed(2)));
        render(container);
      } else if (act === 'center') {
        var pp = worldToMap(Sky.State.get().gps.player.x, Sky.State.get().gps.player.y);
        panX = Math.round((260 - pp.x) * zoom);
        panY = Math.round((260 - pp.y) * zoom);
        render(container);
      } else if (act === 'clear-wp') {
        Sky.State.mutate(function (st) { st.gps.activeWaypoint = null; }, 'maps');
        Sky.Bridge.emit('phone:gps:clearWaypoint', '');
      } else if (act === 'add-pin') {
        addMarkerMode = !addMarkerMode;
        render(container);
      } else if (act === 'save-pin') {
        var nameInput = container.querySelector('#map-pin-name');
        var label = (nameInput ? nameInput.value : '').trim() || 'Pin Kustom';
        var centerPx = 260 - (panX / zoom);
        var centerPy = 260 - (panY / zoom);
        var world = mapToWorld(centerPx, centerPy);
        var pin = { id: 'mk-' + Date.now(), name: label, x: world.x, y: world.y, color: markerColor };
        Sky.State.mutate(function (st) { st.gps.markers.unshift(pin); }, 'maps', true);
        Sky.Bridge.emit('phone:gps:saveMarker', pin);
        addMarkerMode = false;
        render(container);
      }
    };
  }

  Sky.Router.register('maps', { render: render });
})(window);
