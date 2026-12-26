// Which saved face the schedule wants now (config.js, cleanSchedule()). index.js
// asks once a minute, and when the watch tells what it is up to.

var config = require('./config');
var getWeather = require('./weather');
var FACE_KEY = 'ultra-schedule';    // the face it last put on the watch: one picked by hand stays until it wants another
var WATCH_KEY = 'ultra-watch';      // the watch's last WATCH_STATE
var WEATHER_AGE = 6 * 3600 * 1000;  // rain older than this is no news: two refreshes at the slowest
// WATCH_* in src/c/ultra-watchface.c
var WATCH = { quiet: 1, charging: 2, low: 4 };

function stored(key) {
  try { return JSON.parse(localStorage.getItem(key)); } catch (e) { return null; }
}

// ponytail: the sun's times are the weather place's, read on the phone's clock:
// off for a place picked in another time zone.
function holds(when, date) {
  if (!when) { return true; }
  if (WATCH[when]) { return !!(stored(WATCH_KEY) & WATCH[when]); }
  var w = stored(getWeather.WEATHER_KEY);
  if (!w) { return false; }
  if (when === 'day' || when === 'night') {
    var min = date.getHours() * 60 + date.getMinutes(), light = min >= w.SUNRISE && min < w.SUNSET;
    return w.SUNRISE !== w.SUNSET && light === (when === 'day');
  }
  var fresh = date.getTime() - stored(getWeather.TIME_KEY) < WEATHER_AGE;
  return fresh && (when === 'snow' ? w.CONDITION === 7 : w.CONDITION === 6 || w.CONDITION === 8);  // a storm rains
}

// The days are the ones a range starts on: Friday 22:00 to 06:00 is on early on Saturday.
function inTime(r, date) {
  var min = date.getHours() * 60 + date.getMinutes(), day = date.getDay();
  function on(d) { return !!(r.days & (1 << d)); }
  if (r.from < r.to) { return on(day) && min >= r.from && min < r.to; }
  if (r.from === r.to) { return on(day); }
  return (on(day) && min >= r.from) || (on((day + 6) % 7) && min < r.to);
}

// The face for `date`, an index in FACES: the first rule's that applies, else
// the standard one. -1: no schedule.
function due(schedule, date) {
  if (!schedule.on || schedule.face < 0) { return -1; }
  var rule = schedule.rules.filter(function(r) { return inTime(r, date) && holds(r.when, date); })[0];
  return rule ? rule.face : schedule.face;
}

// Does a rule wait for something only the watch knows?
function asksWatch(schedule) {
  return !!schedule.on && schedule.rules.some(function(r) { return WATCH[r.when]; });
}

module.exports = {
  due: due,
  asksWatch: asksWatch,
  heard: function(state) { localStorage.setItem(WATCH_KEY, JSON.stringify(state)); },
  worn: function() { var i = stored(FACE_KEY); return i === null ? -1 : i; },
  wear: function(i) { localStorage.setItem(FACE_KEY, JSON.stringify(i)); }
};
