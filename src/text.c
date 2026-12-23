#include <string.h>
#include <strutils.h>
#include "text.h"

/** {@inheritdoc} */
char *console_copy_text(const char *text) {
  if ((text == NULL) || (text[0] == '\0')) {
    return NULL;
  }
  return st_copy_string(text);
}

/** {@inheritdoc} */
void console_append_text(char *text, size_t size, const char *addition) {
  size_t start = strlen(text);
  size_t room = size - start - 1;
  size_t addition_length = strlen(addition);
  size_t length = (addition_length < room) ? addition_length : room;
  memcpy(text + start, addition, length);
  text[start + length] = '\0';
}
