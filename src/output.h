/**
 * @file output.h
 * @brief Where a console writes, and how an error looks.
 */
#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdio.h>
#include "../include/console.h"

/**
 * The spaces between two columns, in the help and in a table.
 */
#define CONSOLE_COLUMN_GAP 2

/**
 * The error when memory is missing.
 */
#define CONSOLE_NO_MEMORY "there is no memory left."

/**
 * Choose where a console writes. A new one writes to stdout and stderr; a test
 * chooses files that it can read.
 *
 * @param struct console *console
 *   The console.
 * @param FILE *output
 *   Where results go. The caller closes it.
 * @param FILE *error_output
 *   Where errors and messages go. The caller closes it.
 */
void console_internal_set_streams(struct console *console, FILE *output, FILE *error_output);

/**
 * Tell whether results can still be printed. After a write that failed, the next one would
 * stand right behind half a line, and the two would look like one result. So nothing is
 * printed any more, and the end of the run reports it.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return int
 *   1 while every write of a result went well; otherwise 0.
 */
int console_internal_can_print(const struct console *console);

/**
 * Write a text with one space in place of each control character, also of one with two
 * bytes, so that it stays on one line and gives no command to a terminal.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const char *text
 *   The text, with its closing NUL.
 * @param size_t length
 *   The number of its bytes to write.
 */
void console_internal_write_text(FILE *stream, const char *text, size_t length);

/**
 * Write one line on the error output, after "Error: ".
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The error, without a line break.
 */
void console_internal_write_error(const struct console *console, const char *text);

/**
 * Write a character several times.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param char character
 *   The character.
 * @param size_t count
 *   How often.
 */
void console_internal_write_repeated(FILE *stream, char character, size_t count);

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
 *   What was done, such as "printed a result that is NULL."; at most 150 bytes.
 */
void console_internal_report_mistake(struct console *console, const char *mistake);

/**
 * Check a text that the program gives.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return const char*
 *   NULL when it is there; otherwise what is wrong: "that is NULL".
 */
const char* console_internal_find_text_problem(const char *text);

/**
 * Check a text that the program gives with the result of snprintf().
 *
 * @param const char *text
 *   The text, or NULL.
 * @param int length
 *   The result.
 *
 * @return const char*
 *   NULL when the text is whole; otherwise what is wrong, such as "that was cut
 *   off".
 */
const char* console_internal_find_formatted_problem(const char *text, int length);

#endif // OUTPUT_H
