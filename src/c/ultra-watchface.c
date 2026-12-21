#include <pebble.h>
#include "draw.h"
#include "settings.h"
#include "weather.h"
#include "lang.h"
#include "complications/complications.h"

// Dial geometry, tuned per screen.
#if defined(PBL_PLATFORM_GABBRO)   // 260x260 round: corner arcs hug the edge
#define DIAL_R     102  // its outer ring stops 4px short of the corner labels
#define NUM_R_BIG  81   // 12/3/6/9
#define NUM_R      76   // the other numerals
#define NUM_BIG    18
#define NUM_SMALL  12
#define INNER_R    59   // ring around the subdials
#define CHRONO_NUM 9    // chronograph ring's hours
#define COMP_R     118
#define COMP_T     6
#define COMP_SPAN  65   // degrees per corner complication, labels included
#define COMP_LEAD  (DEG(COMP_SPAN) / 2)  // trig angle the arc starts before the corner's diagonal: centered on it
#define SCALE      100  // % of the px below they are drawn at
#elif defined(PBL_PLATFORM_EMERY)  // 200x228: dial fills the width, arcs in the corners
#define DIAL_R     94
#define NUM_R_BIG  77
#define NUM_R      69
#define NUM_BIG    14
#define NUM_SMALL  9
#define INNER_R    54
#define CHRONO_NUM 8
#define COMP_R     108
#define COMP_T     6
#define COMP_SPAN  45
#define COMP_LEAD  DEG(15)  // pinned at 10/2/4/8 o'clock
#define SCALE      100
#elif defined(PBL_PLATFORM_CHALK)  // 180x180 round, lite: emery's dial at 88%
#define DIAL_R     83
#define NUM_R_BIG  68
#define NUM_R      61
#define NUM_BIG    13
#define NUM_SMALL  8
#define INNER_R    48
#define CHRONO_NUM 7
#define COMP_R     95
#define COMP_T     5
#define SCALE      88
#else                              // 144x168, lite: emery's dial at 70%
#define DIAL_R     66
#define NUM_R_BIG  54
#define NUM_R      48
#define NUM_BIG    11
#define NUM_SMALL  7
#define INNER_R    38
#define CHRONO_NUM 6
#define COMP_R     76
#define COMP_T     4
#define SCALE      70
#endif
#define PX(v)      ((v) * SCALE / 100)

// Minimal, sport and chronograph rings. Their outer edge is the default's outer circle.
#define RING_OUT   (DIAL_R + 4)
#define MIN_TICK   PX(8)    // minimal's ticks
#define CHR_BAND   PX(22)   // sport's white band
#define CHR_INSET  PX(4)    // the accent ring inside it; chronograph's band is that much wider instead
#define CHR_NUM_R  (RING_OUT - PX(15))
#define CHR_NUM    (NUM_SMALL - 2)  // sport's numerals
#define TACH_TICK  PX(7)    // tachymeter's ticks; its band fills the rest, a 2px gap between
#define TACH_NUM_R (RING_OUT - PX(18))
#define CMP_TICK   PX(7)    // compass's 30 degree ticks; the 5 degree ones are 3px shorter

#define ACCENT     GColorChromeYellow
#define DEG(d)     DEG_TO_TRIGANGLE(d)
#define PX_ANGLE   (TRIG_MAX_ANGLE * 10 / 63)  // angle 1px spans at radius 1, as in draw.c
// Bar and outline hands: a stem out of the pin, then the bar.
#define HAND_STEM   PX(12)  // px from the center to the bar
#define HAND_STEM_W 2
#define HAND_W      PX(8)
#define HAND_EDGE   2   // outline thickness

#define PK_SETTINGS 10
// Settings with every text full are 514 bytes, the ring complication's 70 more.
// Without it (the Time and Time Round, where every byte of heap counts) the phone leaves it out.
#if defined(RING_COMP)
#define INBOX 640
#else
#define INBOX 528
#endif
// The Time and Time Round, color on 64KB: health is read once a minute, not
// subscribed to. Its events take 2KB of heap; fctx's antialiasing buffer took
// all but every byte left when it was a byte a pixel (half that now). No pulse on either; steps wake the face a minute late
// at most, a shake at once.
#if defined(PBL_PLATFORM_BASALT) || defined(PBL_PLATFORM_CHALK)
#define HEALTH_POLL
#endif
#define CACHE_HEADROOM 4000   // bytes left free beside the face cache, and beside fctx
#define LOW_BATTERY    20     // % and under, off the charger: no seconds hand
#define SWEEP_MS       125    // a sweeping seconds hand's step: 8 a second, a 4 Hz movement's
// Shake twice to hide the hands. Tune on the wrist: one hard shake can tap more than once.
#define SHAKE_MIN_MS   200    // taps closer than this are the same shake
#define SHAKE_MAX_MS   1500   // the second shake comes within this of the first
#define SHAKE_HIDE_MS  5000   // how long the hands stay away
// Battery saver: no steps and no pulse for this long and the face sleeps.
#define SAVER_IDLE_S   3600
// Steps in a minute that are a walk, not an arm moved in bed. Tune on the wrist.
#define SAVER_WALK_STEPS 30

Settings g_settings = {
  .slots = { COMP_STEPS, COMP_TEMP, COMP_RAIN, COMP_BATTERY },
  .seconds = false,
  .step_goal = 10000,
  .scheme = PBL_IF_BW_ELSE(SCHEME_MONO, 0),  // black and white: white on black
  .bg = GColorBlackARGB8,
  .accent = GColorChromeYellowARGB8,
  .center = { COMP_CUSTOM, COMP_ELEVATION, COMP_WEATHER, COMP_CALENDAR },
  .center_text = { "PB" },
};

static Window *s_window;
static Layer *s_layer;
// The face minus the hands, copied in under them every tick and drawn again
// only when what it shows changed: a message, or a shown complication's stamp.
// Text is the costly part to draw. Kept as runs of one color, a row at a time:
// a face is mostly flat, some 11KB. fctx takes half a byte per screen pixel while it
// draws, so the cache is let go before the face is drawn and made again after
// it. Hands fctx draws need that room on every tick: without it the cache is
// kept only with plain line hands. Black and white: the frame buffer as it is, 3KB.
static uint8_t *s_cache;   // NULL = no room: draw it all every tick
// The hour and minute hands are in the cache too: with seconds running they
// would be drawn 60 times for each time they move.
static bool s_baked;
static bool s_stale = true;
// The seconds hand runs: the setting, unless quiet time or a low battery has it off.
static bool s_seconds;
static AppTimer *s_sweep;  // the sweeping seconds hand's next step
// The last tick: its second, and time_ms's ms then. The sweep counts on from
// there. The clock's seconds and its ms do not turn over together (the emulator
// is a third of a second apart), so the two read as one make the hand jump back.
static int s_tick_sec, s_tick_ms;
static AppTimer *s_hide;   // set while a double shake has the hands hidden
static uint32_t s_tap_ms;  // the last shake, in ms
static int s_min = -1;     // the minute of the day s_stamp was taken in
static uint32_t s_stamp;
// Battery saver. Asleep: no seconds hand, and the
// phone asked to slow weather and the API complications down to match.
static bool s_asleep;
static time_t s_active_at;   // health's last sign of life
static bool s_phone_behind;  // the phone has not heard of s_asleep yet

