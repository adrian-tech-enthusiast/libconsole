#include <stddef.h>
#include <strutils.h>
#include "text.h"

/** {@inheritdoc} */
char *console_copy_text(const char *text) {
  if ((text == NULL) || (text[0] == '\0')) {
    return NULL;
  }
  return st_copy_string(text);
}
