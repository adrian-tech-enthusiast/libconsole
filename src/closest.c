/**
 * @file closest.c
 * @brief Find the name that a user probably meant.
 */

#include <string.h>
#include "closest.h"
#include "command.h"
#include "console_fields.h"

/**
 * The most letters that may be wrong in a long name.
 */
#define MAX_CHANGE_COUNT 3

/**
 * Give the smaller one of two sizes.
 *
 * @param size_t first
 *   The one number.
 * @param size_t second
 *   The other number.
 *
 * @return size_t
 *   The smaller one.
 */
static size_t smaller_size(size_t first, size_t second) {
  return (first < second) ? first : second;
}

/**
 * Read one more letter of the text: from the changes that the text before it needs, work
 * out the ones that the text with it needs.
 *
 * @param size_t *counts
 *   counts[j] is the number of changes that turn the text so far into the first j letters
 *   of the name.
 * @param char letter
 *   The next letter of the text.
 * @param const char *name
 *   The name.
 */
static void count_with_letter(size_t *counts, char letter, const char *name) {
  // The count before this letter of the text, and before the name's.
  size_t count_before_both = counts[0];
  // Nothing of the name needs every letter of the text dropped.
  counts[0]++;
  for (size_t j = 0; name[j] != '\0'; j++) {
    size_t dropped = counts[j + 1] + 1;
    size_t added = counts[j] + 1;
    size_t changed = count_before_both + ((letter == name[j]) ? 0 : 1);
    count_before_both = counts[j + 1];
    size_t fewest = smaller_size(dropped, added);
    counts[j + 1] = smaller_size(fewest, changed);
  }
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
  // No text at all needs each letter of the name added.
  size_t counts[CONSOLE_MAX_NAME_LENGTH + 1];
  for (size_t j = 0; j <= name_length; j++) {
    counts[j] = j;
  }
  for (size_t i = 0; i < length; i++) {
    count_with_letter(counts, text[i], name);
  }
  return counts[name_length];
}

/** {@inheritdoc} */
void console_internal_closest_start(struct console_closest *closest, const char *text, size_t length) {
  size_t hyphen_count = strspn(text, "-");
  closest->text = text + hyphen_count;
  closest->length = length - hyphen_count;
  closest->name = NULL;
  closest->change_limit = smaller_size(closest->length / 2, MAX_CHANGE_COUNT) + 1;
}

/** {@inheritdoc} */
void console_internal_closest_compare(struct console_closest *closest, const char *name) {
  size_t change_count = count_changes(closest->text, closest->length, name);
  if (change_count < closest->change_limit) {
    closest->name = name;
    closest->change_limit = change_count;
  }
}

/** {@inheritdoc} */
const char* console_internal_find_closest_command(const struct console *console, const char *name, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, name, length);
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console->commands.elements[i];
    console_internal_closest_compare(&closest, command->name);
  }
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  return closest.name;
}

/** {@inheritdoc} */
const char* console_internal_find_closest_option(const struct console_command *command, const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->role == CONSOLE_ROLE_OPTION) {
      console_internal_closest_compare(&closest, item->name);
    }
  }
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  console_internal_closest_compare(&closest, CONSOLE_QUIET_NAME);
  console_internal_closest_compare(&closest, CONSOLE_VERBOSE_NAME);
  return closest.name;
}

/** {@inheritdoc} */
const char* console_internal_find_closest_first_option(const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  console_internal_closest_compare(&closest, CONSOLE_VERSION_NAME);
  return closest.name;
}
