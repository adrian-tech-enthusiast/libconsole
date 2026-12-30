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
 * @file describe_unit_tests.h
 * @brief Test what a program can describe, and each mistake of a description.
 */

#ifndef DESCRIBE_UNIT_TESTS_H
#define DESCRIBE_UNIT_TESTS_H

/**
 * Run the unit tests of the functions that describe a program: each mistake in
 * a description, and what is copied.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_describe_unit_tests(void);

#endif // DESCRIBE_UNIT_TESTS_H
