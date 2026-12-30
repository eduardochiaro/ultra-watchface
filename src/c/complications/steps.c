#include "complications.h"
#include "../settings.h"

static const uint8_t SHADES[] = { GColorIslamicGreenARGB8, GColorGreenARGB8 };

static int32_t steps_today(void) {
#if defined(PBL_HEALTH)
  return health_service_sum_today(HealthMetricStepCount);
#else
  return 0;
#endif
}

int step_pct(void) {
  int goal = g_settings.step_goal > 0 ? g_settings.step_goal : 10000;
  return steps_today() * 100 / goal;
}

// "6,240"
static void steps_text(char *buf, size_t n) {
  int steps = steps_today();
  if (steps >= 1000) {
    snprintf(buf, n, "%d,%03d", steps / 1000, steps % 1000);
  } else {
    snprintf(buf, n, "%d", steps);
  }
}

// Short, to fit a subdial: "940", "6.2k", "12k".
static void steps_short(char *buf, size_t n) {
  int steps = steps_today();
  if (steps >= 10000) {
    snprintf(buf, n, "%dk", steps / 1000);
  } else if (steps >= 1000) {
    snprintf(buf, n, "%d.%dk", steps / 1000, steps / 100 % 10);
  } else {
    snprintf(buf, n, "%d", steps);
  }
}

void comp_steps_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  steps_text(buf, sizeof(buf));
  comp_fill_gauge(ctx, s, step_pct(), GColorGreen, COMP_TRACK, buf, ICON_FOOTPRINTS);
}

void comp_steps_gauge_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  steps_text(buf, sizeof(buf));
  comp_goal_gauge_draw(ctx, s, buf, ICON_FOOTPRINTS, GColorGreen, SHADES, ARRAY_LENGTH(SHADES));
}

void comp_steps_text_draw(GContext *ctx, const Slot *s) {
  char buf[16];
  steps_text(buf, sizeof(buf));
  comp_icon_text(ctx, s, ICON_FOOTPRINTS, GColorGreen, buf);
}

// Step goal around the ring, the count in the middle, footprints in the gap.
void center_steps_draw(GContext *ctx, GPoint c) {
  char buf[16];
  steps_short(buf, sizeof(buf));
  center_gauge(ctx, c, step_pct(), GColorGreen);
  center_fit_text(ctx, buf, GPoint(c.x, c.y - 1), SUB_TEXT + 2, 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, ICON_FOOTPRINTS, GPoint(c.x, c.y + SUB_LOW + 2), 10, GColorGreen);
}

void center_steps_gauge_draw(GContext *ctx, GPoint c) {
  char buf[16];
  steps_short(buf, sizeof(buf));
  center_goal_gauge_draw(ctx, c, buf, NULL, ICON_FOOTPRINTS, GColorGreen, SHADES, ARRAY_LENGTH(SHADES));
}

void center_steps_text_draw(GContext *ctx, GPoint c) {
  char buf[16];
  steps_short(buf, sizeof(buf));
  center_icon_text_draw(ctx, c, ICON_FOOTPRINTS, GColorGreen, buf, NULL);
}