static void line(GContext *ctx, GPoint a, GPoint b, int width, GColor color) {
  graphics_context_set_stroke_color(ctx, theme(color));
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_line(ctx, a, b);
}

// A picked color stays as picked; without one (0) it is `own`, which follows the scheme.
static GColor picked(uint8_t argb, GColor own) {
  return argb ? fixed((GColor){ .argb = argb }) : own;
}

// Sport, chronograph, tachymeter and compass: a band the minute hand runs over.
static bool banded(void) {
  return g_settings.ring == RING_SPORT || g_settings.ring == RING_CHRONO || g_settings.ring == RING_TACHY ||
         g_settings.ring == RING_COMPASS;
}

// Per ring: the radius of the empty center the subdials fill, and how far each hand runs.
typedef struct { int16_t center, hour, minute, second; } Reach;

static Reach reach(void) {
  if (g_settings.ring == RING_MINIMAL) {
    // Minute hand to the ticks, the hour hand 10px short of them and 15% shorter again.
    int in = RING_OUT - MIN_TICK;
    return (Reach){ in - 4, (in - 10) * 8.5 / 10, in, RING_OUT - MIN_TICK / 2 };
  }
  if (banded()) {
    // Hour hand just short of the band or its inset ring, the minute hand over the band, seconds to its outer edge.
    int in = RING_OUT - CHR_BAND - CHR_INSET;
    return (Reach){ in, in - 3, RING_OUT - 4, RING_OUT };
  }
  // Hour hand just short of the inner ring, the minute hand up to the inner edge of 12/3/6/9.
  return (Reach){ INNER_R, INNER_R - 8, NUM_R_BIG - NUM_BIG / 2, DIAL_R - 10 };
}

// The rectangular ring: rect lite only, the screen's edge 2px in, corners rounded this much.
#if defined(LITE) && defined(PBL_RECT)
#define SQUARE     g_settings.square
#else
#define SQUARE     false
#endif
#define SQUARE_RC  14

// The ring complication: along the top of the ring, centered on 12, as wide as
// what it shows. Its arc's centerline `r` px out, over the band from `in` to
// `out` px out, painted `fill` under it: the ticks and numerals on it go, its
// color stays (in == out: nothing painted, the numerals stepping aside is
// enough). The ticks there are `step` apart: the painted ends fall between two.
// `on_band`: the complication is drawn on the band's color, in its ink.
typedef struct { int16_t r, in, out; int32_t step; GColor fill; bool on_band; } Track;

#if defined(RING_COMP)
static Track track(void) {
  int band_in = RING_OUT - CHR_BAND - CHR_INSET;
  if (g_settings.ring == RING_MINIMAL) {
    // No band: the ticks go to the background.
    return (Track){ RING_OUT - MIN_TICK / 2, RING_OUT - MIN_TICK - 1, RING_OUT + 1, DEG(6), GColorBlack, false };
  }
  if (g_settings.ring == RING_TACHY) {
    // The band inside the seconds ticks; the ticks stay. draw_tachy's.
    int out = RING_OUT - TACH_TICK - 2;
    return (Track){ (band_in + out) / 2, band_in, out, 0, picked(g_settings.band_color, picked(g_settings.second_color, ACCENT)), true };
  }
  GColor band = picked(g_settings.band_color, GColorWhite);  // draw_band's and draw_compass's
  if (g_settings.ring == RING_SPORT) {
    // The white band only; the accent ring inside it stays.
    return (Track){ RING_OUT - CHR_BAND / 2, RING_OUT - CHR_BAND, RING_OUT, DEG(3), band, true };
  }
  if (banded()) {
    return (Track){ (band_in + RING_OUT) / 2, band_in, RING_OUT, g_settings.ring == RING_COMPASS ? DEG(5) : DEG(3), band, true };
  }
  // Default and roman: on the 12's numeral, its text 2px inside the hour ticks.
  int r = DIAL_R - 10 - (COMP_TEXT + 2) / 2;
  return (Track){ r < NUM_R_BIG ? r : NUM_R_BIG, 0, 0, 0, GColorBlack, false };
}
#endif

// How far either side of 12 the ring complication hides the ring; 0: none shown.
#if defined(RING_COMP)
static int32_t s_gap;
#else
#define s_gap 0
#endif

// Whether what sits at TRIG angle `a`, `r` px out and `half` px either side, is under it.
static bool ring_hides(int32_t a, int r, int half) {
  if (!s_gap) {
    return false;
  }
  a = ((a % TRIG_MAX_ANGLE) + TRIG_MAX_ANGLE + TRIG_MAX_ANGLE / 2) % TRIG_MAX_ANGLE - TRIG_MAX_ANGLE / 2;
  return abs(a) - half * PX_ANGLE / r < s_gap;
}

// The same for `txt` at `size`; measured only while something is hidden.
static bool ring_hides_text(int32_t a, int r, const char *txt, int size) {
  return s_gap && ring_hides(a, r, text_width(txt, size) / 2);
}

// A ring line `w` px wide, `r` px out.
static void ring_circle(GContext *ctx, GPoint c, int r, int w, GColor color) {
  if (SQUARE) {
    ring_band(ctx, c, r + (w + 1) / 2, w, color);
    return;
  }
  graphics_context_set_stroke_color(ctx, theme(color));
  graphics_context_set_stroke_width(ctx, w);
  graphics_draw_circle(ctx, c, r);
}

// Text along the ring; upright on the rectangular one, its sides are straight.
static void ring_text(GContext *ctx, const char *txt, GPoint c, int32_t a, int r, int size, GColor color) {
  if (SQUARE) {
    text_draw(ctx, txt, ring_point(c, a, r), size, color);
  } else {
    text_draw_arc(ctx, txt, c, a, r, size, color);
  }
}

// Ticks only: light gray minutes, white hours.
static void draw_minimal(GContext *ctx, GPoint c) {
  ray_ticks(ctx, c, 0, 60, RING_OUT - MIN_TICK, RING_OUT, 1, GColorLightGray);
  ray_ticks(ctx, c, 0, 12, RING_OUT - MIN_TICK, RING_OUT, 3, GColorWhite);
}

