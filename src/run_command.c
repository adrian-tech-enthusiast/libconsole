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
 * @file run_command.c
 * @brief Run one command: show the messages of liblogger meanwhile, keep a run inside a run
 *   apart, and work out the exit code. That a command runs, and with which values, was
 *   decided in run.c.
 */

#include <stdbool.h>
#include <stdio.h>
#include <logger.h>
#include "command.h"
#include "console_fields.h"
#include "input.h"
#include "output.h"
#include "run_command.h"
#include "screen.h"

/**
 * Work out how a run ends from what its command gave back.
 *
 * @param enum console_exit_code exit_code
 *   What the command gave back. It can be a number that the enum doesn't have.
 * @param bool has_mistake
 *   true when the command asked for something it doesn't have, or described something.
 *
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code find_exit_code(enum console_exit_code exit_code, bool has_mistake) {
  bool is_known = exit_code == CONSOLE_SUCCESS || exit_code == CONSOLE_INVALID;
  return (is_known && !has_mistake) ? exit_code : CONSOLE_FAILURE;
}

/**
 * Run a command with its checked values.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_input *input
 *   The values.
 *
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code call_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // This can be a run inside a run. What the outer command has comes back after it.
  const struct console_command *outer_command = console->running_command;
  bool has_outer_mistake = console->has_command_mistake;
  console->running_command = command;
  console->has_command_mistake = false;
  enum console_exit_code answer = command->run(console, input, command->context);
  enum console_exit_code exit_code = find_exit_code(answer, console->has_command_mistake);
  console->running_command = outer_command;
  console->has_command_mistake = has_outer_mistake;
  return exit_code;
}

/**
 * Write that the logger can't show the messages of a command.
 *
 * @param const struct console *console
 *   The console.
 */
static void write_logger_error(const struct console *console) {
  char text[CONSOLE_MISTAKE_SIZE];

  // It fits: the text has about 90 characters.
  (void)snprintf(text, sizeof(text), "the logger can't take the messages: it has %d destinations, or one of them started this run.", LOGGER_DESTINATION_LIMIT);
  console_internal_write_error(console->error_output, text);
}

/** {@inheritdoc} */
enum console_exit_code console_internal_run_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // In a run inside a run, the screen shows what the outer command line asks for.
  bool is_outer_on = console->screen.is_on;
  enum logger_level outer_level = console->screen.destination.lowest_level;
  enum console_exit_code exit_code = CONSOLE_FAILURE;
  if (console_internal_screen_set(&console->screen, true, input->lowest_level)) {
    exit_code = call_command(console, command, input);
  } else {
    write_logger_error(console);
  }

  // When the logger refuses this, messages are missing or shown too long. The command has run,
  // and its exit code stays.
  (void)console_internal_screen_set(&console->screen, is_outer_on, outer_level);
  return exit_code;
}
