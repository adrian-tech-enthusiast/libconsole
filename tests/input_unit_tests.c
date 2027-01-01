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
 * @file input_unit_tests.c
 * @brief Test how a command asks for its values.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "input_unit_tests.h"
#include "sample_program.h"

/**
 * The functions that these tests check.
 */
#define SUBJECT "console_input_text() and the others"

/**
 * Ten letters of two bytes each.
 */
#define TEN_LETTERS "\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9"

/**
 * As many of them as an error shows of a name: 80 bytes. The rest of a longer name is cut.
 */
#define KEPT_LETTERS TEN_LETTERS TEN_LETTERS TEN_LETTERS TEN_LETTERS

/**
 * Asks a command's values one question.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer was the one for a wrong question, or the question was right;
 *   otherwise false.
 */
typedef bool (*ask_function)(const struct console_input *input);

/**
 * A question that a command asks, and what the run reports.
 */
struct question_case {

  /**
   * What is asked.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Asks it.
   *
   * @var ask_function ask.
   */
  ask_function ask;

  /**
   * The error; empty for a right question.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * What a command of these tests does.
 */
struct question_record {

  /**
   * The question.
   *
   * @var ask_function ask.
   */
  ask_function ask;

  /**
   * 1 when the answer was right; otherwise 0.
   *
   * @var bool is_answer_right.
   */
  bool is_answer_right;

  /**
   * What the command returns.
   *
   * @var enum console_exit_code exit_code.
   */
  enum console_exit_code exit_code;
};

/**
 * Tell whether a decimal number is 0.
 *
 * @param double number
 *   The number.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_zero(double number) {
  return number <= 0 && number >= 0;
}

/**
 * Ask for the text of an option that isn't described.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is NULL; otherwise false.
 */
static bool ask_unknown_text(const struct console_input *input) {
  const char *text = console_input_text(input, "titel");
  return text == NULL;
}

/**
 * Ask whether an option was given that isn't described.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is no; otherwise false.
 */
static bool ask_unknown_given(const struct console_input *input) {
  return !console_input_is_given(input, "With");
}

/**
 * Count an option that isn't described.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is 0; otherwise false.
 */
static bool ask_unknown_count(const struct console_input *input) {
  size_t count = console_input_count(input, "Width");
  return count == 0;
}

/**
 * Ask for one value of an option that isn't described.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is 0; otherwise false.
 */
static bool ask_unknown_number_at(const struct console_input *input) {
  uint64_t number = console_input_number_at(input, "widths", 0);
  return number == 0;
}

/**
 * Ask for a value without a name.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is NULL; otherwise false.
 */
static bool ask_without_name(const struct console_input *input) {
  const char *text = console_input_text(input, NULL);
  return text == NULL;
}

/**
 * Ask for a whole number as a text.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is NULL; otherwise false.
 */
static bool ask_number_as_text(const struct console_input *input) {
  const char *text = console_input_text(input, "width");
  return text == NULL;
}

/**
 * Ask for a decimal number as a whole one.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is 0; otherwise false.
 */
static bool ask_decimal_as_number(const struct console_input *input) {
  uint64_t number = console_input_number(input, "scale");
  return number == 0;
}

/**
 * Ask for a name that is too long for an error.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is NULL; otherwise false.
 */
static bool ask_long_name(const struct console_input *input) {
  const char *text = console_input_text(input, KEPT_LETTERS TEN_LETTERS);
  return text == NULL;
}

/**
 * Ask for a whole number as a decimal one.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is 0; otherwise false.
 */
static bool ask_number_as_decimal(const struct console_input *input) {
  double number = console_input_decimal_at(input, "width", 0);
  return is_zero(number);
}

/**
 * Ask for a flag as a text.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when the answer is NULL; otherwise false.
 */
static bool ask_flag_as_text(const struct console_input *input) {
  const char *text = console_input_text_at(input, "force", 0);
  return text == NULL;
}

/**
 * Ask for the default of each kind, and for its first value.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when each answer is right; otherwise false.
 */
static bool ask_defaults(const struct console_input *input) {
  const char *title = console_input_text(input, "title");
  const char *format = console_input_text(input, "format");
  const char *order = console_input_text(input, "order");
  uint64_t height = console_input_number(input, "height");
  double shift = console_input_decimal(input, "shift");
  bool are_texts_right = strcmp(title, "sea") == 0 && strcmp(format, "png") == 0 && strcmp(order, "size") == 0;
  bool are_numbers_right = height == 4 && shift <= -0.25 && shift >= -0.25;

  // A default isn't given, so it has no place in the list of values.
  size_t count = console_input_count(input, "height");
  uint64_t first_height = console_input_number_at(input, "height", 0);
  double first_shift = console_input_decimal_at(input, "shift", 0);
  const char *first_title = console_input_text_at(input, "title", 0);
  bool is_list_empty = count == 0 && first_height == 0 && first_title == NULL;
  bool are_defaults_right = are_texts_right && are_numbers_right;
  return are_defaults_right && is_list_empty && is_zero(first_shift);
}

/**
 * Ask of each kind whether it was given.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when each one was; otherwise false.
 */
static bool ask_given(const struct console_input *input) {
  static const char *const names[] = {"width", "scale", "force", "photo"};
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    if (!console_input_is_given(input, names[i])) {
      printf("'%s' was given, and the answer is no.\n", names[i]);
      return false;
    }
  }
  return true;
}

