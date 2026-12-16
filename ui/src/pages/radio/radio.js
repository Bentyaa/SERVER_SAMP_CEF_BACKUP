import { emitCef, onCef } from '../../bridge/cef-bridge.js';

const DOM = {
  statusBadge: document.getElementById('radioStatusBadge'),
  screen: document.getElementById('radioScreen'),
  modeLabel: document.getElementById('radioModeLabel'),
  membersLabel: document.getElementById('radioMembersLabel'),
  freqDisplay: document.getElementById('radioFreqDisplay'),
  muteLabel: document.getElementById('radioMuteLabel'),
  pluginLabel: document.getElementById('radioPluginLabel'),
  freqInput: document.getElementById('radioFreqInput'),
  btnClose: document.getElementById('btnCloseRadio'),
  btnTune: document.getElementById('btnTuneFreq'),
  btnPower: document.getElementById('btnTogglePower'),
  btnMute: document.getElementById('btnToggleMute'),
  btnDisconnect: document.getElementById('btnDisconnectFreq'),
  rangeButtons: Array.from(document.querySelectorAll('.radio-chip[data-range]')),
  presetButtons: Array.from(document.querySelectorAll('.radio-preset[data-freq]')),
};

let state = {
  power: false,
  freq: 0,
  members: 0,
  muted: false,
  range: 1,
  rangeLabel: 'Normal (15m)',
  factionId: 0,
  pluginReady: false,
};

function render() {
  DOM.statusBadge.textContent = state.power ? 'ON' : 'OFF';
  DOM.statusBadge.classList.toggle('is-on', state.power);
  DOM.screen.classList.toggle('is-off', !state.power);

  DOM.modeLabel.textContent = String(state.rangeLabel || 'Normal (15m)').toUpperCase();
  DOM.membersLabel.textContent = `${state.members || 0} TERHUBUNG`;
  DOM.freqDisplay.textContent = state.power && state.freq > 0 ? String(state.freq) : '---';
  DOM.muteLabel.textContent = state.muted ? 'MIC DIBISUKAN' : 'MIC AKTIF';
  DOM.pluginLabel.textContent = state.pluginReady ? 'SAMPVOICE LIVE' : 'MODE FALLBACK';

  DOM.btnPower.textContent = state.power ? 'Daya: ON' : 'Daya: OFF';
  DOM.btnPower.classList.toggle('is-on', state.power);

  DOM.btnMute.textContent = state.muted ? 'Aktifkan Mic' : 'Bisukan Mic';
  DOM.btnMute.classList.toggle('is-muted', state.muted);

  for (const btn of DOM.rangeButtons) {
    const r = Number.parseInt(btn.dataset.range || '1', 10);
    btn.classList.toggle('is-active', r === state.range);
  }
}

function sendAction(action, value = 0) {
  emitCef('radio:action', action, Number.parseInt(String(value), 10) || 0);
}

function tuneFromInput() {
  const n = Number.parseInt(DOM.freqInput.value, 10);
  if (!Number.isInteger(n) || n < 1 || n > 999) {
    DOM.freqInput.focus();
    return;
  }
  sendAction('freq', n);
}

DOM.btnClose.addEventListener('click', () => emitCef('radio:close'));
DOM.btnTune.addEventListener('click', tuneFromInput);
DOM.freqInput.addEventListener('keydown', (ev) => {
  if (ev.key === 'Enter') {
    ev.preventDefault();
    tuneFromInput();
  }
});

DOM.btnPower.addEventListener('click', () => sendAction('power', state.power ? 0 : 1));
DOM.btnMute.addEventListener('click', () => sendAction('mute', 0));
DOM.btnDisconnect.addEventListener('click', () => sendAction('disconnect', 0));

for (const btn of DOM.rangeButtons) {
  btn.addEventListener('click', () => {
    sendAction('range', Number.parseInt(btn.dataset.range || '1', 10));
  });
}

for (const btn of DOM.presetButtons) {
  btn.addEventListener('click', () => {
    const f = Number.parseInt(btn.dataset.freq || '1', 10);
    DOM.freqInput.value = String(f);
    sendAction('freq', f);
  });
}

window.addEventListener('keydown', (ev) => {
  if (ev.key === 'Escape') {
    emitCef('radio:close');
  }
});

onCef('radio:state', (rawJson) => {
  try {
    const parsed = typeof rawJson === 'string' ? JSON.parse(rawJson) : rawJson;
    if (parsed && typeof parsed === 'object') {
      state = { ...state, ...parsed };
      if (state.freq > 0) {
        DOM.freqInput.value = String(state.freq);
      }
      render();
    }
  } catch {
    // Abaikan JSON cacat
  }
});

render();
emitCef('radio:ui_ready');
