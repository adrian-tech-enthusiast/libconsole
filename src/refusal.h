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
 * @file refusal.h
 * @brief What the user did wrong, so that the command line is refused. What the program did wrong
 *   is in mistake.h.
 */

#ifndef REFUSAL_H
#define REFUSAL_H

#include "command.h"
#include "value.h"
#include "writer.h"

/**
 * What is wrong with a command line.
 */
enum console_refusal_kind {

  /**
   * It names a command that the program doesn't have.
   */
  CONSOLE_REFUSAL_UNKNOWN_COMMAND,

  /**
   * It names an option that neither the command nor the library has.
   */
  CONSOLE_REFUSAL_UNKNOWN_OPTION,

  /**
   * The same in the place of the command, where "--" is no way out.
   */
  CONSOLE_REFUSAL_UNKNOWN_FIRST_OPTION,

  /**
   * An option of a command, or of every command, stands before the command.
   */
  CONSOLE_REFUSAL_EARLY_OPTION,

  /**
   * An option that stands without a command stands behind one.
   */
  CONSOLE_REFUSAL_LATE_OPTION,

  /**
   * It has one argument too many.
   */
  CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT,

  /**
   * An option has no value after it. When another option stands there that could be its value, the
   * text is that one, and the message says how to write it.
   */
  CONSOLE_REFUSAL_NO_VALUE,

  /**
   * A flag has a value.
   */
  CONSOLE_REFUSAL_FLAG_VALUE,

  /**
   * An option or argument doesn't take its value.
   */
  CONSOLE_REFUSAL_WRONG_VALUE,

  /**
   * An option or argument that must be given isn't.
   */
  CONSOLE_REFUSAL_MISSING,

  /**
   * An option is given without the one it needs.
   */
  CONSOLE_REFUSAL_NEED,
};

/**
 * A refusal. It owns nothing, so it takes no memory to refuse a command line.
 */
struct console_refusal {

  /**
   * What is wrong.
   *
   * @var enum console_refusal_kind kind.
   */
  enum console_refusal_kind kind;

  /**
   * What the user wrote, which belongs to the command line; NULL when the
   * message doesn't quote it.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many bytes of it are quoted.
   *
   * @var size_t text_length.
   */
  size_t text_length;

  /**
   * The option or argument it is about; NULL when it is about none.
   *
   * @var const struct console_item *item.
   */
  const struct console_item *item;

  /**
   * Why the item doesn't take the value, for CONSOLE_REFUSAL_WRONG_VALUE only.
   *
   * @var enum console_value_status value_status.
   */
  enum console_value_status value_status;

  /**
   * The name that the user probably meant, without hyphens; NULL when no name is
   * close to what was written.
   *
   * @var const char *closest_name.
   */
  const char *closest_name;
};

/**
 * Write a refusal in one line, without "Error: " and without a line break.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
void console_internal_refusal_write(struct console_writer *writer, const struct console_refusal *refusal);

#endif // REFUSAL_H
