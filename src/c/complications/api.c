#include "complications.h"

// Custom API complications. The phone fetches each one's URL and fills in its
// patterns (src/pkjs/api.js); the watch keeps the result and draws it. Plugin
// complications come the same way (src/pkjs/plugin.js), after them: index
// API_MAX + their number.

#define PK_API 60  // + index: a key each, all of them would not fit one
#define PK_API_OLD 40  // before name[] grew: API_MAX keys, dropped
#define PK_EVENT_OLD 26  // the retired Next event's, dropped
#define API_ALL (API_MAX + PLUGIN_MAX)

enum { API_TEXT, API_BAR, API_GAUGE };  // API_TYPES in src/pkjs/config.js

typedef struct {
  uint8_t type;
  int8_t pct;           // bar and gauge: the value between min and max, -1 = unknown
  char name[6];         // the header: 4 characters for an API one, 5 for a plugin's ("09:30")
  char text[21];        // corners shrink it to fit
  char min[7], max[7];  // gauge end labels
} Api;

static Api s_api[API_ALL];

void api_init(void) {
  for (int i = 0; i < API_ALL; i++) {
    persist_read_data(PK_API + i, &s_api[i], sizeof(Api));
  }
  // ponytail: the old layout's values are gone, the phone sends the API ones again when it connects.
  for (int i = 0; i < API_MAX; i++) {
    if (persist_exists(PK_API_OLD + i)) {
      persist_delete(PK_API_OLD + i);
    }
  }
  if (persist_exists(PK_EVENT_OLD)) {
    persist_delete(PK_EVENT_OLD);
  }
}

bool api_handle_message(DictionaryIterator *iter) {
  Tuple *t = dict_find(iter, MESSAGE_KEY_API_INDEX);
  if (!t) {
    return false;
  }
  int i = t->value->int32;
  if (i < 0 || i >= API_ALL) {
    return true;
  }
  Api *a = &s_api[i];
  if ((t = dict_find(iter, MESSAGE_KEY_API_TYPE))) {
    a->type = t->value->int32;
  }
  if ((t = dict_find(iter, MESSAGE_KEY_API_PCT))) {
    a->pct = clamp_i32(t->value->int32, -1, 100);
  }
  const struct { uint32_t key; char *dst; size_t size; } texts[] = {
    { MESSAGE_KEY_API_NAME, a->name, sizeof(a->name) },
    { MESSAGE_KEY_API_TEXT, a->text, sizeof(a->text) },
    { MESSAGE_KEY_API_MIN,  a->min,  sizeof(a->min) },
    { MESSAGE_KEY_API_MAX,  a->max,  sizeof(a->max) },
  };
  for (unsigned n = 0; n < ARRAY_LENGTH(texts); n++) {
    if ((t = dict_find(iter, texts[n].key)) && t->type == TUPLE_CSTRING) {
      strncpy(texts[n].dst, t->value->cstring, texts[n].size - 1);  // the last byte stays 0
    }
  }
  persist_write_data(PK_API + i, a, sizeof(Api));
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

static const uint8_t FILL = GColorChromeYellowARGB8;  // a gauge's arc

static const char *api_text(const Api *a) {
  return a->text[0] ? a->text : "--";  // nothing received yet
}

// Bar: like rain, the header where its icon goes. Gauge: like temperature,
// "HEAD value". Text: like the countdown, the value along the arc and the
// header curved beside it, toward the corner; gabbro has no room there: "HEAD value".
void comp_api_draw(GContext *ctx, const Slot *s, int i) {
  const Api *a = &s_api[i];
  char buf[sizeof(a->name) + sizeof(a->text)];
  snprintf(buf, sizeof(buf), "%s%s%s", a->name, a->name[0] ? " " : "", api_text(a));
  if (a->type == API_GAUGE) {
    comp_range_draw(ctx, s, a->pct, a->min, a->max, buf, &FILL, 1);
  } else if (a->type == API_BAR) {
    comp_fill_gauge(ctx, s, a->pct, GColorChromeYellow, COMP_TRACK, api_text(a), a->name);
  } else {
#if !defined(PBL_PLATFORM_GABBRO)
    snprintf(buf, sizeof(buf), "%s", api_text(a));
    text_draw_along(ctx, a->name, slot_mid(s, COMP_THUMB + 2), s->center, comp_fit(ctx, a->name, COMP_TEXT + 2, slot_len(s)), GColorChromeYellow);
#endif
    // A long one (an event's name) cut short rather than too small to read
    int size = comp_clip(ctx, buf, COMP_TEXT + 2, COMP_TEXT, slot_len(s));
    text_draw_along(ctx, buf, slot_mid(s, 0), s->center, size, GColorWhite);
  }
}

void center_api_draw(GContext *ctx, GPoint c, int i) {
  const Api *a = &s_api[i];
  int inner = 2 * SUB_R - SUB_T - 4;  // inside the ring
  if (a->type == API_GAUGE) {
    center_range_draw(ctx, c, a->pct, a->min, a->max, api_text(a), a->name, &FILL, 1);
  } else if (a->type == API_BAR) {
    // The value in the ring, the name in its gap.
    center_gauge(ctx, c, a->pct, GColorChromeYellow);
    center_fit_text(ctx, api_text(a), GPoint(c.x, c.y - 1), SUB_TEXT + 2, inner, GColorWhite);
    text_draw(ctx, a->name, GPoint(c.x, c.y + SUB_LOW), SUB_SMALL, GColorWhite);
  } else {
    // No ring: the name as a caption over the value.
    text_draw(ctx, a->name, GPoint(c.x, c.y - SUB_R + 5), SUB_SMALL, GColorChromeYellow);
    char buf[sizeof(a->text)];
    snprintf(buf, sizeof(buf), "%s", api_text(a));
    int size = comp_clip(ctx, buf, SUB_TEXT + 2, SUB_SMALL, 2 * SUB_R);  // down to its caption's size
    text_draw(ctx, buf, GPoint(c.x, c.y + 2), size, GColorWhite);
  }
}