// A white band, ticks for the half minutes, minutes and hours. Sport: the hour
// ticks and a ring inside the band in the accent, 00..55 along it, upright at 00
// and 30. Chronograph: one ink on the band only, the band out to where the accent ring
// would end, 1..12 upright. Its ticks are shorter and its numerals sit midway
// between them and the band's inner edge, clear of both: "10", the widest across
// its radius, spans about twice its cap height.
static void draw_band(GContext *ctx, GPoint c) {
  bool sport = g_settings.ring == RING_SPORT;
  static const uint8_t TICK[2][3] = { { 6, 5, 3 }, { 10, 7, 4 } };  // hour, minute, half; [sport]
  // Ticks and numerals are black or white, whichever reads on the band.
  GColor band = picked(g_settings.band_color, GColorWhite), ink = ink_on(band), hours = ink;
  ring_band(ctx, c, RING_OUT, sport ? CHR_BAND : CHR_BAND + CHR_INSET, band);
  if (sport) {
    hours = picked(g_settings.second_color, ACCENT);
    ring_band(ctx, c, RING_OUT - CHR_BAND, CHR_INSET, hours);
    // The accent is the band's own color: a mono scheme, or picked the same.
    if (gcolor_equal(theme(hours), theme(band))) {
      hours = ink;
    }
  }
  // The hours go over their minute ticks.
  ray_ticks(ctx, c, DEG(3), 60, RING_OUT - TICK[sport][2], RING_OUT - 1, 1, ink);
  ray_ticks(ctx, c, 0, 60, RING_OUT - TICK[sport][1], RING_OUT - 1, 1, ink);
  ray_ticks(ctx, c, 0, 12, RING_OUT - TICK[sport][0], RING_OUT - 1, 3, hours);
  char buf[3];
  int chrono_r = RING_OUT - (TICK[0][0] + CHR_BAND + CHR_INSET) / 2;
  for (int h = 1; h <= 12; h++) {
    snprintf(buf, sizeof(buf), sport ? "%02d" : "%d", sport ? h * 5 % 60 : h);
    int r = sport ? CHR_NUM_R : chrono_r, size = sport ? CHR_NUM : CHRONO_NUM;
    if (ring_hides_text(DEG(h * 30), r, buf, size)) {
      continue;
    }
    if (sport) {
      ring_text(ctx, buf, c, DEG(h * 30), r, size, ink);
    } else {
      text_draw(ctx, buf, ring_point(c, DEG(h * 30), r), size, ink);
    }
  }
}

// Ticks for the seconds around the edge, the hours heavier. Inside them a band
// in the accent: 10..60 along it, a dot between each.
static void draw_tachy(GContext *ctx, GPoint c) {
  ray_ticks(ctx, c, 0, 60, RING_OUT - TACH_TICK, RING_OUT, 1, GColorLightGray);
  ray_ticks(ctx, c, 0, 12, RING_OUT - TACH_TICK, RING_OUT, 3, GColorWhite);
  GColor band = picked(g_settings.band_color, picked(g_settings.second_color, ACCENT)), ink = ink_on(band);
  int out = RING_OUT - TACH_TICK - 2;
  ring_band(ctx, c, out, out - (RING_OUT - CHR_BAND - CHR_INSET), band);
  graphics_context_set_fill_color(ctx, theme(ink));
  char buf[3];
  for (int n = 10; n <= 60; n += 10) {
    snprintf(buf, sizeof(buf), "%d", n);
    if (!ring_hides_text(DEG(n * 6), TACH_NUM_R, buf, CHR_NUM)) {
      ring_text(ctx, buf, c, DEG(n * 6), TACH_NUM_R, CHR_NUM, ink);
    }
    if (!ring_hides(DEG(n * 6 - 30), TACH_NUM_R, 2)) {
      graphics_fill_circle(ctx, ring_point(c, DEG(n * 6 - 30), TACH_NUM_R), 2);
    }
  }
}

// A compass bezel on chronograph's band: a tick every 5 degrees, the 30s heavier,
// N E S W upright at the quarters, the degrees (30, 60, 120 .. 330) along it
// between. It does not turn: a bezel, not a compass.
static void draw_compass(GContext *ctx, GPoint c) {
  GColor band = picked(g_settings.band_color, GColorWhite), ink = ink_on(band);
  ring_band(ctx, c, RING_OUT, CHR_BAND + CHR_INSET, band);
  ray_ticks(ctx, c, 0, 72, RING_OUT - CMP_TICK + 3, RING_OUT - 1, 1, ink);
  ray_ticks(ctx, c, 0, 12, RING_OUT - CMP_TICK, RING_OUT - 1, 3, ink);
  int r = RING_OUT - (CMP_TICK + CHR_BAND + CHR_INSET) / 2;
  char buf[4];
  for (int h = 0; h < 12; h++) {
    bool point = h % 3 == 0;
    snprintf(buf, sizeof(buf), "%s", words()->points[h / 3 * 2]);
    if (!point) {
      snprintf(buf, sizeof(buf), "%d", h * 30);
    }
    int size = point ? CHRONO_NUM + 2 : CHR_NUM;
    if (ring_hides_text(DEG(h * 30), r, buf, size)) {
      continue;
    }
    if (point) {
      text_draw(ctx, buf, ring_point(c, DEG(h * 30), r), size, ink);
    } else {
      ring_text(ctx, buf, c, DEG(h * 30), r, size, ink);
    }
  }
}

static void draw_dial(GContext *ctx, GPoint c) {
  if (g_settings.ring == RING_MINIMAL) {
    return draw_minimal(ctx, c);
  }
  if (g_settings.ring == RING_COMPASS) {
    return draw_compass(ctx, c);
  }
  if (g_settings.ring == RING_TACHY) {
    return draw_tachy(ctx, c);
  }
  if (banded()) {
    return draw_band(ctx, c);
  }
  graphics_context_set_stroke_color(ctx, theme(GColorDarkGray));
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, c, INNER_R);

  for (int i = 0; i < 60; i++) {
    int32_t a = DEG(i * 6);
    bool hour = i % 5 == 0;
    line(ctx, ring_point(c, a, DIAL_R - 3), ring_point(c, a, DIAL_R - (hour ? 8 : 5)), 1,
         hour ? GColorLightGray : GColorDarkGray);
  }

  static const char *const ROMAN[] = { "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII" };
  char buf[3];
  for (int h = 1; h <= 12; h++) {
    int32_t a = DEG(h * 30);
    bool big = h % 3 == 0;
    if (big) {
      line(ctx, ring_point(c, a, DIAL_R + 1), ring_point(c, a, DIAL_R - 5), 3, picked(g_settings.second_color, ACCENT));
    }
    int r = big ? NUM_R_BIG : NUM_R, size = big ? NUM_BIG : NUM_SMALL;
    // Dark gray is too faint on white; the palette has nothing between it and black.
    GColor color = big || theme_light() ? GColorWhite : GColorLightGray;
    bool roman = g_settings.ring == RING_ROMAN;
    snprintf(buf, sizeof(buf), "%d", h);
    if (ring_hides_text(a, r, roman ? ROMAN[h - 1] : buf, size)) {
      continue;
    }
    if (roman) {
      // Along the dial, feet to the center: upright, "VIII" would run into the ticks.
      ring_text(ctx, ROMAN[h - 1], c, a, r, size, color);
    } else {
      text_draw(ctx, buf, ring_point(c, a, r), size, color);
    }
  }
  ring_circle(ctx, c, DIAL_R, 2, GColorLightGray);
  ring_circle(ctx, c, DIAL_R + 4, 1, GColorDarkGray);
}

