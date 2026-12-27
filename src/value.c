/**
 * @file value.c
 * @brief Turn a text into a checked value, and say what a value must be.
 */

#include <inttypes.h>
#include <math.h>
#include <string.h>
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
 * How a text was read as a number.
 */
enum number_result {

  /**
   * It is one.
   */
  NUMBER_READ,

  /**
   * It isn't one: it holds something else than digits, or nothing.
   */
  NUMBER_WRONG,

  /**
   * It is larger than the largest uint64_t, or than the largest double.
   */
  NUMBER_TOO_LARGE,

  /**
   * It isn't 0, and no double is that close to 0.
   */
  NUMBER_TOO_SMALL
};

/**
 * Read a whole number.
 *
 * @param const char *text
 *   The text.
 * @param uint64_t *number
 *   Receives the number, when it is one.
 *
 * @return enum number_result
 *   What the text is.
 */
static enum number_result read_number(const char *text, uint64_t *number) {
  size_t digit_count = strspn(text, DIGITS);
  if (digit_count == 0 || text[digit_count] != '\0') {
    return NUMBER_WRONG;
  }
  size_t result = 0;
  // They are all digits, so only a number that is too large is refused here.
  if (st_parse_size(text, digit_count, &result) != 0) {
    return NUMBER_TOO_LARGE;
  }
  *number = result;
  return NUMBER_READ;
}

/**
 * Tell whether a decimal number is written as 0, such as "0", "0.00" and "0e5".
 *
 * @param const char *text
 *   The number.
 *
 * @return int
 *   1 when it is; 0 when another digit stands before its exponent.
 */
static int is_written_as_0(const char *text) {
  size_t exponent_place = strcspn(text, "eE");
  size_t other_digit_place = strcspn(text, "123456789");
  return other_digit_place >= exponent_place;
}

/**
 * Tell whether a text has the form of a decimal number, however large the number is.
 *
 * @param const char *text
 *   The text, which begins with a digit.
 *
 * @return int
 *   1 when digits, a point or none, and an exponent or none are all of it; otherwise 0.
 */
static int has_decimal_form(const char *text) {
  const char *rest = text + strspn(text, DIGITS);
  if (rest[0] == '.') {
    rest++;
    rest += strspn(rest, DIGITS);
  }
  if (rest[0] != 'e' && rest[0] != 'E') {
    return rest[0] == '\0';
  }
  rest++;
  if (rest[0] == '+' || rest[0] == '-') {
    rest++;
  }
  size_t digit_count = strspn(rest, DIGITS);
  return digit_count > 0 && rest[digit_count] == '\0';
}

/**
 * Read a decimal number.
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
 * @param double *number
 *   Receives the number, when it is one.
 *
 * @return enum number_result
 *   What the text is.
 */
static enum number_result read_decimal(const struct console_item *item, const char *text, double *number) {
  size_t sign_length = (text[0] == '-' && item->minimum_decimal < 0) ? 1 : 0;
  const char *digits = text + sign_length;
  if (strspn(digits, DIGITS) == 0 || !has_decimal_form(digits)) {
    return NUMBER_WRONG;
  }
  // The form is right, so only a number that is too large is refused here.
  if (st_parse_double(text, number) != 0) {
    return NUMBER_TOO_LARGE;
  }
  if (*number == 0 && !is_written_as_0(text)) {
    return NUMBER_TOO_SMALL;
  }
  return NUMBER_READ;
}

/**
 * Tell whether a text is one of an item's words.
 *
 * @param const struct console_item *item
 *   The item.
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_choice(const struct console_item *item, const char *text) {
  for (size_t i = 0; i < item->choice_count; i++) {
    if (strcmp(item->choices[i], text) == 0) {
      return 1;
    }
  }
  return 0;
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
 * Write what a whole number must be.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param const char *refused_text
 *   The value that was refused; empty when none was.
 */
