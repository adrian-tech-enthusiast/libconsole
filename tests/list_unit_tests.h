/**
 * @file list_unit_tests.h
 * @brief Test the list of pointers.
 */

#ifndef LIST_UNIT_TESTS_H
#define LIST_UNIT_TESTS_H

#include <allocator_counter.h>

/**
 * Run the unit tests of a list: one that grows, one that can't, and sizes that
 * no block can have.
 *
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_list_unit_tests(struct allocator_counter *counter);

#endif // LIST_UNIT_TESTS_H
