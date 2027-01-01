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
 * @file run_command.h
 * @brief Run one command with its checked values.
 */

#ifndef RUN_COMMAND_H
#define RUN_COMMAND_H

#include "../include/console.h"
#include "command.h"

/**
 * Run a command, and show the messages of liblogger on stderr meanwhile.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_input *input
 *   The values, and which messages the user wants.
 *
 * @return enum console_exit_code
 *   How the command ended. CONSOLE_FAILURE, after an error, when the logger can't take the
 *   messages; the command then didn't run.
 */
enum console_exit_code console_internal_run_command(struct console *console, const struct console_command *command, const struct console_input *input);

#endif // RUN_COMMAND_H
