/**
 * @file text.c
 * @brief Look at a text, measure it and change it.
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
int console_internal_is_missing(const char *text) {
  return text == NULL || text[0] == '\0';
}

/** {@inheritdoc} */
void console_internal_replace_controls(char *text) {
  size_t length = 0;
  size_t place = 0;
  while (text[place] != '\0') {
    size_t control_length = st_control_length(&text[place]);
    text[length] = (control_length > 0) ? ' ' : text[place];
    length++;
    place += (control_length > 0) ? control_length : 1;
  }
  text[length] = '\0';
}

/** {@inheritdoc} */
int console_internal_is_text(const char *text, size_t length, const char *expected) {
  return strncmp(expected, text, length) == 0 && expected[length] == '\0';
}

/** {@inheritdoc} */
size_t console_internal_count_characters(const char *text) {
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
int console_internal_is_option(const char *argument) {
  return argument[0] == '-' && argument[1] != '\0';
}
