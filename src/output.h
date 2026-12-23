/**
 * @file output.h
 * @brief Where a console writes, and how an error looks.
 */
#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdio.h>
#include "../include/console.h"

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
void console_set_streams(struct console *console, FILE *output, FILE *error_output);

/**
 * Write a text with a space in place of each control character, so that it
 * stays on one line.
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const char *text
 *   The text. It needs no zero byte at its end.
 * @param size_t length
 *   The number of bytes to write.
 */
void console_write_text(FILE *stream, const char *text, size_t length);

/**
 * Write one line on the error output, after "Error: ".
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The error, without a line break.
 */
void console_write_error(const struct console *console, const char *text);

/**
 * Report a mistake of the program at once. While a command runs, the error names
 * it, and the run ends in CONSOLE_FAILURE.
 *
 * @param struct console *console
 *   The console.
 * @param const char *mistake
 *   What was done, such as "printed a result that is NULL."; at most 150 bytes.
 */
void console_report_mistake(struct console *console, const char *mistake);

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
const char *console_find_text_problem(const char *text, int length);

#endif // OUTPUT_H
