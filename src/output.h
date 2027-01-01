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
 * @file output.h
 * @brief Where a console writes, and how an error looks.
 */

#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdbool.h>
#include <stdio.h>
#include "../include/console.h"

/**
 * The spaces between two columns, in the help and in a table.
 */
#define CONSOLE_COLUMN_GAP 2

/**
 * The error when memory is missing.
 */
#define CONSOLE_NO_MEMORY "there is no memory left."

/**
 * Choose where a console writes. A new one writes to stdout and stderr; a test
 * chooses files that it can read.
 *
 * @param struct console *console
 *   The console.
 * @param FILE *output
 *   Where results go. The caller closes it.
 * @param FILE *error_output
 *   Where errors and messages go. The caller closes it.
 */
void console_internal_set_streams(struct console *console, FILE *output, FILE *error_output);

/**
 * Tell whether results can still be printed. After a write that failed, the next one would
 * stand right behind half a line, and the two would look like one result. So nothing is
 * printed any more, and the end of the run reports it.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return bool
 *   true while every write of a result went well; otherwise false.
 */
bool console_internal_can_print(const struct console *console);

/**
 * Write a text with one space in place of each control character, also of one with two
 * bytes, so that it stays on one line and gives no command to a terminal.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param size_t length
 *   The number of its bytes to write.
 */
void console_internal_write_text(FILE *stream, const char *text, size_t length);

/**
 * Begin the line of an error: write "Error: ". The caller writes the rest and the line break.
 *
 * @param FILE *stream
 *   Where errors go.
 */
void console_internal_start_error(FILE *stream);

/**
 * Write an error as one line, after "Error: ".
 *
 * @param FILE *stream
 *   Where errors go.
 * @param const char *text
 *   The error, without a line break.
 */
void console_internal_write_error(FILE *stream, const char *text);

/**
 * Write a character several times.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param char character
 *   The character.
 * @param size_t count
 *   How often.
 */
void console_internal_write_repeated(FILE *stream, char character, size_t count);

#endif // OUTPUT_H
