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
 * Check a text that the program gives with the result of snprintf().
 *
 * @param const char *text
 *   The text, or NULL.
 * @param int length
 *   The result.
 *
 * @return const char*
 *   NULL when the text is whole and has this length; otherwise what is wrong, such as "that was
 *   cut off".
 */
const char* console_internal_find_formatted_problem(const char *text, int length);

#endif // PRINT_H
