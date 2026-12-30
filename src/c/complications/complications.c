#include "complications.h"
#include "../settings.h"

typedef void (*ComplicationDraw)(GContext *ctx, const Slot *s);

static const ComplicationDraw DRAW[COMP_COUNT] = {
  [COMP_STEPS]   = comp_steps_draw,
  [COMP_TEMP]    = comp_temp_draw,
  [COMP_TEMP_NOW] = comp_temp_now_draw,
  [COMP_FEELS]   = comp_feels_draw,
  [COMP_BATTERY] = comp_battery_draw,
  [COMP_RAIN]    = comp_rain_draw,
  [COMP_HEART]   = comp_heart_draw,
  [COMP_DISTANCE] = comp_distance_draw,
  [COMP_AQI]     = comp_aqi_draw,
  [COMP_ELEVATION] = comp_elevation_draw,
  [COMP_UV]      = comp_uv_draw,
  [COMP_HUMIDITY] = comp_humidity_draw,
  [COMP_SUN]     = comp_sun_draw,
  [COMP_BEAT]    = comp_beat_draw,
  [COMP_WIND]    = comp_wind_draw,
  [COMP_AQI_GAUGE] = comp_aqi_gauge_draw,
  [COMP_UV_GAUGE] = comp_uv_gauge_draw,
  [COMP_CALORIES] = comp_calories_draw,
  [COMP_CALORIES_ACTIVE] = comp_calories_active_draw,
  [COMP_TIME]    = comp_time_draw,
  [COMP_SLEEP]   = comp_sleep_draw,
  [COMP_ACTIVE]  = comp_active_draw,
  [COMP_MOON]    = comp_moon_draw,
  [COMP_LOCATION] = comp_location_draw,
  [COMP_WEEK]    = comp_week_draw,
  [COMP_YEAR]    = comp_year_draw,
  [COMP_MONTH]   = comp_month_draw,
  [COMP_DAY]     = comp_day_draw,
  [COMP_WEEK_PROGRESS] = comp_week_progress_draw,
  [COMP_PRESSURE] = comp_pressure_draw,
  [COMP_RAIN_HOURLY] = comp_rain_hourly_draw,
  [COMP_WEATHER] = comp_weather_draw,
  [COMP_WEATHER_TEMP] = comp_weather_temp_draw,
  [COMP_ALARM]   = comp_alarm_draw,
  [COMP_BLUETOOTH] = comp_bluetooth_draw,
  [COMP_QUIET]   = comp_quiet_draw,
  [COMP_SNOW]    = comp_snow_draw,
  [COMP_SNOW_BAR] = comp_snow_bar_draw,
  [COMP_SNOW_GAUGE] = comp_snow_gauge_draw,
  [COMP_STEPS_GAUGE] = comp_steps_gauge_draw,
  [COMP_STEPS_TEXT] = comp_steps_text_draw,
  [COMP_DISTANCE_GAUGE] = comp_distance_gauge_draw,
  [COMP_DISTANCE_TEXT] = comp_distance_text_draw,
  [COMP_CALORIES_GAUGE] = comp_calories_gauge_draw,
  [COMP_CALORIES_TEXT] = comp_calories_text_draw,
  [COMP_CALORIES_ACTIVE_GAUGE] = comp_calories_active_gauge_draw,
  [COMP_CALORIES_ACTIVE_TEXT] = comp_calories_active_text_draw,
};

void complication_draw(ComplicationId id, GContext *ctx, const Slot *s) {
  int api = api_index(id);
  if (api >= 0) {
    comp_api_draw(ctx, s, api);
  } else if (id < COMP_COUNT && DRAW[id]) {
    DRAW[id](ctx, s);
  }
}

// How far a reading moves before the face is drawn again for it.
#define HEART_STEP 3   // bpm
#define KCAL_STEP  10  // total calories

static int32_t health(HealthMetric metric) {
#if defined(PBL_HEALTH)
  return health_service_sum_today(metric);
#else
  return 0;
#endif
}

