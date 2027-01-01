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
 * @file description_check.h
 * @brief Find what is wrong with a new command, option or argument.
 */

#ifndef DESCRIPTION_CHECK_H
#define DESCRIPTION_CHECK_H

#include <stdbool.h>
#include "../include/console.h"
#include "command.h"

/**
 * Check a new command, and keep a mistake when it is wrong.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *name
 *   The command's name.
 * @param const char *description
 *   What it does.
 * @param console_command_function run
 *   The function that does it.
 *
 * @return bool
 *   true when it is right; false after a mistake.
 */
bool console_internal_accept_command(struct console *console, const char *name, const char *description, console_command_function run);

/**
 * Check a new option or argument, and keep a mistake when it is wrong.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return bool
 *   true when it is right; false after a mistake.
 */
bool console_internal_accept_item(const struct console_command *command, const struct console_item_description *description);

#endif // DESCRIPTION_CHECK_H
