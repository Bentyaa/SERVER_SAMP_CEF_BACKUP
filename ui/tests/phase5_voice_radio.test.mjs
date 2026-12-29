import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, '..', '..');

const read = (rel) => fs.readFileSync(path.join(repoRoot, rel), 'utf8');

test('P5-01: Radio HT CEF page obeys EVOSTATE UI rules (0 innerHTML, 0 backdrop-filter, 0 infinite)', () => {
  const html = read('ui/src/pages/radio/index.html');
  const css = read('ui/src/pages/radio/radio.css');
  const js = read('ui/src/pages/radio/radio.js');

  assert.equal(/innerHTML/i.test(js), false, 'radio.js dilarang memakai innerHTML');
  assert.equal(/backdrop-filter/i.test(css), false, 'radio.css dilarang memakai backdrop-filter');
  assert.equal(/@keyframes|infinite/i.test(css), false, 'radio.css dilarang memakai animasi infinite');
  assert.ok(html.includes('id="radioFreqDisplay"'));
  assert.ok(html.includes('id="btnTogglePower"'));
  assert.ok(html.includes('id="btnToggleMute"'));
  assert.ok(js.includes("emitCef('radio:ui_ready')"));
  assert.ok(js.includes("onCef('radio:state'"));
});

test('P5-02: Pawn config, cef_bridge, and voice_system wire BROWSER_ID_RADIO = 1029 cleanly', () => {
  const cfg = read('server/src/core/config.inc');
  const bridge = read('server/src/cef/cef_bridge.inc');
  const voice = read('server/src/voice/voice_system.inc');

  assert.ok(cfg.includes('#define BROWSER_ID_RADIO            1029'));
  assert.ok(cfg.includes('http://cef/rp_ui/pages/radio/index.html'));
  assert.ok(bridge.includes('CefBridge_OpenRadio'));
  assert.ok(bridge.includes('CefBridge_CloseRadio'));
  assert.ok(voice.includes('hud:voiceState'));
  assert.ok(voice.includes('VOICE_RADIO_FACTION_BASE'));
  assert.ok(voice.includes('#if defined _sampvoice_included'));
});

test('P5-03: HUD includes hud:voiceState listener and compact voice indicator pill', () => {
  const hudHtml = read('ui/src/pages/hud/index.html');
  const hudJs = read('ui/src/pages/hud/hud.js');
  const hudCss = read('ui/src/pages/hud/css/style.css');

  assert.ok(hudHtml.includes('id="kirp-voice-pill"'));
  assert.ok(hudJs.includes("onCef('hud:voiceState'"));
  assert.ok(hudCss.includes('.kirp-voice-pill'));
});
