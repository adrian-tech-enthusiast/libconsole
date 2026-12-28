/**
 * @file mistake.h
 * @brief What the program did wrong, in its description or while a command runs. What the user
 *   did wrong is in refusal.h.
 *
 * console_run() reports a mistake of the description, and only the first one is kept. So each
 * console_internal_keep_...() function needs a console without a mistake. A mistake while a
 * command runs is reported at once.
 */

#ifndef MISTAKE_H
#define MISTAKE_H

#include "../include/console.h"

/**
 * The room for a mistake. A longer one is cut.
 */
#define CONSOLE_MISTAKE_SIZE 256

/**
 * Keep a mistake that belongs to no command. console_run() reports it.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *text
 *   The mistake.
 */
void console_internal_keep_mistake(struct console *console, const char *text);

/**
 * Keep a mistake in the description of a command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name.
 * @param const char *text
 *   The mistake.
 */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text);

/**
 * Keep a mistake about one name of a command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *name
 *   The name that the mistake is about.
 * @param const char *text
 *   What is wrong with it, after the name.
 */
void console_internal_keep_name_mistake(struct console *console, const char *command_name, const char *name, const char *text);

/**
 * Keep a mistake about one name of a command and a second text.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The name that the mistake is about.
 * @param const char *text
 *   What is wrong with it, between the name and the second text.
 * @param const char *second_text
 *   The second text, which is quoted too.
 */
void console_internal_keep_pair_mistake(const struct console_command *command, const char *name, const char *text, const char *second_text);

/**
 * Keep that a command, an option or an argument has a name of the library.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *name
 *   The name that is taken: one of the library's.
 */
void console_internal_keep_taken_name(struct console *console, const char *command_name, const char *name);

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

/**
 * Report that a command asked for a value and gave no name. The run then ends in
 * CONSOLE_FAILURE.
 *
 * @param const struct console_command *command
 *   The command.
 */
void console_internal_report_missing_name(const struct console_command *command);

#endif // MISTAKE_H
