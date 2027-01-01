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
 * @file needs.c
 * @brief Connect each option with the one that it needs, before a run: then everything is
 *   described.
 */

#include <stdbool.h>
#include <string.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "needs.h"

/**
 * Connect an option with the one that it needs, or keep the mistake in its need.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param struct console_item *item
 *   The option, or an argument, which needs nothing.
 *
 * @return bool
 *   true when it is right, or needs nothing; false after a mistake.
 */
static bool connect_need(const struct console_command *command, struct console_item *item) {
  if (item->needed_name == NULL) {
    return true;
  }
  size_t length = strlen(item->needed_name);
  const struct console_item *needed_item = console_internal_find_item(command, item->needed_name, length);
  if (needed_item == NULL) {
    console_internal_keep_item_mistake(command, item->needed_name, "isn't described.", NULL);
    return false;
  }
  if (needed_item == item || needed_item->role == CONSOLE_ROLE_ARGUMENT) {
    console_internal_keep_item_mistake(command, item->name, "can't need", item->needed_name);
    return false;
  }
  item->needed_item = needed_item;
  return true;
}

/**
 * Connect the options of one command with those that they need, up to the first mistake.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 *
 * @return bool
 *   true when all of them are right; false after a mistake.
 */
static bool connect_command(const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    struct console_item *item = console_internal_get_item(command, i);
    if (!connect_need(command, item)) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
void console_internal_connect_needs(const struct console *console) {
  if (console->mistake[0] != '\0') {
    return;
  }
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    if (!connect_command(command)) {
      return;
    }
  }
}