// Hour or minute hand, `len` px long. `width` is the plain line's.
static void draw_hand(GContext *ctx, GPoint c, int32_t angle, int len, int width, GColor color) {
  if (g_settings.hands == HANDS_LINE) {
    line(ctx, c, polar(c, angle, len), width, color);
    return;
  }
  const int s = HAND_STEM, h = HAND_W / 2;
  if (g_settings.hands == HANDS_DAUPHINE) {
    // Widest HAND_W px out, a short tail under the pin. The whole kite shaded,
    // then one half over it: two halves side by side would leave a seam.
    const GPoint p[] = { { -h, 0 }, { HAND_W, -h - 1 }, { len, 0 }, { HAND_W, h + 1 } };
    ray_poly(ctx, c, angle, p, 4, shade(color));
    ray_poly(ctx, c, angle, p, 3, color);
    return;
  }
  line(ctx, c, polar(c, angle, HAND_STEM), HAND_STEM_W, color);
  if (g_settings.hands == HANDS_POINTER) {
    // The bar, its base corners cut, the last HAND_W px a point.
    const GPoint p[] = { { s, 2 - h }, { s + 2, -h }, { len - HAND_W, -h }, { len, 0 },
                         { len - HAND_W, h }, { s + 2, h }, { s, h - 2 } };
    ray_poly(ctx, c, angle, p, ARRAY_LENGTH(p), color);
    return;
  }
  if (g_settings.hands == HANDS_SWORD) {
    // A little wider than the bar, HAND_W px out of the stem; the tip is 2px, not a point.
    const GPoint p[] = { { s, 0 }, { s + HAND_W, -h - 1 }, { len, -1 }, { len, 1 }, { s + HAND_W, h + 1 } };
    ray_poly(ctx, c, angle, p, ARRAY_LENGTH(p), color);
    return;
  }
  ray_bar(ctx, c, angle, HAND_STEM, len, HAND_W, color);
  // Outline: the background over its inside, not see-through.
  if (g_settings.hands == HANDS_OUTLINE) {
    ray_bar(ctx, c, angle, HAND_STEM + HAND_EDGE, len - HAND_EDGE, HAND_W - 2 * HAND_EDGE, GColorBlack);
  }
}

// The hand in the background color 1px off each way first: a thin outline, so
// it reads over the dial, the band and the other hands. Outline hands have their own.
static void draw_hand_rimmed(GContext *ctx, GPoint c, int32_t angle, int len, int width, GColor color) {
  static const int8_t RIM[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  for (int i = 0; g_settings.hands != HANDS_OUTLINE && i < 4; i++) {
    draw_hand(ctx, GPoint(c.x + RIM[i][0], c.y + RIM[i][1]), angle, len, width, GColorBlack);
  }
  draw_hand(ctx, c, angle, len, width, color);
}

static void draw_hour_minute(GContext *ctx, GPoint c, const struct tm *t) {
  int32_t ha = DEG((t->tm_hour % 12) * 30 + t->tm_min / 2);
  int32_t ma = DEG(t->tm_min * 6);
  Reach r = reach();
  if (g_settings.hands != HANDS_NONE) {
    draw_hand_rimmed(ctx, c, ha, r.hour, 6, picked(g_settings.hand_color, GColorWhite));
    draw_hand_rimmed(ctx, c, ma, r.minute, 3, picked(g_settings.minute_color, GColorWhite));
  }
}

// The seconds hand at angle `sa` while it runs, and the pin, over the other two.
static void draw_second_pin(GContext *ctx, GPoint c, int32_t sa) {
  if (g_settings.hands == HANDS_NONE && !s_seconds) {
    return;  // nothing to pin
  }
  GColor second = picked(g_settings.second_color, ACCENT);
  Reach r = reach();
  if (s_seconds) {
    // Its outline: the same line 2px wider underneath, in the background.
    GPoint tail = polar(c, sa + DEG(180), DIAL_R * 25 / 100), tip = polar(c, sa, r.second);
    line(ctx, tail, tip, 4, GColorBlack);
    line(ctx, tail, tip, 2, second);
  }
  graphics_context_set_fill_color(ctx, theme(GColorBlack));
  graphics_fill_circle(ctx, c, 6);
  graphics_context_set_fill_color(ctx, theme(second));
  graphics_fill_circle(ctx, c, 5);
  graphics_context_set_fill_color(ctx, theme(GColorBlack));
  graphics_fill_circle(ctx, c, 2);
}

#if defined(PBL_BW)
// The frame buffer's bytes into `out`, if there is one. Returns their size.
static int pack(GBitmap *fb, uint8_t *out) {
  int size = gbitmap_get_bytes_per_row(fb) * gbitmap_get_bounds(fb).size.h;
  if (out) {
    memcpy(out, gbitmap_get_data(fb), size);
  }
  return size;
}

static void unpack(GBitmap *fb, const uint8_t *p) {
  memcpy(gbitmap_get_data(fb), p, pack(fb, NULL));
}
#else
// The frame buffer as (length, color) runs, none across a row's end, into `out`
// if there is one. Returns their size. Rows are clipped on round screens.
static int pack(GBitmap *fb, uint8_t *out) {
  int rows = gbitmap_get_bounds(fb).size.h, size = 0;
  for (int y = 0; y < rows; y++) {
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    for (int x = row.min_x; x <= row.max_x; size += 2) {
      int n = 1;
      while (n < 255 && x + n <= row.max_x && row.data[x + n] == row.data[x]) {
        n++;
      }
      if (out) {
        out[size] = n;
        out[size + 1] = row.data[x];
      }
      x += n;
    }
  }
  return size;
}

static void unpack(GBitmap *fb, const uint8_t *p) {
  int rows = gbitmap_get_bounds(fb).size.h;
  for (int y = 0; y < rows; y++) {
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    for (int x = row.min_x; x <= row.max_x; p += 2) {
      memset(row.data + x, p[1], p[0]);
      x += p[0];
    }
  }
}
#endif

// The face just drawn into s_cache, if it leaves the hands their room.
static void save_cache(GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) {
    return;
  }
  GSize screen = gbitmap_get_bounds(fb).size;
  // Line hands, and hands already in it, need no fctx over the cache, its buffer
  // half a byte a pixel (a bit on black and white); seconds in a subdial do.
  bool lines = s_baked || ((g_settings.hands == HANDS_LINE || g_settings.hands == HANDS_NONE) && !center_has_seconds());
  int size = pack(fb, NULL);
  if ((int)heap_bytes_free() > size + CACHE_HEADROOM + (lines ? 0 : screen.w * screen.h / PBL_IF_BW_ELSE(8, 2))) {
    s_cache = malloc(size);
  }
  if (s_cache) {
    pack(fb, s_cache);
  }
  graphics_release_frame_buffer(ctx, fb);
}

