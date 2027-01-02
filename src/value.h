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
 * @file value.h
 * @brief Turn a text into a checked value, and say what a value must be.
 */

#ifndef VALUE_H
#define VALUE_H

#include "command.h"
#include "writer.h"

/**
 * What came of reading a value. Only one that the item takes is 0.
 */
enum console_value_status {

  /**
   * The item takes it.
   */
  CONSOLE_VALUE_READ = 0,

  /**
   * It is no number or none of the words, stands outside of the limits, or is empty.
   */
  CONSOLE_VALUE_WRONG,

  /**
   * It is a number that its type can't hold: larger than the largest size_t, farther from 0 than
   * the largest double, or so close to 0 that a double would become 0.
   */
  CONSOLE_VALUE_OUT_OF_RANGE,

  /**
   * There is no memory left to read it, so nobody knows whether the item takes it.
   */
  CONSOLE_VALUE_NO_MEMORY,
};

/**
 * Read a value, and check it.
 *
 * @param const struct console_item *item
 *   The option or argument it is for; not a flag.
 * @param const char *text
 *   The value as it was written.
 * @param struct console_value *value_out
 *   Receives the value. It keeps the text, which isn't copied.
 *
 * @return enum console_value_status
 *   CONSOLE_VALUE_READ, which is 0, on success; otherwise the reason why not.
 */
enum console_value_status console_internal_value_read(const struct console_item *item, const char *text, struct console_value *value_out);

/**
 * Write what a value must be, such as "a whole number from 1 to 20000".
 *
 * @param struct console_writer *writer
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option or argument; not a flag.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was. When its type can't hold it, the
 *   text says so.
 */
void console_internal_value_describe(struct console_writer *writer, const struct console_item *item, enum console_value_status status);

#endif // VALUE_H
