/**
 * Phone & Contacts Application
 * Tabs: Recents, Contacts (CRUD + Search + Favorites), Keypad (DTMF + Auto-Format), Voicemail
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let activeTab = 'keypad';
    let dialDigits = '';
    let searchQuery = '';

    function render(root, st, params) {
        if (params && params.tab) {
            activeTab = params.tab;
            params.tab = null;
        }

        const headerTitle = activeTab === 'recents' ? 'Recents'
            : activeTab === 'contacts' ? 'Contacts'
            : activeTab === 'voicemail' ? 'Voicemail' : 'Keypad';

        let bodyHtml = '';

        if (activeTab === 'keypad') {
            const keys = [
                ['1', ''], ['2', 'ABC'], ['3', 'DEF'],
                ['4', 'GHI'], ['5', 'JKL'], ['6', 'MNO'],
                ['7', 'PQRS'], ['8', 'TUV'], ['9', 'WXYZ'],
                ['*', ''], ['0', '+'], ['#', '']
            ];
            const matched = dialDigits.length >= 3
                ? st.contacts.find(function (c) { return c.number.indexOf(dialDigits) !== -1; })
                : null;

            bodyHtml =
                '<div class="keypad-display">' +
                    '<div class="keypad-number tabular-nums">' + State.escapeHtml(State.formatPhoneNumber(dialDigits) || '') + '</div>' +
                    (matched
                        ? '<div style="font-size:13px;color:rgb(var(--ios-blue));margin-top:4px;font-weight:600;">' + State.escapeHtml(matched.name) + '</div>'
                        : dialDigits.length >= 3
                            ? '<button type="button" class="ios-link-btn" id="kp-add-contact" style="font-size:13.5px;margin-top:4px;">Add Number</button>'
                            : '<div style="font-size:12px;color:rgb(var(--ios-gray));margin-top:4px;">My Number: ' + State.escapeHtml(State.formatPhoneNumber(st.player.phoneNumber)) + '</div>') +
                '</div>' +
                '<div class="keypad-grid">' +
                    keys.map(function (k) {
                        return '<button type="button" class="keypad-btn" data-kp="' + k[0] + '">' + k[0] + (k[1] ? '<small>' + k[1] + '</small>' : '') + '</button>';
                    }).join('') +
                '</div>' +
                '<div class="keypad-call-row">' +
                    '<div></div>' +
                    '<button type="button" class="keypad-call-btn" id="kp-call-btn" aria-label="Call">' + Icons.APP_SVGS.phone + '</button>' +
                    (dialDigits ? '<button type="button" id="kp-del-btn" style="font-size:22px;color:rgb(var(--ios-gray));text-align:center;">⌫</button>' : '<div></div>') +
                '</div>';
        } else if (activeTab === 'recents') {
            if (!st.callHistory.length) {
                bodyHtml = '<div class="ios-empty-state"><div class="ios-empty-icon">' + Icons.APP_SVGS.phone + '</div><div class="ios-empty-title">No Recent Calls</div><div class="ios-empty-sub">Calls you place or receive appear here.</div></div>';
            } else {
                bodyHtml = '<div class="ios-group" style="margin-top:8px;">' +
                    st.callHistory.map(function (c) {
                        return (
                            '<button type="button" class="ios-row clickable" data-call-num="' + State.escapeHtml(c.number) + '" data-call-name="' + State.escapeHtml(c.name) + '">' +
                                '<div class="ios-row-content">' +
                                    '<div class="ios-row-title" style="' + (c.missed ? 'color:var(--red);' : '') + '">' + State.escapeHtml(c.name) + '</div>' +
                                    '<div class="ios-row-sub">' + (c.direction === 'outgoing' ? '↗ Outgoing' : c.missed ? '↙ Missed' : '↙ Incoming') + (c.duration ? ' · ' + global.SDPhoneUI.formatDuration(c.duration) : '') + '</div>' +
                                '</div>' +
                                '<span class="ios-row-value" style="font-size:12.5px;">' + State.escapeHtml(c.time) + '</span>' +
                            '</button>'
                        );
                    }).join('') +
                '</div>';
            }
        } else if (activeTab === 'contacts') {
            const q = searchQuery.trim().toLowerCase();
            const filtered = st.contacts
                .filter(function (c) {
                    return !q || c.name.toLowerCase().indexOf(q) !== -1 || c.number.indexOf(q) !== -1;
                })
                .sort(function (a, b) {
                    if (a.favorite !== b.favorite) return a.favorite ? -1 : 1;
                    return a.name.localeCompare(b.name);
                });

            bodyHtml =
                '<div style="padding:0 16px 10px;">' +
                    '<div class="ios-search-wrap" style="margin-top:0;">' +
                        Icons.UI.search +
                        '<input type="text" id="contacts-search" class="ios-search-input" placeholder="Search contacts..." value="' + State.escapeHtml(searchQuery) + '" />' +
                    '</div>' +
                '</div>' +
                '<div class="ios-group">' +
                    '<div class="ios-row">' +
                        '<div class="ios-avatar" style="background:linear-gradient(135deg,#0a84ff,#5e5ce6);">' + State.escapeHtml((st.player.name || 'ME').slice(0, 2).toUpperCase()) + '</div>' +
                        '<div class="ios-row-content">' +
                            '<div class="ios-row-title">' + State.escapeHtml(st.player.name) + '</div>' +
                            '<div class="ios-row-sub">My Card · ' + State.escapeHtml(State.formatPhoneNumber(st.player.phoneNumber)) + '</div>' +
                        '</div>' +
                    '</div>' +
                '</div>' +
                (filtered.length
                    ? '<div class="ios-group">' + filtered.map(function (c) {
                        const initials = c.name.split(' ').map(function (p) { return p[0]; }).join('').slice(0, 2).toUpperCase();
                        return (
                            '<button type="button" class="ios-row clickable" data-contact-id="' + State.escapeHtml(c.id) + '">' +
                                '<div class="ios-avatar" style="background:' + State.escapeHtml(c.color || '#0a84ff') + ';">' + State.escapeHtml(initials) + '</div>' +
                                '<div class="ios-row-content">' +
                                    '<div class="ios-row-title">' + State.escapeHtml(c.name) + (c.favorite ? ' <span style="color:#ff9f0a;font-size:13px;">★</span>' : '') + '</div>' +
                                    '<div class="ios-row-sub">' + State.escapeHtml(State.formatPhoneNumber(c.number)) + (c.note ? ' · ' + State.escapeHtml(c.note) : '') + '</div>' +
                                '</div>' +
                                '<span class="ios-chevron">' + Icons.UI.chevron + '</span>' +
                            '</button>'
                        );
                    }).join('') + '</div>'
                    : '<div class="ios-empty-state"><div class="ios-empty-title">No Contacts Found</div><div class="ios-empty-sub">Tap + to create a new contact.</div></div>');
        } else if (activeTab === 'voicemail') {
            bodyHtml = st.voicemails.length
                ? '<div class="ios-group" style="margin-top:8px;">' + st.voicemails.map(function (vm) {
                    return (
                        '<div class="ios-row" style="flex-direction:column;align-items:stretch;gap:6px;">' +
                            '<div style="display:flex;justify-content:space-between;align-items:center;">' +
                                '<span class="ios-row-title">' + State.escapeHtml(vm.name) + '</span>' +
                                '<span style="font-size:12px;color:rgb(var(--ios-gray));">' + State.escapeHtml(vm.time) + ' · ' + State.escapeHtml(vm.duration) + '</span>' +
                            '</div>' +
                            '<div style="font-size:13.5px;color:rgb(var(--ios-gray));line-height:1.4;">"' + State.escapeHtml(vm.transcript) + '"</div>' +
                            '<div style="display:flex;gap:8px;margin-top:4px;">' +
                                '<button type="button" class="ios-link-btn" style="font-size:13.5px;" data-call-num="' + State.escapeHtml(vm.number) + '" data-call-name="' + State.escapeHtml(vm.name) + '">Call Back</button>' +
                            '</div>' +
                        '</div>'
                    );
                }).join('') + '</div>'
                : '<div class="ios-empty-state"><div class="ios-empty-title">No Voicemails</div><div class="ios-empty-sub">Your voicemail inbox is empty.</div></div>';
        }

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title">' + (activeTab === 'keypad' ? '' : headerTitle) + '</div>' +
                    (activeTab === 'contacts'
                        ? '<button type="button" class="ios-icon-btn" id="contacts-add-btn" title="New Contact">' + Icons.UI.plus + '</button>'
                        : '<div style="width:34px;"></div>') +
                '</div>' +
                (activeTab !== 'keypad' ? '<h1 class="app-large-title">' + headerTitle + '</h1>' : '') +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;">' + bodyHtml + '</div>' +
            '<nav class="app-tabbar">' +
                renderTabBtn('recents', 'Recents', Icons.APP_SVGS.clock) +
                renderTabBtn('contacts', 'Contacts', '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"/><circle cx="12" cy="7" r="4"/></svg>') +
                renderTabBtn('keypad', 'Keypad', '<svg viewBox="0 0 24 24" fill="currentColor"><circle cx="6" cy="5" r="2"/><circle cx="12" cy="5" r="2"/><circle cx="18" cy="5" r="2"/><circle cx="6" cy="11" r="2"/><circle cx="12" cy="11" r="2"/><circle cx="18" cy="11" r="2"/><circle cx="6" cy="17" r="2"/><circle cx="12" cy="17" r="2"/><circle cx="18" cy="17" r="2"/></svg>') +
                renderTabBtn('voicemail', 'Voicemail', '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="6" cy="12" r="4"/><circle cx="18" cy="12" r="4"/><line x1="6" y1="16" x2="18" y2="16"/></svg>') +
            '</nav>';

        // Tab navigation
        root.querySelectorAll('[data-phone-tab]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                activeTab = btn.getAttribute('data-phone-tab');
                render(root, State.get());
            });
        });

        // Keypad interactions
        root.querySelectorAll('[data-kp]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const k = btn.getAttribute('data-kp');
                Sound.playDtmf(k);
                if (dialDigits.length < 15) {
                    dialDigits += k;
                    render(root, State.get());
                }
            });
        });
        const delBtn = root.querySelector('#kp-del-btn');
        if (delBtn) {
            delBtn.addEventListener('click', function () {
                dialDigits = dialDigits.slice(0, -1);
                render(root, State.get());
            });
        }
        const callBtn = root.querySelector('#kp-call-btn');
        if (callBtn) {
            callBtn.addEventListener('click', function () {
                if (!dialDigits) return;
                global.SDPhoneUI.startCall(dialDigits);
            });
        }
        const addFromKp = root.querySelector('#kp-add-contact');
        if (addFromKp) {
            addFromKp.addEventListener('click', function () {
                openContactForm(root, { number: dialDigits });
            });
        }

        // Recents / Voicemail quick call
        root.querySelectorAll('[data-call-num]').forEach(function (el) {
            el.addEventListener('click', function () {
                global.SDPhoneUI.startCall(el.getAttribute('data-call-num'), el.getAttribute('data-call-name'));
            });
        });

        // Contacts interactions
        const searchEl = root.querySelector('#contacts-search');
        if (searchEl) {
            searchEl.addEventListener('input', function () {
                searchQuery = searchEl.value;
                render(root, State.get());
                const ref = root.querySelector('#contacts-search');
                if (ref) { ref.focus(); ref.setSelectionRange(searchQuery.length, searchQuery.length); }
            });
        }
        const addBtn = root.querySelector('#contacts-add-btn');
        if (addBtn) {
            addBtn.addEventListener('click', function () { openContactForm(root, null); });
        }
        root.querySelectorAll('[data-contact-id]').forEach(function (el) {
            el.addEventListener('click', function () {
                const cid = el.getAttribute('data-contact-id');
                const contact = State.get().contacts.find(function (c) { return c.id === cid; });
                if (contact) openContactDetail(root, contact);
            });
        });
    }

    function renderTabBtn(id, label, svg) {
        return '<button type="button" class="app-tab-btn ' + (activeTab === id ? 'active' : '') + '" data-phone-tab="' + id + '">' + svg + '<span>' + label + '</span></button>';
    }

    function openContactDetail(root, contact) {
        const initials = contact.name.split(' ').map(function (p) { return p[0]; }).join('').slice(0, 2).toUpperCase();
        global.SDPhoneUI.openSheet('Contact Details',
            '<div style="text-align:center;margin-bottom:16px;">' +
                '<div class="ios-avatar" style="width:74px;height:74px;font-size:26px;margin:0 auto 10px;background:' + State.escapeHtml(contact.color || '#0a84ff') + ';">' + State.escapeHtml(initials) + '</div>' +
                '<div style="font-size:22px;font-weight:700;">' + State.escapeHtml(contact.name) + '</div>' +
                '<div style="font-size:14px;color:rgb(var(--ios-gray));margin-top:3px;">' + State.escapeHtml(State.formatPhoneNumber(contact.number)) + '</div>' +
                (contact.note ? '<div style="font-size:13px;color:rgb(var(--ios-gray));margin-top:4px;">' + State.escapeHtml(contact.note) + '</div>' : '') +
            '</div>' +
            '<div style="display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px;">' +
                '<button type="button" class="ios-btn success" id="cd-call">Call</button>' +
                '<button type="button" class="ios-btn primary" id="cd-msg">Message</button>' +
            '</div>' +
            '<div style="display:grid;grid-template-columns:1fr 1fr;gap:10px;">' +
                '<button type="button" class="ios-btn secondary" id="cd-edit">Edit</button>' +
                '<button type="button" class="ios-btn danger" id="cd-del">Delete</button>' +
            '</div>',
            function (body) {
                body.querySelector('#cd-call').addEventListener('click', function () {
                    global.SDPhoneUI.closeModal();
                    global.SDPhoneUI.startCall(contact.number, contact.name);
                });
                body.querySelector('#cd-msg').addEventListener('click', function () {
                    global.SDPhoneUI.closeModal();
                    Router.openApp('messages', { openNumber: contact.number, openName: contact.name });
                });
                body.querySelector('#cd-edit').addEventListener('click', function () {
                    openContactForm(root, contact);
                });
                body.querySelector('#cd-del').addEventListener('click', function () {
                    Bridge.request('phone:contactDelete', { id: contact.id }).then(function () {
                        const list = State.get().contacts.filter(function (c) { return c.id !== contact.id; });
                        global.SDPhoneUI.closeModal();
                        State.set({ contacts: list }, 'contacts');
                    });
                });
            }
        );
    }

    function openContactForm(root, existing) {
        const isEdit = Boolean(existing && existing.id);
        global.SDPhoneUI.openSheet(isEdit ? 'Edit Contact' : 'New Contact',
            '<div id="cf-err" class="ios-error-banner hidden"></div>' +
            '<div class="ios-field"><label>Full Name</label><input type="text" id="cf-name" class="ios-input" placeholder="e.g. DeShawn Reed" value="' + State.escapeHtml(existing ? (existing.name || '') : '') + '" /></div>' +
            '<div class="ios-field"><label>Phone Number</label><input type="text" id="cf-num" class="ios-input" placeholder="5550194821" value="' + State.escapeHtml(existing ? (existing.number || '') : '') + '" /></div>' +
            '<div class="ios-field"><label>Note / Occupation</label><input type="text" id="cf-note" class="ios-input" placeholder="Optional note..." value="' + State.escapeHtml(existing ? (existing.note || '') : '') + '" /></div>' +
            '<div style="display:flex;align-items:center;justify-content:space-between;margin:14px 0 18px;">' +
                '<span style="font-size:15px;font-weight:500;">Favorite Contact</span>' +
                '<button type="button" id="cf-fav" class="ios-switch ' + (existing && existing.favorite ? 'on' : '') + '"></button>' +
            '</div>' +
            '<button type="button" class="ios-btn primary" id="cf-save">Save Contact</button>',
            function (body) {
                let fav = Boolean(existing && existing.favorite);
                const favBtn = body.querySelector('#cf-fav');
                favBtn.addEventListener('click', function () {
                    fav = !fav;
                    favBtn.classList.toggle('on', fav);
                });
                body.querySelector('#cf-save').addEventListener('click', function () {
                    const errEl = body.querySelector('#cf-err');
                    const payload = {
                        id: isEdit ? existing.id : null,
                        name: body.querySelector('#cf-name').value,
                        number: body.querySelector('#cf-num').value,
                        note: body.querySelector('#cf-note').value,
                        favorite: fav
                    };
                    Bridge.request('phone:contactSave', payload).then(function (res) {
                        if (!res || res.ok === false) {
                            errEl.textContent = (res && res.error) || 'Validation error.';
                            errEl.classList.remove('hidden');
                            return;
                        }
                        const cur = State.get().contacts.slice();
                        const idx = cur.findIndex(function (c) { return c.id === res.contact.id; });
                        if (idx >= 0) cur[idx] = res.contact;
                        else cur.push(res.contact);
                        global.SDPhoneUI.closeModal();
                        State.set({ contacts: cur }, 'contacts');
                    });
                });
            }
        );
    }

    Router.registerApp({ id: 'phone', render: render });
})(window);
