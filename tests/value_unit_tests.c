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
 * @file value_unit_tests.c
 * @brief Test which texts are a number, and what an option says about the others.
 */

#include <float.h>
#include <stdint.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <test.h>
#include <test_surroundings.h>
#include "capture.h"
#include "sample_program.h"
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
   * @var size_t minimum.
   */
  size_t minimum;

  /**
   * The largest number the option takes.
   *
   * @var size_t maximum.
   */
  size_t maximum;

  /**
   * What the user writes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number the command gets; 0 when none runs.
   *
   * @var size_t number.
   */
  size_t number;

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
   * @var size_t run_count.
   */
  size_t run_count;

  /**
   * The whole number, as the last value of the option.
   *
   * @var size_t number.
   */
  size_t number;

  /**
   * The same number, as the first value of the option.
   *
   * @var size_t first_number.
   */
  size_t first_number;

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
  {2, SIZE_MAX, "1", 0, "a whole number of at least 2"},
  {2, SIZE_MAX, "18446744073709551615", SIZE_MAX, ""},
  {2, SIZE_MAX, "18446744073709551616", 0, "a whole number from 2 to 18446744073709551615"},
  {2, SIZE_MAX, "99999999999999999999999", 0, "a whole number from 2 to 18446744073709551615"},
  {0, SIZE_MAX, "0", 0, ""},
  {0, SIZE_MAX, "18446744073709551615", SIZE_MAX, ""},
  {0, SIZE_MAX, "18446744073709551616", 0, "a whole number of at most 18446744073709551615"},
  {0, SIZE_MAX, "184467440737095516150", 0, "a whole number of at most 18446744073709551615"},
  {0, SIZE_MAX, "x", 0, "a whole number"},
  {0, SIZE_MAX, "", 0, "a whole number"},
  {0, SIZE_MAX - 1, "18446744073709551615", 0, "a whole number of at most 18446744073709551614"},
  {SIZE_MAX, SIZE_MAX, "18446744073709551614", 0, "a whole number of at least 18446744073709551615"},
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
  {0, HUGE_VAL, "1e400", 0, "a number of at least 0 that a double can hold"},
  {0, 1, "1e999", 0, "a number from 0 to 1 that a double can hold"},
  {0, HUGE_VAL, "17.5E+0400", 0, "a number of at least 0 that a double can hold"},
  {0, HUGE_VAL, "1.e400", 0, "a number of at least 0 that a double can hold"},
  {0, HUGE_VAL, "1e400x", 0, "a number of at least 0"},
  {0, HUGE_VAL, "1e400.5", 0, "a number of at least 0"},
  {0, HUGE_VAL, "-1e400", 0, "a number of at least 0"},
  {0, HUGE_VAL, "1.", 1, ""},
  {0, HUGE_VAL, "1.7976931348623157e308", DBL_MAX, ""},
  {0, HUGE_VAL, "1e-400", 0, "a number of at least 0 that a double can hold"},
  {0, 1, "1e-400", 0, "a number from 0 to 1 that a double can hold"},
  {0, 1, "9e-400", 0, "a number from 0 to 1 that a double can hold"},
  {0, 1, "0.012E-330", 0, "a number from 0 to 1 that a double can hold"},
  {-HUGE_VAL, 1, "-1e-400", 0, "a number of at most 1 that a double can hold"},
  {-HUGE_VAL, HUGE_VAL, "-10.0e-400", 0, "a number that a double can hold"},
  {0, 1, "2e-324", 0, "a number from 0 to 1 that a double can hold"},
  {0, 1, "3e-324", DBL_TRUE_MIN, ""},
  {0, 1, "5e-324", DBL_TRUE_MIN, ""},
  {-1, 1, "-5e-324", -DBL_TRUE_MIN, ""},
  {0, 1, "2.2250738585072014e-308", DBL_MIN, ""},
  {0, 1, "000.000", 0, ""},
  {0, 1, "0e5", 0, ""},
  {0, 1, "0.0E-400", 0, ""},
  {-1, 1, "-0", 0, ""},
  {0.1, HUGE_VAL, "0.1", 0.1, ""},
  {0.1, HUGE_VAL, "0.09", 0, "a number of at least 0.1"},
  {-HUGE_VAL, 100, "101", 0, "a number of at most 100"},
  {-HUGE_VAL, 100, "-1e308", -1e308, ""},
  {-HUGE_VAL, HUGE_VAL, "-1e400", 0, "a number that a double can hold"},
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
 * A language that a program can be set to.
 */
struct language_case {

  /**
   * Its name, as setlocale() takes it.
   *
   * @var const char *language.
   */
  const char *language;

  /**
   * How it writes 0.5.
   *
   * @var const char *half.
   */
  const char *half;
};

/**
 * The languages. The second writes another decimal sign than a point, and the third one of two
 * bytes. The user still writes and reads a point.
 */
static const struct language_case language_cases[] = {
  {"C", "0.5"},
  {"es_ES.utf8", "0,5"},
  {"ps_AF.utf8", "0\xD9\xAB" "5"},
};

