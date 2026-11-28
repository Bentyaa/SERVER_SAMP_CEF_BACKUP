/**
 * Banking / Wallet Application (Maze Bank & Fleeca)
 * Features: Multi-card carousel, privacy balance mask, Copy IBAN, Transfer Money,
 * Pay Invoices, Categorized Transaction History with filter & search.
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    let activeTab = 'home';
    let selectedAccountIdx = 0;
    let txFilter = 'all';

    function render(root, st) {
        const banking = st.banking || { cash: 0, accounts: [], transactions: [], invoices: [] };
        const accounts = banking.accounts || [];
        const hidden = Boolean(st.settings.hideBalances);
        const mask = function (val) { return hidden ? '••••••' : State.formatMoney(val); };

        let contentHtml = '';

        if (activeTab === 'home') {
            const cardsHtml = accounts.map(function (acc, idx) {
                return (
                    '<div class="bank-card style-' + State.escapeHtml(acc.style || 'titanium') + '" data-card-idx="' + idx + '">' +
                        '<div style="display:flex;justify-content:space-between;align-items:center;">' +
                            '<span style="font-size:14px;font-weight:700;opacity:0.9;">' + State.escapeHtml(acc.label) + '</span>' +
                            '<div class="bank-card-chip"></div>' +
                        '</div>' +
                        '<div>' +
                            '<div style="font-size:11.5px;opacity:0.65;text-transform:uppercase;letter-spacing:0.06em;">Available Balance</div>' +
                            '<div class="bank-card-bal tabular-nums">' + mask(acc.balance) + '</div>' +
                        '</div>' +
                        '<div style="display:flex;justify-content:space-between;align-items:flex-end;font-size:12px;opacity:0.82;">' +
                            '<span>' + State.escapeHtml(acc.holder) + '</span>' +
                            '<span class="tabular-nums">•••• ' + State.escapeHtml(acc.last4) + '</span>' +
                        '</div>' +
                    '</div>'
                );
            }).join('');

            const activeAcc = accounts[selectedAccountIdx] || accounts[0] || { iban: 'N/A', balance: 0, label: 'Account' };
            const txs = (banking.transactions || []).filter(function (tx) {
                if (txFilter === 'in') return tx.amount > 0;
                if (txFilter === 'out') return tx.amount < 0;
                return true;
            });

            contentHtml =
                '<div class="bank-cards-strip">' + cardsHtml + '</div>' +
                '<div class="bank-actions-row">' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-transfer">' +
                        '<div class="icon-dot">' + Icons.UI.send + '</div><span>Transfer</span>' +
                    '</button>' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-iban">' +
                        '<div class="icon-dot">' + Icons.UI.copy + '</div><span>Copy IBAN</span>' +
                    '</button>' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-privacy">' +
                        '<div class="icon-dot">' + Icons.UI.eye + '</div><span>' + (hidden ? 'Show' : 'Hide') + '</span>' +
                    '</button>' +
                '</div>' +
                '<div class="ios-group">' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Active IBAN</div><div class="ios-row-sub">' + State.escapeHtml(activeAcc.label) + '</div></div>' +
                        '<span class="ios-row-value tabular-nums" style="font-weight:600;color:rgb(var(--label));">' + State.escapeHtml(activeAcc.iban) + '</span>' +
                    '</div>' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Cash on Hand</div><div class="ios-row-sub">In-game pocket cash</div></div>' +
                        '<span class="ios-row-value tabular-nums" style="font-weight:700;color:var(--green);">' + mask(banking.cash || 0) + '</span>' +
                    '</div>' +
                '</div>' +
                '<div style="padding:4px 16px 10px;display:flex;align-items:center;justify-content:space-between;">' +
                    '<span style="font-size:15px;font-weight:700;">Transactions</span>' +
                    '<div class="ios-segmented" style="width:186px;">' +
                        '<button type="button" data-txf="all" class="' + (txFilter === 'all' ? 'active' : '') + '">All</button>' +
                        '<button type="button" data-txf="in" class="' + (txFilter === 'in' ? 'active' : '') + '">In</button>' +
                        '<button type="button" data-txf="out" class="' + (txFilter === 'out' ? 'active' : '') + '">Out</button>' +
                    '</div>' +
                '</div>' +
                (txs.length
                    ? '<div class="ios-group">' + txs.map(function (tx) {
                        const pos = tx.amount >= 0;
                        return (
                            '<div class="ios-row">' +
                                '<div class="ios-row-content">' +
                                    '<div class="ios-row-title">' + State.escapeHtml(tx.title) + '</div>' +
                                    '<div class="ios-row-sub">' + State.escapeHtml(tx.date) + '</div>' +
                                '</div>' +
                                '<span class="tabular-nums" style="font-weight:700;font-size:15px;color:' + (pos ? 'var(--green)' : 'rgb(var(--label))') + ';">' + (pos ? '+' : '') + mask(tx.amount) + '</span>' +
                            '</div>'
                        );
                    }).join('') + '</div>'
                    : '<div class="ios-empty-state"><div class="ios-empty-title">No Transactions</div><div class="ios-empty-sub">No activity matches this filter.</div></div>');
        } else {
            const invoices = banking.invoices || [];
            contentHtml = invoices.length
                ? '<div class="ios-group" style="margin-top:8px;">' + invoices.map(function (inv) {
                    return (
                        '<div class="ios-row" style="flex-direction:column;align-items:stretch;gap:8px;">' +
                            '<div style="display:flex;justify-content:space-between;align-items:flex-start;">' +
                                '<div>' +
                                    '<div class="ios-row-title">' + State.escapeHtml(inv.sender) + '</div>' +
                                    '<div class="ios-row-sub">' + State.escapeHtml(inv.reason) + ' · ' + State.escapeHtml(inv.due) + '</div>' +
                                '</div>' +
                                '<span class="tabular-nums" style="font-size:16px;font-weight:700;">' + State.formatMoney(inv.amount) + '</span>' +
                            '</div>' +
                            (inv.paid
                                ? '<div style="font-size:12.5px;font-weight:700;color:var(--green);">✓ Paid</div>'
                                : '<button type="button" class="ios-btn primary" style="height:38px;font-size:14px;" data-pay-inv="' + State.escapeHtml(inv.id) + '">Pay Now</button>') +
                        '</div>'
                    );
                }).join('') + '</div>'
                : '<div class="ios-empty-state"><div class="ios-empty-title">No Invoices</div><div class="ios-empty-sub">You have no pending bills or citations.</div></div>';
        }

        const unpaidCount = (banking.invoices || []).filter(function (i) { return !i.paid; }).length;

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title"></div>' +
                    '<div style="width:34px;"></div>' +
                '</div>' +
                '<h1 class="app-large-title">' + (activeTab === 'home' ? 'Wallet' : 'Invoices') + '</h1>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:18px;">' + contentHtml + '</div>' +
            '<nav class="app-tabbar">' +
                '<button type="button" class="app-tab-btn ' + (activeTab === 'home' ? 'active' : '') + '" data-bank-tab="home">' + Icons.APP_SVGS.bank + '<span>Home</span></button>' +
                '<button type="button" class="app-tab-btn ' + (activeTab === 'invoices' ? 'active' : '') + '" data-bank-tab="invoices">' + Icons.UI.dollar + '<span>Invoices' + (unpaidCount ? ' (' + unpaidCount + ')' : '') + '</span></button>' +
            '</nav>';

        root.querySelectorAll('[data-bank-tab]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                activeTab = btn.getAttribute('data-bank-tab');
                render(root, State.get());
            });
        });

        root.querySelectorAll('[data-card-idx]').forEach(function (card) {
            card.addEventListener('click', function () {
                selectedAccountIdx = Number(card.getAttribute('data-card-idx'));
                render(root, State.get());
            });
        });

        root.querySelectorAll('[data-txf]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                txFilter = btn.getAttribute('data-txf');
                render(root, State.get());
            });
        });

        const btnTr = root.querySelector('#bank-btn-transfer');
        if (btnTr) btnTr.addEventListener('click', function () { openTransferSheet(root); });

        const btnIban = root.querySelector('#bank-btn-iban');
        if (btnIban) {
            btnIban.addEventListener('click', function () {
                const acc = accounts[selectedAccountIdx] || accounts[0];
                if (acc && navigator.clipboard && navigator.clipboard.writeText) {
                    navigator.clipboard.writeText(acc.iban).catch(function () {});
                }
                Sound.playTap();
                global.SDPhoneUI.pushNotification({ app: 'bank', title: 'IBAN Copied', message: (acc ? acc.iban : '') + ' copied to clipboard.' }, false);
            });
        }

        const btnPriv = root.querySelector('#bank-btn-privacy');
        if (btnPriv) {
            btnPriv.addEventListener('click', function () {
                State.updateSettings({ hideBalances: !st.settings.hideBalances });
            });
        }

        root.querySelectorAll('[data-pay-inv]').forEach(function (btn) {
            btn.addEventListener('click', function () {
                const invId = btn.getAttribute('data-pay-inv');
                btn.disabled = true;
                btn.textContent = 'Processing...';
                Bridge.request('phone:bankPayInvoice', { invoiceId: invId }).then(function (res) {
                    if (!res || res.ok === false) {
                        global.SDPhoneUI.openAlert('Payment Failed', (res && res.error) || 'Insufficient funds.');
                        render(root, State.get());
                        return;
                    }
                    Sound.playNotification();
                    State.set({ banking: res.banking }, 'banking');
                });
            });
        });
    }

    function openTransferSheet(root) {
        const accounts = State.get().banking.accounts || [];
        const activeAcc = accounts[selectedAccountIdx] || accounts[0];
        global.SDPhoneUI.openSheet('Bank Transfer',
            '<div id="bt-err" class="ios-error-banner hidden"></div>' +
            '<div class="ios-field"><label>From Account</label>' +
                '<select id="bt-acc" class="ios-select">' +
                    accounts.map(function (a) {
                        return '<option value="' + State.escapeHtml(a.id) + '" ' + (activeAcc && a.id === activeAcc.id ? 'selected' : '') + '>' + State.escapeHtml(a.label) + ' (' + State.formatMoney(a.balance) + ')</option>';
                    }).join('') +
                '</select>' +
            '</div>' +
            '<div class="ios-field"><label>Recipient IBAN / Player ID</label><input type="text" id="bt-target" class="ios-input" placeholder="LS-4029-8841 or Player ID" /></div>' +
            '<div class="ios-field"><label>Amount ($)</label><input type="number" id="bt-amt" class="ios-input" placeholder="500" min="1" /></div>' +
            '<div class="ios-field"><label>Note</label><input type="text" id="bt-note" class="ios-input" placeholder="Car parts, rent, etc." /></div>' +
            '<button type="button" class="ios-btn success" id="bt-submit">Send Money</button>',
            function (body) {
                const submitBtn = body.querySelector('#bt-submit');
                submitBtn.addEventListener('click', function () {
                    const errEl = body.querySelector('#bt-err');
                    submitBtn.disabled = true;
                    submitBtn.textContent = 'Transferring...';
                    Bridge.request('phone:bankTransfer', {
                        accountId: body.querySelector('#bt-acc').value,
                        targetAccount: body.querySelector('#bt-target').value,
                        amount: Number(body.querySelector('#bt-amt').value),
                        note: body.querySelector('#bt-note').value
                    }).then(function (res) {
                        if (!res || res.ok === false) {
                            submitBtn.disabled = false;
                            submitBtn.textContent = 'Send Money';
                            errEl.textContent = (res && res.error) || 'Transfer failed.';
                            errEl.classList.remove('hidden');
                            return;
                        }
                        global.SDPhoneUI.closeModal();
                        State.set({ banking: res.banking }, 'banking');
                        global.SDPhoneUI.pushNotification({ app: 'bank', title: 'Transfer Sent', message: res.transaction.title + ' (' + State.formatMoney(Math.abs(res.transaction.amount)) + ')' });
                    }).catch(function (err) {
                        submitBtn.disabled = false;
                        submitBtn.textContent = 'Send Money';
                        errEl.textContent = err.message;
                        errEl.classList.remove('hidden');
                    });
                });
            }
        );
    }

    Router.registerApp({ id: 'bank', render: render });
})(window);
