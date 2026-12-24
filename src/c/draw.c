#include "draw.h"
#include "settings.h"
#include <@pblkit/pebble-fctx/fctx.h>
#include <@pblkit/pebble-fctx/ffont.h>

#define PX_ANGLE (TRIG_MAX_ANGLE * 10 / 63)  // angle 1px spans at radius 1 (TRIG_MAX_ANGLE / 2π)

// Streamed: the font's header and tables only, each outline read from flash as
// its glyph is drawn. The whole font would take the heap fctx needs to
// antialias on 64KB watches.
static FFont *s_font;
static GSize s_screen;

// draw_measure_begin(): on, around s_measure_c, reaching s_reach either side
// of 12 o'clock so far, an arc among what was measured or not.
// No ring complication: never, its checks compiled out.
#if defined(RING_COMP)
static bool s_measuring;
#else
#define s_measuring false
#endif
static bool s_measured_arc;
static GPoint s_measure_c;
static int32_t s_reach;

// draw_zoom()
static int s_zoom = 100;
static GPoint s_pivot;

void draw_zoom(GPoint pivot, int pct) {
  s_pivot = pivot;
  s_zoom = pct;
}

static int32_t zoom(int32_t v) {
  return v * s_zoom / 100;
}

static GPoint zoom_point(GPoint p) {
  return GPoint(s_pivot.x + zoom(p.x - s_pivot.x), s_pivot.y + zoom(p.y - s_pivot.y));
}

// For a path in screen coordinates.
static void zoom_path(FContext *f) {
  fctx_set_scale(f, FPoint(100, 100), FPoint(s_zoom, s_zoom));
  fctx_set_offset(f, FPoint(INT_TO_FIXED(s_pivot.x) - zoom(INT_TO_FIXED(s_pivot.x)),
                            INT_TO_FIXED(s_pivot.y) - zoom(INT_TO_FIXED(s_pivot.y))));
}

// Every shape's start: a path in `color` as themed, under draw_zoom(). path_end() draws it.
static void path_begin(FContext *f, GContext *ctx, GColor color) {
  fctx_init_context(f, ctx);
  zoom_path(f);
  fctx_set_fill_color(f, theme(color));
  fctx_begin_fill(f);
}

static void path_end(FContext *f) {
  fctx_end_fill(f);
  fctx_deinit_context(f);
}

// A polygon's point `i`: the first starts it.
static void path_point(FContext *f, int i, FPoint p) {
  if (i) {
    fctx_line_to(f, p);
  } else {
    fctx_move_to(f, p);
  }
}

void draw_init(GSize screen) {
  s_screen = screen;
  s_font = ffont_create_from_resource_streamed(RESOURCE_ID_FONT);
}

void draw_deinit(void) {
  ffont_destroy(s_font);
}

static bool color_light(GColor c) {
  return c.r * 299 + c.g * 587 + c.b * 114 > 1500;  // luma, channels 0..3
}

bool theme_light(void) {
  if (g_settings.scheme != SCHEME_ACCENT) {
    return g_settings.scheme & SCHEME_LIGHT;
  }
  return color_light((GColor){ .argb = g_settings.bg });
}

GColor shade(GColor c) {
  if (c.r) {
    c.r--;
  }
  if (c.g) {
    c.g--;
  }
  if (c.b) {
    c.b--;
  }
  return c;
}

// shade(), unless by luma that turns a light color dark (or black stays black):
// then a step lighter per channel, so the ink that reads on `c` still reads on it.
GColor color_shade(GColor c) {
  GColor d = shade(c);
  if (!gcolor_equal(d, c) && color_light(d) == color_light(c)) {
    return d;
  }
  d.r = c.r < 3 ? c.r + 1 : 3;
  d.g = c.g < 3 ? c.g + 1 : 3;
  d.b = c.b < 3 ? c.b + 1 : 3;
  return d;
}

GColor ink_on(GColor fill) {
  // theme(Black) is light iff the scheme is: match it on a fill that isn't.
  return color_light(theme(fill)) == theme_light() ? GColorWhite : GColorBlack;
}

