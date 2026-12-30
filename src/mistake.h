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
 * @file mistake.h
 * @brief What the program did wrong, in its description or while a command runs. What the user
 *   did wrong is in refusal.h.
 *
 * console_run() reports a mistake of the description, and only the first one is kept. So each
 * console_internal_keep_...() function needs a console without a mistake. A mistake while a
 * command runs is reported at once.
 *
 * A name of the program can have any length. A mistake shows at most 80 bytes of it, and three
 * dots, so that what is wrong always has its room behind it.
 */

#ifndef MISTAKE_H
#define MISTAKE_H

#include "../include/console.h"

/**
 * The room for a mistake. The longest one has 260 bytes: a command and an option with names of 63
 * letters, and a value that is cut.
 */
#define CONSOLE_MISTAKE_SIZE 320

/**
 * Keep a mistake that belongs to no command. console_run() reports it.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *text
 *   The mistake: a short text of the library.
 */
void console_internal_keep_mistake(struct console *console, const char *text);

/**
 * Keep a mistake in the description of a command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *text
 *   What is wrong with it, after the name.
 */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text);

/**
 * Keep a mistake about an option or argument of a command.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The name that the mistake is about.
 * @param const char *text
 *   What is wrong with it, after the name.
 * @param const char *value
 *   What else the mistake is about, which is quoted at its end; NULL for nothing.
 */
void console_internal_keep_item_mistake(const struct console_command *command, const char *name, const char *text, const char *value);

/**
 * Write an error in one line. The run of the command that runs now ends in
 * CONSOLE_FAILURE then.
 *
 * @param struct console *console
 *   The console.
 * @param const char *error
 *   What is wrong, without "Error: " in front.
 */
void console_internal_fail_command(struct console *console, const char *error);

/**
 * Report a mistake of the program at once. While a command runs, the error names
 * it, and the run ends in CONSOLE_FAILURE.
 *
 * @param struct console *console
 *   The console.
 * @param const char *mistake
 *   What was done, such as "freed its own console.".
 */
void console_internal_report_mistake(struct console *console, const char *mistake);

/**
 * Report at once that something of the program has a problem, as console_internal_report_mistake()
 * does.
 *
 * @param struct console *console
 *   The console.
 * @param const char *thing
 *   What was done, such as "printed a result".
 * @param const char *problem
 *   What is wrong with it, such as "that is NULL".
 */
void console_internal_report_problem(struct console *console, const char *thing, const char *problem);

/**
 * Report that a command asked for something it doesn't have. The run then ends in
 * CONSOLE_FAILURE.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *name
 *   The name it asked for.
 * @param const char *text
 *   What is wrong with it, after the name.
 */
void console_internal_report_wrong_question(const struct console_command *command, const char *name, const char *text);

#endif // MISTAKE_H
