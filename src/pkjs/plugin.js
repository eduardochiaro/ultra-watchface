// Plugin complications: a reading from any plugin installed in the Pebble app
// (2.0 and later, see PLUGINS.md), picked on the settings page. Each one in use
// is subscribed to; the Pebble app pushes a change when there is one, and the
// watch gets it as an API complication's message, past the API ones
// (complications/api.c). No plugins (an older Pebble app): nothing is sent.

var config = require('./config');
var i18n = require('./i18n');
var send = require('./send');
var short = require('./api').short;
// Last message per complication, for the settings preview and to skip resends.
// ponytail: -2 since the watch's text[] grew and dropped what it had: all go again once.
var PLUGIN_KEY = 'ultra-plugin-2';

// The shapes a corner or subdial can draw: no bitmaps, no series.
var SHAPES = ['shortText', 'longText', 'numericValue', 'boolean', 'timestamp'];

// What the settings page offers: every installed plugin's readings, as
// [{ uuid, name, sources: [{ category, item, multiple, properties: { name: [shapes] } }] }].
// multiple: a list of items (calendar events), else always one (the phone).
function catalogue() {
  var all = typeof Pebble.enumeratePlugins === 'function' ? Pebble.enumeratePlugins() : [];
  if (typeof all === 'string') {
    try {
      all = JSON.parse(all);
    } catch (e) {
      all = [];
    }
  }
  return (Array.isArray(all) ? all : []).map(function (p) {
    var sources = [];
    (p.sources || []).forEach(function (s) {
      var properties = {};
      Object.keys(s.properties || {}).forEach(function (name) {
        var shapes = s.properties[name].filter(function (shape) { return SHAPES.indexOf(shape) >= 0; });
        if (shapes.length) {
          properties[name] = shapes;
        }
      });
      if (!Object.keys(properties).length) {
        return;
      }
      (s.items || []).forEach(function (item) {
        sources.push({ category: s.category, item: item, multiple: !!s.supportsMultiple, properties: properties });
      });
    });
    return { uuid: p.uuid, name: p.name, sources: sources };
  }).filter(function (p) { return p.sources.length; });
}

// The readings a complication needs: its own, and those its patterns name.
function needs(p) {
  var out = [p.property];
  [p.header, p.text, p.min, p.max].join(' ').replace(config.PLUGIN_PATTERN, function (m, name) {
    if (out.indexOf(name) < 0) {
      out.push(name);
    }
  });
  return out;
}

// A range end: '' the plugin's own, else a number or {{reading}} patterns
// filled with their number readings (NaN for one with none: no range).
function bound(s, props, own) {
  if (s === '') {
    return own;
  }
  return Number(s.replace(config.PLUGIN_PATTERN, function (m, name) {
    var r = props[name];
    return r && r.numericValue && typeof r.numericValue.value === 'number' ? r.numericValue.value : 'NaN';
  }));
}

