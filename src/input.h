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
 * @file input.h
 * @brief The values of one command line, as parse.c puts them together and a command asks for
 *   them.
 */

#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>
#include <logger.h>
#include "../include/console.h"
#include "command.h"

/**
 * The values of one command line. The texts belong to the command line.
 */
struct console_input {

  /**
   * The command they are for.
   *
   * @var const struct console_command *command.
   */
  const struct console_command *command;

  /**
   * The values, the ones of one item after another. Those of one item are in
   * the order they were given.
   *
   * @var struct console_value *values.
   */
  struct console_value *values;

  /**
   * Where the values of each item start. One more number follows the last item,
   * so the values of item i end where those of item i + 1 start.
   *
   * @var size_t *starts.
   */
  size_t *starts;

  /**
   * The least important message that is shown while the command runs.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;
};

/**
 * Count the values of an option or argument. A default isn't one of them.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_item *item
 *   The option or argument, of the same command.
 *
 * @return size_t
 *   How many times it was given.
 */
size_t console_internal_count_values(const struct console_input *input, const struct console_item *item);

/**
 * Free the values of an input, but not the input.
 *
 * @param struct console_input *input
 *   The input.
 */
void console_internal_input_clear(struct console_input *input);

#endif // INPUT_H