// s_cache back over the whole frame buffer.
static void draw_cache(GContext *ctx) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) {
    return;
  }
  unpack(fb, s_cache);
  graphics_release_frame_buffer(ctx, fb);
}

#if defined(RING_COMP) || !defined(LITE)
// Text and the time zone need their place's string, the date its format, the
// countdown both; the rest draw from what they measure.
static void place_draw(GContext *ctx, ComplicationId id, const char *text, int zone, const Slot *s) {
  if (id == COMP_CUSTOM) {
    comp_custom_draw(ctx, s, text);
  } else if (id == COMP_ZONE) {
    comp_zone_draw(ctx, s, zone, text);
  } else if (id == COMP_CALENDAR) {
    comp_date_draw(ctx, s, zone);
  } else if (id == COMP_COUNTDOWN) {
    comp_countdown_draw(ctx, s, zone, text);
  } else {
    complication_draw(id, ctx, s);
  }
}
#endif

#if defined(RING_COMP)
// The rectangular ring's top is straight: there the ring complication's slot is
// an arc of a circle this big, its top on the band at 12, flat to a px across it.
// ponytail: INT_TO_FIXED(r) * TRIG_MAX_RATIO must fit an int32: r 2040 at most.
#define FLAT_R 1500

// The ring complication's slot: `r` px from `c`, `half` either side of 12.
static Slot ring_slot(GPoint c, int r, int32_t half) {
  return (Slot){ .center = c, .radius = r, .thickness = COMP_T, .a0 = -half, .a1 = half, .c0 = -half, .c1 = half, .along = true, .ring = true };
}

static void ring_place_draw(GContext *ctx, const Slot *s) {
  place_draw(ctx, g_settings.ring_slot, g_settings.ring_text, g_settings.ring_zone, s);
}

// Text gets up to half the ring, a bar or gauge a third: measured in the first,
// in the second if it drew an arc. On the rectangular ring (`screen` its size),
// all of the flat top for both: shorter than a third of the round one. Its slot into *s; returns how far either
// side of 12 it hides the ring: what it reaches, a gap more, the ends between ticks.
static int32_t ring_layout(GContext *ctx, GPoint c, const Track *t, Slot *s, GSize screen) {
  GPoint at = c;
  int r = t->r, hh = screen.h / 2 - 2;  // ring_shape()'s
  int32_t spans[2] = { DEG(90), DEG(60) };
  if (SQUARE) {
    // The centerline's inset from the ring's edge, the screen's here: half a
    // calendar box at least, or Minimal's (2px) would put half of it off screen.
    int in = RING_OUT - t->r > (COMP_TEXT + 5) / 2 ? RING_OUT - t->r : (COMP_TEXT + 5) / 2;
    int rc = SQUARE_RC - in > 4 ? SQUARE_RC - in : 4;  // ring_rect()'s corner there
    at = GPoint(c.x, c.y - (hh - in) + FLAT_R);
    r = FLAT_R;
    spans[0] = spans[1] = (screen.w / 2 - 2 - in - rc) * PX_ANGLE / FLAT_R;
  }
  int32_t reach = 0;
  for (int i = 0; i < 2; i++) {
    bool arc;
    *s = ring_slot(at, r, spans[i]);
    draw_measure_begin(at);
    ring_place_draw(ctx, s);
    reach = draw_measure_end(&arc);
    if (!arc) {
      break;
    }
  }
  if (!reach) {
    return 0;  // nothing to show: an empty text
  }
  int32_t gap = reach + COMP_GAP * PX_ANGLE / t->r;
  if (SQUARE) {
    // Its px either side, as seen from c at the band's inner edge (no band: the
    // text's), the nearest what it covers comes: wider there than further out.
    int near = hh - (RING_OUT - (t->out > t->in ? t->in : t->r - COMP_TEXT));
    gap = atan2_lookup(reach * FLAT_R / PX_ANGLE + COMP_GAP, near);
  }
  if (t->step) {
    gap = (gap + t->step / 2 + t->step - 1) / t->step * t->step - t->step / 2;
  }
  return gap;
}
#endif

#if !defined(LITE)
// Which corner of a run, first to last clockwise, shows its complication: the
// one at its left end, else at its bottom. config.js runs() too.
static int run_owner(int first, int last) {
  bool left_first = first == SLOT_POS_TL || first == SLOT_POS_BL;
  bool left_last = last == SLOT_POS_TL || last == SLOT_POS_BL;
  if (left_first != left_last) {
    return left_first ? first : last;
  }
  return first == SLOT_POS_BR || first == SLOT_POS_BL ? first : last;
}

#endif

