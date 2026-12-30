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

#include <stdio.h>
#include <string.h>
#include "console_fields.h"
#include "mistake.h"
#include "output.h"
#include "print.h"

/** {@inheritdoc} */
const char* console_internal_find_text_problem(const char *text) {
  return (text == NULL) ? "that is NULL" : NULL;
}

/** {@inheritdoc} */
const char* console_internal_find_formatted_problem(const char *text, int length) {
  const char *problem = console_internal_find_text_problem(text);
  if (problem != NULL) {
    return problem;
  }
  if (length < 0) {
    return "that couldn't be written as a text";
  }

  // snprintf() tells how long the text would be with enough room. So a number below the length of
  // the text is another one, such as a value that belongs into the text.
  size_t text_length = strlen(text);
  if ((size_t)length > text_length) {
    return "that was cut off";
  }
  return ((size_t)length < text_length) ? "that is longer than the given length" : NULL;
}

/**
 * Print one line of results, or report what is wrong with it.
 *
 * @param struct console *console
 *   The console, or NULL, which does nothing.
 * @param const char *text
 *   The line.
 * @param const char *problem
 *   What is wrong with it; NULL when it is right.
 */
static void print_line(struct console *console, const char *text, const char *problem) {
  if (console == NULL) {
    return;
  }
  if (problem != NULL) {
    console_internal_report_problem(console, "printed a result", problem);
    return;
  }

  // The line break is a write of its own, and must not end half a line.
  if (console_internal_can_print(console) && fputs(text, console->output) != EOF) {
    fputc('\n', console->output);
  }
}

/** {@inheritdoc} */
void console_print(struct console *console, const char *text) {
  const char *problem = console_internal_find_text_problem(text);
  print_line(console, text, problem);
}

/** {@inheritdoc} */
void console_print_formatted(struct console *console, const char *text, int length) {
  const char *problem = console_internal_find_formatted_problem(text, length);
  print_line(console, text, problem);
}
