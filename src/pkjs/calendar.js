// The Next event complication, from the phone's calendar plugin (calendar/event,
// see PLUGINS.md): no fetch here, the Pebble app pushes a change when there is one.
// No plugins (an older Pebble app, plugins off): nothing is sent, the watch shows "--".

var config = require('./config');
var send = require('./send');
var EVENT_ID = 55;  // COMP_EVENT in src/c/complications/complications.h

var sub = null, sent = '';

function shown() {
  var s = config.savedSettings();
  return config.CORNERS.concat(config.CENTERS).some(function (p) { return s[p.key] === EVENT_ID; });
}

function reading(p, shape) {
  return p && p[shape];
}

// envelope: the source's update. Instances come soonest first; an all-day event
// starts at midnight, so it would hide the day's meetings: the first timed one wins.
function buildMessage(envelope) {
  var all = (envelope && envelope.instances) || [];
  function allDay(e) {
    var b = reading(e.properties.all_day, 'boolean');
    return !!(b && b.value);
  }
  var e = all.filter(function (i) { return i.properties && !allDay(i); })[0] || all.filter(function (i) { return i.properties; })[0];
  var p = e ? e.properties : {};
  var start = reading(p.starts_at, 'timestamp'), end = reading(p.ends_at, 'timestamp');
  if (!start) {
    return { EVENT_NAME: '', EVENT_START: 0, EVENT_END: 0, EVENT_ALLDAY: 0 };
  }
  var name = reading(p.name, 'longText') || reading(p.name, 'shortText') || {};
  return {
    EVENT_NAME: config.clean(name.text || '', 24),  // name[25] in complications/event.c
    EVENT_START: start.value,
    EVENT_END: end ? end.value : start.value,
    EVENT_ALLDAY: allDay(e) ? 1 : 0
  };
}

function onData(envelope) {
  var msg = buildMessage(envelope), json = JSON.stringify(msg);
  if (json === sent) { return; }
  sent = json;
  send(msg, null, function (err) {
    console.log('Event send failed: ' + JSON.stringify(err));
    sent = '';
  });
}

// Subscribed while a place shows it. Called again after Settings: it may be gone,
// or new, and the watch's copy may be stale.
function start() {
  if (sub) {
    sub.unsubscribe();
    sub = null;
  }
  sent = '';
  if (!shown() || typeof Pebble.subscribeToSource !== 'function') { return; }
  sub = Pebble.subscribeToSource({
    category: 'calendar',
    item: 'event',
    properties: ['name', 'starts_at', 'ends_at', 'all_day'],
    onData: onData,
    // Not the end of it: a pending permission, or the plugin busy, may pass.
    onError: function (err) { console.log('calendar/event: ' + err.code + ' ' + err.message); }
  });
}

module.exports = { start: start, buildMessage: buildMessage, EVENT_ID: EVENT_ID };