// p: a settings.PLUGINS entry, i its number. envelope: the source's update, or
// null for none yet ('--' on the watch). Same message as api.js's buildMessage.
function buildMessage(p, i, envelope, words) {
  // What it shows: config.pluginShows, as the settings page previews it.
  words = words || i18n.FACE.en;
  var instance = envelope && envelope.instances && envelope.instances[p.index];
  var props = (instance && instance.properties) || {}, r = props[p.property];
  var fixed = !/\{\{/.test(p.header);
  var msg = { API_INDEX: config.API_MAX + i, API_TYPE: p.type, API_NAME: fixed ? config.clean(p.header, 5) : '--',
    API_TEXT: '--', API_PCT: -1, API_MIN: '', API_MAX: '', API_COLOR: p.color || 0 };
  if (!instance) {
    return msg;
  }
  var shows = config.pluginShows(p, props, words);
  msg.API_NAME = shows.name;
  msg.API_TEXT = shows.text;
  var n = r && r.numericValue;
  if (p.type === 0 || !n || typeof n.value !== 'number') {
    return msg;
  }
  // Bar, gauge and sections: the value between the range set here, else the plugin's own.
  var min = bound(p.min, props, n.min), max = bound(p.max, props, n.max);
  if (max > min) {
    msg.API_PCT = Math.max(0, Math.min(100, Math.round((n.value - min) * 100 / (max - min))));
    msg.API_MIN = short(min);
    msg.API_MAX = short(max);
  }
  return msg;
}

// For the settings page: a source's items as they are now, for its Which one
// list and a preview. Its first update, or null after 5 s, an error, or no plugins.
function peek(source, done) {
  var sub = null, timer = null, finished = false;
  function finish(envelope) {
    if (finished) {
      return;
    }
    finished = true;
    clearTimeout(timer);
    if (sub) {
      sub.unsubscribe();
    }
    done(envelope);
  }
  if (typeof Pebble.subscribeToSource !== 'function') {
    return done(null);
  }
  timer = setTimeout(function () { finish(null); }, 5000);
  sub = Pebble.subscribeToSource({
    category: source.category,
    item: source.item,
    plugin: source.uuid || undefined,
    limit: 10,
    onData: finish,
    onError: function () { finish(null); }
  });
  if (finished) {
    sub.unsubscribe();  // it answered before subscribeToSource returned
  }
}

// A plugin may push a reading every second; each one sent is a Bluetooth message,
// a flash write and a whole redraw for the watch. One a minute each at most: the
// first goes at once, the last of those that came meanwhile when the minute is up.
var MIN_GAP = 60 * 1000;
var subs = [], sent = [], held = [], gaps = [];

function keep() {
  localStorage.setItem(PLUGIN_KEY, JSON.stringify(sent));
}

function update(msg, i) {
  if (gaps[i]) {
    held[i] = msg;
    return;
  }
  if (push(msg, i)) {
    gaps[i] = setTimeout(function () {
      var last = held[i];
      gaps[i] = held[i] = null;
      if (last) {
        update(last, i);
      }
    }, MIN_GAP);
  }
}

// Sent, unless it is what the watch has.
function push(msg, i) {
  if (JSON.stringify(msg) === JSON.stringify(sent[i])) {
    return false;
  }
  sent[i] = msg;
  keep();
  send(msg, null, function (err) {
    console.log('Plugin ' + i + ' send failed: ' + JSON.stringify(err));
    sent[i] = null;
  });
  return true;
}

// Subscribed while a place shows it. changed: after Settings, where a number
// may now be another reading: each starts at '--', not at what it showed before.
function start(changed) {
  subs.forEach(function (sub) { sub.unsubscribe(); });
  subs = [];
  gaps.forEach(clearTimeout);
  gaps = [];
  held = [];
  localStorage.removeItem('ultra-plugin');  // the old PLUGIN_KEY
  try {
    sent = changed ? [] : JSON.parse(localStorage.getItem(PLUGIN_KEY)) || [];
  } catch (e) {
    sent = [];
  }
  if (changed) {
    keep();
  }
  if (typeof Pebble.subscribeToSource !== 'function') {
    return;
  }
  var settings = config.savedSettings(), places = config.PLACES;
  var watch = Pebble.getActiveWatchInfo && Pebble.getActiveWatchInfo();
  var words = i18n.FACE[i18n.langCode(settings.LANG, watch && watch.language)];
  settings.PLUGINS.forEach(function (p, i) {
    if (!p.category || !places.some(function (place) { return settings[place.key] === config.PLUGIN_ID + i; })) {
      return;
    }
    if (changed) {
      push(buildMessage(p, i, null, words), i);
    }
    subs.push(Pebble.subscribeToSource({
      category: p.category,
      item: p.item,
      plugin: p.uuid || undefined,
      properties: needs(p),
      limit: p.index + 1,
      onData: function (envelope) { update(buildMessage(p, i, envelope, words), i); },
      // Not the end of it: a pending permission, or the plugin busy, may pass.
      onError: function (err) { console.log(p.category + '/' + p.item + ': ' + err.code + ' ' + err.message); }
    }));
  });
}

module.exports = { start: start, needs: needs, catalogue: catalogue, buildMessage: buildMessage, peek: peek, PLUGIN_KEY: PLUGIN_KEY };
