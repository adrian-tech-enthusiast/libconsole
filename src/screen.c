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
 * @file screen.c
 * @brief Show the messages of liblogger on stderr while a command runs.
 */

#include <stdbool.h>
#include <stdio.h>
#include "screen.h"

/** {@inheritdoc} */
void console_internal_screen_init(struct console_screen *screen) {
  screen->stream = (struct logger_stream){.stream = stderr, .form = LOGGER_SHORT, .write_time = NULL};
  screen->destination = logger_stream_destination(&screen->stream, LOGGER_NOTICE);
  screen->is_on = false;
}

/** {@inheritdoc} */
bool console_internal_screen_set(struct console_screen *screen, bool is_on, enum logger_level lowest_level) {
  // The logger reads the destination as long as it has it, so it can't change then.
  if (screen->is_on && logger_remove_destination(&screen->destination) != 0) {
    return false;
  }
  screen->is_on = false;
  screen->destination.lowest_level = lowest_level;
  if (!is_on) {
    return true;
  }
  screen->is_on = (logger_add_destination(&screen->destination) == 0);
  return screen->is_on;
}