GColor fixed(GColor c) {
  c.a = 2;
  return c;
}

// theme_on(): on, the fill and its ink, both themed.
static bool s_on;
static GColor s_on_fill, s_on_ink;

void theme_on(GColor fill) {
  s_on = false;
  if (fill.argb != GColorClear.argb) {
    s_on_fill = theme(fill);
    s_on_ink = theme(ink_on(fill));
    s_on = true;
  }
}

bool theme_is_on(void) {
  return s_on;
}

// A text's or icon's color: on a band, its ink whatever it is. On a light
// background colors go a step darker: thin strokes of a bright one wash out there.
static GColor text_color(GColor c) {
  if (s_on) {
    return s_on_ink;
  }
  GColor t = theme(c);
  bool own = c.a == 2 || g_settings.scheme != SCHEME_LIGHT;  // picked, or the scheme has no colors
  return own || (t.r == t.g && t.g == t.b) ? t : shade(t);
}

// Dark on light looks thinner than light on dark: its edges a step heavier (color watches only).
static void text_fill(FContext *f, GColor color) {
  GColor c = text_color(color);
  fctx_set_fill_color(f, c);
  fctx_set_color_bias(f, theme_light() && !color_light(c) ? 2 : 0);
}

static GColor scheme_color(GColor c);

GColor theme(GColor c) {
  bool gray = c.a != 2 && c.r == c.g && c.g == c.b;
  if (s_on && gray) {
    return c.r ? s_on_ink : s_on_fill;
  }
  c = scheme_color(c);
  return s_on && gcolor_equal(c, s_on_fill) ? s_on_ink : c;
}

// theme() without theme_on().
static GColor scheme_color(GColor c) {
  if (c.a == 2) { c.a = 3; return c; }  // fixed()
  bool gray = c.r == c.g && c.g == c.b;
  bool bright = c.r >= 2 || c.g >= 2 || c.b >= 2;  // fills vs tracks
  if (g_settings.scheme == SCHEME_ACCENT) {
    if (!gray && bright) {
      return (GColor){ .argb = g_settings.accent };
    }
    if (gray && c.r == 0) {
      return (GColor){ .argb = g_settings.bg };
    }
    if (!gray) {
      c = GColorDarkGray;
    }
    gray = true;
  } else if ((g_settings.scheme & SCHEME_MONO) && !gray) {
    c = bright ? GColorWhite : GColorDarkGray;
    gray = true;
  }
  if (theme_light() && gray) {
    c.r = c.g = c.b = 3 - c.r;
  } else if (theme_light() && gcolor_equal(c, GColorYellow)) {
    // Bright yellow washes out on a light background.
    c = GColorChromeYellow;
  } else if (theme_light() && !s_on && gcolor_equal(c, GColorOxfordBlue)) {
    // A gauge's empty part: near black, it would look full. A band can be dark: not on one.
    c = GColorLightGray;
  }
  return c;
}

int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
  return v < lo ? lo : v > hi ? hi : v;
}

GPoint polar(GPoint c, int32_t angle, int r) {
  return GPoint(c.x + sin_lookup(angle) * r / TRIG_MAX_RATIO,
                c.y - cos_lookup(angle) * r / TRIG_MAX_RATIO);
}

static int32_t slot_angle(const Slot *s, int pct) {
  return s->a0 + (s->a1 - s->a0) * pct / 100;
}

GPoint slot_point(const Slot *s, int pct, int dr) {
  return polar(s->center, slot_angle(s, pct), s->radius + dr);
}

GPoint slot_mid(const Slot *s, int dr) {
  return polar(s->center, (s->c0 + s->c1) / 2, s->radius + dr);
}

static int isqrt(int n);

// The TRIG angle from 12 of (dx, dy), `r` px out. atan2_lookup() steps about
// 0.3°, a px out to ~200: on the flat ring's 1500px circle near 12, the small
// angle itself (tan x ~ x, off under 0.03% that close).
static int32_t ray_angle(int dx, int dy, int r) {
  if (dy < 0 && dx * 16 < r && -dx * 16 < r) {
    return dx * PX_ANGLE / r;
  }
  return atan2_lookup(dx, -dy);
}

