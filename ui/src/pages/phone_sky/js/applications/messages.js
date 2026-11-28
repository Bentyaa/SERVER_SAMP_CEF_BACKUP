/* ==========================================================================
   Messages (SMS) Application — Inbox, Thread Chat, Attachments & Composer
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var activeThreadId = null;
  var searchQuery = '';
  var showNewModal = false;
  var showAttachTray = false;
  var composerError = '';

  function openOrCreateThreadByNumber(number) {
    var s = Sky.State.get();
    var existing = s.messages.find(function (t) { return t.number === number; });
    if (existing) {
      activeThreadId = existing.id;
      return;
    }
    var contact = (s.contacts || []).find(function (c) { return c.number === number; });
    var newId = 't-' + Date.now();
    Sky.State.mutate(function (st) {
      st.messages.unshift({
        id: newId,
        number: number,
        name: contact ? contact.name : number,
        unread: 0,
        messages: []
      });
    }, 'messages');
    activeThreadId = newId;
  }

  function markRead(threadId) {
    var t = Sky.State.get().messages.find(function (x) { return x.id === threadId; });
    if (t && t.unread > 0) {
      Sky.State.mutate(function (st) {
        var found = st.messages.find(function (x) { return x.id === threadId; });
        if (found) found.unread = 0;
      }, 'messages');
      Sky.Bridge.emit('phone:sms:read', threadId);
    }
  }

  function sendMessage(thread, text, attachment) {
    var s = Sky.State.get();
    if (s.settings.airplaneMode) {
      composerError = 'Tidak dapat mengirim pesan saat Airplane Mode aktif.';
      if (Sky.Audio) Sky.Audio.error();
      return false;
    }
    var trimmed = (text || '').trim();
    if (!trimmed && !attachment) {
      composerError = 'Tulis pesan terlebih dahulu.';
      return false;
    }
    composerError = '';
    var item = {
      id: 'm-' + Date.now(),
      sender: 'me',
      text: trimmed || (attachment ? attachment.label : ''),
      timestamp: Sky.State.formatClock(),
      attachment: attachment || null
    };
    Sky.State.mutate(function (st) {
      var target = st.messages.find(function (x) { return x.id === thread.id; });
      if (target) {
        target.messages.push(item);
        st.messages = [target].concat(st.messages.filter(function (x) { return x.id !== target.id; }));
      }
    }, 'messages');
    Sky.Bridge.emit('phone:sms:send', { number: thread.number, text: item.text, attachment: attachment || null });
    if (Sky.Audio) Sky.Audio.tap();
    return true;
  }

  function renderInbox(container, s) {
    var list = (s.messages || []).filter(function (t) {
      if (!searchQuery) return true;
      var q = searchQuery.toLowerCase();
      return t.name.toLowerCase().indexOf(q) !== -1 || t.number.indexOf(q) !== -1;
    });

    var rowsHtml = list.length === 0
      ? '<div class="sky-empty-state"><div class="sky-empty-state__icon">' + Sky.Icons.ui('message', 22) + '</div><h4>Tidak ada percakapan</h4><p>Mulai pesan baru dengan tombol + di kanan atas.</p></div>'
      : '<div class="sky-card">' + list.map(function (t) {
          var last = t.messages[t.messages.length - 1];
          return '<div class="msg-thread-row" data-open-thread="' + t.id + '">' +
            (t.unread > 0 ? '<span class="msg-unread-dot"></span>' : '<span style="width:9px;"></span>') +
            '<div class="sky-avatar" style="background:linear-gradient(145deg,#30d158,#0a84ff);">' + Sky.State.getInitials(t.name) + '</div>' +
            '<div style="flex:1;min-width:0;">' +
              '<div style="display:flex;justify-content:space-between;gap:6px;">' +
                '<strong style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(t.name) + '</strong>' +
                '<span style="font-size:11px;color:var(--sky-muted);flex-shrink:0;">' + Sky.State.escapeHtml(last ? last.timestamp : '') + '</span>' +
              '</div>' +
              '<div style="font-size:12.5px;color:var(--sky-muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' +
                Sky.State.escapeHtml(last ? last.text : 'Belum ada pesan') +
              '</div>' +
            '</div>' +
          '</div>';
        }).join('') + '</div>';

    var newModalHtml = !showNewModal ? '' : (
      '<div class="sky-sheet-backdrop" data-msg-close-modal="1">' +
        '<div class="sky-sheet" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header">' +
            '<span class="sky-sheet__title">New Message</span>' +
            '<button class="app-icon-btn" data-msg-close-modal="1">' + Sky.Icons.ui('close', 16) + '</button>' +
          '</div>' +
          '<input class="sky-input" id="msg-new-number" placeholder="Masukkan nomor tujuan (mis. 555-0192)" />' +
          '<div style="font-size:11px;color:var(--sky-muted);font-weight:600;">PILIH DARI KONTAK</div>' +
          '<div class="sky-card scroll-y" style="max-height:190px;">' +
            (s.contacts || []).map(function (c) {
              return '<div class="sky-list-row sky-list-row--clickable" data-pick-num="' + Sky.State.escapeHtml(c.number) + '">' +
                '<div><strong>' + Sky.State.escapeHtml(c.name) + '</strong><div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(c.number) + '</div></div>' +
                Sky.Icons.ui('chevronRight', 15) +
              '</div>';
            }).join('') +
          '</div>' +
          '<button class="sky-btn sky-btn--primary sky-btn--full" data-start-new-chat="1">Mulai Chat</button>' +
        '</div>' +
      '</div>'
    );

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header">' +
          '<h1 class="app-header__title">Messages</h1>' +
          '<button class="app-icon-btn" data-msg-new="1" title="New Message">' + Sky.Icons.ui('plus', 18) + '</button>' +
        '</div>' +
        '<div class="app-content scroll-y">' +
          '<input class="sky-input" id="msg-search" placeholder="Cari pesan atau kontak..." value="' + Sky.State.escapeHtml(searchQuery) + '" style="margin-bottom:12px;" />' +
          rowsHtml +
        '</div>' +
        newModalHtml +
      '</div>';

    var searchEl = container.querySelector('#msg-search');
    if (searchEl) {
      searchEl.addEventListener('input', function (e) {
        searchQuery = e.target.value;
        renderInbox(container, Sky.State.get());
        var n = container.querySelector('#msg-search');
        if (n) { n.focus(); n.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }
  }

  function renderThread(container, s, thread) {
    var bubblesHtml = thread.messages.length === 0
      ? '<div class="sky-empty-state" style="margin:auto;"><p>Kirim pesan pertama ke ' + Sky.State.escapeHtml(thread.name) + '.</p></div>'
      : thread.messages.map(function (m) {
          return '<div class="msg-bubble ' + (m.sender === 'me' ? 'msg-bubble--me' : 'msg-bubble--them') + '">' +
            (m.attachment && m.attachment.type === 'location'
              ? '<div style="font-size:11px;font-weight:700;margin-bottom:4px;display:flex;align-items:center;gap:4px;">' + Sky.Icons.ui('mapPin', 13) + ' Lokasi GPS</div>'
              : '') +
            Sky.State.escapeHtml(m.text) +
            '<span class="msg-bubble__time">' + Sky.State.escapeHtml(m.timestamp) + '</span>' +
          '</div>';
        }).join('');

    var attachHtml = !showAttachTray ? '' : (
      '<div class="msg-attach-tray">' +
        '<button class="sky-btn sky-btn--muted" style="padding:7px 11px;font-size:12px;" data-send-loc="1">' + Sky.Icons.ui('mapPin', 14) + ' Lokasi Saya</button>' +
        '<button class="sky-btn sky-btn--muted" style="padding:7px 11px;font-size:12px;" data-quick-emoji="👍">👍 Oke</button>' +
        '<button class="sky-btn sky-btn--muted" style="padding:7px 11px;font-size:12px;" data-quick-emoji="🚗">🚗 OTW</button>' +
        '<button class="sky-btn sky-btn--muted" style="padding:7px 11px;font-size:12px;" data-quick-emoji="📍">📍 Shareloc</button>' +
      '</div>'
    );

    container.innerHTML =
      '<div class="app-shell">' +
        '<div class="app-header" style="border-bottom:1px solid var(--sky-hairline);">' +
          '<button class="app-icon-btn" data-msg-back="1">' + Sky.Icons.ui('back', 18) + '</button>' +
          '<div style="flex:1;min-width:0;text-align:center;">' +
            '<div class="app-header__title--sm" style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + Sky.State.escapeHtml(thread.name) + '</div>' +
            '<div style="font-size:11px;color:var(--sky-muted);">' + Sky.State.escapeHtml(thread.number) + '</div>' +
          '</div>' +
          '<div style="display:flex;gap:6px;">' +
            '<button class="app-icon-btn" data-msg-call="' + Sky.State.escapeHtml(thread.number) + '" title="Call">' + Sky.Icons.ui('phone', 16) + '</button>' +
            '<button class="app-icon-btn" style="color:var(--sky-danger);" data-msg-del="' + thread.id + '" title="Delete Thread">' + Sky.Icons.ui('trash', 15) + '</button>' +
          '</div>' +
        '</div>' +
        (composerError ? '<div style="padding:8px 14px 0;"><div class="sky-inline-error">' + Sky.Icons.ui('alert', 15) + ' ' + Sky.State.escapeHtml(composerError) + '</div></div>' : '') +
        '<div class="msg-chat-log scroll-y" id="msg-chat-log">' + bubblesHtml + '</div>' +
        attachHtml +
        '<form class="msg-composer" id="msg-form">' +
          '<button type="button" class="app-icon-btn" data-toggle-attach="1">' + Sky.Icons.ui('plus', 17) + '</button>' +
          '<input class="sky-input" id="msg-input" placeholder="Sky Message..." autocomplete="off" style="border-radius:999px;padding:8px 14px;" />' +
          '<button type="submit" class="app-icon-btn" style="background:var(--sky-success);color:#fff;">' + Sky.Icons.ui('send', 15) + '</button>' +
        '</form>' +
      '</div>';

    var log = container.querySelector('#msg-chat-log');
    if (log) log.scrollTop = log.scrollHeight;

    var form = container.querySelector('#msg-form');
    if (form) {
      form.addEventListener('submit', function (e) {
        e.preventDefault();
        var inp = container.querySelector('#msg-input');
        if (sendMessage(thread, inp ? inp.value : '', null)) {
          showAttachTray = false;
          render(container);
        } else {
          render(container);
        }
      });
    }
  }

  function render(container, params) {
    if (params && params.number) {
      openOrCreateThreadByNumber(params.number);
      params.number = null;
    }

    var s = Sky.State.get();
    var thread = activeThreadId ? s.messages.find(function (t) { return t.id === activeThreadId; }) : null;

    if (thread) {
      markRead(thread.id);
      renderThread(container, s, thread);
    } else {
      activeThreadId = null;
      renderInbox(container, s);
    }

    container.onclick = function (e) {
      var openT = e.target.closest('[data-open-thread]');
      if (openT) {
        activeThreadId = openT.getAttribute('data-open-thread');
        composerError = '';
        showAttachTray = false;
        render(container);
        return;
      }

      if (e.target.closest('[data-msg-back]')) {
        activeThreadId = null;
        composerError = '';
        showAttachTray = false;
        render(container);
        return;
      }

      if (e.target.closest('[data-msg-new]')) {
        showNewModal = true;
        render(container);
        return;
      }

      if (e.target.closest('[data-msg-close-modal]')) {
        showNewModal = false;
        render(container);
        return;
      }

      var pick = e.target.closest('[data-pick-num]');
      if (pick) {
        showNewModal = false;
        openOrCreateThreadByNumber(pick.getAttribute('data-pick-num'));
        render(container);
        return;
      }

      if (e.target.closest('[data-start-new-chat]')) {
        var inp = container.querySelector('#msg-new-number');
        var num = (inp ? inp.value : '').trim();
        if (num) {
          showNewModal = false;
          openOrCreateThreadByNumber(num);
          render(container);
        }
        return;
      }

      var callBtn = e.target.closest('[data-msg-call]');
      if (callBtn && Sky.PhoneActions) {
        Sky.PhoneActions.startCall(callBtn.getAttribute('data-msg-call'));
        return;
      }

      var delBtn = e.target.closest('[data-msg-del]');
      if (delBtn) {
        var tid = delBtn.getAttribute('data-msg-del');
        Sky.State.mutate(function (st) {
          st.messages = st.messages.filter(function (x) { return x.id !== tid; });
        }, 'messages');
        Sky.Bridge.emit('phone:sms:delete', tid);
        activeThreadId = null;
        render(container);
        return;
      }

      if (e.target.closest('[data-toggle-attach]')) {
        showAttachTray = !showAttachTray;
        render(container);
        return;
      }

      if (e.target.closest('[data-send-loc]') && thread) {
        var p = Sky.State.get().gps.player;
        sendMessage(thread, 'Lokasi saya: ' + p.zone + ' (' + p.x.toFixed(0) + ', ' + p.y.toFixed(0) + ')', { type: 'location', x: p.x, y: p.y });
        showAttachTray = false;
        render(container);
        return;
      }

      var em = e.target.closest('[data-quick-emoji]');
      if (em && thread) {
        sendMessage(thread, em.textContent.trim(), null);
        showAttachTray = false;
        render(container);
      }
    };
  }

  Sky.Router.register('messages', {
    render: render,
    onDestroy: function () {
      showNewModal = false;
      showAttachTray = false;
      composerError = '';
    }
  });
})(window);
