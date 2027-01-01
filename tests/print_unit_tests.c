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
 * @file print_unit_tests.c
 * @brief Test the results that a command prints.
 */

#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "capture.h"
#include "print_unit_tests.h"
#include "sample_program.h"

/**
 * The functions that these tests check.
 */
#define SUBJECT "console_print()"
#define FORMATTED_SUBJECT "console_print_formatted()"

/**
 * The length of the longest result here.
 */
#define LONG_LENGTH 100000

/**
 * A text that a command prints, and what comes out.
 */
struct print_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What the command says that snprintf() gave, for console_print_formatted().
   * console_print() takes none.
   *
   * @var int length.
   */
  int length;

  /**
   * What stdout gets.
   *
   * @var const char *results.
   */
  const char *results;

  /**
   * What stderr gets when the command "print" does it. When it is empty, the run
   * ends in CONSOLE_SUCCESS; otherwise in CONSOLE_FAILURE.
   *
   * @var const char *errors.
   */
  const char *errors;
};

/**
 * What the command "print" does.
 */
struct print_order {

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * 1 when it calls console_print_formatted(), and 0 when it calls console_print().
   *
   * @var bool is_formatted.
   */
  bool is_formatted;

  /**
   * What it says that snprintf() gave, for console_print_formatted().
   *
   * @var int length.
   */
  int length;

  /**
   * 1 when it prints a good line before the text and one after it; otherwise 0.
   *
   * @var bool has_neighbors.
   */
  bool has_neighbors;

  /**
   * What it returns.
   *
   * @var enum console_exit_code exit_code.
   */
  enum console_exit_code exit_code;
};

/**
 * The texts for console_print().
 */
static const struct print_case plain_cases[] = {
  {.name = "a line", .text = "3 photos.", .results = "3 photos.\n", .errors = ""},
  {.name = "an empty line", .text = "", .results = "\n", .errors = ""},
  {.name = "a % means nothing", .text = "100 % %s %n %% %d", .results = "100 % %s %n %% %d\n", .errors = ""},
  {.name = "every byte is printed as it is", .text = "a\tb\nc\x1B[m caf\xC3\xA9 \xFF", .results = "a\tb\nc\x1B[m caf\xC3\xA9 \xFF\n", .errors = ""},
  {.name = "the text is NULL", .text = NULL, .results = "", .errors = "Error: the command 'print': it printed a result that is NULL.\n"},
};

/**
 * The texts for console_print_formatted().
 */
static const struct print_case formatted_cases[] = {
  {"a whole line", "3 photos.", 9, "3 photos.\n", ""},
  {"an empty line from snprintf()", "", 0, "\n", ""},
  {"a % in the text means nothing", "100 % %s %n %% %d", 17, "100 % %s %n %% %d\n", ""},
  {"every byte is printed as snprintf() wrote it", "a\tb\nc\x1B[m caf\xC3\xA9 \xFF", 16, "a\tb\nc\x1B[m caf\xC3\xA9 \xFF\n", ""},
  {"a text that is one byte longer than the program says", "3 photos.", 8, "", "Error: the command 'print': it printed a result that is longer than the given length.\n"},
  {"a value in place of the length", "%d photos.", 3, "", "Error: the command 'print': it printed a result that is longer than the given length.\n"},
  {"one byte is missing", "3 photos.", 10, "", "Error: the command 'print': it printed a result that was cut off.\n"},
  {"nothing is left of the text", "", 1, "", "Error: the command 'print': it printed a result that was cut off.\n"},
  {"snprintf() failed", "3 photos.", -1, "", "Error: the command 'print': it printed a result that couldn't be written as a text.\n"},
  {"the smallest number", "", INT_MIN, "", "Error: the command 'print': it printed a result that couldn't be written as a text.\n"},
  {"a formatted text is NULL", NULL, 0, "", "Error: the command 'print': it printed a result that is NULL.\n"},
  {"a formatted text is NULL, with a length", NULL, 5, "", "Error: the command 'print': it printed a result that is NULL.\n"},
};

/**
 * The command line of every run.
 */
static const char *const print_arguments[] = {"print", NULL};

/**
 * Print the text of an order, as the command "print".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A struct print_order.
 *
 * @return enum console_exit_code
 *   What the order says.
 */
static enum console_exit_code run_print(struct console *console, const struct console_input *input, void *context) {
  const struct print_order *order = context;
  (void)input;
  if (order->has_neighbors) {
    console_print(console, "first");
  }
  if (order->is_formatted) {
    console_print_formatted(console, order->text, order->length);
  } else {
    console_print(console, order->text);
  }
  if (order->has_neighbors) {
    console_print(console, "last");
  }
  return order->exit_code;
}

/**
 * Create a program with the command "print".
 *
 * @param struct print_order *order
 *   What the command does.
 *
 * @return struct console*
 *   The program, which console_destroy() frees.
 */
