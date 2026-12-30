#pragma once
#include <pebble.h>

// Old models, 64KB: no corners; the dial fills the screen.
#if !defined(PBL_PLATFORM_EMERY) && !defined(PBL_PLATFORM_GABBRO)
#define LITE
#endif

// The ring complication, along the top of the dial's ring. Not on the Pebble Time
// and Time Round: 64KB and color, fctx's antialiasing buffer (half a byte a pixel)
// needs the heap the corner complications' code would take.
#if !defined(PBL_PLATFORM_BASALT) && !defined(PBL_PLATFORM_CHALK)
#define RING_COMP
#endif

// Drawing kit shared by the dial and every complication.
//
// A Slot is an arc on a circle around `center`. Angles are Pebble TRIG angles
// (0 = 12 o'clock, clockwise). Positions along it are given in percent:
// 0 = a0, 100 = a1. Values outside 0..100 run past the ends, which is where
// the labels usually go.
typedef struct {
  GPoint center;
  int16_t radius;     // arc centerline
  int16_t thickness;
  int32_t a0, a1;     // a0 = where a gauge starts filling from
  // Its corner's own arc: what sits by the middle goes by its middle. The same
  // as a0, a1 unless corners are joined, where the bar runs on past it.
  int32_t c0, c1;
  // One line along the arc, no room beside it: icons and values lead the bar,
  // "ICON 30% BAR". Gabbro's corners and the ring complication. Read it with
  // SLOT_ALONG: only emery has slots of both kinds.
  bool along;
  // The ring complication's: a long text is cut short with "..." rather than
  // shrunk past COMP_TEXT (comp_fit_text).
  bool ring;
} Slot;
#if defined(PBL_PLATFORM_EMERY)
#define SLOT_ALONG(s) ((s)->along)
#else
#define SLOT_ALONG(s) true  // the rest drop the other layout's code
#endif

void draw_init(GSize screen);  // loads the vector font
void draw_deinit(void);

// Until set back to 100, text_draw, rect_fill and the slot_* and disc_fill shapes
// come out `pct` % the size, around `pivot`: the subdials in a larger center.
void draw_zoom(GPoint pivot, int pct);

GPoint polar(GPoint c, int32_t angle, int r);  // r px from c at a TRIG angle
GPoint slot_point(const Slot *s, int pct, int dr);
// The middle of its corner's arc, `dr` px out.
GPoint slot_mid(const Slot *s, int dr);
int slot_len(const Slot *s);  // px along the centerline
// Point `px` pixels beyond an arc end (end: 0 = a0, 100 = a1) along its circle.
GPoint slot_past(const Slot *s, int end, int px);
// Pull an end `px` pixels in toward the other end.
void slot_trim(Slot *s, int end, int px);
// `px` past the arc's outer edge on the line to the screen corner nearest its
// corner's middle. Rect screens only.
GPoint slot_corner(const Slot *s, int px);
// The end (0 or 100) further left on screen; a0 when they are level (joined, down a side).
int slot_left_end(const Slot *s);
void slot_arc(GContext *ctx, const Slot *s, int from_pct, int to_pct, GColor color);
// Arc segment with square ends, corners rounded by `r` px.
void slot_box(GContext *ctx, const Slot *s, int from_pct, int to_pct, int r, GColor color);
// Antialiased disc, flat below `cut` px from the center (cut = r: whole disc).
void disc_fill(GContext *ctx, GPoint c, int r, int cut, GColor color);
// graphics_fill_rect, themed; `r` rounds the corners.
void rect_fill(GContext *ctx, GRect rect, int r, GColor color);
// The lit part of a moon of radius `r`: `phase` is a TRIG angle, 0 new, half the
// circle full. Lit on the right while it grows.
void moon_fill(GContext *ctx, GPoint c, int r, int32_t phase, GColor color);
// Rounded bar on the ray from `c` at `angle`, from r0 to r1 px out, `w` wide.
// `edge` 0: solid, else only a border that thick, see-through inside.
void ray_bar(GContext *ctx, GPoint c, int32_t angle, int r0, int r1, int w, int edge, GColor color);
// The dial's ring as a rounded rect `hw` x `hh` px from the center, corners rounded
// by `rc`, instead of a circle: `out` px from the center on the circle is its edge,
// and less is that much further in. out 0: round again. ray_ticks, ring_point and
// ring_band follow it.
void ring_shape(int out, int hw, int hh, int rc);
// polar() on the ring.
GPoint ring_point(GPoint c, int32_t angle, int r);
// The ring's band from `r` px out, `thickness` px in toward the center.
void ring_band(GContext *ctx, GPoint c, int r, int thickness, GColor color);
// `n` square-ended ticks evenly around `c` on the ring, the first at `a0`, from r0 to r1 px out,
// `w` wide. Subpixel: a short graphics_draw_line between whole pixels slants.
void ray_ticks(GContext *ctx, GPoint c, int32_t a0, int n, int r0, int r1, int w, GColor color);
// Only the first `count` of those `n`.
void ray_ticks_some(GContext *ctx, GPoint c, int32_t a0, int n, int count, int r0, int r1, int w, GColor color);
// Polygon on that ray: each point is (px out along it, px across it).
void ray_poly(GContext *ctx, GPoint c, int32_t angle, const GPoint *pts, int n, GColor color);
// The ring's band between `r` px out and `thickness` px in, from TRIG angle a0 to a1 (a0 < a1).
void ring_sector(GContext *ctx, GPoint c, int r, int thickness, int32_t a0, int32_t a1, GColor color);
// `r` is the fill's radius, `edge` the px of `ring` around it.
void slot_dot(GContext *ctx, const Slot *s, int pct, int r, int edge, GColor fill, GColor ring);

