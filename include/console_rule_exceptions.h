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
 * @file console_rule_exceptions.h
 * @brief The two functions of the library that break two rules of its code on purpose:
 *   console_print_text() and console_table_add_text().
 *
 * - The rule: a function has a fixed list of parameters, and each has a type. These two take any
 *   number of values, with "...". C looks at neither their number nor their types.
 * - The rule: all code is C11. These two have an attribute, which isn't. gcc and clang know it, and
 *   compare each value with the format then: a wrong one is a warning of the compiler.
 *
 * The attribute makes the first exception safe. Without the two, each line and each cell with a
 * number in it needs an array, its size, snprintf() and the length that it returned, and each of
 * them can be a wrong one:
 *
 * - console_print_text() prints a line. Without it, most programs take printf(), which says nothing
 *   when the disk is full.
 * - console_table_add_text() adds a cell to a table. It can't be the first one, because a cell
 *   waits until the whole table is there.
 *
 * No other function of the library may do this, and none stands here but these. A program for a
 * compiler that doesn't know the attribute leaves this header out. All of console.h is C11.
 */

#ifndef CONSOLE_RULE_EXCEPTIONS_H
#define CONSOLE_RULE_EXCEPTIONS_H

#include "console.h"

/**
 * Print a result with numbers or other values in it to stdout, as printf() writes them, and end
 * it with a line break:
 *
 *   console_print_text(console, "%zu photos in %.1f seconds.", photo_count, seconds);
 *
 * It does the same as console_print() with the finished text, which can have any length. The
 * values are looked at before the first byte is printed. So a value that printf() can't write,
 * such as a wide character that the language doesn't have, never gives half a line: an error
 * takes its place, as for a text that is NULL.
 *
 * A text that comes from outside is never the format, because it can hold a "%". Take
 * console_print() for it, or the format "%s". A "%s" never gets NULL. A decimal number gets the
 * decimal sign of the language that the program has set.
 *
 * @param struct console *console
 *   The console; NULL does nothing.
 * @param const char *format
 *   The result, with a place for each value, as printf() takes it.
 * @param ...
 *   The values.
 */
__attribute__((format(printf, 2, 3))) void console_print_text(struct console *console, const char *format, ...);

/**
 * Add the next cell of a table, with numbers or other values in it, as printf() writes them:
 *
 *   console_table_add_text(table, "%.1f MB", megabytes);
 *
 * It does the same as console_table_add() with the finished text. What console_print_text() says
 * of its format and its values is true here too. A cell with a value that can't be written is
 * refused, as one that is NULL.
 *
 * @param struct console_table *table
 *   The table; NULL does nothing.
 * @param const char *format
 *   The cell, with a place for each value, as printf() takes it.
 * @param ...
 *   The values.
 */
__attribute__((format(printf, 2, 3))) void console_table_add_text(struct console_table *table, const char *format, ...);

#endif // CONSOLE_RULE_EXCEPTIONS_H
