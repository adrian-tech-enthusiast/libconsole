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
 * @file failed_write_unit_tests.c
 * @brief Test what a run still writes after a write that failed: nothing.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include "../include/console_rule_exceptions.h"
#include "capture.h"
#include "failed_write_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * The memory of a disk that fills up, and how much of it the disk takes.
 */
#define DISK_BUFFER_SIZE 1024
#define DISK_ROOM 8

/**
 * A result that is longer than this room.
 */
#define LONG_RESULT "100 photos"

/**
 * A command line whose result the disk doesn't take.
 */
struct late_case {

  /**
   * What it prints, or what the check shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[MAX_ARGUMENT_COUNT].
   */
  const char *arguments[MAX_ARGUMENT_COUNT];
};

/**
 * Print a result, as the command "print".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_print(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print(console, LONG_RESULT);
  return CONSOLE_SUCCESS;
}

/**
 * Print the same result as a value, as the command "print-value".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_print_value(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print_text(console, "%s", LONG_RESULT);
  return CONSOLE_SUCCESS;
}

/**
 * Print a table, as the command "table".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_table(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  const char *const header[] = {"Photo", NULL};
  struct console_table *table = console_table_create(console, header);
  console_table_add(table, "sea.jpeg");
  console_table_print(table);
  console_table_destroy(&table);
  return CONSOLE_SUCCESS;
}

/**
 * Run the command "print" as a run inside a run, as the command "outer".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS when the inner run failed, so that the outer one has to find out itself that
 *   the results can't be written. Otherwise CONSOLE_INVALID, which no check expects.
 */
static enum console_exit_code run_outer(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  char program_name[] = "photos";
  char command_name[] = "print";
  char *argv[] = {program_name, command_name, NULL};
  int exit_code = console_run(console, 2, argv);
  return (exit_code == CONSOLE_FAILURE) ? CONSOLE_SUCCESS : CONSOLE_INVALID;
}

/**
 * Create the program with all four commands.
 *
 * @return struct console*
 *   The program, which console_destroy() frees.
 */
static struct console* create_program(void) {
  struct console *console = create_photos_console();

  // The run reports a command that can't be added.
  (void)console_add_command(console, "print", "prints a line", run_print, NULL);
  (void)console_add_command(console, "print-value", "prints a line", run_print_value, NULL);
  (void)console_add_command(console, "table", "prints a table", run_table, NULL);
  (void)console_add_command(console, "outer", "runs the first one", run_outer, NULL);
  return console;
}

/**
 * Run a command line whose results go to a disk of the test's own.
 *
 * @param FILE *disk
 *   The disk, which this closes.
 * @param const char *const *arguments
 *   What the user types, with a NULL at the end.
 * @param const char *buffer
 *   The memory of the disk, of DISK_BUFFER_SIZE bytes.
 * @param size_t length
 *   How many of these bytes the run has to leave as they are.
 *
 * @return bool
 *   true when the run ends in CONSOLE_FAILURE, reports the disk once, and leaves the bytes;
 *   otherwise false.
 */
static bool is_disk_left_alone(FILE *disk, const char *const *arguments, const char *buffer, size_t length) {
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = "the results can't be written."};
  char earlier_buffer[DISK_BUFFER_SIZE];
  memcpy(earlier_buffer, buffer, sizeof(earlier_buffer));
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, SUBJECT, console);
  send_results(&capture, disk);
  bool is_reported = run_and_compare(&capture, arguments, &expected);
  bool is_untouched = (memcmp(earlier_buffer, buffer, length) == 0);
  end_capture(&capture);
  return is_reported && is_untouched;
}

/**
 * Check that a run on a disk which is full already writes nothing at all. After the
 * failure, the disk's memory takes bytes again, so everything that is written shows there.
 *
 * @param const struct late_case *line
 *   The command line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_late_result(const struct late_case *line) {
  char buffer[DISK_BUFFER_SIZE] = "";
  FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), DISK_ROOM);
  if (disk == NULL) {
    return unit_test_report(SUBJECT, "a disk that fills up", false);
  }
  (void)fputs(LONG_RESULT, disk); // It fails, which is the start of the test.
  bool is_right = is_disk_left_alone(disk, line->arguments, buffer, sizeof(buffer));
  char name[96];
  (void)snprintf(name, sizeof(name), "%s isn't written after a write that failed", line->name);
  return unit_test_report(SUBJECT, name, is_right);
}

/**
 * Check that nothing follows a result that the disk took only a part of. It would be the
 * first byte in the disk's memory, which is empty after a failure.
 *
 * @param const struct late_case *line
 *   The command line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_half_result(const struct late_case *line) {
  char buffer[DISK_BUFFER_SIZE] = "";
  FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), DISK_ROOM);
  if (disk == NULL) {
    return unit_test_report(SUBJECT, "a disk that fills up", false);
  }
  bool is_right = is_disk_left_alone(disk, line->arguments, buffer, 1);
  return unit_test_report(SUBJECT, line->name, is_right);
}

/** {@inheritdoc} */
size_t run_failed_write_unit_tests(void) {
  static const struct late_case late_cases[] = {
    {"a line", {"print", NULL}},
    {"a line with a value", {"print-value", NULL}},
    {"a table", {"table", NULL}},
    {"the help of the program", {"--help", NULL}},
    {"the help of a command", {"table", "--help", NULL}},
    {"the version", {"--version", NULL}},
  };
  static const struct late_case half_cases[] = {
    {"nothing follows half a line", {"print", NULL}},
    {"nothing follows half a line with a value", {"print-value", NULL}},
    {"nothing follows half a table", {"table", NULL}},
    {"a run inside a run fails too, and the user reads it once", {"outer", NULL}},
  };
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(late_cases) / sizeof(late_cases[0]); i++) {
    failures += check_late_result(&late_cases[i]);
  }
  for (size_t i = 0; i < sizeof(half_cases) / sizeof(half_cases[0]); i++) {
    failures += check_half_result(&half_cases[i]);
  }
  return failures;
}
