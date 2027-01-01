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
 * @file library_options.h
 * @brief The options that the library has itself, in one table: --help, --quiet, --verbose and
 *   --version. Every file that needs one of them walks it.
 */

#ifndef LIBRARY_OPTIONS_H
#define LIBRARY_OPTIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <logger.h>

/**
 * The number of the library's own options.
 */
#define CONSOLE_LIBRARY_OPTION_COUNT 4

/**
 * An option of the library itself. It takes no value.
 */
struct console_library_option {

  /**
   * Its name, without its two hyphens.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What it does, for the help.
   *
   * @var const char *description.
   */
  const char *description;

  /**
   * true when every command has it, so no option of a command can have its name.
   *
   * @var bool is_of_every_command.
   */
  bool is_of_every_command;

  /**
   * true when it can stand in the place of a command.
   *
   * @var bool replaces_command.
   */
  bool replaces_command;

  /**
   * The least important message that a command shows with it.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;
};

/**
 * Give the library's own options.
 *
 * @return const struct console_library_option*
 *   CONSOLE_LIBRARY_OPTION_COUNT of them, in the order of the help.
 */
const struct console_library_option* console_internal_get_library_options(void);

/**
 * Find the option of the library that the user wrote.
 *
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return const struct console_library_option*
 *   The option; NULL when the library has none with this name.
 */
const struct console_library_option* console_internal_find_library_option(const char *text, size_t length);

#endif // LIBRARY_OPTIONS_H
