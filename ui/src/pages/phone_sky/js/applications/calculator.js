/* ==========================================================================
   Calculator Application — Basic, Scientific & History Sheet (Zero eval())
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  var current = '0';
  var stored = null;
  var operator = null;
  var resetNext = false;
  var expression = '';
  var scientific = false;
  var showHistory = false;

  function formatNum(n) {
    if (!isFinite(n)) return 'Error';
    var str = String(Number(n.toFixed(8)));
    return str.length > 12 ? n.toExponential(4) : str;
  }

  function compute(a, b, op) {
    if (op === '+') return a + b;
    if (op === '-') return a - b;
    if (op === '×') return a * b;
    if (op === '÷') return b === 0 ? Infinity : a / b;
    return b;
  }

  function pressKey(k) {
    if (Sky.Audio) Sky.Audio.tap();
    if (k === 'AC') {
      current = '0';
      stored = null;
      operator = null;
      expression = '';
      resetNext = false;
      return;
    }
    if (k === '±') {
      if (current !== '0' && current !== 'Error') {
        current = current.charAt(0) === '-' ? current.slice(1) : '-' + current;
      }
      return;
    }
    if (k === '%') {
      current = formatNum(Number(current) / 100);
      return;
    }
    if (k === 'sin' || k === 'cos' || k === 'sqrt' || k === 'sq' || k === 'pi') {
      var val = Number(current) || 0;
      if (k === 'sin') current = formatNum(Math.sin(val * Math.PI / 180));
      else if (k === 'cos') current = formatNum(Math.cos(val * Math.PI / 180));
      else if (k === 'sqrt') current = val < 0 ? 'Error' : formatNum(Math.sqrt(val));
      else if (k === 'sq') current = formatNum(val * val);
      else if (k === 'pi') current = formatNum(Math.PI);
      resetNext = true;
      return;
    }
    if (k === '+' || k === '-' || k === '×' || k === '÷') {
      var num = Number(current);
      if (stored !== null && operator && !resetNext) {
        stored = compute(stored, num, operator);
        current = formatNum(stored);
      } else {
        stored = num;
      }
      operator = k;
      expression = formatNum(stored) + ' ' + operator;
      resetNext = true;
      return;
    }
    if (k === '=') {
      if (stored === null || !operator) return;
      var rhs = Number(current);
      var out = compute(stored, rhs, operator);
      var fullExpr = formatNum(stored) + ' ' + operator + ' ' + formatNum(rhs);
      var resStr = formatNum(out);
      expression = fullExpr + ' =';
      current = resStr;
      Sky.State.mutate(function (st) {
        st.calcHistory.unshift({ expr: fullExpr, result: resStr });
        if (st.calcHistory.length > 20) st.calcHistory.pop();
      }, 'calc');
      stored = null;
      operator = null;
      resetNext = true;
      return;
    }
    if (k === '.') {
      if (resetNext) { current = '0.'; resetNext = false; return; }
      if (current.indexOf('.') === -1) current += '.';
      return;
    }
    // Digits 0-9
    if (resetNext || current === '0' || current === 'Error') {
      current = k;
      resetNext = false;
    } else if (current.length < 12) {
      current += k;
    }
  }

  function render(container) {
    var history = Sky.State.get().calcHistory || [];

    var historySheet = !showHistory ? '' : (
      '<div class="sky-sheet-backdrop" data-cclose="1">' +
        '<div class="sky-sheet" onclick="event.stopPropagation()">' +
          '<div class="sky-sheet__handle"></div>' +
          '<div class="sky-sheet__header"><span class="sky-sheet__title">History</span><button class="app-icon-btn" data-cclose="1">' + Sky.Icons.ui('close', 16) + '</button></div>' +
          (history.length === 0
            ? '<div class="sky-empty-state"><p>Belum ada riwayat perhitungan.</p></div>'
            : '<div class="sky-card scroll-y" style="max-height:260px;">' + history.map(function (h) {
                return '<div class="sky-list-row"><div><div style="font-size:12px;color:var(--sky-muted);">' + Sky.State.escapeHtml(h.expr) + '</div><strong class="tabular" style="font-size:18px;">= ' + Sky.State.escapeHtml(h.result) + '</strong></div></div>';
              }).join('') + '</div>') +
        '</div>' +
      '</div>'
    );

    container.innerHTML =
      '<div class="app-shell" style="background:#000;color:#fff;">' +
        '<div class="app-header">' +
          '<button class="springboard-pill-btn" data-cact="history">History</button>' +
          '<button class="springboard-pill-btn" data-cact="sci">' + (scientific ? 'Basic' : 'Scientific') + '</button>' +
        '</div>' +
        '<div class="calc-screen">' +
          '<div class="calc-expr tabular">' + Sky.State.escapeHtml(expression) + '</div>' +
          '<div class="calc-result">' + Sky.State.escapeHtml(current) + '</div>' +
        '</div>' +
        (scientific
          ? '<div class="calc-sci-row">' +
              [['sin', 'sin'], ['cos', 'cos'], ['sqrt', '√'], ['sq', 'x²'], ['pi', 'π']].map(function (item) {
                return '<button class="calc-sci-btn" data-ckey="' + item[0] + '">' + item[1] + '</button>';
              }).join('') +
            '</div>'
          : '') +
        '<div class="calc-grid">' +
          '<button class="calc-btn calc-btn--fn" data-ckey="AC">AC</button>' +
          '<button class="calc-btn calc-btn--fn" data-ckey="±">±</button>' +
          '<button class="calc-btn calc-btn--fn" data-ckey="%">%</button>' +
          '<button class="calc-btn calc-btn--op" data-ckey="÷">÷</button>' +
          '<button class="calc-btn" data-ckey="7">7</button>' +
          '<button class="calc-btn" data-ckey="8">8</button>' +
          '<button class="calc-btn" data-ckey="9">9</button>' +
          '<button class="calc-btn calc-btn--op" data-ckey="×">×</button>' +
          '<button class="calc-btn" data-ckey="4">4</button>' +
          '<button class="calc-btn" data-ckey="5">5</button>' +
          '<button class="calc-btn" data-ckey="6">6</button>' +
          '<button class="calc-btn calc-btn--op" data-ckey="-">−</button>' +
          '<button class="calc-btn" data-ckey="1">1</button>' +
          '<button class="calc-btn" data-ckey="2">2</button>' +
          '<button class="calc-btn" data-ckey="3">3</button>' +
          '<button class="calc-btn calc-btn--op" data-ckey="+">+</button>' +
          '<button class="calc-btn calc-btn--zero" data-ckey="0">0</button>' +
          '<button class="calc-btn" data-ckey=".">.</button>' +
          '<button class="calc-btn calc-btn--op" data-ckey="=">=</button>' +
        '</div>' +
        historySheet +
      '</div>';

    container.onclick = function (e) {
      if (e.target.closest('[data-cclose]')) { showHistory = false; render(container); return; }
      var act = e.target.closest('[data-cact]');
      if (act) {
        var a = act.getAttribute('data-cact');
        if (a === 'sci') scientific = !scientific;
        else if (a === 'history') showHistory = true;
        render(container);
        return;
      }
      var k = e.target.closest('[data-ckey]');
      if (k) {
        pressKey(k.getAttribute('data-ckey'));
        render(container);
      }
    };
  }

  Sky.Router.register('calculator', { render: render });
})(window);
