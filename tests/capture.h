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
 * @file capture.h
 * @brief Run a console, and compare what it wrote with what it has to write.
 */

#ifndef CAPTURE_H
#define CAPTURE_H

#include <stdbool.h>
#include <stdio.h>
#include "../include/console.h"

/**
 * The room for what a run writes on one stream: more than any test here needs.
 */
#define MAX_CAPTURE_LENGTH 2048

/**
 * The most arguments of a command line in a table, with the NULL at its end.
 */
#define MAX_ARGUMENT_COUNT 16

/**
 * What a run gives in place of an exit code when the test itself can't be made.
 */
#define CAPTURE_PROBLEM (-1)

/**
 * A console, and what its last run wrote.
 */
struct capture {

  /**
   * The function that the checks are about, such as "console_run()".
   *
   * @var const char *subject.
   */
  const char *subject;

  /**
   * The console; NULL when it couldn't be created.
   *
   * @var struct console *console.
   */
  struct console *console;

  /**
   * The file that takes the results.
   *
   * @var FILE *output.
   */
  FILE *output;

  /**
   * The file that takes the errors.
   *
   * @var FILE *error_output.
   */
  FILE *error_output;

  /**
   * Where the console writes its results: the file above, or the stream that
   * send_results() got.
   *
   * @var FILE *destination.
   */
  FILE *destination;

  /**
   * The results of the last run.
   *
   * @var char results[MAX_CAPTURE_LENGTH].
   */
  char results[MAX_CAPTURE_LENGTH];

  /**
   * The errors of the last run.
   *
   * @var char errors[MAX_CAPTURE_LENGTH].
   */
  char errors[MAX_CAPTURE_LENGTH];
};

/**
 * What a run has to return and to write. A text that is left out is NULL, which stands
 * for nothing.
 */
struct expected_run {

  /**
   * What console_run() returns.
   *
   * @var enum console_exit_code exit_code.
   */
  enum console_exit_code exit_code;

  /**
   * What stdout gets.
   *
   * @var const char *results.
   */
  const char *results;

  /**
   * What stderr gets first, as it stands there.
   *
   * @var const char *errors.
   */
  const char *errors;

  /**
   * One error after that, without "Error: " in front and the line break after it.
   *
   * @var const char *error.
   */
  const char *error;

  /**
   * The usage line at the end, without "Usage: " in front and the line break after it.
   *
   * @var const char *usage.
   */
  const char *usage;
};

/**
 * Add a text at the end of another one. What has no room is left out.
 *
 * str_buffer_append() would ask for memory, and the sample program calls this function while
 * the tests count the requests. It also cuts between any two bytes, which the checks of a cut
 * mistake need.
 *
 * @param char *text
 *   The text that gets longer.
 * @param size_t size
 *   The room for it, with its closing zero byte.
 * @param const char *addition
 *   What is added.
 */
void append_text(char *text, size_t size, const char *addition);

/**
 * Let a console write into two files of the test. When they can't be made, each run
 * gives CAPTURE_PROBLEM.
 *
 * @param struct capture *capture
 *   The capture. end_capture() ends it.
 * @param const char *subject
 *   The function that its checks are about.
 * @param struct console *console
 *   The console, or NULL. end_capture() frees it.
 */
void start_capture(struct capture *capture, const char *subject, struct console *console);

/**
 * Let the console write its results to another stream, such as a full disk. The capture
 * then sees none of them.
 *
 * @param struct capture *capture
 *   The capture.
 * @param FILE *stream
 *   The stream, which end_capture() closes. When it is NULL, because it couldn't be
 *   opened, each run gives CAPTURE_PROBLEM.
 */
void send_results(struct capture *capture, FILE *stream);

/**
 * Read what the console wrote since the last time.
 *
 * @param struct capture *capture
 *   The capture. Its two texts receive it.
 *
 * @return bool
 *   true on success; false, after a line that says why, when it can't be read.
 */
bool read_capture(struct capture *capture);

/**
 * Run the console, and read what it wrote.
 *
 * @param struct capture *capture
 *   The capture.
 * @param const char *const *arguments
 *   What the user types after the program's name, with a NULL at the end; at
 *   most MAX_ARGUMENT_COUNT with it.
 *
 * @return int
 *   What console_run() returned; CAPTURE_PROBLEM, after a line that says why, when
 *   the run or what it wrote can't be captured.
 */
int run_captured(struct capture *capture, const char *const *arguments);

/**
 * Tell whether the console wrote these two texts, and print what it wrote when it
 * didn't.
 *
 * @param const struct capture *capture
 *   The capture.
 * @param const char *results
 *   What stdout has to have.
 * @param const char *errors
 *   What stderr has to have.
 *
 * @return bool
 *   true when it did; otherwise false.
 */
bool has_written(const struct capture *capture, const char *results, const char *errors);

/**
 * Run the console, and compare how the run ends. What it wrote is printed when that is
 * wrong.
 *
 * @param struct capture *capture
 *   The capture.
 * @param const char *const *arguments
 *   What the user types, as for run_captured().
 * @param const struct expected_run *expected
 *   How it has to end.
 *
 * @return bool
 *   true when it ends so; otherwise false.
 */
bool run_and_compare(struct capture *capture, const char *const *arguments, const struct expected_run *expected);

/**
 * Run the console, and check how the run ends.
 *
 * @param struct capture *capture
 *   The capture.
 * @param const char *const *arguments
 *   What the user types, as for run_captured().
 * @param const struct expected_run *expected
 *   How it has to end.
 * @param const char *name
 *   What the check shows.
 *
 * @return size_t
 *   The number of checks that failed: 0 or 1.
 */
size_t check_run(struct capture *capture, const char *const *arguments, const struct expected_run *expected, const char *name);

/**
 * Free the console, and close the files.
 *
 * @param struct capture *capture
 *   The capture.
 */
void end_capture(struct capture *capture);

#endif // CAPTURE_H
