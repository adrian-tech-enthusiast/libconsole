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
 * @file value_unit_tests.h
 * @brief Test which texts are a number, and what an option says about the others.
 */

#ifndef VALUE_UNIT_TESTS_H
#define VALUE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests of the numbers: which texts are one, both sides of each
 * limit, and how a refusal shows the limits, also in languages with another
 * decimal sign.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_value_unit_tests(void);

#endif // VALUE_UNIT_TESTS_H
