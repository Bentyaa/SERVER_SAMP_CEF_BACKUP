/**
 * Phone & Contacts Application (Figma call 1:2529, call 2 1:2627, call 3 1:2726)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var activeTab = 'keypad'; // 'recents' | 'contacts' | 'keypad'
  var dialNumber = '';
  var searchQuery = '';

  var KEYPAD_KEYS = [
    { d: '1', l: '' }, { d: '2', l: 'ABC' }, { d: '3', l: 'DEF' },
    { d: '4', l: 'GHI' }, { d: '5', l: 'JKL' }, { d: '6', l: 'MNO' },
    { d: '7', l: 'PQRS' }, { d: '8', l: 'TUV' }, { d: '9', l: 'WXYZ' },
    { d: '*', l: '' }, { d: '0', l: '+' }, { d: '#', l: '' }
  ];

  function startCall(number, contactName, avatar) {
    var st = NS.State.get();
    if (st.device.airplaneMode) {
      NS.Toast('Disable Airplane Mode to place calls');
      return;
    }
    var num = String(number || '').trim();
    if (!num) {
      NS.Toast('Enter a phone number');
      return;
    }
    var matched = NS.State.findContactByNumber(num);
    var callObj = {
      status: 'dialing',
      number: num,
      name: contactName || (matched && matched.name) || num,
      avatar: avatar || (matched && matched.avatar) || 'assets/images/gallery/photo-08.jpg',
      startedAt: null,
      muted: false,
      speaker: false
    };
    st.recents.unshift({
      id: NS.Format.uid('rec'),
      name: callObj.name,
      number: num,
      type: 'outgoing',
      time: NS.Format.formatClock(),
      duration: '00:00'
    });
    NS.State.patch({ activeCall: callObj, diMode: 'call-expanded' }, 'call');
    NS.Bridge.send('phone:call:start', { number: num, name: callObj.name });
    if (NS.Router.getCurrent() === 'phone') NS.Router.refresh();
  }

  function acceptCall() {
    var st = NS.State.get();
    if (!st.activeCall) return;
    st.activeCall.status = 'active';
    st.activeCall.startedAt = Date.now();
    NS.State.patch({ activeCall: st.activeCall, diMode: 'call-compact' }, 'call');
    NS.Bridge.send('phone:call:accept', { number: st.activeCall.number });
    if (NS.Router.getCurrent() === 'phone') NS.Router.refresh();
  }

  function endCall() {
    var st = NS.State.get();
    if (!st.activeCall) return;
    var num = st.activeCall.number;
    NS.State.patch({ activeCall: null, diMode: 'idle' }, 'call');
    NS.Bridge.send('phone:call:end', { number: num });
    NS.Toast('Call ended');
    if (NS.Router.getCurrent() === 'phone') NS.Router.refresh();
  }

  function openNewContactModal(prefillNumber) {
    var modalRoot = document.getElementById('modal-root');
    if (!modalRoot) return;
    var Icons = NS.Icons;
    var Fmt = NS.Format;

    modalRoot.classList.remove('hidden');
    modalRoot.innerHTML =
      '<div class="ios-sheet">' +
        '<div class="sheet-header">' +
          '<button type="button" class="ios-nav-btn" id="nc-cancel">Cancel</button>' +
          '<span class="ios-nav-title">New Contact</span>' +
          '<button type="button" class="ios-nav-btn" id="nc-done">Done</button>' +
        '</div>' +
        '<div class="sheet-avatar-placeholder">' + Icons.user(52) + '</div>' +
        '<div style="text-align:center;color:var(--accent-blue);font-size:13.5px;font-weight:600;margin-bottom:6px">Add Photo</div>' +
        '<div id="nc-error" class="app-error-box hidden"></div>' +
        '<div class="sheet-form-group">' +
          '<input class="sheet-input" id="nc-first" placeholder="First name" autocomplete="off">' +
          '<input class="sheet-input" id="nc-last" placeholder="Last name" autocomplete="off">' +
          '<input class="sheet-input" id="nc-company" placeholder="Company / Job (e.g. Police, Mechanic)" autocomplete="off">' +
          '<input class="sheet-input" id="nc-phone" placeholder="+ add phone" value="' + Fmt.escapeHtml(prefillNumber || '') + '" autocomplete="off">' +
        '</div>' +
      '</div>';

    function close() {
      modalRoot.classList.add('hidden');
      modalRoot.innerHTML = '';
    }

    modalRoot.querySelector('#nc-cancel').addEventListener('click', close);
    modalRoot.querySelector('#nc-done').addEventListener('click', function () {
      var first = modalRoot.querySelector('#nc-first').value.trim();
      var last = modalRoot.querySelector('#nc-last').value.trim();
      var company = modalRoot.querySelector('#nc-company').value.trim();
      var phone = modalRoot.querySelector('#nc-phone').value.trim();
      var errEl = modalRoot.querySelector('#nc-error');

      if (!first || !phone) {
        errEl.textContent = 'First name and phone number are required.';
        errEl.classList.remove('hidden');
        return;
      }

      var job = 'Civilian';
      var low = company.toLowerCase();
      if (low.indexOf('police') !== -1 || low.indexOf('lspd') !== -1) job = 'Police';
      else if (low.indexOf('mech') !== -1 || low.indexOf('custom') !== -1) job = 'Mechanic';
      else if (low.indexOf('ems') !== -1 || low.indexOf('med') !== -1) job = 'EMS';
      else if (low.indexOf('taxi') !== -1 || low.indexOf('cab') !== -1) job = 'Taxi';

      var contact = {
        id: NS.Format.uid('c'),
        name: (first + ' ' + last).trim(),
        number: phone,
        job: job,
        company: company || 'Los Santos',
        avatar: 'assets/images/gallery/photo-01.jpg'
      };
      NS.State.get().contacts.unshift(contact);
      NS.Bridge.send('phone:contact:add', contact);
      NS.Toast('Contact saved');
      close();
      activeTab = 'contacts';
      NS.Router.refresh();
    });
  }

  function renderActiveCall(container, call) {
    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var secs = call.startedAt ? Math.floor((Date.now() - call.startedAt) / 1000) : 0;
    var statusLabel = call.status === 'dialing' ? 'Calling…' : (call.status === 'incoming' ? 'Incoming call…' : Fmt.formatDuration(secs));

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="active-call-view">' +
          '<div style="text-align:center">' +
            '<img class="call-avatar-lg" src="' + Fmt.escapeHtml(call.avatar) + '" alt="">' +
            '<div style="font-size:26px;font-weight:800">' + Fmt.escapeHtml(call.name) + '</div>' +
            '<div style="font-size:15px;color:var(--text-secondary);margin-top:4px" id="active-call-status">' + statusLabel + '</div>' +
          '</div>' +
          '<div class="call-controls-grid">' +
            '<button type="button" class="call-ctrl-item" data-call-ctrl="mute"><span class="call-ctrl-circle' + (call.muted ? ' is-active' : '') + '">' + Icons.mic(24) + '</span><span>Mute</span></button>' +
            '<button type="button" class="call-ctrl-item" data-call-ctrl="keypad"><span class="call-ctrl-circle">' + Icons.keypad(24) + '</span><span>Keypad</span></button>' +
            '<button type="button" class="call-ctrl-item" data-call-ctrl="speaker"><span class="call-ctrl-circle' + (call.speaker ? ' is-active' : '') + '">' + Icons.volume(24) + '</span><span>Speaker</span></button>' +
          '</div>' +
          '<div style="display:flex;gap:28px;align-items:center">' +
            '<button type="button" class="key-call-btn" style="background:var(--accent-red)" id="call-hangup-btn" aria-label="End Call">' + Icons.phoneOff(28) + '</button>' +
            (call.status === 'incoming' ? '<button type="button" class="key-call-btn" id="call-accept-btn" aria-label="Accept Call">' + Icons.phone(28) + '</button>' : '') +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelector('#call-hangup-btn').addEventListener('click', endCall);
    var acc = container.querySelector('#call-accept-btn');
    if (acc) acc.addEventListener('click', acceptCall);
    container.querySelectorAll('[data-call-ctrl]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var c = btn.getAttribute('data-call-ctrl');
        if (c === 'mute') { call.muted = !call.muted; NS.Router.refresh(); }
        if (c === 'speaker') { call.speaker = !call.speaker; NS.Router.refresh(); }
        if (c === 'keypad') NS.Toast('DTMF tone keypad ready');
      });
    });
  }

  function renderPhone(container, params) {
    var st = NS.State.get();
    if (params && params.tab) activeTab = params.tab;
    if (st.activeCall) {
      renderActiveCall(container, st.activeCall);
      return;
    }

    var Icons = NS.Icons;
    var Fmt = NS.Format;
    var bodyHtml = '';

    if (activeTab === 'keypad') {
      var keysHtml = KEYPAD_KEYS.map(function (k) {
        return (
          '<button type="button" class="key-btn" data-key="' + k.d + '">' +
            '<span class="key-digit">' + k.d + '</span>' +
            (k.l ? '<span class="key-letters">' + k.l + '</span>' : '') +
          '</button>'
        );
      }).join('');

      bodyHtml =
        '<div class="phone-body">' +
          '<div class="keypad-display">' +
            '<div class="keypad-number" id="keypad-num">' + Fmt.escapeHtml(dialNumber) + '</div>' +
            (dialNumber ? '<button type="button" class="keypad-add-link" id="keypad-add-contact">Add Number</button>' : '') +
          '</div>' +
          '<div class="keypad-grid">' + keysHtml + '</div>' +
          '<div class="keypad-call-row">' +
            '<span></span>' +
            '<button type="button" class="key-call-btn" id="keypad-call-btn" aria-label="Call">' + Icons.phone(28) + '</button>' +
            (dialNumber ? '<button type="button" class="key-del-btn" id="keypad-del-btn" aria-label="Backspace">' + Icons.backspace(24) + '</button>' : '<span></span>') +
          '</div>' +
        '</div>';
    } else if (activeTab === 'contacts') {
      var filtered = (st.contacts || []).filter(function (c) {
        if (!searchQuery) return true;
        var q = searchQuery.toLowerCase();
        return c.name.toLowerCase().indexOf(q) !== -1 || String(c.number).indexOf(q) !== -1 || String(c.job || '').toLowerCase().indexOf(q) !== -1;
      });

      var rowsHtml = filtered.length ? filtered.map(function (c) {
        var badgeClass = String(c.job || 'civilian').toLowerCase();
        return (
          '<div class="contact-row" data-contact-id="' + Fmt.escapeHtml(c.id) + '">' +
            '<img class="contact-row-avatar" src="' + Fmt.escapeHtml(c.avatar || 'assets/images/gallery/photo-08.jpg') + '" alt="">' +
            '<span class="contact-row-name">' + Fmt.escapeHtml(c.name) + '</span>' +
            (c.job && c.job !== 'Civilian' ? '<span class="job-badge ' + badgeClass + '">' + Fmt.escapeHtml(c.job) + '</span>' : '') +
            '<div class="contact-quick-actions">' +
              '<button type="button" class="contact-mini-btn call" data-call-num="' + Fmt.escapeHtml(c.number) + '" title="Call">' + Icons.phone(14) + '</button>' +
              '<button type="button" class="contact-mini-btn msg" data-msg-num="' + Fmt.escapeHtml(c.number) + '" title="Message">' + Icons.message(14) + '</button>' +
            '</div>' +
          '</div>'
        );
      }).join('') : '<div class="app-empty-state"><h3>No Contacts Found</h3><p>Try a different search or tap + to add a new contact.</p></div>';

      bodyHtml =
        '<div class="phone-body">' +
          '<div class="ios-nav">' +
            '<button type="button" class="ios-nav-btn" id="contacts-lists-btn">' + Icons.chevronLeft(18) + ' Lists</button>' +
            '<span></span>' +
            '<button type="button" class="ios-nav-btn" id="contacts-add-btn" aria-label="Add Contact">' + Icons.plus(22) + '</button>' +
          '</div>' +
          '<div class="ios-large-title">Contacts</div>' +
          '<div class="ios-search-wrap">' + Icons.search(16) + '<input id="contacts-search" placeholder="Search" value="' + Fmt.escapeHtml(searchQuery) + '"></div>' +
          '<div class="scroll-y" style="flex:1">' +
            '<div class="contact-mycard">' +
              '<img src="' + Fmt.escapeHtml(st.device.avatar || 'assets/images/gallery/photo-07.jpg') + '" alt="">' +
              '<div>' +
                '<div style="font-size:18px;font-weight:800">' + Fmt.escapeHtml(st.device.ownerName || 'Warga Kota Impian') + '</div>' +
                '<div style="font-size:13px;color:var(--text-muted)">My Card • #' + Fmt.escapeHtml(st.device.phoneNumber || '0332') + '</div>' +
              '</div>' +
            '</div>' +
            '<div class="contact-section-label">Contacts</div>' +
            rowsHtml +
          '</div>' +
        '</div>';
    } else {
      var recents = st.recents || [];
      var recHtml = recents.length ? recents.map(function (r) {
        var missed = r.type === 'missed';
        return (
          '<div class="contact-row" data-call-num="' + Fmt.escapeHtml(r.number) + '">' +
            '<div style="flex:1">' +
              '<div class="contact-row-name" style="color:' + (missed ? 'var(--accent-red)' : '#fff') + '">' + Fmt.escapeHtml(r.name) + '</div>' +
              '<div style="font-size:12px;color:var(--text-muted)">' + Fmt.escapeHtml(r.type) + ' • ' + Fmt.escapeHtml(r.number) + '</div>' +
            '</div>' +
            '<span style="font-size:12.5px;color:var(--text-muted)">' + Fmt.escapeHtml(r.time) + '</span>' +
          '</div>'
        );
      }).join('') : '<div class="app-empty-state"><h3>No Recent Calls</h3><p>Your incoming and outgoing call history will appear here.</p></div>';

      bodyHtml =
        '<div class="phone-body">' +
          '<div class="ios-nav"><span></span><span class="ios-nav-title">Recents</span><button type="button" class="ios-nav-btn" id="recents-clear">Clear</button></div>' +
          '<div class="ios-large-title">Recents</div>' +
          '<div class="scroll-y" style="flex:1">' + recHtml + '</div>' +
        '</div>';
    }

    container.innerHTML =
      '<section class="app-screen no-pad-bottom anim-app-open">' +
        bodyHtml +
        '<nav class="phone-tabbar">' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'recents' ? ' is-active' : '') + '" data-phone-tab="recents">' + Icons.clock(21) + '<span>Recents</span></button>' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'contacts' ? ' is-active' : '') + '" data-phone-tab="contacts">' + Icons.user(21) + '<span>Contacts</span></button>' +
          '<button type="button" class="tabbar-btn' + (activeTab === 'keypad' ? ' is-active' : '') + '" data-phone-tab="keypad">' + Icons.keypad(21) + '<span>Keypad</span></button>' +
        '</nav>' +
      '</section>';

    // Bind Tab Switches
    container.querySelectorAll('[data-phone-tab]').forEach(function (t) {
      t.addEventListener('click', function () {
        activeTab = t.getAttribute('data-phone-tab');
        NS.Router.refresh();
      });
    });

    // Keypad Events
    container.querySelectorAll('[data-key]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        if (dialNumber.length < 12) {
          dialNumber += btn.getAttribute('data-key');
          NS.Router.refresh();
        }
      });
    });

    var delBtn = container.querySelector('#keypad-del-btn');
    if (delBtn) delBtn.addEventListener('click', function () { dialNumber = dialNumber.slice(0, -1); NS.Router.refresh(); });

    var callBtn = container.querySelector('#keypad-call-btn');
    if (callBtn) callBtn.addEventListener('click', function () { startCall(dialNumber); });

    var addNumBtn = container.querySelector('#keypad-add-contact');
    if (addNumBtn) addNumBtn.addEventListener('click', function () { openNewContactModal(dialNumber); });

    // Contacts Events
    var addBtn = container.querySelector('#contacts-add-btn');
    if (addBtn) addBtn.addEventListener('click', function () { openNewContactModal(''); });

    var searchEl = container.querySelector('#contacts-search');
    if (searchEl) {
      searchEl.addEventListener('input', function () {
        searchQuery = searchEl.value;
        NS.Router.refresh();
        var ref = document.getElementById('contacts-search');
        if (ref) { ref.focus(); ref.setSelectionRange(searchQuery.length, searchQuery.length); }
      });
    }

    container.querySelectorAll('[data-call-num]').forEach(function (el) {
      el.addEventListener('click', function (e) {
        e.stopPropagation();
        startCall(el.getAttribute('data-call-num'));
      });
    });

    container.querySelectorAll('[data-msg-num]').forEach(function (el) {
      el.addEventListener('click', function (e) {
        e.stopPropagation();
        var num = el.getAttribute('data-msg-num');
        NS.Router.open('messages', { openNumber: num });
      });
    });

    var clearRec = container.querySelector('#recents-clear');
    if (clearRec) {
      clearRec.addEventListener('click', function () {
        NS.State.get().recents = [];
        NS.Toast('Call history cleared');
        NS.Router.refresh();
      });
    }
  }

  NS.PhoneActions = {
    startCall: startCall,
    acceptCall: acceptCall,
    endCall: endCall
  };

  NS.Router.register('phone', { render: renderPhone });
})(window);
