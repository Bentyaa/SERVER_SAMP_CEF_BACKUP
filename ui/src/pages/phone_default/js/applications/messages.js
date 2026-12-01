/**
 * Messages / iMessage Application (Figma iMessage 1–4: 1:2051, 1:2130, 1:2250, 1:2360)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var view = 'list'; // 'list' | 'chat' | 'compose'
  var activeThreadId = null;
  var activeTapbackMsgId = null;
  var filterUnreadOnly = false;

  var TAPBACKS = ['❤️', '👍', '👎', 'HA', '!!', '?'];

  function findOrCreateThread(number, contactName) {
    var st = NS.State.get();
    var num = String(number || '').trim();
    var existing = st.messages.find(function (t) { return String(t.number) === num; });
    if (existing) return existing;
    var contact = NS.State.findContactByNumber(num);
    var created = {
      id: NS.Format.uid('t'),
      contactName: contactName || (contact && contact.name) || num,
      number: num,
      avatar: (contact && contact.avatar) || 'assets/images/gallery/photo-08.jpg',
      unread: 0,
      muted: false,
      time: NS.Format.formatClock(),
      items: []
    };
    st.messages.unshift(created);
    return created;
  }

  function renderList(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var threads = (st.messages || []).filter(function (t) {
      return !filterUnreadOnly || t.unread > 0;
    });

    var rowsHtml = threads.length ? threads.map(function (t) {
      var list = Array.isArray(t.items) ? t.items : [];
      var last = list[list.length - 1];
      var preview = last ? (last.text || (last.photo ? '📷 Photo' : (last.spotify ? '🎵 ' + last.spotify.title : ''))) : 'No messages yet';
      return (
        '<div class="msg-thread-row" data-thread="' + Fmt.escapeHtml(t.id) + '">' +
          '<span class="msg-unread-dot' + (t.unread > 0 ? '' : ' is-read') + '"></span>' +
          '<img class="msg-avatar" src="' + Fmt.escapeHtml(t.avatar) + '" alt="">' +
          '<div class="msg-meta">' +
            '<div class="msg-meta-top">' +
              '<span class="msg-name">' + Fmt.escapeHtml(t.contactName) + '</span>' +
              '<span class="msg-time">' + Fmt.escapeHtml(t.time) + ' ' + Icons.chevronRight(13) + '</span>' +
            '</div>' +
            '<div class="msg-preview">' + Fmt.escapeHtml(preview) + '</div>' +
          '</div>' +
        '</div>'
      );
    }).join('') : '<div class="app-empty-state"><h3>No Messages</h3><p>Tap the compose icon in the top right to start a new conversation.</p></div>';

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="ios-nav">' +
          '<button type="button" class="ios-nav-btn" id="msg-filter-btn">' + Icons.chevronLeft(18) + (filterUnreadOnly ? ' Unread' : ' Filters') + '</button>' +
          '<span></span>' +
          '<div style="display:flex;gap:14px;align-items:center">' +
            '<button type="button" class="ios-nav-btn" id="msg-mark-all" title="Mark all read">' + Icons.moreCircle(21) + '</button>' +
            '<button type="button" class="ios-nav-btn" id="msg-compose-btn" title="New Message">' + Icons.compose(20) + '</button>' +
          '</div>' +
        '</div>' +
        '<div class="ios-large-title">Messages</div>' +
        '<div class="msg-list scroll-y">' + rowsHtml + '</div>' +
      '</section>';

    container.querySelector('#msg-filter-btn').addEventListener('click', function () {
      filterUnreadOnly = !filterUnreadOnly;
      NS.Router.refresh();
    });

    container.querySelector('#msg-mark-all').addEventListener('click', function () {
      st.messages.forEach(function (t) { t.unread = 0; });
      NS.Toast('All messages marked read');
      NS.Router.refresh();
    });

    container.querySelector('#msg-compose-btn').addEventListener('click', function () {
      view = 'compose';
      NS.Router.refresh();
    });

    container.querySelectorAll('[data-thread]').forEach(function (row) {
      row.addEventListener('click', function () {
        activeThreadId = row.getAttribute('data-thread');
        var t = st.messages.find(function (x) { return x.id === activeThreadId; });
        if (t) t.unread = 0;
        view = 'chat';
        activeTapbackMsgId = null;
        NS.Router.refresh();
      });
    });
  }

  function renderChat(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var thread = st.messages.find(function (t) { return t.id === activeThreadId; });
    if (!thread) {
      view = 'list';
      renderList(container);
      return;
    }

    if (!Array.isArray(thread.items)) thread.items = [];
    var unreadTotal = NS.State.getUnreadMessagesCount();

    var itemsHtml = thread.items.length ? thread.items.map(function (m) {
      var side = m.from === 'me' ? 'is-me' : 'is-them';
      var tapbar = activeTapbackMsgId === m.id ? (
        '<div class="tapback-bar">' +
          TAPBACKS.map(function (tb) {
            return '<button type="button" class="tapback-btn' + (m.reaction === tb ? ' is-active' : '') + '" data-react-msg="' + m.id + '" data-react-val="' + tb + '">' + tb + '</button>';
          }).join('') +
        '</div>'
      ) : '';

      var body = '';
      if (m.spotify) {
        var sp = m.spotify;
        body =
          '<div class="spotify-chat-card" data-msg-id="' + m.id + '">' +
            '<div class="spotify-card-url">' + Fmt.escapeHtml(sp.url || 'open.spotify.com') + '</div>' +
            '<div class="spotify-card-head" style="color:#fff">' + Icons.spotify(24) + '</div>' +
            '<div class="spotify-card-body">' +
              '<img class="spotify-card-art" src="' + Fmt.escapeHtml(sp.cover) + '" alt="">' +
              '<div style="font-size:11px;color:#b4b4bc">Song</div>' +
              '<div style="font-size:22px;font-weight:800;margin-top:2px">' + Fmt.escapeHtml(sp.title) + '</div>' +
              '<div style="font-size:12px;color:#b4b4bc;margin-top:3px">' + Fmt.escapeHtml(sp.artist) + ' • ' + Fmt.escapeHtml(sp.year) + ' • ' + Fmt.escapeHtml(sp.duration) + '</div>' +
              '<button type="button" class="spotify-card-play" data-play-spotify="1" aria-label="Play Track">' + Icons.play(20) + '</button>' +
            '</div>' +
          '</div>';
      } else if (m.photo) {
        body = '<img class="chat-photo-msg" src="' + Fmt.escapeHtml(m.photo) + '" data-msg-id="' + m.id + '" alt="Attachment">';
      } else {
        body = '<div class="chat-bubble" data-msg-id="' + m.id + '">' + Fmt.linkify(m.text) + '</div>';
      }

      return (
        '<div class="chat-bubble-wrap ' + side + '">' +
          tapbar +
          body +
          (m.reaction ? '<span class="bubble-reaction-badge">' + Fmt.escapeHtml(m.reaction) + '</span>' : '') +
        '</div>'
      );
    }).join('') : '<div class="app-empty-state"><h3>Start of Conversation</h3><p>Send a text, photo, or track to ' + Fmt.escapeHtml(thread.contactName) + '.</p></div>';

    container.innerHTML =
      '<section class="app-screen no-pad-top no-pad-bottom anim-slide-in">' +
        '<header class="chat-header">' +
          '<button type="button" class="chat-back-pill" id="chat-back-btn">' +
            Icons.chevronLeft(22) +
            (unreadTotal > 0 ? '<span class="chat-unread-badge">' + unreadTotal + '</span>' : '') +
          '</button>' +
          '<div class="chat-profile-center">' +
            '<img src="' + Fmt.escapeHtml(thread.avatar) + '" alt="">' +
            '<span>' + Fmt.escapeHtml(thread.contactName) + ' ›</span>' +
          '</div>' +
          '<div style="text-align:right"><button type="button" class="ios-nav-btn" id="chat-call-btn" title="Call">' + Icons.phone(18) + '</button></div>' +
        '</header>' +
        '<div class="chat-messages scroll-y" id="chat-scroll">' + itemsHtml + '</div>' +
        '<div class="chat-composer">' +
          '<button type="button" style="color:#8e8e93" id="chat-attach-photo" title="Attach Photo">' + Icons.camera(22) + '</button>' +
          '<div class="chat-input-pill">' +
            '<input id="chat-input" placeholder="Text Message" autocomplete="off">' +
            '<button type="button" class="chat-send-btn" id="chat-send-btn" aria-label="Send">' + Icons.send(15) + '</button>' +
          '</div>' +
        '</div>' +
        '<div class="chat-app-tray">' +
          '<button type="button" class="chat-tray-pill is-photos" id="tray-photo" title="Send Recent Photo"><img src="assets/images/apps/photos.png" alt=""></button>' +
          '<button type="button" class="chat-tray-pill is-appstore" id="tray-appstore" title="App Store"><img src="assets/images/apps/appstore.png" alt=""></button>' +
          '<button type="button" class="chat-tray-pill is-spotify" id="tray-spotify" title="Share Spotify Track" style="color:#fff">' + Icons.spotify(20) + '</button>' +
          '<span class="chat-tray-pill"></span><span class="chat-tray-pill"></span><span class="chat-tray-pill"></span>' +
        '</div>' +
      '</section>';

    var scrollEl = container.querySelector('#chat-scroll');
    if (scrollEl) scrollEl.scrollTop = scrollEl.scrollHeight;

    container.querySelector('#chat-back-btn').addEventListener('click', function () {
      view = 'list';
      activeTapbackMsgId = null;
      NS.Router.refresh();
    });

    container.querySelector('#chat-call-btn').addEventListener('click', function () {
      if (NS.PhoneActions) NS.PhoneActions.startCall(thread.number, thread.contactName, thread.avatar);
    });

    function sendText() {
      var inp = container.querySelector('#chat-input');
      var txt = inp.value.trim();
      if (!txt) return;
      if (st.device.airplaneMode) {
        NS.Toast('Airplane Mode is enabled — message not sent');
        return;
      }
      thread.items.push({ id: Fmt.uid('m'), from: 'me', text: txt, time: Fmt.formatClock(), reaction: null });
      thread.time = Fmt.formatClock();
      NS.Bridge.send('phone:message:send', { number: thread.number, contactName: thread.contactName, text: txt });
      NS.Router.refresh();
    }

    container.querySelector('#chat-send-btn').addEventListener('click', sendText);
    container.querySelector('#chat-input').addEventListener('keydown', function (e) {
      if (e.key === 'Enter') sendText();
    });

    // Attach random gallery photo
    function sendPhoto() {
      var gal = st.gallery || [];
      var pick = gal[Math.floor(Math.random() * gal.length)] || { src: 'assets/images/gallery/photo-04.jpg' };
      thread.items.push({ id: Fmt.uid('m'), from: 'me', photo: pick.src, time: Fmt.formatClock(), reaction: null });
      thread.time = Fmt.formatClock();
      NS.Bridge.send('phone:message:send', { number: thread.number, photo: pick.src });
      NS.Router.refresh();
    }
    container.querySelector('#chat-attach-photo').addEventListener('click', sendPhoto);
    container.querySelector('#tray-photo').addEventListener('click', sendPhoto);

    // Share Spotify card (Figma iMessage 4)
    container.querySelector('#tray-spotify').addEventListener('click', function () {
      thread.items.push({
        id: Fmt.uid('m'),
        from: 'me',
        spotify: {
          url: 'open.spotify.com',
          title: 'Jetgiller',
          artist: 'Young Ouzo',
          year: '2022',
          duration: '1:56',
          cover: 'assets/images/widgets/spotify-jetgiller.jpg'
        },
        time: Fmt.formatClock(),
        reaction: null
      });
      thread.time = Fmt.formatClock();
      NS.Router.refresh();
    });

    // Tap message to open Tapback reaction bar
    container.querySelectorAll('[data-msg-id]').forEach(function (b) {
      b.addEventListener('click', function (e) {
        if (e.target.closest('a') || e.target.closest('[data-play-spotify]')) return;
        var mid = b.getAttribute('data-msg-id');
        activeTapbackMsgId = activeTapbackMsgId === mid ? null : mid;
        NS.Router.refresh();
      });
    });

    container.querySelectorAll('[data-react-msg]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var mid = btn.getAttribute('data-react-msg');
        var val = btn.getAttribute('data-react-val');
        var msg = thread.items.find(function (x) { return x.id === mid; });
        if (msg) msg.reaction = msg.reaction === val ? null : val;
        activeTapbackMsgId = null;
        NS.Router.refresh();
      });
    });

    // Play Spotify card inside Dynamic Island!
    container.querySelectorAll('[data-play-spotify]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        st.music.trackIndex = 1; // Jetgiller
        st.music.playing = true;
        st.music.elapsed = 12;
        NS.State.patch({ diMode: 'music-expanded' }, 'music');
        NS.Toast('Playing Jetgiller in Dynamic Island');
      });
    });
  }

  // New Message Composer (Figma iMessage 3 1:2250)
  function renderCompose(container) {
    var st = NS.State.get();
    var Icons = NS.Icons;
    var Fmt = NS.Format;

    var quickContacts = (st.contacts || []).map(function (c) {
      return '<button type="button" class="ios-row is-clickable" data-pick-num="' + Fmt.escapeHtml(c.number) + '" data-pick-name="' + Fmt.escapeHtml(c.name) + '">' +
        '<img class="contact-row-avatar" src="' + Fmt.escapeHtml(c.avatar) + '" alt="">' +
        '<span class="ios-row-label">' + Fmt.escapeHtml(c.name) + '</span>' +
        '<span class="ios-row-val">' + Fmt.escapeHtml(c.number) + '</span>' +
      '</button>';
    }).join('');

    container.innerHTML =
      '<section class="app-screen no-pad-bottom anim-sheet-up" style="background:#242425">' +
        '<div class="ios-nav" style="background:#2d2d2d">' +
          '<span></span>' +
          '<span class="ios-nav-title">New Message</span>' +
          '<button type="button" class="ios-nav-btn" id="compose-cancel">Cancel</button>' +
        '</div>' +
        '<div style="display:flex;align-items:center;gap:8px;padding:10px 16px;border-top:1px solid var(--border-separator);border-bottom:1px solid var(--border-separator)">' +
          '<span style="color:var(--text-muted);font-size:14px;font-weight:600">To:</span>' +
          '<input id="compose-to" placeholder="Phone number or name" style="flex:1;background:none;border:none;outline:none;color:#fff;font-size:14.5px">' +
        '</div>' +
        '<div class="scroll-y" style="flex:1">' + quickContacts + '</div>' +
        '<div class="chat-composer" style="padding-bottom:26px">' +
          '<div class="chat-input-pill">' +
            '<input id="compose-text" placeholder="Text Message" autocomplete="off">' +
            '<button type="button" class="chat-send-btn" id="compose-send" aria-label="Send">' + Icons.send(15) + '</button>' +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#compose-cancel').addEventListener('click', function () {
      view = 'list';
      NS.Router.refresh();
    });

    container.querySelectorAll('[data-pick-num]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        container.querySelector('#compose-to').value = btn.getAttribute('data-pick-num');
        container.querySelector('#compose-text').focus();
      });
    });

    function submitCompose() {
      var to = container.querySelector('#compose-to').value.trim();
      var txt = container.querySelector('#compose-text').value.trim();
      if (!to || !txt) {
        NS.Toast('Masukkan nomor tujuan dan isi pesan');
        return;
      }
      var thread = findOrCreateThread(to);
      if (!Array.isArray(thread.items)) thread.items = [];
      thread.items.push({ id: Fmt.uid('m'), from: 'me', text: txt, time: Fmt.formatClock(), reaction: null });
      thread.time = Fmt.formatClock();
      NS.Bridge.send('phone:message:send', { number: thread.number, contactName: thread.contactName, text: txt });
      activeThreadId = thread.id;
      view = 'chat';
      NS.Router.refresh();
    }

    container.querySelector('#compose-send').addEventListener('click', submitCompose);
    container.querySelector('#compose-text').addEventListener('keydown', function (e) {
      if (e.key === 'Enter') submitCompose();
    });
  }

  function renderMessages(container, params) {
    if (params && params.openNumber) {
      var t = findOrCreateThread(params.openNumber);
      activeThreadId = t.id;
      t.unread = 0;
      view = 'chat';
      params.openNumber = null;
    }
    if (view === 'chat') renderChat(container);
    else if (view === 'compose') renderCompose(container);
    else renderList(container);
  }

  NS.MessagesActions = {
    receiveMessage: function (payload) {
      if (!payload) return;
      var thread = findOrCreateThread(payload.number || '0000', payload.contactName);
      thread.items.push({
        id: NS.Format.uid('m'),
        from: 'them',
        text: payload.text || '',
        time: NS.Format.formatClock(),
        reaction: null
      });
      thread.time = NS.Format.formatClock();
      if (!(NS.Router.getCurrent() === 'messages' && view === 'chat' && activeThreadId === thread.id)) {
        thread.unread = (thread.unread || 0) + 1;
      }
      NS.State.notify('messages');
      if (NS.Router.getCurrent() === 'messages') NS.Router.refresh();
    }
  };

  NS.Router.register('messages', { render: renderMessages });
})(window);