// Weather, API values, text and the place change with a message: 0 here.
uint32_t complication_stamp(ComplicationId id, const struct tm *t) {
  switch (id) {
    case COMP_HOURS:
    case COMP_HOURS_PLAIN:
    case COMP_AMPM: {
      return t->tm_hour;
    }
    case COMP_MINUTES:
    case COMP_MINUTES_PLAIN:
    case COMP_TIME:
    case COMP_ZONE:
    case COMP_BEAT: {
      return t->tm_hour * 60 + t->tm_min;
    }
    case COMP_SUN: {
      return sun_stamp(t);
    }
    case COMP_ALARM: {  // no event when one is set: polled with the tick; its time doesn't move, so the 12/24h style too
      time_t at = 0;
      return (alarm_service_peek_next(&at) ? (uint32_t)at : 0) * 2 + clock_is_24h_style();
    }
    case COMP_BLUETOOTH: {  // its event redraws at once; this keeps the stamp in step
      return connection_service_peek_pebble_app_connection();
    }
    case COMP_QUIET: {  // no event: polled with the tick
      return quiet_time_is_active();
    }
    case COMP_CALENDAR:
    case COMP_CALENDAR_PLAIN:
    case COMP_WEEK:
    case COMP_YEAR:
    case COMP_MONTH:
    case COMP_COUNTDOWN: {
      return t->tm_mday;
    }
    case COMP_DAY: {  // a % at a time
      return (t->tm_hour * 60 + t->tm_min) * 100 / (24 * 60);
    }
    case COMP_WEEK_PROGRESS: {  // the same, from the week's first day
      int day = (t->tm_wday + 6 - g_settings.week_start) % 7;
      return (day * 24 * 60 + t->tm_hour * 60 + t->tm_min) * 100 / (7 * 24 * 60);
    }
    case COMP_RAIN_HOURLY: {  // its sections move on with the hour
      return time(NULL) / 3600;
    }
    case COMP_BATTERY: {
      BatteryChargeState b = battery_state_service_peek();
      return b.charge_percent | b.is_charging << 8;
    }
    case COMP_HEART: {
      // A pulse wanders a beat or two every minute: the same stamp until it
      // is HEART_STEP off the one last stamped, or comes and goes.
      static int shown;
      int bpm = 0;
#if defined(PBL_HEALTH)
      bpm = health_service_peek_current_value(HealthMetricHeartRateBPM);
#endif
      if (abs(bpm - shown) >= HEART_STEP || !bpm != !shown) {
        shown = bpm;
      }
      return shown;
    }
    case COMP_STEPS_GAUGE:
    case COMP_STEPS_TEXT:
    case COMP_STEPS: {
      return health(HealthMetricStepCount);
    }
    // Distance and calories have the step goal's bar, a % at a time. The distance
    // shows 0.1 km. Resting calories tick up all day: KCAL_STEP of them at a time.
    case COMP_DISTANCE_GAUGE:
    case COMP_DISTANCE_TEXT:
    case COMP_DISTANCE: {
      return step_pct() + health(HealthMetricWalkedDistanceMeters) / 100;
    }
    case COMP_CALORIES_GAUGE:
    case COMP_CALORIES_TEXT:
    case COMP_CALORIES: {
      return step_pct() + (health(HealthMetricActiveKCalories) + health(HealthMetricRestingKCalories)) / KCAL_STEP;
    }
    case COMP_CALORIES_ACTIVE_GAUGE:
    case COMP_CALORIES_ACTIVE_TEXT:
    case COMP_CALORIES_ACTIVE: {
      return step_pct() + health(HealthMetricActiveKCalories);
    }
    case COMP_ACTIVE: {
      return health(HealthMetricActiveSeconds) / 60;
    }
    case COMP_SLEEP: {
      return health(HealthMetricSleepSeconds) / 60;
    }
    default: {
      api_ready(id);
      return 0;
    }
  }
}

// Icons are private-use glyphs (U+E000 on, 0xEE in UTF-8); anything else is a
// name, at label size.
static int icon_size(const char *icon) {
  return (uint8_t)icon[0] == 0xEE ? COMP_ICON : COMP_TEXT;
}

// Px between it and the label it leads (along): a name needs a word space.
static int icon_gap(const char *icon) {
  return icon_size(icon) == COMP_ICON ? COMP_GAP : 2 * COMP_GAP;
}

int comp_fit(const char *txt, int size, int width) {
  int w = text_width(txt, size);  // grows with size
  return w > width ? size * width / w : size;
}

