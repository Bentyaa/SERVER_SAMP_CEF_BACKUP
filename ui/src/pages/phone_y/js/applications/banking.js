/**
 * M-Banking / Wallet Application — Y-Series Titanium Style (Live Kota Impian)
 */
(function (global) {
    'use strict';

    const State = global.SDPhoneState;
    const Bridge = global.SDPhoneBridge;
    const Router = global.SDPhoneRouter;
    const Icons = global.SDPhoneIcons;
    const Sound = global.SDPhoneSound;

    function render(root, st) {
        const banking = st.banking || { cash: 0, accounts: [] };
        const cit = st.citizen || {};
        const acc = (banking.accounts && banking.accounts[0]) || {
            label: 'Bank Kota Impian',
            holder: (st.player && st.player.name) || 'Warga Kota Impian',
            iban: '10000000',
            last4: '0000',
            balance: 0,
            style: 'titanium'
        };
        const hidden = Boolean(st.settings.hideBalances);
        const mask = function (val) { return hidden ? '••••••' : State.formatMoney(val); };

        const docs = [
            { label: 'KTP Kota Impian', ok: Boolean(cit.ktp) },
            { label: 'SIM Kendaraan', ok: Boolean(cit.sim) },
            { label: 'Kartu Kesehatan BPJS', ok: Boolean(cit.bpjs) },
            { label: 'Lisensi Berburu', ok: Boolean(cit.hunt) }
        ];

        root.innerHTML =
            '<div class="app-header">' +
                '<div class="app-topbar">' +
                    '<div style="width:34px;"></div>' +
                    '<div class="app-nav-title"></div>' +
                    '<div style="width:34px;"></div>' +
                '</div>' +
                '<h1 class="app-large-title">M-Banking</h1>' +
            '</div>' +
            '<div class="ios-scroll" style="flex:1;padding-bottom:24px;">' +
                '<div class="bank-cards-strip">' +
                    '<div class="bank-card style-' + State.escapeHtml(acc.style || 'titanium') + '" style="flex:0 0 100%;">' +
                        '<div style="display:flex;justify-content:space-between;align-items:center;">' +
                            '<span style="font-size:14px;font-weight:700;opacity:0.9;">' + State.escapeHtml(acc.label || 'Bank Kota Impian') + '</span>' +
                            '<div class="bank-card-chip"></div>' +
                        '</div>' +
                        '<div>' +
                            '<div style="font-size:11.5px;opacity:0.65;text-transform:uppercase;letter-spacing:0.06em;">Saldo Bank</div>' +
                            '<div class="bank-card-bal tabular-nums">' + mask(acc.balance || 0) + '</div>' +
                        '</div>' +
                        '<div style="display:flex;justify-content:space-between;align-items:flex-end;font-size:12px;opacity:0.85;">' +
                            '<span>' + State.escapeHtml(acc.holder || st.player.name) + '</span>' +
                            '<span class="tabular-nums">Rek: ' + State.escapeHtml(acc.iban || '10000000') + '</span>' +
                        '</div>' +
                    '</div>' +
                '</div>' +
                '<div class="bank-actions-row">' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-iban">' +
                        '<div class="icon-dot">' + Icons.UI.copy + '</div><span>Salin Rek</span>' +
                    '</button>' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-privacy">' +
                        '<div class="icon-dot">' + Icons.UI.eye + '</div><span>' + (hidden ? 'Tampil' : 'Sembunyi') + '</span>' +
                    '</button>' +
                    '<button type="button" class="bank-quick-btn" id="bank-btn-sync">' +
                        '<div class="icon-dot">' + Icons.UI.dollar + '</div><span>Segarkan</span>' +
                    '</button>' +
                '</div>' +
                '<div class="ios-group">' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Uang Tunai</div><div class="ios-row-sub">Saldo di dompet karakter</div></div>' +
                        '<span class="ios-row-value tabular-nums" style="font-weight:700;color:var(--green);">' + mask(banking.cash || 0) + '</span>' +
                    '</div>' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">No. Rekening</div><div class="ios-row-sub">Bank Kota Impian</div></div>' +
                        '<span class="ios-row-value tabular-nums" style="font-weight:600;color:rgb(var(--label));">' + State.escapeHtml(acc.iban || '10000000') + '</span>' +
                    '</div>' +
                    '<div class="ios-row">' +
                        '<div class="ios-row-content"><div class="ios-row-title">Status Instansi</div></div>' +
                        '<span class="ios-row-value">' + State.escapeHtml(cit.factionTag || 'Warga') + '</span>' +
                    '</div>' +
                '</div>' +
                '<div class="ios-section-title">Status Dokumen Warga</div>' +
                '<div class="ios-group">' +
                    docs.map(function (doc) {
                        return '<div class="ios-row">' +
                            '<div class="ios-row-content"><div class="ios-row-title">' + doc.label + '</div></div>' +
                            '<span class="ios-row-value" style="font-weight:700;color:' + (doc.ok ? 'var(--green)' : 'rgb(var(--label-sec))') + ';">' + (doc.ok ? 'Aktif' : 'Belum Ada') + '</span>' +
                        '</div>';
                    }).join('') +
                '</div>' +
                '<div style="padding:4px 18px 10px;font-size:12px;color:rgb(var(--label-sec));line-height:1.4;">Untuk setor, tarik tunai, atau transfer antar rekening, gunakan ATM / Bank Kota Impian (/atm).</div>' +
            '</div>';

        const btnIban = root.querySelector('#bank-btn-iban');
        if (btnIban) {
            btnIban.addEventListener('click', function () {
                Sound.playTap();
                if (navigator.clipboard && navigator.clipboard.writeText) {
                    navigator.clipboard.writeText(acc.iban || '').catch(function () {});
                }
                if (global.SDPhoneUI) global.SDPhoneUI.pushNotification({ app: 'bank', title: 'Rekening Disalin', message: 'No. Rekening: ' + (acc.iban || '') });
            });
        }

        const btnPriv = root.querySelector('#bank-btn-privacy');
        if (btnPriv) {
            btnPriv.addEventListener('click', function () {
                Sound.playTap();
                State.updateSettings({ hideBalances: !hidden });
                render(root, State.get());
            });
        }

        const btnSync = root.querySelector('#bank-btn-sync');
        if (btnSync) {
            btnSync.addEventListener('click', function () {
                Sound.playTap();
                Bridge.emit('phone:sync', {});
                if (global.SDPhoneUI) global.SDPhoneUI.pushNotification({ app: 'bank', title: 'M-Banking', message: 'Menyegarkan saldo dari server...' });
            });
        }
    }

    Router.registerApp({ id: 'bank', render: render });
})(window);
