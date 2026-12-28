/**
 * @file run_command.h
 * @brief Run one command with its checked values.
 */

#ifndef RUN_COMMAND_H
#define RUN_COMMAND_H

#include "../include/console.h"
#include "command.h"

/**
 * Run a command, and show the messages of liblogger on stderr meanwhile.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_input *input
 *   The values, and which messages the user wants.
 *
 * @return int
 *   One of enum console_exit_code. CONSOLE_FAILURE, after an error, when the logger
 *   can't take the messages; the command then didn't run.
 */
int console_internal_run_command(struct console *console, const struct console_command *command, const struct console_input *input);

#endif // RUN_COMMAND_H
