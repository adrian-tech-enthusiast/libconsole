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
 * @file main.c
 * @brief The test program: it runs the tests of each file, and counts the memory blocks.
 */

#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "closest_unit_tests.h"
#include "console_unit_tests.h"
#include "describe_unit_tests.h"
#include "failed_write_unit_tests.h"
#include "help_unit_tests.h"
#include "input_unit_tests.h"
#include "list_unit_tests.h"
#include "messages_unit_tests.h"
#include "print_unit_tests.h"
#include "random_unit_tests.h"
#include "run_unit_tests.h"
#include "running_unit_tests.h"
#include "table_unit_tests.h"
#include "value_unit_tests.h"

/**
 * The tests of each file.
 */
static const struct unit_test_group groups[] = {
  {"a console", run_console_unit_tests},
  {"descriptions", run_describe_unit_tests},
  {"command lines", run_run_unit_tests},
  {"a command that runs", run_running_unit_tests},
  {"the help", run_help_unit_tests},
  {"the closest name", run_closest_unit_tests},
  {"numbers", run_value_unit_tests},
  {"the questions of a command", run_input_unit_tests},
  {"results", run_print_unit_tests},
  {"tables", run_table_unit_tests},
  {"a write that failed", run_failed_write_unit_tests},
  {"messages", run_messages_unit_tests},
  {"random command lines", run_random_unit_tests},
  {"the list", run_list_unit_tests},
  {"missing memory", run_allocation_unit_tests},
};

/**
 * Run every group of tests. None may leave a block of memory.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  if (allocator_counter_install(counter) != 0) {
    (void)unit_test_report("the counter", 0, "it stands before malloc()");
    return EXIT_FAILURE;
  }
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  return unit_test_run_groups(groups, group_count, allocator_counter_blocks_of_context, counter);
}
