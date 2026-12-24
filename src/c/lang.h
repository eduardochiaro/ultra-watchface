#pragma once
#include <pebble.h>

// The face's words, in the order scripts/inline-config.mjs writes them from
// FACE in src/pkjs/i18n.js: one block a language in resources/words.bin.
enum {
  W_DAYS,                       // short, Sunday first
  W_MONTHS = W_DAYS + 7,        // in full
  W_MONS = W_MONTHS + 12,       // short
  W_WEEK = W_MONS + 12, W_DAY,  // the Date heads: week number, day of year
  W_WEATHER,                    // weather_icon() order
  W_ACTIVE = W_WEATHER + 9, W_SLEEP,
  W_POINTS,                     // compass points from N, clockwise
  W_LEFT = W_POINTS + 8, W_AGO, // after a count of days: to come, gone
  W_ALARM,                      // the next alarm's name
  W_ON, W_OFF,                  // a status: bluetooth, quiet time
  W_COUNT
};

// Word W_*, in the LANG setting's language; Auto (0): the watch's, English if
// not one of these. "" if they could not be loaded. Good until the language changes.
const char *word(int i);
