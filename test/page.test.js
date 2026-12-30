// Run: npm test. Runs the built settings page against a stub DOM and checks
// the preview draws and the message the watch gets.
var assert = require('assert');
var vm = require('vm');
var execSync = require('child_process').execSync;
var config = require('../src/pkjs/config');

// Message: ints, defaults filled in
var msg = config.toMessage(config.withDefaults({ SLOT_TL: '4', SCHEME: 3, UNITS: 1 }));
assert.deepStrictEqual(msg, { SLOT_TL: 4, SLOT_TR: 2, SLOT_BL: 3, SLOT_BR: 4, CENTER_T: 14, CENTER_L: 10, CENTER_R: 12, CENTER_B: 6,
  SCHEME: 3, UNITS: 1, STEP_GOAL: 10000, SECONDS: 0, SWEEP: 0, SHAKE_HIDE: 0, SAVER: 0, SQUARE: 0, LANG: 0, WEEK_START: 0, JOIN: 0, BG_COLOR: 0xC0, ACCENT_COLOR: 0xF8, HANDS: 0, MINUTE_HANDS: 0, RING: 11, BAND_COLOR: 0, NIGHT_COLOR: 0, HAND_COLOR: 0, MINUTE_COLOR: 0, SECOND_COLOR: 0,
  SLOT_RING: 0, ZONE_TL: 0, ZONE_TR: 0, ZONE_BL: 0, ZONE_BR: 0, ZONE_T: 0, ZONE_L: 0, ZONE_R: 0, ZONE_B: 0, ZONE_RING: 0,
  TEXT_TL: '', TEXT_TR: '', TEXT_BL: '', TEXT_BR: '', TEXT_T: 'PB', TEXT_L: '', TEXT_R: '', TEXT_B: '', TEXT_RING: '' });
// The ring complication: its text up to 24, its zone, date and countdown like a corner's; not sent to the Time and Time Round
msg = config.toMessage(config.withDefaults({ SLOT_RING: 32, ZONE_RING: 'PST', TEXT_RING: 'x' }));
assert.ok(msg.SLOT_RING === 32 && msg.ZONE_RING === -480 && msg.TEXT_RING === 'PST', 'ring time zone');
assert.strictEqual(config.withDefaults({ TEXT_RING: 'abcdefghijklmnopqrstuvwxyz' }).TEXT_RING, 'abcdefghijklmnopqrstuvwxyz');
assert.strictEqual(config.withDefaults({ TEXT_RING: 'Lunch with the whole team at the new place downtown' }).TEXT_RING, 'Lunch with the whole team at the new...', 'ring text: 40 at most, a cut one ending in ...');
assert.strictEqual(config.cleanCut('ééééé', 6), 'é...', 'cut by bytes: an accent counts twice');
msg = config.toMessage(config.withDefaults({ SLOT_RING: 6, DATE_RING: 3 }), 'basalt');
assert.ok(!('SLOT_RING' in msg) && !('TEXT_RING' in msg) && !('ZONE_RING' in msg), 'no ring on basalt');
assert.strictEqual(config.toMessage(config.withDefaults({ SLOT_RING: 6, DATE_RING: 3 }), 'diorite').ZONE_RING, 3, 'ring date format');
// Time zone: the watch gets the offset, and the name as the text of a place showing it; an unknown zone is UTC
msg = config.toMessage(config.withDefaults({ SLOT_TL: 32, ZONE_TL: 'PST', TEXT_TL: 'mine', CENTER_T: 32, ZONE_T: 'CST-CN', CENTER_B: 0, ZONE_B: 'IST', ZONE_L: 'nope' }));
assert.deepStrictEqual([msg.ZONE_TL, msg.TEXT_TL, msg.ZONE_T, msg.TEXT_T, msg.ZONE_B, msg.TEXT_B, msg.ZONE_L], [-480, 'PST', 480, 'CST', 330, '', 0]);
assert.ok(config.ZONES.every(function (z) { return z.name.length <= 4 && config.zone(z.value) === z; }), 'zone names fit a subdial, values are unique');
// Text: only glyphs the watch font has, 12 bytes max; one it lacks loses its accent, or is its base letter
var texts = config.withDefaults({ TEXT_TL: 'Héllo <b>&"x" 12:30 and more', TEXT_B: 'Hello', TEXT_TR: 'Łódź ÉÉÉÉÉÉÉ', TEXT_BR: 'São Ørsted' });
assert.deepStrictEqual([texts.TEXT_TL, texts.TEXT_B, texts.TEXT_TR, texts.TEXT_BR], ['Héllo bx 12', 'Hell', 'Lódz ÉÉÉ', 'São Ørsted']);

// Custom API complications: cleaned on the way in, kept off the settings message
var apis = config.withDefaults({ APIS: [{ url: ' https://x.test/a ', freq: 0.2, type: '2', title: ' Solar power ', header: '{{u}}', text: '{{a}}', min: 5, color: 0xF8 }, { color: 0x12 }, { name: 'KW' }] }).APIS;
assert.deepStrictEqual(apis.slice(0, 2), [{ url: 'https://x.test/a', freq: 1, type: 2, title: 'Solar power', header: '{{u}}', text: '{{a}}', min: '5', max: '100', color: 0xF8 },
  { url: '', freq: 10, type: 0, title: '', header: '', text: '', min: '0', max: '100', color: 0 }], 'a color off the palette is the accent');
assert.deepStrictEqual([apis[2].title, apis[2].header, apis[2].name], ['KW', 'KW', undefined], 'the old name is both');
assert.strictEqual(config.toMessage(config.withDefaults({ APIS: apis })).APIS, undefined);
assert.strictEqual(config.withDefaults({ APIS: new Array(20) }).APIS.length, config.API_MAX);

// Patterns filled from the response; bar and gauge place the first one between min and max
var buildMessage = require('../src/pkjs/api').buildMessage;
var data = { results: { data: { points: [{ value: 1 }, { value: 12.3456, hi: 20 }] } }, on: true };
assert.deepStrictEqual(buildMessage({ type: 2, header: 'KW', text: '{{ results.data.points[1].value }} kW', min: '10', max: '{{results.data.points[1].hi}}' }, 3, data),
  { API_INDEX: 3, API_TYPE: 2, API_NAME: 'KW', API_TEXT: '12.35 kW', API_PCT: 23, API_MIN: '10', API_MAX: '20', API_COLOR: 0 });
assert.strictEqual(buildMessage({ type: 0, header: '', text: 'CO2 {{nope.x}} {{on}} é', min: '0', max: '100' }, 0, data).API_TEXT, 'CO2 -- true é');
assert.strictEqual(buildMessage({ type: 1, header: '', text: '{{results.data.points[0].value}}', min: 'abc', max: '100' }, 0, data).API_PCT, -1, 'min not a number');
assert.strictEqual(buildMessage({ type: 1, header: '', text: '{{results.data.points[0].value}}', min: '-50000', max: '2' }, 0, data).API_MIN, '-50k');
assert.deepStrictEqual(buildMessage({ type: 1, header: 'X', text: '{{a}}', min: '0', max: '1' }, 1, null),
  { API_INDEX: 1, API_TYPE: 1, API_NAME: 'X', API_TEXT: '--', API_PCT: -1, API_MIN: '', API_MAX: '', API_COLOR: 0 }, 'no response');
var long = buildMessage({ type: 0, header: '{{unit}}!', text: 'Living room {{results.data.points[1].value}} ppm, the sensor by the window' }, 0, { unit: 'kWh/d', results: data.results });
assert.deepStrictEqual([long.API_NAME, long.API_TEXT], ['kWh/', 'Living room 12.35 ppm, the sensor by...'], 'header pattern, 4 characters; text 40, a cut one ending in ...');
assert.strictEqual(buildMessage({ type: 0, header: '{{unit}}', text: '' }, 0, null).API_NAME, '--', 'header pattern, no response');

assert.deepStrictEqual([config.withDefaults({ SLOT_TL: 55, CENTER_B: 55 }).SLOT_TL, config.withDefaults({ CENTER_B: 55 }).CENTER_B], [0, 0], 'the retired Next event: none');

// Plugin complications: kept, clamped; the phone's own; a reading's shapes as API messages past the API ones
var plugins = config.withDefaults({ PLUGINS: [{ uuid: 'u', category: 'weather', item: 'location', property: 'temperature', index: -3, type: '1', min: 'x', max: ' 40 ' }] }).PLUGINS;
assert.deepStrictEqual([plugins[0].index, plugins[0].type, plugins[0].min, plugins[0].max], [0, 1, '', '40']);
assert.strictEqual(config.toMessage(config.withDefaults({ PLUGINS: plugins })).PLUGINS, undefined);
var pluginMessage = require('../src/pkjs/plugin').buildMessage;
function reading(r) { return { instances: [{ instanceId: 'a', properties: {} }, { instanceId: 'b', properties: { level: r } }] }; }
var pm = pluginMessage({ property: 'level', index: 1, type: 2, header: 'Phone', min: '', max: '' }, 0,
  reading({ shortText: { text: '64%' }, numericValue: { value: 64, unit: '%', min: 0, max: 200 } }));
assert.deepStrictEqual(pm, { API_INDEX: config.API_MAX, API_TYPE: 2, API_NAME: 'Phone', API_TEXT: '64%', API_PCT: 32, API_MIN: '0', API_MAX: '200', API_COLOR: 0 }, 'gauge: shortText, the plugin\'s range');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 3, header: '', min: '0', max: '200' }, 0, reading({ numericValue: { value: 50 } })).API_PCT, 25, 'sections: placed like bar and gauge');
assert.strictEqual(config.API_TYPES[3], 'Sections');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 1, header: '', min: '', max: '', color: 0xF0 }, 0, null).API_COLOR, 0xF0, 'its color goes to the watch');
assert.strictEqual(config.withDefaults({ PLUGINS: [{ color: 7 }] }).PLUGINS[0].color, 0, 'off the palette: the accent');
var ranged = { instances: [{}, { properties: { level: { numericValue: { value: 15 } }, low: { numericValue: { value: 10 } }, high: { numericValue: { value: 30 } }, name: { shortText: { text: 'x' } } } }] };
var rp = { property: 'level', index: 1, type: 2, header: '', text: '', min: '{{low}}', max: '{{ high }}' };
pm = pluginMessage(rp, 0, ranged);
assert.deepStrictEqual([pm.API_PCT, pm.API_MIN, pm.API_MAX], [25, '10', '30'], 'range from readings');
assert.strictEqual(pluginMessage(Object.assign({}, rp, { max: '{{name}}' }), 0, ranged).API_PCT, -1, 'range end not a number: no range');
assert.deepStrictEqual(require('../src/pkjs/plugin').needs(rp), ['level', 'low', 'high'], 'subscribes to range readings');
assert.deepStrictEqual(config.withDefaults({ PLUGINS: [{ min: '{{low}}', max: '{{high}}' }, { min: '{{low}}', max: '{{high}}' }] }).PLUGINS.map(function (q) { return q.min + q.max; }), ['{{low}}{{high}}', '{{low}}{{high}}'], 'patterns kept');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 1, header: '', min: '0', max: '100' }, 2, reading({ numericValue: { value: 21.456, unit: '°C' } })).API_PCT, 21, 'range set here');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 0, header: '', text: '{{level}}', min: '', max: '' }, 2, reading({ numericValue: { value: 21.456, unit: '°C' } })).API_TEXT, '21.46°C', 'number and unit');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 0, header: '', text: '{{level}}', min: '', max: '' }, 0, reading({ boolean: { value: false } }), i18n_FACE().de).API_TEXT, 'AUS', 'boolean, in the face\'s words');
assert.strictEqual(pluginMessage({ property: 'level', index: 0, type: 0, header: '', text: '{{level}}', min: '', max: '' }, 0, reading({ boolean: { value: true } })).API_TEXT, '--', 'another instance: not there');
assert.strictEqual(pluginMessage({ property: 'level', index: 1, type: 0, header: '', text: '', min: '', max: '' }, 0, reading({ boolean: { value: true } })).API_TEXT, '--', 'Text type, Text empty: nothing, not the reading');
function i18n_FACE() { return require('../src/pkjs/face').FACE; }
// Patterns: the event's time over its name, from one instance's readings
var at = new Date(); at.setHours(9, 5, 0, 0);
var later = new Date(at.getTime() + 2 * 86400000);
function event(when) { return { instances: [{ instanceId: 'e', properties: { name: { shortText: { text: 'Stand-up' } }, starts_at: { timestamp: { value: when.getTime() / 1000 } } } }] }; }
var tpl = { property: 'name', index: 0, type: 0, header: '{{starts_at}}', text: '{{starts_at}} {{ name }} {{nope}}', min: '', max: '' };
pm = pluginMessage(tpl, 0, event(at));
assert.deepStrictEqual([pm.API_NAME, pm.API_TEXT], ['9:05', '9:05 Stand-up --'], 'patterns: today, the time alone; a reading it lacks, --');
pm = pluginMessage(tpl, 0, event(later), i18n_FACE().en);
assert.deepStrictEqual([pm.API_NAME, pm.API_TEXT.slice(0, 8)], ['9:05', i18n_FACE().en.days[later.getDay()] + ' 9:05'], 'another day: its weekday, not in the header');
assert.strictEqual(pluginMessage(tpl, 0, null).API_NAME, '--', 'header pattern, no reading yet');
// The calendar's starts_at has a short text too ("09:05"): :date and :time read its timestamp
var cal = event(later);
cal.instances[0].properties.starts_at.shortText = { text: '09:05' };
pm = pluginMessage({ property: 'name', index: 0, type: 0, header: '{{starts_at:time}}', text: '{{starts_at:date}} - {{ starts_at:time }} {{name}} {{starts_at}}', min: '', max: '' }, 0, cal, i18n_FACE().en);
assert.deepStrictEqual([pm.API_NAME, pm.API_TEXT], ['9:05', i18n_FACE().en.days[later.getDay()] + ' ' + later.getDate() + ' - 9:05 Stand-up 09:05'], ':date and :time; plain, its short text');
assert.strictEqual(config.pluginFill('{{name:date}}', { name: { shortText: { text: 'X' } } }, i18n_FACE().en), 'X', 'no timestamp: :date ignored');
assert.strictEqual(pluginMessage({ property: 'name', index: 0, type: 0, header: 'NEXT EVT', text: '', min: '', max: '' }, 0, null).API_NAME, 'NEXT ', 'fixed header: 5 characters');
// The settings page's peek: the source's first update, its subscription ended, even
// when it answers before subscribeToSource returns
var peek = require('../src/pkjs/plugin').peek, ended = 0, got = [];
global.Pebble = { subscribeToSource: function (req) { req.onData({ instances: [req.limit] }); return { unsubscribe: function () { ended++; } }; } };
peek({ category: 'calendar', item: 'event' }, function (envelope) { got.push(envelope); });
assert.deepStrictEqual([got, ended], [[{ instances: [10] }], 1], 'peek: answered at once, unsubscribed once');
global.Pebble = {};
peek({}, function (envelope) { got.push(envelope); });
assert.strictEqual(got[1], null, 'peek: no plugins, null');

