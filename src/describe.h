/**
 * @file describe.h
 * @brief Find and free what a program has described, and tell how often it is given.
 */
#ifndef DESCRIBE_H
#define DESCRIBE_H

#include "structs.h"

/**
 * Find a command by its name.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   The name.
 *
 * @return struct console_command*
 *   The command; NULL when there is none with this name.
 */
struct console_command* console_internal_find_command(const struct console *console, const char *name);

/**
 * Find an option or argument by its name.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *name
 *   The name, without hyphens. It needs no zero byte at its end.
 * @param size_t length
 *   The length of the name.
 *
 * @return struct console_item*
 *   The option or argument; NULL when there is none with this name.
 */
struct console_item* console_internal_find_item(const struct console_command *command, const char *name, size_t length);

/**
 * Find the option of a command that an argument of the command line names.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *text
 *   The argument, which begins with a hyphen and has another character behind it.
 * @param size_t length
 *   The length of the name, with the hyphens.
 *
 * @return const struct console_item*
 *   The option; NULL when the command describes none with this name.
 */
const struct console_item* console_internal_find_option(const struct console_command *command, const char *text, size_t length);

/**
 * Connect each option with the one that it needs. An option can need one that is described
 * after it, so this waits for the run, when everything is described. A need that is wrong
 * is kept as the mistake of the description, unless there is one already.
 *
 * @param struct console *console
 *   The console.
 */
void console_internal_connect_needs(struct console *console);

/**
 * Tell whether an option or argument must be given.
 *
 * @param enum console_use use
 *   How many times it is given.
 *
 * @return int
 *   1 when it must; otherwise 0.
 */
int console_internal_is_required(enum console_use use);

/**
 * Tell whether an option or argument can be given more than once, each time with a
 * value of its own.
 *
 * @param enum console_use use
 *   How many times it is given.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
int console_internal_is_repeated(enum console_use use);

/**
 * Free a command, with its options and arguments.
 *
 * @param struct console_command *command
 *   The command.
 */
void console_internal_command_destroy(struct console_command *command);

#endif // DESCRIBE_H
