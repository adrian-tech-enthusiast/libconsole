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
 * @file list.c
 * @brief A list of pointers that grows.
 */

#include <stdbool.h>
#include <allocator.h>
#include "list.h"

/** {@inheritdoc} */
void console_internal_list_init(struct console_list *list) {
  list->elements = NULL;
  list->count = 0;
  list->capacity = 0;
}

/** {@inheritdoc} */
bool console_internal_list_add(struct console_list *list, void *element) {
  void **elements = allocator_make_room(list->elements, list->count, &list->capacity, sizeof(void *));
  if (elements == NULL) {
    return false;
  }
  list->elements = elements;
  list->elements[list->count] = element;
  list->count++;
  return true;
}
