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

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/console_rule_exceptions.h"
#include "capture.h"
#include "print_unit_tests.h"
#include "sample_program.h"

/**
 * The functions that these tests check.
 */
#define SUBJECT "console_print()"
#define TEXT_SUBJECT "console_print_text()"

/**
 * The length of the longest result here.
 */
#define LONG_LENGTH 100000

/**
 * Prints a line.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   The text, or NULL.
 */
typedef void (*print_function)(struct console *console, const char *text);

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
   * Which function prints it.
   *
   * @var print_function print.
   */
  print_function print;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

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
   * Which function prints the text.
   *
   * @var print_function print.
   */
  print_function print;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * true when it prints a good line before the text and one after it.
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
 * Print a text as the value of a format. A text that is NULL stands for the format.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   The text, or NULL.
 */
static void print_value(struct console *console, const char *text) {
  console_print_text(console, (text == NULL) ? NULL : "%s", text);
}

/**
 * Print a line with a value of each kind.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   The value that is a text.
 */
static void print_kinds(struct console *console, const char *text) {
  console_print_text(console, "%s: %zu pixels, %.1f MB, %d %%, '%c'", text, SIZE_MAX, 2.25, -50, 'x');
}

/**
 * Print a format without values.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   Not used.
 */
static void print_no_value(struct console *console, const char *text) {
  (void)text;
  console_print_text(console, "3 photos, 100 %%.");
}

/**
 * Print a text and a wide character that the language "C" can't write. printf() fails then.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   The text.
 */
static void print_letter(struct console *console, const char *text) {
  console_print_text(console, "%s %lc", text, (wint_t)0x20AC);
}

/**
 * The texts, and what each function prints of them.
 */
static const struct print_case print_cases[] = {
  {"a line", console_print, "3 photos.", "3 photos.\n", ""},
  {"an empty line", console_print, "", "\n", ""},
  {"a % means nothing", console_print, "100 % %s %n %% %d", "100 % %s %n %% %d\n", ""},
  {"every byte is printed as it is", console_print, "a\tb\nc\x1B[m caf\xC3\xA9 \xFF", "a\tb\nc\x1B[m caf\xC3\xA9 \xFF\n", ""},
  {"the text is NULL", console_print, NULL, "", "Error: the command 'print': it printed a result that is NULL.\n"},
  {"values of several kinds", print_kinds, "sea.jpg", "sea.jpg: 18446744073709551615 pixels, 2.2 MB, -50 %, 'x'\n", ""},
  {"a format without values", print_no_value, NULL, "3 photos, 100 %.\n", ""},
  {"an empty line from a format", print_value, "", "\n", ""},
  {"a % in a value means nothing", print_value, "100 % %s %n %% %d", "100 % %s %n %% %d\n", ""},
  {"every byte of a value is printed as it is", print_value, "a\tb\nc\x1B[m caf\xC3\xA9 \xFF", "a\tb\nc\x1B[m caf\xC3\xA9 \xFF\n", ""},
  {"the format is NULL", print_value, NULL, "", "Error: the command 'print': it printed a result that is NULL.\n"},
  {"a value that can't be written", print_letter, "sea.jpg", "", "Error: the command 'print': it printed a result that couldn't be written as a text.\n"},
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
  order->print(console, order->text);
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
 *   What the program's command does.
 * @param const struct print_case *line
 *   The text, and the function that prints it.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_text(struct capture *capture, struct print_order *order, const struct print_case *line) {
  struct expected_run expected = {.results = line->results, .errors = line->errors};
  expected.exit_code = (line->errors[0] == '\0') ? CONSOLE_SUCCESS : CONSOLE_FAILURE;
  order->print = line->print;
  order->text = line->text;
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
 * Print each text of the table.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_texts(void) {
  struct print_order order = {.exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(print_cases) / sizeof(print_cases[0]); i++) {
    failures += check_text(&capture, &order, &print_cases[i]);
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
 * Print a text with a value in it to a console that is missing.
 *
 * @param void *context
 *   Not used.
 */
static void print_text_to_nothing(void *context) {
  (void)context;
  print_kinds(NULL, "sea.jpg");
  print_value(NULL, NULL);
  print_letter(NULL, "sea.jpg");
}

/**
 * Print while no command runs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_outside_command(void) {
  size_t failures = unit_test_error_text(SUBJECT ": the console is NULL", "", print_to_nothing, NULL);
  failures += unit_test_error_text(TEXT_SUBJECT ": the console is NULL for a text with values", "", print_text_to_nothing, NULL);

  struct print_order order = {.print = console_print, .text = "3 photos.", .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program(&order);
  start_capture(&capture, SUBJECT, console);
  console_print_text(console, "before %d", 1);
  console_print(console, NULL);
  const struct expected_run expected = {.results = "before 1\n3 photos.\n", .error = "the program printed a result that is NULL."};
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
  struct print_order order = {.print = print_value, .text = text, .exit_code = CONSOLE_SUCCESS};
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
  struct print_order order = {.print = print_value, .text = text, .exit_code = CONSOLE_SUCCESS};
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
