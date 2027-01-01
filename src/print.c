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
 * @file print.c
 * @brief Print one line of results, or report what is wrong with it.
 */

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include "../include/console_rule_exceptions.h"
#include "console_fields.h"
#include "mistake.h"
#include "output.h"
#include "print.h"

/** {@inheritdoc} */
const char* console_internal_find_text_problem(const char *text) {
  return (text == NULL) ? "that is NULL" : NULL;
}

/** {@inheritdoc} */
const char* console_internal_find_format_problem(const char *format, va_list values, size_t *length_out) {
  const char *problem = console_internal_find_text_problem(format);
  if (problem != NULL) {
    return problem;
  }
  int length = vsnprintf(NULL, 0, format, values);
  if (length < 0) {
    return "that couldn't be written as a text";
  }
  *length_out = (size_t)length;
  return NULL;
}

/**
 * Accept a line of results, or report what is wrong with it.
 *
 * @param struct console *console
 *   The console, or NULL, which prints nothing.
 * @param const char *problem
 *   What is wrong with the line; NULL when it is right.
 *
 * @return bool
 *   true when it has to be printed; otherwise false.
 */
static bool accept_line(struct console *console, const char *problem) {
  if (console == NULL) {
    return false;
  }
  if (problem != NULL) {
    console_internal_report_problem(console, "printed a result", problem);
    return false;
  }
  return console_internal_can_print(console);
}

/** {@inheritdoc} */
void console_print(struct console *console, const char *text) {
  const char *problem = console_internal_find_text_problem(text);
  if (!accept_line(console, problem)) {
    return;
  }

  // The line break is a write of its own, and must not end half a line.
  if (fputs(text, console->output) != EOF) {
    fputc('\n', console->output);
  }
}

/** {@inheritdoc} */
void console_print_text(struct console *console, const char *format, ...) {
  size_t length = 0;
  va_list values;
  va_start(values, format);
  const char *problem = console_internal_find_format_problem(format, values, &length);
  va_end(values);
  if (!accept_line(console, problem)) {
    return;
  }

  va_start(values, format);
  int printed_length = vfprintf(console->output, format, values);
  va_end(values);

  // The same as in console_print().
  if (printed_length >= 0) {
    fputc('\n', console->output);
  }
}
