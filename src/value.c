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
 * How a text was read as a whole number.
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
   * It is larger than the largest uint64_t.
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
  if ((digit_count == 0) || (text[digit_count] != '\0')) {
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
  return (other_digit_place >= exponent_place);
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
 *   What the text is. A number that is too large for a double is NUMBER_WRONG.
 */
static enum number_result read_decimal(const struct console_item *item, const char *text, double *number) {
  size_t sign_length = ((text[0] == '-') && (item->minimum_decimal < 0)) ? 1 : 0;
  size_t digit_count = strspn(text + sign_length, DIGITS);
  if ((digit_count == 0) || (st_parse_double(text, number) != 0)) {
    return NUMBER_WRONG;
  }
  if ((*number == 0) && (is_written_as_0(text) == 0)) {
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
 * Write a decimal number with few digits that read back as the same one, and with
 * a point as its decimal sign.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param double number
 *   The number.
 */
static void write_decimal(FILE *stream, double number) {
  char text[ST_DOUBLE_TEXT_SIZE];
  // Every number fits.
  (void)st_write_short_double(number, text, sizeof(text));
  fputs(text, stream);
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
  int has_minimum = (item->minimum_number > 0);
  int has_maximum = (item->maximum_number < UINT64_MAX);
  uint64_t number = 0;
  enum number_result result = read_number(refused_text, &number);
  if (result == NUMBER_TOO_LARGE) {
    has_maximum = 1;
  }
  fputs("a whole number", stream);
  if ((has_minimum != 0) && (has_maximum != 0)) {
    fprintf(stream, " from %" PRIu64 " to %" PRIu64, item->minimum_number, item->maximum_number);
  } else if (has_minimum != 0) {
    fprintf(stream, " of at least %" PRIu64, item->minimum_number);
  } else if (has_maximum != 0) {
    fprintf(stream, " of at most %" PRIu64, item->maximum_number);
  } else {
    // Without a limit there is nothing to add.
  }
}

/**
 * Write what a decimal number must be.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option.
 * @param const char *refused_text
 *   The value that was refused; empty when none was.
 */
static void describe_decimal(FILE *stream, const struct console_item *item, const char *refused_text) {
  int has_minimum = isfinite(item->minimum_decimal);
  int has_maximum = isfinite(item->maximum_decimal);
  fputs("a number", stream);
  if ((has_minimum != 0) && (has_maximum != 0)) {
    fputs(" from ", stream);
    write_decimal(stream, item->minimum_decimal);
    fputs(" to ", stream);
    write_decimal(stream, item->maximum_decimal);
  } else if (has_minimum != 0) {
    fputs(" of at least ", stream);
    write_decimal(stream, item->minimum_decimal);
  } else if (has_maximum != 0) {
    fputs(" of at most ", stream);
    write_decimal(stream, item->maximum_decimal);
  } else {
    // Without a limit there is nothing to add.
  }
  double number = 0;
  if (read_decimal(item, refused_text, &number) == NUMBER_TOO_SMALL) {
    fputs(" that isn't too small for a double", stream);
  }
}

/** {@inheritdoc} */
int console_value_read(const struct console_item *item, const char *text, struct console_value *value) {
  value->item = item;
  value->text = text;
  value->number = 0;
  value->decimal = 0;
  if (item->kind == CONSOLE_ITEM_NUMBER) {
    enum number_result result = read_number(text, &value->number);
    int is_inside = (value->number >= item->minimum_number) && (value->number <= item->maximum_number);
    return ((result != NUMBER_READ) || (is_inside == 0));
  }
  if (item->kind == CONSOLE_ITEM_DECIMAL) {
    enum number_result result = read_decimal(item, text, &value->decimal);
    int is_inside = (value->decimal >= item->minimum_decimal) && (value->decimal <= item->maximum_decimal);
    return ((result != NUMBER_READ) || (is_inside == 0));
  }
  if (item->kind == CONSOLE_ITEM_CHOICE) {
    int is_known = is_choice(item, text);
    return (is_known == 0);
  }
  return (text[0] == '\0');
}

/** {@inheritdoc} */
void console_value_describe(FILE *stream, const struct console_item *item, const char *refused_text) {
  if (item->kind == CONSOLE_ITEM_NUMBER) {
    describe_number(stream, item, refused_text);
    return;
  }
  if (item->kind == CONSOLE_ITEM_DECIMAL) {
    describe_decimal(stream, item, refused_text);
    return;
  }
  if (item->kind == CONSOLE_ITEM_TEXT) {
    fputs("a text that isn't empty", stream);
    return;
  }
  fputs("one of ", stream);
  for (size_t i = 0; i < item->choice_count; i++) {
    const char *separator = (i > 0) ? ", " : "";
    size_t length = strlen(item->choices[i]);
    fputs(separator, stream);
    console_write_text(stream, item->choices[i], length);
  }
}
