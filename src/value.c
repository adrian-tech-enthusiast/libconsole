/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file value.c
 * @brief Turn a text into a checked value, and say what a value must be.
 */

#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <num.h>
#include <strutils.h>
#include "output.h"
#include "value.h"

_Static_assert(SIZE_MAX == UINT64_MAX, "libconsole needs a size_t of 64 bits: st_parse_size() reads a whole number into one");

/**
 * The digits of a number.
 */
#define DIGITS "0123456789"

/**
 * Room for the text of any uint64_t: 20 digits and the zero byte.
 */
#define NUMBER_TEXT_SIZE 21

/**
 * Give the status of a value for what libstr found in its text.
 *
 * @param enum st_number_status status
 *   What libstr found.
 *
 * @return enum console_value_status
 *   The status of the value. The limits of the item aren't looked at yet.
 */
static enum console_value_status find_status(enum st_number_status status) {
  switch (status) {
    case ST_NUMBER_READ:
      return CONSOLE_VALUE_READ;
    case ST_NUMBER_TOO_LARGE:
      return CONSOLE_VALUE_OUT_OF_RANGE;
    case ST_NUMBER_NO_MEMORY:
      return CONSOLE_VALUE_NO_MEMORY;
    case ST_NUMBER_WRONG:
    default:
      return CONSOLE_VALUE_WRONG;
  }
}

/**
 * Read a whole number, and check it.
 *
 * @param const struct console_item *item
 *   The option.
 * @param const char *text
 *   The text.
 * @param uint64_t *number_out
 *   Receives the number, when the text is one.
 *
 * @return enum console_value_status
 *   What came of it.
 */
static enum console_value_status read_number(const struct console_item *item, const char *text, uint64_t *number_out) {
  size_t length = strlen(text);
  size_t result = 0;
  enum st_number_status number_status = st_parse_size(text, length, &result);
  enum console_value_status status = find_status(number_status);
  if (status != CONSOLE_VALUE_READ) {
    return status;
  }
  *number_out = result;
  bool is_inside = num_is_size_between(result, item->minimum_number, item->maximum_number);
  return is_inside ? CONSOLE_VALUE_READ : CONSOLE_VALUE_WRONG;
}

/**
 * Tell whether a decimal number is written as 0, such as "0", "0.00" and "0e5".
 *
 * @param const char *text
 *   The number.
 *
 * @return bool
 *   true when it is; false when another digit stands before its exponent.
 */
static bool is_written_as_0(const char *text) {
  size_t exponent_place = strcspn(text, "eE");
  size_t other_digit_place = strcspn(text, "123456789");
  return other_digit_place >= exponent_place;
}

/**
 * Read a decimal number, and check it.
 *
 * st_parse_double() also takes a plus sign and ".5", so the first character is
 * checked here. And it gives 0 for a number that is too small for a double, such as
 * "1e-400": somebody who writes that doesn't mean 0.
 *
 * @param const struct console_item *item
 *   The option. A minus sign may stand before the first digit when its smallest
 *   number is below 0.
 * @param const char *text
 *   The text.
 * @param double *number_out
 *   Receives the number, when the text is one.
 *
 * @return enum console_value_status
 *   What came of it.
 */
static enum console_value_status read_decimal(const struct console_item *item, const char *text, double *number_out) {
  size_t sign_length = (text[0] == '-' && item->minimum_decimal < 0) ? 1 : 0;
  if (strspn(&text[sign_length], DIGITS) == 0) {
    return CONSOLE_VALUE_WRONG;
  }
  enum st_number_status number_status = st_parse_double(text, number_out);
  enum console_value_status status = find_status(number_status);
  if (status != CONSOLE_VALUE_READ) {
    return status;
  }
  if (*number_out == 0 && !is_written_as_0(text)) {
    return CONSOLE_VALUE_OUT_OF_RANGE;
  }
  bool is_inside = num_is_between(*number_out, item->minimum_decimal, item->maximum_decimal);
  return is_inside ? CONSOLE_VALUE_READ : CONSOLE_VALUE_WRONG;
}

/**
 * Tell whether a text is one of an item's words.
 *
 * @param const struct console_item *item
 *   The item.
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_choice(const struct console_item *item, const char *text) {
  const char *const *choices = (const char *const *)item->choices;
  return st_find_text(text, choices, item->choice_count) < item->choice_count;
}

/**
 * Write the limits of a number after what it is: " from 1 to 9", " of at least 1", " of
 * at most 9", or nothing.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const char *minimum
 *   The smallest number; NULL for none.
 * @param const char *maximum
 *   The largest number; NULL for none.
 */
