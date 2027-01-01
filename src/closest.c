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
 * @file closest.c
 * @brief Find the name that a user probably meant.
 */

#include <string.h>
#include <num.h>
#include <str.h>
#include "closest.h"
#include "command.h"
#include "console_fields.h"
#include "library_options.h"

/**
 * The most letters that may be wrong in a long name.
 */
#define MAX_CHANGE_COUNT 3

/** {@inheritdoc} */
void console_internal_closest_start(struct console_closest *closest, const char *text, size_t length) {
  size_t hyphen_count = strspn(text, "-");
  closest->text = text + hyphen_count;
  closest->length = length - hyphen_count;
  closest->name = NULL;
  closest->change_limit = num_smaller_size(closest->length / 2, MAX_CHANGE_COUNT) + 1;
}

/** {@inheritdoc} */
void console_internal_closest_compare(struct console_closest *closest, const char *name) {
  // A longer name is refused when it is described, so the counts have room for each one.
  size_t counts[CONSOLE_MAX_NAME_LENGTH + 1];
  size_t change_count = str_count_edits(closest->text, closest->length, name, counts, CONSOLE_MAX_NAME_LENGTH + 1);
  if (change_count < closest->change_limit) {
    closest->name = name;
    closest->change_limit = change_count;
  }
}

/** {@inheritdoc} */
const char* console_internal_find_closest_command(const struct console *console, const char *name, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, name, length);
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    console_internal_closest_compare(&closest, command->name);
  }
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  return closest.name;
}

/** {@inheritdoc} */
const char* console_internal_find_closest_option(const struct console_command *command, const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_OPTION) {
      console_internal_closest_compare(&closest, item->name);
    }
  }
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].is_of_every_command) {
      console_internal_closest_compare(&closest, options[i].name);
    }
  }
  return closest.name;
}

/** {@inheritdoc} */
const char* console_internal_find_closest_first_option(const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].replaces_command) {
      console_internal_closest_compare(&closest, options[i].name);
    }
  }
  return closest.name;
}
