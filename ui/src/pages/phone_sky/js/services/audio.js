/* ==========================================================================
   Offline Procedural Audio Engine (Web Audio API — Zero External Audio Files)
   Respects Mute, Volume, and Airplane/Focus states safely in CEF.
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});
  var ctx = null;
  var ringInterval = null;

  function ensureContext() {
    if (ctx) {
      if (ctx.state === 'suspended') {
        try { ctx.resume(); } catch (e) {}
      }
      return ctx;
    }
    var AudioCtx = global.AudioContext || global.webkitAudioContext;
    if (!AudioCtx) return null;
    try {
      ctx = new AudioCtx();
    } catch (e) {
      ctx = null;
    }
    return ctx;
  }

  function getGainLevel(base) {
    if (!Sky.State) return base;
    var s = Sky.State.get().settings;
    if (s.muted) return 0;
    return base * Math.max(0, Math.min(1, (s.volume || 70) / 100));
  }

  function playTone(freq, duration, type, gainScale, delay) {
    var level = getGainLevel(gainScale || 0.08);
    if (level <= 0.001) return;
    var ac = ensureContext();
    if (!ac) return;
    try {
      var now = ac.currentTime + (delay || 0);
      var osc = ac.createOscillator();
      var gain = ac.createGain();
      osc.type = type || 'sine';
      osc.frequency.setValueAtTime(freq, now);
      gain.gain.setValueAtTime(0.0001, now);
      gain.gain.exponentialRampToValueAtTime(level, now + 0.015);
      gain.gain.exponentialRampToValueAtTime(0.0001, now + duration);
      osc.connect(gain);
      gain.connect(ac.destination);
      osc.start(now);
      osc.stop(now + duration + 0.02);
    } catch (e) {}
  }

  Sky.Audio = {
    tap: function () {
      playTone(620, 0.035, 'triangle', 0.035, 0);
    },
    lock: function () {
      playTone(420, 0.05, 'sine', 0.05, 0);
      playTone(300, 0.06, 'sine', 0.04, 0.04);
    },
    shutter: function () {
      playTone(1200, 0.03, 'square', 0.04, 0);
      playTone(480, 0.05, 'triangle', 0.05, 0.035);
    },
    notify: function () {
      var s = Sky.State ? Sky.State.get().settings : {};
      if (s.focusMode) return;
      playTone(880, 0.14, 'sine', 0.07, 0);
      playTone(1174.66, 0.22, 'sine', 0.07, 0.11);
    },
    error: function () {
      playTone(220, 0.12, 'sawtooth', 0.045, 0);
      playTone(180, 0.16, 'sawtooth', 0.045, 0.1);
    },
    dialKey: function (digit) {
      var map = { '1': 697, '2': 740, '3': 784, '4': 830, '5': 880, '6': 932, '7': 988, '8': 1046, '9': 1108, '*': 620, '0': 659, '#': 1175 };
      playTone(map[digit] || 800, 0.07, 'sine', 0.05, 0);
    },
    startRingtone: function () {
      this.stopRingtone();
      var pulse = function () {
        playTone(784, 0.18, 'sine', 0.08, 0);
        playTone(987.77, 0.18, 'sine', 0.08, 0.19);
        playTone(1174.66, 0.28, 'sine', 0.08, 0.38);
      };
      pulse();
      ringInterval = global.setInterval(pulse, 2200);
    },
    stopRingtone: function () {
      if (ringInterval) {
        global.clearInterval(ringInterval);
        ringInterval = null;
      }
    }
  };
})(window);