static void draw_face(GContext *ctx, GRect b, GPoint c) {
  graphics_context_set_fill_color(ctx, theme(GColorBlack));
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  // Corner complications: each runs COMP_SPAN toward 12/6, starting COMP_LEAD
  // before its corner's diagonal. a0 is the outer end.
#if !defined(LITE)  // lite has none: its dial fills the screen
  static const int16_t SIDE[SLOT_POS_COUNT] = { 315, 45, 135, 225 };  // TL TR BR BL
  static const int8_t DIR[SLOT_POS_COUNT] = { 1, -1, 1, -1 };
  Slot at[SLOT_POS_COUNT];
  for (int i = 0; i < SLOT_POS_COUNT; i++) {
    int32_t a0 = DEG(SIDE[i]) - DIR[i] * COMP_LEAD;
    at[i] = (Slot){
      .center = c, .radius = COMP_R, .thickness = COMP_T,
      .a0 = a0,
      .a1 = a0 + DIR[i] * DEG(COMP_SPAN),
    };
    at[i].c0 = at[i].a0;
    at[i].c1 = at[i].a1;
    at[i].along = PBL_IF_ROUND_ELSE(true, false);  // round: no screen corners to sit in
  }
  // Joined corners are one run, clockwise from the first whose gap before it is
  // open, drawn as one slot with its owner's complication.
  uint8_t join = g_settings.join & JOINABLE;
  if (join == JOIN_ALL) {
    join &= ~JOIN_BOTTOM;  // one run from the bottom left, closed below
  }
  for (int i = 0; i < SLOT_POS_COUNT; i++) {
    if (join & (1 << (i + SLOT_POS_COUNT - 1) % SLOT_POS_COUNT)) {
      continue;  // in the run before it
    }
    int last = i;
    while (join & (1 << last)) {
      last = (last + 1) % SLOT_POS_COUNT;
    }
    int own = run_owner(i, last);
    Slot s = at[own];
    if (last != i) {
      // From the first's outer end round to the last's, from the owner's end.
      int32_t lo = at[i].a0 < at[i].a1 ? at[i].a0 : at[i].a1;
      int32_t hi = at[last].a0 > at[last].a1 ? at[last].a0 : at[last].a1;
      if (hi <= lo) {
        hi += TRIG_MAX_ANGLE;
      }
      s.a0 = own == i ? lo : hi;
      s.a1 = own == i ? hi : lo;
#if defined(PBL_PLATFORM_GABBRO)
      // Round: what sits by the middle goes by the run's middle.
      int32_t m = (lo + hi) / 2, h = (s.a1 > s.a0 ? 1 : -1) * DEG(COMP_SPAN) / 2;
      s.c0 = m - h;
      s.c1 = m + h;
#endif
      if (join != (g_settings.join & JOINABLE)) {
        // All four: a ring from 6 o'clock, its labels leading there, the bar all the
        // way round, stopping a gap short of them.
        s.a0 = DEG(180);
        s.a1 = DEG(540) - (COMP_GAP + COMP_T / 2) * (TRIG_MAX_ANGLE * 10 / 63) / COMP_R;
      }
    }
    place_draw(ctx, g_settings.slots[own], g_settings.slot_text[own], g_settings.zone[own], &s);
  }
#endif

  ring_shape(SQUARE ? RING_OUT : 0, b.size.w / 2 - 2, b.size.h / 2 - 2, SQUARE_RC);
  // The ring complication: measured first, the dial's numerals under it left
  // out, its band cleared, then drawn over it.
#if defined(RING_COMP)
  Track t = track();
  Slot ring;
  s_gap = g_settings.ring_slot ? ring_layout(ctx, c, &t, &ring, b.size) : 0;
#endif
  draw_dial(ctx, c);
#if defined(RING_COMP)
  if (s_gap) {
    if (t.out > t.in) {
      ring_sector(ctx, c, t.out, t.out - t.in, -s_gap, s_gap, t.fill);
    }
    theme_on(t.on_band ? t.fill : GColorClear);
    ring_place_draw(ctx, &ring);
    theme_on(GColorClear);
  }
#endif
  draw_zoom(c, reach().center * 100 / INNER_R);
  center_draw(ctx, c);
  draw_zoom(c, 100);
}

// Every shown complication's stamp in one. The hour is in it: the moon moves by
// it, and a face nothing else changes is still drawn fresh 24 times a day.
static uint32_t face_stamp(const struct tm *t) {
  uint32_t stamp = t->tm_hour + 1;
  for (int i = 0; i < SLOT_POS_COUNT; i++) {
    stamp = stamp * 31 + complication_stamp(g_settings.slots[i], t);
  }
  for (int i = 0; i < CENTER_POS_COUNT; i++) {
    stamp = stamp * 31 + complication_stamp(g_settings.center[i], t);
  }
  return stamp * 31 + complication_stamp(g_settings.ring_slot, t);
}

// The seconds hand sweeps. Not on black and white: the settings page does not
// offer it there, and a setting saved before it was hidden is ignored.
static bool sweeping(void) {
  return PBL_IF_COLOR_ELSE(s_seconds && g_settings.sweep, false);
}

static void update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  GPoint c = grect_center_point(&b);
  graphics_context_set_antialiased(ctx, true);
  time_t now;
  uint16_t ms;
  time_ms(&now, &ms);
  struct tm t = *localtime(&now);  // copied: complications call localtime too
  // Hidden hands leave the cache, and come back to it. Seconds in a subdial go
  // under the hands: those stay out of it.
  bool bake = s_seconds && !s_hide && g_settings.hands != HANDS_NONE && !center_has_seconds();
  s_stale = s_stale || bake != s_baked;
  // Once a minute, in seconds mode too: health is asked no more often.
  int min = t.tm_hour * 60 + t.tm_min;
  if (s_min != min) {
    s_min = min;
    uint32_t stamp = face_stamp(&t);
    s_stale = s_stale || s_baked || stamp != s_stamp;
    s_stamp = stamp;
  }
  if (s_cache && !s_stale) {
    draw_cache(ctx);
  } else {
    free(s_cache);
    s_cache = NULL;
    draw_face(ctx, b, c);
    if (bake) {
      draw_hour_minute(ctx, c, &t);
    }
    s_baked = bake;
    save_cache(ctx);
    s_stale = false;
  }
  if (center_has_seconds()) {
    draw_zoom(c, reach().center * 100 / INNER_R);
    center_seconds_draw(ctx, c, t.tm_sec, s_seconds, ACCENT);
    draw_zoom(c, 100);
  }
  // It sweeps over the cached face only: a face drawn whole 8 times a second would stall the watch.
  int32_t sa = DEG(t.tm_sec * 6);
  if (sweeping() && s_cache) {
    sa = DEG(s_tick_sec * 6) + DEG(6) * ((ms - s_tick_ms + 1000) % 1000) / 1000;
  }
  if (!s_hide) {
    if (!s_baked) {
      draw_hour_minute(ctx, c, &t);
    }
    draw_second_pin(ctx, c, sa);
  }
}

static bool seconds_wanted(void) {
  if (!g_settings.seconds || s_asleep || quiet_time_is_active()) {
    return false;
  }
  BatteryChargeState b = battery_state_service_peek();
  return b.is_plugged || b.charge_percent > LOW_BATTERY;
}

static void subscribe_ticks(void);
static void subscribe_shake(void);
static void sweep_step(void *data);