static struct console* create_program(struct print_order *order) {
  struct console *console = create_photos_console();

  // The run reports a command that can't be added.
  (void)console_add_command(console, "print", "prints a line", run_print, order);
  return console;
}

/**
 * Print a text, alone and between two good lines.
 *
 * @param struct capture *capture
 *   The capture of the program.
 * @param struct print_order *order
 *   What the program's command does. It says which function prints the text.
 * @param const struct print_case *line
 *   The text.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_text(struct capture *capture, struct print_order *order, const struct print_case *line) {
  struct expected_run expected = {.results = line->results, .errors = line->errors};
  expected.exit_code = (line->errors[0] == '\0') ? CONSOLE_SUCCESS : CONSOLE_FAILURE;
  order->text = line->text;
  order->length = line->length;
  order->has_neighbors = false;
  size_t failures = check_run(capture, print_arguments, &expected, line->name);

  char results[128];
  (void)snprintf(results, sizeof(results), "first\n%slast\n", line->results); // A cut text isn't what comes out.
  expected.results = results;
  order->has_neighbors = true;
  char name[96];
  (void)snprintf(name, sizeof(name), "%s, between two good lines", line->name); // Every name fits.
  failures += check_run(capture, print_arguments, &expected, name);
  return failures;
}

/**
 * Print each text of both tables, with the function that it is for.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_texts(void) {
  struct print_order order = {.is_formatted = false, .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(plain_cases) / sizeof(plain_cases[0]); i++) {
    failures += check_text(&capture, &order, &plain_cases[i]);
  }
  order.is_formatted = true;
  for (size_t i = 0; i < sizeof(formatted_cases) / sizeof(formatted_cases[0]); i++) {
    failures += check_text(&capture, &order, &formatted_cases[i]);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Print to a console that is missing.
 *
 * @param void *context
 *   Not used.
 */
static void print_to_nothing(void *context) {
  (void)context;
  console_print(NULL, "3 photos.");
  console_print(NULL, NULL);
}

/**
 * Print a formatted text to a console that is missing.
 *
 * @param void *context
 *   Not used.
 */
static void print_formatted_to_nothing(void *context) {
  (void)context;
  console_print_formatted(NULL, "3 photos.", 9);
  console_print_formatted(NULL, "3 photos.", -1);
}

/**
 * Print while no command runs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_outside_command(void) {
  size_t failures = unit_test_error_text(SUBJECT ": the console is NULL", "", print_to_nothing, NULL);
  failures += unit_test_error_text(FORMATTED_SUBJECT ": the console is NULL for a formatted text", "", print_formatted_to_nothing, NULL);

  struct print_order order = {.text = "3 photos.", .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  console_print_formatted(console, "before", 6);
  console_print(console, NULL);
  const struct expected_run expected = {.results = "before\n3 photos.\n", .error = "the program printed a result that is NULL."};
  failures += check_run(&capture, print_arguments, &expected, "before a run: a mistake there doesn't belong to the command");
  end_capture(&capture);
  return failures;
}

/**
 * Print a text that is longer than every buffer to a full disk.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_full_disk(void) {
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = "the results can't be written."};
  static char text[LONG_LENGTH + 1];
  memset(text, 'x', LONG_LENGTH);
  struct print_order order = {.text = text, .is_formatted = true, .length = LONG_LENGTH, .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  FILE *full_disk = unit_test_open_full_disk();
  send_results(&capture, full_disk);
  size_t failures = check_run(&capture, print_arguments, &expected, "a full disk ends a good command in 1");
  order.has_neighbors = true;
  failures += check_run(&capture, print_arguments, &expected, "three results on a full disk give one error");
  order.exit_code = CONSOLE_INVALID;
  int exit_code = run_captured(&capture, print_arguments);
  failures += unit_test_report(SUBJECT, "a full disk doesn't change a 2", exit_code == CONSOLE_INVALID);
  end_capture(&capture);
  return failures;
}

/**
 * Print a text that is longer than every buffer to a file.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_long_text(void) {
  const struct expected_run expected = {.exit_code = CONSOLE_SUCCESS};
  static char text[LONG_LENGTH + 2];
  memset(text, 'x', LONG_LENGTH);
  struct print_order order = {.text = text, .is_formatted = true, .length = LONG_LENGTH, .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  FILE *output = unit_test_open_text("");
  send_results(&capture, output);
  bool is_run_right = run_and_compare(&capture, print_arguments, &expected);
  text[LONG_LENGTH] = '\n';
  bool is_written = unit_test_has_stream_bytes(output, text, LONG_LENGTH + 1);
  end_capture(&capture);
  return unit_test_report(SUBJECT, "a text of 100,000 bytes", is_run_right && is_written);
}

/** {@inheritdoc} */
size_t run_print_unit_tests(void) {
  size_t failures = check_texts();
  failures += check_outside_command();
  failures += check_full_disk();
  failures += check_long_text();
  return failures;
}
