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
 * @file form.h
 * @brief How an option or argument is written in a message and in the help:
 *   --width <n>, <photo>.
 */

#ifndef FORM_H
#define FORM_H

#include "command.h"
#include "writer.h"

/**
 * The parts of the longest form.
 */
#define CONSOLE_FORM_SIZE 5

/**
 * A short text in parts, so that it can be measured and written without a copy.
 */
struct console_form {

  /**
   * The parts, one after another. A part that isn't used is an empty text. They
   * belong to the description.
   *
   * @var const char *parts[CONSOLE_FORM_SIZE].
   */
  const char *parts[CONSOLE_FORM_SIZE];
};

/**
 * Give the form of an option or argument, as the user writes it.
 *
 * @param const struct console_item *item
 *   The option or argument.
 *
 * @return struct console_form
 *   --width <n> for an option with a value, --force for a flag, and <photo> for
 *   an argument.
 */
struct console_form console_internal_form_of_item(const struct console_item *item);

/**
 * Count the characters of a form.
 *
 * @param const struct console_form *form
 *   The form.
 *
 * @return size_t
 *   The number of its bytes, which are its characters: a name and the word for a value are ASCII.
 */
size_t console_internal_form_width(const struct console_form *form);

/**
 * Write a form on one line.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_form *form
 *   The form.
 */
void console_internal_form_write(struct console_writer *writer, const struct console_form *form);

#endif // FORM_H
