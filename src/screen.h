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
#include <stdio.h>
#include <logger.h>

/**
 * What the messages of liblogger do on a stream: nothing, or they are shown down to a level.
 */
struct console_screen {

  /**
   * The stream.
   *
   * @var FILE *stream.
   */
  FILE *stream;

  /**
   * The least important level that is shown while it is on. While it is off, the one that a command
   * line asks for with neither --quiet nor --verbose.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;

  /**
   * true while the logger has the stream from this console. false also when the program gave it
   * to the logger itself.
   *
   * @var bool is_on.
   */
  bool is_on;
};

/**
 * Show the messages on a screen, also when it shows others already. A run does it before its
 * command.
 *
 * When the program gave this stream to the logger itself, the messages are there already, down to
 * the level that the program chose. Then nothing is added, so that none comes twice.
 *
 * @param struct console_screen *screen
 *   The screen.
 * @param enum logger_level lowest_level
 *   The least important level that is shown.
 *
 * @return bool
 *   true when they are shown. false when the logger has no place for the stream, and the screen is
 *   off; or when a destination of the logger runs this, and the screen stays as it was.
 */
bool console_internal_screen_show(struct console_screen *screen, enum logger_level lowest_level);

/**
 * Put a screen back to what it was before the run. So a run inside a run gives the outer one its
 * screen back.
 *
 * When the logger refuses that, messages are missing or shown too long. The command has run then,
 * and nobody can do anything about it.
 *
 * @param struct console_screen *screen
 *   The screen.
 * @param const struct console_screen *earlier_screen
 *   A copy of it from before the run.
 */
void console_internal_screen_restore(struct console_screen *screen, const struct console_screen *earlier_screen);

#endif // SCREEN_H