// comp_fit(), no smaller than `min`: past it the end gives way to "...", in
// place (3 characters or more go for the 3 dots). Whole characters, no space before.
int comp_clip(char *txt, int size, int min, int width) {
  int fit = comp_fit(txt, size, width);
  for (int n = (int)strlen(txt) - 3; fit < min && n > 0; n--) {
    while (n > 0 && ((txt[n] & 0xC0) == 0x80 || txt[n - 1] == ' ')) {
      n--;
    }
    strcpy(txt + n, "...");
    fit = comp_fit(txt, size, width);
  }
  return fit < min ? min : fit;
}

int comp_fit_text(const Slot *s, char *buf, size_t n, const char *txt, int size, int width) {
  if (buf != txt) {  // it may be its own buffer
    snprintf(buf, n, "%s", txt);
  }
  if (!s->ring) {
    return comp_fit(buf, size, width);
  }
  return comp_clip(buf, size, size < COMP_TEXT ? size : COMP_TEXT, width);
}

// comp_end_label at any size and color.
void comp_label(GContext *ctx, Slot *s, int end, const char *txt, int size, GColor color) {
  int w = text_width(txt, size);
  text_draw_along(ctx, txt, slot_past(s, end, -w / 2), s->center, size, color);
  slot_trim(s, end, w + COMP_GAP + s->thickness / 2);
}

// Bar: value label on the left, filling from the left. A long label shrinks to
// leave half the slot to the bar.
void comp_fill_gauge(GContext *ctx, const Slot *s, int pct, GColor fill, GColor track,
                     const char *label, const char *icon) {
  pct = clamp_i32(pct, 0, 100);
  int left = slot_left_end(s);
  Slot b = *s;
  if (icon) {
    comp_icon(ctx, &b, icon, fill);
  }
  char buf[64];
  int size = comp_fit_text(&b, buf, sizeof(buf), label, COMP_TEXT, slot_len(&b) / 2);
  comp_label(ctx, &b, left, buf, size, GColorWhite);
  slot_arc(ctx, &b, 0, 100, track);
  if (pct > 0) {
    slot_arc(ctx, &b, left, left ? 100 - pct : pct, fill);
  }
}

// Each shade runs on to `pct` over the one before, so its cap rounds the join.
// The arc from its start to `pct` in `n` shades spread evenly over the whole
// arc; `flip`: it starts at the 100 end.
static void shaded_arc(GContext *ctx, const Slot *s, bool flip, int pct, const uint8_t *fill, int n) {
  for (int i = 0; i < n; i++) {
    int p = i * 100 / n;
    if (p >= pct) {
      break;
    }
    if (i && fill[i] == fill[i - 1]) {
      continue;
    }
    slot_arc(ctx, s, flip ? 100 - p : p, flip ? 100 - pct : pct, (GColor){ .argb = fill[i] });
  }
}

void comp_range_draw(GContext *ctx, const Slot *slot, int pct, const char *min, const char *max,
                     const char *value, const uint8_t *fill, int n) {
  Slot b = *slot, *s = &b;
  if (SLOT_ALONG(s)) {
    // No room beside the arc: the value leads, like comp_band_gauge_draw's, then min, the gauge
    // and max, those two dimmer.
    int left = slot_left_end(s);
    char buf[64];
    int size = comp_fit_text(s, buf, sizeof(buf), value, COMP_TEXT, slot_len(s) / 2);
    comp_label(ctx, s, left, buf, size, GColorWhite);
    if (pct < 0) {
      slot_arc(ctx, s, 0, 100, COMP_TRACK);
      return;
    }
    comp_label(ctx, s, left, min, COMP_TEXT, GColorLightGray);
    comp_label(ctx, s, 100 - left, max, COMP_TEXT, GColorLightGray);
    shaded_arc(ctx, s, left, 100, fill, n);
    slot_dot(ctx, s, left ? 100 - pct : pct, s->thickness / 2, 2, GColorWhite, GColorBlack);
    return;
  }
  int size = comp_fit(value, COMP_TEXT + 2, slot_len(slot));
  if (pct < 0) {
    slot_arc(ctx, s, 0, 100, COMP_TRACK);
  } else {
    int lo = slot_left_end(s);
    comp_end_label(ctx, s, lo, min);
    comp_end_label(ctx, s, 100 - lo, max);
    shaded_arc(ctx, s, lo, 100, fill, n);
    slot_dot(ctx, s, lo ? 100 - pct : pct, s->thickness / 2, 2, GColorWhite, GColorBlack);
  }
  // Centered, not on the thumb: near min/max it would run off the arc end.
  text_draw_along(ctx, value, slot_mid(s, COMP_THUMB), s->center, size, GColorWhite);
}