#if defined(RING_COMP)
void draw_measure_begin(GPoint c) {
  s_measuring = true;
  s_measure_c = c;
  s_reach = 0;
  s_measured_arc = false;
}

int32_t draw_measure_end(bool *arc) {
  s_measuring = false;
  *arc = s_measured_arc;
  return s_reach;
}
#endif

// What runs from TRIG angle a0 to a1 (a0 <= a1, less than a turn) reaches either side of 12.
static inline void measure_span(int32_t a0, int32_t a1) {
  int32_t ends[2] = { a0, a1 };
  for (int i = 0; i < 2; i++) {
    int32_t a = ((ends[i] % TRIG_MAX_ANGLE) + TRIG_MAX_ANGLE + TRIG_MAX_ANGLE / 2) % TRIG_MAX_ANGLE - TRIG_MAX_ANGLE / 2;
    a = a < 0 ? -a : a;
    s_reach = a > s_reach ? a : s_reach;
  }
}

// Something `half` px either side of p, across the ray to it.
static inline void measure_point(GPoint p, int half) {
  int dx = p.x - s_measure_c.x, dy = p.y - s_measure_c.y, r = isqrt(dx * dx + dy * dy);
  int32_t a = ray_angle(dx, dy, r), h = r ? half * PX_ANGLE / r : 0;
  measure_span(a - h, a + h);
}

// px -> angle on this slot's circle.
static int32_t px_angle(const Slot *s, int px) {
  return px * PX_ANGLE / s->radius;
}

int slot_len(const Slot *s) {
  return abs(s->a1 - s->a0) * s->radius / PX_ANGLE;
}

GPoint slot_past(const Slot *s, int end, int px) {
  int32_t from = end ? s->a0 : s->a1, at = end ? s->a1 : s->a0;
  int32_t step = px_angle(s, px);
  return polar(s->center, at + (at > from ? step : -step), s->radius);
}

void slot_trim(Slot *s, int end, int px) {
  int32_t *at = end ? &s->a1 : &s->a0, other = end ? s->a0 : s->a1;
  *at += *at < other ? px_angle(s, px) : -px_angle(s, px);
}

// Bit by bit, from the highest pair down.
static int isqrt(int n) {
  int x = 0;
  for (int b = 1 << 30; b; b >>= 2) {
    if (n >= x + b) {
      n -= x + b;
      x = (x >> 1) + b;
    } else {
      x >>= 1;
    }
  }
  return x;
}

GPoint slot_corner(const Slot *s, int px) {
  GPoint m = slot_mid(s, 0);
  GPoint k = GPoint(m.x < s->center.x ? 0 : s_screen.w, m.y < s->center.y ? 0 : s_screen.h);
  int dx = k.x - s->center.x, dy = k.y - s->center.y;
  int r = s->radius + s->thickness / 2 + px, d = isqrt(dx * dx + dy * dy);
  return GPoint(s->center.x + dx * r / d, s->center.y + dy * r / d);
}

int slot_left_end(const Slot *s) {
  return slot_point(s, 100, 0).x < slot_point(s, 0, 0).x - 1 ? 100 : 0;
}

// Subpixel polar, for fctx paths.
static FPoint fpolar(GPoint c, int32_t angle, int r) {
  return fpoint_polar(FPointI(c.x, c.y), angle, INT_TO_FIXED(r));
}

// The rectangular ring, see ring_shape(). s_sq_hw 0: round.
static int16_t s_sq_out, s_sq_hw, s_sq_hh, s_sq_rc;

void ring_shape(int out, int hw, int hh, int rc) {
  s_sq_out = out;
  s_sq_hw = out ? hw : 0;
  s_sq_hh = hh;
  s_sq_rc = rc;
}

static int32_t abs_i32(int32_t v) {
  return v < 0 ? -v : v;
}

