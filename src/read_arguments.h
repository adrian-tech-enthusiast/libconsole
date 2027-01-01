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
 * @file read_arguments.h
 * @brief Read what follows a command's name, one argument after another.
 */

#ifndef READ_ARGUMENTS_H
#define READ_ARGUMENTS_H

#include <stdbool.h>
#include <stddef.h>
#include <logger.h>
#include "command.h"
#include "refusal.h"

/**
 * A command line while it is read.
 */
struct console_parser {

  /**
   * The command.
   *
   * @var const struct console_command *command.
   */
  const struct console_command *command;

  /**
   * What follows the command's name.
   *
   * @var char *const *arguments.
   */
  char *const *arguments;

  /**
   * The number of arguments.
   *
   * @var size_t argument_count.
   */
  size_t argument_count;

  /**
   * The next argument to read.
   *
   * @var size_t position.
   */
  size_t position;

  /**
   * true behind "--": what follows are arguments, whatever they look like (POSIX, section
   * 12.2, guideline 10).
   *
   * @var bool are_options_over.
   */
  bool are_options_over;

  /**
   * The values so far, in the order they were given. There is room for one from
   * each argument.
   *
   * @var struct console_value *values.
   */
  struct console_value *values;

  /**
   * The number of values so far.
   *
   * @var size_t value_count.
   */
  size_t value_count;

  /**
   * The place in the command's list from which the next argument without a name is
   * searched.
   *
   * @var size_t next_item.
   */
  size_t next_item;

  /**
   * The reason when the command line is refused.
   *
   * @var struct console_refusal *refusal.
   */
  struct console_refusal *refusal;

  /**
   * The least important message to show, by the last --quiet or --verbose so far.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;

  /**
   * true when a value couldn't be read because there is no memory left: the command line
   * isn't refused then.
   *
   * @var bool is_memory_missing.
   */
  bool is_memory_missing;
};

/**
 * Tell whether an argument of the command line looks like an option.
 *
 * @param const char *argument
 *   The argument.
 *
 * @return bool
 *   true when it begins with a hyphen. false for a hyphen alone: many programs take it for
 *   stdin (POSIX, section 12.2, guideline 13).
 */
bool console_internal_is_option(const char *argument);

/**
 * Read every argument that follows a command's name: each one becomes a value, or the
 * command line is refused. What the command needs and didn't get is seen only afterwards, in
 * parse.c.
 *
 * @param struct console_parser *parser
 *   The parser, at its first argument and with its room for values.
 *
 * @return bool
 *   true on success; false when one is refused, or there is no memory left to read it.
 */
bool console_internal_read_arguments(struct console_parser *parser);

#endif // READ_ARGUMENTS_H
