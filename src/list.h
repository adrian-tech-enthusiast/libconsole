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
 * @file list.h
 * @brief A list of pointers that grows.
 */

#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <stddef.h>

/**
 * A list of pointers. The list owns its block, and not what the pointers show.
 */
struct console_list {

  /**
   * The pointers, count of them; NULL when the list is new.
   *
   * @var void **elements.
   */
  void **elements;

  /**
   * The number of pointers.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The number of pointers there is room for.
   *
   * @var size_t capacity.
   */
  size_t capacity;
};

/**
 * Prepare a list that has no pointers yet.
 *
 * @param struct console_list *list
 *   The list.
 */
void console_internal_list_init(struct console_list *list);

/**
 * Add a pointer at the end of a list.
 *
 * @param struct console_list *list
 *   The list.
 * @param void *element
 *   The pointer.
 *
 * @return bool
 *   true on success; false when there is no memory left.
 */
bool console_internal_list_add(struct console_list *list, void *element);

#endif // LIST_H