// The rounded rect `r` stands for: `out - r` in from the outer one. Concentric,
// so its corners round less, 4px at least.
static void ring_rect(fixed_t r, fixed_t *hw, fixed_t *hh, fixed_t *rc) {
  fixed_t d = INT_TO_FIXED(s_sq_out) - r;
  *hw = INT_TO_FIXED(s_sq_hw) - d;
  *hh = INT_TO_FIXED(s_sq_hh) - d;
  *rc = clamp_i32(INT_TO_FIXED(s_sq_rc) - d, INT_TO_FIXED(4), *hw < *hh ? *hw : *hh);
}

// fpoint_polar() on the ring: where the ray at `angle` meets that rounded rect.
static FPoint ring_fpoint(FPoint o, int32_t angle, fixed_t r) {
  if (!s_sq_hw) {
    return fpoint_polar(o, angle, r);
  }
  fixed_t hw, hh, rc;
  ring_rect(r, &hw, &hh, &rc);
  int32_t sx = sin_lookup(angle), sy = -cos_lookup(angle), ax = abs_i32(sx), ay = abs_i32(sy);
  // Where it leaves the square-cornered rect; in a corner, its circle instead.
  fixed_t t = ax * hh > ay * hw ? hw * TRIG_MAX_RATIO / ax : hh * TRIG_MAX_RATIO / ay;
  fixed_t px = t * sx / TRIG_MAX_RATIO, py = t * sy / TRIG_MAX_RATIO;
  if (abs_i32(px) > hw - rc && abs_i32(py) > hh - rc) {
    fixed_t kx = px < 0 ? rc - hw : hw - rc, ky = py < 0 ? rc - hh : hh - rc;
    // To the corner's center: `b` along the ray, `d` off it. Not b * b less the
    // center's distance squared: near the arc's ends that rounds off by px.
    int32_t b = (sx * kx + sy * ky) / TRIG_MAX_RATIO, d = (sx * ky - sy * kx) / TRIG_MAX_RATIO;
    t = b + isqrt(rc * rc > d * d ? rc * rc - d * d : 0);
  }
  return FPoint(o.x + t * sx / TRIG_MAX_RATIO, o.y + t * sy / TRIG_MAX_RATIO);
}

GPoint ring_point(GPoint c, int32_t angle, int r) {
  FPoint p = ring_fpoint(FPointI(c.x, c.y), angle, INT_TO_FIXED(r));
  return GPoint((p.x + FIX1 / 2) / FIX1, (p.y + FIX1 / 2) / FIX1);
}

void ring_band(GContext *ctx, GPoint c, int r, int thickness, GColor color) {
  if (!s_sq_hw) {
    graphics_context_set_fill_color(ctx, theme(color));
    graphics_fill_radial(ctx, GRect(c.x - r, c.y - r, 2 * r + 1, 2 * r + 1), GOvalScaleModeFitCircle, thickness, 0, TRIG_MAX_ANGLE);
    return;
  }
  // The outer rounded rect and the inner one, a hole in it.
  FContext f;
  path_begin(&f, ctx, color);
  for (int inner = 0; inner < 2; inner++) {
    fixed_t hw, hh, rc;
    ring_rect(INT_TO_FIXED(inner ? r - thickness : r), &hw, &hh, &rc);
    fctx_draw_round_rect(&f, (FRect){ FPoint(INT_TO_FIXED(c.x) - hw, INT_TO_FIXED(c.y) - hh), { 2 * hw, 2 * hh } }, rc);
  }
  path_end(&f);
}

