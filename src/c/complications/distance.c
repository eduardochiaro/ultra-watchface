#include "complications.h"
#include "../settings.h"

// Black and white: dark green would be dotted, like the track.
static const uint8_t SHADES[] = { PBL_IF_BW_ELSE(GColorIslamicGreenARGB8, GColorDarkGreenARGB8), GColorIslamicGreenARGB8 };

// Walked today, "3.9" in km or mi.
static void distance_text(char *buf, size_t n) {
  int32_t m = 0;
#if defined(PBL_HEALTH)
  m = health_service_sum_today(HealthMetricWalkedDistanceMeters);
#endif
  int tenths = g_settings.imperial ? m * 10 / 1609 : m / 100;
  snprintf(buf, n, "%d.%d", tenths / 10, tenths % 10);
}

// "3.9km"
static void distance_label(char *buf, size_t n) {
  distance_text(buf, n - 2);
  strcat(buf, g_settings.imperial ? "mi" : "km");
}

// ponytail: the bar is the step goal's progress; add a distance goal if wanted.
void comp_distance_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  distance_label(buf, sizeof(buf));
  comp_fill_gauge(ctx, s, step_pct(), GColorIslamicGreen, COMP_TRACK, buf, ICON_RUNNER);
}

void comp_distance_gauge_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  distance_label(buf, sizeof(buf));
  comp_goal_gauge_draw(ctx, s, buf, ICON_RUNNER, GColorIslamicGreen, SHADES, ARRAY_LENGTH(SHADES));
}

void comp_distance_text_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  distance_label(buf, sizeof(buf));
  comp_icon_text(ctx, s, ICON_RUNNER, GColorIslamicGreen, buf);
}

// Step goal around the ring (see comp_distance_draw), runner in the gap.
void center_distance_draw(GContext *ctx, GPoint c) {
  char buf[12];
  distance_text(buf, sizeof(buf));
  center_gauge(ctx, c, step_pct(), GColorIslamicGreen);
  text_draw(ctx, g_settings.imperial ? "MI" : "KM", GPoint(c.x, c.y - SUB_UNIT), SUB_SMALL - 1, GColorWhite);
  text_draw(ctx, buf, GPoint(c.x, c.y + 2), SUB_TEXT + 1, GColorWhite);
  text_draw(ctx, ICON_RUNNER, GPoint(c.x, c.y + SUB_LOW + 2), 10, GColorIslamicGreen);
}

void center_distance_gauge_draw(GContext *ctx, GPoint c) {
  char buf[12];
  distance_text(buf, sizeof(buf));
  center_goal_gauge_draw(ctx, c, buf, g_settings.imperial ? "MI" : "KM", ICON_RUNNER, GColorIslamicGreen, SHADES, ARRAY_LENGTH(SHADES));
}

void center_distance_text_draw(GContext *ctx, GPoint c) {
  char buf[12];
  distance_text(buf, sizeof(buf));
  center_icon_text_draw(ctx, c, ICON_RUNNER, GColorIslamicGreen, buf, g_settings.imperial ? "mi" : "km");
}
