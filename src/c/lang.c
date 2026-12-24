#include "lang.h"
#include "settings.h"

// In LANG order: LANG_CODES in src/pkjs/i18n.js.
static const char CODES[] = "enfrdenlites";
#define LANGS ((int)sizeof(CODES) / 2)

static int language(void) {
  int i = g_settings.lang - 1;
  if (i < 0 || i >= LANGS) {
    const char *locale = i18n_get_system_locale();  // "fr_FR"
    i = LANGS - 1;
    while (i > 0 && strncmp(locale, CODES + 2 * i, 2) != 0) {
      i--;  // down to English
    }
  }
  return i;
}

// Only the language in use is in memory: its words one after the other, each
// with its 0. Every language's block is the same size, padded with 0s.
const char *word(int i) {
  static char *s_words;
  static int s_loaded = -1;
  int lang = language();
  if (lang != s_loaded) {
    ResHandle res = resource_get_handle(RESOURCE_ID_WORDS);
    size_t size = resource_size(res) / LANGS;
    if (!s_words) {
      s_words = malloc(size);
    }
    if (!s_words || resource_load_byte_range(res, lang * size, (uint8_t *)s_words, size) != size) {
      return "";
    }
    s_loaded = lang;
  }
  const char *w = s_words;
  while (i--) {
    w += strlen(w) + 1;
  }
  return w;
}
