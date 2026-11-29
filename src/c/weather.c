#include "weather.h"
#include "draw.h"
#include "lang.h"

// Bumped when Weather changes shape. Fields added at the end don't count: a
// shorter saved copy leaves them as initialized below.
#define PK_WEATHER 25

Weather g_weather = { .wind = -1, .feels = FEELS_UNKNOWN };

void weather_init(void) {
  persist_read_data(PK_WEATHER, &g_weather, sizeof(g_weather));
}

bool weather_handle_message(DictionaryIterator *iter, bool *changed) {
  Tuple *t = dict_find(iter, MESSAGE_KEY_TEMP);
  if (!t) {
    return false;
  }
  Weather old = g_weather;
  g_weather.temp = t->value->int32;
  const struct { uint32_t key; int16_t *dst; } fields[] = {
    { MESSAGE_KEY_TEMP_MIN, &g_weather.temp_min },
    { MESSAGE_KEY_TEMP_MAX, &g_weather.temp_max },
    { MESSAGE_KEY_RAIN,     &g_weather.rain },
    { MESSAGE_KEY_AQI,      &g_weather.aqi },
    { MESSAGE_KEY_UV,       &g_weather.uv },
    { MESSAGE_KEY_HUMIDITY, &g_weather.humidity },
    { MESSAGE_KEY_CONDITION, &g_weather.condition },
    { MESSAGE_KEY_ELEVATION, &g_weather.elevation },
    { MESSAGE_KEY_SUNRISE,  &g_weather.sunrise },
    { MESSAGE_KEY_SUNSET,   &g_weather.sunset },
    { MESSAGE_KEY_WIND,     &g_weather.wind },
    { MESSAGE_KEY_WIND_DIR, &g_weather.wind_dir },
    { MESSAGE_KEY_PRESSURE, &g_weather.pressure },
    { MESSAGE_KEY_FEELS,    &g_weather.feels },
  };
  for (unsigned i = 0; i < ARRAY_LENGTH(fields); i++) {
    Tuple *f = dict_find(iter, fields[i].key);
    if (f) {
      *fields[i].dst = f->value->int32;
    }
  }
  // Left as they were when the phone couldn't name the place.
  const struct { uint32_t key; char *dst; size_t size; } texts[] = {
    { MESSAGE_KEY_LOCATION,      g_weather.place,      sizeof(g_weather.place) },
    { MESSAGE_KEY_LOCATION_CODE, g_weather.place_code, sizeof(g_weather.place_code) },
  };
  for (unsigned i = 0; i < ARRAY_LENGTH(texts); i++) {
    Tuple *f = dict_find(iter, texts[i].key);
    if (f && f->type == TUPLE_CSTRING) {
      strncpy(texts[i].dst, f->value->cstring, texts[i].size - 1);
      texts[i].dst[texts[i].size - 1] = '\0';
    }
  }
  Tuple *r = dict_find(iter, MESSAGE_KEY_RAIN_START);
  if (r) {
    g_weather.rain_start = r->value->int32;
  }
  r = dict_find(iter, MESSAGE_KEY_RAIN_HOURS);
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
  return words()->weather[g_weather.condition];
}
