/* ==========================================================================
   Mock Development Adapter (Active Automatically Outside SA-MP CEF Client)
   Simulates server responses & renders non-intrusive Dev Simulator Bar.
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function createMockAdapter() {
    var handlers = {};
    var logs = [];
    var logEl = null;

    function pushLog(dir, eventName, data) {
      var now = new Date();
      var ts = String(now.getHours()).padStart(2, '0') + ':' +
               String(now.getMinutes()).padStart(2, '0') + ':' +
               String(now.getSeconds()).padStart(2, '0');
      var summary = typeof data === 'object' ? JSON.stringify(data) : String(data === undefined ? '' : data);
      if (summary.length > 54) summary = summary.slice(0, 54) + '…';
      logs.unshift('[' + ts + '] ' + dir + ' ' + eventName + (summary ? ' ' + summary : ''));
      if (logs.length > 18) logs.pop();
      if (logEl) {
        logEl.textContent = logs.join('\n');
      }
    }

    function dispatch(eventName, payload) {
      pushLog('IN ', eventName, payload);
      var list = handlers[eventName] || [];
      for (var i = 0; i < list.length; i++) {
        try {
          list[i](payload);
        } catch (err) {
          console.error('[MockAdapter] Handler error for ' + eventName, err);
        }
      }
    }

    function handleOutbound(eventName, payload) {
      pushLog('OUT', eventName, payload);

      // Simulate realistic server responses for asynchronous actions
      if (eventName === 'phone:bank:transfer') {
        global.setTimeout(function () {
          var state = Sky.State.get();
          var amount = Number(payload.amount);
          if (!payload.recipientAccount || payload.recipientAccount.trim().length < 4) {
            dispatch('phone:bank:transferResult', { ok: false, message: 'Nomor rekening tujuan tidak valid.' });
            return;
          }
          if (!amount || amount <= 0) {
            dispatch('phone:bank:transferResult', { ok: false, message: 'Nominal transfer harus lebih dari $0.' });
            return;
          }
          if (amount > state.banking.balance) {
            dispatch('phone:bank:transferResult', { ok: false, message: 'Saldo rekening tidak mencukupi.' });
            return;
          }
          var newBalance = state.banking.balance - amount;
          var tx = {
            id: 'tx-' + Date.now(),
            title: 'Transfer to ' + (payload.recipientName || payload.recipientAccount),
            counterparty: payload.recipientName || payload.recipientAccount,
            account: payload.recipientAccount,
            amount: -amount,
            type: 'expense',
            category: 'Transfer',
            timestamp: 'Just now',
            note: payload.note || 'Sky Bank Transfer'
          };
          dispatch('phone:bank:transferResult', {
            ok: true,
            message: 'Transfer $' + amount.toLocaleString() + ' berhasil (Mock).',
            newBalance: newBalance,
            transaction: tx
          });
        }, 420);
      } else if (eventName === 'phone:call:start') {
        global.setTimeout(function () {
          var active = Sky.State.get().activeCall;
          if (active && active.status === 'dialing') {
            dispatch('phone:call:connected', { callId: active.callId, startedAt: Date.now() });
          }
        }, 1600);
      } else if (eventName === 'phone:sms:send') {
        // Optional simulated auto-reply when texting Raka
        if (payload && payload.number === '555-0192') {
          global.setTimeout(function () {
            dispatch('phone:sms:received', {
              id: 'm-' + Date.now(),
              number: '555-0192',
              name: 'Raka Wijaya',
              text: 'Oke siap bro, ditunggu di bengkel Idlewood ya!',
              timestamp: Sky.State.formatClock()
            });
          }, 2200);
        }
      } else if (eventName === 'phone:gps:setWaypoint') {
        dispatch('phone:notify', {
          appId: 'maps',
          title: 'GPS Waypoint Set',
          body: 'Rute diarahkan ke ' + (payload.label || 'Koordinat') + ' (Mock CEF).'
        });
      } else if (eventName === 'phone:radio:connect') {
        global.setTimeout(function () {
          var freq = parseFloat(payload.frequency);
          if (isNaN(freq) || freq < 0.1 || freq > 999.9) {
            dispatch('phone:radio:sync', { ok: false, error: 'Frekuensi harus antara 0.1 – 999.9 MHz.' });
            return;
          }
          dispatch('phone:radio:sync', {
            ok: true,
            connected: true,
            frequency: freq.toFixed(1),
            members: [
              { id: 'rm-1', name: 'Bima Santoso', callsign: 'LOG-01', talking: false },
              { id: 'rm-2', name: 'Raka Wijaya', callsign: 'MECH-07', talking: true },
              { id: 'rm-3', name: Sky.State.get().device.ownerName, callsign: payload.callsign || 'SKY-14', talking: false }
            ]
          });
        }, 280);
      }
    }

    function mountSimulatorBar() {
      if (document.getElementById('dev-sim-bar')) return;
      document.body.classList.add('is-preview-mode');

      var bar = document.createElement('aside');
      bar.id = 'dev-sim-bar';
      bar.className = 'dev-sim-bar';
      bar.innerHTML =
        '<div class="dev-sim-bar__head">' +
          '<strong>SA-MP CEF Simulator</strong>' +
          '<span class="dev-sim-bar__badge">Mock Mode</span>' +
        '</div>' +
        '<div style="color:rgba(255,255,255,0.65);font-size:11px;line-height:1.35;">' +
          'Browser preview aktif. Data menggunakan mock lokal (bukan server SA-MP).' +
        '</div>' +
        '<div class="dev-sim-bar__grid">' +
          '<button class="dev-sim-bar__btn" data-sim="toggle">Show / Hide</button>' +
          '<button class="dev-sim-bar__btn" data-sim="call">Incoming Call</button>' +
          '<button class="dev-sim-bar__btn" data-sim="sms">Incoming SMS</button>' +
          '<button class="dev-sim-bar__btn" data-sim="bank">+ Paycheck</button>' +
          '<button class="dev-sim-bar__btn" data-sim="notify">Push Alert</button>' +
          '<button class="dev-sim-bar__btn" data-sim="perf">Perf Mode</button>' +
        '</div>' +
        '<div class="dev-sim-bar__log" id="dev-sim-log">Ready — awaiting events...</div>';

      document.body.appendChild(bar);
      logEl = bar.querySelector('#dev-sim-log');

      bar.addEventListener('click', function (e) {
        var btn = e.target.closest('[data-sim]');
        if (!btn) return;
        var act = btn.getAttribute('data-sim');
        if (act === 'toggle') {
          var vis = Sky.State.get().visible;
          dispatch('phone:visibility', !vis);
        } else if (act === 'call') {
          dispatch('phone:call:incoming', {
            callId: 'call-' + Date.now(),
            number: '555-0134',
            name: 'Nadia Kusuma'
          });
        } else if (act === 'sms') {
          dispatch('phone:sms:received', {
            id: 'm-' + Date.now(),
            number: '555-0177',
            name: 'Bima Santoso',
            text: 'Posisi di mana bro? Truk udah siap di Ocean Docks.',
            timestamp: Sky.State.formatClock()
          });
        } else if (act === 'bank') {
          var cur = Sky.State.get().banking.balance;
          var bonus = 2500;
          dispatch('phone:bank:update', {
            balance: cur + bonus,
            transaction: {
              id: 'tx-' + Date.now(),
              title: 'Paycheck Bonus — LS Gov',
              counterparty: 'LS Treasury',
              account: 'LS-0001-0000',
              amount: bonus,
              type: 'income',
              category: 'Salary',
              timestamp: 'Just now',
              note: 'Simulasi dana masuk SA-MP CEF'
            }
          });
          dispatch('phone:notify', {
            appId: 'banking',
            title: 'Sky Bank',
            body: 'Dana masuk +$2,500 ke rekening Anda.'
          });
        } else if (act === 'notify') {
          dispatch('phone:notify', {
            appId: 'weather',
            title: 'San Andreas Weather',
            body: 'Peringatan angin kencang di sekitar Mount Chiliad.'
          });
        } else if (act === 'perf') {
          var curPerf = Sky.State.get().settings.performanceMode;
          Sky.State.updateSettings({ performanceMode: !curPerf });
          pushLog('SYS', 'performanceMode', !curPerf);
        }
      });
    }

    return {
      name: 'mock',
      runtimeMode: 'mock-browser',
      isAvailable: function () { return true; },
      initUi: mountSimulatorBar,
      on: function (eventName, cb) {
        if (!handlers[eventName]) handlers[eventName] = [];
        handlers[eventName].push(cb);
      },
      emit: function (eventName, payload) {
        handleOutbound(eventName, payload);
      },
      simulate: dispatch
    };
  }

  Sky.createMockAdapter = createMockAdapter;
})(window);
