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
 * @brief Know the two streams of a console, and how an error looks.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "console_fields.h"
#include "output.h"
#include "writer.h"

/** {@inheritdoc} */
void console_internal_set_streams(struct console *console, FILE *output, FILE *error_output) {
  console->output = output;
  console->error_output = error_output;
  console->screen.stream = error_output;
}

/** {@inheritdoc} */
bool console_internal_can_print(const struct console *console) {
  return ferror(console->output) == 0;
}

/** {@inheritdoc} */
void console_internal_start_error(struct console_writer *writer, FILE *stream) {
  console_internal_writer_start(writer, stream);
  console_internal_writer_add(writer, "Error: ");
}

/** {@inheritdoc} */
void console_internal_write_error(FILE *stream, const char *text) {
  struct console_writer writer;
  size_t length = strlen(text);
  console_internal_start_error(&writer, stream);
  console_internal_writer_add_clean(&writer, text, length);
  console_internal_writer_add_byte(&writer, '\n');
  console_internal_writer_send(&writer);
}
