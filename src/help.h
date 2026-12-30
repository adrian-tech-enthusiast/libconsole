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
 * @file help.h
 * @brief Write the help, the version and the usage lines from what the program has
 *   described.
 */

#ifndef HELP_H
#define HELP_H

#include <stdio.h>
#include "../include/console.h"

/**
 * Write how to use a command, or the program, in one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL for the program.
 */
void console_internal_help_write_usage(FILE *stream, const struct console *console, const struct console_command *command);

/**
 * Write the help of the program: its commands, and how it ends.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
void console_internal_help_write_program(FILE *stream, const struct console *console);

/**
 * Write the help of a command: its options and arguments.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
void console_internal_help_write_command(FILE *stream, const struct console_command *command);

/**
 * Write the program's name and version in one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
void console_internal_help_write_version(FILE *stream, const struct console *console);

#endif // HELP_H
