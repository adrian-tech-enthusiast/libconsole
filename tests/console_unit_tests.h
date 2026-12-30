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
 * @file console_unit_tests.h
 * @brief Test how a console is made and freed.
 */

#ifndef CONSOLE_UNIT_TESTS_H
#define CONSOLE_UNIT_TESTS_H

/**
 * Run the unit tests of console_create() and console_destroy(): the copies of
 * the two texts, and each refusal.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_console_unit_tests(void);

#endif // CONSOLE_UNIT_TESTS_H