/**
 * Ask of each kind whether it was given when it wasn't, without a default and with one.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when none was; otherwise false.
 */
static bool ask_not_given(const struct console_input *input) {
  static const char *const names[] = {"depth", "speed", "word", "fast", "height", "shift", "title", "format", "order"};
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    if (console_input_is_given(input, names[i])) {
      printf("'%s' wasn't given, and the answer is yes.\n", names[i]);
      return false;
    }
  }
  return true;
}

/**
 * Ask for what isn't given and has no default.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when each answer is 0 or NULL; otherwise false.
 */
static bool ask_missing(const struct console_input *input) {
  const char *text = console_input_text(input, "word");
  uint64_t number = console_input_number(input, "depth");
  double decimal = console_input_decimal(input, "speed");
  size_t count = console_input_count(input, "fast");
  bool is_nothing_there = text == NULL && count == 0;
  return is_nothing_there && number == 0 && is_zero(decimal);
}

/**
 * Ask for a place far after the last value.
 *
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when each answer is 0 or NULL; otherwise false.
 */
static bool ask_far_away(const struct console_input *input) {
  uint64_t number = console_input_number_at(input, "width", SIZE_MAX);
  double decimal = console_input_decimal_at(input, "scale", SIZE_MAX);
  const char *text = console_input_text_at(input, "photo", SIZE_MAX);
  bool is_decimal_zero = is_zero(decimal);
  return number == 0 && is_decimal_zero && text == NULL;
}

/**
 * Ask with NULL in place of the values.
 *
 * @param const struct console_input *input
 *   The values, which aren't used.
 *
 * @return bool
 *   true when each answer is 0 or NULL; otherwise false.
 */
static bool ask_null(const struct console_input *input) {
  (void)input;
  size_t count = console_input_count(NULL, "width");
  const char *text = console_input_text(NULL, "photo");
  const char *first_text = console_input_text_at(NULL, "photo", 0);
  uint64_t number = console_input_number(NULL, "width");
  uint64_t first_number = console_input_number_at(NULL, "width", 0);
  double decimal = console_input_decimal(NULL, "scale");
  double first_decimal = console_input_decimal_at(NULL, "scale", 0);
  bool are_texts_missing = text == NULL && first_text == NULL;
  bool is_nothing_given = !console_input_is_given(NULL, "width") && count == 0;
  bool are_numbers_zero = is_nothing_given && number == 0 && first_number == 0;
  bool are_decimals_zero = is_zero(decimal) && is_zero(first_decimal);
  return are_texts_missing && are_numbers_zero && are_decimals_zero;
}

/**
 * The questions.
 */
static const struct question_case question_cases[] = {
  {"the text of an unknown name", ask_unknown_text, "the command 'show': it asked for 'titel', which isn't described."},
  {"whether an unknown name was given", ask_unknown_given, "the command 'show': it asked for 'With', which isn't described."},
  {"the count of an unknown name", ask_unknown_count, "the command 'show': it asked for 'Width', which isn't described."},
  {"a number of an unknown name", ask_unknown_number_at, "the command 'show': it asked for 'widths', which isn't described."},
  {"a name that is cut behind a whole letter", ask_long_name, "the command 'show': it asked for '" KEPT_LETTERS "...', which isn't described."},
  {"a value without a name", ask_without_name, "the command 'show': it asked for a value without a name."},
  {"a whole number as a text", ask_number_as_text, "the command 'show': it asked for 'width' as another kind of value."},
  {"a decimal number as a whole one", ask_decimal_as_number, "the command 'show': it asked for 'scale' as another kind of value."},
  {"a whole number as a decimal one", ask_number_as_decimal, "the command 'show': it asked for 'width' as another kind of value."},
  {"a flag as a text", ask_flag_as_text, "the command 'show': it asked for 'force' as another kind of value."},
  {"defaults", ask_defaults, ""},
  {"whether each kind was given", ask_given, ""},
  {"whether each kind was given when it wasn't", ask_not_given, ""},
  {"what isn't given and has no default", ask_missing, ""},
  {"a place after the last value", ask_far_away, ""},
  {"NULL in place of the values", ask_null, ""},
};

