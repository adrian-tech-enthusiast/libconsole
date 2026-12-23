#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <test.h>
#include "../src/list.h"
#include "list_unit_tests.h"

/**
 * The elements of the list that grows: more than the first rooms together.
 */
#define ELEMENT_COUNT 1000

/**
 * Check that a list grows, keeps its order, and is as before when it can't grow.
 *
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_list(struct allocator_counter *counter) {
  static int numbers[ELEMENT_COUNT];
  struct console_list list;
  console_list_init(&list);
  int status = 0;
  for (size_t i = 0; i < ELEMENT_COUNT; i++) {
    status |= console_list_add(&list, &numbers[i]);
  }
  int is_right = (status == 0) && (list.count == ELEMENT_COUNT) && (list.capacity >= list.count);
  for (size_t i = 0; i < list.count; i++) {
    is_right = (is_right != 0) && (list.elements[i] == &numbers[i]);
  }
  int failures = unit_test_report("console_list_add()", is_right, "a list that grows");

  size_t capacity = list.capacity;
  list.count = capacity;
  allocator_counter_fail_from(counter, 1);
  status = console_list_add(&list, numbers);
  allocator_counter_fail_none(counter);
  int is_kept = (list.count == capacity) && (list.capacity == capacity) && (list.elements[0] == &numbers[0]);
  failures += unit_test_report("console_list_add()", (status == 1) && (is_kept != 0), "a list that can't grow");
  allocator_free(list.elements);
  return failures;
}

/**
 * Check that a list doesn't grow over the largest block there can be.
 *
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_largest_list(struct allocator_counter *counter) {
  int number = 0;
  struct console_list list;
  console_list_init(&list);
  // Twice this number of pointers is more than SIZE_MAX bytes.
  list.capacity = (SIZE_MAX / sizeof(void *) / 2) + 1;
  list.count = list.capacity;
  size_t earlier_call_count = allocator_counter_calls(counter);
  allocator_counter_fail_from(counter, 1);
  int status = console_list_add(&list, &number);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  int failures = unit_test_report("console_list_add()", (status == 1) && (call_count == 0), "twice the room is above SIZE_MAX");
  list.capacity = SIZE_MAX / sizeof(void *) / 2;
  list.count = list.capacity;
  status = console_list_add(&list, &number);
  call_count = allocator_counter_calls(counter) - earlier_call_count;
  allocator_counter_fail_none(counter);
  failures += unit_test_report("console_list_add()", (status == 1) && (call_count == 1), "twice the room just fits");
  return failures;
}

/** {@inheritdoc} */
int run_list_unit_tests(struct allocator_counter *counter) {
  int failures = check_list(counter);
  failures += check_largest_list(counter);
  if (failures > 0) {
    printf("%d checks of the list failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