void center_range_draw(GContext *ctx, GPoint c, int pct, const char *min, const char *max,
                       const char *value, const char *name, const uint8_t *fill, int n) {
  Slot s = center_ring(c);
  if (pct < 0) {
    slot_arc(ctx, &s, 0, 100, COMP_TRACK);
  } else {
    shaded_arc(ctx, &s, false, 100, fill, n);
    slot_dot(ctx, &s, pct, SUB_T / 2 + 1, 1, GColorWhite, GColorBlack);
    // The ring's gap fits about 3 characters a side.
    if (strlen(min) <= 3 && strlen(max) <= 3) {
      text_draw(ctx, min, GPoint(c.x - 7, c.y + SUB_LOW), SUB_SMALL, GColorLightGray);
      text_draw(ctx, max, GPoint(c.x + 7, c.y + SUB_LOW), SUB_SMALL, GColorLightGray);
    }
  }
  bool named = name && name[0];  // an empty one: the value centered, as with none
  if (named) {
    text_draw(ctx, name, GPoint(c.x, c.y - 7), SUB_SMALL - 1, GColorWhite);
  }
  center_fit_text(ctx, value, GPoint(c.x, c.y + (named ? 2 : -1)), SUB_TEXT, 2 * SUB_R - SUB_T - 4, GColorWhite);
}

#define BANDS_MAX 8

void comp_sections(GContext *ctx, const Slot *s, bool flip, const uint8_t *argb, int n, int mark) {
  int32_t span = s->a1 - s->a0;
  int32_t inset = span * (s->thickness + 2) / (2 * slot_len(s));  // its cap and half the gap
  for (int i = 0; i < n; i++) {
    int at = flip ? n - 1 - i : i;
    Slot b = *s;
    b.a0 = s->a0 + span * at / n + inset;
    b.a1 = s->a0 + span * (at + 1) / n - inset;
    if (i == mark) {
      b.thickness += 2;  // 1px bigger all round, the gaps beside it half as wide
    }
    slot_arc(ctx, &b, 0, 100, argb[i] ? (GColor){ .argb = argb[i] } : COMP_TRACK);
  }
}

// A section per band, lit in their own colors up to the band `v` is in, the
// rest track. Their count.
static int band_colors(int v, const Band *bands, uint8_t argb[BANDS_MAX]) {
  int n = 0;
  bool lit = v >= 0;
  do {
    argb[n] = lit ? bands[n].argb : 0;
    lit = lit && v > bands[n].to;
  } while (bands[n++].to != INT16_MAX && n < BANDS_MAX);
  return n;
}

// Sections captioned at their left end, the value curved by the middle. Gabbro
// has no room beside the arc: caption and value both lead, "AQI 42 SECTIONS".
void comp_band_draw(GContext *ctx, const Slot *slot, int v, const Band *bands, const char *caption, const char *text) {
  char value[12] = "--";
  if (v >= 0) {
    snprintf(value, sizeof(value), "%d", v);
  }
  if (!text) {
    text = value;
  }
  Slot s = *slot;
  int left = slot_left_end(&s);
  char label[48];
  if (SLOT_ALONG(&s)) {
    snprintf(label, sizeof(label), "%s%s%s", caption, caption[0] ? " " : "", text);
  } else {
    snprintf(label, sizeof(label), "%s", caption);
    text_draw_along(ctx, text, slot_mid(slot, COMP_THUMB), slot->center, comp_fit(text, COMP_TEXT + 2, slot_len(&s)), GColorWhite);
  }
  if (label[0]) {  // none (an API one with no header): the sections take it all
    char buf[sizeof(label)];
    int size = comp_fit_text(&s, buf, sizeof(buf), label, COMP_TEXT, slot_len(&s) / 2);
    comp_label(ctx, &s, left, buf, size, GColorWhite);
  }
  uint8_t argb[BANDS_MAX];
  int n = band_colors(v, bands, argb);
  comp_sections(ctx, &s, left, argb, n, -1);
}

