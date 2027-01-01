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
 * @file console_unit_tests.c
 * @brief Test how a console is made and freed.
 */

#include <stdbool.h>
#include <stdio.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/console.h"
#include "../src/console_fields.h"
#include "capture.h"
#include "console_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_create()"

/**
 * A name and a version of which one is missing.
 */
struct mistake_case {

  /**
   * What is wrong.
   *
   * @var const char *description.
   */
  const char *description;

  /**
   * The program's name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The program's version.
   *
   * @var const char *version.
   */
  const char *version;

  /**
   * What each run then reports.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * The texts that are missing.
 */
static const struct mistake_case mistake_cases[] = {
  {"the name is NULL", NULL, "1.0.0", "the program has no name."},
  {"the name is empty", "", "1.0.0", "the program has no name."},
  {"the version is NULL", "photos", NULL, "the program has no version."},
  {"the version is empty", "photos", "", "the program has no version."},
  {"both are missing", NULL, NULL, "the program has no name."},
};

/**
 * Check that the console keeps its own copy of both texts.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_copies(void) {
  char name[] = "photos";
  char version[] = "1.2.0";
  const struct console_program program = {.name = name, .version = version};
  struct console *console = console_create(&program);
  if (console == NULL) {
    return unit_test_report(SUBJECT, "a console is created", false);
  }

  // What the program does with its texts afterwards doesn't reach the console.
  name[0] = 'X';
  version[0] = 'X';
  size_t failures = unit_test_text("the name that console_create() copied", console->name, "photos");
  failures += unit_test_text("the version that console_create() copied", console->version, "1.2.0");
  console_destroy(&console);
  return failures;
}

/**
 * Check where a new console writes.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_streams(void) {
  struct console *console = create_photos_console();
  if (console == NULL) {
    return unit_test_report(SUBJECT, "a console is created", false);
  }
  bool are_streams_right = console->output == stdout && console->error_output == stderr;
  size_t failures = unit_test_report(SUBJECT, "it writes to stdout and stderr", are_streams_right);
  bool is_screen_right = console->screen.stream.stream == stderr && !console->screen.is_on;
  failures += unit_test_report(SUBJECT, "it shows messages on stderr, and only during a run", is_screen_right);
  console_destroy(&console);
  return failures;
}

/**
 * Check that a program with a text that is missing is a mistake, which every run reports:
 * also after more was described, for the help and for the version.
 *
 * @param const struct console_program *program
 *   The program, or NULL.
 * @param const char *error
 *   What each run reports.
 * @param const char *description
 *   What is wrong.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_mistake(const struct console_program *program, const char *error, const char *description) {
  const char *const lines[][2] = {{"show", NULL}, {"--help", NULL}, {"--version", NULL}, {NULL}};
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  struct capture capture;
  struct console *console = console_create(program);
  start_capture(&capture, SUBJECT, console);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "show", "does nothing", NULL, NULL);
  size_t right_count = 0;
  for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
    right_count += run_and_compare(&capture, lines[i], &expected);
  }
  end_capture(&capture);
  return unit_test_report(SUBJECT, description, console != NULL && right_count == 4);
}

/**
 * Free a console that is missing.
 *
 * @param void *context
 *   Not used.
 */
static void destroy_nothing(void *context) {
  (void)context;
  struct console *console = NULL;
  console_destroy(&console);
  console_destroy(NULL);
}

/**
 * Check that a pointer to a console is NULL when the console is freed. Otherwise a second
 * call would free it again.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_destroyed_pointer(void) {
  struct console *console = create_photos_console();
  bool was_there = (console != NULL);
  console_destroy(&console);
  return unit_test_report("console_destroy()", "the pointer is NULL afterwards", was_there && console == NULL);
}

/** {@inheritdoc} */
size_t run_console_unit_tests(void) {
  size_t failures = check_copies();
  failures += check_streams();
  for (size_t i = 0; i < sizeof(mistake_cases) / sizeof(mistake_cases[0]); i++) {
    const struct mistake_case *line = &mistake_cases[i];
    const struct console_program program = {.name = line->name, .version = line->version};
    failures += check_mistake(&program, line->error, line->description);
  }
  failures += check_mistake(NULL, "the program has no name.", "the program is NULL");

  failures += unit_test_error_text("console_destroy(): NULL does nothing", "", destroy_nothing, NULL);
  failures += check_destroyed_pointer();
  return failures;
}
