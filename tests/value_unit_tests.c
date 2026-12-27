/**
 * @file value_unit_tests.c
 * @brief Test which texts are a number, and what an option says about the others.
 */

#include <float.h>
#include <inttypes.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "value_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run() with a number"

/**
 * A whole number: its limits, a text, and what comes of it.
 */
struct number_case {

  /**
   * The smallest number the option takes.
   *
   * @var uint64_t minimum.
   */
  uint64_t minimum;

  /**
   * The largest number the option takes.
   *
   * @var uint64_t maximum.
   */
  uint64_t maximum;

  /**
   * What the user writes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number the command gets; 0 when none runs.
   *
   * @var uint64_t number.
   */
  uint64_t number;

  /**
   * What the option needs, when it refuses the text; empty when it doesn't.
   *
   * @var const char *need.
   */
  const char *need;
};

/**
 * A decimal number: its limits, a text, and what comes of it.
 */
struct decimal_case {

  /**
   * The smallest number the option takes.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The largest number the option takes.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * What the user writes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number the command gets; 0 when none runs.
   *
   * @var double number.
   */
  double number;

  /**
   * What the option needs, when it refuses the text; empty when it doesn't.
   *
   * @var const char *need.
   */
  const char *need;
};

/**
 * What the command of these tests got.
 */
struct seen_number {

  /**
   * How many times it ran.
   *
   * @var int run_count.
   */
  int run_count;

  /**
   * The whole number.
   *
   * @var uint64_t number.
   */
  uint64_t number;

  /**
   * The decimal number.
   *
   * @var double decimal.
   */
  double decimal;
};

/**
 * The whole numbers.
 */
static const struct number_case number_cases[] = {
  {1, 20, "1", 1, ""},
  {1, 20, "20", 20, ""},
  {1, 20, "0", 0, "a whole number from 1 to 20"},
  {1, 20, "21", 0, "a whole number from 1 to 20"},
  {1, 20, "007", 7, ""},
  {1, 20, "00000000000000000000000000000007", 7, ""},
  {1, 20, "-1", 0, "a whole number from 1 to 20"},
  {1, 20, "+1", 0, "a whole number from 1 to 20"},
  {1, 20, " 1", 0, "a whole number from 1 to 20"},
  {1, 20, "1 ", 0, "a whole number from 1 to 20"},
  {1, 20, "1.0", 0, "a whole number from 1 to 20"},
  {1, 20, "1e1", 0, "a whole number from 1 to 20"},
  {1, 20, "0x2", 0, "a whole number from 1 to 20"},
  {1, 20, "five", 0, "a whole number from 1 to 20"},
  {1, 20, "", 0, "a whole number from 1 to 20"},
  {5, 5, "5", 5, ""},
  {5, 5, "4", 0, "a whole number from 5 to 5"},
  {0, 9, "0", 0, ""},
  {0, 9, "10", 0, "a whole number of at most 9"},
  {0, 9, "", 0, "a whole number of at most 9"},
  {0, 0, "1", 0, "a whole number of at most 0"},
  {2, UINT64_MAX, "1", 0, "a whole number of at least 2"},
  {2, UINT64_MAX, "18446744073709551615", UINT64_MAX, ""},
  {2, UINT64_MAX, "18446744073709551616", 0, "a whole number from 2 to 18446744073709551615"},
  {2, UINT64_MAX, "99999999999999999999999", 0, "a whole number from 2 to 18446744073709551615"},
  {0, UINT64_MAX, "0", 0, ""},
  {0, UINT64_MAX, "18446744073709551615", UINT64_MAX, ""},
  {0, UINT64_MAX, "18446744073709551616", 0, "a whole number of at most 18446744073709551615"},
  {0, UINT64_MAX, "184467440737095516150", 0, "a whole number of at most 18446744073709551615"},
  {0, UINT64_MAX, "x", 0, "a whole number"},
  {0, UINT64_MAX, "", 0, "a whole number"},
  {UINT64_MAX, UINT64_MAX, "18446744073709551614", 0, "a whole number of at least 18446744073709551615"},
};

/**
 * The decimal numbers. The last ones show that a refusal gives a limit with the
 * fewest digits that read back as the same number.
 */
