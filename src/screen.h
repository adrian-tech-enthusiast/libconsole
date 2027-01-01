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
 * @file screen.h
 * @brief The place on stderr where the messages of liblogger go while a command
 *   runs.
 */

#ifndef SCREEN_H
#define SCREEN_H

#include <stdbool.h>
#include <logger.h>

/**
 * A destination of liblogger that belongs to a console. The logger keeps its
 * address while it is on, so it stays where it is.
 */
struct console_screen {

  /**
   * The stream, and what a line looks like.
   *
   * @var struct logger_stream stream.
   */
  struct logger_stream stream;

  /**
   * What the logger gets. Its level is the least important one that is shown.
   *
   * @var struct logger_destination destination.
   */
  struct logger_destination destination;

  /**
   * true while the logger has it.
   *
   * @var bool is_on.
   */
  bool is_on;
};

/**
 * Make a screen that is off, with the level of a command line that has neither
 * --quiet nor --verbose. It writes to stderr, or where console_internal_set_streams() says.
 *
 * @param struct console_screen *screen
 *   The screen.
 */
void console_internal_screen_init(struct console_screen *screen);

/**
 * Turn a screen on or off, and choose what it shows.
 *
 * A run does it before its command, and again afterwards with what was there
 * before. So a run inside a run gives the outer one its screen back.
 *
 * @param struct console_screen *screen
 *   The screen.
 * @param bool is_on
 *   true to show messages; false for none.
 * @param enum logger_level lowest_level
 *   The least important level that is shown.
 *
 * @return bool
 *   true on success. false when the logger has no place for it, and the screen is off;
 *   or when the logger can't give it back, because one of its destinations runs this,
 *   and the screen stays as it was.
 */
bool console_internal_screen_set(struct console_screen *screen, bool is_on, enum logger_level lowest_level);

#endif // SCREEN_H
