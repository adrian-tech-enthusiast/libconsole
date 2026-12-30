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
 * @file capture.c
 * @brief Run a console, and read what it wrote.
 */

#include <stdio.h>
#include <string.h>
#include <num.h>
#include <test.h>
#include "../src/output.h"
#include "capture.h"

/**
 * The room for all the arguments of a command line, each with a zero byte.
 */
#define MAX_LINE_LENGTH 1024

/**
 * Read a file from its start to where it was written to. The next run writes from its
 * start again.
 *
 * @param FILE *stream
 *   The file.
 * @param char *text
 *   Receives the text and a zero byte; MAX_CAPTURE_LENGTH bytes fit.
 *
 * @return int
 *   0 on success; 1 when the file holds more than that, or can't go back to its start.
 */
static int read_back(FILE *stream, char *text) {
  text[0] = '\0';
  long length = ftell(stream);
  if (length < 0 || length >= MAX_CAPTURE_LENGTH || fseek(stream, 0, SEEK_SET) != 0) {
    return 1;
  }
  size_t read_length = fread(text, 1, (size_t)length, stream);
  text[read_length] = '\0';
  return (fseek(stream, 0, SEEK_SET) == 0) ? 0 : 1;
}

/**
 * Tell whether a capture has all of its streams.
 *
 * @param const struct capture *capture
 *   The capture.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int has_streams(const struct capture *capture) {
  return capture->output != NULL && capture->error_output != NULL && capture->destination != NULL;
}

/**
 * Let the console write to the streams of a capture, when both are there.
 *
 * @param struct capture *capture
 *   The capture.
 */
static void connect_streams(struct capture *capture) {
  if (capture->console != NULL && has_streams(capture)) {
    console_internal_set_streams(capture->console, capture->destination, capture->error_output);
  }
}

/**
 * Add a line to what stderr has to have.
 *
 * @param char *errors
 *   What it has to have so far; MAX_CAPTURE_LENGTH bytes fit.
 * @param const char *label
 *   What stands in front of the line.
 * @param const char *line
 *   The line; NULL or empty for none.
 */
static void append_line(char *errors, const char *label, const char *line) {
  if (line == NULL || line[0] == '\0') {
    return;
  }
  append_text(errors, MAX_CAPTURE_LENGTH, label);
  append_text(errors, MAX_CAPTURE_LENGTH, line);
  append_text(errors, MAX_CAPTURE_LENGTH, "\n");
}

/**
 * Copy the arguments of a command line, because main() gets texts that a program
 * may change.
 *
 * @param const char *const *arguments
 *   The arguments, with a NULL at the end.
 * @param char *line
 *   Receives the program's name and the texts; MAX_LINE_LENGTH bytes fit.
 * @param char **argv
 *   Receives where each text starts, with a NULL at the end; MAX_ARGUMENT_COUNT + 1
 *   pointers fit.
 *
 * @return int
 *   The number of texts, with the program's name; 0 when they don't fit.
 */
static int copy_arguments(const char *const *arguments, char *line, char **argv) {
  const char program_name[] = "photos";
  memcpy(line, program_name, sizeof(program_name));
  argv[0] = line;
  size_t position = sizeof(program_name);
  int argc = 1;
  for (size_t i = 0; arguments[i] != NULL; i++) {
    size_t size = strlen(arguments[i]) + 1;
    if (argc == MAX_ARGUMENT_COUNT || size > (MAX_LINE_LENGTH - position)) {
      printf("A command line is too long.\n");
      return 0;
    }
    argv[argc] = line + position;
    memcpy(argv[argc], arguments[i], size);
    argc++;
    position += size;
  }
  argv[argc] = NULL;
  return argc;
}

/** {@inheritdoc} */
void append_text(char *text, size_t size, const char *addition) {
  size_t length = strlen(text);
  size_t room = size - length - 1;
  size_t addition_length = strlen(addition);
  size_t copied_length = num_smaller_size(addition_length, room);
  memcpy(&text[length], addition, copied_length);
  text[length + copied_length] = '\0';
}

/** {@inheritdoc} */
void start_capture(struct capture *capture, const char *subject, struct console *console) {
  capture->subject = subject;
  capture->console = console;
  capture->output = unit_test_open_text("", 0);
  capture->error_output = unit_test_open_text("", 0);
  capture->destination = capture->output;
  capture->results[0] = '\0';
  capture->errors[0] = '\0';
  connect_streams(capture);
}

/** {@inheritdoc} */
void send_results(struct capture *capture, FILE *stream) {
  capture->destination = stream;
  connect_streams(capture);
}

/** {@inheritdoc} */
int read_capture(struct capture *capture) {
  if (!has_streams(capture)) {
    printf("A stream for the test can't be opened.\n");
    return 1;
  }
  int status = read_back(capture->output, capture->results);
  status += read_back(capture->error_output, capture->errors);
  if (status != 0) {
    printf("A run wrote more than there is room for, or it can't be read.\n");
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
int run_captured(struct capture *capture, const char *const *arguments) {
  char line[MAX_LINE_LENGTH];
  char *argv[MAX_ARGUMENT_COUNT + 1];
  int argc = copy_arguments(arguments, line, argv);
  if (argc == 0 || !has_streams(capture)) {
    return CAPTURE_PROBLEM;
  }
  int exit_code = console_run(capture->console, argc, argv);
  return (read_capture(capture) == 0) ? exit_code : CAPTURE_PROBLEM;
}

/** {@inheritdoc} */
int has_written(const struct capture *capture, const char *results, const char *errors) {
  if (strcmp(capture->results, results) == 0 && strcmp(capture->errors, errors) == 0) {
    return 1;
  }
  printf("It wrote \"%s\" as a result, and \"%s\" as an error.\n", capture->results, capture->errors);
  return 0;
}

/** {@inheritdoc} */
int run_and_compare(struct capture *capture, const char *const *arguments, const struct expected_run *expected) {
  const char *results = (expected->results == NULL) ? "" : expected->results;
  const char *first_errors = (expected->errors == NULL) ? "" : expected->errors;
  char errors[MAX_CAPTURE_LENGTH] = "";
  append_text(errors, sizeof(errors), first_errors);
  append_line(errors, "Error: ", expected->error);
  append_line(errors, "Usage: ", expected->usage);
  int exit_code = run_captured(capture, arguments);
  int is_written = has_written(capture, results, errors);
  return exit_code == expected->exit_code && is_written != 0;
}

/** {@inheritdoc} */
int check_run(struct capture *capture, const char *const *arguments, const struct expected_run *expected, const char *name) {
  int is_right = run_and_compare(capture, arguments, expected);
  return unit_test_report(capture->subject, is_right, name);
}

/** {@inheritdoc} */
void end_capture(struct capture *capture) {
  console_destroy(capture->console);
  if (capture->destination != NULL && capture->destination != capture->output) {
    (void)fclose(capture->destination); // A full disk can't take the rest, which is no fault here.
  }
  if (capture->output != NULL) {
    (void)fclose(capture->output); // It was read already.
  }
  if (capture->error_output != NULL) {
    (void)fclose(capture->error_output);
  }
}

/** {@inheritdoc} */
int check_kept_errors(const char *subject, const char *expected, const char *name) {
  char errors[MAX_CAPTURE_LENGTH];
  long length = unit_test_take_errors(errors, sizeof(errors));
  int is_same = (strcmp(errors, expected) == 0);
  if (length < 0 || is_same == 0) {
    printf("The standard error got \"%s\".\n", errors);
  }
  return unit_test_report(subject, length >= 0 && is_same != 0, name);
}
