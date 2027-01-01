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
 * @file parse.h
 * @brief Turn a command line into the values that a command gets.
 */

#ifndef PARSE_H
#define PARSE_H

#include <stddef.h>
#include "command.h"
#include "input.h"
#include "refusal.h"

/**
 * What a command line is.
 */
enum console_parse_result {

  /**
   * It is right, and its values are there.
   */
  CONSOLE_PARSE_DONE,

  /**
   * It is refused.
   */
  CONSOLE_PARSE_REFUSED,

  /**
   * There is no memory left for its values.
   */
  CONSOLE_PARSE_NO_MEMORY,
};

/**
 * Read the options and arguments of a command, and check them.
 *
 * @param const struct console_command *command
 *   The command.
 * @param char *const *arguments
 *   What follows the command's name on the command line.
 * @param size_t argument_count
 *   The number of arguments.
 * @param struct console_input *input_out
 *   Receives the values when the result is CONSOLE_PARSE_DONE.
 *   console_internal_input_clear() frees them.
 * @param struct console_refusal *refusal_out
 *   Receives the reason when the result is CONSOLE_PARSE_REFUSED.
 *
 * @return enum console_parse_result
 *   What the command line is.
 */
enum console_parse_result console_internal_parse(const struct console_command *command, char *const *arguments, size_t argument_count, struct console_input *input_out, struct console_refusal *refusal_out);

#endif // PARSE_H