static void tell_phone(void) {
  DictionaryIterator *out;
  s_phone_behind = app_message_outbox_begin(&out) != APP_MSG_OK;
  if (!s_phone_behind) {
    dict_write_uint8(out, MESSAGE_KEY_ASLEEP, s_asleep);
    s_phone_behind = app_message_outbox_send() != APP_MSG_OK;
  }
}

// Out of reach, or busy: tried again on the next tick.
static void outbox_failed(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  s_phone_behind = true;
}

static void set_asleep(bool asleep) {
  if (asleep == s_asleep) {
    return;
  }
  s_asleep = asleep;
  subscribe_ticks();
  subscribe_shake();
  tell_phone();
  layer_mark_dirty(s_layer);
}

// Health has the wearer asleep: a pulse is read all night, and an arm moves.
static bool wearer_asleep(void) {
#if defined(PBL_HEALTH)
  return health_service_peek_current_activities() & (HealthActivitySleep | HealthActivityRestfulSleep);
#else
  return false;
#endif
}

// A sign of life: awake, and for SAVER_IDLE_S more.
static void saver_stir(void) {
  s_active_at = time(NULL);
  set_asleep(false);
}

// Time to sleep. Not on the charger, and not when health is off or not
// allowed: nothing but a shake would wake the face again.
static bool saver_idle(void) {
#if defined(PBL_HEALTH)
  time_t now = time(NULL);
  return g_settings.saver && now - s_active_at >= SAVER_IDLE_S && !battery_state_service_peek().is_plugged &&
         (health_service_metric_accessible(HealthMetricStepCount, time_start_of_today(), now) & HealthServiceAccessibilityMaskAvailable);
#else
  return false;
#endif
}

#if defined(PBL_HEALTH)
// For the battery saver alone: the complications read health with the minute.
// Steps or a pulse keep the face awake, and wake it. A significant update is
// the first look or a new day's 0, not a step.
// ponytail: trusts an off-wrist watch to read no pulse; check the reading's
// quality here if a watch on the table stays awake.
static void health_handler(HealthEventType event, void *context) {
  static int32_t s_steps, s_base;
  static time_t s_base_at;
  time_t now = time(NULL);
  int32_t steps = health_service_sum_today(HealthMetricStepCount);
  bool moved = steps != s_steps && event != HealthEventSignificantUpdate;
  s_steps = steps;
  // A walk is awake, whatever health says of sleep: its sleep can outlast a
  // still hour at a desk. Steps are counted a minute at a time, from the
  // minute's first; the count is read before the next minute starts it again
  // (read once a minute, it covers the minute gone). A new day's 0 starts it too.
  bool walking = steps - s_base >= SAVER_WALK_STEPS;
  if (now - s_base_at >= 60 || steps < s_base) {
    s_base = steps;
    s_base_at = now;
  }
  bool pulse = event == HealthEventHeartRateUpdate && health_service_peek_current_value(HealthMetricHeartRateBPM) > 0;
  if (walking || ((moved || pulse) && !wearer_asleep())) {
    saver_stir();
  }
}
#endif

// Quiet time, the battery and the battery saver are looked at once a minute,
// with or without seconds, asleep too: the hands are never behind.
static void tick_handler(struct tm *t, TimeUnits changed) {
  uint16_t ms;
  time_ms(NULL, &ms);
  s_tick_sec = t->tm_sec;
  s_tick_ms = ms;
  if (changed & MINUTE_UNIT) {
#if defined(HEALTH_POLL)
    if (g_settings.saver) {
      health_handler(HealthEventMovementUpdate, NULL);
    }
#endif
    set_asleep(saver_idle());
    if (s_phone_behind) {
      tell_phone();
    }
    if (seconds_wanted() != s_seconds) {
      subscribe_ticks();
    }
  }
  layer_mark_dirty(s_layer);
  if (sweeping() && !s_sweep) {
    s_sweep = app_timer_register(SWEEP_MS, sweep_step, NULL);
  }
}

static bool shows(ComplicationId id) {
  for (int i = 0; i < SLOT_POS_COUNT; i++) {
    if (g_settings.slots[i] == id) {
      return true;
    }
  }
  for (int i = 0; i < CENTER_POS_COUNT; i++) {
    if (g_settings.center[i] == id) {
      return true;
    }
  }
  return g_settings.ring_slot == id;
}

// The phone came or went: COMP_BLUETOOTH shows it now, not at the minute.
static void connection_handler(bool connected) {
  if (shows(COMP_BLUETOOTH)) {
    s_stale = true;
    layer_mark_dirty(s_layer);
  }
}

// Stops while there is nothing to sweep over or no hand to: the next tick
// starts it again.
static void sweep_step(void *data) {
  s_sweep = NULL;
  if (s_cache && !s_hide) {
    s_sweep = app_timer_register(SWEEP_MS, sweep_step, NULL);
    layer_mark_dirty(s_layer);
  }
}

static void hide_end(void *data) {
  s_hide = NULL;
  layer_mark_dirty(s_layer);
}

// Two shakes in a row hide the hands for a while, pin and seconds too: the subdials show whole.
static void tap_handler(AccelAxisType axis, int32_t direction) {
  time_t now;
  uint16_t ms;
  time_ms(&now, &ms);
  // Asleep, any shake wakes the face.
  if (s_asleep) {
    if (!wearer_asleep()) {
      saver_stir();
    }
    return;
  }
  uint32_t at = (uint32_t)now * 1000 + ms, gap = at - s_tap_ms;
  if (gap < SHAKE_MIN_MS) {
    return;
  }
  s_tap_ms = at;
  if (gap > SHAKE_MAX_MS) {
    return;
  }
  // A third shake keeps them away longer.
  if (s_hide) {
    app_timer_cancel(s_hide);
  }
  s_hide = app_timer_register(SHAKE_HIDE_MS, hide_end, NULL);
  layer_mark_dirty(s_layer);
}

static void subscribe_shake(void) {
  if (g_settings.shake_hide || s_asleep) {
    accel_tap_service_subscribe(tap_handler);
  } else {
    accel_tap_service_unsubscribe();
  }
}

// Only the battery saver listens: while walking, an event every 5 seconds.
static void subscribe_health(bool on) {
#if defined(PBL_HEALTH) && !defined(HEALTH_POLL)
  static bool s_on;
  if (on && !s_on) {
    s_on = health_service_events_subscribe(health_handler, NULL);
  } else if (!on && s_on) {
    health_service_events_unsubscribe();
    s_on = false;
  }
#endif
}

static void subscribe_ticks(void) {
  s_seconds = seconds_wanted();
  tick_timer_service_subscribe(s_seconds ? SECOND_UNIT : MINUTE_UNIT, tick_handler);
  // Quiet time and a low battery stop the sweep with the seconds hand.
  if (s_sweep) {
    app_timer_cancel(s_sweep);
    s_sweep = NULL;
  }
  if (sweeping()) {
    s_sweep = app_timer_register(SWEEP_MS, sweep_step, NULL);
  }
}

