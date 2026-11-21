#include "complications.h"
#include "../settings.h"
#include "../weather.h"

// How warm, blue to red: every 64-color step around the hue wheel, one per
// 3°C, below 0 to 33 and up. The arc is a gradient of them from today's min to
// its max.
static const uint8_t SHADES[] = {
  GColorBlueMoonARGB8, GColorVividCeruleanARGB8, GColorCyanARGB8, GColorMediumSpringGreenARGB8,
  GColorMalachiteARGB8, GColorGreenARGB8, GColorBrightGreenARGB8, GColorSpringBudARGB8,
  GColorYellowARGB8, GColorChromeYellowARGB8, GColorOrangeARGB8, GColorRedARGB8,
};

#define STOPS 12  // samples along the arc

static void temp_shades(uint8_t out[STOPS]) {
  const Weather *w = &g_weather;
  for (int i = 0; i < STOPS; i++) {
    int t = w->temp_min + (w->temp_max - w->temp_min) * (2 * i + 1) / (2 * STOPS);
    int c = g_settings.imperial ? (t - 32) * 5 / 9 : t;
    out[i] = SHADES[clamp_i32((c + 3) / 3, 0, ARRAY_LENGTH(SHADES) - 1)];
  }
}

// Today's range as min and max, the thumb and the label at the current temperature.
static int temp_range(char min[16], char max[16], char now[16]) {
  const Weather *w = &g_weather;
  if (!w->valid) {
    return -1;
  }
  int span = w->temp_max - w->temp_min;
  snprintf(min, 16, "%d", w->temp_min);
  snprintf(max, 16, "%d", w->temp_max);
  snprintf(now, 16, "%d°", w->temp);
  return span > 0 ? clamp_i32((w->temp - w->temp_min) * 100 / span, 0, 100) : 50;
}

void comp_temp_draw(GContext *ctx, const Slot *s) {
  char min[16] = "", max[16] = "", now[16] = "--";
  uint8_t fill[STOPS];
  int pct = temp_range(min, max, now);
  temp_shades(fill);
  comp_range_draw(ctx, s, pct, min, max, now, fill, STOPS);
}

void center_temp_draw(GContext *ctx, GPoint c) {
  char min[16] = "", max[16] = "", now[16] = "--";
  uint8_t fill[STOPS];
  int pct = temp_range(min, max, now);
  temp_shades(fill);
  center_range_draw(ctx, c, pct, min, max, now, NULL, fill, STOPS);
}

// "21°", or "--" unknown.
static void degrees(char buf[16], int t) {
  if (g_weather.valid && t != FEELS_UNKNOWN) {
    snprintf(buf, 16, "%d°", t);
  } else {
    snprintf(buf, 16, "--");
  }
}

// The temperature alone, large, along the arc's middle.
void comp_temp_now_draw(GContext *ctx, const Slot *s) {
  char now[16];
  degrees(now, g_weather.temp);
  text_draw_along(ctx, now, slot_mid(s, 0), s->center, COMP_TEXT + 6, GColorWhite);
}

// No ring: the temperature across the subdial.
void center_temp_now_draw(GContext *ctx, GPoint c) {
  char now[16];
  degrees(now, g_weather.temp);
  center_fit_text(ctx, now, c, (SUB_R + 2) * 4 / 5, 2 * SUB_R, GColorWhite);
}

// "24° 21°" centered on the arc: what it feels like, large, then the temperature
// smaller and dimmer.
void comp_feels_draw(GContext *ctx, const Slot *s) {
  char feels[16], now[16];
  degrees(feels, g_weather.feels);
  degrees(now, g_weather.temp);
  Slot b = *s;
  int left = slot_left_end(&b);
  int w = text_width(ctx, feels, COMP_TEXT + 4) + COMP_GAP + b.thickness / 2 + text_width(ctx, now, COMP_TEXT);
  slot_trim(&b, left, (slot_len(&b) - w) / 2);
  comp_label(ctx, &b, left, feels, COMP_TEXT + 4, GColorWhite);
  comp_label(ctx, &b, left, now, COMP_TEXT, GColorLightGray);
}

// No ring: what it feels like across the subdial, the temperature under it, dimmer.
void center_feels_draw(GContext *ctx, GPoint c) {
  char feels[16], now[16];
  degrees(feels, g_weather.feels);
  degrees(now, g_weather.temp);
  center_fit_text(ctx, feels, GPoint(c.x, c.y - 2), SUB_TEXT + 3, 2 * SUB_R, GColorWhite);
  text_draw(ctx, now, GPoint(c.x, c.y + SUB_LOW + 1), SUB_SMALL, GColorLightGray);
}
