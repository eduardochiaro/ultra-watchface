#include "complications.h"
#include "../message.h"

// Custom API complications. The phone fetches each one's URL and fills in its
// patterns (src/pkjs/api.js); the watch keeps the result and draws it. Plugin
// complications come the same way (src/pkjs/plugin.js), after them: index
// API_MAX + their number.

#define PK_API 60  // + index: a key each, all of them would not fit one
#define PK_API_OLD 40  // before name[] grew: API_MAX keys, dropped
#define PK_EVENT_OLD 26  // the retired Next event's, dropped
#define API_ALL (API_MAX + PLUGIN_MAX)

enum { API_TEXT, API_BAR, API_GAUGE, API_SECTIONS };  // API_TYPES in src/pkjs/config.js

typedef struct {
  uint8_t type;
  int8_t pct;           // bar and gauge: the value between min and max, -1 = unknown
  char name[6];         // the header: 4 characters for an API one, 5 for a plugin's ("09:30")
  char text[41];        // corners shrink it to fit; a joined run fits about 40
  char min[7], max[7];  // gauge end labels
  uint8_t color;        // GColor8 argb picked for it, 0 = the accent (chrome yellow, themed)
} Api;

// Each from the first time it is drawn or received: most faces show none or
// one, and all of them are 1KB. NULL: not yet.
static Api *s_api[API_ALL];

// Number `i`, what flash has of it the first time; NULL only with no memory left.
static Api *api_load(int i) {
  if (!s_api[i] && (s_api[i] = calloc(1, sizeof(Api)))) {
    // ponytail: one saved before text[] grew is dropped; the phone sends it again.
    if (persist_get_size(PK_API + i) == (int)sizeof(Api)) {
      persist_read_data(PK_API + i, s_api[i], sizeof(Api));
    } else {
      persist_delete(PK_API + i);
    }
  }
  return s_api[i];
}

// The same to draw: an empty one if there is no memory.
static const Api *api_get(int i) {
  static const Api NONE;
  const Api *a = api_load(i);
  return a ? a : &NONE;
}

void api_init(void) {
  // ponytail: the old layout's values are gone, the phone sends the API ones again when it connects.
  for (int i = 0; i < API_MAX; i++) {
    persist_delete(PK_API_OLD + i);
  }
  persist_delete(PK_EVENT_OLD);
}

bool api_handle_message(DictionaryIterator *iter, bool *changed) {
  int32_t i, v;
  if (!message_int(iter, MESSAGE_KEY_API_INDEX, &i)) {
    return false;
  }
  Api *a = i < 0 || i >= API_ALL ? NULL : api_load(i);
  if (!a) {
    *changed = false;
    return true;
  }
  Api old = *a;
  if (message_int(iter, MESSAGE_KEY_API_TYPE, &v)) {
    a->type = v;
  }
  if (message_int(iter, MESSAGE_KEY_API_PCT, &v)) {
    a->pct = clamp_i32(v, -1, 100);
  }
  if (message_int(iter, MESSAGE_KEY_API_COLOR, &v)) {
    a->color = v ? v | 0xC0 : 0;
  }
  message_text(iter, MESSAGE_KEY_API_NAME, a->name, sizeof(a->name));
  message_text(iter, MESSAGE_KEY_API_TEXT, a->text, sizeof(a->text));
  message_text(iter, MESSAGE_KEY_API_MIN, a->min, sizeof(a->min));
  message_text(iter, MESSAGE_KEY_API_MAX, a->max, sizeof(a->max));
  // The same reading again (a resend after a lost reply): no flash write, no redraw.
  *changed = memcmp(&old, a, sizeof(Api)) != 0;
  if (*changed) {
    persist_write_data(PK_API + i, a, sizeof(Api));
  }
  return true;
}

int api_index(ComplicationId id) {
  if (id >= COMP_API && id <= COMP_API_LAST) {
    return id - COMP_API;
  }
  if (id >= COMP_PLUGIN && id <= COMP_PLUGIN_LAST) {
    return API_MAX + id - COMP_PLUGIN;
  }
  return -1;
}

void api_ready(ComplicationId id) {
  int i = api_index(id);
  if (i >= 0) {
    api_load(i);
  }
}

static const char *api_text(const Api *a) {
  return a->text[0] ? a->text : "--";  // nothing received yet
}

