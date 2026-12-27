/**
 * @file text.c
 * @brief Copy, compare and measure a text.
 */

#include <string.h>
#include <strutils.h>
#include "text.h"

/**
 * The two bits that tell what a byte is in UTF-8 (RFC 3629, section 3).
 */
#define BYTE_KIND_MASK 0xC0

/**
 * These two bits in a byte that goes on with a character.
 */
#define NEXT_BYTE_KIND 0x80

/** {@inheritdoc} */
char *console_copy_text(const char *text) {
  if (text == NULL || text[0] == '\0') {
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

/** {@inheritdoc} */
int console_is_text(const char *text, size_t length, const char *expected) {
  return strncmp(expected, text, length) == 0 && expected[length] == '\0';
}

/** {@inheritdoc} */
size_t console_count_characters(const char *text) {
  size_t count = 0;
  for (size_t i = 0; text[i] != '\0'; i++) {
    // Every character has one byte of another kind: its first one.
    if ((text[i] & BYTE_KIND_MASK) != NEXT_BYTE_KIND) {
      count++;
    }
  }
  return count;
}

/** {@inheritdoc} */
int console_is_option(const char *argument) {
  return argument[0] == '-' && argument[1] != '\0';
}
