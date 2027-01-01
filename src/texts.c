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
 * @file texts.c
 * @brief Count the texts of a list that ends with NULL.
 */

#include <stddef.h>
#include "texts.h"

/** {@inheritdoc} */
size_t console_internal_count_texts(const char *const *texts) {
  if (texts == NULL) {
    return 0;
  }
  size_t count = 0;
  while (texts[count] != NULL) {
    count++;
  }
  return count;
}
