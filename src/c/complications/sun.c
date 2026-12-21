#include "complications.h"
#include "../weather.h"

static bool sun_known(void) {
  return g_weather.valid && g_weather.sunrise != g_weather.sunset;
}

// "6:30", in the watch's 12 or 24h style. No am/pm: the arrow says which.
static void sun_time(char *buf, size_t n, int min) {
  int h = min / 60;
  if (!clock_is_24h_style()) {
    h = (h + 11) % 12 + 1;
  }
  snprintf(buf, n, "%d:%02d", h, min % 60);
}

// No bar: both times curved along the arc's middle, the sun toward the corner
// (gabbro: leading the text).
void comp_sun_draw(GContext *ctx, const Slot *s) {
  char up[16], down[16], buf[40] = "--";
  if (sun_known()) {
    sun_time(up, sizeof(up), g_weather.sunrise);
    sun_time(down, sizeof(down), g_weather.sunset);
    snprintf(buf, sizeof(buf), ICON_UP "%s " ICON_DOWN "%s", up, down);
  }
  comp_icon_text(ctx, s, ICON_SUN, GColorYellow, buf);
}

// How far into the day, or at night the night, sunset to sunrise, `t` is, in %.
// ponytail: tomorrow's sunrise is taken as today's, a minute or two off.
static int sun_pct(const struct tm *t, bool *day) {
  int now = t->tm_hour * 60 + t->tm_min, up = g_weather.sunrise, down = g_weather.sunset;
  *day = now >= up && now < down;
  return *day ? (now - up) * 100 / (down - up)
              : ((now - down + 1440) % 1440) * 100 / (up - down + 1440);
}

uint32_t sun_stamp(const struct tm *t) {
  bool day = false;
  int pct = sun_known() ? sun_pct(t, &day) : 0;
  return (pct * 2 + day) * 2 + clock_is_24h_style();
}

// The day around the ring, a thumb at now; the next of the two in the middle,
// its arrow below. At night the ring is the night, sunset to sunrise, dimmer.
void center_sun_draw(GContext *ctx, GPoint c) {
  char buf[16] = "--";
  bool day = false;
  if (sun_known()) {
    time_t t = time(NULL);
    int pct = sun_pct(localtime(&t), &day);
    Slot s = center_ring(c);
    center_gauge(ctx, c, pct, day ? GColorYellow : GColorLiberty);
    slot_dot(ctx, &s, pct, SUB_T / 2 + 1, 1, GColorWhite, GColorBlack);
    sun_time(buf, sizeof(buf), day ? g_weather.sunset : g_weather.sunrise);
  } else {
    center_gauge(ctx, c, 0, GColorYellow);
  }
  center_fit_text(ctx, buf, GPoint(c.x, c.y - 1), SUB_TEXT, 2 * SUB_R - SUB_T - 4, GColorWhite);
  text_draw(ctx, day ? ICON_DOWN : ICON_UP, GPoint(c.x, c.y + SUB_LOW), SUB_SMALL + 1, GColorYellow);
}
