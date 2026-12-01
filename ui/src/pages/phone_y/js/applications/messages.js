/**
 * Messages Application (iMessage / SMS)
 * Features: Thread list with unread counts & search, Chat thread, Send text,
 * Share live GPS Location Card, Send Bank Money Card, New thread, Delete thread.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let activeNumber = null;
    let searchQuery = '';
    let sending = false;

    function render(root, st, params) {
        if (params && params.openNumber) {
            activeNumber = params.openNumber;
            const exists = st.messages.find(function (t) { return t.number === activeNumber; });
            if (!exists) {
                const list = [{ number: activeNumber, name: params.openName || activeNumber, unread: 0, items: [] }].concat(st.messages);
                State.set({ messages: list }, 'messages-quiet');
                st = State.get();
            }
            params.openNumber = null;
        }

        if (activeNumber) {
            renderThreadView(root, st);
        } else {
            renderInboxView(root, st);
        }
    }

    function renderInboxView(root, st) {
        const q = searchQuery.trim().toLowerCase();
        const threads = st.messages.filter(function (t) {
            const last = t.items[t.items.length - 1];
            return !q ||
                (t.name || '').toLowerCase().indexOf(q) !== -1 ||
                t.number.indexOf(q) !== -1 ||
                (last && (last.text || '').toLowerCase().indexOf(q) !== -1);
        });

        const listHtml = threads.length
            ? '<div class="ios-group" style="margin-top:8px;">' + threads.map(function (t) {
                const last = t.items[t.items.length - 1];
                const initials = (t.name || '#').split(' ').map(function (p) { return p[0]; }).join('').slice(0, 2).toUpperCase();
                return (
                    '<button type="button" class="ios-row clickable" data-open-thread="' + State.escapeHtml(t.number) + '">' +
                        '<div class="ios-avatar" style="background:linear-gradient(135deg,#34c759,#0a84ff);">' + State.escapeHtml(initials) + '</div>' +
                        '<div class="ios-row-content">' +
                            '<div style="display:flex;justify-content:space-between;align-items:center;gap:8px;">' +
                                '<span class="ios-row-title">' + State.escapeHtml(t.name || State.formatPhoneNumber(t.number)) + '</span>' +
                                '<span style="font-size:12px;color:rgb(var(--ios-gray));">' + State.escapeHtml(last ? last.time : '') + '</span>' +
                            '</div>' +
                            '<div class="ios-row-sub">' + State.escapeHtml(last ? (last.fromMe ? 'You: ' : '') + last.text : 'No messages yet') + '</div>' +
                        '</div>' +
                        (t.unread > 0 ? '<span class="ios-badge">' + t.unread + '</span>' : '<span class="ios-chevron">' + Icons.UI.chevron + '</span>') +
                    '</button>'
                );
            }).join('') + '</div>'
            : '<div class="ios-empty-state"><div class="ios-empty-icon">' + Icons.APP_SVGS.messages + '</div><div class="ios-empty-title">No Conversations</div><div class="ios-empty-sub">Tap + in the top right to start a new SMS thread.</div></div>';

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title"></div>' +
                    '<button type="button" class="ios-icon-btn" id="msg-new-btn" title="New Message">' + Icons.UI.plus + '</button>' +
                '</div>' +
                '<h1 class="app-large-title">Messages</h1>' +
                '<div class="ios-search-wrap">' +
                    Icons.UI.search +
                    '<input type="text" id="msg-search" class="ios-search-input" placeholder="Search messages..." value="' + State.escapeHtml(searchQuery) + '" />' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' + listHtml + '</div>';

        const searchEl = root.querySelector('#msg-search');
        searchEl.addEventListener('input', function () {
            searchQuery = searchEl.value;
            renderInboxView(root, State.get());
            const ref = root.querySelector('#msg-search');
            if (ref) { ref.focus(); ref.setSelectionRange(searchQuery.length, searchQuery.length); }
        });

        root.querySelector('#msg-new-btn').addEventListener('click', function () {
            openComposeSheet(root);
        });

        root.querySelectorAll('[data-open-thread]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const num = btn.getAttribute('data-open-thread');
                activeNumber = num;
                // Mark thread read
                const updated = State.get().messages.map(function (t) {
                    return t.number === num ? Object.assign({}, t, { unread: 0 }) : t;
                });
                State.set({ messages: updated }, 'messages');
            });
        });
    }

    function renderThreadView(root, st) {
        const thread = st.messages.find(function (t) { return t.number === activeNumber; });
        if (!thread) {
            activeNumber = null;
            renderInboxView(root, st);
            return;
        }

        const bubblesHtml = thread.items.length
            ? thread.items.map(function (m) {
                let inner = '';
                if (m.type === 'location' && m.meta) {
                    inner =
                        '<div class="chat-meta-card">' +
                            '<div style="display:flex;align-items:center;gap:7px;font-weight:700;font-size:14px;color:rgb(var(--ios-blue));">' + Icons.UI.pin + '<span>Shared Location</span></div>' +
                            '<div style="font-size:13.5px;font-weight:600;">' + State.escapeHtml(m.meta.label || m.text) + '</div>' +
                            '<div style="font-size:11.5px;color:rgb(var(--ios-gray));">X: ' + Math.round(m.meta.x) + ' · Y: ' + Math.round(m.meta.y) + '</div>' +
                            '<button type="button" class="ios-btn primary" style="height:34px;font-size:13px;margin-top:4px;" data-gps-x="' + m.meta.x + '" data-gps-y="' + m.meta.y + '" data-gps-label="' + State.escapeHtml(m.meta.label || m.text) + '">Set GPS Waypoint</button>' +
                        '</div>';
                } else if (m.type === 'money' && m.meta) {
                    inner =
                        '<div class="chat-meta-card money">' +
                            '<div style="font-size:11.5px;opacity:0.8;font-weight:700;text-transform:uppercase;">Maze Bank Transfer</div>' +
                            '<div style="font-size:24px;font-weight:800;">' + State.formatMoney(m.meta.amount) + '</div>' +
                            '<div style="font-size:12.5px;opacity:0.86;">' + State.escapeHtml(m.text) + '</div>' +
                        '</div>';
                } else {
                    inner = '<div class="chat-bubble">' + State.escapeHtml(m.text) + '</div>';
                }

                return (
                    '<div class="chat-bubble-wrap ' + (m.fromMe ? 'me' : 'them') + '">' +
                        inner +
                        '<div class="chat-time">' + State.escapeHtml(m.time) + '</div>' +
                    '</div>'
                );
            }).join('')
            : '<div class="ios-empty-state"><div class="ios-empty-sub">Start messaging ' + State.escapeHtml(thread.name) + ' below.</div></div>';

        root.innerHTML =
            '<div class="app-header translucent">' +
                '<div class="app-topbar">' +
                    '<button type="button" class="ios-link-btn" id="msg-back">' + Icons.UI.back + '<span>Back</span></button>' +
                    '<div style="text-align:center;flex:1;min-width:0;">' +
                        '<div style="font-size:16px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;">' + State.escapeHtml(thread.name) + '</div>' +
                        '<div style="font-size:11.5px;color:rgb(var(--ios-gray));">' + State.escapeHtml(State.formatPhoneNumber(thread.number)) + '</div>' +
                    '</div>' +
                    '<div style="display:flex;gap:6px;">' +
                        '<button type="button" class="ios-icon-btn" id="msg-call-btn" title="Call">' + Icons.APP_SVGS.phone + '</button>' +
                        '<button type="button" class="ios-icon-btn" id="msg-del-btn" style="color:var(--red);" title="Delete Thread">' + Icons.UI.trash + '</button>' +
                    '</div>' +
                '</div>' +
            '</div>' +
            '<div class="chat-messages ios-scroll" id="chat-scroll-area">' + bubblesHtml + '</div>' +
            '<div class="chat-composer">' +
                '<button type="button" class="ios-icon-btn" id="msg-attach-gps" title="Share My GPS Location">' + Icons.UI.pin + '</button>' +
                '<input type="text" id="msg-input" class="chat-input" placeholder="iMessage" autocomplete="off" />' +
                '<button type="button" class="chat-send-btn" id="msg-send-btn" ' + (sending ? 'disabled' : '') + '>' + Icons.UI.send + '</button>' +
            '</div>';

        const scrollArea = root.querySelector('#chat-scroll-area');
        scrollArea.scrollTop = scrollArea.scrollHeight;

        root.querySelector('#msg-back').addEventListener('click', function () {
            activeNumber = null;
            renderInboxView(root, State.get());
        });

        root.querySelector('#msg-call-btn').addEventListener('click', function () {
            global.SDPhoneUI.startCall(thread.number, thread.name);
        });

        root.querySelector('#msg-del-btn').addEventListener('click', function () {
            global.SDPhoneUI.openAlert('Delete Conversation?', 'This will permanently remove all messages with ' + thread.name + '.', [
                { label: 'Cancel' },
                {
                    label: 'Delete',
                    danger: true,
                    onClick: function () {
                        Bridge.request('phone:messageDeleteThread', { number: thread.number }).then(function () {
                            const updated = State.get().messages.filter(function (t) { return t.number !== thread.number; });
                            activeNumber = null;
                            State.set({ messages: updated }, 'messages');
                        });
                    }
                }
            ]);
        });

        // Set GPS waypoint from location card
        root.querySelectorAll('[data-gps-x]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const wp = {
                    x: Number(btn.getAttribute('data-gps-x')),
                    y: Number(btn.getAttribute('data-gps-y')),
                    label: btn.getAttribute('data-gps-label')
                };
                Bridge.emit('phone:setWaypoint', wp);
                State.set({ maps: Object.assign({}, State.get().maps, { activeWaypoint: wp }) }, 'maps');
                global.SDPhoneUI.pushNotification({ app: 'maps', title: 'GPS Waypoint Set', message: 'Route plotted to ' + wp.label + '.' });
            });
        });

        function sendMsg(type, text, meta) {
            if (sending) return;
            const curSt = State.get();
            if (curSt.settings.airplane) {
                global.SDPhoneUI.openAlert('Airplane Mode', 'Turn off Airplane Mode to send messages.');
                return;
            }
            if (!text || !text.trim()) return;
            sending = true;
            Sound.playTap();
            Bridge.request('phone:messageSend', {
                number: thread.number,
                name: thread.name,
                type: type,
                text: text.trim(),
                meta: meta || null
            }).then(function (res) {
                sending = false;
                if (!res || res.ok === false) {
                    global.SDPhoneUI.openAlert('Message Failed', (res && res.error) || 'Could not send message.');
                    return;
                }
                const list = State.get().messages.map(function (t) {
                    if (t.number !== thread.number) return t;
                    return Object.assign({}, t, { items: t.items.concat([res.message]) });
                });
                State.set({ messages: list }, 'messages');
            }).catch(function () {
                sending = false;
            });
        }

        const inputEl = root.querySelector('#msg-input');
        root.querySelector('#msg-send-btn').addEventListener('click', function () {
            sendMsg('text', inputEl.value);
        });
        inputEl.addEventListener('keydown', function (e) {
            if (e.key === 'Enter') sendMsg('text', inputEl.value);
        });

        root.querySelector('#msg-attach-gps').addEventListener('click', function () {
            const coords = State.get().player.coords || { x: 1481, y: -1742, zone: 'Los Santos' };
            sendMsg('location', coords.zone || 'Current Location', { x: coords.x, y: coords.y, label: coords.zone || 'My Location' });
        });
    }

    function openComposeSheet(root) {
        const contacts = State.get().contacts;
        global.SDPhoneUI.openSheet('New Message',
            '<div id="nc-err" class="ios-error-banner hidden"></div>' +
            '<div class="ios-field"><label>Nomor HP Tujuan</label><input type="text" id="nc-num" class="ios-input" placeholder="555-1001" /></div>' +
            (contacts.length
                ? '<div class="ios-field"><label>Or Pick Contact</label><select id="nc-pick" class="ios-select"><option value="">-- Select Contact --</option>' +
                  contacts.map(function (c) { return '<option value="' + State.escapeHtml(c.number) + '" data-cname="' + State.escapeHtml(c.name) + '">' + State.escapeHtml(c.name) + ' (' + State.escapeHtml(State.formatPhoneNumber(c.number)) + ')</option>'; }).join('') +
                  '</select></div>'
                : '') +
            '<div class="ios-field"><label>Message</label><textarea id="nc-body" class="ios-textarea" placeholder="Write your SMS..."></textarea></div>' +
            '<button type="button" class="ios-btn primary" id="nc-send">Send Message</button>',
            function (body) {
                const numEl = body.querySelector('#nc-num');
                const pickEl = body.querySelector('#nc-pick');
                if (pickEl) {
                    pickEl.addEventListener('change', function () {
                        if (pickEl.value) numEl.value = pickEl.value;
                    });
                }
                body.querySelector('#nc-send').addEventListener('click', function () {
                    const num = numEl.value.trim().replace(/[^0-9\-]/g, '');
                    const txt = body.querySelector('#nc-body').value.trim();
                    const errEl = body.querySelector('#nc-err');
                    if (num.length < 4 || !txt) {
                        errEl.textContent = 'Masukkan nomor HP (mis. 555-1001) dan isi pesan.';
                        errEl.classList.remove('hidden');
                        return;
                    }
                    Bridge.request('phone:messageSend', { number: num, text: txt, type: 'text' }).then(function (res) {
                        if (!res || res.ok === false) {
                            errEl.textContent = (res && res.error) || 'Gagal mengirim pesan.';
                            errEl.classList.remove('hidden');
                            return;
                        }
                        const threadObj = res.thread || {
                            number: num,
                            name: num,
                            unread: 0,
                            items: [res.message || { id: 'm-' + Date.now(), fromMe: true, text: txt, time: 'Baru saja' }]
                        };
                        const cur = State.get().messages.slice();
                        const idx = cur.findIndex(function (t) { return t.number === threadObj.number; });
                        if (idx >= 0) cur[idx] = threadObj;
                        else cur.unshift(threadObj);
                        activeNumber = threadObj.number;
                        global.SDPhoneUI.closeModal();
                        State.set({ messages: cur }, 'messages');
                    });
                });
            }
        );
    }

    Router.registerApp({ id: 'messages', render: render });
})(window);
