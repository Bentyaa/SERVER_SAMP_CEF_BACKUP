/* ==========================================================================
   Notifications Center Application
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function render(container) {
    var s = Sky.State.get();
    var list = s.notifications || [];

    var bodyHtml = list.length === 0
      ? '<div class="sky-empty-state" style="margin-top:40px;">' +
          '<div class="sky-empty-state__icon">' + Sky.Icons.ui('bell', 24) + '</div>' +
          '<h4>Tidak ada notifikasi</h4>' +
          '<p>Semua pemberitahuan dari pesan, bank, dan panggilan akan muncul di sini.</p>' +
        '</div>'
      : '<div style="display:flex;flex-direction:column;gap:8px;">' +
          list.map(function (n) {
            return '<div class="sky-card" style="padding:12px;display:flex;align-items:center;gap:11px;cursor:pointer;" data-nopen="' + Sky.State.escapeHtml(n.appId) + '">' +
              '<div style="width:38px;height:38px;border-radius:10px;overflow:hidden;flex-shrink:0;">' + Sky.Icons.app(n.appId, 38) + '</div>' +
              '<div style="flex:1;min-width:0;">' +
                '<div style="display:flex;justify-content:space-between;gap:6px;">' +
                  '<strong style="font-size:13.5px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(n.title) + '</strong>' +
                  '<span style="font-size:11px;color:var(--sky-muted);flex-shrink:0;">' + Sky.State.escapeHtml(n.timestamp) + '</span>' +
                '</div>' +
                '<div style="font-size:12.5px;color:var(--sky-muted);margin-top:2px;">' + Sky.State.escapeHtml(n.body) + '</div>' +
              '</div>' +
              '<button class="app-icon-btn" style="width:28px;height:28px;color:var(--sky-muted);" data-ndel="' + n.id + '" title="Dismiss">' + Sky.Icons.ui('close', 13) + '</button>' +
            '</div>';
          }).join('') +
        '</div>';

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">Alerts</h1>' +
          (list.length > 0
            ? '<button class="springboard-pill-btn" style="background:var(--sky-surface-variant);color:var(--sky-danger);" data-nclear="1">Clear All</button>'
            : '') +
        '</div>' +
        '<div class="app-content scroll-y">' + bodyHtml + '</div>' +
      '</div>';

    container.onclick = function (e) {
      var del = e.target.closest('[data-ndel]');
      if (del) {
        e.stopPropagation();
        Sky.Notifications.remove(del.getAttribute('data-ndel'));
        return;
      }
      if (e.target.closest('[data-nclear]')) {
        Sky.Notifications.clearAll();
        return;
      }
      var open = e.target.closest('[data-nopen]');
      if (open) {
        var target = open.getAttribute('data-nopen');
        if (target && target !== 'notifications') Sky.Router.open(target);
      }
    };
  }

  Sky.Router.register('notifications', { render: render });
})(window);
