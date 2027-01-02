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
 * @brief Where a console writes, and how an error looks. An error leaves in one piece: see
 *   writer.h.
 */

#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdbool.h>
#include <stdio.h>
#include "../include/console.h"
#include "writer.h"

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
 * Start a writer with the beginning of an error, "Error: ". The caller adds the rest and the line
 * break, and sends it.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param FILE *stream
 *   Where errors go.
 */
void console_internal_start_error(struct console_writer *writer, FILE *stream);

/**
 * Write an error as one line, after "Error: ".
 *
 * @param FILE *stream
 *   Where errors go.
 * @param const char *text
 *   The error, without a line break.
 */
void console_internal_write_error(FILE *stream, const char *text);

#endif // OUTPUT_H
