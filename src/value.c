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

#include <stdint.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <num.h>
#include <str.h>
#include "value.h"
#include "writer.h"

/**
 * The digits of a number.
 */
#define DIGITS "0123456789"

/**
 * Give the status of a value for what libstr found in its text.
 *
 * @param enum str_status status
 *   What libstr found.
 *
 * @return enum console_value_status
 *   The status of the value. The limits of the item aren't looked at yet.
 */
static enum console_value_status find_status(enum str_status status) {
  switch (status) {
    case STR_OK:
      return CONSOLE_VALUE_READ;
    case STR_TOO_LARGE:
      return CONSOLE_VALUE_OUT_OF_RANGE;
    case STR_NO_MEMORY:
      return CONSOLE_VALUE_NO_MEMORY;
    case STR_WRONG_FORM:
    case STR_BAD_ARGUMENT:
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
 * @param size_t *number_out
 *   Receives the number, when the text is one.
 *
 * @return enum console_value_status
 *   What came of it.
 */
static enum console_value_status read_number(const struct console_item *item, const char *text, size_t *number_out) {
  size_t length = strlen(text);
  size_t result = 0;
  enum str_status number_status = str_parse_size(text, length, &result);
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
 * str_parse_double() also takes a plus sign and ".5", so the first character is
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
  enum str_status number_status = str_parse_double(text, number_out);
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
  return str_has_text(text, choices, NULL, item->choice_count);
}

/**
 * Write the limits of a number after what it is: " from 1 to 9", " of at least 1", " of
 * at most 9", or nothing.
 *
 * @param struct console_writer *writer
 *   Where the text goes.
 * @param const char *minimum
 *   The smallest number; NULL for none.
 * @param const char *maximum
 *   The largest number; NULL for none.
 */
static void write_limits(struct console_writer *writer, const char *minimum, const char *maximum) {
  if (minimum != NULL && maximum != NULL) {
    console_internal_writer_add(writer, " from ");
    console_internal_writer_add(writer, minimum);
    console_internal_writer_add(writer, " to ");
    console_internal_writer_add(writer, maximum);
  } else if (minimum != NULL) {
    console_internal_writer_add(writer, " of at least ");
    console_internal_writer_add(writer, minimum);
  } else if (maximum != NULL) {
    console_internal_writer_add(writer, " of at most ");
    console_internal_writer_add(writer, maximum);
  } else {
    // Without a limit there is nothing to add.
  }
}

/**
 * Write what a whole number must be.
 *
 * @param struct console_writer *writer
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was.
 */
static void describe_number(struct console_writer *writer, const struct console_item *item, enum console_value_status status) {
  char minimum[STR_SIZE_TEXT_SIZE];
  char maximum[STR_SIZE_TEXT_SIZE];
  str_write_size(item->minimum_number, minimum);
  str_write_size(item->maximum_number, maximum);

  // Somebody who wrote a number that is larger than any has to see the largest one.
  bool has_maximum = item->maximum_number < SIZE_MAX || status == CONSOLE_VALUE_OUT_OF_RANGE;
  const char *shown_minimum = (item->minimum_number > 0) ? minimum : NULL;
  const char *shown_maximum = has_maximum ? maximum : NULL;
  console_internal_writer_add(writer, "a whole number");
  write_limits(writer, shown_minimum, shown_maximum);
}

/**
 * Write what a decimal number must be. Its limits have few digits that read back as the
 * same number, and a point as their decimal sign.
 *
 * @param struct console_writer *writer
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was.
 */
static void describe_decimal(struct console_writer *writer, const struct console_item *item, enum console_value_status status) {
  char minimum[STR_DOUBLE_TEXT_SIZE];
  char maximum[STR_DOUBLE_TEXT_SIZE];
  str_write_short_double(item->minimum_decimal, minimum);
  str_write_short_double(item->maximum_decimal, maximum);

  // An infinite number is no limit.
  const char *shown_minimum = isfinite(item->minimum_decimal) ? minimum : NULL;
  const char *shown_maximum = isfinite(item->maximum_decimal) ? maximum : NULL;
  console_internal_writer_add(writer, "a number");
  write_limits(writer, shown_minimum, shown_maximum);
  if (status == CONSOLE_VALUE_OUT_OF_RANGE) {
    console_internal_writer_add(writer, " that a double can hold");
  }
}

/**
 * Write the words of a choice.
 *
 * @param struct console_writer *writer
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option or argument, with at least one word.
 */
static void describe_choices(struct console_writer *writer, const struct console_item *item) {
  console_internal_writer_add(writer, "one of ");
  for (size_t i = 0; i < item->choice_count; i++) {
    const char *separator = (i > 0) ? ", " : "";
    size_t length = strlen(item->choices[i]);
    console_internal_writer_add(writer, separator);
    console_internal_writer_add_clean(writer, item->choices[i], length);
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
void console_internal_value_describe(struct console_writer *writer, const struct console_item *item, enum console_value_status status) {
  switch (item->kind) {
    case CONSOLE_ITEM_NUMBER:
      describe_number(writer, item, status);
      break;
    case CONSOLE_ITEM_DECIMAL:
      describe_decimal(writer, item, status);
      break;
    case CONSOLE_ITEM_CHOICE:
      describe_choices(writer, item);
      break;
    case CONSOLE_ITEM_TEXT:
    case CONSOLE_ITEM_FLAG:
    default:
      console_internal_writer_add(writer, "a text that isn't empty");
      break;
  }
}
