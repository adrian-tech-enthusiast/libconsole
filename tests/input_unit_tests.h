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
 * @file input_unit_tests.h
 * @brief Test how a command asks for its values.
 */

#ifndef INPUT_UNIT_TESTS_H
#define INPUT_UNIT_TESTS_H

/**
 * Run the unit tests of the functions that a command asks for its values:
 * defaults, values given more than once, and questions that are wrong.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_input_unit_tests(void);

#endif // INPUT_UNIT_TESTS_H
