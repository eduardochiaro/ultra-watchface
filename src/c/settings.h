#pragma once
#include <pebble.h>

// Corner slots, clockwise from top-left. Same order as the SLOT_* message keys.
typedef enum { SLOT_POS_TL, SLOT_POS_TR, SLOT_POS_BR, SLOT_POS_BL, SLOT_POS_COUNT } SlotPos;
// Corners joined across the gap after them, clockwise: one complication, its bar
// running on through the gap. Emery has room between the top two and the bottom
// two only; all four on gabbro is one ring, its labels at 6 o'clock.
enum { JOIN_TOP = 1, JOIN_RIGHT = 2, JOIN_BOTTOM = 4, JOIN_LEFT = 8, JOIN_ALL = 15 };
#if defined(PBL_PLATFORM_GABBRO)
#define JOINABLE JOIN_ALL
#else
#define JOINABLE (JOIN_TOP | JOIN_BOTTOM)
#endif
// Subdials, same order as the CENTER_* message keys.
typedef enum { CENTER_POS_T, CENTER_POS_L, CENTER_POS_R, CENTER_POS_B, CENTER_POS_COUNT } CenterPos;

// Color scheme bits. 0 black, 1 white, 2 white on black, 3 black on white.
// SCHEME_ACCENT is a value, not a bit: custom background + accent colors.
enum { SCHEME_LIGHT = 1, SCHEME_MONO = 2, SCHEME_ACCENT = 4 };

// Hour and minute hands: plain lines, or a thin stem and a rounded bar, solid or
// an outline around the background color.
// Pointer: the bar with a pointed tip. Sword: widest by the stem, tapering to the tip.
// Dauphine: no stem, a long kite out of the pin, one half of it shaded.
// None: no hour or minute hand, for a face that tells the time in a complication.
// Pencil: a wider line, only its thick border: the dial shows through it.
typedef enum { HANDS_LINE, HANDS_BAR, HANDS_OUTLINE, HANDS_POINTER, HANDS_SWORD, HANDS_DAUPHINE, HANDS_NONE, HANDS_PENCIL, HANDS_COUNT } HandStyle;

// The dial's ring. Minimal: ticks only, no numerals. Sport: a white band of
// minute numerals over an accent ring. Chronograph: the band alone, in black and
// white, the hours upright on it. All three leave a larger center: the subdials
// grow to fill it and the hands run longer. Roman: classic, its hours in
// Roman numerals along the dial. Tachymeter: ticks for the seconds around a
// band in the accent, 10..60 on it and a dot between each; the larger center too.
// Compass: chronograph's band as a compass bezel, N E S W and the
// degrees between on it. Fixed: it does not turn to north. Dive: a diving bezel in
// the accent, a triangle at 12, the first 15 minutes ticked, 10..50. Railroad: a
// minute track between two lines, the subdials up to its numerals. 24-hour: a band of 2..24,
// night on top and day below, a notch at the time on it. Markers: dots, bars at
// 3, 6 and 9 and a triangle at 12, no numerals. Standard: markers' layout with
// 12, 3, 6 and 9 and a short line at every hour; a new install's. Classic was
// that until 3.5: the first dial, 1..12 between two circles.
typedef enum { RING_CLASSIC, RING_MINIMAL, RING_SPORT, RING_CHRONO, RING_ROMAN, RING_TACHY, RING_COMPASS, RING_DIVE,
               RING_RAILROAD, RING_24H, RING_MARKERS, RING_STANDARD, RING_COUNT } RingStyle;

typedef struct {
  uint8_t slots[SLOT_POS_COUNT];   // ComplicationId per corner
  bool seconds;
  int32_t step_goal;
  uint8_t scheme;                  // appended: older saves read without it
  uint8_t bg, accent;              // GColor8 argb, used by SCHEME_ACCENT
  // Appended. imperial lands on older saves' trailing pad byte, which was 0.
  bool imperial;                   // distance and elevation units
  uint8_t center[CENTER_POS_COUNT]; // ComplicationId per subdial
  // COMP_CUSTOM text per corner and subdial; font glyphs only (config.js cleans it).
  char slot_text[SLOT_POS_COUNT][13];
  char center_text[CENTER_POS_COUNT][5];  // a monogram: 4 at most
  // Appended: 0 on older saves.
  uint8_t hands;                   // HandStyle, the hour hand's
  // GColor8 argb, fixed in any scheme; 0 = the scheme's own. hand_color is the
  // hour hand's; second_color is also the pin's and the 12/3/6/9 notches'.
  uint8_t hand_color, second_color, minute_color;
  uint8_t ring;                    // RingStyle
  uint8_t band_color;              // the band's; 0 = the scheme's white, tachymeter's, dive's and 24-hour's day the seconds color
  // COMP_ZONE: minutes from UTC, per corner then per subdial. Its name ("PST")
  // is that place's slot_text or center_text.
  // ponytail: a COMP_CALENDAR place keeps its DateFormat here, a COMP_COUNTDOWN
  // place its day (days since 1970-01-01, 0 none); a place shows one of the
  // three. Their own arrays and message keys if a fourth wants in.
  int16_t zone[SLOT_POS_COUNT + CENTER_POS_COUNT];
  bool sweep;                      // the seconds hand glides, not ticks; with `seconds` only
  bool shake_hide;                 // two shakes hide the hands for a few seconds; on the pad byte, 0 on older saves
  bool saver;                      // battery saver: the face sleeps when health goes quiet; appended, 0 on older saves
  bool square;                     // the ring as a rounded rect along the screen's edge; rect lite only, appended
  uint8_t lang;                    // the face's words: 0 the watch's language, else LANG_CODES (i18n.js) + 1; appended
  uint8_t week_start;              // days after Monday the week starts: 0 Monday, 6 Sunday; appended, 0 on older saves
  uint8_t join;                    // JOIN_* bits; appended, 0 on older saves
  // The ring complication: along the top of the dial's ring, centered on 12. Its
  // ComplicationId (0 none on older saves), and its place's text and zone, as a
  // corner's: COMP_ZONE minutes, COMP_CALENDAR format or COMP_COUNTDOWN day. Appended.
  uint8_t ring_slot;
  int16_t ring_zone;
  char ring_text[41];              // as long as a custom or plugin one's: up to half the ring
  uint8_t minute_hands;            // the minute hand's HandStyle + 1; 0 the hour hand's; appended, 0 on older saves
  uint8_t night_color;             // 24-hour's night half; 0 = the scheme's white; appended, 0 on older saves
} Settings;

extern Settings g_settings;
