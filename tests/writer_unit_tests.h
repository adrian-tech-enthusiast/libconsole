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
 * @file writer_unit_tests.h
 * @brief Test that an error leaves in one piece.
 */

#ifndef WRITER_UNIT_TESTS_H
#define WRITER_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests of the writer, and count the writes of each kind of error.
 *
 * @return size_t
 *   The number of checks that failed.
 */
size_t run_writer_unit_tests(void);

#endif // WRITER_UNIT_TESTS_H