// A chatty plugin: the first reading goes at once, then the last one each minute, and none that is what the watch has
(function () {
  var plugin = require('../src/pkjs/plugin'), texts = [], timers = [], onData, timeout = global.setTimeout;
  var saved = { SLOT_TL: config.PLUGIN_ID, PLUGINS: [{ uuid: 'u', category: 'c', item: 'i', property: 'level', text: '{{level}}' }] };
  global.localStorage = { getItem: function (k) { return k === config.SETTINGS_KEY ? JSON.stringify(saved) : null; }, setItem: function () {}, removeItem: function () {} };
  global.Pebble = {
    subscribeToSource: function (req) { onData = req.onData; return { unsubscribe: function () {} }; },
    sendAppMessage: function (m, ok) { texts.push(m.API_TEXT); ok(); }
  };
  global.setTimeout = function (f) { return timers.push(f); };
  function say(text) { onData({ instances: [{ properties: { level: { shortText: { text: text } } } }] }); }
  plugin.start(true);
  ['1', '2', '3'].forEach(say);
  assert.deepStrictEqual(texts, ['--', '1'], 'plugin: the placeholder, the first reading, the rest held');
  timers.shift()();
  assert.deepStrictEqual(texts, ['--', '1', '3'], 'plugin: the last one when the minute is up');
  ['4', '3'].forEach(say);
  timers.shift()();
  assert.deepStrictEqual([texts.length, timers.length], [3, 0], 'plugin: back to what the watch has, nothing sent');
  say('5');
  assert.strictEqual(texts[3], '5', 'plugin: quiet for a minute, sent at once');
  global.setTimeout = timeout;
  global.Pebble = {};
})();


execSync('node scripts/inline-config.mjs');
delete require.cache[require.resolve('../src/pkjs/page')];
var page = require('../src/pkjs/page');

function el() {
  return { innerHTML: '', textContent: '', value: '', attrs: {}, dataset: {}, style: {}, classList: { add: function () {} },
    children: [], setAttribute: function (k, v) { this.attrs[k] = String(v); }, addEventListener: function () {} };
}
var els, clicks;
var document = {
  getElementById: function (id) {
    if (!els[id]) { els[id] = el(); if (id === 'schemes' || id === 'units') {
      els[id].children = [el(), el(), el(), el()].slice(0, id === 'units' ? 2 : 4);
    }
    }
    return els[id];
  },
  addEventListener: function (type, fn) { if (type === 'click') {
    clicks.push(fn);
  }
  },
  querySelectorAll: function () { return []; }
};
// Runs the page with `state` written in, on a fresh stub DOM; returns its globals.
// The ring is Classic unless it says: most of what follows was written on that dial.
// `now`: the ms its clock stands at, if not the real one's
function load(state, now) {
  if (state.settings && state.settings.RING === undefined) {
    state.settings.RING = 0;
  }
  els = {};
  clicks = [];
  document.documentElement = {};
  var ctx = { document: document, location: { search: '', href: '', hash: '' }, URLSearchParams: URLSearchParams, setInterval: function () {}, Math: Math,
    window: { addEventListener: function () {}, scrollTo: function () {}, pageYOffset: 0 }, history: { back: function () {} } };
  vm.createContext(ctx);
  if (now) {
    vm.runInContext('Date = class extends Date { constructor(...a) { super(...(a.length ? a : [' + now + '])); } };', ctx);
  }
  page.replace('var STATE = null; //$$STATE$$', 'var STATE = ' + JSON.stringify(state) + ';')
    .match(/<script>([\s\S]*?)<\/script>/g).forEach(function (s) { vm.runInContext(s.replace(/<\/?script>/g, ''), ctx); });
  return ctx;
}

// Curved labels are a <textPath> in a <text>: read here as one <text>.
function screen() { return els.screen.innerHTML.replace(/<text><textPath href="#curve\d+" startOffset="50%" text-anchor="middle"/g, '<text').replace(/<\/textPath>/g, ''); }
var ctx = load({ settings: { SLOT_TL: 1, SLOT_TR: 2, SLOT_BL: 3, SLOT_BR: 6, SCHEME: 1, SECONDS: 1 }, platform: 'gabbro' });
var svg = screen();
assert.ok(svg.indexOf('viewBox="0 0 260 260"') > 0, 'gabbro geometry');
assert.ok(svg.indexOf('fill="#ffffff"') > 0, 'white scheme background');
assert.ok(svg.indexOf('>6240</text>') > 0, 'steps label');
assert.ok(svg.indexOf('r="102"') > 0, 'gabbro dial');
assert.ok(/font-size="15.71"[^>]*>21°<\/text>/.test(svg) && svg.split(ctx.ICONS.sun_cloud).length - 1 === 1 && svg.indexOf('stroke="#ffaa00" stroke-width="6"') > 0 &&
  /fill="#555555"[^>]*>19<\/text>/.test(svg) && /fill="#555555"[^>]*>24<\/text>/.test(svg), 'gabbro temp corner: now leads, min and max dimmer around the shaded gauge');
assert.ok(/font-size="15.71"[^>]*>82<tspan font-size="75%">%<\/tspan><\/text>/.test(svg), 'gabbro battery: value leads the bar, its % the small one');
assert.ok(svg.indexOf('>PB</text>') > 0 && svg.indexOf('>290</text>') > 0 && svg.indexOf(ctx.ICONS.sun_cloud) > 0, 'default subdials: text, elevation, weather');
assert.ok(/>(SUN|MON|TUE|WED|THU|FRI|SAT)<\/text>/.test(svg), 'calendar weekday');
assert.ok(svg.indexOf('stroke="#ffaa00" stroke-width="2"') > 0, 'seconds hand');
assert.ok(els.schemes.innerHTML.indexOf('data-scheme="1" aria-pressed="true"') > 0);
assert.strictEqual(els.colors.hidden, true);
assert.strictEqual(els.seconds.attrs['aria-checked'], 'true');
assert.ok(els.freq.value === 30 && els.freq.innerHTML.indexOf('<option value="180">Every 3 hours') > 0 && els['place-now'].textContent === "The phone's location" && els['place-results'].innerHTML === '', 'weather: every 30 minutes, at the phone');
assert.ok(els['sweep-row'].hidden === false && els.sweep.attrs['aria-checked'] === 'false', 'sweep: offered with the seconds hand, off');
assert.ok(els['corners-sum'].textContent === 'Steps \u00B7 Temperature \u00B7 Battery \u00B7 Date' && els['scheme-sum'].textContent === 'White' && els.status.textContent === 'Saved to watch', 'index: current values');
assert.ok(els['weather-sum'].textContent === "Every 30 minutes \u00B7 The phone's location" && els['custom-sum'].textContent === 'None yet');

// Save navigates with the settings as payload
var save = el(); save.id = 'save';
clicks[0]({ target: { closest: function () { return save; } } });
var sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.strictEqual(sent.SCHEME, 1);
assert.strictEqual(sent.SLOT_BR, 6);

// White: a gauge's empty part light gray, off a band; icons a step darker; dark schemes as they were
[[1, '#aaaaaa', '#0055aa'], [0, '#000055', '#55aaff']].forEach(function (v) {
  load({ settings: { SCHEME: v[0], SLOT_TL: 1, SLOT_TR: 57, RING: 11 }, platform: 'emery' });
  assert.ok(screen().indexOf('stroke="' + v[1] + '" stroke-width="6"') > 0 && screen().indexOf('fill="' + v[2] + '"') > 0, 'scheme ' + v[0] + ': track and icon');
});

// Lite: no corners, drawn or offered, sent as none; the dial at its size
ctx = load({ settings: { SLOT_TL: 1, SLOT_TR: 2, SCHEME: 4, HAND_COLOR: 0xF0 }, platform: 'basalt' });
svg = screen();
assert.ok(svg.indexOf('viewBox="0 0 144 168"') > 0 && svg.indexOf('r="66"') > 0 && svg.indexOf('>6240</text>') < 0 && els['corners-row'].hidden === true, 'basalt: no corners');
assert.ok(els.schemes.innerHTML.split('data-scheme=').length - 1 === 5 && els['hand-colors'].hidden === false, 'basalt: colors');
clicks[0]({ target: { closest: function () { return save; } } });
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.SLOT_TL, sent.SLOT_TR, sent.SLOT_BL, sent.SLOT_BR, sent.SCHEME], [0, 0, 0, 0, 4]);
// Black and white: two schemes, no colors to pick; a color scheme becomes the one as light
ctx = load({ settings: { SCHEME: 1, HAND_COLOR: 0xF0, BAND_COLOR: 0xC3, RING: 2 }, platform: 'diorite' });
assert.ok(els.schemes.innerHTML.split('data-scheme=').length - 1 === 2 && els.schemes.innerHTML.indexOf('data-scheme="3" aria-pressed="true"') > 0, 'diorite: two schemes');
assert.ok(els['hand-colors'].hidden === true && els['hand-dots'].hidden === true && els['band-row'].hidden === true && els.colors.hidden === true, 'diorite: no color pickers');
clicks[0]({ target: { closest: function () { return save; } } });
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.SCHEME, sent.HAND_COLOR, sent.BAND_COLOR], [3, 0, 0]);
load({ settings: { SCHEME: 0 }, platform: 'flint' });
assert.ok(els.schemes.innerHTML.indexOf('data-scheme="2" aria-pressed="true"') > 0 && screen().indexOf('viewBox="0 0 144 168"') > 0, 'flint: black is white on black');
// Rectangular ring: offered on the rectangular older watches, rounded rects for the circles, the numerals upright
ctx = load({ settings: { SQUARE: 1, RING: 4 }, platform: 'basalt' });
svg = screen();
assert.ok(els['square-row'].hidden === false && els.square.attrs['aria-checked'] === 'true' && els['ring-sum'].textContent === 'Roman \u00B7 Rectangular', 'basalt: rectangular switch, on');
assert.ok(svg.indexOf('<rect x="6" y="6" width="132" height="156" rx="10" fill="none" stroke="#aaaaaa" stroke-width="2"') > 0 && svg.indexOf('r="66"') < 0 && svg.indexOf('r="38"') > 0, 'rectangular: the dial a rounded rect, the inner circle round');
assert.ok(/y="18" [^>]*transform="rotate\(0 [^>]*>XII<\/text>/.test(svg) && /rotate\(0 [^>]*>VI<\/text>/.test(svg), 'rectangular: roman upright, XII 16px under the top edge');
load({ settings: { SQUARE: 1 }, platform: 'emery' });
assert.ok(els['square-row'].hidden === true && screen().indexOf('r="94"') > 0, 'emery: round, no switch');
load({ settings: { RING: 3 }, platform: 'chalk' });
assert.ok(screen().indexOf('viewBox="0 0 180 180"') > 0 && screen().indexOf('stroke-width="22"') > 0, 'chalk: chronograph band at 88%');

// Hands: outline style in picked colors, fixed in any scheme; picking a scheme resets the colors
ctx = load({ settings: { SCHEME: 1, HANDS: 2, HAND_COLOR: 0xF0, MINUTE_COLOR: 0xC3, SECOND_COLOR: 0xCC, SECONDS: 1 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('fill="#ffffff" stroke="#ff0000" stroke-width="2"/>') > 0 && svg.indexOf('fill="#ffffff" stroke="#0000ff" stroke-width="2"/>') > 0, 'outline hour and minute hands, a color each, the background inside');
assert.ok(svg.indexOf('stroke="#00ff00" stroke-width="2"') > 0 && svg.indexOf('r="5" fill="#00ff00"') > 0, 'seconds hand and pin');
assert.strictEqual(svg.split('stroke="#00ff00" stroke-width="3"').length - 1, 4, '12/3/6/9 notches in the seconds color');
assert.ok(els.hands.innerHTML.indexOf('data-hands="2" aria-pressed="true"') > 0);
var scheme = el(); scheme.dataset.scheme = '2';
clicks[0]({ target: { closest: function () { return scheme; } } });
assert.ok(screen().indexOf('fill="#000000" stroke="#ffffff" stroke-width="2"/>') > 0, 'scheme resets the hand colors, keeps the style');
clicks[0]({ target: { closest: function () { return save; } } });
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.SCHEME, sent.HANDS, sent.HAND_COLOR, sent.MINUTE_COLOR, sent.SECOND_COLOR], [2, 2, 0, 0, 0]);
// Picking an accent takes the seconds color back
ctx = load({ settings: { SCHEME: 4, SECOND_COLOR: 0xCC, HAND_COLOR: 0xF0 }, platform: 'emery' });
var cell = el(); cell.dataset.argb = String(0xC3); cell.parentNode = { dataset: { color: 'ACCENT_COLOR' } };
clicks[0]({ target: { closest: function () { return cell; } } });
clicks[0]({ target: { closest: function () { return save; } } });
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.ACCENT_COLOR, sent.SECOND_COLOR, sent.HAND_COLOR], [0xC3, 0, 0xF0]);

