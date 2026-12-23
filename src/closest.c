#include <string.h>
#include "closest.h"
#include "structs.h"

/**
 * The most letters that may be wrong in a long name.
 */
#define MAX_CHANGE_COUNT 3

/**
 * Give the smaller one of two numbers.
 *
 * @param size_t first
 *   The one number.
 * @param size_t second
 *   The other number.
 *
 * @return size_t
 *   The smaller one.
 */
static size_t smaller(size_t first, size_t second) {
  return (first < second) ? first : second;
}

/**
 * Count the letters to add, drop or change to turn a text into a name: the
 * Levenshtein distance.
 *
 * @param const char *text
 *   The text. It needs no zero byte at its end.
 * @param size_t length
 *   The number of its bytes.
 * @param const char *name
 *   The name.
 *
 * @return size_t
 *   The smallest number of changes.
 */
static size_t count_changes(const char *text, size_t length, const char *name) {
  size_t name_length = strlen(name);
  // counts[j] is for the text read so far and the first j letters of the name. No
  // text at all needs each of those letters added.
  size_t counts[CONSOLE_MAX_NAME_LENGTH + 1];
  for (size_t j = 0; j <= name_length; j++) {
    counts[j] = j;
  }
  for (size_t i = 0; i < length; i++) {
    // The count before this letter of the text, and before the name's.
    size_t count_before_both = counts[0];
    counts[0] = i + 1;
    for (size_t j = 0; j < name_length; j++) {
      size_t dropped = counts[j + 1] + 1;
      size_t added = counts[j] + 1;
      size_t changed = count_before_both + ((text[i] == name[j]) ? 0 : 1);
      count_before_both = counts[j + 1];
      size_t fewest = smaller(dropped, added);
      counts[j + 1] = smaller(fewest, changed);
    }
  }
  return counts[name_length];
}

/** {@inheritdoc} */
void console_closest_start(struct console_closest *closest, const char *text, size_t length) {
  size_t hyphen_count = strspn(text, "-");
  closest->text = text + hyphen_count;
  closest->length = length - hyphen_count;
  closest->name = NULL;
  closest->change_limit = smaller(closest->length / 2, MAX_CHANGE_COUNT) + 1;
}

/** {@inheritdoc} */
void console_closest_compare(struct console_closest *closest, const char *name) {
  size_t change_count = count_changes(closest->text, closest->length, name);
  if (change_count < closest->change_limit) {
    closest->name = name;
    closest->change_limit = change_count;
  }
}
