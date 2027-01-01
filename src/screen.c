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
#include <logger.h>
#include "screen.h"

/**
 * Take a screen off the logger.
 *
 * @param struct console_screen *screen
 *   The screen.
 *
 * @return bool
 *   true when it is off. false when a destination of the logger runs this, and it stays on.
 */
static bool turn_off(struct console_screen *screen) {
  if (screen->is_on && logger_remove_stream(screen->stream) != LOGGER_OK) {
    return false;
  }
  screen->is_on = false;
  return true;
}

/** {@inheritdoc} */
bool console_internal_screen_show(struct console_screen *screen, enum logger_level lowest_level) {
  if (!turn_off(screen)) {
    return false;
  }
  enum logger_status status = logger_add_stream(screen->stream, lowest_level, LOGGER_SHORT);
  screen->is_on = (status == LOGGER_OK);
  screen->lowest_level = lowest_level;
  return status == LOGGER_OK || status == LOGGER_ADDED_ALREADY;
}

/** {@inheritdoc} */
void console_internal_screen_restore(struct console_screen *screen, const struct console_screen *earlier_screen) {
  if (!turn_off(screen)) {
    return;
  }
  screen->lowest_level = earlier_screen->lowest_level;
  if (earlier_screen->is_on) {
    enum logger_status status = logger_add_stream(screen->stream, screen->lowest_level, LOGGER_SHORT);
    screen->is_on = (status == LOGGER_OK);
  }
}