static const struct decimal_case decimal_cases[] = {
  {0, 1, "0", 0, ""},
  {0, 1, "1", 1, ""},
  {0, 1, "1.0000000000000002", 0, "a number from 0 to 1"},
  {0, 1, "0.5", 0.5, ""},
  {0, 1, "00.50", 0.5, ""},
  {0, 1, "5e-1", 0.5, ""},
  {0, 1, "5E-1", 0.5, ""},
  {0, 1, "0.05e+1", 0.5, ""},
  {0, 1, "0.", 0, ""},
  {0, 1, ".5", 0, "a number from 0 to 1"},
  {0, 1, "-0", 0, "a number from 0 to 1"},
  {0, 1, "+0.5", 0, "a number from 0 to 1"},
  {0, 1, " 0.5", 0, "a number from 0 to 1"},
  {0, 1, "0.5 ", 0, "a number from 0 to 1"},
  {0, 1, "0,5", 0, "a number from 0 to 1"},
  {0, 1, "1e", 0, "a number from 0 to 1"},
  {0, 1, "1e-", 0, "a number from 0 to 1"},
  {0, 1, "0.5.5", 0, "a number from 0 to 1"},
  {0, 1, "0x1", 0, "a number from 0 to 1"},
  {0, 1, "inf", 0, "a number from 0 to 1"},
  {0, 1, "nan", 0, "a number from 0 to 1"},
  {0, 1, "", 0, "a number from 0 to 1"},
  {0, 1, "-", 0, "a number from 0 to 1"},
  {-0.5, 0.5, "-0.5", -0.5, ""},
  {-0.5, 0.5, "-0.6", 0, "a number from -0.5 to 0.5"},
  {-0.5, 0.5, "--0.5", 0, "a number from -0.5 to 0.5"},
  {-0.5, 0.5, "-.5", 0, "a number from -0.5 to 0.5"},
  {-0.5, 0.5, "-", 0, "a number from -0.5 to 0.5"},
  {0, HUGE_VAL, "1e308", 1e308, ""},
  {0, HUGE_VAL, "1e400", 0, "a number of at least 0 that isn't too large for a double"},
  {0, 1, "1e999", 0, "a number from 0 to 1 that isn't too large for a double"},
  {0, HUGE_VAL, "17.5E+0400", 0, "a number of at least 0 that isn't too large for a double"},
  {0, HUGE_VAL, "1.e400", 0, "a number of at least 0 that isn't too large for a double"},
  {0, HUGE_VAL, "1e400x", 0, "a number of at least 0"},
  {0, HUGE_VAL, "1e400.5", 0, "a number of at least 0"},
  {0, HUGE_VAL, "-1e400", 0, "a number of at least 0"},
  {0, HUGE_VAL, "1.", 1, ""},
  {0, HUGE_VAL, "1.7976931348623157e308", DBL_MAX, ""},
  {0, HUGE_VAL, "1e-400", 0, "a number of at least 0 that isn't too small for a double"},
  {0, 1, "1e-400", 0, "a number from 0 to 1 that isn't too small for a double"},
  {0, 1, "9e-400", 0, "a number from 0 to 1 that isn't too small for a double"},
  {0, 1, "0.012E-330", 0, "a number from 0 to 1 that isn't too small for a double"},
  {-HUGE_VAL, 1, "-1e-400", 0, "a number of at most 1 that isn't too small for a double"},
  {-HUGE_VAL, HUGE_VAL, "-10.0e-400", 0, "a number that isn't too small for a double"},
  {0, 1, "2e-324", 0, "a number from 0 to 1 that isn't too small for a double"},
  {0, 1, "3e-324", DBL_TRUE_MIN, ""},
  {0, 1, "5e-324", DBL_TRUE_MIN, ""},
  {-1, 1, "-5e-324", -DBL_TRUE_MIN, ""},
  {0, 1, "2.2250738585072014e-308", DBL_MIN, ""},
  {0, 1, "0", 0, ""},
  {0, 1, "000.000", 0, ""},
  {0, 1, "0e5", 0, ""},
  {0, 1, "0.0E-400", 0, ""},
  {-1, 1, "-0", 0, ""},
  {0.1, HUGE_VAL, "0.1", 0.1, ""},
  {0.1, HUGE_VAL, "0.09", 0, "a number of at least 0.1"},
  {-HUGE_VAL, 100, "101", 0, "a number of at most 100"},
  {-HUGE_VAL, 100, "-1e308", -1e308, ""},
  {-HUGE_VAL, HUGE_VAL, "-1e400", 0, "a number that isn't too large for a double"},
  {-HUGE_VAL, HUGE_VAL, "-infinity", 0, "a number"},
  {-HUGE_VAL, HUGE_VAL, "-7", -7, ""},
  {-20000, 20000, "x", 0, "a number from -20000 to 20000"},
  {0.1234567, 1234567.25, "x", 0, "a number from 0.1234567 to 1234567.25"},
  {0.30000000000000004, 1.0 / 3.0 * 3.0 + 1e-15, "x", 0, "a number from 0.30000000000000004 to 1.000000000000001"},
  {0.000001, 0.00001, "x", 0, "a number from 1e-06 to 1e-05"},
  {-9007199254740991.0, 9007199254740991.0, "x", 0, "a number from -9007199254740991 to 9007199254740991"},
  {1e16, 1e300, "x", 0, "a number from 1e+16 to 1e+300"},
  {-1e300, -1e16, "x", 0, "a number from -1e+300 to -1e+16"},
  {DBL_MIN, DBL_MAX, "x", 0, "a number from 2.2250738585072014e-308 to 1.7976931348623157e+308"},
  {-DBL_MAX, DBL_TRUE_MIN, "x", 0, "a number from -1.7976931348623157e+308 to 5e-324"},
};

