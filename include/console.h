/**
 * @file console.h
 * @brief The console of a command-line program.
 */
#ifndef CONSOLE_H
#define CONSOLE_H

/**
 * A program: its name and its version.
 */
struct console;

/**
 * Create a console.
 *
 * @param const char *name
 *   The program's name. Not empty.
 * @param const char *version
 *   The program's version. Not empty.
 *
 * @return struct console*
 *   The console, which console_destroy() frees; NULL when a text is NULL or
 *   empty, or there is no memory left.
 */
struct console *console_create(const char *name, const char *version);

/**
 * Free a console.
 *
 * @param struct console *console
 *   The console, or NULL.
 */
void console_destroy(struct console *console);

#endif // CONSOLE_H
