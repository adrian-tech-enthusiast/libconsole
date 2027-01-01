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
 * @file print_unit_tests.h
 * @brief Test the results that a command prints.
 */

#ifndef PRINT_UNIT_TESTS_H
#define PRINT_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests of the results that a command prints.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_print_unit_tests(void);

#endif // PRINT_UNIT_TESTS_H
