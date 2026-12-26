#include "weather.h"
#include "draw.h"
#include "lang.h"
#include "message.h"

// Bumped when Weather changes shape. Fields added at the end don't count: a
// shorter saved copy leaves them as initialized below.
#define PK_WEATHER 25

Weather g_weather = { .wind = -1, .feels = FEELS_UNKNOWN, .snow = -1 };

void weather_init(void) {
  persist_read_data(PK_WEATHER, &g_weather, sizeof(g_weather));
}

#define FIELD(key, field) { MESSAGE_KEY_##key, offsetof(Weather, field) }
static const struct { uint16_t key; uint8_t at; } FIELDS[] = {  // int16_t each
  FIELD(TEMP, temp), FIELD(TEMP_MIN, temp_min), FIELD(TEMP_MAX, temp_max), FIELD(RAIN, rain), FIELD(AQI, aqi),
  FIELD(UV, uv), FIELD(HUMIDITY, humidity), FIELD(CONDITION, condition), FIELD(ELEVATION, elevation),
  FIELD(SUNRISE, sunrise), FIELD(SUNSET, sunset), FIELD(WIND, wind), FIELD(WIND_DIR, wind_dir),
  FIELD(PRESSURE, pressure), FIELD(FEELS, feels), FIELD(SNOW, snow), FIELD(SNOW_FALLEN, snow_fallen),
};

bool weather_handle_message(DictionaryIterator *iter, bool *changed) {
  int32_t v;
  if (!message_int(iter, MESSAGE_KEY_TEMP, &v)) {
    return false;
  }
  Weather old = g_weather;
  for (unsigned i = 0; i < ARRAY_LENGTH(FIELDS); i++) {
    if (message_int(iter, FIELDS[i].key, &v)) {
      *(int16_t *)((uint8_t *)&g_weather + FIELDS[i].at) = v;
    }
  }
  // Left as they were when the phone couldn't name the place.
  message_text(iter, MESSAGE_KEY_LOCATION, g_weather.place, sizeof(g_weather.place));
  message_text(iter, MESSAGE_KEY_LOCATION_CODE, g_weather.place_code, sizeof(g_weather.place_code));
  message_int(iter, MESSAGE_KEY_RAIN_START, &g_weather.rain_start);
  Tuple *r = dict_find(iter, MESSAGE_KEY_RAIN_HOURS);
  if (r && r->type == TUPLE_BYTE_ARRAY) {
    memset(g_weather.rain_hours, 0, sizeof(g_weather.rain_hours));
    memcpy(g_weather.rain_hours, r->value->data, r->length < RAIN_HOURS ? r->length : RAIN_HOURS);
  }
  g_weather.valid = true;
  // The same weather again (the phone sends it whole when it starts): no flash
  // write, no redraw.
  *changed = memcmp(&old, &g_weather, sizeof(g_weather)) != 0;
  if (*changed) {
    persist_write_data(PK_WEATHER, &g_weather, sizeof(g_weather));
  }
  return true;
}

int weather_rain_hour(int dh) {
  int i = (int)(time(NULL) / 3600 - g_weather.rain_start) + dh;
  if (!g_weather.valid || !g_weather.rain_start || i < 0 || i >= RAIN_HOURS) {
    return -1;
  }
  return g_weather.rain_hours[i];
}

const char *weather_icon(void) {
  static const char *const ICON[] = {
    ICON_SUN, ICON_MOON, ICON_SUN_CLOUD, ICON_MOON_CLOUD, ICON_CLOUD, ICON_FOG, ICON_RAIN, ICON_SNOW, ICON_STORM,
  };
  int i = g_weather.valid ? g_weather.condition : -1;
  return i >= 0 && i < (int)ARRAY_LENGTH(ICON) ? ICON[i] : NULL;
}

const char *weather_name(void) {
  return word(W_WEATHER + g_weather.condition);
}