// Every corner, subdial and the ring: its complication, its COMP_CUSTOM text or
// COMP_ZONE name, and its COMP_ZONE offset, COMP_CALENDAR format or COMP_COUNTDOWN day.
#define PLACE(key, text_key, zone_key, id, text, zone) \
  { MESSAGE_KEY_##key, MESSAGE_KEY_##text_key, MESSAGE_KEY_##zone_key, &g_settings.id, g_settings.text, sizeof(g_settings.text), &g_settings.zone }

static void inbox_received(DictionaryIterator *iter, void *context) {
  bool changed = true;  // settings: always drawn again
  if (!weather_handle_message(iter, &changed) && !api_handle_message(iter, &changed)) {
    const struct { uint32_t key, text_key, zone_key; uint8_t *id; char *text; size_t size; int16_t *zone; } places[] = {
      PLACE(SLOT_TL, TEXT_TL, ZONE_TL, slots[SLOT_POS_TL], slot_text[SLOT_POS_TL], zone[0]),
      PLACE(SLOT_TR, TEXT_TR, ZONE_TR, slots[SLOT_POS_TR], slot_text[SLOT_POS_TR], zone[1]),
      PLACE(SLOT_BR, TEXT_BR, ZONE_BR, slots[SLOT_POS_BR], slot_text[SLOT_POS_BR], zone[2]),
      PLACE(SLOT_BL, TEXT_BL, ZONE_BL, slots[SLOT_POS_BL], slot_text[SLOT_POS_BL], zone[3]),
      PLACE(CENTER_T, TEXT_T, ZONE_T, center[CENTER_POS_T], center_text[CENTER_POS_T], zone[4]),
      PLACE(CENTER_L, TEXT_L, ZONE_L, center[CENTER_POS_L], center_text[CENTER_POS_L], zone[5]),
      PLACE(CENTER_R, TEXT_R, ZONE_R, center[CENTER_POS_R], center_text[CENTER_POS_R], zone[6]),
      PLACE(CENTER_B, TEXT_B, ZONE_B, center[CENTER_POS_B], center_text[CENTER_POS_B], zone[7]),
      PLACE(SLOT_RING, TEXT_RING, ZONE_RING, ring_slot, ring_text, ring_zone),
    };
    Tuple *t;
    for (unsigned i = 0; i < ARRAY_LENGTH(places); i++) {
      if ((t = dict_find(iter, places[i].key))) {
        *places[i].id = clamp_i32(t->value->int32, 0, COMP_COUNT - 1);
      }
      if ((t = dict_find(iter, places[i].text_key)) && t->type == TUPLE_CSTRING) {
        strncpy(places[i].text, t->value->cstring, places[i].size - 1);
      }
      if ((t = dict_find(iter, places[i].zone_key))) {
        *places[i].zone = t->value->int32;
      }
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SECONDS))) {
      g_settings.seconds = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SWEEP))) {
      g_settings.sweep = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SHAKE_HIDE))) {
      g_settings.shake_hide = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SAVER))) {
      g_settings.saver = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SQUARE))) {
      g_settings.square = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_LANG))) {
      g_settings.lang = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_WEEK_START))) {
      g_settings.week_start = clamp_i32(t->value->int32, 0, 6);
    }
    if ((t = dict_find(iter, MESSAGE_KEY_JOIN))) {
      g_settings.join = t->value->int32 & JOIN_ALL;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_UNITS))) {
      g_settings.imperial = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_STEP_GOAL))) {
      g_settings.step_goal = t->value->int32;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SCHEME))) {
      g_settings.scheme = clamp_i32(t->value->int32, 0, 4);
    }
    if ((t = dict_find(iter, MESSAGE_KEY_BG_COLOR))) {
      g_settings.bg = t->value->int32 | 0xC0;  // opaque
    }
    if ((t = dict_find(iter, MESSAGE_KEY_ACCENT_COLOR))) {
      g_settings.accent = t->value->int32 | 0xC0;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_HANDS))) {
      g_settings.hands = clamp_i32(t->value->int32, 0, HANDS_COUNT - 1);
    }
    if ((t = dict_find(iter, MESSAGE_KEY_RING))) {
      g_settings.ring = clamp_i32(t->value->int32, 0, RING_COUNT - 1);
    }
    // 0 stays 0: the scheme's color.
    if ((t = dict_find(iter, MESSAGE_KEY_HAND_COLOR))) {
      g_settings.hand_color = t->value->int32 ? t->value->int32 | 0xC0 : 0;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_MINUTE_COLOR))) {
      g_settings.minute_color = t->value->int32 ? t->value->int32 | 0xC0 : 0;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_SECOND_COLOR))) {
      g_settings.second_color = t->value->int32 ? t->value->int32 | 0xC0 : 0;
    }
    if ((t = dict_find(iter, MESSAGE_KEY_BAND_COLOR))) {
      g_settings.band_color = t->value->int32 ? t->value->int32 | 0xC0 : 0;
    }
    persist_write_data(PK_SETTINGS, &g_settings, sizeof(g_settings));
    subscribe_ticks();
    subscribe_shake();
    subscribe_health(g_settings.saver);
    saver_stir();
  }
  if (changed) {
    s_stale = true;
    layer_mark_dirty(s_layer);
  }
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect b = layer_get_bounds(root);
  draw_init(b.size);
  s_layer = layer_create(b);
  layer_set_update_proc(s_layer, update_proc);
  layer_add_child(root, s_layer);
}

static void window_unload(Window *window) {
  layer_destroy(s_layer);
  free(s_cache);
  s_cache = NULL;
  draw_deinit();
}

int main(void) {
  if (persist_exists(PK_SETTINGS)) {
    persist_read_data(PK_SETTINGS, &g_settings, sizeof(g_settings));
  }
  weather_init();
  api_init();

  s_window = window_create();
  window_set_background_color(s_window, theme(GColorBlack));
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  s_active_at = time(NULL);
  subscribe_ticks();
  subscribe_shake();
  subscribe_health(g_settings.saver);
  connection_service_subscribe((ConnectionHandlers) { .pebble_app_connection_handler = connection_handler });
  app_message_register_inbox_received(inbox_received);
  app_message_register_outbox_failed(outbox_failed);
  app_message_open(INBOX, 64);

  app_event_loop();
  tick_timer_service_unsubscribe();
  accel_tap_service_unsubscribe();
  connection_service_unsubscribe();
  subscribe_health(false);
  window_destroy(s_window);
}
