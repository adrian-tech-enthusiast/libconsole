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
 * @file random_unit_tests.c
 * @brief Run many random command lines.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "random_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * The command lines to run.
 */
#define LINE_COUNT 100000

/**
 * The most arguments of a random line after the command.
 */
#define MAX_RANDOM_COUNT 12

/**
 * The room for one random argument.
 */
#define MAX_RANDOM_LENGTH 32

/**
 * The start of the random numbers. With the same one, every run of the tests
 * makes the same command lines.
 */
#define SEED 20261222U

/**
 * What the arguments are made of.
 */
static const char *const pieces[] = {
  "resize", "list", "--", "-", "--width", "--quality", "--format", "--tag", "--tag-size", "--force",
  "--depth", "--skip", "--shift", "--scale", "--kind", "=", "1", "0", "5", "9",
  "20000", "0.5", "-0.5", "1e3", "jpeg", "png", "webp", "gif", "name", "size",
  "a.jpg", "sea photos", "", "\n", "\x1B", "\xC3\xA9", "%s", "%n", "--widt", "--photo",
  "help", "--help", "--help=", "--version", "--hlep", "lsit",
  "--quiet", "--verbose", "--quiet=", "--verbose=1", "--quite",
};

/**
 * A random command line.
 */
struct random_line {

  /**
   * The random arguments. The first one is used when the line doesn't begin with a command.
   *
   * @var char texts[MAX_RANDOM_COUNT + 1][MAX_RANDOM_LENGTH].
   */
  char texts[MAX_RANDOM_COUNT + 1][MAX_RANDOM_LENGTH];

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[MAX_RANDOM_COUNT + 2].
   */
  const char *arguments[MAX_RANDOM_COUNT + 2];
};

/**
 * How the random command lines ended.
 */
struct random_ends {

  /**
   * How many ended in a way that isn't right.
   *
   * @var size_t wrong_count.
   */
  size_t wrong_count;

  /**
   * How many times a command ran.
   *
   * @var size_t run_count.
   */
  size_t run_count;

  /**
   * How many printed the help or the version.
   *
   * @var size_t help_count.
   */
  size_t help_count;
};

/**
 * Give the next random number, by the method of xorshift.
 *
 * @param uint32_t *state
 *   The last number, never 0.
 * @param uint32_t limit
 *   The number of different results, at least 1.
 *
 * @return uint32_t
 *   A number below the limit.
 */
static uint32_t next_random(uint32_t *state, uint32_t limit) {
  *state ^= *state << 13;
  *state ^= *state >> 17;
  *state ^= *state << 5;
  return *state % limit;
}

/**
 * Make one random argument. Most are a whole piece, and some are two or three.
 *
 * @param uint32_t *state
 *   The random numbers.
 * @param char *text
 *   Receives the argument; MAX_RANDOM_LENGTH bytes fit.
 */
static void make_argument(uint32_t *state, char *text) {
  uint32_t piece_count = (uint32_t)(sizeof(pieces) / sizeof(pieces[0]));
  uint32_t part_count = 1;
  uint32_t choice = next_random(state, 8);
  if (choice < 2) {
    part_count = 2 + choice;
  }
  text[0] = '\0';
  for (uint32_t i = 0; i < part_count; i++) {
    uint32_t index = next_random(state, piece_count);
    append_text(text, MAX_RANDOM_LENGTH, pieces[index]);
  }
}

