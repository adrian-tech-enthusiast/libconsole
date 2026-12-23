#include <float.h>
#include <inttypes.h>
#include <math.h>
#include <string.h>
#include <strutils.h>
#include "output.h"
#include "value.h"

_Static_assert(SIZE_MAX == UINT64_MAX, "libconsole needs a size_t of 64 bits: st_parse_size() reads a whole number into one");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libconsole needs the usual double of 64 bits (IEEE 754): DECIMAL_SIZE has room for its exponents, and LARGEST_WHOLE_DOUBLE is 2 to the power of 53");
_Static_assert(DBL_DECIMAL_DIG == 17, "libconsole needs a double of 17 digits: MAX_PRECISION says how many tell two of them apart");

/**
 * The digits of a number.
 */
#define DIGITS "0123456789"

/**
 * The digits that tell any two doubles apart: DBL_DECIMAL_DIG of <float.h>.
 */
#define MAX_PRECISION 17

/**
 * Below this, a double can hold every whole number: 2 to the power of 53.
 */
#define LARGEST_WHOLE_DOUBLE 9007199254740992.0

/**
 * The room for a decimal number of 17 digits, with its minus, its decimal sign and
 * its exponent. In some languages the sign has more than one byte.
 */
#define DECIMAL_SIZE 32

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
  NUMBER_TOO_LARGE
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
 * Read a decimal number.
 *
 * st_parse_double() also takes a plus sign and ".5", so the first character is
 * checked here.
 *
 * @param const char *text
 *   The text.
 * @param int may_be_negative
 *   1 when a minus sign may stand before the first digit; otherwise 0.
 * @param double *number
 *   Receives the number, when it is one.
 *
 * @return int
 *   0 on success; 1 when the text isn't a finite number.
 */
static int read_decimal(const char *text, int may_be_negative, double *number) {
  size_t sign_length = ((text[0] == '-') && (may_be_negative != 0)) ? 1 : 0;
  size_t digit_count = strspn(text + sign_length, DIGITS);
  if (digit_count == 0) {
    return 1;
  }
  return st_parse_double(text, number);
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
 * Put a point in place of the decimal sign of the program's language, so that the
 * user can type what the message shows.
 *
 * @param char *text
 *   A number as snprintf() writes it with "%g". It has its zero byte at the end.
 */
static void use_point(char *text) {
  size_t sign_start = strspn(text, "-" DIGITS);
  // The sign has one byte or more. A number can also go on with its exponent.
  size_t sign_length = strcspn(text + sign_start, DIGITS "e");
  if (sign_length == 0) {
    return;
  }
  char *rest = text + sign_start + sign_length;
  size_t rest_size = strlen(rest) + 1;
  text[sign_start] = '.';
  memmove(text + sign_start + 1, rest, rest_size);
}

/**
 * Make the text of a decimal number, with a point as its decimal sign.
 *
 * @param char *text
 *   Receives the text; DECIMAL_SIZE bytes fit.
 * @param double number
 *   The number, which is finite.
 * @param int precision
 *   The number of digits, at most MAX_PRECISION.
 *
 * @return int
 *   1 when the text reads back as the same number; otherwise 0.
 */
static int make_decimal(char *text, double number, int precision) {
  // At most 27 bytes, with the longest decimal sign: that always fits.
  (void)snprintf(text, DECIMAL_SIZE, "%.*g", precision, number);
  use_point(text);
  double read_back = 0;
  int status = st_parse_double(text, &read_back);
  return (status == 0) && (read_back == number);
}

/**
 * Write a decimal number with the fewest digits that read back as the same one.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param double number
 *   The number, which is finite.
 */
static void write_decimal(FILE *stream, double number) {
  // With the fewest digits, 20000 would be 2e+04.
  int is_exact = (number > -LARGEST_WHOLE_DOUBLE) && (number < LARGEST_WHOLE_DOUBLE);
  if ((is_exact != 0) && ((double)(int64_t)number == number)) {
    fprintf(stream, "%" PRId64, (int64_t)number);
    return;
  }
  char text[DECIMAL_SIZE];
  for (int precision = 1; precision < MAX_PRECISION; precision++) {
    int is_same = make_decimal(text, number, precision);
    if (is_same != 0) {
      fputs(text, stream);
      return;
    }
  }
  // This many digits always read back as the same number.
  (void)make_decimal(text, number, MAX_PRECISION);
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
 *   The value that was refused.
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
 */
static void describe_decimal(FILE *stream, const struct console_item *item) {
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
    int may_be_negative = (item->minimum_decimal < 0);
    int status = read_decimal(text, may_be_negative, &value->decimal);
    int is_inside = (value->decimal >= item->minimum_decimal) && (value->decimal <= item->maximum_decimal);
    return ((status != 0) || (is_inside == 0));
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
    describe_decimal(stream, item);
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
