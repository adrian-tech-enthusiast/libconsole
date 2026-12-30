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
 * @param int exit_code
 *   What the command gave back. It can be any number.
 * @param int has_mistake
 *   1 when the command asked for something it doesn't have, or described something;
 *   otherwise 0.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int find_exit_code(int exit_code, int has_mistake) {
  int is_known = exit_code == CONSOLE_SUCCESS || exit_code == CONSOLE_INVALID;
  return (is_known != 0 && has_mistake == 0) ? exit_code : CONSOLE_FAILURE;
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
 * @return int
 *   One of enum console_exit_code.
 */
static int call_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // This can be a run inside a run. What the outer command has comes back after it.
  const struct console_command *outer_command = console->running_command;
  int has_outer_mistake = console->has_command_mistake;
  console->running_command = command;
  console->has_command_mistake = 0;
  int answer = command->run(console, input, command->context);
  int exit_code = find_exit_code(answer, console->has_command_mistake);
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
int console_internal_run_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // In a run inside a run, the screen shows what the outer command line asks for.
  int is_outer_on = console->screen.is_on;
  enum logger_level outer_level = console->screen.destination.lowest_level;
  int exit_code = CONSOLE_FAILURE;
  if (console_internal_screen_set(&console->screen, 1, input->lowest_level) == 0) {
    exit_code = call_command(console, command, input);
  } else {
    write_logger_error(console);
  }

  // When the logger refuses this, messages are missing or shown too long. The command has run,
  // and its exit code stays.
  (void)console_internal_screen_set(&console->screen, is_outer_on, outer_level);
  return exit_code;
}
