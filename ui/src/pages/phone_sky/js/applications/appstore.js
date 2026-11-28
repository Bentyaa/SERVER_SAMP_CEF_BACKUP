/* ==========================================================================
   App Store Application — Install / Uninstall Optional Apps Dynamically
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var searchQuery = '';

  function render(container) {
    var s = Sky.State.get();
    var installed = s.installedOptionalApps || [];
    var catalog = (s.appStore || []).filter(function (a) {
      if (!searchQuery) return true;
      var q = searchQuery.toLowerCase();
      return a.name.toLowerCase().indexOf(q) !== -1 || a.category.toLowerCase().indexOf(q) !== -1;
    });

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header"><h1 class="app-header__title">App Store</h1></div>' +
        '<div class="app-content scroll-y">' +
          '<input class="sky-input" id="as-search" placeholder="Cari aplikasi SkyOS..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' +

          '<div class="sky-card" style="padding:16px;margin-bottom:14px;background:linear-gradient(145deg,#0a84ff,#5e5ce6);color:#fff;">' +
            '<div style="font-size:11px;font-weight:700;opacity:0.85;">SKYOS FEATURED</div>' +
            '<div style="font-size:20px;font-weight:700;margin:4px 0;">San Andreas Essentials</div>' +
            '<div style="font-size:12px;opacity:0.88;">Pasang atau hapus aplikasi opsional langsung dari Home Screen Anda.</div>' +
          '</div>' +

          (catalog.length === 0
            ? '<div class="sky-empty-state"><p>Aplikasi tidak ditemukan.</p></div>'
            : '<div class="sky-card">' + catalog.map(function (app) {
                var isInst = installed.indexOf(app.id) !== -1;
                return '<div class="sky-list-row" style="align-items:flex-start;">' +
                  '<div style="display:flex;gap:11px;min-width:0;flex:1;">' +
                    '<div style="width:46px;height:46px;border-radius:12px;overflow:hidden;flex-shrink:0;">' + Sky.Icons.app(app.id, 46) + '</div>' +
                    '<div style="min-width:0;">' +
                      '<div style="font-weight:700;">' + Sky.State.escapeHtml(app.name) + '</div>' +
                      '<div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(app.category + ' • ★ ' + app.rating + ' • ' + app.size) + '</div>' +
                      '<div style="font-size:11.5px;color:var(--sky-muted);margin-top:3px;">' + Sky.State.escapeHtml(app.desc) + '</div>' +
                    '</div>' +
                  '</div>' +
                  '<div style="display:flex;flex-direction:column;gap:5px;flex-shrink:0;">' +
                    (isInst
                      ? '<button class="sky-btn sky-btn--muted" style="padding:6px 12px;font-size:11px;border-radius:999px;" data-as-open="' + app.id + '">OPEN</button>' +
                        '<button style="font-size:10.5px;color:var(--sky-danger);font-weight:600;" data-as-toggle="' + app.id + '">Remove</button>'
                      : '<button class="sky-btn sky-btn--primary" style="padding:6px 14px;font-size:11px;border-radius:999px;" data-as-toggle="' + app.id + '">GET</button>') +
                  '</div>' +
                '</div>';
              }).join('') + '</div>') +
        '</div>' +
      '</div>';

    var inp = container.querySelector('#as-search');
    if (inp) {
      inp.addEventListener('input', function (e) {
        searchQuery = e.target.value;
        render(container);
        var n = container.querySelector('#as-search');
        if (n) { n.focus(); n.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }

    container.onclick = function (e) {
      var openBtn = e.target.closest('[data-as-open]');
      if (openBtn) { Sky.Router.open(openBtn.getAttribute('data-as-open')); return; }

      var tog = e.target.closest('[data-as-toggle]');
      if (tog) {
        var id = tog.getAttribute('data-as-toggle');
        var isCurrently = Sky.State.get().installedOptionalApps.indexOf(id) !== -1;
        Sky.State.mutate(function (st) {
          if (isCurrently) {
            st.installedOptionalApps = st.installedOptionalApps.filter(function (x) { return x !== id; });
          } else {
            st.installedOptionalApps.push(id);
          }
        }, 'home', true);
        Sky.Bridge.emit('phone:appstore:toggle', { appId: id, installed: !isCurrently });
        render(container);
      }
    };
  }

  Sky.Router.register('appstore', { render: render });
})(window);
