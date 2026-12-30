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
 * @file closest.h
 * @brief Find the name that a user probably meant.
 */

#ifndef CLOSEST_H
#define CLOSEST_H

#include <stddef.h>
#include "../include/console.h"

/**
 * A search for the name that is closest to what the user typed.
 */
struct console_closest {

  /**
   * What the user typed, without the hyphens in front.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number of its bytes.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The closest name so far; NULL while none is close.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * A name is closer when it takes fewer changes than this.
   *
   * @var size_t change_limit.
   */
  size_t change_limit;
};

/**
 * Start a search.
 *
 * A name is close when at most half of the letters typed, and never more than
 * three, have to be added, dropped or changed.
 *
 * @param struct console_closest *closest
 *   The search.
 * @param const char *text
 *   What the user typed. Hyphens in front don't count.
 * @param size_t length
 *   The number of its bytes, with those hyphens.
 */
void console_internal_closest_start(struct console_closest *closest, const char *text, size_t length);

/**
 * Compare one more name. Of two that are as close, the first one stays.
 *
 * @param struct console_closest *closest
 *   The search.
 * @param const char *name
 *   The name, without hyphens in front and at most CONSOLE_MAX_NAME_LENGTH
 *   characters long. The search keeps it, and doesn't copy it.
 */
void console_internal_closest_compare(struct console_closest *closest, const char *name);

/**
 * Find the command that the user probably meant.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   What the user wrote.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The command's name; NULL when none is close.
 */
const char* console_internal_find_closest_command(const struct console *console, const char *name, size_t length);

/**
 * Find the option that the user probably meant, among those of the command and those that
 * every command has.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *text
 *   What the user wrote, with the hyphens.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The name without hyphens; NULL when none is close.
 */
const char* console_internal_find_closest_option(const struct console_command *command, const char *text, size_t length);

/**
 * Find the option that the user probably meant in the place of the command. Only some of the
 * library's own can stand there.
 *
 * @param const char *text
 *   What the user wrote, with the hyphens.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The name without hyphens; NULL when none is close.
 */
const char* console_internal_find_closest_first_option(const char *text, size_t length);

#endif // CLOSEST_H