static void describe_number(FILE *stream, const struct console_item *item, const char *refused_text) {
  char minimum[NUMBER_TEXT_SIZE];
  char maximum[NUMBER_TEXT_SIZE];
  (void)snprintf(minimum, sizeof(minimum), "%" PRIu64, item->minimum_number);
  (void)snprintf(maximum, sizeof(maximum), "%" PRIu64, item->maximum_number);
  // Somebody who wrote a number that is larger than any has to see the largest one.
  uint64_t number = 0;
  enum number_result result = read_number(refused_text, &number);
  int has_maximum = item->maximum_number < UINT64_MAX || result == NUMBER_TOO_LARGE;
  const char *shown_minimum = (item->minimum_number > 0) ? minimum : NULL;
  const char *shown_maximum = (has_maximum != 0) ? maximum : NULL;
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
 * @param const char *refused_text
 *   The value that was refused; empty when none was.
 */
static void describe_decimal(FILE *stream, const struct console_item *item, const char *refused_text) {
  // Every number fits, also an infinite one, which is no limit.
  char minimum[ST_DOUBLE_TEXT_SIZE];
  char maximum[ST_DOUBLE_TEXT_SIZE];
  (void)st_write_short_double(item->minimum_decimal, minimum, sizeof(minimum));
  (void)st_write_short_double(item->maximum_decimal, maximum, sizeof(maximum));
  const char *shown_minimum = isfinite(item->minimum_decimal) ? minimum : NULL;
  const char *shown_maximum = isfinite(item->maximum_decimal) ? maximum : NULL;
  fputs("a number", stream);
  write_limits(stream, shown_minimum, shown_maximum);
  double number = 0;
  enum number_result result = read_decimal(item, refused_text, &number);
  if (result == NUMBER_TOO_SMALL) {
    fputs(" that isn't too small for a double", stream);
  }
  if (result == NUMBER_TOO_LARGE) {
    fputs(" that isn't too large for a double", stream);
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
    console_write_text(stream, item->choices[i], length);
  }
}

/**
 * Read the text of a value as a whole number, and check it.
 *
 * @param const struct console_item *item
 *   The option.
 * @param struct console_value *value
 *   The value with its text. It receives the number.
 *
 * @return int
 *   0 on success; 1 when it is none, or not between the limits.
 */
static int read_number_value(const struct console_item *item, struct console_value *value) {
  if (read_number(value->text, &value->number) != NUMBER_READ) {
    return 1;
  }
  int is_inside = value->number >= item->minimum_number && value->number <= item->maximum_number;
  return (is_inside != 0) ? 0 : 1;
}

/**
 * Read the text of a value as a decimal number, and check it.
 *
 * @param const struct console_item *item
 *   The option.
 * @param struct console_value *value
 *   The value with its text. It receives the number.
 *
 * @return int
 *   0 on success; 1 when it is none, or not between the limits.
 */
static int read_decimal_value(const struct console_item *item, struct console_value *value) {
  if (read_decimal(item, value->text, &value->decimal) != NUMBER_READ) {
    return 1;
  }
  int is_inside = value->decimal >= item->minimum_decimal && value->decimal <= item->maximum_decimal;
  return (is_inside != 0) ? 0 : 1;
}

/** {@inheritdoc} */
int console_value_read(const struct console_item *item, const char *text, struct console_value *value) {
  *value = (struct console_value){.item = item, .text = text};
  switch (item->kind) {
    case CONSOLE_ITEM_NUMBER:
      return read_number_value(item, value);
    case CONSOLE_ITEM_DECIMAL:
      return read_decimal_value(item, value);
    case CONSOLE_ITEM_CHOICE:
      return is_choice(item, text) ? 0 : 1;
    case CONSOLE_ITEM_TEXT:
    case CONSOLE_ITEM_FLAG:
    default:
      return (text[0] == '\0') ? 1 : 0;
  }
}

/** {@inheritdoc} */
void console_value_describe(FILE *stream, const struct console_item *item, const char *refused_text) {
  switch (item->kind) {
    case CONSOLE_ITEM_NUMBER:
      describe_number(stream, item, refused_text);
      break;
    case CONSOLE_ITEM_DECIMAL:
      describe_decimal(stream, item, refused_text);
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