// The outer edge in 1° chords, for the rectangular ring's 4px corners, the inner one back. Round: ring_band's own
// radial fill, so its edges are the band's to the pixel and leave a ring
// beside it whole (an antialiased path bled into Sport's accent ring).
void ring_sector(GContext *ctx, GPoint c, int r, int thickness, int32_t a0, int32_t a1, GColor color) {
  if (!s_sq_hw) {
    GRect box = GRect(c.x - r, c.y - r, 2 * r + 1, 2 * r + 1);
    graphics_context_set_fill_color(ctx, theme(color));
    if (a0 < 0) {
      a0 += TRIG_MAX_ANGLE;
      a1 += TRIG_MAX_ANGLE;
    }
    graphics_fill_radial(ctx, box, GOvalScaleModeFitCircle, thickness, a0, a1);
    return;
  }
  FPoint o = FPointI(c.x, c.y);
  int n = 1 + (a1 - a0) * 360 / TRIG_MAX_ANGLE;
  FContext f;
  path_begin(&f, ctx, color);
  for (int i = 0; i <= n; i++) {
    path_point(&f, i, ring_fpoint(o, a0 + (a1 - a0) * i / n, INT_TO_FIXED(r)));
  }
  for (int i = n; i >= 0; i--) {
    fctx_line_to(&f, ring_fpoint(o, a0 + (a1 - a0) * i / n, INT_TO_FIXED(r - thickness)));
  }
  fctx_close_path(&f);
  path_end(&f);
}

// Arc with half-circle caps. from/to in either order.
void slot_arc(GContext *ctx, const Slot *s, int from_pct, int to_pct, GColor color) {
  int32_t a = slot_angle(s, from_pct), b = slot_angle(s, to_pct);
  if (a > b) { int32_t t = a; a = b; b = t; }
  if (s_measuring) {
    int32_t cap = px_angle(s, s->thickness / 2);
    s_measured_arc = true;
    measure_span(a - cap, b + cap);
    return;
  }
  FContext f;
  path_begin(&f, ctx, color);
  fctx_draw_arc_line(&f, FPointI(s->center.x, s->center.y), INT_TO_FIXED(s->radius), INT_TO_FIXED(s->thickness), a, b, FCapRound);
  path_end(&f);
}

// fctx_line_to along the arc `r` px out from `from` to `to`, in ~4px chords.
static void arc_to(FContext *f, GPoint c, int32_t from, int32_t to, int r) {
  int n = 1 + abs_i32(to - from) * r * 3 / (TRIG_MAX_ANGLE * 2);
  for (int i = 1; i <= n; i++) {
    fctx_line_to(f, fpolar(c, from + (to - from) * i / n, r));
  }
}

// One antialiased fctx path: the four sides, each corner a curve pulled
// toward the sharp corner. The long sides follow the arc: the ring's boxes
// span 30° and more, too wide for one chord.
void slot_box(GContext *ctx, const Slot *s, int from_pct, int to_pct, int r, GColor color) {
  int32_t a = slot_angle(s, from_pct), b = slot_angle(s, to_pct);
  if (a > b) { int32_t t = a; a = b; b = t; }
  if (s_measuring) {
    s_measured_arc = true;
    measure_span(a, b);
    return;
  }
  int outer = s->radius + s->thickness / 2, inner = outer - s->thickness;
  int32_t io = r * PX_ANGLE / outer, ii = r * PX_ANGLE / inner;
  GPoint c = s->center;
  FContext f;
  path_begin(&f, ctx, color);
  fctx_move_to(&f, fpolar(c, a + io, outer));
  arc_to(&f, c, a + io, b - io, outer);
  fctx_curve_to(&f, fpolar(c, b, outer), fpolar(c, b, outer), fpolar(c, b, outer - r));
  fctx_line_to(&f, fpolar(c, b, inner + r));
  fctx_curve_to(&f, fpolar(c, b, inner), fpolar(c, b, inner), fpolar(c, b - ii, inner));
  arc_to(&f, c, b - ii, a + ii, inner);
  fctx_curve_to(&f, fpolar(c, a, inner), fpolar(c, a, inner), fpolar(c, a, inner + r));
  fctx_line_to(&f, fpolar(c, a, outer - r));
  fctx_curve_to(&f, fpolar(c, a, outer), fpolar(c, a, outer), fpolar(c, a + io, outer));
  fctx_close_path(&f);
  path_end(&f);
}

