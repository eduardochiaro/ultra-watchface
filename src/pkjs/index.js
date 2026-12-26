var PAGE = require('./page');  // config.html + config.js, built in by npm run build
var config = require('./config');
var getWeather = require('./weather');
var api = require('./api');
var plugin = require('./plugin');
var send = require('./send');
var schedule = require('./schedule');

var weatherTimer;
// The watch's battery saver has the face asleep: an hour at least between refreshes.
// ponytail: lost when pkjs restarts under a sleeping face, back at the next sleep;
// ask the watch on 'ready' without a schedule too if that hour of full rate matters.
var asleep = false;

// The weather timer, at the saved refresh interval.
function scheduleWeather() {
  clearInterval(weatherTimer);
  var minutes = config.savedSettings().WEATHER_FREQ;
  weatherTimer = setInterval(function() { getWeather(true); }, (asleep ? Math.max(minutes, 60) : minutes) * 60 * 1000);
}

function platform() {
  var watch = Pebble.getActiveWatchInfo && Pebble.getActiveWatchInfo();
  return watch && watch.platform;
}

// Settings first, then weather and the API complications: units and the
// complications themselves may have changed.
function sendSettings(settings, ok, fail) {
  send(config.toMessage(settings, platform()), function() {
    getWeather();
    api.start();
    plugin.start(true);
    if (ok) { ok(); }
  }, function(err) {
    console.log('Settings send failed: ' + JSON.stringify(err));
    if (fail) { fail(); }
  });
}

// Puts saved face `i` on the watch, as loading it on the settings page and
// saving would. Not delivered: checkSchedule() tries again at the next minute.
var switching = false;
function switchTo(i, settings) {
  var own = settings.FACES[i].settings;
  Object.keys(own).forEach(function(k) { settings[k] = own[k]; });
  config.fitWatch(settings, platform());
  localStorage.setItem(config.SETTINGS_KEY, JSON.stringify(settings));
  switching = true;
  sendSettings(settings, function() {
    switching = false;
    schedule.wear(i);
  }, function() { switching = false; });
}

function checkSchedule() {
  var settings = config.savedSettings(), i = schedule.due(settings.SCHEDULE, new Date());
  if (i >= 0 && i !== schedule.worn() && !switching) { switchTo(i, settings); }
}

// Looks at the schedule as each minute starts, while there is one.
var scheduleTimer;
function startSchedule() {
  clearTimeout(scheduleTimer);
  var s = config.savedSettings().SCHEDULE;
  if (!s.on) { return; }
  // What the watch is up to, asked: what it told while no one listened is lost.
  if (schedule.asksWatch(s)) { send({ WATCH_STATE: 0 }); }
  (function next() {
    scheduleTimer = setTimeout(function() {
      checkSchedule();
      next();
    }, 60000 - Date.now() % 60000 + 200);
  })();
}

// The watch falls asleep or wakes. Awake again: what it missed, now.
// And what the schedule can go by: quiet time, its battery.
Pebble.addEventListener('appmessage', function(e) {
  if (!e.payload) { return; }
  if (e.payload.WATCH_STATE !== undefined) {
    schedule.heard(e.payload.WATCH_STATE);
    checkSchedule();
  }
  if (e.payload.ASLEEP === undefined || !!e.payload.ASLEEP === asleep) { return; }
  asleep = !asleep;
  scheduleWeather();
  api.start(asleep);
  if (!asleep) { getWeather(true); }
});

Pebble.addEventListener('ready', function() {
  getWeather();
  api.start();
  plugin.start();
  scheduleWeather();
  // By what the watch was up to last time; its answer puts that right.
  checkSchedule();
  startSchedule();
});

// The page is handed over whole, with the saved settings, the last weather,
// API and plugin values, the installed plugins, and the watch model and language
// written into it.
Pebble.addEventListener('showConfiguration', function() {
  var watch = Pebble.getActiveWatchInfo && Pebble.getActiveWatchInfo();
  var weather = null, apis = null;
  try { weather = JSON.parse(localStorage.getItem(getWeather.WEATHER_KEY)); } catch (e) {}
  var plugins = null;
  try { apis = JSON.parse(localStorage.getItem(api.API_KEY)); } catch (e) {}
  try { plugins = JSON.parse(localStorage.getItem(plugin.PLUGIN_KEY)); } catch (e) {}
  var state = { settings: config.savedSettings(), weather: weather, api: apis, plugin: plugins, plugins: plugin.catalogue(), platform: watch && watch.platform, language: watch && watch.language };
  var json = JSON.stringify(state).replace(/</g, '\\u003c');
  var page = PAGE.replace('var STATE = null; //$$STATE$$', function() {
    return 'var STATE = ' + json + ';';
  });
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(page));
});

// The settings page, while open, asks for a plugin source's items (Pebble app 2.0):
// { peek: { uuid, category, item } } -> { envelope } (null: none to be had).
Pebble.addEventListener('configmessage', function(e) {
  var data = e.data;
  try { data = typeof data === 'string' ? JSON.parse(data) : data; } catch (err) { data = null; }
  if (!data || !data.peek) { return e.respond(null); }
  plugin.peek(data.peek, function(envelope) { e.respond({ envelope: envelope }); });
});

// A schedule just turned on or changed starts at once; else what was saved stays
// on until the schedule wants another face.
Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) { return; }  // cancelled
  var settings;
  try {
    settings = config.withDefaults(JSON.parse(decodeURIComponent(e.response)));
  } catch (err) {
    return;
  }
  var before = JSON.stringify(config.savedSettings().SCHEDULE);
  var i = schedule.due(settings.SCHEDULE, new Date());
  if (i >= 0 && JSON.stringify(settings.SCHEDULE) !== before) {
    schedule.wear(-1);  // until it's delivered
    switchTo(i, settings);
  } else {
    localStorage.setItem(config.SETTINGS_KEY, JSON.stringify(settings));
    schedule.wear(i);
    sendSettings(settings);
  }
  scheduleWeather();
  startSchedule();
});
