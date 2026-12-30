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
 * @file run_unit_tests.h
 * @brief Test what each command line does, and how a run ends.
 */

#ifndef RUN_UNIT_TESTS_H
#define RUN_UNIT_TESTS_H

/**
 * Run the unit tests of console_run(): what a command gets from each command
 * line, the lines that are refused, and how a run ends.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_run_unit_tests(void);

#endif // RUN_UNIT_TESTS_H
