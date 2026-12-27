/**
 * @file text.h
 * @brief What the library does with a text.
 */
#ifndef TEXT_H
#define TEXT_H

#include <stddef.h>

/**
 * Copy a text that isn't empty.
 *
 * @param const char *text
 *   The text.
 *
 * @return char*
 *   The copy, which allocator_free() frees; NULL when the text is NULL or empty, or
 *   there is no memory left.
 */
char *console_copy_text(const char *text);

/**
 * Add a text at the end of another one. What has no room is cut.
 *
 * @param char *text
 *   The text that gets longer. It has its zero byte at the end, before and after.
 * @param size_t size
 *   The number of bytes at text.
 * @param const char *addition
 *   The text to add.
 */
void console_append_text(char *text, size_t size, const char *addition);

/**
 * Tell whether the first bytes of a text are another text, with nothing after it.
 *
 * @param const char *text
 *   The text. It has no zero byte among these bytes.
 * @param size_t length
 *   The number of bytes.
 * @param const char *expected
 *   The other text.
 *
 * @return int
 *   1 when they are; otherwise 0.
 */
int console_is_text(const char *text, size_t length, const char *expected);

/**
 * Count the characters of a text in UTF-8.
 *
 * @param const char *text
 *   The text.
 *
 * @return size_t
 *   The number of characters. A byte that isn't UTF-8 counts as one, or as a part of
 *   the character before it.
 */
size_t console_count_characters(const char *text);

/**
 * Tell whether an argument of the command line looks like an option.
 *
 * @param const char *argument
 *   The argument.
 *
 * @return int
 *   1 when it begins with a hyphen. 0 for a hyphen alone: many programs take it for
 *   stdin (POSIX, section 12.2, guideline 13).
 */
int console_is_option(const char *argument);

#endif // TEXT_H
