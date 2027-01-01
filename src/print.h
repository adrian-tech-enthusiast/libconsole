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
 * @file print.h
 * @brief Find what is wrong with a text that the program prints.
 */

#ifndef PRINT_H
#define PRINT_H

#include <stdarg.h>
#include <stddef.h>

/**
 * Check a text that the program gives.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return const char*
 *   NULL when it is there; otherwise what is wrong: "that is NULL".
 */
const char* console_internal_find_text_problem(const char *text);

/**
 * Check a format and its values, and write nothing.
 *
 * @param const char *format
 *   The format, as printf() takes it, or NULL.
 * @param va_list values
 *   Its values. Afterwards they are used up, and the caller ends them.
 * @param size_t *length_out
 *   Receives the length of the text that they give, when nothing is wrong.
 *
 * @return const char*
 *   NULL when they give a text; otherwise what is wrong: "that is NULL", or "that couldn't be
 *   written as a text".
 */
const char* console_internal_find_format_problem(const char *format, va_list values, size_t *length_out);

#endif // PRINT_H