// Polygon of 10° chords, the points below the cut pulled up onto it.
void disc_fill(GContext *ctx, GPoint c, int r, int cut, GColor color) {
  fixed_t max_y = INT_TO_FIXED(c.y + cut);
  FContext f;
  path_begin(&f, ctx, color);
  for (int i = 0; i < 36; i++) {
    FPoint p = fpolar(c, i * TRIG_MAX_ANGLE / 36, r);
    if (p.y > max_y) {
      p.y = max_y;
    }
    path_point(&f, i, p);
  }
  fctx_close_path(&f);
  path_end(&f);
}

// The limb down the lit side in 15° chords, then back up the terminator: the
// same half ellipse squeezed by cos(phase), on the dark side once past half.
void moon_fill(GContext *ctx, GPoint c, int r, int32_t phase, GColor color) {
  const int N = 12;
  int side = phase < TRIG_MAX_ANGLE / 2 ? 1 : -1;
  int32_t k = cos_lookup(phase);
  FPoint o = FPointI(c.x, c.y);
  fixed_t R = INT_TO_FIXED(r);
  FContext f;
  path_begin(&f, ctx, color);
  for (int i = 0; i < 2 * N; i++) {
    int32_t a = (i <= N ? i : 2 * N - i) * TRIG_MAX_ANGLE / (2 * N);
    fixed_t w = R * sin_lookup(a) / TRIG_MAX_RATIO;
    if (i > N) {
      w = w * k / TRIG_MAX_RATIO;
    }
    FPoint p = FPoint(o.x + side * w, o.y - R * cos_lookup(a) / TRIG_MAX_RATIO);
    path_point(&f, i, p);
  }
  fctx_close_path(&f);
  path_end(&f);
}

void rect_fill(GContext *ctx, GRect rect, int r, GColor color) {
  graphics_context_set_fill_color(ctx, theme(color));
  graphics_fill_rect(ctx, (GRect){ zoom_point(rect.origin), GSize(zoom(rect.size.w), zoom(rect.size.h)) },
                     zoom(r), r ? GCornersAll : GCornerNone);
}

void ray_bar(GContext *ctx, GPoint c, int32_t angle, int r0, int r1, int w, int edge, GColor color) {
  fixed_t h = INT_TO_FIXED(w) / 2;
  FPoint o = FPointI(c.x, c.y);
  FContext f;
  path_begin(&f, ctx, color);
  FPoint p0 = fpoint_polar(o, angle, INT_TO_FIXED(r0) + h), p1 = fpoint_polar(o, angle, INT_TO_FIXED(r1) - h);
  fctx_draw_line(&f, p0, p1, INT_TO_FIXED(w), FCapRound);
  if (edge) {
    fctx_draw_line(&f, p0, p1, INT_TO_FIXED(w - 2 * edge), FCapRound);  // over it in one fill: a hole
  }
  path_end(&f);
}

void ray_ticks_some(GContext *ctx, GPoint c, int32_t a0, int n, int count, int r0, int r1, int w, GColor color) {
  FPoint o = FPointI(c.x, c.y);
  FContext f;
  path_begin(&f, ctx, color);
  for (int i = 0; i < count; i++) {
    int32_t a = a0 + i * TRIG_MAX_ANGLE / n;
    fctx_draw_line(&f, ring_fpoint(o, a, INT_TO_FIXED(r0)), ring_fpoint(o, a, INT_TO_FIXED(r1)), INT_TO_FIXED(w), FCapButt);
  }
  path_end(&f);
}

void ray_ticks(GContext *ctx, GPoint c, int32_t a0, int n, int r0, int r1, int w, GColor color) {
  ray_ticks_some(ctx, c, a0, n, n, r0, r1, w, color);
}

void ray_poly(GContext *ctx, GPoint c, int32_t angle, const GPoint *pts, int n, GColor color) {
  FContext f;
  path_begin(&f, ctx, color);
  fctx_set_offset(&f, FPointI(c.x, c.y));
  fctx_set_rotation(&f, angle);
  for (int i = 0; i < n; i++) {
    FPoint p = FPointI(pts[i].y, -pts[i].x);  // as at 12 o'clock
    path_point(&f, i, p);
  }
  fctx_close_path(&f);
  path_end(&f);
}

