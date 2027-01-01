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
 * @file output.c
 * @brief Write to the two streams of a console: how an error looks, and how a text stays on its
 *   line.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strutils.h>
#include "console_fields.h"
#include "output.h"

/** {@inheritdoc} */
void console_internal_set_streams(struct console *console, FILE *output, FILE *error_output) {
  console->output = output;
  console->error_output = error_output;
  console->screen.stream.stream = error_output;
}

/** {@inheritdoc} */
bool console_internal_can_print(const struct console *console) {
  return ferror(console->output) == 0;
}

/** {@inheritdoc} */
void console_internal_write_text(FILE *stream, const char *text, size_t length) {
  size_t place = 0;
  while (place < length) {
    size_t control_length = st_control_length(&text[place]);
    fputc((control_length > 0) ? ' ' : text[place], stream);
    place += (control_length > 0) ? control_length : 1;
  }
}

/** {@inheritdoc} */
void console_internal_start_error(FILE *stream) {
  fputs("Error: ", stream);
}

/** {@inheritdoc} */
void console_internal_write_error(FILE *stream, const char *text) {
  size_t length = strlen(text);
  console_internal_start_error(stream);
  console_internal_write_text(stream, text, length);
  fputc('\n', stream);
}

/** {@inheritdoc} */
void console_internal_write_repeated(FILE *stream, char character, size_t count) {
  for (size_t i = 0; i < count; i++) {
    fputc(character, stream);
  }
}
