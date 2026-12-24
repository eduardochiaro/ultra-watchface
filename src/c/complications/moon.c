#include "complications.h"

#define SYNODIC  2551443    // seconds from one new moon to the next
#define NEW_MOON 947182440  // one of them: 2000-01-06 18:14 UTC

// Where the moon is in its cycle, as a TRIG angle: 0 new, half the circle full.
// ponytail: the mean cycle, up to half a day off the real moon.
// q * TRIG_MAX_ANGLE overflows an int32: two steps of 256 instead, exact, with
// no 64-bit division (its library code is ~900 bytes of a 64KB watch's heap).
static int32_t moon_phase(void) {
  int32_t q = (time(NULL) - NEW_MOON) % SYNODIC;
  return q * 256 / SYNODIC * 256 + q * 256 % SYNODIC * 256 / SYNODIC;
}

// No bar: the moon and how much of it is lit, an arrow up while it grows.
void comp_moon_draw(GContext *ctx, const Slot *s) {
  int32_t phase = moon_phase();
  int lit = (TRIG_MAX_RATIO - cos_lookup(phase)) * 50 / TRIG_MAX_RATIO;
  char buf[16];
  snprintf(buf, sizeof(buf), "%s%d" CORNER_PCT, phase < TRIG_MAX_ANGLE / 2 ? ICON_UP : ICON_DOWN, lit);
  comp_icon_text(ctx, s, ICON_MOON, theme_light() ? GColorYellow : GColorPastelYellow, buf);
}

// The moon as it looks tonight, in its own colors in any scheme.
// ponytail: as seen from the northern hemisphere; mirror it for the southern if wanted.
void center_moon_draw(GContext *ctx, GPoint c) {
  // From the center, on a moon of radius 12, and how far the limb is at that height. Uneven, the
  // big ones run together into a sea: spread evenly they look like a button's holes.
  static const struct { int8_t x, y, r, limb; } CRATERS[] = { { -3, -4, 4, 11 }, { 2, -2, 3, 12 }, { -6, 2, 3, 12 }, { 5, 6, 2, 10 }, { -1, 8, 1, 9 } };
  const int r = SUB_R * 3 / 4;  // about a weather icon's size
  int32_t phase = moon_phase();
  if (theme_light()) {
    disc_fill(ctx, c, r + 2, r + 2, fixed(GColorBlack));  // white on white: a firm edge
  }
  disc_fill(ctx, c, r, r, fixed(GColorDarkGray));
  moon_fill(ctx, c, r, phase, fixed(GColorWhite));
  // Craters, each once the light is past it. Black and white: in the dark side's pattern.
  for (unsigned i = 0; i < ARRAY_LENGTH(CRATERS); i++) {
    int x = CRATERS[i].x, cr = CRATERS[i].r, lit = phase < TRIG_MAX_ANGLE / 2 ? x : -x;
    if ((lit - cr) * TRIG_MAX_RATIO >= CRATERS[i].limb * cos_lookup(phase)) {
      disc_fill(ctx, GPoint(c.x + x * r / 12, c.y + CRATERS[i].y * r / 12), cr * r / 12, r,
                fixed(PBL_IF_COLOR_ELSE(GColorLightGray, GColorDarkGray)));
    }
  }
}