/**
 * The option of a command that reads a whole number.
 */
static const struct console_option number_option = {
  .name = "value",
  .value_name = "n",
  .description = "a number",
  .use = CONSOLE_REQUIRED,
};

/**
 * The option of a command that reads a decimal number.
 */
static const struct console_option decimal_option = {
  .name = "value",
  .value_name = "x",
  .description = "a number",
  .use = CONSOLE_REQUIRED,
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
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code see_number(struct console *console, const struct console_input *input, void *context) {
  struct seen_number *seen = context;
  (void)console;
  seen->run_count++;
  seen->number = console_input_number(input, &number_option);
  seen->first_number = console_input_number_at(input, &number_option, 0);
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
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code see_decimal(struct console *console, const struct console_input *input, void *context) {
  struct seen_number *seen = context;
  (void)console;
  seen->run_count++;
  seen->decimal = console_input_decimal(input, &decimal_option);
  return CONSOLE_SUCCESS;
}

/**
 * Run a command with one value, written after an equals sign, so that a hyphen
 * can start it.
 *
 * @param struct capture *capture
 *   The capture of a console whose command "read" has the option "value".
 * @param const char *text
 *   The value.
 * @param const char *need
 *   What the option needs, when it refuses the value; otherwise empty.
 * @param const char *usage
 *   The usage line that follows when the value is refused.
 *
 * @return bool
 *   true when the value was taken or refused as expected; otherwise false.
 */
static bool run_value(struct capture *capture, const char *text, const char *need, const char *usage) {
  char option[64];
  (void)snprintf(option, sizeof(option), "--value=%s", text); // Every text of the tables fits.
  const char *const arguments[] = {"read", option, NULL};
  struct expected_run expected = {.exit_code = CONSOLE_SUCCESS};
  if (need[0] == '\0') {
    return run_and_compare(capture, arguments, &expected);
  }
  char error[192];
  (void)snprintf(error, sizeof(error), "--value needs %s, not '%s'.", need, text); // A cut text isn't what comes out.
  expected = (struct expected_run){.exit_code = CONSOLE_INVALID, .error = error, .usage = usage};
  return run_and_compare(capture, arguments, &expected);
}

/**
 * Check a whole number.
 *
 * @param const struct number_case *line
 *   The number.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_number(const struct number_case *line) {
  struct seen_number seen = {0};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *command = console_add_command(console, "read", "reads a number", see_number, &seen);
  console_add_number_option(command, &number_option, line->minimum, line->maximum);
  bool is_ended_right = run_value(&capture, line->text, line->need, "photos read --value <n> [options]");
  end_capture(&capture);
  size_t expected_run_count = (line->need[0] == '\0') ? 1 : 0;
  bool is_number_right = seen.number == line->number && seen.first_number == line->number;
  bool is_seen_right = seen.run_count == expected_run_count && is_number_right;
  char name[128];
  (void)snprintf(name, sizeof(name), "'%s' from %zu to %zu", line->text, line->minimum, line->maximum); // Every text fits.
  return unit_test_report(SUBJECT, name, is_ended_right && is_seen_right);
}

/**
 * Check a decimal number: the command gets the same one to the last digit, because nothing
 * is rounded on the way.
 *
 * @param const struct decimal_case *line
 *   The number.
 * @param const char *language
 *   The language that the program is set to.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_decimal(const struct decimal_case *line, const char *language) {
  struct seen_number seen = {0};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *command = console_add_command(console, "read", "reads a number", see_decimal, &seen);
  console_add_decimal_option(command, &decimal_option, line->minimum, line->maximum);
  bool is_ended_right = run_value(&capture, line->text, line->need, "photos read --value <x> [options]");
  end_capture(&capture);
  size_t expected_run_count = (line->need[0] == '\0') ? 1 : 0;
  bool is_seen_right = seen.run_count == expected_run_count && seen.decimal <= line->number && seen.decimal >= line->number;
  char name[128];
  (void)snprintf(name, sizeof(name), "'%s' from %g to %g, in %s", line->text, line->minimum, line->maximum, language); // Every text fits.
  return unit_test_report(SUBJECT, name, is_ended_right && is_seen_right);
}

/**
 * Check every decimal number.
 *
 * @param void *context
 *   The language that the program is set to, a struct language_case.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_decimals(void *context) {
  const struct language_case *line = context;
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(decimal_cases) / sizeof(decimal_cases[0]); i++) {
    failures += check_decimal(&decimal_cases[i], line->language);
  }
  return failures;
}

/** {@inheritdoc} */
size_t run_value_unit_tests(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(number_cases) / sizeof(number_cases[0]); i++) {
    failures += check_number(&number_cases[i]);
  }
  for (size_t i = 0; i < sizeof(language_cases) / sizeof(language_cases[0]); i++) {
    struct language_case line = language_cases[i];
    failures += unit_test_in_language(line.language, line.half, check_decimals, &line);
  }
  return failures;
}
