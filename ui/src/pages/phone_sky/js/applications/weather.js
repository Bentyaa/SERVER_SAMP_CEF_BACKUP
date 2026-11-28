/* ==========================================================================
   Weather Application — Dynamic San Andreas Sky, Metrics & 6-Hour Forecast
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function renderRainLayer(condition) {
    if (condition !== 'rain' && condition !== 'thunder') return '';
    var drops = '';
    for (var i = 0; i < 16; i++) {
      var left = Math.round((i / 16) * 100);
      var delay = (i % 5) * 0.22;
      drops += '<div class="weather-rain-drop" style="left:' + left + '%;animation-delay:' + delay + 's;"></div>';
    }
    return '<div class="weather-rain-layer">' + drops + '</div>';
  }

  function render(container) {
    var s = Sky.State.get();
    var regions = (s.weather && s.weather.regions) || [];
    var current = regions.find(function (r) { return r.name === s.weather.currentRegion; }) || regions[0];

    if (!current) {
      container.innerHTML = '<div class="app-shell"><div class="sky-empty-state" style="margin:auto;"><h4>Data cuaca tidak tersedia</h4></div></div>';
      return;
    }

    container.innerHTML =
      '<div class="app-shell app-shell--weather weather-sky--' + current.condition + '">' +
        renderRainLayer(current.condition) +
        '<div class="app-header" style="position:relative;z-index:2;">' +
          '<span style="font-size:13px;font-weight:700;opacity:0.85;">San Andreas Weather</span>' +
          '<select id="weather-region" class="sky-input" style="width:auto;padding:5px 10px;font-size:12px;background:rgba(255,255,255,0.16);border-color:rgba(255,255,255,0.22);">' +
            regions.map(function (r) {
              return '<option value="' + Sky.State.escapeHtml(r.name) + '" style="color:#000;" ' + (r.name === current.name ? 'selected' : '') + '>' + Sky.State.escapeHtml(r.name) + '</option>';
            }).join('') +
          '</select>' +
        '</div>' +

        '<div class="app-content scroll-y" style="position:relative;z-index:2;">' +
          '<div style="text-align:center;padding:12px 0 22px;">' +
            '<div style="font-size:24px;font-weight:700;">' + Sky.State.escapeHtml(current.name) + '</div>' +
            '<div class="tabular" style="font-size:78px;font-weight:200;line-height:1.05;margin:4px 0;">' + current.temp + '°</div>' +
            '<div style="font-size:15px;font-weight:600;opacity:0.9;">' + Sky.State.escapeHtml(current.label) + '</div>' +
            '<div style="font-size:13px;opacity:0.75;margin-top:4px;">H:' + current.high + '° &nbsp; L:' + current.low + '°</div>' +
          '</div>' +

          '<div class="weather-glass" style="margin-bottom:12px;">' +
            '<div style="font-size:11px;font-weight:700;opacity:0.75;margin-bottom:10px;">6-HOUR FORECAST</div>' +
            '<div style="display:grid;grid-template-columns:repeat(6,1fr);gap:6px;text-align:center;">' +
              (current.hourly || []).map(function (h) {
                return '<div style="display:flex;flex-direction:column;align-items:center;gap:6px;">' +
                  '<span style="font-size:11px;opacity:0.8;">' + Sky.State.escapeHtml(h.time) + '</span>' +
                  Sky.Icons.ui(h.icon || 'cloud', 18) +
                  '<strong class="tabular" style="font-size:13px;">' + h.temp + '°</strong>' +
                '</div>';
              }).join('') +
            '</div>' +
          '</div>' +

          '<div style="display:grid;grid-template-columns:1fr 1fr;gap:10px;">' +
            '<div class="weather-glass"><div style="font-size:11px;opacity:0.72;">FEELS LIKE</div><div style="font-size:24px;font-weight:700;margin-top:4px;">' + current.feelsLike + '°</div></div>' +
            '<div class="weather-glass"><div style="font-size:11px;opacity:0.72;">WIND SPEED</div><div style="font-size:22px;font-weight:700;margin-top:4px;">' + Sky.State.escapeHtml(current.wind) + '</div></div>' +
            '<div class="weather-glass"><div style="font-size:11px;opacity:0.72;">HUMIDITY</div><div style="font-size:24px;font-weight:700;margin-top:4px;">' + Sky.State.escapeHtml(current.humidity) + '</div></div>' +
            '<div class="weather-glass"><div style="font-size:11px;opacity:0.72;">PRECIPITATION</div><div style="font-size:24px;font-weight:700;margin-top:4px;">' + Sky.State.escapeHtml(current.rain) + '</div></div>' +
          '</div>' +
        '</div>' +
      '</div>';

    var sel = container.querySelector('#weather-region');
    if (sel) {
      sel.addEventListener('change', function (e) {
        Sky.State.mutate(function (st) { st.weather.currentRegion = e.target.value; }, 'weather');
        render(container);
      });
    }
  }

  Sky.Router.register('weather', { render: render });
})(window);
