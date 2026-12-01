/**
 * Offline Sound & Haptic Cue Engine (100% Web Audio API — Zero External Audio Files)
 */
(function (global) {
    'use strict';

    let audioCtx = null;

    function getCtx() {
        if (!audioCtx) {
            const AudioCtx = global.AudioContext || global.webkitAudioContext;
            if (AudioCtx) audioCtx = new AudioCtx();
        }
        if (audioCtx && audioCtx.state === 'suspended') {
            audioCtx.resume().catch(function () {});
        }
        return audioCtx;
    }

    function getVolume() {
        const state = global.SDPhoneState ? global.SDPhoneState.get() : null;
        if (!state || !state.settings) return 0.5;
        if (state.settings.silent || state.settings.dnd) return 0;
        return Math.max(0, Math.min(1, (state.settings.volume || 70) / 100));
    }

    function playTone(freq, durationSec, type, gainScale) {
        const vol = getVolume();
        if (vol <= 0) return;
        const ctx = getCtx();
        if (!ctx) return;
        try {
            const osc = ctx.createOscillator();
            const gain = ctx.createGain();
            osc.type = type || 'sine';
            osc.frequency.value = freq;
            const now = ctx.currentTime;
            gain.gain.setValueAtTime(0.0001, now);
            gain.gain.exponentialRampToValueAtTime(0.18 * vol * (gainScale || 1), now + 0.01);
            gain.gain.exponentialRampToValueAtTime(0.0001, now + durationSec);
            osc.connect(gain);
            gain.connect(ctx.destination);
            osc.start(now);
            osc.stop(now + durationSec + 0.02);
        } catch (_err) {}
    }

    const DTMF = {
        '1': [697, 1209], '2': [697, 1336], '3': [697, 1477],
        '4': [770, 1209], '5': [770, 1336], '6': [770, 1477],
        '7': [852, 1209], '8': [852, 1336], '9': [852, 1477],
        '*': [941, 1209], '0': [941, 1336], '#': [941, 1477]
    };

    function playDtmf(key) {
        const pair = DTMF[String(key)];
        if (!pair) return;
        playTone(pair[0], 0.11, 'sine', 0.45);
        playTone(pair[1], 0.11, 'sine', 0.45);
    }

    function playNotification() {
        playTone(880, 0.12, 'sine', 0.5);
        global.setTimeout(function () { playTone(1174, 0.18, 'sine', 0.5); }, 95);
    }

    function playShutter() {
        playTone(1200, 0.05, 'triangle', 0.4);
    }

    function playTap() {
        playTone(620, 0.035, 'triangle', 0.2);
    }

    function playRingPulse() {
        playTone(587.33, 0.18, 'sine', 0.55);
        global.setTimeout(function () { playTone(783.99, 0.22, 'sine', 0.55); }, 160);
        global.setTimeout(function () { playTone(1046.5, 0.30, 'sine', 0.45); }, 340);
    }

    global.SDPhoneSound = {
        playDtmf: playDtmf,
        playNotification: playNotification,
        playShutter: playShutter,
        playTap: playTap,
        playRingPulse: playRingPulse
    };
})(window);