void center_band_draw(GContext *ctx, GPoint c, int v, const Band *bands, const char *caption, const char *text) {
  char buf[12] = "--";
  if (v >= 0) {
    snprintf(buf, sizeof(buf), "%d", v);
  }
  uint8_t argb[BANDS_MAX];
  int n = band_colors(v, bands, argb);
  Slot s = center_ring(c);
  comp_sections(ctx, &s, false, argb, n, -1);
  center_fit_text(ctx, text ? text : buf, GPoint(c.x, c.y - 1), SUB_TEXT, 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, caption, GPoint(c.x, c.y + SUB_LOW), SUB_SMALL, GColorWhite);
}

// The bands' colors into `fill`, their count into *n; where `v` falls along
// them at even widths, in %, -1 for unknown.
static int band_pct(int v, const Band *bands, int top, uint8_t fill[BANDS_MAX], int *n) {
  int count = 0;
  do {
    fill[count] = bands[count].argb;
  } while (bands[count++].to != INT16_MAX && count < BANDS_MAX);
  *n = count;
  if (v < 0) {
    return -1;
  }
  int i = 0, lo = 0;
  while (v > bands[i].to) {
    lo = bands[i++].to;
  }
  int hi = bands[i].to == INT16_MAX ? top : bands[i].to;
  return clamp_i32((i * 100 + (v - lo) * 100 / (hi - lo)) / count, 0, 100);
}

// Laid out like comp_band_draw, the sections one shaded arc with a thumb.
void comp_band_gauge_draw(GContext *ctx, const Slot *slot, int v, const Band *bands, int top, const char *caption) {
  uint8_t fill[BANDS_MAX];
  int n, pct = band_pct(v, bands, top, fill, &n);
  char value[12] = "--";
  if (v >= 0) {
    snprintf(value, sizeof(value), "%d", v);
  }
  Slot s = *slot;
  int left = slot_left_end(&s);
  char label[24];
  if (SLOT_ALONG(&s)) {
    snprintf(label, sizeof(label), "%s %s", caption, value);
  } else {
    snprintf(label, sizeof(label), "%s", caption);
    text_draw_along(ctx, value, slot_mid(slot, COMP_THUMB), slot->center, COMP_TEXT + 2, GColorWhite);
  }
  comp_label(ctx, &s, left, label, comp_fit(label, COMP_TEXT, slot_len(&s) / 2), GColorWhite);
  if (pct < 0) {
    slot_arc(ctx, &s, 0, 100, COMP_TRACK);
    return;
  }
  shaded_arc(ctx, &s, left, 100, fill, n);
  slot_dot(ctx, &s, left ? 100 - pct : pct, s.thickness / 2, 2, GColorWhite, GColorBlack);
}

// The caption above the value, no min and max.
void center_band_gauge_draw(GContext *ctx, GPoint c, int v, const Band *bands, int top, const char *caption) {
  uint8_t fill[BANDS_MAX];
  int n, pct = band_pct(v, bands, top, fill, &n);
  char value[16] = "--";
  if (v >= 0) {
    snprintf(value, sizeof(value), "%d", v);
  }
  center_range_draw(ctx, c, pct, "", "", value, caption, fill, n);
}

void comp_goal_gauge_draw(GContext *ctx, const Slot *slot, const char *label, const char *icon, GColor color,
                          const uint8_t *fill, int n) {
  int pct = clamp_i32(step_pct(), 0, 100);
  Slot s = *slot;
  int left = slot_left_end(&s);
  comp_icon(ctx, &s, icon, color);
  char buf[16];
  int size = comp_fit_text(&s, buf, sizeof(buf), label, COMP_TEXT, slot_len(&s) / 2);
  comp_label(ctx, &s, left, buf, size, GColorWhite);
  shaded_arc(ctx, &s, left, 100, fill, n);
  slot_dot(ctx, &s, left ? 100 - pct : pct, s.thickness / 2, 2, GColorWhite, GColorBlack);
}

void center_goal_gauge_draw(GContext *ctx, GPoint c, const char *value, const char *unit, const char *icon,
                            GColor color, const uint8_t *fill, int n) {
  Slot s = center_ring(c);
  shaded_arc(ctx, &s, false, 100, fill, n);
  slot_dot(ctx, &s, clamp_i32(step_pct(), 0, 100), SUB_T / 2 + 1, 1, GColorWhite, GColorBlack);
  if (SUB_R < 16) {  // the small screens: it would run into the ring
    unit = NULL;
  }
  if (unit) {
    text_draw(ctx, unit, GPoint(c.x, c.y - SUB_UNIT), SUB_SMALL - 1, GColorWhite);
  }
  center_fit_text(ctx, value, GPoint(c.x, c.y + (unit ? 2 : -1)), SUB_TEXT + (unit ? 1 : 2), 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, icon, GPoint(c.x, c.y + SUB_LOW + 2), 10, color);
}

