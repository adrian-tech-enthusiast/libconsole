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
 * @file texts.h
 * @brief Count the texts of a list that ends with NULL.
 */

#ifndef TEXTS_H
#define TEXTS_H

#include <stddef.h>

/**
 * Count the texts of a list.
 *
 * @param const char *const *texts
 *   The list, which ends with NULL. Or NULL, which has no texts.
 *
 * @return size_t
 *   How many texts stand in front of the first NULL.
 */
size_t console_internal_count_texts(const char *const *texts);

#endif // TEXTS_H
