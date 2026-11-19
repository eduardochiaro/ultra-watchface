#include "complications.h"
#include "../lang.h"

// The next event in the phone's calendars, as the calendar plugin last said
// (src/pkjs/calendar.js). Cached so a restart shows it before the phone answers.
#define PK_EVENT 26

typedef struct {
  int32_t start, end;  // seconds since the epoch; start 0: none
  bool all_day;
  char name[25];
} Event;

static Event s_event;

void event_init(void) {
  persist_read_data(PK_EVENT, &s_event, sizeof(s_event));
}

bool event_handle_message(DictionaryIterator *iter) {
  Tuple *t = dict_find(iter, MESSAGE_KEY_EVENT_START);
  if (!t) {
    return false;
  }
  s_event.start = t->value->int32;
  if ((t = dict_find(iter, MESSAGE_KEY_EVENT_END))) {
    s_event.end = t->value->int32;
  }
  if ((t = dict_find(iter, MESSAGE_KEY_EVENT_ALLDAY))) {
    s_event.all_day = t->value->int32;
  }
  s_event.name[0] = '\0';
  if ((t = dict_find(iter, MESSAGE_KEY_EVENT_NAME)) && t->type == TUPLE_CSTRING) {
    strncpy(s_event.name, t->value->cstring, sizeof(s_event.name) - 1);
    s_event.name[sizeof(s_event.name) - 1] = '\0';
  }
  persist_write_data(PK_EVENT, &s_event, sizeof(s_event));
  return true;
}

// Known and not over: one that ended while the phone was away is gone, not next.
static bool event_known(time_t now) {
  return s_event.start && now < s_event.end;
}

// When it starts into `buf`: "9:30" today, "TUE 9:30" another day; all day:
// "" today, "TUE" another. "--" for none.
static void event_when(char *buf, size_t n, time_t now) {
  if (!event_known(now)) {
    snprintf(buf, n, "--");
    return;
  }
  struct tm today = *localtime(&now);
  // An all-day one starts at midnight, local or UTC by the phone: its middle is the day either way.
  time_t at = s_event.all_day ? s_event.start + 12 * 3600 : s_event.start;
  struct tm *t = localtime(&at);
  bool other_day = t->tm_yday != today.tm_yday || t->tm_year != today.tm_year;
  const char *day = other_day && now < s_event.start ? words()->days[t->tm_wday] : "";
  if (s_event.all_day) {
    snprintf(buf, n, "%s", day);
    return;
  }
  int h = t->tm_hour;
  if (!clock_is_24h_style()) {
    h = (h + 11) % 12 + 1;
  }
  snprintf(buf, n, "%s%s%d:%02d", day, day[0] ? " " : "", h, t->tm_min);
}

// The first `n` bytes of `s` into `buf`, not cutting a letter in two.
static void event_short(char *buf, const char *s, size_t n) {
  size_t len = strlen(s);
  if (len > n) {
    len = n;
    while (len && ((uint8_t)s[len] & 0xC0) == 0x80) {
      len--;
    }
  }
  memcpy(buf, s, len);
  buf[len] = '\0';
}

// Like the countdown: "9:30" on the arc, the name beside it. Gabbro has no room
// there: one line, "9:30 STANDUP".
void comp_event_draw(GContext *ctx, const Slot *s) {
  time_t now = time(NULL);
  char when[16], buf[48];
  event_when(when, sizeof(when), now);
  const char *name = event_known(now) ? s_event.name : "";
#if defined(PBL_PLATFORM_GABBRO)
  snprintf(buf, sizeof(buf), "%s%s%s", when, when[0] && name[0] ? " " : "", name);
#else
  snprintf(buf, sizeof(buf), "%s", when[0] ? when : name);
  if (when[0] && name[0]) {
    text_draw_along(ctx, name, slot_mid(s, COMP_THUMB + 2), s->center, comp_fit(ctx, name, COMP_TEXT + 2, slot_len(s)), GColorWhite);
  }
#endif
  text_draw_along(ctx, buf, slot_mid(s, 0), s->center, comp_fit(ctx, buf, COMP_TEXT + 2, slot_len(s)), GColorWhite);
}

// The name small in orange, the time big. The ring fills over the hour before
// it starts, then empties as it runs out.
// ponytail: one event; when it ends the ring waits for the phone's next.
void center_event_draw(GContext *ctx, GPoint c) {
  time_t now = time(NULL);
  char when[16], name[8];
  event_when(when, sizeof(when), now);
  event_short(name, event_known(now) ? s_event.name : "", 6);
  int pct = 0;
  if (event_known(now) && !s_event.all_day) {
    pct = now < s_event.start ? 100 - (s_event.start - now) * 100 / 3600
                              : 100 - (now - s_event.start) * 100 / (s_event.end - s_event.start);
  }
  center_gauge(ctx, c, pct, GColorOrange);
  int width = 2 * SUB_R - SUB_T - 4;
  if (!when[0]) {  // all day, today: the name alone
    center_fit_text(ctx, name, GPoint(c.x, c.y - 1), SUB_TEXT, width, GColorWhite);
    return;
  }
  center_fit_text(ctx, name, GPoint(c.x, c.y - 7), SUB_SMALL + 1, width, GColorOrange);
  center_fit_text(ctx, when, GPoint(c.x, c.y + (name[0] ? 2 : -1)), SUB_TEXT, width, GColorWhite);
}
