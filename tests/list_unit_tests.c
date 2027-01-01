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
 * @file list_unit_tests.c
 * @brief Test the list of pointers.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "../src/list.h"
#include "list_unit_tests.h"

/**
 * The elements of the list that grows: more than the first rooms together.
 */
#define ELEMENT_COUNT 1000

/**
 * What the elements point to.
 */
static int numbers[ELEMENT_COUNT];

/**
 * Add many elements to a list.
 *
 * @param struct console_list *list
 *   The list, which is empty.
 *
 * @return bool
 *   true when it took all of them, and has them in their order; otherwise false.
 */
static bool fill_list(struct console_list *list) {
  bool is_right = true;
  for (size_t i = 0; i < ELEMENT_COUNT; i++) {
    is_right = console_internal_list_add(list, &numbers[i]) && is_right;
  }
  is_right = is_right && list->count == ELEMENT_COUNT && list->capacity >= list->count;
  for (size_t i = 0; i < list->count; i++) {
    is_right = is_right && list->elements[i] == &numbers[i];
  }
  return is_right;
}

/**
 * Check that a list grows, keeps its order, and is as before when it can't grow.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_list(void) {
  struct console_list list;
  console_internal_list_init(&list);
  bool is_right = fill_list(&list);
  size_t failures = unit_test_report("console_internal_list_add()", "a list that grows", is_right);

  size_t capacity = list.capacity;
  list.count = capacity;
  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_from(counter, 1);
  bool is_added = console_internal_list_add(&list, numbers);
  allocator_counter_fail_none(counter);
  bool is_kept = list.count == capacity && list.capacity == capacity && list.elements[0] == &numbers[0];
  failures += unit_test_report("console_internal_list_add()", "a list that can't grow", !is_added && is_kept);
  allocator_free(list.elements);
  return failures;
}

/**
 * Check that a list doesn't grow over the largest block there can be.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_largest_list(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  struct console_list list;
  console_internal_list_init(&list);

  // Twice this number of pointers is more than SIZE_MAX bytes.
  list.capacity = (SIZE_MAX / sizeof(void *) / 2) + 1;
  list.count = list.capacity;
  size_t earlier_call_count = allocator_counter_calls(counter);
  bool is_added = console_internal_list_add(&list, numbers);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  bool is_kept = list.elements == NULL && list.count == list.capacity;
  return unit_test_report("console_internal_list_add()", "twice the room is above SIZE_MAX", !is_added && call_count == 0 && is_kept);
}

/** {@inheritdoc} */
size_t run_list_unit_tests(void) {
  size_t failures = check_list();
  failures += check_largest_list();
  return failures;
}
