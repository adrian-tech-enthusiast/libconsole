/**
 * @file value.h
 * @brief Turn a text into a checked value, and say what a value must be.
 */
#ifndef VALUE_H
#define VALUE_H

#include <stdio.h>
#include "structs.h"

/**
 * Read a value, and check it.
 *
 * @param const struct console_item *item
 *   The option or argument it is for; not a flag.
 * @param const char *text
 *   The value as it was written.
 * @param struct console_value *value
 *   Receives the value. It keeps the text, which isn't copied.
 *
 * @return int
 *   0 on success; 1 when the item doesn't take this value.
 */
int console_value_read(const struct console_item *item, const char *text, struct console_value *value);

/**
 * Write what a value must be, such as "a whole number from 1 to 20000".
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option or argument; not a flag.
 * @param const char *refused_text
 *   The value that was refused; empty when none was. When it is a whole number
 *   that is larger than any, the text names the largest one.
 */
void console_value_describe(FILE *stream, const struct console_item *item, const char *refused_text);

#endif // VALUE_H
