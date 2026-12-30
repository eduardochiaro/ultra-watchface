#include "complications.h"

static const uint8_t SHADES[] = { GColorChromeYellowARGB8, GColorOrangeARGB8, GColorRedARGB8 };

// Burned today in kcal: active, plus resting for the total.
static void calories_text(char *buf, size_t n, bool resting) {
  int kcal = 0;
#if defined(PBL_HEALTH)
  kcal = health_service_sum_today(HealthMetricActiveKCalories);
  if (resting) {
    kcal += health_service_sum_today(HealthMetricRestingKCalories);
  }
#endif
  snprintf(buf, n, "%d", kcal);
}

// Like the distance: the bar is the step goal's progress, there is no calorie goal.
static void corner(GContext *ctx, const Slot *s, bool resting) {
  char buf[12];
  calories_text(buf, sizeof(buf), resting);
  comp_fill_gauge(ctx, s, step_pct(), GColorOrange, COMP_TRACK, buf, ICON_FLAME);
}

static void corner_gauge(GContext *ctx, const Slot *s, bool resting) {
  char buf[12];
  calories_text(buf, sizeof(buf), resting);
  comp_goal_gauge_draw(ctx, s, buf, ICON_FLAME, GColorOrange, SHADES, ARRAY_LENGTH(SHADES));
}

// "1480 KCAL"
static void corner_text(GContext *ctx, const Slot *s, bool resting) {
  char buf[20];
  calories_text(buf, sizeof(buf) - 5, resting);
  strcat(buf, " KCAL");
  comp_icon_text(ctx, s, ICON_FLAME, GColorOrange, buf);
}

// Step goal around the ring, the unit over the value, a flame in the gap.
static void subdial(GContext *ctx, GPoint c, bool resting) {
  char buf[12];
  calories_text(buf, sizeof(buf), resting);
  center_gauge(ctx, c, step_pct(), GColorOrange);
  text_draw(ctx, "KCAL", GPoint(c.x, c.y - SUB_UNIT), SUB_SMALL - 1, GColorWhite);
  center_fit_text(ctx, buf, GPoint(c.x, c.y + 2), SUB_TEXT + 1, 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, ICON_FLAME, GPoint(c.x, c.y + SUB_LOW + 2), 10, GColorOrange);
}

static void subdial_gauge(GContext *ctx, GPoint c, bool resting) {
  char buf[12];
  calories_text(buf, sizeof(buf), resting);
  center_goal_gauge_draw(ctx, c, buf, "KCAL", ICON_FLAME, GColorOrange, SHADES, ARRAY_LENGTH(SHADES));
}

static void subdial_text(GContext *ctx, GPoint c, bool resting) {
  char buf[12];
  calories_text(buf, sizeof(buf), resting);
  center_icon_text_draw(ctx, c, ICON_FLAME, GColorOrange, buf, "kcal");
}

void comp_calories_draw(GContext *ctx, const Slot *s) { corner(ctx, s, true); }
void comp_calories_active_draw(GContext *ctx, const Slot *s) { corner(ctx, s, false); }
void center_calories_draw(GContext *ctx, GPoint c) { subdial(ctx, c, true); }
void center_calories_active_draw(GContext *ctx, GPoint c) { subdial(ctx, c, false); }
void comp_calories_gauge_draw(GContext *ctx, const Slot *s) { corner_gauge(ctx, s, true); }
void comp_calories_active_gauge_draw(GContext *ctx, const Slot *s) { corner_gauge(ctx, s, false); }
void center_calories_gauge_draw(GContext *ctx, GPoint c) { subdial_gauge(ctx, c, true); }
void center_calories_active_gauge_draw(GContext *ctx, GPoint c) { subdial_gauge(ctx, c, false); }
void comp_calories_text_draw(GContext *ctx, const Slot *s) { corner_text(ctx, s, true); }
void comp_calories_active_text_draw(GContext *ctx, const Slot *s) { corner_text(ctx, s, false); }
void center_calories_text_draw(GContext *ctx, GPoint c) { subdial_text(ctx, c, true); }
void center_calories_active_text_draw(GContext *ctx, GPoint c) { subdial_text(ctx, c, false); }
