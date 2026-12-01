/**
 * Notes Application
 * Full CRUD with search, pin to top, editor view, and empty state.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let editingNoteId = null; // null = list, 'new' = new note, or note.id
    let searchQuery = '';

    function render(root, st) {
        if (editingNoteId) {
            renderEditor(root, st);
            return;
        }

        const q = searchQuery.trim().toLowerCase();
        const notes = (st.notes || [])
            .filter(function (n) {
                return !q || n.title.toLowerCase().indexOf(q) !== -1 || n.body.toLowerCase().indexOf(q) !== -1;
            })
            .sort(function (a, b) { return (b.pinned ? 1 : 0) - (a.pinned ? 1 : 0); });

        const listHtml = notes.length
            ? '<div class="ios-group" style="margin-top:8px;">' + notes.map(function (n) {
                const preview = (n.body || '').replace(/\n/g, ' ').slice(0, 68);
                return (
                    '<button type="button" class="ios-row clickable" data-note-id="' + State.escapeHtml(n.id) + '">' +
                        '<div class="ios-row-content">' +
                            '<div class="ios-row-title">' + (n.pinned ? '<span style="color:#ff9f0a;">★ </span>' : '') + State.escapeHtml(n.title) + '</div>' +
                            '<div class="ios-row-sub">' + State.escapeHtml(n.updatedAt) + ' · ' + State.escapeHtml(preview || 'Empty note') + '</div>' +
                        '</div>' +
                        '<span class="ios-chevron">' + Icons.UI.chevron + '</span>' +
                    '</button>'
                );
            }).join('') + '</div>'
            : '<div class="ios-empty-state"><div class="ios-empty-icon">' + Icons.APP_SVGS.notes + '</div><div class="ios-empty-title">No Notes Yet</div><div class="ios-empty-sub">Tap + to jot down radio frequencies, plates, or reminders.</div></div>';

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title"></div>' +
                    '<button type="button" class="ios-icon-btn" id="notes-add-btn" style="color:#ff9f0a;" title="New Note">' + Icons.UI.plus + '</button>' +
                '</div>' +
                '<h1 class="app-large-title">Notes</h1>' +
                '<div class="ios-search-wrap">' +
                    Icons.UI.search +
                    '<input type="text" id="notes-search" class="ios-search-input" placeholder="Search notes..." value="' + State.escapeHtml(searchQuery) + '" />' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' + listHtml + '</div>';

        const sEl = root.querySelector('#notes-search');
        sEl.addEventListener('input', function () {
            searchQuery = sEl.value;
            render(root, State.get());
            const ref = root.querySelector('#notes-search');
            if (ref) { ref.focus(); ref.setSelectionRange(searchQuery.length, searchQuery.length); }
        });

        root.querySelector('#notes-add-btn').addEventListener('click', function () {
            editingNoteId = 'new';
            render(root, State.get());
        });

        root.querySelectorAll('[data-note-id]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                editingNoteId = btn.getAttribute('data-note-id');
                render(root, State.get());
            });
        });
    }

    function renderEditor(root, st) {
        const note = editingNoteId === 'new'
            ? { id: null, title: '', body: '', pinned: false }
            : (st.notes || []).find(function (n) { return n.id === editingNoteId; }) || { id: null, title: '', body: '', pinned: false };

        let pinned = Boolean(note.pinned);

        root.innerHTML =
            '<div class="app-header translucent">' +
                '<div class="app-topbar">' +
                    '<button type="button" class="ios-link-btn" style="color:#ff9f0a;" id="ne-back">' + Icons.UI.back + '<span>Notes</span></button>' +
                    '<div style="display:flex;gap:8px;align-items:center;">' +
                        '<button type="button" class="ios-icon-btn" id="ne-pin" style="color:' + (pinned ? '#ff9f0a' : 'rgb(var(--ios-gray))') + ';" title="Pin Note">' + Icons.UI.star + '</button>' +
                        (note.id ? '<button type="button" class="ios-icon-btn" id="ne-del" style="color:var(--red);" title="Delete">' + Icons.UI.trash + '</button>' : '') +
                        '<button type="button" class="ios-link-btn bold" style="color:#ff9f0a;" id="ne-save">Done</button>' +
                    '</div>' +
                '</div>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding:16px 18px 34px;display:flex;flex-direction:column;gap:12px;">' +
                '<input type="text" id="ne-title" class="ios-input" style="font-size:21px;font-weight:700;background:transparent;border:none;padding:4px 0;" placeholder="Note Title" value="' + State.escapeHtml(note.title) + '" />' +
                '<textarea id="ne-body" class="ios-textarea" style="flex:1;min-height:420px;background:transparent;border:none;padding:0;font-size:15.5px;line-height:1.55;" placeholder="Start typing...">' + State.escapeHtml(note.body) + '</textarea>' +
            '</div>';

        const pinBtn = root.querySelector('#ne-pin');
        pinBtn.addEventListener('click', function () {
            pinned = !pinned;
            pinBtn.style.color = pinned ? '#ff9f0a' : 'rgb(var(--ios-gray))';
        });

        function saveAndReturn() {
            const title = root.querySelector('#ne-title').value.trim();
            const body = root.querySelector('#ne-body').value;
            if (!title && !body.trim()) {
                editingNoteId = null;
                render(root, State.get());
                return;
            }
            Sound.playTap();
            Bridge.request('phone:noteSave', { id: note.id, title: title || 'Untitled Note', body: body, pinned: pinned }).then(function (res) {
                editingNoteId = null;
                if (res && res.ok && res.note) {
                    const list = State.get().notes.slice();
                    const idx = list.findIndex(function (x) { return x.id === res.note.id; });
                    if (idx >= 0) list[idx] = res.note;
                    else list.unshift(res.note);
                    State.set({ notes: list }, 'notes');
                } else {
                    render(root, State.get());
                }
            });
        }

        root.querySelector('#ne-back').addEventListener('click', saveAndReturn);
        root.querySelector('#ne-save').addEventListener('click', saveAndReturn);

        const delBtn = root.querySelector('#ne-del');
        if (delBtn) {
            delBtn.addEventListener('click', function () {
                Bridge.request('phone:noteDelete', { id: note.id }).then(function () {
                    const list = State.get().notes.filter(function (x) { return x.id !== note.id; });
                    editingNoteId = null;
                    State.set({ notes: list }, 'notes');
                });
            });
        }
    }

    Router.registerApp({ id: 'notes', render: render });
})(window);