/**
 * Ask the question of a record.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   The struct question_record.
 *
 * @return enum console_exit_code
 *   What the record says.
 */
static enum console_exit_code run_question(struct console *console, const struct console_input *input, void *context) {
  struct question_record *record = context;
  (void)console;
  record->is_answer_right = record->ask(input);
  return record->exit_code;
}

/**
 * Describe what the command line gives: numbers, a flag and an argument.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_given_items(struct console_command *show) {
  console_add_number_option(show, &(struct console_option){.name = "width", .value_name = "n", .description = "a number", .use = CONSOLE_REPEATED}, 0, 9);
  console_add_decimal_option(show, &(struct console_option){.name = "scale", .value_name = "x", .description = "a number", .use = CONSOLE_REPEATED}, 0, 9);
  console_add_flag(show, &(struct console_option){.name = "force", .description = "a flag"});
  console_add_argument(show, &(struct console_argument){.name = "photo", .description = "a text", .use = CONSOLE_REQUIRED});
}

/**
 * Describe an option or argument of each kind that has a default.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_defaults(struct console_command *show) {
  const char *const words[] = {"jpeg", "png"};
  const char *const orders[] = {"name", "size"};
  console_add_number_option(show, &(struct console_option){.name = "height", .value_name = "n", .description = "a number", .default_value = "4"}, 0, 9);
  console_add_decimal_option(show, &(struct console_option){.name = "shift", .value_name = "x", .description = "a number", .default_value = "-0.25"}, -1, 1);
  console_add_text_option(show, &(struct console_option){.name = "title", .value_name = "text", .description = "a text", .default_value = "sea"});
  console_add_choice_option(show, &(struct console_option){.name = "format", .value_name = "name", .description = "a word", .default_value = "png"}, words, 2);
  console_add_choice_argument(show, &(struct console_argument){.name = "order", .description = "a word", .default_value = "size"}, orders, 2);
}

/**
 * Describe an option of each kind that is never given and has no default.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_missing_items(struct console_command *show) {
  console_add_number_option(show, &(struct console_option){.name = "depth", .value_name = "n", .description = "a number"}, 0, 9);
  console_add_decimal_option(show, &(struct console_option){.name = "speed", .value_name = "x", .description = "a number"}, 0, 9);
  console_add_text_option(show, &(struct console_option){.name = "word", .value_name = "text", .description = "a text"});
  console_add_flag(show, &(struct console_option){.name = "fast", .description = "a flag"});
}

/**
 * Create a program whose command asks a question.
 *
 * @param struct question_record *record
 *   The question, and what comes of it.
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_question_program(struct question_record *record) {
  struct console *console = create_photos_console();
  struct console_command *show = console_add_command(console, "show", "asks a question", run_question, record);
  describe_given_items(show);
  describe_defaults(show);
  describe_missing_items(show);
  return console;
}

/**
 * Check a question. After a wrong one the run fails, whatever the command returns, and the
 * next run of the same console is right again.
 *
 * @param struct capture *capture
 *   The capture of the program.
 * @param struct question_record *record
 *   What the program's command does. It says what the command returns.
 * @param const struct question_case *question
 *   The question.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_question(struct capture *capture, struct question_record *record, const struct question_case *question) {
  const char *const arguments[] = {"show", "--width", "7", "--scale", "7", "--force", "a", NULL};
  struct expected_run expected = {.exit_code = record->exit_code, .error = question->error};
  if (question->error[0] != '\0') {
    expected.exit_code = CONSOLE_FAILURE;
  }

  // The usage line helps the user, and a wrong question is the program's mistake.
  if (expected.exit_code == CONSOLE_INVALID) {
    expected.usage = "photos show [options] <photo> [<order>]";
  }
  record->ask = question->ask;
  record->is_answer_right = false;
  bool is_run_right = run_and_compare(capture, arguments, &expected);
  const char *ending = (record->exit_code == CONSOLE_INVALID) ? ", in a command that refuses its values" : "";
  char name[128];
  (void)snprintf(name, sizeof(name), "%s%s", question->name, ending); // Every name fits.
  return unit_test_report(SUBJECT, name, is_run_right && record->is_answer_right);
}

/** {@inheritdoc} */
size_t run_input_unit_tests(void) {
  struct question_record record = {.ask = ask_null};
  struct capture capture;
  struct console *console = create_question_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(question_cases) / sizeof(question_cases[0]); i++) {
    record.exit_code = CONSOLE_SUCCESS;
    failures += check_question(&capture, &record, &question_cases[i]);
    record.exit_code = CONSOLE_INVALID;
    failures += check_question(&capture, &record, &question_cases[i]);
  }
  end_capture(&capture);
  return failures;
}
