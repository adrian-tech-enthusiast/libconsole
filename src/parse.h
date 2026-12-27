/**
 * @file parse.h
 * @brief Turn a command line into the values that a command gets.
 */
#ifndef PARSE_H
#define PARSE_H

#include "refusal.h"
#include "structs.h"

/**
 * What a command line is.
 */
enum console_parse_result {

  /**
   * It is right, and its values are there.
   */
  CONSOLE_PARSE_DONE,

  /**
   * It is refused.
   */
  CONSOLE_PARSE_REFUSED,

  /**
   * There is no memory left for its values.
   */
  CONSOLE_PARSE_NO_MEMORY
};

/**
 * Read the options and arguments of a command, and check them.
 *
 * @param const struct console_command *command
 *   The command.
 * @param char *const *arguments
 *   What follows the command's name on the command line.
 * @param size_t argument_count
 *   The number of arguments.
 * @param struct console_input *input
 *   Receives the values when the result is CONSOLE_PARSE_DONE.
 *   console_internal_input_clear() frees them.
 * @param struct console_refusal *refusal
 *   Receives the reason when the result is CONSOLE_PARSE_REFUSED.
 *
 * @return enum console_parse_result
 *   What the command line is.
 */
enum console_parse_result console_internal_parse(const struct console_command *command, char *const *arguments, size_t argument_count, struct console_input *input, struct console_refusal *refusal);

/**
 * Count the values of an option or argument. A default isn't one of them.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_item *item
 *   The option or argument, of the same command.
 *
 * @return size_t
 *   How many times it was given.
 */
size_t console_internal_count_values(const struct console_input *input, const struct console_item *item);

/**
 * Free the values of an input, but not the input.
 *
 * @param struct console_input *input
 *   The input.
 */
void console_internal_input_clear(struct console_input *input);

#endif // PARSE_H
