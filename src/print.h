/**
 * @file print.h
 * @brief Find what is wrong with a text that the program prints.
 */

#ifndef PRINT_H
#define PRINT_H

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
 *   NULL when the text is whole and has this length; otherwise what is wrong, such as "that was
 *   cut off".
 */
const char* console_internal_find_formatted_problem(const char *text, int length);

#endif // PRINT_H
