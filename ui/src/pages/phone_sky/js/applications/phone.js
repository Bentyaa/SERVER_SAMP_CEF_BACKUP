/* ==========================================================================
   Phone & Contacts Application + Fullscreen Call Overlay
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var tab = 'recents'; // 'recents' | 'contacts' | 'keypad'
  var recentsFilter = 'all'; // 'all' | 'missed'
  var searchQuery = '';
  var dialValue = '';
  var activeContactId = null;
  var editingContact = null; // null | {} (new/edit)
  var formError = '';

  function findContactByNumber(num) {
    var contacts = Sky.State.get().contacts || [];
    return contacts.find(function (c) { return c.number === num; }) || null;
  }

  function startCall(number, name) {
    var s = Sky.State.get();
    if (s.settings.airplaneMode) {
      Sky.Notifications.push({ appId: 'phone', title: 'Airplane Mode Aktif', body: 'Matikan Airplane Mode untuk melakukan panggilan.' });
      if (Sky.Audio) Sky.Audio.error();
      return;
    }
    var clean = String(number || '').trim();
    if (!clean) return;
    var match = findContactByNumber(clean);
    var callId = 'call-' + Date.now();
    Sky.State.mutate(function (st) {
      st.activeCall = {
        callId: callId,
        number: clean,
        name: name || (match ? match.name : clean),
        direction: 'outgoing',
        status: 'dialing',
        duration: 0,
        muted: false,
        speaker: false,
        hold: false,
        minimized: false
      };
    }, 'call');
    Sky.Bridge.emit('phone:call:start', { callId: callId, number: clean, contactName: name || (match ? match.name : '') });
  }

  function acceptCall() {
    var call = Sky.State.get().activeCall;
    if (!call) return;
    if (Sky.Audio) Sky.Audio.stopRingtone();
    Sky.State.mutate(function (st) {
      if (st.activeCall) {
        st.activeCall.status = 'connected';
        st.activeCall.duration = 0;
        st.activeCall.minimized = false;
      }
    }, 'call');
    Sky.Bridge.emit('phone:call:accept', call.callId);
  }

  function declineCall() {
    var call = Sky.State.get().activeCall;
    if (!call) return;
    Sky.Bridge.emit('phone:call:decline', call.callId);
    finalizeCall('missed');
  }

  function endCall() {
    var call = Sky.State.get().activeCall;
    if (!call) return;
    Sky.Bridge.emit('phone:call:end', call.callId);
    finalizeCall('ended');
  }

  function finalizeCall(reason) {
    if (Sky.Audio) Sky.Audio.stopRingtone();
    var call = Sky.State.get().activeCall;
    if (!call) return;
    var wasIncoming = call.direction === 'incoming' || call.status === 'incoming';
    Sky.State.mutate(function (st) {
      st.recents.unshift({
        id: 'r-' + Date.now(),
        name: call.name || call.number,
        number: call.number,
        type: (wasIncoming && reason === 'missed') ? 'missed' : (wasIncoming ? 'incoming' : 'outgoing'),
        duration: call.duration || 0,
        timestamp: Sky.State.formatClock(),
        missed: wasIncoming && reason === 'missed'
      });
      st.activeCall = null;
      st.islandExpanded = false;
    }, 'call');
  }

  function renderCallOverlay() {
    var el = document.getElementById('call-overlay');
    if (!el || !Sky.State.get()) return;
    var call = Sky.State.get().activeCall;

    if (!call || call.minimized || call.status === 'incoming') {
      el.classList.add('hidden');
      return;
    }

    el.classList.remove('hidden');
    var statusText = call.status === 'dialing'
      ? 'Calling...'
      : (call.hold ? 'On Hold • ' : '') + Sky.State.formatDuration(call.duration);

    el.innerHTML =
      '<div style="width:100%;display:flex;justify-content:flex-start;">' +
        '<button class="springboard-pill-btn" data-call-act="minimize">Minimize</button>' +
      '</div>' +
      '<div class="call-overlay__hero">' +
        '<div class="call-overlay__avatar" style="background:linear-gradient(145deg,#0a84ff,#5e5ce6);">' + Sky.State.getInitials(call.name) + '</div>' +
        '<div style="font-size:26px;font-weight:700;">' + Sky.State.escapeHtml(call.name) + '</div>' +
        '<div style="font-size:14px;opacity:0.7;">' + Sky.State.escapeHtml(call.number) + '</div>' +
        '<div class="tabular" id="call-live-timer" style="font-size:15px;color:#30d158;font-weight:600;margin-top:4px;">' + statusText + '</div>' +
      '</div>' +
      '<div class="call-overlay__controls">' +
        '<div class="call-ctrl-item"><button class="call-ctrl-btn ' + (call.muted ? 'is-active' : '') + '" data-call-act="mute">' + Sky.Icons.ui(call.muted ? 'micOff' : 'mic', 24) + '</button><span>Mute</span></div>' +
        '<div class="call-ctrl-item"><button class="call-ctrl-btn ' + (call.speaker ? 'is-active' : '') + '" data-call-act="speaker">' + Sky.Icons.ui('volume', 24) + '</button><span>Speaker</span></div>' +
        '<div class="call-ctrl-item"><button class="call-ctrl-btn ' + (call.hold ? 'is-active' : '') + '" data-call-act="hold">' + Sky.Icons.ui('pause', 22) + '</button><span>Hold</span></div>' +
      '</div>' +
      '<button class="call-end-btn" data-call-act="end" title="End Call">' + Sky.Icons.ui('phoneOff', 28) + '</button>';
  }

  function bindOverlayOnce() {
    var el = document.getElementById('call-overlay');
    if (!el || el.dataset.bound) return;
    el.dataset.bound = '1';
    el.addEventListener('click', function (e) {
      var btn = e.target.closest('[data-call-act]');
      if (!btn) return;
      var act = btn.getAttribute('data-call-act');
      var call = Sky.State.get().activeCall;
      if (!call) return;
      if (act === 'end') endCall();
      else if (act === 'minimize') {
        Sky.State.mutate(function (st) { if (st.activeCall) st.activeCall.minimized = true; }, 'call');
      } else if (act === 'mute') {
        Sky.State.mutate(function (st) { st.activeCall.muted = !st.activeCall.muted; }, 'call');
        Sky.Bridge.emit('phone:call:state', { callId: call.callId, muted: !call.muted, speaker: call.speaker, hold: call.hold });
      } else if (act === 'speaker') {
        Sky.State.mutate(function (st) { st.activeCall.speaker = !st.activeCall.speaker; }, 'call');
        Sky.Bridge.emit('phone:call:state', { callId: call.callId, muted: call.muted, speaker: !call.speaker, hold: call.hold });
      } else if (act === 'hold') {
        Sky.State.mutate(function (st) { st.activeCall.hold = !st.activeCall.hold; }, 'call');
      }
    });
  }

  function renderRecents(s) {
    var list = (s.recents || []).filter(function (r) {
      if (recentsFilter === 'missed' && !r.missed) return false;
      if (!searchQuery) return true;
      var q = searchQuery.toLowerCase();
      return r.name.toLowerCase().indexOf(q) !== -1 || r.number.indexOf(q) !== -1;
    });

    var rows = list.length === 0
      ? '<div class="sky-empty-state"><div class="sky-empty-state__icon">' + Sky.Icons.ui('phone', 22) + '</div><h4>Belum ada riwayat</h4><p>Daftar panggilan ' + (recentsFilter === 'missed' ? 'tak terjawab ' : '') + 'masih kosong.</p></div>'
      : '<div class="sky-card">' + list.map(function (r) {
          return '<div class="sky-list-row sky-list-row--clickable" data-dial-direct="' + Sky.State.escapeHtml(r.number) + '" data-dial-name="' + Sky.State.escapeHtml(r.name) + '">' +
            '<div style="display:flex;align-items:center;gap:11px;min-width:0;">' +
              '<div class="sky-avatar" style="width:36px;height:36px;background:' + (r.missed ? '#ff453a' : '#2c2c2e') + ';">' + Sky.State.getInitials(r.name) + '</div>' +
              '<div style="min-width:0;">' +
                '<div style="font-weight:600;color:' + (r.missed ? 'var(--sky-danger)' : 'var(--sky-text)') + ';white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(r.name) + '</div>' +
                '<div style="font-size:11.5px;color:var(--sky-muted);">' + Sky.State.escapeHtml(r.type) + (r.duration ? ' • ' + Sky.State.formatDuration(r.duration) : '') + '</div>' +
              '</div>' +
            '</div>' +
            '<span style="font-size:11.5px;color:var(--sky-muted);flex-shrink:0;">' + Sky.State.escapeHtml(r.timestamp) + '</span>' +
          '</div>';
        }).join('') + '</div>';

    return (
      '<div class="sky-segment" style="margin-bottom:10px;">' +
        '<button class="sky-segment__btn ' + (recentsFilter === 'all' ? 'is-active' : '') + '" data-rfilter="all">All</button>' +
        '<button class="sky-segment__btn ' + (recentsFilter === 'missed' ? 'is-active' : '') + '" data-rfilter="missed">Missed</button>' +
      '</div>' +
      '<input class="sky-input" id="phone-search" placeholder="Cari riwayat panggilan..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' +
      rows
    );
  }

  function renderContacts(s) {
    var contacts = (s.contacts || []).slice().sort(function (a, b) {
      return a.name.localeCompare(b.name);
    }).filter(function (c) {
      if (!searchQuery) return true;
      var q = searchQuery.toLowerCase();
      return c.name.toLowerCase().indexOf(q) !== -1 || c.number.indexOf(q) !== -1;
    });

    var myCard =
      '<div class="sky-card" style="margin-bottom:12px;">' +
        '<div class="sky-list-row">' +
          '<div style="display:flex;align-items:center;gap:12px;">' +
            '<div class="sky-avatar" style="background:linear-gradient(145deg,#0a84ff,#30d158);">' + Sky.State.getInitials(s.device.ownerName) + '</div>' +
            '<div><div style="font-weight:700;">' + Sky.State.escapeHtml(s.device.ownerName) + '</div><div style="font-size:12px;color:var(--sky-muted);">My Card • ' + Sky.State.escapeHtml(s.device.phoneNumber) + '</div></div>' +
          '</div>' +
        '</div>' +
      '</div>';

    var listHtml = contacts.length === 0
      ? '<div class="sky-empty-state"><div class="sky-empty-state__icon">' + Sky.Icons.ui('user', 22) + '</div><h4>Kontak tidak ditemukan</h4><p>Tambahkan kontak baru menggunakan tombol + di kanan atas.</p></div>'
      : '<div class="sky-card">' + contacts.map(function (c) {
          return '<div class="sky-list-row sky-list-row--clickable" data-open-contact="' + c.id + '">' +
            '<div style="display:flex;align-items:center;gap:11px;min-width:0;">' +
              '<div class="sky-avatar" style="width:36px;height:36px;background:' + (c.color || '#0a84ff') + ';">' + Sky.State.getInitials(c.name) + '</div>' +
              '<div style="min-width:0;">' +
                '<div style="font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(c.name) + (c.favorite ? ' ★' : '') + '</div>' +
                '<div style="font-size:11.5px;color:var(--sky-muted);">' + Sky.State.escapeHtml(c.number) + (c.role ? ' • ' + Sky.State.escapeHtml(c.role) : '') + '</div>' +
              '</div>' +
            '</div>' +
            Sky.Icons.ui('chevronRight', 16) +
          '</div>';
        }).join('') + '</div>';

    return '<input class="sky-input" id="phone-search" placeholder="Cari nama atau nomor..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' + myCard + listHtml;
  }

  function renderKeypad(s) {
    var match = dialValue ? (s.contacts || []).find(function (c) { return c.number.indexOf(dialValue) !== -1; }) : null;
    var keys = [
      ['1', ''], ['2', 'ABC'], ['3', 'DEF'],
      ['4', 'GHI'], ['5', 'JKL'], ['6', 'MNO'],
      ['7', 'PQRS'], ['8', 'TUV'], ['9', 'WXYZ'],
      ['*', ''], ['0', '+'], ['#', '']
    ];

    return (
      '<div class="dialpad-display">' +
        '<div class="dialpad-number">' + Sky.State.escapeHtml(dialValue || '—') + '</div>' +
        '<div class="dialpad-match">' + (match ? Sky.State.escapeHtml(match.name + ' (' + match.number + ')') : '&nbsp;') + '</div>' +
      '</div>' +
      '<div class="dialpad-grid">' +
        keys.map(function (k) {
          return '<button class="dial-key" data-digit="' + k[0] + '"><span class="dial-key__num">' + k[0] + '</span><span class="dial-key__sub">' + k[1] + '</span></button>';
        }).join('') +
      '</div>' +
      '<div class="dialpad-actions">' +
        '<div style="width:44px;"></div>' +
        '<button class="call-trigger-btn" data-act="dial-call" title="Call">' + Sky.Icons.ui('phone', 28) + '</button>' +
        '<button class="app-icon-btn" style="width:44px;height:44px;" data-act="dial-back" title="Backspace">' + Sky.Icons.ui('backspace', 20) + '</button>' +
      '</div>'
    );
  }

  function renderContactDetailSheet(s) {
    var c = (s.contacts || []).find(function (x) { return x.id === activeContactId; });
    if (!c) return '';
    return (
      '<div class="sky-sheet-backdrop" data-sheet-close="1">' +
        '<div class="sky-sheet" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div style="text-align:center;display:flex;flex-direction:column;align-items:center;gap:6px;">' +
            '<div class="sky-avatar" style="width:68px;height:68px;font-size:24px;background:' + (c.color || '#0a84ff') + ';">' + Sky.State.getInitials(c.name) + '</div>' +
            '<div style="font-size:20px;font-weight:700;">' + Sky.State.escapeHtml(c.name) + '</div>' +
            '<div style="font-size:13px;color:var(--sky-muted);">' + Sky.State.escapeHtml(c.number) + (c.role ? ' • ' + Sky.State.escapeHtml(c.role) : '') + '</div>' +
          '</div>' +
          '<div style="display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;">' +
            '<button class="sky-btn sky-btn--success" data-dial-direct="' + Sky.State.escapeHtml(c.number) + '" data-dial-name="' + Sky.State.escapeHtml(c.name) + '">' + Sky.Icons.ui('phone', 16) + ' Call</button>' +
            '<button class="sky-btn sky-btn--primary" data-msg-contact="' + Sky.State.escapeHtml(c.number) + '">' + Sky.Icons.ui('message', 16) + ' SMS</button>' +
            '<button class="sky-btn sky-btn--muted" data-fav-contact="' + c.id + '">' + Sky.Icons.ui('star', 16) + (c.favorite ? ' Unfav' : ' Fav') + '</button>' +
          '</div>' +
          (c.notes ? '<div class="sky-card" style="padding:12px;font-size:13px;color:var(--sky-muted);">' + Sky.State.escapeHtml(c.notes) + '</div>' : '') +
          '<div style="display:flex;gap:8px;">' +
            '<button class="sky-btn sky-btn--muted sky-btn--full" data-edit-contact="' + c.id + '">Edit</button>' +
            '<button class="sky-btn sky-btn--danger sky-btn--full" data-del-contact="' + c.id + '">Delete</button>' +
          '</div>' +
        '</div>' +
      '</div>'
    );
  }

  function renderContactFormSheet() {
    if (!editingContact) return '';
    return (
      '<div class="sky-sheet-backdrop" data-sheet-close="1">' +
        '<div class="sky-sheet" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header">' +
            '<span class="sky-sheet__title">' + (editingContact.id ? 'Edit Contact' : 'New Contact') + '</span>' +
            '<button class="app-icon-btn" data-sheet-close="1">' + Sky.Icons.ui('close', 16) + '</button>' +
          '</div>' +
          (formError ? '<div class="sky-inline-error">' + Sky.Icons.ui('alert', 16) + ' ' + Sky.State.escapeHtml(formError) + '</div>' : '') +
          '<input class="sky-input" id="cf-name" placeholder="Nama lengkap *" value="' + Sky.State.escapeHtml(editingContact.name || '') + '" />' +
          '<input class="sky-input" id="cf-number" placeholder="Nomor telepon (mis. 555-0199) *" value="' + Sky.State.escapeHtml(editingContact.number || '') + '" />' +
          '<input class="sky-input" id="cf-role" placeholder="Pekerjaan / Grup (opsional)" value="' + Sky.State.escapeHtml(editingContact.role || '') + '" />' +
          '<input class="sky-input" id="cf-notes" placeholder="Catatan" value="' + Sky.State.escapeHtml(editingContact.notes || '') + '" />' +
          '<button class="sky-btn sky-btn--primary sky-btn--full" data-save-contact="1">Simpan Kontak</button>' +
        '</div>' +
      '</div>'
    );
  }

  function render(container) {
    bindOverlayOnce();
    var s = Sky.State.get();

    // Clear missed flag badge when opening Recents
    var bodyHtml = '';
    if (tab === 'recents') bodyHtml = renderRecents(s);
    else if (tab === 'contacts') bodyHtml = renderContacts(s);
    else bodyHtml = renderKeypad(s);

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">' + (tab === 'recents' ? 'Recents' : (tab === 'contacts' ? 'Contacts' : 'Keypad')) + '</h1>' +
          (tab === 'contacts'
            ? '<button class="app-icon-btn" data-act="new-contact" title="Add Contact">' + Sky.Icons.ui('plus', 18) + '</button>'
            : (tab === 'recents' && s.recents.length > 0
              ? '<button class="springboard-pill-btn" style="color:var(--sky-danger);background:var(--sky-surface-variant);" data-act="clear-recents">Clear</button>'
              : '')) +
        '</div>' +
        '<div class="app-content scroll-y">' + bodyHtml + '</div>' +
        '<nav class="app-tabbar">' +
          '<button class="app-tab ' + (tab === 'recents' ? 'is-active' : '') + '" data-ptab="recents">' + Sky.Icons.ui('clock', 19) + '<span>Recents</span></button>' +
          '<button class="app-tab ' + (tab === 'contacts' ? 'is-active' : '') + '" data-ptab="contacts">' + Sky.Icons.ui('user', 19) + '<span>Contacts</span></button>' +
          '<button class="app-tab ' + (tab === 'keypad' ? 'is-active' : '') + '" data-ptab="keypad">' + Sky.Icons.ui('grid', 19) + '<span>Keypad</span></button>' +
        '</nav>' +
        renderContactDetailSheet(s) +
        renderContactFormSheet() +
      '</div>';

    var searchEl = container.querySelector('#phone-search');
    if (searchEl) {
      searchEl.addEventListener('input', function (e) {
        searchQuery = e.target.value;
        render(container);
        var next = container.querySelector('#phone-search');
        if (next) { next.focus(); next.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }

    container.onclick = function (e) {
      if (e.target.closest('[data-sheet-close]')) {
        activeContactId = null;
        editingContact = null;
        formError = '';
        render(container);
        return;
      }

      var tabBtn = e.target.closest('[data-ptab]');
      if (tabBtn) {
        tab = tabBtn.getAttribute('data-ptab');
        searchQuery = '';
        render(container);
        return;
      }

      var rfilter = e.target.closest('[data-rfilter]');
      if (rfilter) {
        recentsFilter = rfilter.getAttribute('data-rfilter');
        render(container);
        return;
      }

      var digit = e.target.closest('[data-digit]');
      if (digit) {
        var d = digit.getAttribute('data-digit');
        if (dialValue.length < 14) dialValue += d;
        if (Sky.Audio) Sky.Audio.dialKey(d);
        render(container);
        return;
      }

      var dialDirect = e.target.closest('[data-dial-direct]');
      if (dialDirect) {
        activeContactId = null;
        startCall(dialDirect.getAttribute('data-dial-direct'), dialDirect.getAttribute('data-dial-name'));
        render(container);
        return;
      }

      var msgContact = e.target.closest('[data-msg-contact]');
      if (msgContact) {
        var num = msgContact.getAttribute('data-msg-contact');
        activeContactId = null;
        Sky.Router.open('messages', { number: num });
        return;
      }

      var openContact = e.target.closest('[data-open-contact]');
      if (openContact) {
        activeContactId = openContact.getAttribute('data-open-contact');
        render(container);
        return;
      }

      var favBtn = e.target.closest('[data-fav-contact]');
      if (favBtn) {
        var fid = favBtn.getAttribute('data-fav-contact');
        Sky.State.mutate(function (st) {
          var c = st.contacts.find(function (x) { return x.id === fid; });
          if (c) c.favorite = !c.favorite;
        }, 'phone');
        render(container);
        return;
      }

      var editBtn = e.target.closest('[data-edit-contact]');
      if (editBtn) {
        var eid = editBtn.getAttribute('data-edit-contact');
        var found = Sky.State.get().contacts.find(function (x) { return x.id === eid; });
        if (found) {
          editingContact = Object.assign({}, found);
          activeContactId = null;
          formError = '';
          render(container);
        }
        return;
      }

      var delBtn = e.target.closest('[data-del-contact]');
      if (delBtn) {
        var did = delBtn.getAttribute('data-del-contact');
        Sky.State.mutate(function (st) {
          st.contacts = st.contacts.filter(function (x) { return x.id !== did; });
        }, 'phone');
        Sky.Bridge.emit('phone:contact:delete', did);
        activeContactId = null;
        render(container);
        return;
      }

      if (e.target.closest('[data-save-contact]')) {
        var name = (container.querySelector('#cf-name').value || '').trim();
        var number = (container.querySelector('#cf-number').value || '').trim();
        var role = (container.querySelector('#cf-role').value || '').trim();
        var notes = (container.querySelector('#cf-notes').value || '').trim();
        if (!name || !number) {
          formError = 'Nama dan nomor telepon wajib diisi.';
          render(container);
          return;
        }
        var payload = {
          id: editingContact.id || ('c-' + Date.now()),
          name: name,
          number: number,
          role: role,
          notes: notes,
          favorite: Boolean(editingContact.favorite),
          color: editingContact.color || '#0a84ff'
        };
        Sky.State.mutate(function (st) {
          var idx = st.contacts.findIndex(function (x) { return x.id === payload.id; });
          if (idx >= 0) st.contacts[idx] = payload;
          else st.contacts.push(payload);
        }, 'phone');
        Sky.Bridge.emit('phone:contact:save', payload);
        editingContact = null;
        formError = '';
        render(container);
        return;
      }

      var actBtn = e.target.closest('[data-act]');
      if (!actBtn) return;
      var act = actBtn.getAttribute('data-act');
      if (act === 'dial-back') {
        dialValue = dialValue.slice(0, -1);
        render(container);
      } else if (act === 'dial-call') {
        if (dialValue) {
          startCall(dialValue);
          dialValue = '';
          render(container);
        }
      } else if (act === 'new-contact') {
        editingContact = {};
        formError = '';
        render(container);
      } else if (act === 'clear-recents') {
        Sky.State.mutate(function (st) { st.recents = []; }, 'phone');
        render(container);
      }
    };
  }

  Sky.PhoneActions = {
    startCall: startCall,
    acceptCall: acceptCall,
    declineCall: declineCall,
    endCall: endCall,
    finalizeCall: finalizeCall,
    renderCallOverlay: renderCallOverlay
  };

  Sky.Router.register('phone', {
    render: render,
    onTick: function () {
      var timerEl = document.getElementById('call-live-timer');
      var call = Sky.State.get().activeCall;
      if (timerEl && call && call.status === 'connected') {
        timerEl.textContent = (call.hold ? 'On Hold • ' : '') + Sky.State.formatDuration(call.duration);
      }
    }
  });
})(window);