static void write_limits(FILE *stream, const char *minimum, const char *maximum) {
  if (minimum != NULL && maximum != NULL) {
    fprintf(stream, " from %s to %s", minimum, maximum);
  } else if (minimum != NULL) {
    fprintf(stream, " of at least %s", minimum);
  } else if (maximum != NULL) {
    fprintf(stream, " of at most %s", maximum);
  } else {
    // Without a limit there is nothing to add.
  }
}

/**
 * Write a whole number into a text, which fits every one.
 *
 * @param uint64_t number
 *   The number.
 * @param char *text_out
 *   Receives its digits; NUMBER_TEXT_SIZE bytes fit.
 */
static void write_whole_number(uint64_t number, char *text_out) {
  // It fits: the largest one has 20 digits.
  (void)snprintf(text_out, NUMBER_TEXT_SIZE, "%" PRIu64, number);
}

/**
 * Write a decimal number into a text, which fits every one, also an infinite one.
 *
 * @param double number
 *   The number.
 * @param char *text_out
 *   Receives it; ST_DOUBLE_TEXT_SIZE bytes fit.
 */
static void write_decimal_number(double number, char *text_out) {
  // It refuses only a text without this room.
  (void)st_write_short_double(number, text_out, ST_DOUBLE_TEXT_SIZE);
}

/**
 * Write what a whole number must be.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was.
 */
static void describe_number(FILE *stream, const struct console_item *item, enum console_value_status status) {
  char minimum[NUMBER_TEXT_SIZE];
  char maximum[NUMBER_TEXT_SIZE];
  write_whole_number(item->minimum_number, minimum);
  write_whole_number(item->maximum_number, maximum);

  // Somebody who wrote a number that is larger than any has to see the largest one.
  bool has_maximum = item->maximum_number < UINT64_MAX || status == CONSOLE_VALUE_OUT_OF_RANGE;
  const char *shown_minimum = (item->minimum_number > 0) ? minimum : NULL;
  const char *shown_maximum = has_maximum ? maximum : NULL;
  fputs("a whole number", stream);
  write_limits(stream, shown_minimum, shown_maximum);
}

/**
 * Write what a decimal number must be. Its limits have few digits that read back as the
 * same number, and a point as their decimal sign.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was.
 */
static void describe_decimal(FILE *stream, const struct console_item *item, enum console_value_status status) {
  char minimum[ST_DOUBLE_TEXT_SIZE];
  char maximum[ST_DOUBLE_TEXT_SIZE];
  write_decimal_number(item->minimum_decimal, minimum);
  write_decimal_number(item->maximum_decimal, maximum);

  // An infinite number is no limit.
  const char *shown_minimum = isfinite(item->minimum_decimal) ? minimum : NULL;
  const char *shown_maximum = isfinite(item->maximum_decimal) ? maximum : NULL;
  fputs("a number", stream);
  write_limits(stream, shown_minimum, shown_maximum);
  if (status == CONSOLE_VALUE_OUT_OF_RANGE) {
    fputs(" that a double can hold", stream);
  }
}

/**
 * Write the words of a choice.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option or argument, with at least one word.
 */
static void describe_choices(FILE *stream, const struct console_item *item) {
  fputs("one of ", stream);
  for (size_t i = 0; i < item->choice_count; i++) {
    const char *separator = (i > 0) ? ", " : "";
    size_t length = strlen(item->choices[i]);
    fputs(separator, stream);
    console_internal_write_text(stream, item->choices[i], length);
  }
}

/** {@inheritdoc} */
enum console_value_status console_internal_value_read(const struct console_item *item, const char *text, struct console_value *value_out) {
  *value_out = (struct console_value){.item = item, .text = text};
  switch (item->kind) {
    case CONSOLE_ITEM_NUMBER:
      return read_number(item, text, &value_out->number);
    case CONSOLE_ITEM_DECIMAL:
      return read_decimal(item, text, &value_out->decimal);
    case CONSOLE_ITEM_CHOICE:
      return is_choice(item, text) ? CONSOLE_VALUE_READ : CONSOLE_VALUE_WRONG;
    case CONSOLE_ITEM_TEXT:
    case CONSOLE_ITEM_FLAG:
    default:
      return (text[0] == '\0') ? CONSOLE_VALUE_WRONG : CONSOLE_VALUE_READ;
  }
}

/** {@inheritdoc} */
void console_internal_value_describe(FILE *stream, const struct console_item *item, enum console_value_status status) {
  switch (item->kind) {
    case CONSOLE_ITEM_NUMBER:
      describe_number(stream, item, status);
      break;
    case CONSOLE_ITEM_DECIMAL:
      describe_decimal(stream, item, status);
      break;
    case CONSOLE_ITEM_CHOICE:
      describe_choices(stream, item);
      break;
    case CONSOLE_ITEM_TEXT:
    case CONSOLE_ITEM_FLAG:
    default:
      fputs("a text that isn't empty", stream);
      break;
  }
}