// Its color: the one picked, kept in any scheme, else chrome yellow, which
// follows the scheme (the accent's).
static GColor api_ink(const Api *a) {
  return a->color ? fixed((GColor){ .argb = a->color }) : GColorChromeYellow;
}

// Sections: six even bands in its color, lit up to the one pct is in, like
// the AQI's. pct is the band value; -1 none lit.
static void six_bands(Band six[6], GColor ink) {
  static const int16_t TO[6] = { 16, 33, 50, 66, 83, INT16_MAX };
  for (int n = 0; n < 6; n++) {
    six[n] = (Band){ TO[n], ink.argb };
  }
}

// Bar: like rain, along a slot the header where its icon goes; in a corner
// curved beside the arc, as Text's. Gauge: like temperature,
// "HEAD value". Text: like the countdown, the value along the arc and the
// header curved beside it, toward the corner; along a slot there is no room there: "HEAD value".
void comp_api_draw(GContext *ctx, const Slot *s, int i) {
  const Api *a = api_get(i);
  char buf[sizeof(a->name) + sizeof(a->text)];
  snprintf(buf, sizeof(buf), "%s%s%s", a->name, a->name[0] ? " " : "", api_text(a));
  GColor ink = api_ink(a);
  Band six[6];
  six_bands(six, ink);
  if (a->type == API_SECTIONS) {
    comp_band_draw(ctx, s, a->pct, six, a->name, api_text(a));
  } else if (a->type == API_GAUGE) {
    comp_range_draw(ctx, s, a->pct, a->min, a->max, buf, &ink.argb, 1);
  } else if (a->type == API_BAR) {
    // Its header is a word, not an icon: beside the arc, curved like Text's,
    // rather than upright in the corner where an icon goes.
    if (!SLOT_ALONG(s)) {
      text_draw_along(ctx, a->name, slot_mid(s, COMP_THUMB + 2), s->center, comp_fit(a->name, COMP_TEXT + 2, slot_len(s)), ink);
    }
    comp_fill_gauge(ctx, s, a->pct, ink, COMP_TRACK, api_text(a), SLOT_ALONG(s) ? a->name : NULL);
  } else {
    if (!SLOT_ALONG(s)) {
      snprintf(buf, sizeof(buf), "%s", api_text(a));
      text_draw_along(ctx, a->name, slot_mid(s, COMP_THUMB + 2), s->center, comp_fit(a->name, COMP_TEXT + 2, slot_len(s)), ink);
    }
    // A long one (an event's name) cut short rather than too small to read. Joined
    // corners: centered on the whole run, not its owner's corner, to use all of it.
    int size = comp_clip(buf, COMP_TEXT + 2, COMP_TEXT, slot_len(s));
    text_draw_along(ctx, buf, slot_point(s, 50, 0), s->center, size, GColorWhite);
  }
}

void center_api_draw(GContext *ctx, GPoint c, int i) {
  const Api *a = api_get(i);
  int inner = 2 * SUB_R - SUB_T - 4;  // inside the ring
  GColor ink = api_ink(a);
  Band six[6];
  six_bands(six, ink);
  if (a->type == API_SECTIONS) {
    center_band_draw(ctx, c, a->pct, six, a->name, api_text(a));
  } else if (a->type == API_GAUGE) {
    center_range_draw(ctx, c, a->pct, a->min, a->max, api_text(a), a->name, &ink.argb, 1);
  } else if (a->type == API_BAR) {
    // The value in the ring, the name in its gap.
    center_gauge(ctx, c, a->pct, ink);
    center_fit_text(ctx, api_text(a), GPoint(c.x, c.y - 1), SUB_TEXT + 2, inner, GColorWhite);
    text_draw(ctx, a->name, GPoint(c.x, c.y + SUB_LOW), SUB_SMALL, GColorWhite);
  } else {
    // No ring: the name as a caption over the value.
    text_draw(ctx, a->name, GPoint(c.x, c.y - SUB_R + 5), SUB_SMALL, ink);
    char buf[sizeof(a->text)];
    snprintf(buf, sizeof(buf), "%s", api_text(a));
    int size = comp_clip(buf, SUB_TEXT + 2, SUB_SMALL, 2 * SUB_R);  // down to its caption's size
    text_draw(ctx, buf, GPoint(c.x, c.y + (a->name[0] ? 2 : -1)), size, GColorWhite);  // no caption: centered
  }
}
