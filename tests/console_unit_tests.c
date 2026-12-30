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

#include <stdio.h>
#include <stdlib.h>
#include <test.h>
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
 * @return int
 *   The number of checks that failed.
 */
static int check_copies(void) {
  char name[] = "photos";
  char version[] = "1.2.0";
  const struct console_program program = {.name = name, .version = version};
  struct console *console = console_create(&program);
  if (console == NULL) {
    return unit_test_report(SUBJECT, 0, "a console is created");
  }

  // What the program does with its texts afterwards doesn't reach the console.
  name[0] = 'X';
  version[0] = 'X';
  int failures = unit_test_text("the name that console_create() copied", console->name, "photos");
  failures += unit_test_text("the version that console_create() copied", console->version, "1.2.0");
  console_destroy(console);
  return failures;
}

/**
 * Check where a new console writes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_streams(void) {
  struct console *console = create_photos_console();
  if (console == NULL) {
    return unit_test_report(SUBJECT, 0, "a console is created");
  }
  int are_streams_right = console->output == stdout && console->error_output == stderr;
  int failures = unit_test_report(SUBJECT, are_streams_right, "it writes to stdout and stderr");
  int is_screen_right = console->screen.stream.stream == stderr && console->screen.is_on == 0;
  failures += unit_test_report(SUBJECT, is_screen_right, "it shows messages on stderr, and only during a run");
  console_destroy(console);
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
 * @return int
 *   The number of checks that failed.
 */
static int check_mistake(const struct console_program *program, const char *error, const char *description) {
  const char *const lines[][2] = {{"show", NULL}, {"--help", NULL}, {"--version", NULL}, {NULL}};
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  struct capture capture;
  struct console *console = console_create(program);
  start_capture(&capture, SUBJECT, console);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "show", "does nothing", NULL, NULL);
  int right_count = 0;
  for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
    right_count += run_and_compare(&capture, lines[i], &expected);
  }
  end_capture(&capture);
  return unit_test_report(SUBJECT, console != NULL && right_count == 4, description);
}

/** {@inheritdoc} */
int run_console_unit_tests(void) {
  int failures = check_copies();
  failures += check_streams();
  for (size_t i = 0; i < sizeof(mistake_cases) / sizeof(mistake_cases[0]); i++) {
    const struct mistake_case *line = &mistake_cases[i];
    const struct console_program program = {.name = line->name, .version = line->version};
    failures += check_mistake(&program, line->error, line->description);
  }
  failures += check_mistake(NULL, "the program has no name.", "the program is NULL");

  (void)unit_test_keep_errors(ERROR_FOLDER); // When it fails, the check of the errors does too.
  console_destroy(NULL);
  failures += check_kept_errors(SUBJECT, "", "destroying NULL does nothing");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