void center_icon_text_draw(GContext *ctx, GPoint c, const char *icon, GColor color, const char *value, const char *unit) {
  text_draw(ctx, icon, GPoint(c.x, c.y - SUB_R + 3), 10, color);
  center_fit_text(ctx, value, GPoint(c.x, c.y + (unit ? 2 : 4)), SUB_TEXT + (unit ? 2 : 4), 2 * SUB_R - 4, GColorWhite);
  if (unit) {
    text_draw(ctx, unit, GPoint(c.x, c.y + SUB_LOW + 2), SUB_SMALL + 1, GColorWhite);
  }
}

// No bar: the text curved along the arc's middle, the icon toward the corner.
// Along: "ICON 72 BPM" centered on the arc. A long text shrinks to fit the slot.
void comp_icon_text(GContext *ctx, const Slot *s, const char *icon, GColor color, const char *txt) {
  if (SLOT_ALONG(s)) {
    comp_icon_fill_text(ctx, s, icon, color, NULL, color, txt);
    return;
  }
  Slot b = *s;
  text_draw_along(ctx, txt, slot_mid(s, 0), s->center, comp_fit(txt, COMP_TEXT + 2, slot_len(s)), GColorWhite);
  comp_icon(ctx, &b, icon, color);
}

void comp_icon_fill_text(GContext *ctx, const Slot *s, const char *icon, GColor color, const char *fill, GColor fill_color, const char *txt) {
  int isize = icon_size(icon);
  if (SLOT_ALONG(s)) {
    Slot b = *s;
    int left = slot_left_end(&b), w = text_width(icon, isize);
    int lead = w + icon_gap(icon);
    char buf[64];
    int size = comp_fit_text(&b, buf, sizeof(buf), txt, COMP_TEXT, slot_len(&b) - lead);
    txt = buf;
    slot_trim(&b, left, (slot_len(&b) - lead - text_width(txt, size)) / 2);
    GPoint at = slot_past(&b, left, -w / 2);
    if (fill && !theme_is_on()) {  // on a band: in its ink, the outline alone
      text_draw_along(ctx, fill, at, b.center, isize, fill_color);
    }
    text_draw_along(ctx, icon, at, b.center, isize, color);
    slot_trim(&b, left, lead);
    comp_label(ctx, &b, left, txt, size, GColorWhite);
    return;
  }
  // The icon in the corner, the text on the arc on the same ray from the center.
  GPoint at = slot_corner(s, COMP_GAP + COMP_ICON / 2);
  int32_t ray = atan2_lookup(at.x - s->center.x, s->center.y - at.y);  // polar()'s angle: sin is x, -cos is y
  if (fill) {
    text_draw(ctx, fill, at, isize, fill_color);
  }
  text_draw(ctx, icon, at, isize, color);
  text_draw_arc(ctx, txt, s->center, ray, s->radius, comp_fit(txt, COMP_TEXT + 2, slot_len(s)), GColorWhite);
}

// Label laid along the arc at an end; the arc is trimmed to make room so
// label + arc stay inside the slot's original span.
void comp_end_label(GContext *ctx, Slot *s, int end, const char *txt) {
  comp_label(ctx, s, end, txt, COMP_TEXT, GColorWhite);
}

// Just past the arc, toward the screen corner. Along a slot: the icon goes
// along the arc at its left end, which is trimmed like for a label.
void comp_icon(GContext *ctx, Slot *s, const char *icon, GColor color) {
  int size = icon_size(icon);
  if (SLOT_ALONG(s)) {
    int end = slot_left_end(s), w = text_width(icon, size);
    text_draw_along(ctx, icon, slot_past(s, end, -w / 2), s->center, size, color);
    slot_trim(s, end, w + icon_gap(icon));
    return;
  }
  text_draw(ctx, icon, slot_corner(s, COMP_GAP + COMP_ICON / 2), size, color);
}
