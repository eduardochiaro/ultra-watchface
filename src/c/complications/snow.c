#include "complications.h"
#include "../settings.h"
#include "../weather.h"

// `v` mm of snow in the unit setting, no unit: "3.4", a whole number from 10
// on, "0" for none; false and "--" when the day's is unknown.
static bool snow_text(char *buf, size_t n, int v) {
  if (!g_weather.valid || g_weather.snow < 0) {
    snprintf(buf, n, "--");
    return false;
  }
  if (g_settings.imperial) {
    v = (v * 100 + 127) / 254;  // mm to tenths of an inch; mm are tenths of a cm
  }
  if (v >= 100 || v % 10 == 0) {
    snprintf(buf, n, "%d", (v + 5) / 10);
  } else {
    snprintf(buf, n, "%d.%d", v / 10, v % 10);
  }
  return true;
}

// "3.4cm"
static void snow_label(char *buf, size_t n, int v) {
  if (snow_text(buf, n - 2, v)) {
    strcat(buf, g_settings.imperial ? "in" : "cm");
  }
}

// No bar: the snow cloud and the amount, like the elevation.
void comp_snow_draw(GContext *ctx, const Slot *s) {
  char buf[12];
  snow_label(buf, sizeof(buf), g_weather.snow);
  comp_icon_text(ctx, s, ICON_SNOW, GColorCeleste, buf);
}

// Laid out like the wind: the snow cloud, the amount big under it, the unit below.
void center_snow_draw(GContext *ctx, GPoint c) {
  char buf[12];
  snow_text(buf, sizeof(buf), g_weather.snow);
  text_draw(ctx, ICON_SNOW, GPoint(c.x, c.y - SUB_R + 3), 10, GColorCeleste);
  center_fit_text(ctx, buf, GPoint(c.x, c.y + 2), SUB_TEXT + 2, 2 * SUB_R - 4, GColorWhite);
  text_draw(ctx, g_settings.imperial ? "in" : "cm", GPoint(c.x, c.y + SUB_LOW + 2), SUB_SMALL + 1, GColorWhite);
}

// How much of the day's has fallen, %; -1 for unknown or no snow today: a bare track.
static int snow_pct(void) {
  return g_weather.valid && g_weather.snow > 0 ? clamp_i32(g_weather.snow_fallen * 100 / g_weather.snow, 0, 100) : -1;
}

// The day's amount, the bar how much of it has fallen. Rain's blue: on white,
// the snow cloud's own is fainter than the track.
void comp_snow_bar_draw(GContext *ctx, const Slot *s) {
  char buf[12];
  snow_label(buf, sizeof(buf), g_weather.snow);
  comp_fill_gauge(ctx, s, snow_pct(), GColorPictonBlue, COMP_TRACK, buf, ICON_SNOW);
}

// The same around the ring, laid out like the distance.
void center_snow_bar_draw(GContext *ctx, GPoint c) {
  char buf[12];
  snow_text(buf, sizeof(buf), g_weather.snow);
  center_gauge(ctx, c, snow_pct(), GColorPictonBlue);
  text_draw(ctx, g_settings.imperial ? "IN" : "CM", GPoint(c.x, c.y - SUB_UNIT), SUB_SMALL - 1, GColorWhite);
  center_fit_text(ctx, buf, GPoint(c.x, c.y + 2), SUB_TEXT + 1, 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, ICON_SNOW, GPoint(c.x, c.y + SUB_LOW + 3), 8, GColorPictonBlue);
}

// The gauge: 0 to the day's total, the thumb and the value what has fallen so far.
static const uint8_t SHADES[] = { GColorCelesteARGB8, GColorPictonBlueARGB8, GColorBlueMoonARGB8 };

void comp_snow_gauge_draw(GContext *ctx, const Slot *s) {
  char max[12], now[12];
  snow_text(max, sizeof(max), g_weather.snow);
  snow_label(now, sizeof(now), g_weather.snow_fallen);
  comp_range_draw(ctx, s, snow_pct(), "0", max, now, SHADES, ARRAY_LENGTH(SHADES));
}

// The unit above the value. The small screens go without: under it, the value runs into the ends.
void center_snow_gauge_draw(GContext *ctx, GPoint c) {
  char max[12], now[12];
  snow_text(max, sizeof(max), g_weather.snow);
  snow_text(now, sizeof(now), g_weather.snow_fallen);
  const char *unit = SUB_R < 16 ? NULL : g_settings.imperial ? "IN" : "CM";
  center_range_draw(ctx, c, snow_pct(), "0", max, now, unit, SHADES, ARRAY_LENGTH(SHADES));
}
