/**
 * @file help.h
 * @brief Write the help, the version and the usage lines from what the program has
 *   described.
 */

#ifndef HELP_H
#define HELP_H

#include <stdio.h>
#include "../include/console.h"

/**
 * Write how to use a command, or the program, in one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL for the program.
 */
void console_internal_help_write_usage(FILE *stream, const struct console *console, const struct console_command *command);

/**
 * Write the help of the program: its commands, and how it ends.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
void console_internal_help_write_program(FILE *stream, const struct console *console);

/**
 * Write the help of a command: its options and arguments.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
void console_internal_help_write_command(FILE *stream, const struct console_command *command);

/**
 * Write the program's name and version in one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
void console_internal_help_write_version(FILE *stream, const struct console *console);

#endif // HELP_H
