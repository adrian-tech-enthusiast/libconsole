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
#include <logger.h>
#include <str_rule_exceptions.h>
#include "command.h"
#include "console_fields.h"
#include "input.h"
#include "mistake.h"
#include "output.h"
#include "run_command.h"
#include "screen.h"

/**
 * Report a command that gave back a number of its own.
 *
 * @param struct console *console
 *   The console, whose command still counts as running.
 * @param enum console_exit_code exit_code
 *   What the command gave back. It can be a number that the enum doesn't have.
 */
static void check_exit_code(struct console *console, enum console_exit_code exit_code) {
  bool is_known = exit_code == CONSOLE_SUCCESS || exit_code == CONSOLE_FAILURE || exit_code == CONSOLE_INVALID;
  if (!is_known) {
    char mistake[CONSOLE_MISTAKE_SIZE];

    // It fits: a number has at most 11 characters.
    str_format_text(mistake, sizeof(mistake), "returned %d, which isn't a value of enum console_exit_code.", (int)exit_code);
    console_internal_report_mistake(console, mistake);
  }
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
  check_exit_code(console, answer);
  enum console_exit_code exit_code = console->has_command_mistake ? CONSOLE_FAILURE : answer;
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
  str_format_text(text, sizeof(text), "the logger can't take the messages: it has %d destinations, or one of them started this run.", LOGGER_DESTINATION_LIMIT);
  console_internal_write_error(console->error_output, text);
}

/** {@inheritdoc} */
enum console_exit_code console_internal_run_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // In a run inside a run, the screen shows what the outer command line asks for.
  const struct console_screen outer_screen = console->screen;
  enum console_exit_code exit_code = CONSOLE_FAILURE;
  if (console_internal_screen_show(&console->screen, input->lowest_level)) {
    exit_code = call_command(console, command, input);
  } else {
    write_logger_error(console);
  }
  console_internal_screen_restore(&console->screen, &outer_screen);
  return exit_code;
}
