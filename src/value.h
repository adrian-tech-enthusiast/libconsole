/**
 * @file value.h
 * @brief Turn a text into a checked value, and say what a value must be.
 */

#ifndef VALUE_H
#define VALUE_H

#include <stdio.h>
#include "command.h"

/**
 * What came of reading a value. Only one that the item takes is 0.
 */
enum console_value_status {

  /**
   * The item takes it.
   */
  CONSOLE_VALUE_READ = 0,

  /**
   * It is no number or none of the words, stands outside of the limits, or is empty.
   */
  CONSOLE_VALUE_WRONG,

  /**
   * It is larger than the largest uint64_t, or than the largest double.
   */
  CONSOLE_VALUE_TOO_LARGE,

  /**
   * It isn't 0, and no double is that close to 0.
   */
  CONSOLE_VALUE_TOO_SMALL,

  /**
   * There is no memory left to read it, so nobody knows whether the item takes it.
   */
  CONSOLE_VALUE_NO_MEMORY,
};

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
 * @return enum console_value_status
 *   CONSOLE_VALUE_READ, which is 0, on success; otherwise the reason why not.
 */
enum console_value_status console_internal_value_read(const struct console_item *item, const char *text, struct console_value *value);

/**
 * Write what a value must be, such as "a whole number from 1 to 20000".
 *
 * @param FILE *stream
 *   Where the text goes.
 * @param const struct console_item *item
 *   The option or argument; not a flag.
 * @param enum console_value_status status
 *   Why a value was refused; CONSOLE_VALUE_READ when none was. When it was too large or
 *   too small for its type, the text says so.
 */
void console_internal_value_describe(FILE *stream, const struct console_item *item, enum console_value_status status);

#endif // VALUE_H
