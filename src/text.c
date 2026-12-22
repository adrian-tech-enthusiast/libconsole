#include <stdlib.h>
#include <string.h>
#include "text.h"

/** {@inheritdoc} */
char *console_copy_text(const char *text) {
  if ((text == NULL) || (text[0] == '\0')) {
    return NULL;
  }
  // The zero byte at the end is copied too.
  size_t size = strlen(text) + 1;
  char *copy = malloc(size);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, size);
  return copy;
}
