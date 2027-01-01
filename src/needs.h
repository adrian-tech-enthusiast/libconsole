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
 * @file needs.h
 * @brief Connect each option with the one that it needs.
 */

#ifndef NEEDS_H
#define NEEDS_H

#include "../include/console.h"

/**
 * Connect each option with the one that it needs. An option can need one that is described
 * after it, so this waits for the run, when everything is described. A need that is wrong
 * is kept as the mistake of the description, unless there is one already.
 *
 * @param const struct console *console
 *   The console.
 */
void console_internal_connect_needs(const struct console *console);

#endif // NEEDS_H