/**
 * Tell whether a run printed only the help or the version, or a command ran and
 * nothing was printed.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param size_t run_count
 *   How many times a command ran.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool is_success_right(const struct capture *capture, size_t run_count) {
  if (capture->errors[0] != '\0') {
    return false;
  }
  if (run_count == 0) {
    bool is_help = (strncmp(capture->results, "Usage: photos ", 14) == 0);
    bool is_version = (strcmp(capture->results, "photos 1.2.0\n") == 0);
    return is_help || is_version;
  }
  return run_count == 1 && capture->results[0] == '\0';
}

/**
 * Tell whether a run printed nothing but two lines: why the command line is
 * refused, and how to use the command.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param const char *first_argument
 *   The first argument of the command line.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool is_refusal_right(const struct capture *capture, const char *first_argument) {
  char expected_end[128];
  const char *usage = find_sample_usage(first_argument);
  (void)snprintf(expected_end, sizeof(expected_end), "\nUsage: %s\n", usage); // A cut text isn't found below.
  size_t line_length = strcspn(capture->errors, "\n");
  if (strcmp(capture->errors + line_length, expected_end) != 0 || capture->results[0] != '\0') {
    return false;
  }
  bool has_start = (strncmp(capture->errors, "Error: ", 7) == 0);
  bool has_control = (strchr(capture->errors, '\x1B') != NULL);
  return has_start && !has_control;
}

/**
 * Tell whether a run went the way it must: a command ran once, the help or the
 * version was printed, or the command line was refused and nothing ran.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param const char *first_argument
 *   The first argument of the command line.
 * @param int exit_code
 *   What console_run() returned.
 * @param size_t run_count
 *   How many times a command ran.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
static bool is_run_right(const struct capture *capture, const char *first_argument, int exit_code, size_t run_count) {
  if (exit_code == CONSOLE_SUCCESS) {
    return is_success_right(capture, run_count);
  }
  if (exit_code == CONSOLE_INVALID && run_count == 0) {
    return is_refusal_right(capture, first_argument);
  }
  return false;
}

/**
 * Make one random command line. Most begin with the name of a command.
 *
 * @param uint32_t *state
 *   The random numbers.
 * @param struct random_line *line
 *   Receives the command line.
 */
static void make_line(uint32_t *state, struct random_line *line) {
  uint32_t command = next_random(state, 2);
  line->arguments[0] = (command == 0) ? "resize" : "list";
  if (next_random(state, 8) == 0) {
    make_argument(state, line->texts[0]);
    line->arguments[0] = line->texts[0];
  }
  uint32_t count = next_random(state, MAX_RANDOM_COUNT + 1);
  for (uint32_t i = 1; i <= count; i++) {
    make_argument(state, line->texts[i]);
    line->arguments[i] = line->texts[i];
  }
  line->arguments[count + 1] = NULL;
}

/**
 * Run one command line, and count how it ended.
 *
 * @param struct capture *capture
 *   The capture of the sample program.
 * @param struct sample_record *record
 *   What the sample program saw.
 * @param const char *const *arguments
 *   The command line.
 * @param struct random_ends *ends
 *   Counts the end of this run.
 */
static void run_line(struct capture *capture, struct sample_record *record, const char *const *arguments, struct random_ends *ends) {
  record->run_count = 0;
  int exit_code = run_captured(capture, arguments);
  bool is_help = exit_code == CONSOLE_SUCCESS && record->run_count == 0;
  ends->run_count += record->run_count;
  ends->help_count += is_help;
  if (!is_run_right(capture, arguments[0], exit_code, record->run_count)) {
    ends->wrong_count++;
    printf("A command line with '%s' ended in %d and wrote \"%s\".\n", arguments[0], exit_code, capture->errors);
  }
}

/**
 * Run the random command lines on one console.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_random_lines(void) {
  uint32_t state = SEED;
  struct random_ends ends = {0};
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  for (size_t i = 0; i < LINE_COUNT; i++) {
    struct random_line line;
    make_line(&state, &line);
    run_line(&capture, &record, line.arguments, &ends);
  }
  end_capture(&capture);
  printf("%zu of the random command lines ran a command, and %zu asked for help.\n", ends.run_count, ends.help_count);
  size_t failures = unit_test_report(SUBJECT, "100,000 random command lines", ends.wrong_count == 0 && !record.has_wrong_value);

  // Lines that are all refused would show nothing about the values.
  failures += unit_test_report(SUBJECT, "enough of them run a command", ends.run_count > (LINE_COUNT / 100));
  failures += unit_test_report(SUBJECT, "enough of them ask for help", ends.help_count > (LINE_COUNT / 100));
  return failures;
}

/** {@inheritdoc} */
size_t run_random_unit_tests(void) {
  size_t failures = check_random_lines();
  return failures;
}
