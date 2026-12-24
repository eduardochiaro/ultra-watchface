#include "message.h"

bool message_int(DictionaryIterator *iter, uint32_t key, int32_t *v) {
  Tuple *t = dict_find(iter, key);
  if (t) {
    *v = t->value->int32;
  }
  return t;
}

void message_text(DictionaryIterator *iter, uint32_t key, char *text, size_t size) {
  Tuple *t = dict_find(iter, key);
  if (t && t->type == TUPLE_CSTRING) {
    strncpy(text, t->value->cstring, size - 1);
  }
}
