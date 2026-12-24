#pragma once
#include <pebble.h>
#include "keys.h"

// Reading a message from the phone. Both leave what they fill alone when the
// message has no such key.
bool message_int(DictionaryIterator *iter, uint32_t key, int32_t *v);
// `size` is the whole buffer's; its last byte must be 0 already and stays so.
void message_text(DictionaryIterator *iter, uint32_t key, char *text, size_t size);