// fctx, not graphics_fill_circle: that one snaps to a pixel, off the arc's centerline.
void slot_dot(GContext *ctx, const Slot *s, int pct, int r, int edge, GColor fill, GColor ring) {
  if (s_measuring) {
    measure_point(slot_point(s, pct, 0), r + edge);
    return;
  }
  FPoint p = fpolar(s->center, slot_angle(s, pct), s->radius);
  FContext f;
  fctx_init_context(&f, ctx);
  zoom_path(&f);
  for (int i = 0; i < 2; i++) {
    fctx_set_fill_color(&f, theme(i ? fill : ring));
    fctx_begin_fill(&f);
    fctx_draw_arc(&f, p, 0, INT_TO_FIXED(i ? r : r + edge), 0, TRIG_MAX_ANGLE);
    fctx_end_fill(&f);
  }
  fctx_deinit_context(&f);
}

// Pull a box back inside the screen: the bounds on rect, the circle on round.
static GPoint clamp_to_screen(GPoint c, int hw, int hh) {
  const int m = 2;
#if defined(PBL_ROUND)
  int cx = s_screen.w / 2, cy = s_screen.h / 2, r = cx - m;
  int dx = c.x - cx, dy = c.y - cy;
  for (int i = 0; i < 32; i++) {
    int ex = abs(dx) + hw, ey = abs(dy) + hh;
    if (ex * ex + ey * ey <= r * r) {
      break;
    }
    dx = dx * 15 / 16;
    dy = dy * 15 / 16;
  }
  return GPoint(cx + dx, cy + dy);
#else
  return GPoint(clamp_i32(c.x, hw + m, s_screen.w - hw - m),
                clamp_i32(c.y, hh + m, s_screen.h - hh - m));
#endif
}

void text_draw(GContext *ctx, const char *txt, GPoint c, int size, GColor color) {
  if (!s_font || !txt[0]) {
    return;
  }
  c = zoom_point(c);
  size = zoom(size);
  if (s_measuring) {
    measure_point(c, text_width(txt, size) / 2);
    return;
  }
  c = clamp_to_screen(c, text_width(txt, size) / 2, size / 2 + 1);
  FContext f;
  fctx_init_context(&f, ctx);
  fctx_set_text_cap_height(&f, s_font, size);
  fctx_set_offset(&f, FPointI(c.x, c.y));
  text_fill(&f, color);
  fctx_begin_fill(&f);
  fctx_draw_string(&f, txt, s_font, GTextAlignmentCenter, FTextAnchorCapMiddle);
  path_end(&f);
}

// Curved text centered on `c`, on the circle through it around `center`. The
// bottom half runs the other way so it never reads upside down.
void text_draw_along(GContext *ctx, const char *txt, GPoint c, GPoint center, int size,
                     GColor color) {
  int dx = c.x - center.x, dy = c.y - center.y, r = isqrt(dx * dx + dy * dy);
  text_draw_arc(ctx, txt, center, ray_angle(dx, dy, r), r, size, color);
}

void text_draw_arc(GContext *ctx, const char *txt, GPoint center, int32_t a, int r, int size,
                   GColor color) {
  if (!s_font || r == 0) {
    return;
  }
  if (s_measuring) {
    int32_t h = text_width(txt, size) / 2 * PX_ANGLE / r;
    measure_span(a - h, a + h);
    return;
  }
  // ponytail: one fill for the text, where letters that overlap would leave a
  // hole: none do at these sizes and radii (checked up to 18px at r 68).
  FContext f;
  fctx_init_context(&f, ctx);
  fctx_set_text_cap_height(&f, s_font, size);
  text_fill(&f, color);
  fctx_set_offset(&f, FPointI(center.x, center.y));
  fctx_set_rotation(&f, a);
  fctx_begin_fill(&f);
  fctx_draw_string_arc(&f, txt, s_font, INT_TO_FIXED(r), FTextFaceUp, GTextAlignmentCenter, FTextAnchorCapMiddle);
  path_end(&f);
}

int text_width(const char *txt, int size) {
  return FIXED_TO_INT(ffont_string_width(s_font, txt, size));
}
