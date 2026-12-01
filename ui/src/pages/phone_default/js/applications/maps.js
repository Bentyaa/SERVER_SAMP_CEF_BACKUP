/**
 * Maps GPS Kota Impian — iPhone 14 Pro Max Default Style (8 Destinasi Resmi `phone:gps` 1..8)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var selectedCode = 2;

  var KOTA_DESTINATIONS = [
    { code: 1, name: 'Bandara Internasional LS', cat: 'Transportasi', desc: 'Titik kedatangan & Rental kendaraan', x: 78, y: 89 },
    { code: 2, name: 'Balai Kota & Disnaker', cat: 'Pemerintah', desc: 'Ambil pekerjaan, buat KTP & lisensi', x: 74, y: 79 },
    { code: 3, name: 'Showroom Kendaraan Kota', cat: 'Dealer', desc: 'Beli kendaraan baru resmi Kota Impian', x: 56, y: 72 },
    { code: 4, name: 'Kantor Polda SAPD', cat: 'Kepolisian', desc: 'Layanan SIM, laporan & markas SAPD', x: 76, y: 78 },
    { code: 5, name: 'Rumah Sakit EMS', cat: 'Medis', desc: 'Perawatan kesehatan & kartu BPJS', x: 69, y: 72 },
    { code: 6, name: 'Bengkel Kota', cat: 'Mekanik', desc: 'Perbaikan mesin, bodi & repaint', x: 67, y: 67 },
    { code: 7, name: 'Toko Baju Bandara LS', cat: 'Fashion', desc: 'Skin 0.3.DL & pakaian warga', x: 79, y: 91 },
    { code: 8, name: 'Toko Baju Commerce Kota', cat: 'Fashion', desc: 'Butik pakaian pusat kota', x: 71, y: 81 }
  ];

  function renderMaps(container) {
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var active = KOTA_DESTINATIONS.find(function (d) { return d.code === selectedCode; }) || KOTA_DESTINATIONS[1];

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="maps-back">' + Icons.chevronLeft(18) + ' Home</button>' +
          '<span class="ios-nav-title">Maps GPS</span>' +
          '<span style="font-size:11px;color:var(--accent-blue);font-weight:700">8 Lokasi</span>' +
        '</div>' +
        '<div style="position:relative;height:150px;margin:0 14px 10px;border-radius:16px;overflow:hidden;border:1px solid rgba(255,255,255,0.12)">' +
          '<img src="assets/images/maps/atlas.jpg" style="width:100%;height:100%;object-fit:cover;opacity:.85" alt="Peta Kota Impian">' +
          '<div style="position:absolute;inset:0;background:linear-gradient(180deg,transparent 30%,rgba(0,0,0,0.82) 100%)"></div>' +
          '<div style="position:absolute;left:12px;right:12px;bottom:10px;display:flex;align-items:center;justify-content:space-between;gap:8px">' +
            '<div>' +
              '<div style="font-size:14px;font-weight:800;color:#fff">' + Fmt.escapeHtml(active.name) + '</div>' +
              '<div style="font-size:11px;color:rgba(255,255,255,0.78)">' + Fmt.escapeHtml(active.desc) + '</div>' +
            '</div>' +
            '<button type="button" id="maps-go-active" style="padding:7px 12px;border-radius:10px;background:var(--accent-blue-vivid);color:#fff;font-size:12px;font-weight:800;flex-shrink:0">Arahkan</button>' +
          '</div>' +
        '</div>' +
        '<div class="scroll-y" style="flex:1">' +
          '<div class="ios-card-group">' +
            KOTA_DESTINATIONS.map(function (loc) {
              var isSel = loc.code === selectedCode;
              return (
                '<div class="ios-row is-clickable" data-gps-code="' + loc.code + '" style="' + (isSel ? 'background:rgba(10,132,255,0.16);' : '') + '">' +
                  '<span class="settings-icon-badge" style="background:' + (isSel ? '#0a84ff' : '#2c2c34') + '">' + Icons.pin(16) + '</span>' +
                  '<div style="flex:1;min-width:0">' +
                    '<div style="font-size:13.5px;font-weight:700;color:#fff">' + Fmt.escapeHtml(loc.name) + '</div>' +
                    '<div style="font-size:11px;color:var(--text-muted)">' + Fmt.escapeHtml(loc.cat + ' · ' + loc.desc) + '</div>' +
                  '</div>' +
                  '<button type="button" data-gps-route="' + loc.code + '" style="padding:5px 10px;border-radius:9px;background:rgba(10,132,255,0.22);color:#60a5fa;font-size:11.5px;font-weight:700">GPS</button>' +
                '</div>'
              );
            }).join('') +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#maps-back').addEventListener('click', function () { NS.Router.home(); });
    container.querySelector('#maps-go-active').addEventListener('click', function () {
      NS.Bridge.send('phone:gps:setWaypoint', { code: active.code, label: active.name });
      NS.Toast('GPS diarahkan ke ' + active.name);
    });
    container.querySelectorAll('[data-gps-code]').forEach(function (row) {
      row.addEventListener('click', function () {
        selectedCode = Number(row.getAttribute('data-gps-code')) || 2;
        NS.Router.refresh();
      });
    });
    container.querySelectorAll('[data-gps-route]').forEach(function (btn) {
      btn.addEventListener('click', function (e) {
        e.stopPropagation();
        var code = Number(btn.getAttribute('data-gps-route')) || 2;
        selectedCode = code;
        var found = KOTA_DESTINATIONS.find(function (d) { return d.code === code; });
        NS.Bridge.send('phone:gps:setWaypoint', { code: code, label: found ? found.name : '' });
        NS.Toast('GPS diarahkan ke ' + (found ? found.name : 'lokasi'));
      });
    });
  }

  NS.Router.register('maps', { render: renderMaps });
})(window);
