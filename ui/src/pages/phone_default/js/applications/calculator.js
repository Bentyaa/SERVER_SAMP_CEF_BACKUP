/**
 * iOS Dark Calculator Application (Figma Calculator 1:1814)
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});
  var display = '0';
  var storedValue = null;
  var pendingOp = null;
  var resetNext = false;

  function compute(a, b, op) {
    if (op === '+') return a + b;
    if (op === '-') return a - b;
    if (op === '*') return a * b;
    if (op === '/') return b === 0 ? 'Error' : a / b;
    return b;
  }

  function formatDisplay(val) {
    if (val === 'Error') return 'Error';
    var num = Number(val);
    if (!isFinite(num)) return 'Error';
    var str = String(Number(num.toPrecision(9)));
    return str.length > 10 ? num.toExponential(4) : str;
  }

  function press(key) {
    if (key === 'AC') {
      display = '0';
      storedValue = null;
      pendingOp = null;
      resetNext = false;
      return;
    }
    if (key === 'sign') {
      if (display !== '0' && display !== 'Error') {
        display = display.charAt(0) === '-' ? display.slice(1) : '-' + display;
      }
      return;
    }
    if (key === '%') {
      display = formatDisplay(Number(display) / 100);
      return;
    }
    if (key === '+' || key === '-' || key === '*' || key === '/') {
      var current = Number(display);
      if (storedValue !== null && pendingOp && !resetNext) {
        var res = compute(storedValue, current, pendingOp);
        display = formatDisplay(res);
        storedValue = res === 'Error' ? null : Number(res);
      } else {
        storedValue = current;
      }
      pendingOp = key;
      resetNext = true;
      return;
    }
    if (key === '=') {
      if (pendingOp && storedValue !== null) {
        var result = compute(storedValue, Number(display), pendingOp);
        display = formatDisplay(result);
        storedValue = null;
        pendingOp = null;
        resetNext = true;
      }
      return;
    }
    if (key === '.') {
      if (resetNext) {
        display = '0.';
        resetNext = false;
      } else if (display.indexOf('.') === -1) {
        display += '.';
      }
      return;
    }
    // Digit
    if (resetNext || display === '0' || display === 'Error') {
      display = key;
      resetNext = false;
    } else if (display.length < 10) {
      display += key;
    }
  }

  function renderCalculator(container) {
    var clearLabel = display === '0' && storedValue === null ? 'AC' : 'C';
    var buttons = [
      { k: 'AC', label: clearLabel, cls: 'fn' },
      { k: 'sign', label: '+/-', cls: 'fn' },
      { k: '%', label: '%', cls: 'fn' },
      { k: '/', label: '÷', cls: 'op' },
      { k: '7', label: '7', cls: 'num' },
      { k: '8', label: '8', cls: 'num' },
      { k: '9', label: '9', cls: 'num' },
      { k: '*', label: '×', cls: 'op' },
      { k: '4', label: '4', cls: 'num' },
      { k: '5', label: '5', cls: 'num' },
      { k: '6', label: '6', cls: 'num' },
      { k: '-', label: '−', cls: 'op' },
      { k: '1', label: '1', cls: 'num' },
      { k: '2', label: '2', cls: 'num' },
      { k: '3', label: '3', cls: 'num' },
      { k: '+', label: '+', cls: 'op' },
      { k: '0', label: '0', cls: 'num zero' },
      { k: '.', label: ',', cls: 'num' },
      { k: '=', label: '=', cls: 'op' }
    ];

    var displayShown = display.replace('.', ',');
    var fontSize = displayShown.length > 7 ? '50px' : (displayShown.length > 5 ? '62px' : '74px');

    container.innerHTML =
      '<section class="app-screen anim-app-open">' +
        '<div class="calc-screen">' +
          '<div class="calc-display" style="font-size:' + fontSize + '">' + NS.Format.escapeHtml(displayShown) + '</div>' +
          '<div class="calc-grid">' +
            buttons.map(function (b) {
              var active = b.cls === 'op' && pendingOp === b.k && resetNext ? ' is-active' : '';
              return '<button type="button" class="calc-btn ' + b.cls + active + '" data-calc="' + b.k + '">' + b.label + '</button>';
            }).join('') +
          '</div>' +
        '</div>' +
      '</section>';

    container.querySelectorAll('[data-calc]').forEach(function (btn) {
      btn.addEventListener('click', function () {
        press(btn.getAttribute('data-calc'));
        NS.Router.refresh();
      });
    });
  }

  NS.Router.register('calculator', { render: renderCalculator });
})(window);
