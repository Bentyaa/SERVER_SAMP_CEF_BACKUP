/* ==========================================================================
   Notes Application — Search, Pin/Unpin, Create, Edit & Delete
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var editingId = null; // null | 'new' | noteId
  var searchQuery = '';

  function renderEditor(container, note) {
    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<button class="app-icon-btn" data-nback="1">' + Sky.Icons.ui('back', 18) + '</button>' +
          '<span class="app-header__title--sm">' + (note.id ? 'Edit Note' : 'New Note') + '</span>' +
          '<div style="display:flex;gap:6px;">' +
            (note.id ? '<button class="app-icon-btn" style="color:var(--sky-danger);" data-ndel="' + note.id + '">' + Sky.Icons.ui('trash', 15) + '</button>' : '') +
            '<button class="sky-btn sky-btn--primary" style="padding:6px 12px;font-size:12px;" data-nsave="1">Save</button>' +
          '</div>' +
        '</div>' +
        '<div class="app-content" style="display:flex;flex-direction:column;gap:10px;">' +
          '<input class="sky-input" id="note-title" placeholder="Judul catatan..." value="' + Sky.State.escapeHtml(note.title || '') + '" style="font-weight:700;font-size:16px;" />' +
          '<textarea class="sky-input scroll-y" id="note-body" placeholder="Tulis catatan Anda di sini..." style="flex:1;resize:none;line-height:1.5;">' + Sky.State.escapeHtml(note.body || '') + '</textarea>' +
        '</div>' +
      '</div>';
  }

  function render(container) {
    var s = Sky.State.get();
    var notes = s.notes || [];

    if (editingId) {
      var target = editingId === 'new'
        ? { id: null, title: '', body: '', pinned: false }
        : (notes.find(function (n) { return n.id === editingId; }) || { id: null, title: '', body: '', pinned: false });
      renderEditor(container, target);
    } else {
      var q = searchQuery.trim().toLowerCase();
      var list = notes.slice().sort(function (a, b) {
        return Number(Boolean(b.pinned)) - Number(Boolean(a.pinned));
      }).filter(function (n) {
        return !q || n.title.toLowerCase().indexOf(q) !== -1 || n.body.toLowerCase().indexOf(q) !== -1;
      });

      var bodyHtml = list.length === 0
        ? '<div class="sky-empty-state" style="margin-top:32px;"><div class="sky-empty-state__icon">' + Sky.Icons.ui('pin', 22) + '</div><h4>Belum ada catatan</h4><p>Buat catatan baru untuk menyimpan koordinat atau daftar tugas.</p></div>'
        : '<div style="display:flex;flex-direction:column;gap:10px;">' + list.map(function (n) {
            return '<div class="sky-card" style="padding:13px 14px;cursor:pointer;" data-nopen="' + n.id + '">' +
              '<div style="display:flex;justify-content:space-between;align-items:center;gap:8px;">' +
                '<strong style="font-size:15px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(n.title || 'Untitled Note') + '</strong>' +
                '<button data-npin="' + n.id + '" style="color:' + (n.pinned ? 'var(--sky-orange)' : 'var(--sky-muted)') + ';" title="Pin">' + Sky.Icons.ui('pin', 15) + '</button>' +
              '</div>' +
              '<div style="font-size:12.5px;color:var(--sky-muted);margin-top:4px;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden;">' + Sky.State.escapeHtml(n.body) + '</div>' +
              '<div style="font-size:10.5px;color:var(--sky-subtle);margin-top:6px;">' + Sky.State.escapeHtml(n.updatedAt) + '</div>' +
            '</div>';
          }).join('') + '</div>';

      container.innerHTML =
        '<div class="app-shell">' +
          '<div class="app-header">' +
            '<h1 class="app-header__title">Notes</h1>' +
            '<button class="app-icon-btn" style="color:var(--sky-orange);" data-nnew="1" title="New Note">' + Sky.Icons.ui('plus', 18) + '</button>' +
          '</div>' +
          '<div class="app-content scroll-y">' +
            '<input class="sky-input" id="note-search" placeholder="Cari catatan..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' +
            bodyHtml +
          '</div>' +
        '</div>';

      var searchEl = container.querySelector('#note-search');
      if (searchEl) {
        searchEl.addEventListener('input', function (e) {
          searchQuery = e.target.value;
          render(container);
          var n = container.querySelector('#note-search');
          if (n) { n.focus(); n.setSelectionRange(searchQuery.length, searchQuery.length); }
        });
      }
    }

    container.onclick = function (e) {
      var pin = e.target.closest('[data-npin]');
      if (pin) {
        e.stopPropagation();
        var pid = pin.getAttribute('data-npin');
        Sky.State.mutate(function (st) {
          var item = st.notes.find(function (x) { return x.id === pid; });
          if (item) item.pinned = !item.pinned;
        }, 'notes', true);
        render(container);
        return;
      }

      if (e.target.closest('[data-nnew]')) { editingId = 'new'; render(container); return; }
      if (e.target.closest('[data-nback]')) { editingId = null; render(container); return; }

      var open = e.target.closest('[data-nopen]');
      if (open) { editingId = open.getAttribute('data-nopen'); render(container); return; }

      var del = e.target.closest('[data-ndel]');
      if (del) {
        var did = del.getAttribute('data-ndel');
        Sky.State.mutate(function (st) {
          st.notes = st.notes.filter(function (x) { return x.id !== did; });
        }, 'notes', true);
        editingId = null;
        render(container);
        return;
      }

      if (e.target.closest('[data-nsave]')) {
        var title = (container.querySelector('#note-title').value || '').trim() || 'Untitled Note';
        var body = (container.querySelector('#note-body').value || '').trim();
        var payload = {
          id: editingId === 'new' ? ('n-' + Date.now()) : editingId,
          title: title,
          body: body,
          updatedAt: 'Today, ' + Sky.State.formatClock(),
          pinned: false
        };
        Sky.State.mutate(function (st) {
          var idx = st.notes.findIndex(function (x) { return x.id === payload.id; });
          if (idx >= 0) {
            payload.pinned = st.notes[idx].pinned;
            st.notes[idx] = payload;
          } else {
            st.notes.unshift(payload);
          }
        }, 'notes', true);
        Sky.Bridge.emit('phone:notes:save', payload);
        editingId = null;
        render(container);
      }
    };
  }

  Sky.Router.register('notes', {
    render: render,
    onDestroy: function () { editingId = null; }
  });
})(window);