// Pointer and sword hands: a polygon each for hour and minute. Dauphine: two, one shaded. Each 4 more for its outline
[3, 4, 5].forEach(function (style) {
  ctx = load({ settings: { HANDS: style, HAND_COLOR: 0xF0 }, platform: 'emery' });
  svg = screen();
  assert.ok(svg.split('<polygon').length - 1 === (style === 5 ? 20 : 10) && (style !== 5 || /<polygon[^>]*fill="#aa0000"/.test(svg)) && /<polygon[^>]*fill="#ff0000"/.test(svg), 'polygon hands, style ' + style);
  assert.strictEqual(els.hands.innerHTML.match(/data-hands="\d+"/g).join('').replace(/\D/g, ''), '01273456', 'every hand style, Pencil after Outline, None last');
});
// Pencil: a border only, the dial through it; hour and minute, 4 more of each for the outline
load({ settings: { HANDS: 7, HAND_COLOR: 0xF0 }, platform: 'emery' });
assert.deepStrictEqual([/ fill="none" stroke="#ff0000" stroke-width="3"/g, /rx="4.5" transform="[^"]*" fill="none"/g].map(function (re) { return screen().match(re).length; }), [1, 10], 'pencil hands');
// Dauphine on black and white: both halves the same white, no shade to dither
load({ settings: { HANDS: 5 }, platform: 'diorite' });
svg = screen();
assert.ok(svg.split('<polygon').length === 21 && !/<polygon[^>]*fill="#aaaaaa"/.test(svg), 'dauphine solid on black and white');
load({ settings: { HANDS: 5 }, platform: 'basalt' });
assert.ok(/<polygon[^>]*fill="#aaaaaa"/.test(screen()), 'dauphine shaded in color');
// Mixed: a style each; the minute's is the hour's until the switch, which starts from it
ctx = load({ settings: { HANDS: 5, MINUTE_HANDS: 1, HAND_COLOR: 0xF0, MINUTE_COLOR: 0xC3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.split('<polygon').length === 11 && svg.indexOf('stroke="#0000ff" stroke-width="3"') > 0 && !/<polygon[^>]*fill="#0000ff"/.test(svg), 'dauphine hour, line minute');
assert.deepStrictEqual([els['minute-row'].hidden, els['hands-sum'].textContent], [false, 'Dauphine \u00B7 Line'], 'both grids, both named');
load({ settings: { HANDS: 6, MINUTE_HANDS: 1, MINUTE_COLOR: 0xC3 }, platform: 'emery' });
assert.ok(screen().indexOf('stroke="#0000ff" stroke-width="3"') > 0 && screen().indexOf('r="5"') > 0, 'no hour hand: the minute hand and the pin stay');
ctx = load({ settings: { HANDS: 4 }, platform: 'emery' });
assert.strictEqual(els['minute-row'].hidden, true);
var mix = el(), line = el(), press = function (b) { clicks[0]({ target: { closest: function () { return b; } } }); };
mix.id = 'mix';
press(mix);
assert.ok(/data-minute-hands="4" aria-pressed="true"/.test(els['minute-hands'].innerHTML), 'the switch starts from the hour hand');
line.dataset.minuteHands = '0';
press(line);
press(save);
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.HANDS, sent.MINUTE_HANDS], [4, 1], 'Line is 1, not 0');
press(mix);
press(save);
assert.strictEqual(JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1])).MINUTE_HANDS, 0, 'off: the hour hand\'s again');
// The Time and Time Round's inbox (INBOX in ultra-watchface.c) holds every setting with every text full
var full = {};
Object.keys(config.DEFAULTS).forEach(function (k) { if (k.indexOf('TEXT_') === 0) { full[k] = new Array(41).join('x'); } });
[['basalt', 536], ['emery', 640]].forEach(function (p) {
  var m = config.toMessage(config.withDefaults(full), p[0]);
  assert.ok(Object.keys(m).reduce(function (n, k) { return n + 7 + (typeof m[k] === 'string' ? m[k].length + 1 : 4); }, 1) <= p[1], p[0] + ': settings fit the inbox');
});
// None: no hour or minute hand, and no pin; the seconds hand stays if it's on, with its pin
load({ settings: { HANDS: 6, HAND_COLOR: 0xF3, MINUTE_COLOR: 0xC3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('#ff00ff') < 0 && svg.indexOf('#0000ff') < 0 && svg.indexOf('r="5"') < 0, 'no hands, no pin');
load({ settings: { HANDS: 6, SECONDS: 1, SECOND_COLOR: 0xCC }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('stroke="#00ff00" stroke-width="2"') > 0 && svg.indexOf('r="5" fill="#00ff00"') > 0, 'seconds hand and pin without the others');

// Rings: minimal has ticks only and the subdials grown into the larger center; sport a white band,
// 00..55 on it and the accent ring inside, a rim around the minute hand over it
ctx = load({ settings: { RING: 1 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>12</text>') < 0 && svg.indexOf('r="94"') < 0 && svg.indexOf('scale(1.59)') > 0, 'minimal: no numerals or circles, subdials 86/54 the size');
assert.strictEqual(svg.split('stroke="#ffffff" stroke-width="3"').length - 1, 13, 'minimal: 12 hour ticks, and the minute hand');
ctx = load({ settings: { RING: 2, HANDS: 3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="87" fill="none" stroke="#ffffff" stroke-width="22"') > 0 && svg.indexOf('r="74" fill="none" stroke="#ffaa00" stroke-width="4"') > 0, 'sport: band and inset ring');
assert.ok(svg.indexOf('>00</text>') > 0 && svg.indexOf('>55</text>') > 0 && svg.indexOf('>60</text>') < 0, 'sport numerals');
assert.strictEqual(svg.split('<polygon').length - 1, 10, 'sport: the hour and minute hands, 4 rim copies each');
assert.ok(els.rings.innerHTML.indexOf('data-ring="2" aria-pressed="true"') > 0);
load({ settings: { RING: 2, SCHEME: 2, HANDS: 3 }, platform: 'emery' });
assert.strictEqual(screen().split('stroke="#000000" stroke-width="3"').length - 1, 12, 'mono: hour ticks black on the white band');
// Chronograph: the band alone, as wide as sport's with its ring, black on white, 1..12 upright
ctx = load({ settings: { RING: 3, HANDS: 3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="85" fill="none" stroke="#ffffff" stroke-width="26"') > 0 && svg.indexOf('stroke-width="4"') < 0 && svg.indexOf('scale(1.33)') > 0, 'chronograph: wider band, no inset ring, subdials 72/54 the size');
assert.ok(/y="32" font-size="11.43" fill="#000000" transform="rotate\(0 [^>]*>12<\/text>/.test(svg) && svg.indexOf('>00</text>') < 0, 'chronograph: hours, upright, midway between the ticks and the inner edge');
assert.strictEqual(svg.split('stroke="#000000" stroke-width="3"').length - 1, 12, 'chronograph: hour ticks black');
assert.ok(els.rings.innerHTML.split('data-ring=').length - 1 === 12 && els.rings.innerHTML.indexOf('data-ring="3" aria-pressed="true">Chronograph') > 0, 'twelve rings');
// Roman: the classic dial, I..XII turned along it, the bottom half the other way; no band color
ctx = load({ settings: { RING: 4 }, platform: 'emery' });
svg = screen();
assert.ok(/rotate\(360 [^>]*>XII<\/text>/.test(svg) && /rotate\(60 [^>]*>II<\/text>/.test(svg) && /rotate\(360 [^>]*>VI<\/text>/.test(svg) && svg.indexOf('>12</text>') < 0, 'roman numerals');
assert.ok(svg.indexOf('r="94"') > 0 && svg.indexOf('r="54"') > 0 && els['band-row'].hidden, 'roman: the classic dial and inner circle, no band color');

// Tachymeter: 72 seconds and hour ticks, the accent band inside them, 10..60 and six dots on it; the band takes a color
ctx = load({ settings: { RING: 5, HANDS: 6 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="80.5" fill="none" stroke="#ffaa00" stroke-width="17"') > 0 && svg.indexOf('scale(1.33)') > 0 && els['band-row'].hidden === false, 'tachymeter: accent band, the larger center');
assert.ok(/rotate\(360 [^>]*>60<\/text>/.test(svg) && /rotate\(360 [^>]*>30<\/text>/.test(svg) && svg.indexOf('>70</text>') < 0, 'tachymeter numerals');
assert.strictEqual(svg.split('r="2" fill="#000000"').length - 1, 6, 'tachymeter: a dot between the numerals');
assert.strictEqual(svg.split('stroke-width="3"').length - 1, 12, 'tachymeter: hour ticks');
ctx = load({ settings: { RING: 5, BAND_COLOR: 0xC3 }, platform: 'emery' });
assert.ok(screen().indexOf('stroke="#0000ff" stroke-width="17"') > 0 && /fill="#ffffff"[^>]*>60<\/text>/.test(screen()), 'tachymeter: blue band, white numerals');

// Compass: chronograph's band, 72 ticks, the 30s heavy, N E S W upright and 30..330 turned; the band takes a color
ctx = load({ settings: { RING: 6, HANDS: 3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="85" fill="none" stroke="#ffffff" stroke-width="26"') > 0 && svg.indexOf('scale(1.33)') > 0 && els['band-row'].hidden === false, 'compass: band, the larger center');
assert.ok(/rotate\(0 [^>]*>N<\/text>/.test(svg) && /rotate\(0 [^>]*>W<\/text>/.test(svg) && /rotate\(330 [^>]*>330<\/text>/.test(svg) && /rotate\(300 [^>]*>120<\/text>/.test(svg) && svg.indexOf('>360</text>') < 0, 'compass: cardinals upright, degrees turned');
assert.strictEqual(svg.split('stroke="#000000" stroke-width="3"').length - 1, 12, 'compass: 30 degree ticks');
assert.strictEqual(svg.split('stroke="#000000" stroke-width="1"').length - 1, 60, 'compass: 5 degree ticks');

// Dive: tachymeter's accent on the wide band, 14 ticks, 6 bars, 10..50, a triangle; the ring complication takes its place
ctx = load({ settings: { RING: 7, HANDS: 6 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="85" fill="none" stroke="#ffaa00" stroke-width="26"') > 0 && svg.indexOf('scale(1.33)') > 0 && els['band-row'].hidden === false, 'dive: accent band, the larger center');
assert.deepStrictEqual([svg.split('stroke="#000000" stroke-width="1"').length, svg.split('stroke="#000000" stroke-width="4"').length, svg.split('<polygon').length], [13, 7, 2], 'dive: ticks, bars, triangle');
assert.ok(/rotate\(60 [^>]*>10<\/text>/.test(svg) && /rotate\(360 [^>]*>30<\/text>/.test(svg) && svg.indexOf('>60</text>') < 0, 'dive numerals');
load({ settings: { RING: 7, HANDS: 6, SLOT_RING: 14, TEXT_RING: 'Hello' }, platform: 'emery' });
assert.ok(screen().indexOf('<polygon') < 0 && screen().indexOf('>Hello<') > 0, 'dive: no triangle under the ring complication');
// Railroad: two lines, 60 ticks, 1..12 one size, the subdials up to 2px off them; no band color
ctx = load({ settings: { RING: 8, HANDS: 6 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('r="98"') > 0 && svg.indexOf('r="90"') > 0 && svg.indexOf('scale(1.26)') > 0 && els['band-row'].hidden, 'railroad: its lines, subdials 68/54 the size');
assert.strictEqual(svg.match(/font-size="20"[^>]*>\d+<\/text>/g).length, 12, 'railroad: twelve numerals, one size');
// 24-hour: white night over the accent day, 12 numerals and dots, a notch; in mono the night is the background
ctx = load({ settings: { RING: 9, HANDS: 6 }, platform: 'emery' });
svg = screen();
assert.ok(/A85 85 0 1 1 [^>]* stroke="#ffffff" stroke-width="26"/.test(svg) && /<path d="M184.27 125.09A85 85[^>]* stroke="#ffaa00" stroke-width="26"/.test(svg) && els['band-row'].hidden === false, '24-hour: night and day');
assert.ok(svg.indexOf('>24</text>') > 0 && /rotate\(360 [^>]*>12<\/text>/.test(svg) && svg.split('r="2" fill="#000000"').length === 13 && svg.split('<polygon').length === 2, '24-hour: numerals, dots, notch');
// Its halves take a color each; the night the background's color has edges, only its own
assert.ok(els['band-label'].textContent === 'Day' && els['night-row'].hidden === false && svg.split('stroke-width="26"').length === 3, '24-hour: a color for each half');
load({ settings: { RING: 9, HANDS: 6, BAND_COLOR: 0xF0, NIGHT_COLOR: 0xC3 }, platform: 'emery' });
assert.ok(/A85 85 0 1 1 [^>]* stroke="#0000ff" stroke-width="26"/.test(screen()) && /fill="#ffffff"[^>]*>24<\/text>/.test(screen()), '24-hour: blue night, white numerals');
load({ settings: { RING: 9, HANDS: 6, NIGHT_COLOR: 0xC0 }, platform: 'emery' });
assert.strictEqual(screen().split(/A(?:97\.5 97\.5|72\.5 72\.5) 0 1 1 [^>]* stroke="#ffffff" stroke-width="1"/).length, 3, '24-hour: black night, its two edges');
load({ settings: { RING: 9, HANDS: 6, SCHEME: 2 }, platform: 'diorite' });
assert.ok(/fill="#ffffff"[^>]*>24<\/text>/.test(screen()) && /fill="#000000"[^>]*>12<\/text>/.test(screen()), '24-hour, mono: white on black at night, black on white by day');
// The notch stays under the ring complication, at midnight right under it
[['emery', 0], ['diorite', 2]].forEach(function (v) {
  load({ settings: { RING: 9, HANDS: 6, SCHEME: v[1], SLOT_RING: 14, TEXT_RING: 'Hello' }, platform: v[0] }, new Date(2026, 0, 1).getTime());
  assert.strictEqual(screen().split('<polygon').length, v[1] ? 3 : 2, '24-hour: notch under the ring complication, ' + v[0]);
});
// A black night's outer edge stops at the ring complication, the inner one runs on
[['emery', 0], ['diorite', 2]].forEach(function (v) {
  load({ settings: { RING: 9, HANDS: 6, SCHEME: v[1], NIGHT_COLOR: 0xC0, SLOT_RING: 14, TEXT_RING: 'Hello' }, platform: v[0] });
  assert.strictEqual(screen().split('stroke="#ffffff" stroke-width="1"').length - 1, 3, '24-hour: black night under the ring complication, ' + v[0]);
});
// Markers: 8 dots, 3 bars and a triangle, no numerals, no band color; on the rectangular ring too
[{ RING: 10, HANDS: 6 }, { RING: 10, HANDS: 6, SQUARE: 1 }].forEach(function (s) {
  load({ settings: s, platform: s.SQUARE ? 'basalt' : 'emery' });
  assert.ok(screen().split(s.SQUARE ? 'r="3" fill="#ffffff"' : 'r="5" fill="#ffffff"').length === 9 && screen().split('<polygon').length === 5 && screen().indexOf('>12</text>') < 0 && els['band-row'].hidden, 'markers');
});
// Standard, a new install's: 12, 3, 6 and 9, 12 lines, those four's shorter, the larger center, no band color; first in the list; on the rectangular ring too
[{ RING: 11, HANDS: 6 }, { RING: 11, HANDS: 6, SQUARE: 1 }].forEach(function (s) {
  load({ settings: s, platform: s.SQUARE ? 'basalt' : 'emery' });
  svg = screen();
  assert.ok(['12', '3', '6', '9'].every(function (n) { return svg.indexOf('fill="#ffffff" transform="rotate(0 ') > 0 && svg.indexOf('>' + n + '</text>') > 0; }) && svg.indexOf('>1</text>') < 0 && svg.indexOf('<polygon') < 0, 'standard: numerals');
  assert.ok(svg.split('stroke="#ffffff" stroke-width="' + (s.SQUARE ? 2 : 4) + '"').length === 13 && els['band-row'].hidden && els['night-row'].hidden, 'standard: a line at every hour');
});
assert.ok(els.rings.innerHTML.indexOf('data-ring="11" aria-pressed="true">Standard') < els.rings.innerHTML.indexOf('>Classic<') && config.withDefaults({}).RING === 11 && config.withDefaults({ RING: 0 }).RING === 0, 'standard: first, and the default; a saved classic stays');
load({ settings: { RING: 11, HANDS: 6, SLOT_RING: 14, TEXT_RING: 'Hello' }, platform: 'emery' });
assert.ok(screen().indexOf('>12</text>') < 0 && screen().indexOf('>Hello<') > 0, 'standard: no 12 under the ring complication');

// Band color: fixed in any scheme, its ticks and numerals white on a dark one; the picker shows for banded rings only
ctx = load({ settings: { RING: 2, BAND_COLOR: 0xF0, HANDS: 3 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('stroke="#ff0000" stroke-width="22"') > 0 && /fill="#ffffff"[^>]*>00<\/text>/.test(svg) && svg.indexOf('stroke="#ffffff" stroke-width="1"') > 0, 'red band, white numerals and ticks');
assert.strictEqual(els['band-row'].hidden, false);
var white = el(); white.dataset.scheme = '1';
clicks[0]({ target: { closest: function () { return white; } } });
assert.ok(screen().indexOf('stroke="#000000" stroke-width="22"') > 0, 'a scheme takes the band color back');
load({ settings: { RING: 1, BAND_COLOR: 0xF0 }, platform: 'emery' });
assert.strictEqual(els['band-row'].hidden, true);
// Sport's accent picked the same as the band: hour ticks in the band's ink
load({ settings: { RING: 2, BAND_COLOR: 0xF0, SECOND_COLOR: 0xF0, HANDS: 3 }, platform: 'emery' });
assert.strictEqual(screen().split('stroke="#ffffff" stroke-width="3"').length - 1, 12, 'hour ticks white on a red band with a red accent');

// Accent scheme on a light background: black text, accent fills, bg for black
ctx = load({ settings: { SCHEME: 4, BG_COLOR: 0xFF, ACCENT_COLOR: 0xF0, SLOT_TL: 8, CENTER_T: 8, SLOT_TR: 14, CENTER_B: 14, CENTER_L: 14, TEXT_TR: 'Hello <i>', TEXT_B: 'Hello', TEXT_L: 'EC' }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('<rect width="200" height="228" fill="#ffffff"') > 0, 'custom background');
assert.ok(svg.indexOf('stroke="#ff0000"') > 0, 'accent fills');
assert.ok(svg.indexOf('fill="#000000" transform="rotate(0') > 0, 'numerals black on light bg');
assert.strictEqual(els.colors.hidden, false);
assert.ok(/font-size="14.29" fill="#000000"[^>]*>72 BPM<\/text>/.test(svg), 'heart corner: curved text, no bar');
assert.ok(svg.indexOf('>Hello i</text>') > 0 && svg.indexOf('>Hell</text>') > 0 && svg.indexOf('>EC</text>') > 0, 'text per place, cleaned');
assert.ok(els.corners.innerHTML.indexOf('data-text="TEXT_TR" data-slot-key="SLOT_TR" value="Hello i" maxlength="12"') > 0, 'corner text field');
assert.ok(svg.split(ctx.ICONS.heart).length - 1 === 2, 'heart icon in corner and subdial');

// New subdials and corners, imperial
ctx = load({ settings: { SLOT_TL: 13, SLOT_TR: 11, SLOT_BL: 7, SLOT_BR: 10, CENTER_T: 11, CENTER_L: 9, CENTER_R: 12, CENTER_B: 3, UNITS: 1 },
  weather: { TEMP: 70, TEMP_MIN: 60, TEMP_MAX: 75, RAIN: 10, AQI: 20, UV: 7, HUMIDITY: 55, CONDITION: 6, ELEVATION: 100, imperial: true }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>55%</text>') > 0 && svg.indexOf('stroke="#00ffff" stroke-width="6"') > 0, 'humidity corner');
// A subdial's % is the smaller one, a corner's the font's own
load({ settings: { SLOT_TL: 13, CENTER_T: 13 }, weather: { HUMIDITY: 55 }, platform: 'emery' });
assert.ok(screen().indexOf('>55<tspan font-size="75%">%</tspan></text>') > 0 && screen().indexOf('>55%</text>') > 0, 'small % in the subdial only');
assert.ok(svg.indexOf('>MI</text>') > 0 && svg.indexOf('>2.4</text>') > 0, 'distance subdial');
assert.strictEqual(svg.split('>UV</text>').length - 1, 2, 'UV corner and subdial');
// Orange is UV's alone here; width 6 is the corner bar (subdial rings are 3).
assert.ok(svg.indexOf('stroke="#ff5500" stroke-width="6"') > 0, 'UV corner bar in its band color');
assert.ok(/font-size="14.29" fill="#ffffff"[^>]*>7<\/text>/.test(svg), 'UV corner value, curved, white');
assert.ok(svg.indexOf(ctx.ICONS.rain) > 0 && svg.indexOf('>FT</text>') < 0, 'weather subdial');
assert.ok(svg.indexOf('>82</text>') > 0, 'battery subdial');
assert.strictEqual(svg.split('>AQI</text>').length - 1, 1, 'AQI word in the corner, no AQI subdial');
assert.ok(svg.indexOf('>20</text>') > 0, 'AQI corner');
assert.ok(/font-size="14.29" fill="#ffffff"[^>]*>328ft<\/text>/.test(svg) && svg.indexOf('stroke="#ff0000" stroke-width="6"') < 0, 'elevation corner: curved text, no bar');
assert.ok(els.centers.innerHTML.indexOf('value="12" selected') > 0, 'center pickers');

// Custom API complications: listed in the pickers, drawn from the last message or a sample
ctx = load({ settings: { SLOT_TL: 15, SLOT_TR: 16, SLOT_BL: 17, CENTER_T: 17, CENTER_L: 16, CENTER_R: 15, APIS: [
  { url: 'https://x.test/"a"', type: 2, name: 'KW', text: '{{a}}', min: '0', max: '50' }, { type: 1, title: 'Rain <b>', header: 'rain' },
  { type: 0, header: '{{unit}}' }] },
  api: [{ API_TEXT: '12.3', API_PCT: 25, API_MIN: '0', API_MAX: '50' }, null, { API_NAME: 'ppm', API_TEXT: 'Living room 1234 ppm' }], platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>KW 12.3</text>') > 0 && svg.indexOf('>12.3</text>') > 0, 'gauge: last value, named in the corner, and subdial');
assert.strictEqual(svg.split('>50</text>').length - 1, 2, 'gauge: max label, corner and subdial');
assert.strictEqual(svg.split('>rain</text>').length - 1, 2, 'bar: its name for an icon, not the icon of that name');
assert.strictEqual(svg.split('>42</text>').length - 1, 2, 'bar: sample value');
assert.ok(svg.split('>ppm</text>').length - 1 === 2 && svg.indexOf('>Living ro...</text>') > 0, 'header pattern: as last sent; text: curved beside it, cut short');
var sizes = svg.split('font-size="').map(parseFloat);  // [i + 1]: of the text after split i
var cut = sizes[svg.split('>Living ro...</text>')[0].split('font-size="').length - 1] * 0.7;  // font-size: cap / 0.7
assert.ok(cut >= 8 && cut < 10, 'a long corner text: shrinks to a label size (8 on emery), then cut');
assert.ok(els.corners.innerHTML.indexOf('<option value="15" selected>KW</option>') > 0 && els.corners.innerHTML.indexOf('>Rain &lt;b></option>') > 0 && els.centers.innerHTML.indexOf('<option value="17" selected>Custom 3</option></optgroup>') > 0, 'API options, in their group');
assert.ok(els.apis.innerHTML.indexOf('<details class="card api" data-card="0"><summary data-edit="Edit">KW \u00B7 Gauge</summary>') === 0, 'saved cards start collapsed');
assert.ok(els.apis.innerHTML.indexOf('value="https://x.test/&quot;a&quot;"') > 0 && els.apis.innerHTML.split('data-api-remove').length - 1 === 3, 'API cards');
// A card's Done folds it and stays on the page; the header's Save sends it
var cardSave = el(), card = { open: true, querySelectorAll: function () { return []; } }, before = ctx.location.href;
cardSave.dataset.apiSave = '0';
cardSave.closest = function () { return card; };
clicks[0]({ target: { closest: function () { return cardSave; } } });
assert.ok(!card.open && ctx.location.href === before, 'card Done: folded, settings still open');
// Removing the second: its places empty, the third takes its number
var remove = el(); remove.dataset.apiRemove = '1';
clicks[0]({ target: { closest: function () { return remove; } } });
clicks[0]({ target: { closest: function () { return save; } } });
sent = JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
assert.deepStrictEqual([sent.SLOT_TL, sent.SLOT_TR, sent.SLOT_BL, sent.CENTER_L, sent.APIS.length], [15, 0, 16, 0, 2]);

// Plugin complications: listed in their group, drawn like API ones; cards from the installed plugins
ctx = load({ settings: { SLOT_TL: 59, CENTER_T: 60, PLUGINS: [
  { uuid: 'w', name: 'Weather', category: 'weather', item: 'location', property: 'temperature', type: 0, header: 'TEMP' },
  { uuid: 'gone', name: 'Old', category: 'x', item: 'y', property: 'z', type: 1 },
  { uuid: 'w', name: 'Weather', category: 'weather', item: 'location', property: 'temperature', type: 2 }] },
  plugin: [{ API_TEXT: '21°C' }], plugins: [{ uuid: 'w', name: 'Weather', sources: [{ category: 'weather', item: 'location', properties: { temperature: ['shortText'], wind_speed: ['numericValue'] } }] }],
  platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>21°C</text>') > 0 && svg.indexOf('>TEMP</text>') > 0, 'plugin corner: last value, the header beside it');
assert.ok(svg.indexOf('>42</text>') > 0, 'plugin subdial: sample value');
assert.ok(els.corners.innerHTML.indexOf('<optgroup label="Plugins"><option value="59" selected>weather / location</option>') > 0 && els.corners.innerHTML.indexOf('<option value="61">wind speed</option>') > 0, 'plugin options: Text named by its source, a gauge by its reading');
var cards = els.plugins.innerHTML.split('<details class="card');
assert.ok(cards[1].indexOf('<option value="w|weather|location" selected>weather / location</option>') > 0 && cards[1].indexOf('data-pfield="text"') > 0 && cards[1].indexOf('data-pfield="property"') < 0 && cards[1].indexOf('data-pfield="min"') < 0, 'Text card: its Text, no Reading or range');
assert.ok(cards[3].indexOf('data-pfield="text"') < 0 && cards[3].indexOf('<option value="wind_speed" selected>wind speed</option>') > 0 && cards[3].indexOf('>temperature</option>') < 0 && cards[3].indexOf('data-pfield="min"') > 0, 'gauge card: a number Reading (one without moves to one with), and its range');
assert.ok(els.plugins.innerHTML.indexOf('>Old (not installed)</option>') > 0, 'a plugin gone: kept, marked');
assert.ok(els.plugins.innerHTML.indexOf('<summary data-edit="Edit">weather / location · Text</summary>') > 0, 'a card is named by its source');
assert.strictEqual(els.plugins.innerHTML.indexOf('data-pfield="index"'), -1, 'one item per source: no Which one');
assert.ok(els.plugins.innerHTML.indexOf('<button type="button" class="tag" draggable="true" data-pattern="{{wind_speed}}">wind speed</button>') > 0, 'a tag per reading, carrying its pattern');
load({ settings: { PLUGINS: [{ uuid: 'c', name: 'Calendar', category: 'calendar', item: 'event', property: 'name', type: 0 }] },
  plugins: [{ uuid: 'c', name: 'Calendar', sources: [{ category: 'calendar', item: 'event', multiple: true, properties: { name: ['shortText'], starts_at: ['shortText', 'timestamp'] } }] }], platform: 'emery' });
assert.ok(['{{starts_at}}">starts at<', '{{starts_at:date}}">starts at · Date<', '{{starts_at:time}}">starts at · Time<'].every(function (t) { return els.plugins.innerHTML.indexOf(t) > 0; }) &&
  els.plugins.innerHTML.indexOf('{{name:date}}') < 0, 'a timestamp reading: its date and time tags too');
assert.strictEqual(els['no-plugins'].hidden, true, 'plugins installed: no note');

var condition = require('../src/pkjs/weather').condition;
assert.deepStrictEqual([[0, true], [0, false], [2, false], [3, true], [48, true], [61, true], [81, true], [73, true], [86, true], [95, true], [7, true]]
  .map(function (a) { return condition(a[0], a[1]); }), [0, 1, 3, 4, 5, 6, 6, 7, 7, 8, -1], 'WMO codes');

// Sunrise and sunset: minutes after midnight on the wire, both times in the corner
var weather = require('../src/pkjs/weather').buildMessage({ current: {}, daily: { temperature_2m_min: [1], temperature_2m_max: [2],
  precipitation_probability_max: [3], sunrise: ['2026-10-02T06:30'], sunset: ['2026-10-02T19:55'] } }, null);
assert.deepStrictEqual([weather.SUNRISE, weather.SUNSET], [390, 1195]);
ctx = load({ settings: { SLOT_TL: 23, CENTER_T: 23 }, weather: weather, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>\u25B46:30 \u25BE19:55</text>') > 0 && /(up|down)/.test(Object.keys(ctx.ICONS).filter(function (k) { return svg.indexOf(ctx.ICONS[k]) > 0; }).join()), 'sun corner and subdial');

// Hourly rain: hours since the epoch for the first hour, the sections shifted to the hour now
var hourly = require('../src/pkjs/weather').buildMessage({ current: {}, utc_offset_seconds: -25200, daily: { temperature_2m_min: [1], temperature_2m_max: [2],
  precipitation_probability_max: [3] }, hourly: { time: ['2026-10-17T22:00'], precipitation_probability: [10, null, 55.4] } }, null);
assert.deepStrictEqual([hourly.RAIN_START, hourly.RAIN_HOURS], [Date.UTC(2026, 9, 18, 5) / 3600000, [10, 0, 55]], 'hourly rain on the wire');
var hour = Math.floor(Date.now() / 3600000);
load({ settings: { SLOT_TL: 39, CENTER_T: 39 }, weather: { RAIN_START: hour - 2, RAIN_HOURS: [0, 0, 30, 0, 80, 0, 0, 0, 0] }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('stroke="#55aaff" stroke-width="8"') > 0 && svg.indexOf('stroke="#55aaff" stroke-width="5"') > 0, 'hourly rain: now bigger in its own shade, corner and subdial');
assert.ok(svg.split('>30%</text>').length - 1 === 2 && svg.split('stroke="#0000ff"').length - 1 === 2 && svg.indexOf('stroke="#aaffff"') < 0, 'hourly rain: now\'s chance, an hour shifted: -1h is the 0 before it');
load({ settings: { SLOT_TL: 39, SCHEME: 3 }, weather: { RAIN_START: hour - 2, RAIN_HOURS: [0, 0, 30, 0, 80, 0, 0, 0, 0] }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('stroke="#555555" stroke-width="8"') > 0 && svg.indexOf('stroke="#000000" stroke-width="6"') > 0, 'hourly rain, black on white: grays, the likeliest darkest');
load({ settings: { SLOT_TL: 39, SCHEME: 4, BG_COLOR: 0xC0, ACCENT_COLOR: 0xF8 }, weather: { RAIN_START: hour - 2, RAIN_HOURS: [0, 0, 30, 0, 80, 0, 0, 0, 0] }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('stroke="#aa5500" stroke-width="8"') > 0 && svg.indexOf('stroke="#ffaa00" stroke-width="6"') > 0, 'hourly rain, accent scheme: shades of the accent, the likeliest the accent itself');
ctx = load({ settings: { SLOT_TL: 23 }, weather: { TEMP: 1 }, platform: 'emery' });
assert.ok(screen().indexOf('>\u25B46:30 \u25BE19:55</text>') > 0, 'no sun times fetched yet: the sample');

// Weather: Icon or Icon + temp, a kind of one pick; in a corner the conditions' name too, in a subdial the temperature under a smaller icon
assert.deepStrictEqual([config.family(40), config.family(12)], [12, 12]);
load({ settings: { SLOT_TL: 12, SLOT_TR: 40, CENTER_T: 40, CENTER_R: 0 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>PT CLOUDY</text>') > 0 && svg.indexOf('>21° PT CLOUDY</text>') > 0 && svg.split(ctx.ICONS.sun_cloud).length - 1 === 3 && svg.indexOf('>21°</text>') > 0, 'weather corners and subdial');
assert.ok(els.corners.innerHTML.indexOf('<option value="12" selected>Weather</option>') > 0 && els.corners.innerHTML.indexOf('<option value="40" selected>Icon + temp</option>') > 0, 'weather kind picker');
load({ settings: { SLOT_TL: 40 }, weather: { TEMP: 1, CONDITION: -1 }, platform: 'gabbro' });
assert.ok(screen().indexOf('>--</text>') > 0, 'no conditions yet: --');

// .beat time: ".042" and the @, corner and subdial
ctx = load({ settings: { SLOT_TL: 24, CENTER_T: 24 }, platform: 'emery' });
svg = screen();
assert.ok(svg.split('>@</text>').length - 1 === 2 && svg.split(/>\.\d{3}<\/text>/).length - 1 === 2, '.beat corner and subdial');

// Hours, minutes, seconds: subdials only, with or without the zero; seconds only with the seconds hand
load({ settings: { CENTER_T: 52, CENTER_L: 53, CENTER_R: 14, CENTER_B: 0, TEXT_R: 'X' }, platform: 'emery' });
assert.strictEqual(screen().split('>--</text>').length - 1, 2, 'no seconds hand: --');
load({ settings: { CENTER_T: 52, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0, SECONDS: 1 }, platform: 'emery' });
svg = screen();
assert.ok(/>\d\d<\/text>/.test(svg) && svg.indexOf('>--</text>') < 0, 'seconds, zero padded');
var at = new Date(), pad = function (n) { return ('0' + n).slice(-2); };
load({ settings: { CENTER_T: 48, CENTER_L: 51, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>' + pad(at.getHours()) + '</text>') > 0 && svg.indexOf('>' + at.getMinutes() + '</text>') > 0, 'hours padded, minutes plain');
assert.ok(els.centers.innerHTML.indexOf('<option value="48" selected>Hours</option>') > 0 && els.corners.innerHTML.indexOf('>Hours</option>') < 0, 'center pickers only');
load({ settings: { CENTER_T: 54, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
assert.ok(screen().indexOf('>' + (at.getHours() < 12 ? 'AM' : 'PM') + '</text>') > 0, 'am/pm');
// Next alarm: offered and drawn where the SDK has the alarm service, hidden and sent as none where not
load({ settings: { SLOT_TL: 56, CENTER_T: 56 }, platform: 'gabbro' });
assert.ok(els.corners.innerHTML.indexOf('<option value="56" selected>Next alarm</option>') > 0 && els.centers.innerHTML.indexOf('<option value="56" selected>Next alarm</option>') > 0 &&
  screen().indexOf('>07:00</text>') > 0 && screen().indexOf('>ALARM</text>') > 0, 'gabbro: next alarm, corner and subdial');
ctx = load({ settings: { CENTER_T: 56 }, platform: 'chalk' });
assert.ok(els.centers.innerHTML.indexOf('value="56"') < 0, 'chalk: no next alarm offered');
clicks[0]({ target: { closest: function () { return save; } } });
assert.strictEqual(JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1])).CENTER_T, 0, 'chalk: sent as none');
// Bluetooth and quiet time: offered everywhere, a corner and a subdial each, lit and ON in the preview
load({ settings: { SLOT_TL: 57, SLOT_TR: 58, CENTER_T: 57, CENTER_B: 58 }, platform: 'emery' });
assert.ok(els.corners.innerHTML.indexOf('<option value="57" selected>Bluetooth</option>') > 0 && els.centers.innerHTML.indexOf('<option value="58" selected>Quiet time</option>') > 0 &&
  screen().split('>ON</text>').length - 1 === 4, 'emery: bluetooth and quiet time, corners and subdials');

// Wind: km/h on the wire, the page converts; speed and direction in the corner, direction, speed and unit in the subdial
weather = require('../src/pkjs/weather').buildMessage({ current: { wind_speed_10m: 13.6, wind_direction_10m: 338 }, daily: { temperature_2m_min: [1],
  temperature_2m_max: [2], precipitation_probability_max: [3] } }, null);
assert.deepStrictEqual([weather.WIND, weather.WIND_DIR], [14, 338]);
ctx = load({ settings: { SLOT_TL: 25, CENTER_T: 25 }, weather: weather, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>14km/h N</text>') > 0 && svg.indexOf('>14</text>') > 0 && svg.indexOf('>N</text>') > 0 && svg.indexOf('>km/h</text>') > 0, 'wind corner and subdial');
ctx = load({ settings: { SLOT_TL: 25, UNITS: 1 }, weather: weather, platform: 'gabbro' });
assert.ok(screen().indexOf('>8mph N</text>') > 0, 'wind in mph');
ctx = load({ settings: { SLOT_TL: 25 }, weather: { TEMP: 1 }, platform: 'emery' });
assert.ok(screen().indexOf('>14km/h NW</text>') > 0, 'no wind fetched yet: the sample');
load({ settings: { SLOT_TL: 7, SLOT_TR: 13 }, weather: { TEMP: 1, AQI: -1, HUMIDITY: -1 }, platform: 'gabbro' });
assert.ok(screen().indexOf('>AQI 42</text>') > 0 && screen().indexOf('>--</text>') < 0, 'unknown on the wire, not fetched yet: the sample');

// Location: the city in a corner, its short code in a subdial; coordinates and the country without a name
var place = require('../src/pkjs/weather').place;
assert.deepStrictEqual(place({ city: 'Seattle' }, 47.6, -122.3), { LOCATION: 'Seattle', LOCATION_CODE: 'SEA' });
assert.deepStrictEqual(place({ city: 'São Paulo' }, -23.5, -46.6), { LOCATION: 'São Paulo', LOCATION_CODE: 'SP' }, 'accents kept, initials');
assert.deepStrictEqual(place({ city: '', locality: 'St. Louis' }, 38.6, -90.2), { LOCATION: 'St. Louis', LOCATION_CODE: 'SL' }, 'locality when no city');
assert.deepStrictEqual(place({ city: '東京', countryCode: 'JP' }, 35.68, 139.69), { LOCATION: '35.7N 139.7E', LOCATION_CODE: 'JP' }, 'nothing the font has');
assert.deepStrictEqual(place({ city: 'Gemeente Utrecht' }, 52.09, 5.12), { LOCATION: 'Utrecht', LOCATION_CODE: 'UTR' }, 'not the municipality');
assert.deepStrictEqual(place({ city: 'Stockholm Municipality' }, 59.33, 18.07).LOCATION, 'Stockholm');
assert.deepStrictEqual(place(null, -33.87, -70.6), { LOCATION: '33.9S 70.6W', LOCATION_CODE: '' });
load({ settings: { SLOT_TL: 36, CENTER_T: 36 }, weather: { TEMP: 1, LOCATION: 'Sao Paulo', LOCATION_CODE: 'SP' }, platform: 'emery' });
assert.ok(screen().indexOf('>Sao Paulo</text>') > 0 && screen().indexOf('>SP</text>') > 0, 'location in a corner and a subdial');
load({ settings: { SLOT_TL: 36, CENTER_T: 36, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0, SLOT_TR: 0, SLOT_BL: 0, SLOT_BR: 0 }, weather: { TEMP: 1 }, platform: 'emery' });
assert.ok(screen().indexOf('>Seattle</text>') > 0 && screen().indexOf('>SEA</text>') > 0, 'no place fetched yet: the sample');

// Plain calendar, retired: a saved one becomes the Date as weekday and day, in red, no page behind it
assert.deepStrictEqual([config.withDefaults({ CENTER_T: 26 }).CENTER_T, config.withDefaults({ CENTER_T: 26 }).DATE_T, config.withDefaults({ DATE_T: 99 }).DATE_T], [6, 1, 0]);
ctx = load({ settings: { CENTER_T: 26, CENTER_B: 0 }, platform: 'emery' });
svg = screen();
assert.ok(/fill="#ff0000"[^>]*>(SUN|MON|TUE|WED|THU|FRI|SAT)<\/text>/.test(svg) && !/Z" fill="#ff0000"/.test(svg), 'plain calendar');

// Date: a format per place, sent as the place's ZONE_; a time zone's place keeps its offset
msg = config.toMessage(config.withDefaults({ SLOT_TL: 6, DATE_TL: 3, CENTER_T: 6, DATE_T: 5, SLOT_TR: 32, ZONE_TR: 'PST', DATE_TR: 2 }));
assert.deepStrictEqual([msg.ZONE_TL, msg.ZONE_T, msg.ZONE_TR, msg.ZONE_B, msg.DATE_TL], [3, 5, -480, 0, undefined]);
ctx = load({ settings: { SLOT_TL: 6, DATE_TL: 3, SLOT_TR: 6, DATE_TR: 4, SLOT_BL: 6, DATE_BL: 5, SLOT_BR: 6, DATE_BR: 6,
  CENTER_T: 6, DATE_T: 3, CENTER_L: 6, DATE_L: 7, CENTER_R: 6, DATE_R: 2, CENTER_B: 6, UNITS: 1 }, platform: 'emery' });
svg = screen();
var today = new Date(), wd = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'][today.getDay()], month = ['JANUARY', 'FEBRUARY', 'MARCH', 'APRIL', 'MAY', 'JUNE', 'JULY', 'AUGUST', 'SEPTEMBER', 'OCTOBER', 'NOVEMBER', 'DECEMBER'][today.getMonth()], mo = month.slice(0, 3), md = today.getDate(), yr = today.getFullYear();
assert.ok(svg.indexOf('>' + md + ' ' + month + '</text>') > 0 && svg.split('>' + wd + '</text>').length - 1 === 3, 'full date in a corner: day and month on the arc, the weekday beside it (and in two subdials)');
assert.ok(svg.indexOf('>' + (today.getMonth() + 1) + '/' + md + '/' + yr + '</text>') > 0, 'numeric date, month first with imperial units');
assert.ok(/>WEEK \d+<\/text>/.test(svg) && />DAY \d+<\/text>/.test(svg), 'week number and day of year');
assert.ok(svg.indexOf('>' + mo + '</text>') > 0 && svg.indexOf('>' + yr + '</text>') > 0 && /Z" fill="#ff0000"/.test(svg), 'date subdials: parts stacked, the year, the page');
assert.ok(els.corners.innerHTML.indexOf('<select data-date="DATE_TL" data-slot-key="SLOT_TL"') > 0 && els.corners.innerHTML.indexOf('<option value="3" selected>Full date</option>') > 0, 'a date format picker per place');
// ISO weeks and days of the year
assert.deepStrictEqual([[2026, 9, 6], [2021, 0, 3], [2024, 11, 30], [2026, 11, 31], [2027, 0, 1], [2024, 11, 31]].map(function (d) {
  d = new Date(d[0], d[1], d[2]);
  return [config.isoWeek(d), config.yearDay(d) + 1];
}), [[41, 279], [53, 3], [1, 365], [53, 365], [53, 1], [1, 366]]);

// Week and year progress: corners and subdials
ctx = load({ settings: { SLOT_TL: 37, SLOT_TR: 38, CENTER_T: 37, CENTER_L: 38, SLOT_BL: 0, SLOT_BR: 0, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
svg = screen();
var lit = (today.getDay() + 6) % 7 + 1, gone = Math.trunc(config.yearDay(today) * 100 / config.yearDays(yr));
assert.strictEqual(svg.split('stroke="#ffaa00" stroke-width="6"').length - 1, lit + (gone > 0 ? 1 : 0), 'week corner: a section per day so far; the year bar');
assert.strictEqual(svg.split('>' + wd + '</text>').length - 1, 2, 'week: the weekday in a corner and a subdial');
assert.ok(svg.indexOf('>' + gone + '%</text>') > 0 && svg.split('>' + yr + '</text>').length - 1 === 2, 'year progress and the year');

// Week start: Sunday, the US week number (week 1 has 1 January) and the week's sections from Sunday; Monday is ISO
assert.deepStrictEqual([[2026, 0, 1], [2026, 0, 3], [2026, 0, 4], [2026, 9, 22], [2022, 0, 1], [2022, 11, 31]].map(function (d) {
  return config.weekNumber(new Date(d[0], d[1], d[2]), 6);
}), [1, 1, 2, 43, 1, 53]);
assert.deepStrictEqual([config.weekNumber(new Date(2026, 0, 3), 5), config.weekNumber(new Date(2026, 0, 4), 0)], [2, 1], 'Saturday: week 2 starts on the 3rd; Monday: ISO');
assert.deepStrictEqual([config.withDefaults({ WEEK_START: '6' }).WEEK_START, config.withDefaults({ WEEK_START: 3 }).WEEK_START], [6, 0], 'Monday, Sunday or Saturday');
ctx = load({ settings: { WEEK_START: 6, SLOT_TL: 37, SLOT_TR: 6, DATE_TR: 5, SLOT_BL: 0, SLOT_BR: 0 }, platform: 'emery' });
svg = screen();
assert.strictEqual(svg.split('stroke="#ffaa00" stroke-width="6"').length - 1, today.getDay() + 1, 'week from Sunday: a section per day so far');
assert.ok(svg.indexOf('>WEEK ' + config.weekNumber(today, 6) + '</text>') > 0 && els['week-start'].value === 6 && els['week-start'].innerHTML.indexOf('<option value="6" selected>Sunday</option>') > 0, 'week number from Sunday; the picker');

// Progress: the year, month or day, kinds of one pick
assert.deepStrictEqual([config.family(42), config.family(43)], [38, 38]);
ctx = load({ settings: { SLOT_TL: 42, SLOT_TR: 43, CENTER_T: 42, CENTER_L: 43, SLOT_BL: 0, SLOT_BR: 0, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
svg = screen();
var mpct = Math.trunc((md - 1) * 100 / new Date(yr, today.getMonth() + 1, 0).getDate());
assert.ok(svg.indexOf('>' + mpct + '%</text>') > 0 && svg.split('>' + mo + '</text>').length - 1 === 2 && svg.split('>' + wd + '</text>').length - 1 === 2, 'month and day progress: corners and subdials, named by the month and the weekday');
assert.ok(els.corners.innerHTML.indexOf('<option value="38" selected>Progress</option>') > 0 && els.corners.innerHTML.indexOf('<option value="42" selected>Month</option>') > 0, 'progress kind picker');
// Week progress: from the week's first day, named WEEK
assert.strictEqual(config.family(45), 38);
[0, 6].forEach(function (start) {
  load({ settings: { WEEK_START: start, SLOT_TL: 45, CENTER_T: 45, SLOT_TR: 0, SLOT_BL: 0, SLOT_BR: 0, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
  var wpct = Math.trunc((((today.getDay() + 6 - start) % 7) * 1440 + new Date().getHours() * 60 + new Date().getMinutes()) * 100 / (7 * 1440));
  svg = screen();
  assert.ok(svg.indexOf('>' + wpct + '%</text>') > 0 && svg.split('>WEEK</text>').length - 1 === 2, 'week progress from ' + start + ': corner and subdial');
});

// Countdown: the day as days since the epoch on the wire, its name the place's text; the date stays on the phone
assert.deepStrictEqual([config.countDay('2026-12-25'), config.countDay('1970-01-01'), config.countDay('2059-09-18'), config.countDay('2059-09-19'), config.countDay('soon')], [20812, 0, 32767, 0, 0]);
msg = config.toMessage(config.withDefaults({ SLOT_TL: 41, COUNT_TL: '2026-12-25', TEXT_TL: 'Xmas', CENTER_T: 41, COUNT_T: 'nope', SLOT_TR: 32, ZONE_TR: 'PST', COUNT_TR: '2026-12-25' }));
assert.deepStrictEqual([msg.ZONE_TL, msg.TEXT_TL, msg.ZONE_T, msg.ZONE_TR, msg.COUNT_TL], [20812, 'Xmas', 0, -480, undefined]);
function iso(d) { return d.getFullYear() + '-' + ('0' + (d.getMonth() + 1)).slice(-2) + '-' + ('0' + d.getDate()).slice(-2); }
var ahead = iso(new Date(yr, today.getMonth(), md + 64)), behind = iso(new Date(yr, today.getMonth(), md - 3));
ctx = load({ settings: { SLOT_TL: 41, COUNT_TL: ahead, TEXT_TL: 'Xmas', SLOT_TR: 41, COUNT_TR: behind, CENTER_T: 41, COUNT_T: ahead, TEXT_T: 'XMAS', CENTER_L: 41 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>64 DAYS LEFT</text>') > 0 && svg.indexOf('>Xmas</text>') > 0 && svg.indexOf('>3 DAYS AGO</text>') > 0, 'countdown corners: to come and gone, the name beside the arc');
assert.ok(svg.indexOf('>XMAS</text>') > 0 && svg.indexOf('>64</text>') > 0 && svg.indexOf('>DAYS LEFT</text>') > 0 && svg.indexOf('>--</text>') > 0, 'countdown subdials: name, count, words; none picked: --');
assert.ok(els.corners.innerHTML.indexOf('<input type="date" data-count="COUNT_TL" data-slot-key="SLOT_TL" value="' + ahead + '"') > 0, 'a date per place');
load({ settings: { SLOT_TL: 41, COUNT_TL: ahead, TEXT_TL: 'Xmas' }, platform: 'gabbro' });
assert.ok(screen().indexOf('>Xmas 64 DAYS LEFT</text>') > 0, 'gabbro countdown: one line');

// Pressure: hPa on the wire, a barometer's scale; inHg with imperial units
weather = require('../src/pkjs/weather').buildMessage({ current: { pressure_msl: 1012.6 }, daily: { temperature_2m_min: [1], temperature_2m_max: [2], precipitation_probability_max: [3] } }, null);
assert.strictEqual(weather.PRESSURE, 1013);
load({ settings: { SLOT_TL: 44, CENTER_T: 44 }, weather: weather, platform: 'emery' });
svg = screen();
assert.ok(svg.split('>1013</text>').length - 1 === 2 && svg.split('>hPa</text>').length - 1 === 2 && svg.indexOf('>970</text>') < 0 && svg.indexOf('#aaffff') > 0, 'pressure: the value in a corner, the unit its icon, no gauge; the scale in the subdial');
load({ settings: { SLOT_TL: 44, UNITS: 1 }, weather: weather, platform: 'gabbro' });
assert.ok(screen().indexOf('>29.91 inHg</text>') > 0 && screen().indexOf('>28.6</text>') < 0, 'pressure in inHg; round: one line, no gauge');
load({ settings: { SLOT_TL: 44 }, weather: { TEMP: 1 }, platform: 'emery' });
assert.ok(screen().indexOf('>1016</text>') > 0, 'no pressure fetched yet: the sample');

// Snowfall: mm on the wire, cm or inches on the face, a decimal under 10
function snowed(cm) {
  return require('../src/pkjs/weather').buildMessage({ current: {}, daily: { temperature_2m_min: [1], temperature_2m_max: [2], precipitation_probability_max: [3], snowfall_sum: cm } }, null);
}
assert.deepStrictEqual([snowed([3.43]).SNOW, snowed([0]).SNOW, snowed([null]).SNOW, snowed(undefined).SNOW], [34, 0, -1, -1]);
[[3.43, 0, '3.4', 'cm'], [0, 0, '0', 'cm'], [14.7, 0, '15', 'cm'], [3.43, 1, '1.3', 'in'], [30.5, 1, '12', 'in']].forEach(function (t) {
  load({ settings: { SLOT_TL: 67, CENTER_T: 67, UNITS: t[1] }, weather: snowed([t[0]]), platform: 'emery' });
  svg = screen();
  assert.ok(svg.indexOf('>' + t[2] + t[3] + '</text>') > 0 && svg.indexOf('>' + t[2] + '</text>') > 0 && svg.indexOf('>' + t[3] + '</text>') > 0, 'snowfall: ' + t[2] + t[3]);
});

// Its gauge: today's hours up to now, of the day's total; yesterday's and the ones to come don't count
function snowing(now, total) {
  var time = [], cm = [];
  for (var i = 0; i < 48; i++) {  // 15:00 the day before to 14:00 the day after, 1 cm an hour
    time.push(new Date(Date.UTC(2026, 11, 25, 15 + i)).toISOString().slice(0, 16));
    cm.push(1);
  }
  return require('../src/pkjs/weather').buildMessage({ current: { time: now }, utc_offset_seconds: 3600, daily: { temperature_2m_min: [1], temperature_2m_max: [2],
    precipitation_probability_max: [3], snowfall_sum: [total] }, hourly: { time: time, snowfall: cm, precipitation_probability: cm.map(function (c, i) { return i; }) } }, null);
}
weather = snowing('2026-12-26T15:45', 24);
assert.strictEqual(weather.SNOW_FALLEN, 160, '16 of 24 cm');
assert.deepStrictEqual([weather.RAIN_START, weather.RAIN_HOURS], [Date.UTC(2026, 11, 26, 13) / 3600000, [23, 24, 25, 26, 27, 28, 29, 30, 31]], 'hourly rain: from the hour before, not the day before');
assert.deepStrictEqual([snowing('2026-12-26T15:45', 0).SNOW_FALLEN, snowing('2026-12-26T15:45', 10).SNOW_FALLEN, snowed([3]).SNOW_FALLEN, snowed(undefined).SNOW_FALLEN], [0, 100, 0, 0], 'no snow, more than the total, no hours');
load({ settings: { SLOT_TL: 68, SLOT_BR: 0, CENTER_T: 68 }, weather: weather, platform: 'emery' });  // no rain: the same blue
svg = screen();
assert.ok(svg.indexOf('>24cm</text>') > 0 && svg.indexOf('>CM</text>') > 0 && svg.split('stroke="#55aaff"').length - 1 === 2, 'snowfall bar: the total, a fill in the corner and the subdial');
load({ settings: { SLOT_TL: 69, CENTER_T: 69 }, weather: weather, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>16cm</text>') > 0 && svg.indexOf('>16</text>') > 0 && svg.indexOf('>CM</text>') > 0 && svg.split('>24</text>').length - 1 === 2 && svg.split('stroke="#0055ff"').length - 1 === 2,
  'snowfall gauge: what has fallen, the total its max, the whole arc in color, corner and subdial');
load({ settings: { CENTER_T: 69 }, weather: weather, platform: 'basalt' });
assert.ok(screen().indexOf('>16</text>') > 0 && screen().indexOf('>CM</text>') < 0, 'snowfall gauge, small screens: no unit');
load({ settings: { SLOT_TL: 69, CENTER_T: 69 }, weather: snowed([0]), platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>0cm</text>') > 0 && svg.indexOf('stroke="#0055ff"') < 0, 'snowfall gauge, no snow today: a bare track');
assert.deepStrictEqual([config.family(68), config.family(69)], [67, 67]);

// Steps subdial: the count in thousands and footprints, not Distance's runner, offered in the center pickers
load({ settings: { SLOT_TL: 0, SLOT_TR: 0, SLOT_BL: 0, SLOT_BR: 0, CENTER_T: 1, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>6.2k</text>') > 0 && svg.indexOf('>6240</text>') < 0 && svg.indexOf(ctx.ICONS.footprints) > 0 && svg.indexOf(ctx.ICONS.runner) < 0, 'steps subdial');
assert.ok(els.centers.innerHTML.indexOf('<option value="1" selected>Steps</option>') > 0, 'steps in the center pickers');

// Steps, distance and calories as a gauge (a thumb, no track) and as a text (no arc), corner and subdial
var EMPTY = { HANDS: 6, MINUTE_HANDS: 0, SLOT_TL: 0, SLOT_TR: 0, SLOT_BL: 0, SLOT_BR: 0, CENTER_T: 0, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0 };
[[1, 70, 71, 'footprints', '6240', '6240', '6.2k', ''], [9, 72, 73, 'runner', '3.9km', '3.9km', '3.9', 'km'],
  [29, 74, 75, 'flame', '1480', '1480 KCAL', '1480', 'kcal'], [30, 76, 77, 'flame', '310', '310 KCAL', '310', 'kcal']].forEach(function (t) {
  function shown(settings) {
    var ctx = load({ settings: Object.assign({}, EMPTY, settings), platform: 'emery' }), svg = screen();
    assert.ok(svg.indexOf(ctx.ICONS[t[3]]) > 0, t[3] + ': its icon');
    return svg;
  }
  var bar = shown({ SLOT_TL: t[0] }), gauge = shown({ SLOT_TL: t[1] }), text = shown({ SLOT_TL: t[2] });
  assert.ok(bar.indexOf('stroke="#000055" stroke-width="6"') > 0 && gauge.indexOf('stroke="#000055" stroke-width="6"') < 0 && gauge.indexOf('stroke-width="6"') > 0 && gauge.indexOf('>' + t[4] + '</text>') > 0, t[1] + ': gauge corner');
  assert.ok(text.indexOf('stroke-width="6"') < 0 && text.indexOf('>' + t[5] + '</text>') > 0, t[2] + ': text corner');
  gauge = shown({ CENTER_T: t[1] });
  assert.ok(gauge.indexOf('>' + t[6] + '</text>') > 0 && (!t[7] || gauge.indexOf('>' + t[7].toUpperCase() + '</text>') > 0), t[1] + ': gauge subdial');
  text = shown({ CENTER_T: t[2] });
  assert.ok(text.indexOf('>' + t[6] + '</text>') > 0 && (!t[7] || text.indexOf('>' + t[7] + '</text>') > 0), t[2] + ': text subdial');
  assert.deepStrictEqual([config.family(t[1]), config.family(t[2])], [t[0] === 30 ? 29 : t[0], t[0] === 30 ? 29 : t[0]], 'kinds of the one listed');
});

load({ settings: Object.assign({}, EMPTY, { CENTER_T: 74 }), platform: 'basalt' });
assert.ok(screen().indexOf('>1480</text>') > 0 && screen().indexOf('>KCAL</text>') < 0, 'calories gauge, small screens: no unit');

// Active calories: its own complication, corner and subdial
load({ settings: { SLOT_TL: 30, CENTER_T: 30 }, platform: 'emery' });
assert.ok(screen().split('>310</text>').length - 1 === 2 && screen().indexOf('1480') < 0, 'active calories');

// Digital time, second time zone, sleep, active minutes, moon phase: corners and subdials
ctx = load({ settings: { SLOT_TL: 31, SLOT_TR: 32, SLOT_BL: 33, SLOT_BR: 34, CENTER_T: 31, CENTER_L: 32, CENTER_R: 33, CENTER_B: 34, ZONE_TR: 'IST', ZONE_L: 'PST' }, platform: 'emery' });
svg = screen();
assert.strictEqual(svg.split(/>\d\d:\d\d<\/text>/).length - 1, 3, 'local time in a corner and a subdial, the zone time in its subdial');
var zone = new Date(Date.now() + 330 * 60000).toISOString().slice(11, 16), pst = new Date(Date.now() - 480 * 60000).toISOString().slice(11, 16);
assert.ok(svg.indexOf('>IST ' + zone + '</text>') > 0 && svg.indexOf('>PST</text>') > 0 && svg.indexOf('>' + pst + '</text>') > 0, 'a zone per place: its name, then its time');
assert.ok(svg.indexOf('>ZZ</text>') > 0 && svg.split('>7h32</text>').length - 1 === 2 && svg.indexOf('>SLEEP</text>') > 0, 'sleep');
assert.ok(svg.indexOf('>48 MIN</text>') > 0 && svg.indexOf('>48</text>') > 0 && svg.indexOf('>ACTIVE</text>') > 0, 'active minutes');
assert.ok(els.corners.innerHTML.indexOf('<select data-zone="ZONE_TR" data-slot-key="SLOT_TR"') > 0 && els.corners.innerHTML.indexOf('<option value="IST" selected>IST \u00B7 India \u00B7 UTC+5:30</option>') > 0, 'a zone picker per place');
assert.ok(els.corners.innerHTML.indexOf('<optgroup label="Activity"><option value="1">Steps</option>') > 0 && els.corners.innerHTML.indexOf('</optgroup><option value="0">None</option>') > 0 &&
  els.corners.innerHTML.indexOf('<optgroup label="Americas"><option value="HST">') > 0, 'pickers in groups, None outside them');
ctx = load({ settings: { SLOT_TL: 35, CENTER_T: 35 }, platform: 'emery' });
svg = screen();
assert.ok(/>[\u25B4\u25BE]\d+%<\/text>/.test(svg) && svg.split(ctx.ICONS.moon).length - 1 === 1 && /A12 12 0 0 [01] 100 95A[\d.]+ 12 0 0 [01] 100 71Z" fill="#ffffff"/.test(svg), 'moon: lit share in the corner, its shape in the subdial');

// Joined corners: runs clockwise, each showing its left end's corner, else its bottom one; emery joins top and bottom only
function owned(join, round) { return config.runs(join, round).map(function (r) { return r.corners.join('+') + ':' + r.owner; }); }
assert.deepStrictEqual(owned(0, true), ['SLOT_TL:SLOT_TL', 'SLOT_TR:SLOT_TR', 'SLOT_BR:SLOT_BR', 'SLOT_BL:SLOT_BL']);
assert.deepStrictEqual(owned(1 | 4, false), ['SLOT_TL+SLOT_TR:SLOT_TL', 'SLOT_BR+SLOT_BL:SLOT_BL']);
assert.deepStrictEqual(owned(2 | 8, false), owned(0, false), 'emery: no sides');
assert.deepStrictEqual(owned(2 | 8, true), ['SLOT_TR+SLOT_BR:SLOT_BR', 'SLOT_BL+SLOT_TL:SLOT_BL'], 'gabbro sides: the bottom corner');
assert.deepStrictEqual(owned(15, true), ['SLOT_BL+SLOT_TL+SLOT_TR+SLOT_BR:SLOT_BL'], 'all four: one ring');
assert.deepStrictEqual(owned(2 | 4 | 8, true), ['SLOT_TR+SLOT_BR+SLOT_BL+SLOT_TL:SLOT_TL'], 'open at the top');
assert.deepStrictEqual(owned(1 | 2, true), ['SLOT_TL+SLOT_TR+SLOT_BR:SLOT_TL', 'SLOT_BL:SLOT_BL'], 'one large, one small');
assert.strictEqual(config.toMessage(config.withDefaults({ JOIN: 21 })).JOIN, 5);
// The owner's bar runs through the gap, the other corner's complication is gone
function tracks(svg) {
  return (svg.match(/<path d="M[^"]*" fill="none" stroke="#000055"/g) || []).map(function (d) { return d.split('"')[1].match(/-?[\d.]+/g).map(Number); });
}
ctx = load({ settings: { SLOT_TL: 1, SLOT_TR: 2, SLOT_BL: 3, SLOT_BR: 4, JOIN: 5 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>6240</text>') > 0 && svg.indexOf('>82%</text>') > 0 && svg.indexOf('>21°</text>') < 0 && svg.indexOf(ctx.ICONS.umbrella) < 0, 'emery joined: steps and battery, no temperature or rain');
assert.ok(tracks(svg).some(function (n) { return n[0] < 30 && n[7] > 170 && n[1] < 60; }), 'the steps bar runs across the top');
assert.ok(els.joins.innerHTML.split('data-join=').length === 3 && els.corners.innerHTML.indexOf('data-corner="SLOT_TR"') > 0, 'emery: two switches');
assert.strictEqual(els['corners-sum'].textContent, 'Steps · Battery');
load({ settings: { SLOT_TL: 1, SLOT_TR: 2, SLOT_BL: 3, SLOT_BR: 4, JOIN: 15 }, platform: 'gabbro' });
svg = screen();
assert.ok(svg.indexOf('>6240</text>') < 0 && svg.indexOf('>82<tspan') > 0 && svg.indexOf('>21°</text>') < 0, 'gabbro ring: the bottom left corner\'s battery alone');
assert.ok(els.joins.innerHTML.split('data-join=').length === 5, 'gabbro: four switches');
console.log('ok');

// AQI and UV as range gauges, calories: corners and subdials
load({ settings: { SLOT_TL: 27, SLOT_TR: 28, SLOT_BL: 29, CENTER_T: 27, CENTER_L: 28, CENTER_R: 29 }, weather: { AQI: 75, UV: 6 }, platform: 'emery' });
svg = screen();
// One pick per family, its kinds beside it: the place keeps the kind's own id
assert.deepStrictEqual([27, 28, 30, 7, 1].map(config.family), [7, 11, 29, 7, 1]);
assert.ok(config.COMPLICATIONS.concat(config.CENTER_COMPLICATIONS).every(function (o) { return config.family(o.value) === o.value; }), 'only families in the pickers');
assert.ok(els.corners.innerHTML.indexOf('<option value="7" selected>Air quality</option>') > 0 &&
  els.corners.innerHTML.indexOf('<select data-variant="SLOT_TL" data-family="7" aria-label="Top left kind"><option value="7">Sections</option><option value="27" selected>Gauge</option>') > 0, 'a kind picker per place');
assert.ok(svg.indexOf('>AQI 75</text>') < 0 && svg.split('>1480</text>').length - 1 === 2 && svg.indexOf('stroke="#ff5500" stroke-width="6"') > 0, 'gauge corner: caption and value apart; calories corner and subdial, a bar of the step goal');
assert.ok(svg.indexOf('>500</text>') < 0 && svg.split('>AQI</text>').length - 1 === 2 && svg.split('>75</text>').length - 1 === 2, 'AQI gauge: no min and max, caption and value in corner and subdial');
load({ settings: { SLOT_TL: 27 }, weather: { AQI: 75 }, platform: 'gabbro' });
assert.ok(screen().indexOf('>AQI 75</text>') > 0 && screen().indexOf('stroke="#aa0000"') > 0, 'gabbro gauge corner: the value leads the arc');
assert.ok(svg.indexOf('>75</text>') > 0 && svg.indexOf('>KCAL</text>') > 0 && svg.split(ctx.ICONS.flame).length - 1 === 2, 'gauge and calories subdials');
assert.ok(svg.indexOf('stroke="#aa0000"') > 0 && svg.indexOf('>AQI</text>') > 0, 'every band color on the gauge, its caption in the subdial');

// The ring complication: drawn over the dial, the numerals under it left out; none on the Time
load({ settings: { SLOT_RING: 14, TEXT_RING: 'Hello there' }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf('>Hello there</text>') > 0 && svg.indexOf('>12</text>') < 0 && svg.indexOf('>3</text>') > 0, 'ring text, the 12 under it gone');
assert.ok(els['ring-sum'].textContent === 'Classic' && els['ring-comp-sum'].textContent === 'Text' && !els['ring-comp-row'].hidden, 'ring complication row in Face');
load({ settings: { SLOT_RING: 1, RING: 2 }, platform: 'diorite' });
svg = screen();
assert.ok(svg.indexOf(ctx.ICONS.footprints) > 0 && svg.indexOf('>00</text>') < 0 && svg.indexOf('>15</text>') > 0, 'ring bar on the sport band, lite');
load({ settings: { SLOT_RING: 14, TEXT_RING: 'Hello there', RING: 2 }, platform: 'gabbro' });
assert.ok(/fill="#000000">Hello there<\/text>/.test(screen()), 'on the sport band: its white stays, the text in its ink');
load({ settings: { SLOT_RING: 58, RING: 2 }, platform: 'emery' });
svg = screen();
assert.ok(svg.indexOf(ctx.ICONS.quiet_fill) < 0 && svg.indexOf(ctx.ICONS.quiet + '" transform') > 0 && svg.indexOf('fill="#AA55FF"') < 0, 'on a band: the icon in its ink, no fill');
var longPlace = 'Llanfairpwllgwyngyll on the island of Anglesey in Wales';
load({ settings: { SLOT_RING: 36 }, weather: { LOCATION: longPlace }, platform: 'diorite' });
svg = screen();
assert.ok(/>Llanfair[^<]*\.\.\.<\/text>/.test(svg) && svg.indexOf(longPlace) < 0, 'ring: a long text cut short with ...');
load({ settings: { SLOT_TL: 36 }, weather: { LOCATION: longPlace }, platform: 'emery' });
assert.ok(screen().indexOf('>' + longPlace + '</text>') > 0, 'corner: still shrunk, not cut');
// Measured, then drawn with the same slot: a draw that trims it (weather's icon and text) still has the whole ring
load({ settings: { SLOT_RING: 12 }, weather: { CONDITION: 2 }, platform: 'emery' });
assert.ok(screen().indexOf('>PT CLOUDY</text>') > 0, 'ring weather: its conditions, not trimmed away');
// Calendar on a band: the other days' boxes the band a shade darker (gray would be solid ink); today's in melon
load({ settings: { SLOT_RING: 6, RING: 2 }, platform: 'gabbro' });
svg = screen();
assert.ok((svg.match(/stroke="#ffaaaa" stroke-width="16"/gi) || []).length === 1 && (svg.match(/stroke="#aaaaaa" stroke-width="16"/gi) || []).length === 4, 'ring calendar on the white sport band: light gray boxes, today melon');
load({ settings: { SLOT_RING: 6, RING: 2, BAND_COLOR: 0xE9 }, platform: 'gabbro' });
assert.ok((screen().match(/stroke="#ffffaa" stroke-width="16"/gi) || []).length === 4, 'a light band whose darker shade would be dark: a shade lighter, its black digits still read');
load({ settings: { SLOT_RING: 6, RING: 2 }, platform: 'diorite' });
var days = (screen().match(/<text font-size="[\d.]+" fill="#000000">\d+<\/text>/g) || []).map(function (t) { return Number(/font-size="([\d.]+)"/.exec(t)[1]); });
assert.ok(days.length === 3 && days[1] > days[0] && days[0] === days[2], 'black and white band, lite: three days, no boxes, today larger instead');
load({ settings: { SLOT_RING: 6 }, platform: 'emery' });
svg = screen();
assert.ok((svg.match(/stroke="#555555" stroke-width="13"/gi) || []).length === 4 && (svg.match(/stroke="#ffaaaa" stroke-width="13"/gi) || []).length === 1, 'ring calendar: five days, yesterday on, today in melon');
var todayBox = /d="M([\d.]+) ([\d.]+)A[\d.]+ [\d.]+ 0 0 1 ([\d.]+) ([\d.]+)" fill="none" stroke="#ffaaaa" stroke-width="13"/i.exec(svg);
assert.ok(todayBox && Math.abs(Number(todayBox[1]) + Number(todayBox[3]) - 200) < 0.1 && Math.abs(todayBox[2] - todayBox[4]) < 0.1, 'ring calendar: today centered on 12');
// The rectangular ring: flat along its top; lite: three days, the weekday and boxes together on 12, today right of it
load({ settings: { SLOT_RING: 6, SQUARE: true }, platform: 'diorite' });
svg = screen();
var flatToday = /d="M([\d.]+) ([\d.]+)A1500 1500 0 0 1 ([\d.]+) ([\d.]+)" fill="none" stroke="#ffffff"/i.exec(svg);
assert.ok(flatToday && Number(flatToday[1]) + Number(flatToday[3]) > 150 && Math.abs(flatToday[2] - flatToday[4]) < 0.5 && flatToday[2] < 30, 'rectangular ring, lite: today flat, right of 12, by the top');
assert.ok((svg.match(/<text font-size="[\d.]+" fill="#[0-9a-f]{6}">\d+<\/text>/gi) || []).length === 3, 'rectangular ring, lite: yesterday to tomorrow');
load({ settings: { SLOT_RING: 14, TEXT_RING: 'Hello there' }, platform: 'basalt' });
assert.ok(screen().indexOf('>Hello there</text>') < 0 && screen().indexOf('>12</text>') > 0 && els['ring-comp-row'].hidden, 'no ring on the Time');
console.log('ok ring');

// Languages. The face's words, in font glyphs only; words.bin has them language by language, as long a block each, in lang.h's order
var i18n = Object.assign({}, require('../src/pkjs/face'), require('../src/pkjs/i18n')), fs = require('fs');
var jsWords = [], wordsBin = fs.readFileSync('resources/words.bin'), langH = fs.readFileSync('src/c/lang.h', 'utf8');
i18n.LANG_CODES.forEach(function (c, i) {
  var w = i18n.FACE[c], size = wordsBin.length / i18n.LANG_CODES.length;
  var own = [].concat(w.days, w.months, w.mons, w.week, w.day, w.weather, w.active, w.sleep, w.points, w.left, w.ago, w.alarm, w.on, w.off);
  assert.deepStrictEqual(wordsBin.toString('utf8', i * size, (i + 1) * size).replace(/\0+$/, '').split('\0'), own, c + ': words.bin matches FACE');
  assert.deepStrictEqual([w.days.length, w.months.length, w.mons.length, w.weather.length, w.points.length, own.length], [7, 12, 12, 9, 8, 57], c + ': as many as lang.h counts');
  jsWords = jsWords.concat(own);
});
assert.ok(/CODES\[\] = "(\w+)"/.exec(fs.readFileSync('src/c/lang.c', 'utf8'))[1] === i18n.LANG_CODES.join('') && i18n.LANG_NAMES.length === i18n.LANG_CODES.length, 'lang.c has the same languages');
assert.deepStrictEqual(langH.match(/W_[A-Z]+ = W_[A-Z]+ \+ \d+/g), ['W_MONTHS = W_DAYS + 7', 'W_MONS = W_MONTHS + 12', 'W_WEEK = W_MONS + 12', 'W_ACTIVE = W_WEATHER + 9', 'W_LEFT = W_POINTS + 8'], 'lang.h: the counts');
// keys.h numbers the message keys as the SDK did at the last build
var keysH = {}, sdkKeys = 'build/js/message_keys.json';
fs.readFileSync('src/c/keys.h', 'utf8').replace(/MESSAGE_KEY_(\w+) (\d+)/g, function (m, k, n) { keysH[k] = Number(n); });
assert.deepStrictEqual(Object.keys(keysH), require('../package.json').pebble.messageKeys, 'keys.h: every key, in order');
if (fs.existsSync(sdkKeys)) {
  var sdk = JSON.parse(fs.readFileSync(sdkKeys, 'utf8'));
  Object.keys(sdk).forEach(function (k) { assert.ok(!(k in keysH) || keysH[k] === sdk[k], k + ': the SDK\'s number'); });
}
var fontChars = require('../package.json').scripts.font.split('"')[1];
assert.ok(jsWords.every(function (w) { return w.split('').every(function (ch) { return fontChars.indexOf(ch) >= 0; }); }), 'face words: font glyphs only');
assert.ok('ÀÁÂÄÇÈÉÊËÌÍÎÏÑÒÓÔÖÙÚÛÜßàáâäçèéêëìíîïñòóôöùúûü'.split('').every(function (ch) { return fontChars.indexOf(ch) >= 0 && config.clean(ch, 2) === ch; }), 'clean() keeps what the font has');
// The page's: every language has every key, and every English text on the page is one
var keys = Object.keys(i18n.PAGE.fr).sort();
i18n.LANG_CODES.slice(1).forEach(function (c) {
  assert.deepStrictEqual(Object.keys(i18n.PAGE[c]).sort(), keys, c + ': every key');
  assert.ok(keys.every(function (k) { return i18n.PAGE[c][k]; }), c + ': no empty text');
});
var html = fs.readFileSync('src/pkjs/config.html', 'utf8'), markup = html.split('<body>')[1].split('<script')[0];
var english = (markup.match(/>[^<]+</g) || []).map(function (t) { return t.slice(1, -1).trim(); })
  .concat((markup.match(/(placeholder|aria-label|data-title)="[^"]+"/g) || []).map(function (a) { return a.split('"')[1]; }))
  .concat((html.match(/_\("[^"]+"/g) || []).map(function (c) { return c.slice(3, -1).replace(/\\'/g, "'"); }))
  .concat(config.COMPLICATIONS.concat(config.CENTER_COMPLICATIONS, config.ZONES, [].concat.apply([], config.VARIANTS)).map(function (o) { return o.group; }).filter(Boolean))
  .concat(config.COMPLICATIONS.concat(config.CENTER_COMPLICATIONS, [].concat.apply([], config.VARIANTS), config.CORNERS, config.CENTERS, config.WEEK_STARTS, config.JOINS).map(function (o) { return o.label; }))
  .concat(config.WHENS.map(function (o) { return o.label; }), ['Every day', 'Weekdays', 'Weekends'])
  .concat(config.DATE_FORMATS, config.API_TYPES, config.SCHEMES, config.HANDS, config.RINGS)
  .filter(function (t) { return t && ['Ultra', '°C km', '°F mi'].indexOf(t) < 0; });  // names, units
var missing = english.filter(function (t) { return !(t in i18n.PAGE.fr); });
assert.deepStrictEqual(missing.filter(function (t, i) { return missing.indexOf(t) === i; }), [], 'every English text has a translation');
assert.deepStrictEqual([i18n.langCode(0, 'de_DE'), i18n.langCode(0, 'pt_BR'), i18n.langCode(0), i18n.langCode(5, 'de_DE')], ['de', 'en', 'en', 'it'], 'Auto: the watch\'s, else English; a picked one wins');
assert.strictEqual(i18n.tr('fr', '{0} of {1}', 3, 8), '3 sur 8');
// The page and preview in French; Auto follows the watch
load({ settings: { LANG: 2, SLOT_TL: 6, DATE_TL: 3, SLOT_TR: 12, SECONDS: 1 }, weather: { CONDITION: 4 }, platform: 'emery' });
svg = screen();
assert.ok(els['scheme-sum'].textContent === 'Noir' && els['corners-sum'].textContent === 'Date · Météo · Batterie · Risque de pluie' && els.status.textContent === 'Enregistré sur la montre', 'french index');
assert.ok(els.freq.innerHTML.indexOf('>Toutes les 3 heures<') > 0 && els.corners.innerHTML.indexOf('<optgroup label="Activité">') > 0 && els.corners.innerHTML.indexOf('>Pas</option>') > 0, 'french pickers');
assert.ok(/>(DIM|LUN|MAR|MER|JEU|VEN|SAM)<\/text>/.test(svg) && /(JANVIER|FÉVRIER|MARS|AVRIL|MAI|JUIN|JUILLET|AOÛT|SEPTEMBRE|OCTOBRE|NOVEMBRE|DÉCEMBRE)<\/text>/.test(svg) && svg.indexOf('>NUAGEUX</text>') > 0, 'french face');
assert.ok(els.lang.innerHTML.indexOf('<option value="2" selected>Français</option>') > 0 && ctx.document.documentElement.lang === 'fr', 'language picked');
load({ settings: { RING: 6 }, language: 'de_DE', platform: 'emery' });
assert.ok(els.lang.innerHTML.indexOf('<option value="0" selected>Automatisch · Deutsch</option>') === 0 && els['ring-sum'].textContent === 'Kompass' && />O<\/text>/.test(screen()), 'auto: the watch\'s German, the compass east an O');
console.log('ok languages');

// Saved faces: the look only, whole and cleaned, 8 at most, the phone's own
var saved = config.withDefaults({ FACES: [{ name: '  Night  ', settings: { RING: 4, TEXT_T: 'Hello', UNITS: 1, APIS: [{}], FACES: [{}] } }, null].concat(new Array(10)) }).FACES;
assert.deepStrictEqual([saved.length, saved[0].name, saved[0].settings.RING, saved[0].settings.TEXT_T, saved[1].settings.RING], [config.FACE_MAX, 'Night', 4, 'Hell', 11]);
assert.ok(['UNITS', 'STEP_GOAL', 'LANG', 'WEEK_START', 'SAVER', 'WEATHER_FREQ', 'WEATHER_PLACE', 'APIS', 'PLUGINS', 'FACES'].every(function (k) { return !(k in saved[0].settings); }), 'what faces share stays out');
assert.strictEqual(config.toMessage(config.withDefaults({ FACES: saved })).FACES, undefined, 'faces are not sent to the watch');
// On the page: add, change, load back, rename, delete; the shared settings stay
function tap(data, id) {
  var b = el();
  b.id = id;
  b.dataset = data;
  clicks[0]({ target: { closest: function () { return b; } } });
  return b;
}
function result() {
  tap({}, 'save');
  return JSON.parse(decodeURIComponent(ctx.location.href.split('#')[1]));
}
ctx = load({ settings: { RING: 4, SLOT_TL: 16, CENTER_T: 14, TEXT_T: 'AB', APIS: [{ title: 'A' }, { title: 'B' }] }, platform: 'emery' });
assert.strictEqual(els['faces-sum'].textContent, 'None yet');
tap({}, 'face-add');
assert.ok(els['faces-sum'].textContent === '1 of 8 \u00B7 Face 1' && els.status.textContent === 'Unsaved changes' && /data-face-load="0" aria-pressed="true"/.test(els.faces.innerHTML), 'added, and the one on');
tap({ ring: '2' });
tap({ units: '1' });
tap({}, 'face-add');
assert.ok(/data-face-load="0" aria-pressed="false"[\s\S]*data-face-load="1" aria-pressed="true"/.test(els.faces.innerHTML), 'the second is on');
var ids = (els.screen.innerHTML + els.faces.innerHTML).match(/ id="curve\d+"/g);
assert.ok(ids.length > 1 && ids.every(function (id, i) { return ids.indexOf(id) === i; }), 'curved text ids are unique across the drawings');
tap({ faceLoad: '0' });
sent = result();
assert.deepStrictEqual([sent.RING, sent.UNITS, sent.FACES.length, sent.FACES[1].settings.RING], [4, 1, 2, 2], 'loaded: its ring, not its units');
// A custom complication removed: renumbered on the saved faces too
tap({ apiRemove: '0' });
sent = result();
assert.deepStrictEqual([sent.SLOT_TL, sent.FACES[0].settings.SLOT_TL, sent.FACES[1].settings.SLOT_TL], [15, 15, 15]);
tap({ apiRemove: '0' });
assert.strictEqual(result().FACES[0].settings.SLOT_TL, 0, 'its places go empty');
// Two taps to delete; a freed name is taken again
var del = tap({ faceRemove: '0' });
assert.ok(del.textContent === 'Tap again to delete' && result().FACES.length === 2, 'one tap: asks');
clicks[0]({ target: { closest: function () { return del; } } });
assert.deepStrictEqual(result().FACES.map(function (f) { return f.name; }), ['Face 2']);
for (var added = 0; added < 10; added++) {
  tap({}, 'face-add');
}
sent = result();
assert.ok(sent.FACES.length === 8 && sent.FACES[1].name === 'Face 1' && els['face-add'].hidden === true, '8 at most');
assert.deepStrictEqual(config.withDefaults(sent).FACES, sent.FACES, 'the same after a round trip');
// A name is text, not markup
load({ settings: { FACES: [{ name: '"><b>', settings: {} }] }, platform: 'emery' });
tap({ faceLoad: '0' });
assert.ok(els.faces.innerHTML.indexOf('value="&quot;>&lt;b>"') > 0 && els.faces.innerHTML.indexOf('<b>') < 0, 'names are escaped');
// Another watch's face: shown and loaded as this one can, kept whole in the list
ctx = load({ settings: { FACES: [{ name: 'Color', settings: { SCHEME: 1, SLOT_TL: 1, SLOT_RING: 6, HAND_COLOR: 0xF0, CENTER_T: 56 } }] }, platform: 'diorite' });
tap({ faceLoad: '0' });
sent = result();
assert.deepStrictEqual([sent.SCHEME, sent.SLOT_TL, sent.HAND_COLOR, sent.CENTER_T], [3, 0, 0, 0]);
assert.deepStrictEqual([sent.FACES[0].settings.SCHEME, sent.FACES[0].settings.SLOT_TL, sent.FACES[0].settings.HAND_COLOR, sent.FACES[0].settings.CENTER_T], [1, 1, 0xF0, 56]);
assert.ok(/data-face-load="0" aria-pressed="true"/.test(els.faces.innerHTML), 'on, as this watch shows it');
console.log('ok saved faces');

// The schedule on the page: off until turned on, and it needs a saved face
ctx = load({ settings: {}, platform: 'emery' });
assert.ok(els.sched.disabled === true && els['sched-body'].hidden === true && els['sched-hint'].textContent === 'Add a face first', 'no faces: no schedule');
ctx = load({ settings: { FACES: [{ name: 'Work', settings: { RING: 1 } }, { name: 'Night', settings: { RING: 2 } }, { name: 'Rain', settings: { RING: 3 } }] }, platform: 'emery' });
tap({}, 'sched');
assert.ok(els.sched.attrs['aria-checked'] === 'true' && els['sched-body'].hidden === false && els['sched-warn'].hidden === false, 'on: its rules, and a word on the face not saved');
var asked = 0, href = ctx.location.href;
document.getElementById('sched-face').reportValidity = function () { asked++; };
tap({}, 'save');
assert.ok(asked === 1 && ctx.location.href === href, 'no standard face: not saved');
ctx = load({ settings: { FACES: [{ name: 'Work', settings: { RING: 1 } }, { name: 'Night', settings: { RING: 2 } }, { name: 'Rain', settings: { RING: 3 } }],
  SCHEDULE: { on: 1, face: 1, rules: [{ face: 0, days: 62, from: 480, to: 1020 }, { face: 2, days: 127, when: 'rain' }] } }, platform: 'emery' });
assert.strictEqual(els['faces-sum'].textContent, '3 of 8 \u00B7 Schedule on \u00B7 Work, Night, Rain');
tap({}, 'rule-add');
assert.ok(els.rules.innerHTML.indexOf('<span>Work<small>Weekdays \u00B7 08:00\u201317:00</small>') > 0 && els.rules.innerHTML.indexOf('<span>Rain<small>Every day \u00B7 All day \u00B7 Raining</small>') > 0, 'rules in words');
tap({ rule: '2', day: '1' });
tap({ rule: '2', day: '2' });
assert.ok(els.rules.innerHTML.indexOf('<small>TUE, WED, THU, FRI, SAT \u00B7') > 0, 'single days');
tap({ ruleUp: '2' });
sent = result();
assert.deepStrictEqual(sent.SCHEDULE.rules.map(function (r) { return [r.face, r.days, r.from, r.to, r.when]; }), [[0, 62, 480, 1020, ''], [0, 124, 480, 1080, ''], [2, 127, 0, 0, 'rain']]);
assert.deepStrictEqual(config.withDefaults(sent).SCHEDULE, sent.SCHEDULE, 'the same after a round trip');
// A face deleted takes its rules along; the others keep theirs under their new number
del = tap({ faceRemove: '0' });
assert.strictEqual(del.textContent, 'Tap again to delete it and its rules');
clicks[0]({ target: { closest: function () { return del; } } });
sent = result();
assert.deepStrictEqual([sent.SCHEDULE.face, sent.SCHEDULE.rules], [0, [{ face: 1, days: 127, from: 0, to: 0, when: 'rain' }]]);
// The standard one deleted: another is to be picked; the last one: the schedule is off
[0, 0].forEach(function () {
  del = tap({ faceRemove: '0' });
  assert.ok(els.sched.attrs['aria-checked'] === 'true');
  clicks[0]({ target: { closest: function () { return del; } } });
});
assert.deepStrictEqual(result().SCHEDULE, { on: 0, face: -1, rules: [] });
// What comes in broken goes out whole
assert.deepStrictEqual(config.withDefaults({ FACES: [{}], SCHEDULE: { on: true, face: 4, rules: [null, { face: 1 }, { face: 0, days: 999, from: -5, to: 9999, when: 'x' }] } }).SCHEDULE,
  { on: 1, face: -1, rules: [{ face: 0, days: 999 & 127, from: 0, to: 1439, when: '' }] });
assert.ok(!('SCHEDULE' in config.toMessage(config.withDefaults())), 'the watch is not sent it');

// The phone's part, index.js whole, on a stub phone: a store, a watch that takes messages, a clock
(function () {
  var realDate = Date, realTimeout = setTimeout, realInterval = setInterval, realLog = console.log;
  console.log = function () {};
  var store = {}, on = {}, got = [], timer = null, reachable = true, now = 0;
  function at(day, h, m) { now = new realDate(2026, 5, day, h, m || 0).getTime(); }  // June 2026: the 1st is a Monday
  global.Date = class extends realDate { constructor(...a) { super(...(a.length ? a : [now])); } static now() { return now; } };
  global.localStorage = { getItem: function (k) { return k in store ? store[k] : null; }, setItem: function (k, v) { store[k] = String(v); }, removeItem: function (k) { delete store[k]; } };
  global.setTimeout = function (f, ms) { if (ms > 1000) { timer = f; } else { f(); } };
  global.clearTimeout = function () { timer = null; };
  global.setInterval = function () {};
  global.Pebble = {
    addEventListener: function (type, fn) { on[type] = fn; },
    getActiveWatchInfo: function () { return { platform: 'emery' }; },
    sendAppMessage: function (m, ok, fail) { if (reachable) { got.push(m); ok(); } else { fail('away'); } }
  };
  Object.defineProperty(global, 'navigator', { configurable: true, value: { geolocation: { getCurrentPosition: function () {} } } });
  ['index', 'schedule', 'send', 'weather', 'api', 'plugin'].forEach(function (f) { delete require.cache[require.resolve('../src/pkjs/' + f)]; });
  require('../src/pkjs/index');
  // The rings the watch was sent since the last look
  function rings() { return got.splice(0).filter(function (m) { return 'RING' in m; }).map(function (m) { return m.RING; }).join(); }
  function tick(day, h, m) { at(day, h, m); timer(); return rings(); }
  function save(s) { on.webviewclosed({ response: encodeURIComponent(JSON.stringify(s)) }); return rings(); }
  var plain = { SLOT_TL: 1, SLOT_TR: 3, SLOT_BL: 0, SLOT_BR: 0, CENTER_T: 14, CENTER_L: 0, CENTER_R: 0, CENTER_B: 0 };  // no weather
  function ring(n) { return { name: 'R' + n, settings: Object.assign({}, plain, { RING: n }) }; }
  // 1 standard; 2 weekdays 9 to 17; 3 from Friday 22:00 to 6:00; 4 in quiet time; 5 when it rains
  var s = Object.assign({}, plain, { RING: 9, UNITS: 1, FACES: [1, 2, 3, 4, 5].map(ring), SCHEDULE: { on: 0, face: 0, rules: [
    { face: 3, days: 127, from: 0, to: 0, when: 'quiet' }, { face: 1, days: 62, from: 540, to: 1020, when: '' },
    { face: 2, days: 32, from: 1320, to: 360, when: '' }] } });
  at(1, 8);
  on.ready();
  assert.ok(rings() === '' && timer === null, 'nothing saved: nothing sent, no timer');
  assert.ok(save(s) === '9' && timer === null, 'schedule off: what was saved');
  s.SCHEDULE.on = 1;
  assert.strictEqual(save(s), '1', 'turned on: the standard face, at once');
  assert.ok(JSON.parse(store[config.SETTINGS_KEY]).RING === 1 && JSON.parse(store[config.SETTINGS_KEY]).UNITS === 1, 'kept as loaded, units and all');
  assert.deepStrictEqual([tick(1, 8, 59), tick(1, 9), tick(1, 9, 1), tick(1, 16, 59), tick(1, 17)], ['', '2', '', '', '1'], 'a range: its end is not in it');
  // One picked by hand stays until the schedule wants another
  s.RING = 8;
  assert.deepStrictEqual([save(s), tick(1, 18), tick(2, 8, 59), tick(2, 9)], ['8', '', '', '2']);
  // Past midnight, by the day it starts on
  assert.deepStrictEqual([tick(4, 23), tick(5, 22), tick(6, 5, 59), tick(6, 6), tick(6, 22), tick(7, 2)], ['1', '3', '', '1', '', '']);
  // Out of reach: tried again each minute, the face due by then
  reachable = false;
  assert.deepStrictEqual([tick(8, 9), tick(8, 9, 1)], ['', '']);
  reachable = true;
  assert.deepStrictEqual([tick(8, 9, 2), tick(8, 9, 3)], ['2', '']);
  // Quiet time, as the watch tells; the first rule wins
  on.appmessage({ payload: { ASLEEP: 0, WATCH_STATE: 1 } });
  assert.strictEqual(rings(), '4');
  on.appmessage({ payload: { ASLEEP: 0, WATCH_STATE: 2 } });
  assert.strictEqual(rings(), '2', 'on the charger is another matter');
  on.ready();
  assert.ok(got.some(function (m) { return m.WATCH_STATE === 0; }) && rings() === '', 'started again: asks the watch, sends no face twice');
  // The weather: asked for though no complication shows it; stale rain is none
  var forecasts = 0, code = 61;
  Object.defineProperty(global, 'navigator', { configurable: true, value: { geolocation: { getCurrentPosition: function (ok) { ok({ coords: { latitude: 1, longitude: 2 } }); } } } });
  global.XMLHttpRequest = function () {
    this.open = function () {};
    this.send = function () { forecasts++; this.status = 200; this.responseText = JSON.stringify({ current: { weather_code: code, is_day: 1 },
      daily: { temperature_2m_min: [1], temperature_2m_max: [2], precipitation_probability_max: [3], sunrise: ['2026-06-08T06:00'], sunset: ['2026-06-08T21:00'] } }); this.onload(); };
  };
  s.SCHEDULE.rules = [{ face: 4, days: 127, from: 0, to: 0, when: 'rain' }, { face: 2, days: 127, from: 0, to: 0, when: 'night' }];
  assert.ok(save(s) === '1' && forecasts === 1, 'not known yet: the standard face, and the weather fetched');
  assert.strictEqual(tick(8, 10), '5', 'rain');
  code = 0;
  assert.deepStrictEqual([tick(8, 16, 1), tick(8, 21), tick(9, 5, 59), tick(9, 6)], ['1', '3', '', '1'], 'none after 6 hours without news, then dark and light');
  global.Date = realDate; global.setTimeout = realTimeout; global.setInterval = realInterval; console.log = realLog;
})();
console.log('ok schedule');

// getWeather asks only what the face shows: nothing at all without a weather complication, the AQI only for its own
function fetched(settings) {
  var urls = [];
  global.localStorage = { getItem: function (k) { return k === config.SETTINGS_KEY ? JSON.stringify(settings) : null; }, setItem: function () {} };
  // node has a navigator of its own, read-only
  Object.defineProperty(global, 'navigator', { configurable: true, value: { geolocation: { getCurrentPosition: function (ok) { urls.push('position'); ok({ coords: { latitude: 1, longitude: 2 } }); } } } });
  global.XMLHttpRequest = function () {
    this.open = function (m, url) { urls.push(url.split('/')[2]); };
    this.send = function () { this.status = 200; this.responseText = '{"current":{},"daily":{"temperature_2m_min":[1],"temperature_2m_max":[2],"precipitation_probability_max":[3]}}'; this.onload(); };
  };
  global.Pebble = { sendAppMessage: function () {} };
  require('../src/pkjs/weather')();
  return urls.join(' ');
}
// A picked place: its coordinates, no position asked, and its own name for the Location complication
var PICKED = { name: 'Rome', label: 'Rome, Lazio, Italy', lat: 41.9, lon: 12.5 };
assert.deepStrictEqual(config.withDefaults({ WEATHER_PLACE: PICKED, WEATHER_FREQ: '60' }), Object.assign(config.withDefaults(), { WEATHER_PLACE: PICKED, WEATHER_FREQ: 60 }));
assert.deepStrictEqual([config.withDefaults({ WEATHER_PLACE: { name: 'x', lat: 'no', lon: 1 } }).WEATHER_PLACE, config.withDefaults({ WEATHER_FREQ: 7 }).WEATHER_FREQ], [null, 30], 'a place without coordinates is the phone\'s; an unknown interval is 30');
var NO_WEATHER = { SLOT_TL: 1, SLOT_TR: 3, SLOT_BL: 6, SLOT_BR: 8, CENTER_T: 14, CENTER_L: 35, CENTER_R: 31, CENTER_B: 6 };
assert.strictEqual(fetched(NO_WEATHER), '', 'no weather complication: no position, no request');
assert.strictEqual(fetched(Object.assign({}, NO_WEATHER, { SLOT_TL: 2 })), 'position api.open-meteo.com', 'temperature: the forecast alone');
assert.strictEqual(fetched(Object.assign({}, NO_WEATHER, { CENTER_T: 44 })), 'position api.open-meteo.com', 'pressure: the forecast');
assert.strictEqual(fetched(Object.assign({}, NO_WEATHER, { CENTER_T: 67 })), 'position api.open-meteo.com', 'snowfall: the forecast');
assert.strictEqual(fetched(Object.assign({}, NO_WEATHER, { CENTER_T: 27, CENTER_L: 36 })), 'position api.open-meteo.com air-quality-api.open-meteo.com api.bigdatacloud.net', 'AQI and location: theirs too');
assert.strictEqual(fetched(Object.assign({}, NO_WEATHER, { CENTER_T: 27, CENTER_L: 36, WEATHER_PLACE: PICKED })), 'api.open-meteo.com air-quality-api.open-meteo.com', 'picked place: no position, no reverse geocoding');
console.log('ok weather');
