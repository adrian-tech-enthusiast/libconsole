/**
 * @file text.h
 * @brief What the library does with a text.
 */
#ifndef TEXT_H
#define TEXT_H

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

#endif // TEXT_H