// Icons are font glyphs (resources/icons, U+E000 on): draw them with
// text_draw, `size` being the square they fill. Same order as ICONS in
// scripts/gen-svg-font.js.
#define ICON_HEART    "\uE000"
#define ICON_RUNNER   "\uE001"
#define ICON_BOLT     "\uE002"
#define ICON_UMBRELLA "\uE003"
#define ICON_ARROW    "\uE004"
// Weather conditions, in the order of CONDITION in src/pkjs/weather.js.
#define ICON_SUN        "\uE005"
#define ICON_MOON       "\uE006"
#define ICON_SUN_CLOUD  "\uE007"
#define ICON_MOON_CLOUD "\uE008"
#define ICON_CLOUD      "\uE009"
#define ICON_FOG        "\uE00A"
#define ICON_RAIN       "\uE00B"
#define ICON_SNOW       "\uE00C"
#define ICON_STORM      "\uE00D"
#define ICON_DROP     "\uE00E"
// Text-sized, inside a label: sunrise and sunset.
#define ICON_UP       "\uE00F"
#define ICON_DOWN     "\uE010"
#define ICON_WIND     "\uE011"
#define ICON_FLAME    "\uE012"
// Watch status, from Wall Flip's PDC icons, outlined: the phone link and quiet time's mouse.
#define ICON_BLUETOOTH "\uE013"
#define ICON_QUIET     "\uE014"
#define ICON_QUIET_FILL "\uE015"  // its insides, drawn under it
#define ICON_ALARM      "\uE016"  // an alarm clock, from PebbleOS iconography
#define ICON_ALARM_FILL "\uE017"
#define ICON_FOOTPRINTS "\uE018"
// Not an icon: a "%" 3/4 the size, for a subdial's value.
#define SMALL_PCT     "\uE019"
// A corner's "%": gabbro's is the small one too.
#if defined(PBL_ROUND)
#define CORNER_PCT    SMALL_PCT
#else
#define CORNER_PCT    "%%"
#endif

// Text centered on `c` (cap height `size` px). Text and icons are clamped so
// they stay on screen.
void text_draw(GContext *ctx, const char *txt, GPoint c, int size, GColor color);
// Same, curved along the circle around `center` (edge labels). Not clamped.
void text_draw_along(GContext *ctx, const char *txt, GPoint c, GPoint center, int size,
                     GColor color);
// Same, centered at TRIG angle `a`, `r` px from `center`: exact, where a whole-pixel
// `c` is up to a pixel off the angle and the radius.
void text_draw_arc(GContext *ctx, const char *txt, GPoint center, int32_t a, int r, int size,
                   GColor color);
int text_width(const char *txt, int size);

// Until draw_measure_end(), text and slot shapes draw nothing: they only note how
// far either side of 12 o'clock around `c` they would reach. The end returns that,
// a TRIG angle, and whether an arc was among them (a bar or gauge, not just text).
// ponytail: the shapes corners draw only; disc, moon, rect and ray ones still draw.
void draw_measure_begin(GPoint c);
int32_t draw_measure_end(bool *arc);

// Maps a color from the black scheme (what all drawing code is written in) to
// the active scheme. The draw helpers apply it; direct graphics_* calls must too.
// On a light background grays are inverted, bright yellow is darkened and a
// gauge's track (COMP_TRACK) is light gray, off a band.
// Accent scheme: black is the background, grays go dark or light to contrast
// with it, bright colors become the accent and dark ones a gray track.
GColor theme(GColor c);
// Whether the scheme's background is light (grays are inverted).
bool theme_light(void);
// A color theme() leaves alone, for things that keep their real-world look.
// ponytail: marked by alpha 2; nothing here draws translucent.
GColor fixed(GColor c);
// White or black, whichever reads on `fill` once both are themed.
GColor ink_on(GColor fill);
// A step darker per channel: the dauphine hand's shaded facet.
GColor shade(GColor c);
// `c` a step darker, or lighter where darker would need the other ink.
GColor color_shade(GColor c);
// Until theme_on(GColorClear), drawing is on `fill` (a ring's band): theme()
// makes black that fill and the other grays its ink_on(), and anything else
// that would come out the fill's own color the ink too. Text and icons are all
// in the ink: no colored icons on a band.
void theme_on(GColor fill);
// Whether theme_on() is on: an icon's fill glyph is left out.
bool theme_is_on(void);

int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi);
