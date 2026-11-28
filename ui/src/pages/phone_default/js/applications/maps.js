/**
 * GPS / Maps Application (Figma Maps 1:1892 & Maps 2 1:1954)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var sheetOpen = false;
  var selectedPoi = null;
  var panX = -260;
  var panY = -360;
  var zoom = 1;

  var MAP_STYLES = [
    { id: 'satellite', label: 'SatelLite', img: 'assets/images/maps/satellite.jpg' },
    { id: 'atlas', label: 'Atlas', img: 'assets/images/maps/atlas.jpg' },
    { id: 'roadmap', label: 'RoadMap', img: 'assets/images/maps/roadmap.jpg' },
    { id: 'street', label: 'Street', img: 'assets/images/maps/street.jpg' }
  ];

  function pctToSampCoords(px, py) {
    // San Andreas map bounds: X [-3000..3000], Y [3000..-3000]
    return {
      x: Math.round(((px / 100) * 6000 - 3000) * 10) / 10,
      y: Math.round((3000 - (py / 100) * 6000) * 10) / 10
    };
  }

  function poiIcon(cat) {
    var I = NS.Icons;
    if (cat === 'gas') return I.gas(15);
    if (cat === 'taxi') return I.car(15);
    if (cat === 'police') return I.shield(15);
    if (cat === 'hospital') return I.plus(15);
    return I.pin(15);
  }

  function renderMaps(container) {
    var st = NS.State.get();
    var m = st.maps || {};
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var activeStyle = MAP_STYLES.find(function (s) { return s.id === m.style; }) || MAP_STYLES[1];

    var poisHtml = (m.pois || []).map(function (p) {
      return (
        '<button type="button" class="map-pin ' + Fmt.escapeHtml(p.category) + '" data-poi-id="' + Fmt.escapeHtml(p.id) + '" style="left:' + p.x + '%;top:' + p.y + '%" title="' + Fmt.escapeHtml(p.name) + '">' +
          poiIcon(p.category) +
        '</button>'
      );
    }).join('');

    var wpHtml = m.waypoint ? (
      '<div class="map-pin waypoint" style="left:' + m.waypoint.x + '%;top:' + m.waypoint.y + '%" title="GPS Waypoint">' + Icons.pin(16) + '</div>'
    ) : '';

    var sheetCards = MAP_STYLES.map(function (s) {
      return (
        '<button type="button" class="map-style-card' + (s.id === activeStyle.id ? ' is-selected' : '') + '" data-map-style="' + s.id + '">' +
          '<img src="' + s.img + '" alt="' + s.label + '">' +
          '<span>' + s.label + '</span>' +
        '</button>'
      );
    }).join('');

    var bannerHtml = selectedPoi ? (
      '<div class="maps-poi-banner anim-slide-in">' +
        '<div>' +
          '<div style="font-size:13.5px;font-weight:800">' + Fmt.escapeHtml(selectedPoi.name) + '</div>' +
          '<div style="font-size:11px;color:var(--text-muted)">X: ' + selectedPoi.samp.x + ' • Y: ' + selectedPoi.samp.y + '</div>' +
        '</div>' +
        '<button type="button" id="maps-go-btn" style="padding:7px 12px;border-radius:10px;background:var(--accent-blue-vivid);color:#fff;font-size:12px;font-weight:700">Set GPS</button>' +
      '</div>'
    ) : '';

    container.innerHTML =
      '<section class="app-screen no-pad-top no-pad-bottom anim-app-open">' +
        '<div class="maps-stage" id="maps-stage">' +
          '<div class="maps-canvas" id="maps-canvas" style="transform:translate(' + panX + 'px,' + panY + 'px) scale(' + zoom + ')">' +
            '<img class="maps-layer-img" src="' + activeStyle.img + '" alt="San Andreas Map">' +
            poisHtml +
            wpHtml +
            '<div class="map-player-dot" style="left:' + (m.playerPos.x || 38) + '%;top:' + (m.playerPos.y || 62) + '%" title="Your Position"></div>' +
          '</div>' +
          bannerHtml +
          '<div class="maps-floating-controls">' +
            '<div class="maps-ctrl-stack">' +
              '<button type="button" class="maps-ctrl-btn" id="maps-zoom-in" title="Zoom In">' + Icons.car(19) + '</button>' +
              '<button type="button" class="maps-ctrl-btn" id="maps-center-btn" title="Center on Player">' + Icons.locationArrow(16) + '</button>' +
            '</div>' +
            '<button type="button" class="maps-ctrl-single" id="maps-gas-btn" title="Nearest Gas Station">' + Icons.gas(18) + '</button>' +
            '<div class="maps-weather-pill">' + Icons.cloud(16) + '<span>' + (st.weather.mapTemp || 6) + '°</span></div>' +
          '</div>' +
          '<div class="maps-bottom-sheet">' +
            '<div class="maps-sheet-head">' +
              '<span class="maps-sheet-title">Choose Map</span>' +
              '<button type="button" class="maps-sheet-toggle" id="maps-sheet-toggle" aria-label="Toggle Map Styles">' +
                (sheetOpen ? Icons.close(16) : Icons.chevronUp(18)) +
              '</button>' +
            '</div>' +
            (sheetOpen ? '<div class="maps-style-grid">' + sheetCards + '</div>' : '') +
          '</div>' +
        '</div>' +
      '</section>';

    var stage = container.querySelector('#maps-stage');
    var canvas = container.querySelector('#maps-canvas');
    var dragging = false;
    var moved = false;
    var sx = 0, sy = 0, ox = 0, oy = 0;

    stage.addEventListener('pointerdown', function (e) {
      if (e.target.closest('.maps-bottom-sheet') || e.target.closest('.maps-floating-controls') || e.target.closest('.maps-poi-banner') || e.target.closest('.map-pin')) return;
      dragging = true;
      moved = false;
      sx = e.clientX;
      sy = e.clientY;
      ox = panX;
      oy = panY;
    });

    stage.addEventListener('pointermove', function (e) {
      if (!dragging) return;
      var dx = e.clientX - sx;
      var dy = e.clientY - sy;
      if (Math.abs(dx) > 4 || Math.abs(dy) > 4) moved = true;
      panX = Math.max(-720, Math.min(20, ox + dx));
      panY = Math.max(-680, Math.min(40, oy + dy));
      canvas.style.transform = 'translate(' + panX + 'px,' + panY + 'px) scale(' + zoom + ')';
    });

    stage.addEventListener('pointerup', function (e) {
      if (!dragging) return;
      dragging = false;
      if (!moved) {
        var rect = canvas.getBoundingClientRect();
        var px = Math.max(2, Math.min(98, ((e.clientX - rect.left) / rect.width) * 100));
        var py = Math.max(2, Math.min(98, ((e.clientY - rect.top) / rect.height) * 100));
        var samp = pctToSampCoords(px, py);
        m.waypoint = { x: px, y: py, samp: samp };
        selectedPoi = { name: 'Custom Waypoint', samp: samp };
        NS.Bridge.send('phone:gps:setWaypoint', { name: 'Custom Waypoint', sampX: samp.x, sampY: samp.y });
        NS.Router.refresh();
      }
    });

    container.querySelector('#maps-sheet-toggle').addEventListener('click', function () {
      sheetOpen = !sheetOpen;
      NS.Router.refresh();
    });

    container.querySelectorAll('[data-map-style]').forEach(function (card) {
      card.addEventListener('click', function () {
        m.style = card.getAttribute('data-map-style');
        sheetOpen = false;
        NS.Toast('Map layer: ' + m.style);
        NS.Router.refresh();
      });
    });

    container.querySelectorAll('[data-poi-id]').forEach(function (pin) {
      pin.addEventListener('click', function (e) {
        e.stopPropagation();
        var pid = pin.getAttribute('data-poi-id');
        selectedPoi = (m.pois || []).find(function (p) { return p.id === pid; }) || null;
        NS.Router.refresh();
      });
    });

    var goBtn = container.querySelector('#maps-go-btn');
    if (goBtn && selectedPoi) {
      goBtn.addEventListener('click', function () {
        m.waypoint = { x: selectedPoi.x || m.playerPos.x, y: selectedPoi.y || m.playerPos.y, samp: selectedPoi.samp };
        NS.Bridge.send('phone:gps:setWaypoint', { name: selectedPoi.name, sampX: selectedPoi.samp.x, sampY: selectedPoi.samp.y });
        NS.Toast('GPS set to ' + selectedPoi.name);
      });
    }

    container.querySelector('#maps-center-btn').addEventListener('click', function () {
      panX = -240;
      panY = -360;
      zoom = 1;
      canvas.style.transform = 'translate(' + panX + 'px,' + panY + 'px) scale(' + zoom + ')';
      NS.Toast('Centered on player GPS');
    });

    container.querySelector('#maps-zoom-in').addEventListener('click', function () {
      zoom = zoom >= 1.4 ? 1 : Number((zoom + 0.2).toFixed(1));
      canvas.style.transform = 'translate(' + panX + 'px,' + panY + 'px) scale(' + zoom + ')';
    });

    container.querySelector('#maps-gas-btn').addEventListener('click', function () {
      var gas = (m.pois || []).find(function (p) { return p.category === 'gas'; });
      if (gas) {
        selectedPoi = gas;
        NS.Router.refresh();
      }
    });
  }

  NS.Router.register('maps', { render: renderMaps });
})(window);
