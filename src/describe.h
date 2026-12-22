/**
 * @file describe.h
 * @brief Find and free what a program has described.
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
struct console_command *console_find_command(const struct console *console, const char *name);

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
struct console_item *console_find_item(const struct console_command *command, const char *name, size_t length);

/**
 * Free a command, with its options and arguments.
 *
 * @param struct console_command *command
 *   The command.
 */
void console_command_destroy(struct console_command *command);

#endif // DESCRIBE_H
