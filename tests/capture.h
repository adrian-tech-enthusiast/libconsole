/**
 * @file capture.h
 * @brief Run a console, and read what it wrote.
 */

#ifndef CAPTURE_H
#define CAPTURE_H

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
 * What one run of a console wrote.
 */
struct capture {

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
 * Add a text at the end of another one. What has no room is left out.
 *
 * @param char *text
 *   The text that gets longer.
 * @param size_t size
 *   The room for it, with its closing NUL.
 * @param const char *addition
 *   What is added.
 */
void append_text(char *text, size_t size, const char *addition);

/**
 * Make the two files. When they can't be made, run_captured() says so.
 *
 * @param struct capture *capture
 *   The capture.
 */
void start_capture(struct capture *capture);

/**
 * Run a console, and read what it wrote.
 *
 * @param struct capture *capture
 *   The capture. The console writes to its files from here on.
 * @param struct console *console
 *   The console.
 * @param const char *const *arguments
 *   What the user types after the program's name, with a NULL at the end; at
 *   most MAX_ARGUMENT_COUNT with it.
 *
 * @return int
 *   What console_run() returned; CAPTURE_PROBLEM, after a line that says why, when
 *   the run or what it wrote can't be captured.
 */
int run_captured(struct capture *capture, struct console *console, const char *const *arguments);

/**
 * Tell whether the last run wrote one text as its result and one as its error.
 *
 * @param const struct capture *capture
 *   The capture.
 * @param const char *results
 *   The result.
 * @param const char *errors
 *   The error.
 *
 * @return int
 *   1 when it did; otherwise 0, after what it wrote was printed.
 */
int has_written(const struct capture *capture, const char *results, const char *errors);

/**
 * Tell whether the last run wrote one error and no result, or neither.
 *
 * @param const struct capture *capture
 *   The capture.
 * @param const char *error
 *   The error, without "Error: " in front and the line break after it; an empty
 *   text for none.
 *
 * @return int
 *   1 when it did; otherwise 0, after what it wrote was printed.
 */
int has_only_error(const struct capture *capture, const char *error);

/**
 * Tell whether the last run wrote one error, the usage line after it, and no
 * result.
 *
 * @param const struct capture *capture
 *   The capture.
 * @param const char *error
 *   The error, without "Error: " in front and the line break after it; an empty
 *   text for none.
 * @param const char *usage
 *   The usage line, without "Usage: " in front and the line break after it; an
 *   empty text for none.
 *
 * @return int
 *   1 when it did; otherwise 0, after what it wrote was printed.
 */
int has_error_and_usage(const struct capture *capture, const char *error, const char *usage);

/**
 * Close the two files.
 *
 * @param struct capture *capture
 *   The capture.
 */
void end_capture(struct capture *capture);

#endif // CAPTURE_H
