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

#endif // TEXT_H
