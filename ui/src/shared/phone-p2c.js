/* ==========================================================================
   Kota Impian Roleplay — Smartphone Fase 2C Native App Engine (All 3 Series)
   Tanpa floating bar generik — merender aplikasi 100% native di dalam router
   dan layar masing-masing tema (phone_default iOS, phone_sky SkyOS, phone_y Titanium).
   Pure DOM (no HTML string injection), no native select, no native browser dialogs.
   ========================================================================== */
(function (global) {
  'use strict';

  function parseJsonSafe(raw) {
    if (typeof raw !== 'string') return raw;
    var trimmed = raw.trim();
    if (!trimmed) return null;
    try {
      return JSON.parse(trimmed);
    } catch (_e) {
      return null;
    }
  }

  function formatMoney(val) {
    var num = Math.round(Number(val) || 0);
    var neg = num < 0;
    var abs = Math.abs(num);
    var formatted = String(abs).replace(/\B(?=(\d{3})+(?!\d))/g, '.');
    return (neg ? '-$' : '$') + formatted;
  }

  function formatTxLabel(txType) {
    var t = String(txType || '').toLowerCase();
    if (t === 'transfer_in') return 'Transfer Masuk';
    if (t === 'transfer_out') return 'Transfer Keluar';
    if (t === 'gopay_topup') return 'Top-Up GoPay';
    if (t === 'gopay_pay') return 'Bayar GoPay';
    if (t === 'gopay_recv' || t === 'gopay_in') return 'Terima GoPay';
    if (t === 'deposit') return 'Setor Tunai';
    if (t === 'withdraw') return 'Tarik Tunai';
    if (t === 'salary' || t === 'payday') return 'Gaji / Payday';
    if (t === 'phone_ad') return 'Iklan Kota';
    return t ? t.replace(/_/g, ' ') : 'Transaksi';
  }

  function formatVehicleStatus(status) {
    var s = String(status || '').toLowerCase();
    if (s === 'active') return { text: 'Aktif', cls: 'is-green' };
    if (s === 'impound') return { text: 'Impound', cls: 'is-red' };
    if (s === 'insurance') return { text: 'Asuransi', cls: 'is-amber' };
    return { text: 'Garasi', cls: 'is-blue' };
  }

  function validateTransferForm(target, amount) {
    var cleanTarget = String(target || '').trim();
    var amt = parseInt(String(amount || '').replace(/[^\d]/g, ''), 10);
    if (!cleanTarget) {
      return { ok: false, error: 'Masukkan No. Rekening (8 digit) atau ID Pemain tujuan.' };
    }
    if (!Number.isFinite(amt) || amt < 10 || amt > 50000000) {
      return { ok: false, error: 'Nominal transfer wajib antara $10 hingga $50.000.000.' };
    }
    return { ok: true, target: cleanTarget, amount: amt };
  }

  function validateGopayAmount(amount) {
    var amt = parseInt(String(amount || '').replace(/[^\d]/g, ''), 10);
    if (!Number.isFinite(amt) || amt < 100 || amt > 5000000) {
      return { ok: false, error: 'Nominal Top-Up GoPay minimal $100 dan maksimal $5.000.000.' };
    }
    return { ok: true, amount: amt };
  }

  function validateRideOrder(svcType, payMethod, fareEst, note) {
    var svc = String(svcType || '').toLowerCase() === 'taksi' ? 'taksi' : 'gojek';
    var pay = String(payMethod || '').toLowerCase() === 'gopay' ? 'gopay' : 'cash';
    var fare = parseInt(String(fareEst || '').replace(/[^\d]/g, ''), 10);
    if (!Number.isFinite(fare) || fare < 50) {
      fare = svc === 'taksi' ? 150 : 100;
    }
    if (fare > 50000) fare = 50000;
    var cleanNote = String(note || '').trim().slice(0, 80);
    return { ok: true, svcType: svc, payMethod: pay, fareEst: fare, note: cleanNote };
  }

  function computeUnreadTotal(stateObj) {
    if (!stateObj || typeof stateObj !== 'object') return 0;
    if (typeof stateObj.totalUnread === 'number' && stateObj.totalUnread >= 0) {
      return Math.floor(stateObj.totalUnread);
    }
    var list = Array.isArray(stateObj.contacts) ? stateObj.contacts : [];
    var sum = 0;
    for (var i = 0; i < list.length; i++) {
      sum += Math.max(0, Number(list[i] && list[i].unread) || 0);
    }
    return sum;
  }

  var state = {
    feedback: { visible: false, ok: true, text: '' },
    server: {
      name: 'Warga Kota Impian',
      phone: '-',
      cash: 0,
      bank: 0,
      gopay: 0,
      bankAcc: '-',
      ktp: false,
      sim: false,
      bpjs: false,
      hunt: false,
      skck: false,
      sks: false,
      gunlic: false,
      factionId: 0,
      factionTag: 'Warga',
      duty: false,
      airdrop: false,
      totalUnread: 0,
      contacts: []
    },
    bankHistory: [],
    vehicles: [],
    ride: {
      gopay: 0,
      cash: 0,
      isDriver: false,
      driverRole: 'gojek',
      gojekOnline: 0,
      transOnline: 0,
      orders: []
    },
    airdropIncoming: null,
    drafts: {
      transferTarget: '',
      transferAmount: '',
      transferNote: '',
      gopayCustom: '500',
      rideSvc: 'gojek',
      ridePay: 'gopay',
      rideFare: '150',
      rideNote: ''
    }
  };

  var activeMount = null; // { container, appKey, theme, getIsLight, onBack, feedbackEl, scrollEl }
  var airdropDom = { mounted: false, theme: 'ios', getIsLight: null, backdrop: null, desc: null };
  var stateListeners = [];
  var feedbackTimer = null;
  var cefEventsBound = false;

  function cefEmit(eventName) {
    if (!global.cef || typeof global.cef.emit !== 'function') return false;
    var args = [eventName];
    for (var i = 1; i < arguments.length; i++) {
      args.push(arguments[i]);
    }
    try {
      global.cef.emit.apply(global.cef, args);
      return true;
    } catch (err) {
      if (global.console && typeof global.console.error === 'function') {
        global.console.error('[KotaPhoneP2C] CEF emit error:', eventName, err);
      }
      return false;
    }
  }

  function el(tag, className, text) {
    var node = document.createElement(tag);
    if (className) node.className = className;
    if (text !== undefined && text !== null) node.textContent = String(text);
    return node;
  }

  function clearNode(node) {
    if (!node) return;
    while (node.firstChild) {
      node.removeChild(node.firstChild);
    }
  }

  function showLocalFeedback(ok, msg) {
    state.feedback = { visible: Boolean(msg), ok: Boolean(ok), text: String(msg || '') };
    if (feedbackTimer) {
      clearTimeout(feedbackTimer);
      feedbackTimer = null;
    }
    updateFeedbackEl();
    if (state.feedback.visible) {
      feedbackTimer = setTimeout(function () {
        state.feedback.visible = false;
        updateFeedbackEl();
      }, 4500);
    }
  }

  function updateFeedbackEl() {
    if (!activeMount || !activeMount.feedbackEl) return;
    activeMount.feedbackEl.className = 'p2c-feedback' +
      (state.feedback.visible ? ' is-visible' : '') +
      (state.feedback.ok ? ' is-ok' : ' is-err');
    activeMount.feedbackEl.textContent = state.feedback.text || '';
  }

  function renderBankBody(container, themeName) {
    var brandMap = {
      ios: 'BANK KOTA IMPIAN · iOS WALLET',
      sky: 'BANK KOTA IMPIAN · SKY PAY',
      y: 'BANK KOTA IMPIAN · TITANIUM'
    };

    var hero = el('div', 'p2c-hero-card');
    var kRow = el('div', 'p2c-hero-kicker');
    kRow.appendChild(el('span', '', brandMap[themeName] || 'BANK KOTA IMPIAN'));
    kRow.appendChild(el('span', '', 'Rek: ' + (state.server.bankAcc || '-')));
    hero.appendChild(kRow);
    hero.appendChild(el('div', 'p2c-hero-balance', formatMoney(state.server.bank)));
    var hFoot = el('div', 'p2c-hero-foot');
    hFoot.appendChild(el('span', '', 'GoPay: ' + formatMoney(state.server.gopay)));
    hFoot.appendChild(el('span', '', 'Tunai: ' + formatMoney(state.server.cash)));
    hero.appendChild(hFoot);
    container.appendChild(hero);

    // Quick Actions Row
    var actRow = el('div', 'p2c-row');
    var btnCopy = el('button', 'p2c-btn is-sm', 'Salin Rek');
    btnCopy.type = 'button';
    btnCopy.style.flex = '1';
    btnCopy.addEventListener('click', function () {
      if (global.navigator && global.navigator.clipboard && global.navigator.clipboard.writeText) {
        global.navigator.clipboard.writeText(String(state.server.bankAcc || '')).catch(function () {});
      }
      showLocalFeedback(true, 'No. Rekening disalin: ' + (state.server.bankAcc || '-'));
    });
    var btnGpsBank = el('button', 'p2c-btn is-sm', 'GPS Balai Kota');
    btnGpsBank.type = 'button';
    btnGpsBank.style.flex = '1';
    btnGpsBank.addEventListener('click', function () {
      cefEmit('phone:gps', 2);
      showLocalFeedback(true, 'GPS diarahkan ke Balai Kota & Bank.');
    });
    actRow.appendChild(btnCopy);
    actRow.appendChild(btnGpsBank);
    container.appendChild(actRow);

    // Transfer Card
    container.appendChild(el('div', 'p2c-section-label', 'Transfer Bank Atomik'));
    var tfCard = el('div', 'p2c-card');

    var fTarget = el('div', 'p2c-field');
    fTarget.appendChild(el('label', 'p2c-label', 'No. Rekening (8 digit) atau ID Pemain'));
    var inpTarget = el('input', 'p2c-input');
    inpTarget.type = 'text';
    inpTarget.placeholder = 'Contoh: 10002345 atau 3';
    inpTarget.maxLength = 24;
    inpTarget.value = state.drafts.transferTarget;
    inpTarget.addEventListener('input', function () { state.drafts.transferTarget = inpTarget.value; });
    fTarget.appendChild(inpTarget);
    tfCard.appendChild(fTarget);

    var fAmt = el('div', 'p2c-field');
    fAmt.appendChild(el('label', 'p2c-label', 'Nominal Transfer ($)'));
    var inpAmt = el('input', 'p2c-input');
    inpAmt.type = 'number';
    inpAmt.min = '10';
    inpAmt.max = '50000000';
    inpAmt.placeholder = 'Minimal 10';
    inpAmt.value = state.drafts.transferAmount;
    inpAmt.addEventListener('input', function () { state.drafts.transferAmount = inpAmt.value; });
    fAmt.appendChild(inpAmt);
    tfCard.appendChild(fAmt);

    var fNote = el('div', 'p2c-field');
    fNote.appendChild(el('label', 'p2c-label', 'Catatan (Opsional)'));
    var inpNote = el('input', 'p2c-input');
    inpNote.type = 'text';
    inpNote.maxLength = 60;
    inpNote.placeholder = 'Bayar sewa / patungan...';
    inpNote.value = state.drafts.transferNote;
    inpNote.addEventListener('input', function () { state.drafts.transferNote = inpNote.value; });
    fNote.appendChild(inpNote);
    tfCard.appendChild(fNote);

    var btnSend = el('button', 'p2c-btn is-primary is-full', 'Kirim Transfer Sekarang');
    btnSend.type = 'button';
    btnSend.addEventListener('click', function () {
      var v = validateTransferForm(inpTarget.value, inpAmt.value);
      if (!v.ok) {
        showLocalFeedback(false, v.error);
        return;
      }
      cefEmit('phone:bank_transfer', v.target, v.amount, String(inpNote.value || '').trim().slice(0, 60));
      state.drafts.transferAmount = '';
      state.drafts.transferNote = '';
    });
    tfCard.appendChild(btnSend);
    container.appendChild(tfCard);

    // Top-Up GoPay Card
    container.appendChild(el('div', 'p2c-section-label', 'Top-Up GoPay dari Bank'));
    var gpCard = el('div', 'p2c-card');
    var quickRow = el('div', 'p2c-row');
    [250, 500, 1000].forEach(function (preset) {
      var qb = el('button', 'p2c-btn is-sm', '+' + formatMoney(preset));
      qb.type = 'button';
      qb.style.flex = '1';
      qb.addEventListener('click', function () { cefEmit('phone:gopay_topup', preset); });
      quickRow.appendChild(qb);
    });
    gpCard.appendChild(quickRow);

    var customRow = el('div', 'p2c-row');
    var inpGp = el('input', 'p2c-input');
    inpGp.type = 'number';
    inpGp.min = '100';
    inpGp.max = '5000000';
    inpGp.placeholder = 'Nominal custom (>=100)';
    inpGp.value = state.drafts.gopayCustom;
    inpGp.addEventListener('input', function () { state.drafts.gopayCustom = inpGp.value; });
    var btnGp = el('button', 'p2c-btn is-green', 'Top-Up');
    btnGp.type = 'button';
    btnGp.addEventListener('click', function () {
      var v = validateGopayAmount(inpGp.value);
      if (!v.ok) {
        showLocalFeedback(false, v.error);
        return;
      }
      cefEmit('phone:gopay_topup', v.amount);
    });
    customRow.appendChild(inpGp);
    customRow.appendChild(btnGp);
    gpCard.appendChild(customRow);
    container.appendChild(gpCard);

    // Mutasi Rekening
    container.appendChild(el('div', 'p2c-section-label', 'Riwayat Mutasi Rekening'));
    var histCard = el('div', 'p2c-card');
    if (!state.bankHistory.length) {
      histCard.appendChild(el('div', 'p2c-empty', 'Belum ada riwayat mutasi rekening.'));
    } else {
      var list = el('div', 'p2c-list');
      for (var i = 0; i < state.bankHistory.length; i++) {
        var tx = state.bankHistory[i];
        var row = el('div', 'p2c-item');
        var top = el('div', 'p2c-row-between');
        top.appendChild(el('span', 'p2c-item-title', formatTxLabel(tx.type)));
        var amtNum = Number(tx.amount) || 0;
        top.appendChild(el('span', amtNum >= 0 ? 'p2c-amount-pos' : 'p2c-amount-neg',
          (amtNum >= 0 ? '+' : '') + formatMoney(amtNum)));
        row.appendChild(top);

        var subParts = [];
        if (tx.cp && tx.cp !== '-') subParts.push('Pihak: ' + tx.cp);
        if (tx.note) subParts.push(tx.note);
        row.appendChild(el('div', 'p2c-item-meta', subParts.join(' · ') || 'Mutasi rekening bank'));

        var foot = el('div', 'p2c-row-between');
        foot.appendChild(el('span', 'p2c-item-meta', 'Saldo akhir: ' + formatMoney(tx.bal)));
        foot.appendChild(el('span', 'p2c-item-meta', tx.ts || ''));
        row.appendChild(foot);
        list.appendChild(row);
      }
      histCard.appendChild(list);
    }
    container.appendChild(histCard);

    // Status Dokumen Warga
    container.appendChild(el('div', 'p2c-section-label', 'Status Dokumen & Instansi'));
    var docCard = el('div', 'p2c-card');
    var docs = [
      { label: 'Instansi', text: state.server.factionTag || 'Warga', cls: 'is-blue' },
      { label: 'KTP Kota Impian', ok: state.server.ktp },
      { label: 'SIM Kendaraan', ok: state.server.sim },
      { label: 'Kartu BPJS', ok: state.server.bpjs },
      { label: 'Lisensi Berburu', ok: state.server.hunt },
      { label: 'SKCK Kepolisian', ok: state.server.skck },
      { label: 'SKS Medis EMS', ok: state.server.sks },
      { label: 'Lisensi Senjata', ok: state.server.gunlic }
    ];
    for (var d = 0; d < docs.length; d++) {
      var dr = el('div', 'p2c-group-row');
      dr.appendChild(el('span', 'p2c-item-title', docs[d].label));
      if (docs[d].text) {
        dr.appendChild(el('span', 'p2c-pill ' + docs[d].cls, docs[d].text));
      } else {
        dr.appendChild(el('span', 'p2c-pill ' + (docs[d].ok ? 'is-green' : 'is-muted'), docs[d].ok ? 'Aktif' : 'Belum Ada'));
      }
      docCard.appendChild(dr);
    }
    container.appendChild(docCard);
  }

  function renderGarageBody(container) {
    container.appendChild(el('div', 'p2c-section-label', 'Kendaraan Terdaftar (' + state.vehicles.length + ')'));
    var card = el('div', 'p2c-card');
    if (!state.vehicles.length) {
      card.appendChild(el('div', 'p2c-empty', 'Anda belum memiliki kendaraan terdaftar.'));
    } else {
      var list = el('div', 'p2c-list');
      for (var i = 0; i < state.vehicles.length; i++) {
        (function (v) {
          var item = el('div', 'p2c-item');
          var top = el('div', 'p2c-row-between');
          top.appendChild(el('span', 'p2c-item-title', (v.name || 'Kendaraan') + ' [' + (v.plate || '-') + ']'));
          var stInfo = formatVehicleStatus(v.status);
          top.appendChild(el('span', 'p2c-pill ' + stInfo.cls, stInfo.text));
          item.appendChild(top);

          item.appendChild(el('div', 'p2c-item-meta', 'Lokasi: ' + (v.loc || '-')));

          var bot = el('div', 'p2c-row-between');
          bot.appendChild(el('span', 'p2c-item-meta', 'BBM ' + (Number(v.fuel) || 0) + '% · Asuransi ' + (Number(v.ins) || 0)));
          var btnGps = el('button', 'p2c-btn is-purple is-sm', 'Lacak GPS');
          btnGps.type = 'button';
          btnGps.addEventListener('click', function () {
            cefEmit('phone:veh_gps', parseInt(v.id, 10) || 0);
          });
          bot.appendChild(btnGps);
          item.appendChild(bot);
          list.appendChild(item);
        })(state.vehicles[i]);
      }
      card.appendChild(list);
    }
    container.appendChild(card);
  }

  function renderRideBody(container) {
    var hero = el('div', 'p2c-hero-card');
    var kRow = el('div', 'p2c-hero-kicker');
    kRow.appendChild(el('span', '', 'DOMPET GOPAY · OJEK & TAKSI'));
    kRow.appendChild(el('span', '', state.ride.isDriver ? 'DRIVER ON DUTY' : 'PENUMPANG'));
    hero.appendChild(kRow);
    hero.appendChild(el('div', 'p2c-hero-balance', formatMoney(state.server.gopay)));
    var foot = el('div', 'p2c-hero-foot');
    foot.appendChild(el('span', '', 'Gojek ON: ' + state.ride.gojekOnline + ' · Taksi ON: ' + state.ride.transOnline));
    foot.appendChild(el('span', '', 'Tunai: ' + formatMoney(state.server.cash)));
    hero.appendChild(foot);
    container.appendChild(hero);

    var topRow = el('div', 'p2c-row');
    [250, 500, 1000].forEach(function (amt) {
      var btn = el('button', 'p2c-btn is-sm', 'Top-Up ' + formatMoney(amt));
      btn.type = 'button';
      btn.style.flex = '1';
      btn.addEventListener('click', function () { cefEmit('phone:gopay_topup', amt); });
      topRow.appendChild(btn);
    });
    container.appendChild(topRow);

    // Order Form
    container.appendChild(el('div', 'p2c-section-label', 'Pesan Armada Kota'));
    var ordCard = el('div', 'p2c-card');

    var svcSeg = el('div', 'p2c-seg');
    var btnSvcGojek = el('button', 'p2c-seg-btn' + (state.drafts.rideSvc === 'gojek' ? ' is-active' : ''), 'Gojek');
    btnSvcGojek.type = 'button';
    var btnSvcTaksi = el('button', 'p2c-seg-btn' + (state.drafts.rideSvc === 'taksi' ? ' is-active' : ''), 'Taksi Trans');
    btnSvcTaksi.type = 'button';
    btnSvcGojek.addEventListener('click', function () { state.drafts.rideSvc = 'gojek'; rerenderMounted(); });
    btnSvcTaksi.addEventListener('click', function () { state.drafts.rideSvc = 'taksi'; rerenderMounted(); });
    svcSeg.appendChild(btnSvcGojek);
    svcSeg.appendChild(btnSvcTaksi);
    ordCard.appendChild(svcSeg);

    var paySeg = el('div', 'p2c-seg');
    var btnPayGp = el('button', 'p2c-seg-btn' + (state.drafts.ridePay === 'gopay' ? ' is-active' : ''), 'Bayar GoPay');
    btnPayGp.type = 'button';
    var btnPayCash = el('button', 'p2c-seg-btn' + (state.drafts.ridePay === 'cash' ? ' is-active' : ''), 'Bayar Tunai');
    btnPayCash.type = 'button';
    btnPayGp.addEventListener('click', function () { state.drafts.ridePay = 'gopay'; rerenderMounted(); });
    btnPayCash.addEventListener('click', function () { state.drafts.ridePay = 'cash'; rerenderMounted(); });
    paySeg.appendChild(btnPayGp);
    paySeg.appendChild(btnPayCash);
    ordCard.appendChild(paySeg);

    var fFare = el('div', 'p2c-field');
    fFare.appendChild(el('label', 'p2c-label', 'Estimasi Tarif ($)'));
    var inpFare = el('input', 'p2c-input');
    inpFare.type = 'number';
    inpFare.min = '50';
    inpFare.max = '50000';
    inpFare.value = state.drafts.rideFare;
    inpFare.addEventListener('input', function () { state.drafts.rideFare = inpFare.value; });
    fFare.appendChild(inpFare);
    ordCard.appendChild(fFare);

    var fNote = el('div', 'p2c-field');
    fNote.appendChild(el('label', 'p2c-label', 'Tujuan / Catatan Penjemputan'));
    var inpNote = el('input', 'p2c-input');
    inpNote.type = 'text';
    inpNote.maxLength = 80;
    inpNote.placeholder = 'Misal: Antar ke Balai Kota';
    inpNote.value = state.drafts.rideNote;
    inpNote.addEventListener('input', function () { state.drafts.rideNote = inpNote.value; });
    fNote.appendChild(inpNote);
    ordCard.appendChild(fNote);

    var btnOrder = el('button', 'p2c-btn is-green is-full', 'Kirim Pesanan Sekarang');
    btnOrder.type = 'button';
    btnOrder.addEventListener('click', function () {
      var v = validateRideOrder(state.drafts.rideSvc, state.drafts.ridePay, inpFare.value, inpNote.value);
      cefEmit('phone:ride_order', v.svcType, v.payMethod, v.fareEst, v.note);
      state.drafts.rideNote = '';
    });
    ordCard.appendChild(btnOrder);
    container.appendChild(ordCard);

    // Queue / Driver Panel
    container.appendChild(el('div', 'p2c-section-label', state.ride.isDriver ? 'Antrean Order Driver ON DUTY' : 'Status Pesanan Saya'));
    var qCard = el('div', 'p2c-card');
    var orders = Array.isArray(state.ride.orders) ? state.ride.orders : [];
    if (!orders.length) {
      qCard.appendChild(el('div', 'p2c-empty', state.ride.isDriver ? 'Belum ada pesanan penumpang masuk.' : 'Belum ada pesanan aktif saat ini.'));
    } else {
      var list = el('div', 'p2c-list');
      for (var i = 0; i < orders.length; i++) {
        (function (o) {
          var item = el('div', 'p2c-item');
          var top = el('div', 'p2c-row-between');
          top.appendChild(el('span', 'p2c-item-title', '#' + o.id + ' · ' + (o.caller || 'Penumpang')));
          top.appendChild(el('span', 'p2c-pill ' + (o.pay === 'gopay' ? 'is-blue' : 'is-amber'),
            (o.pay === 'gopay' ? 'GoPay ' : 'Tunai ') + formatMoney(o.fare || 0)));
          item.appendChild(top);
          item.appendChild(el('div', 'p2c-item-meta', (o.note || '-') + ' (' + (Number(o.dist) || 0) + 'm)'));

          if (state.ride.isDriver) {
            var actRow = el('div', 'p2c-row');
            if (!o.claimed) {
              var btnAcc = el('button', 'p2c-btn is-primary is-sm', 'Terima & GPS');
              btnAcc.type = 'button';
              btnAcc.style.flex = '1';
              btnAcc.addEventListener('click', function () {
                cefEmit('phone:ride_driver_act', 'accept', parseInt(o.id, 10) || 0);
              });
              actRow.appendChild(btnAcc);
            }
            if (o.mine || o.claimed) {
              var btnDone = el('button', 'p2c-btn is-green is-sm', 'Selesai');
              btnDone.type = 'button';
              btnDone.style.flex = '1';
              btnDone.addEventListener('click', function () {
                cefEmit('phone:ride_driver_act', 'complete', parseInt(o.id, 10) || 0);
              });
              actRow.appendChild(btnDone);
            }
            item.appendChild(actRow);
          } else {
            item.appendChild(el('div', 'p2c-item-meta', o.claimed ? 'Status: Driver sedang menuju lokasi Anda.' : 'Status: Menunggu driver menerima...'));
          }
          list.appendChild(item);
        })(orders[i]);
      }
      qCard.appendChild(list);
    }
    container.appendChild(qCard);
  }

  function renderAirdropBody(container) {
    var hero = el('div', 'p2c-hero-card');
    var kRow = el('div', 'p2c-hero-kicker');
    kRow.appendChild(el('span', '', 'AIRDROP JARAK DEKAT (<= 5 METER)'));
    kRow.appendChild(el('span', '', state.server.airdrop ? 'SIAP MENERIMA' : 'NONAKTIF'));
    hero.appendChild(kRow);
    hero.appendChild(el('div', 'p2c-hero-balance', state.server.airdrop ? 'Airdrop Aktif' : 'Airdrop Mati'));
    var foot = el('div', 'p2c-hero-foot');
    foot.appendChild(el('span', '', state.server.name || 'Warga'));
    foot.appendChild(el('span', '', 'HP: ' + (state.server.phone || '-')));
    hero.appendChild(foot);
    container.appendChild(hero);

    container.appendChild(el('div', 'p2c-section-label', 'Pengaturan Penerimaan'));
    var swCard = el('div', 'p2c-card');
    var swRow = el('div', 'p2c-row-between');
    var swTxt = el('div', '');
    swTxt.appendChild(el('div', 'p2c-item-title', 'Terima Kiriman Airdrop'));
    swTxt.appendChild(el('div', 'p2c-item-meta', 'Izinkan warga dalam jarak 5m mengirim Kontak atau GPS.'));
    var swBtn = el('button', 'p2c-switch' + (state.server.airdrop ? ' is-on' : ''));
    swBtn.type = 'button';
    swBtn.setAttribute('aria-pressed', state.server.airdrop ? 'true' : 'false');
    swBtn.appendChild(el('span', 'p2c-switch-knob'));
    swBtn.addEventListener('click', function () {
      cefEmit('phone:airdrop_toggle', state.server.airdrop ? 0 : 1);
    });
    swRow.appendChild(swTxt);
    swRow.appendChild(swBtn);
    swCard.appendChild(swRow);
    container.appendChild(swCard);

    container.appendChild(el('div', 'p2c-section-label', 'Kirim ke Warga Terdekat (<= 5m)'));
    var sendCard = el('div', 'p2c-card');
    var btnContact = el('button', 'p2c-btn is-primary is-full', 'Kirim Kartu Kontak Saya');
    btnContact.type = 'button';
    btnContact.addEventListener('click', function () { cefEmit('phone:airdrop_send', 'contact'); });
    var btnGps = el('button', 'p2c-btn is-purple is-full', 'Kirim Lokasi GPS Saya (Waypoint Ungu)');
    btnGps.type = 'button';
    btnGps.addEventListener('click', function () { cefEmit('phone:airdrop_send', 'gps'); });
    sendCard.appendChild(btnContact);
    sendCard.appendChild(btnGps);
    sendCard.appendChild(el('div', 'p2c-item-meta', 'Penerima akan melihat modal konfirmasi Terima/Tolak (atau ketik /terimaairdrop).'));
    container.appendChild(sendCard);
  }

  function renderContactsBody(container) {
    var unreadAll = computeUnreadTotal(state.server);
    var headRow = el('div', 'p2c-row-between');
    headRow.appendChild(el('div', 'p2c-section-label', 'Kontak, Unread & Blokir (' + state.server.contacts.length + ')'));
    if (unreadAll > 0) {
      headRow.appendChild(el('span', 'p2c-badge', unreadAll + ' belum dibaca'));
    }
    container.appendChild(headRow);

    var ctCard = el('div', 'p2c-card');
    var contacts = Array.isArray(state.server.contacts) ? state.server.contacts : [];
    if (!contacts.length) {
      ctCard.appendChild(el('div', 'p2c-empty', 'Belum ada kontak tersimpan. Simpan kontak lewat aplikasi Telepon atau Airdrop.'));
    } else {
      var list = el('div', 'p2c-list');
      for (var i = 0; i < contacts.length; i++) {
        (function (c) {
          var item = el('div', 'p2c-item');
          var top = el('div', 'p2c-row-between');
          var left = el('div', 'p2c-row');
          left.appendChild(el('span', 'p2c-item-title', c.name || c.number || '-'));
          if (Number(c.unread) > 0) {
            left.appendChild(el('span', 'p2c-badge', String(c.unread)));
          }
          top.appendChild(left);
          if (c.blocked) {
            top.appendChild(el('span', 'p2c-pill is-red', 'DIBLOKIR'));
          } else {
            top.appendChild(el('span', 'p2c-pill ' + (c.online ? 'is-green' : 'is-muted'), c.online ? 'Online' : 'Offline'));
          }
          item.appendChild(top);

          var bot = el('div', 'p2c-row-between');
          bot.appendChild(el('span', 'p2c-item-meta', 'HP: ' + (c.number || '-')));
          var actRow = el('div', 'p2c-row');
          if (Number(c.unread) > 0) {
            var btnRead = el('button', 'p2c-btn is-primary is-sm', 'Tandai Baca');
            btnRead.type = 'button';
            btnRead.addEventListener('click', function () {
              cefEmit('phone:req_messages', String(c.number || ''));
              cefEmit('phone:ui_ready');
            });
            actRow.appendChild(btnRead);
          }
          var btnBlk = el('button', 'p2c-btn is-sm ' + (c.blocked ? 'is-green' : 'is-danger'),
            c.blocked ? 'Buka Blokir' : 'Blokir');
          btnBlk.type = 'button';
          btnBlk.addEventListener('click', function () {
            cefEmit('phone:contact_block', String(c.number || ''), c.blocked ? 0 : 1);
          });
          actRow.appendChild(btnBlk);
          bot.appendChild(actRow);
          item.appendChild(bot);
          list.appendChild(item);
        })(contacts[i]);
      }
      ctCard.appendChild(list);
    }
    container.appendChild(ctCard);
  }

  function rerenderMounted() {
    if (!activeMount || !activeMount.scrollEl) return;
    var isLight = typeof activeMount.getIsLight === 'function' ? Boolean(activeMount.getIsLight()) : false;
    if (activeMount.rootEl) {
      activeMount.rootEl.setAttribute('data-p2c-surface', isLight ? 'light' : 'dark');
    }
    clearNode(activeMount.scrollEl);
    updateFeedbackEl();
    if (activeMount.appKey === 'bank') renderBankBody(activeMount.scrollEl, activeMount.theme);
    else if (activeMount.appKey === 'garage') renderGarageBody(activeMount.scrollEl);
    else if (activeMount.appKey === 'ride') renderRideBody(activeMount.scrollEl);
    else if (activeMount.appKey === 'airdrop') renderAirdropBody(activeMount.scrollEl);
    else if (activeMount.appKey === 'contacts') renderContactsBody(activeMount.scrollEl);
  }

  function renderNativeApp(container, appKey, opts) {
    if (!container || typeof document === 'undefined') return;
    bindNewCefEventsOnce();
    var o = opts || {};
    var themeName = (o.theme === 'sky' || o.theme === 'y') ? o.theme : 'ios';
    var getIsLight = typeof o.getIsLight === 'function'
      ? o.getIsLight
      : function () { return Boolean(o.isLight); };
    var titles = {
      bank: 'M-Banking',
      garage: 'Garasi',
      ride: 'Ojek & GoPay',
      airdrop: 'Airdrop',
      contacts: 'Kontak+'
    };

    clearNode(container);
    var rootEl = el('section', 'p2c-native-app');
    rootEl.setAttribute('data-p2c-theme', themeName);
    rootEl.setAttribute('data-p2c-surface', getIsLight() ? 'light' : 'dark');

    var nav = el('header', 'p2c-nav');
    var backBtn = el('button', 'p2c-nav-back', themeName === 'ios' ? '‹ Home' : '‹');
    backBtn.type = 'button';
    backBtn.setAttribute('aria-label', 'Kembali ke Home');
    backBtn.addEventListener('click', function () {
      unmountNativeApp();
      if (typeof o.onBack === 'function') o.onBack();
    });

    var navTitle = el('span', 'p2c-nav-title', o.title || titles[appKey] || 'Kota Impian');

    var syncBtn = el('button', 'p2c-nav-action', 'Sync');
    syncBtn.type = 'button';
    syncBtn.addEventListener('click', function () {
      if (appKey === 'bank') { cefEmit('phone:ui_ready'); cefEmit('phone:bank_req_history'); }
      else if (appKey === 'garage') cefEmit('phone:garage_req');
      else if (appKey === 'ride') cefEmit('phone:ride_req');
      else cefEmit('phone:ui_ready');
      showLocalFeedback(true, 'Menyegarkan data dari server...');
    });

    nav.appendChild(backBtn);
    nav.appendChild(navTitle);
    nav.appendChild(syncBtn);

    var feedbackEl = el('div', 'p2c-feedback');
    var scrollEl = el('div', 'p2c-native-scroll');

    rootEl.appendChild(nav);
    rootEl.appendChild(feedbackEl);
    rootEl.appendChild(scrollEl);
    container.appendChild(rootEl);

    activeMount = {
      container: container,
      rootEl: rootEl,
      appKey: appKey,
      theme: themeName,
      getIsLight: getIsLight,
      onBack: o.onBack || null,
      feedbackEl: feedbackEl,
      scrollEl: scrollEl
    };

    if (appKey === 'bank') cefEmit('phone:bank_req_history');
    else if (appKey === 'garage') cefEmit('phone:garage_req');
    else if (appKey === 'ride') cefEmit('phone:ride_req');

    rerenderMounted();
  }

  function unmountNativeApp() {
    activeMount = null;
  }

  function renderAirdropModal() {
    if (!airdropDom.backdrop || !airdropDom.desc) return;
    var isLight = typeof airdropDom.getIsLight === 'function' ? Boolean(airdropDom.getIsLight()) : false;
    airdropDom.backdrop.setAttribute('data-p2c-surface', isLight ? 'light' : 'dark');
    if (!state.airdropIncoming) {
      airdropDom.backdrop.classList.remove('is-open');
      return;
    }
    var ad = state.airdropIncoming;
    var kindLabel = String(ad.kind || '').toLowerCase() === 'gps'
      ? 'Lokasi GPS (Waypoint Ungu)'
      : 'Kartu Kontak (' + (ad.phone || '-') + ')';
    airdropDom.desc.textContent = (ad.sender || 'Warga') + ' ingin mengirim ' + kindLabel + ' ke smartphone Anda. Terima kiriman ini?';
    airdropDom.backdrop.classList.add('is-open');
  }

  function mountAirdropHost(themeName, getIsLight) {
    bindNewCefEventsOnce();
    if (typeof document === 'undefined') return;
    var screen = document.getElementById('iphone-screen') || document.getElementById('phone-screen');
    if (!screen) return;
    if (airdropDom.mounted) {
      airdropDom.theme = themeName || airdropDom.theme;
      if (typeof getIsLight === 'function') airdropDom.getIsLight = getIsLight;
      if (airdropDom.backdrop) airdropDom.backdrop.setAttribute('data-p2c-theme', airdropDom.theme);
      renderAirdropModal();
      return;
    }

    airdropDom.mounted = true;
    airdropDom.theme = (themeName === 'sky' || themeName === 'y') ? themeName : 'ios';
    airdropDom.getIsLight = typeof getIsLight === 'function' ? getIsLight : null;

    var adBack = el('div', 'p2c-airdrop-backdrop');
    adBack.setAttribute('data-p2c-theme', airdropDom.theme);
    var adSheet = el('div', 'p2c-airdrop-sheet');
    adSheet.appendChild(el('div', 'p2c-airdrop-title', 'Airdrop Masuk'));
    var adDesc = el('div', 'p2c-airdrop-desc', '');
    adSheet.appendChild(adDesc);

    var adRow = el('div', 'p2c-row');
    var btnDecline = el('button', 'p2c-btn is-danger', 'Tolak');
    btnDecline.type = 'button';
    btnDecline.style.flex = '1';
    btnDecline.addEventListener('click', function () {
      state.airdropIncoming = null;
      renderAirdropModal();
      cefEmit('phone:airdrop_resp', 0);
    });
    var btnAccept = el('button', 'p2c-btn is-green', 'Terima');
    btnAccept.type = 'button';
    btnAccept.style.flex = '1';
    btnAccept.addEventListener('click', function () {
      state.airdropIncoming = null;
      renderAirdropModal();
      cefEmit('phone:airdrop_resp', 1);
    });
    adRow.appendChild(btnDecline);
    adRow.appendChild(btnAccept);
    adSheet.appendChild(adRow);
    adBack.appendChild(adSheet);

    screen.appendChild(adBack);
    airdropDom.backdrop = adBack;
    airdropDom.desc = adDesc;
    renderAirdropModal();
  }

  function onStateChange(cb) {
    if (typeof cb === 'function') stateListeners.push(cb);
  }

  function notifyStateListeners() {
    for (var i = 0; i < stateListeners.length; i++) {
      try { stateListeners[i](state); } catch (_e) {}
    }
  }

  function onServerState(rawSt) {
    var st = typeof rawSt === 'string' ? parseJsonSafe(rawSt) : rawSt;
    if (!st || typeof st !== 'object') return;
    state.server = {
      name: st.name || state.server.name,
      phone: st.phone || state.server.phone,
      cash: Number(st.cash) || 0,
      bank: Number(st.bank) || 0,
      gopay: Number(st.gopay) || 0,
      bankAcc: st.bankAcc || state.server.bankAcc || '-',
      ktp: Boolean(st.ktp),
      sim: Boolean(st.sim),
      bpjs: Boolean(st.bpjs),
      hunt: Boolean(st.hunt),
      skck: Boolean(st.skck),
      sks: Boolean(st.sks),
      gunlic: Boolean(st.gunlic),
      factionId: Number(st.factionId) || 0,
      factionTag: st.factionTag || 'Warga',
      duty: Boolean(st.duty),
      airdrop: Boolean(st.airdrop),
      totalUnread: typeof st.totalUnread === 'number' ? st.totalUnread : computeUnreadTotal(st),
      contacts: Array.isArray(st.contacts) ? st.contacts : []
    };
    if (activeMount) rerenderMounted();
    notifyStateListeners();
  }

  function onFeedback(ok, msg) {
    if (activeMount && msg) {
      showLocalFeedback(Boolean(ok), String(msg));
    }
  }

  function handleBankHistory(rawJson) {
    var data = parseJsonSafe(rawJson);
    if (!data || typeof data !== 'object') return;
    if (typeof data.bank === 'number') state.server.bank = data.bank;
    if (typeof data.gopay === 'number') state.server.gopay = data.gopay;
    if (data.acc) state.server.bankAcc = String(data.acc);
    state.bankHistory = Array.isArray(data.items) ? data.items : [];
    if (activeMount && activeMount.appKey === 'bank') rerenderMounted();
  }

  function handleGarageList(rawJson) {
    var data = parseJsonSafe(rawJson);
    if (!data || typeof data !== 'object') return;
    state.vehicles = Array.isArray(data.vehicles) ? data.vehicles : [];
    if (activeMount && activeMount.appKey === 'garage') rerenderMounted();
  }

  function handleRideState(rawJson) {
    var data = parseJsonSafe(rawJson);
    if (!data || typeof data !== 'object') return;
    if (typeof data.gopay === 'number') state.server.gopay = data.gopay;
    if (typeof data.cash === 'number') state.server.cash = data.cash;
    state.ride = {
      gopay: Number(data.gopay) || 0,
      cash: Number(data.cash) || 0,
      isDriver: Boolean(data.isDriver),
      driverRole: String(data.driverRole || 'gojek'),
      gojekOnline: Number(data.gojekOnline) || 0,
      transOnline: Number(data.transOnline) || 0,
      orders: Array.isArray(data.orders) ? data.orders : []
    };
    if (activeMount && activeMount.appKey === 'ride') rerenderMounted();
  }

  function handleAirdropIncoming(rawJson) {
    var data = parseJsonSafe(rawJson);
    if (!data || typeof data !== 'object') return;
    state.airdropIncoming = {
      sender: String(data.sender || 'Warga'),
      phone: String(data.phone || '-'),
      kind: String(data.kind || 'contact')
    };
    renderAirdropModal();
  }

  function bindNewCefEventsOnce() {
    if (cefEventsBound || !global.cef || typeof global.cef.on !== 'function') return;
    cefEventsBound = true;
    global.cef.on('phone:bank_history', handleBankHistory);
    global.cef.on('phone:garage_list', handleGarageList);
    global.cef.on('phone:ride_state', handleRideState);
    global.cef.on('phone:airdrop_incoming', handleAirdropIncoming);
  }

  var api = {
    parseJsonSafe: parseJsonSafe,
    formatMoney: formatMoney,
    formatTxLabel: formatTxLabel,
    formatVehicleStatus: formatVehicleStatus,
    validateTransferForm: validateTransferForm,
    validateGopayAmount: validateGopayAmount,
    validateRideOrder: validateRideOrder,
    computeUnreadTotal: computeUnreadTotal,
    renderNativeApp: renderNativeApp,
    unmountNativeApp: unmountNativeApp,
    mountAirdropHost: mountAirdropHost,
    onStateChange: onStateChange,
    onServerState: onServerState,
    onFeedback: onFeedback,
    handleBankHistory: handleBankHistory,
    handleGarageList: handleGarageList,
    handleRideState: handleRideState,
    handleAirdropIncoming: handleAirdropIncoming,
    getState: function () { return state; }
  };

  global.KotaPhoneP2C = api;
  bindNewCefEventsOnce();
})(typeof window !== 'undefined' ? window : globalThis);