/**
 * Keep the number that the command gets.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A struct seen_number, whose kind of number the command has.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int see_number(struct console *console, const struct console_input *input, void *context) {
  struct seen_number *seen = context;
  (void)console;
  seen->run_count++;
  seen->number = console_input_number(input, "value");
  return CONSOLE_SUCCESS;
}

/**
 * Keep the decimal number that the command gets.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A struct seen_number.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int see_decimal(struct console *console, const struct console_input *input, void *context) {
  struct seen_number *seen = context;
  (void)console;
  seen->run_count++;
  seen->decimal = console_input_decimal(input, "value");
  return CONSOLE_SUCCESS;
}

/**
 * Run a command with one value, written after an equals sign, so that a hyphen
 * can start it.
 *
 * @param struct capture *capture
 *   The capture.
 * @param struct console *console
 *   The console, whose command "read" has the option "value".
 * @param const char *text
 *   The value.
 * @param const char *need
 *   What the option needs, when it refuses the value; otherwise empty.
 * @param const struct seen_number *seen
 *   What the command got.
 * @param const char *value_usage
 *   The usage line that follows when the value is refused.
 *
 * @return int
 *   1 when the value was taken or refused as expected; otherwise 0.
 */
static int run_value(struct capture *capture, struct console *console, const char *text, const char *need, const struct seen_number *seen, const char *value_usage) {
  char option[64];
  char error[192] = "";
  const char *usage = "";
  snprintf(option, sizeof(option), "--value=%s", text);
  if (need[0] != '\0') {
    snprintf(error, sizeof(error), "--value needs %s, not '%s'.", need, text);
    usage = value_usage;
  }
  const char *const arguments[] = {"read", option, NULL};
  int exit_code = run_captured(capture, console, arguments);
  int is_error_right = has_error_and_usage(capture, error, usage);
  int is_taken = exit_code == CONSOLE_SUCCESS && seen->run_count == 1;
  int is_refused = exit_code == CONSOLE_INVALID && seen->run_count == 0;
  return is_error_right != 0 && ((need[0] == '\0') ? is_taken : is_refused);
}

/**
 * Check the whole numbers.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_numbers(void) {
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  size_t case_count = sizeof(number_cases) / sizeof(number_cases[0]);
  for (size_t i = 0; i < case_count; i++) {
    const struct number_case *line = &number_cases[i];
    struct seen_number seen = {0};
    struct console *console = console_create("photos", "1.2.0");
    struct console_command *command = console_add_command(console, "read", "reads a number", see_number, &seen);
    console_add_number_option(command, &(struct console_option){.name = "value", .value_name = "n", .description = "a number", .use = CONSOLE_REQUIRED}, line->minimum, line->maximum);
    int is_right = run_value(&capture, console, line->text, line->need, &seen, "photos read --value <n> [options]");
    console_destroy(console);
    char name[128];
    snprintf(name, sizeof(name), "'%s' from %" PRIu64 " to %" PRIu64, line->text, line->minimum, line->maximum);
    failures += unit_test_report(SUBJECT, is_right != 0 && seen.number == line->number, name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check the decimal numbers.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_decimals(void) {
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  size_t case_count = sizeof(decimal_cases) / sizeof(decimal_cases[0]);
  for (size_t i = 0; i < case_count; i++) {
    const struct decimal_case *line = &decimal_cases[i];
    struct seen_number seen = {0};
    struct console *console = console_create("photos", "1.2.0");
    struct console_command *command = console_add_command(console, "read", "reads a number", see_decimal, &seen);
    console_add_decimal_option(command, &(struct console_option){.name = "value", .value_name = "x", .description = "a number", .use = CONSOLE_REQUIRED}, line->minimum, line->maximum);
    int is_right = run_value(&capture, console, line->text, line->need, &seen, "photos read --value <x> [options]");
    console_destroy(console);
    char name[128];
    snprintf(name, sizeof(name), "'%s' from %g to %g", line->text, line->minimum, line->maximum);
    // The same number to the last digit: nothing is rounded on the way.
    int is_number_right = seen.decimal <= line->number && seen.decimal >= line->number;
    failures += unit_test_report(SUBJECT, is_right != 0 && is_number_right != 0, name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check the decimal numbers in a program that is set to a language with another
 * decimal sign. The user still writes and reads a point.
 *
 * @param const char *language
 *   The language, as setlocale() takes it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_language(const char *language) {
  printf("In %s:\n", language);
  if (setlocale(LC_ALL, language) == NULL) {
    return unit_test_report(SUBJECT, 0, "the language isn't on this machine");
  }
  int failures = check_decimals();
  (void)setlocale(LC_ALL, "C");
  return failures;
}

/** {@inheritdoc} */
int run_value_unit_tests(void) {
  int failures = check_numbers();
  failures += check_decimals();
  failures += check_language("es_ES.utf8");
  failures += check_language("ps_AF.utf8");
  if (failures > 0) {
    printf("%d checks of the numbers failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
