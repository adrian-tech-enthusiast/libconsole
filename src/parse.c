/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file parse.c
 * @brief Turn a command line into the values that a command gets: let read_arguments.c read each
 *   argument, put the values in groups, and check that nothing is missing.
 */

#include <stdbool.h>
#include <allocator.h>
#include "command.h"
#include "console_fields.h"
#include "input.h"
#include "parse.h"
#include "read_arguments.h"
#include "refusal.h"

/**
 * Copy the values of one option or argument, in the order they were given.
 *
 * It looks at every value, also at those of the others. A command line is read once, so
 * that costs nothing that a user notices, not even with 100,000 files.
 *
 * @param const struct console_parser *parser
 *   The parser, which has read every argument.
 * @param size_t item_index
 *   The place of the option or argument in the command's list.
 * @param struct console_value *values_out
 *   Receives the values.
 *
 * @return size_t
 *   The number of values.
 */
static size_t copy_values_of(const struct console_parser *parser, size_t item_index, struct console_value *values_out) {
  size_t count = 0;
  for (size_t i = 0; i < parser->value_count; i++) {
    if (parser->values[i].item->index == item_index) {
      values_out[count] = parser->values[i];
      count++;
    }
  }
  return count;
}

/**
 * Put the values in groups, one for each option or argument, and keep the order
 * inside a group (POSIX, section 12.2, guideline 11).
 *
 * @param const struct console_parser *parser
 *   The parser, which has read every argument.
 * @param struct console_input *input
 *   Receives the values. Its blocks are allocated.
 */
static void group_values(const struct console_parser *parser, struct console_input *input) {
  size_t item_count = parser->command->items.count;
  size_t value_count = 0;
  for (size_t i = 0; i < item_count; i++) {
    input->starts[i] = value_count;
    value_count += copy_values_of(parser, i, &input->values[value_count]);
  }
  input->starts[item_count] = value_count;
}

/**
 * Accept the command line when everything is given that must be, or keep what is missing.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when it is; false when the command line is refused.
 */
static bool accept_required(struct console_parser *parser, const struct console_input *input) {
  const struct console_command *command = parser->command;
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (console_internal_is_required(item->use) && console_internal_count_values(input, item) == 0) {
      *parser->refusal = (struct console_refusal){.kind = CONSOLE_REFUSAL_MISSING, .item = item};
      return false;
    }
  }
  return true;
}

/**
 * Tell whether an option is given without the one it needs.
 *
 * @param const struct console_input *input
 *   The values.
 * @param const struct console_item *option
 *   The option.
 *
 * @return bool
 *   true when the other one is missing; otherwise false.
 */
static bool is_need_missing(const struct console_input *input, const struct console_item *option) {
  if (option->needed_item == NULL || console_internal_count_values(input, option) == 0) {
    return false;
  }
  return console_internal_count_values(input, option->needed_item) == 0;
}

/**
 * Accept the command line when each option comes with the one it needs, or keep the first that
 * doesn't.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const struct console_input *input
 *   The values.
 *
 * @return bool
 *   true when it does; false when the command line is refused.
 */
static bool accept_needs(struct console_parser *parser, const struct console_input *input) {
  const struct console_command *command = parser->command;
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (is_need_missing(input, item)) {
      *parser->refusal = (struct console_refusal){.kind = CONSOLE_REFUSAL_NEED, .item = item};
      return false;
    }
  }
  return true;
}

/**
 * Give a parser and an input the room for every value there can be.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param struct console_input *input
 *   The input.
 *
 * @return bool
 *   true on success. false when there is no memory left; the caller frees what there is.
 */
static bool allocate_values(struct console_parser *parser, struct console_input *input) {
  // One more than there can be, because no block has room for nothing.
  size_t value_room = parser->argument_count + 1;
  parser->values = allocator_allocate(value_room, sizeof(*parser->values));
  input->values = allocator_allocate(value_room, sizeof(*input->values));
  input->starts = allocator_allocate(parser->command->items.count + 1, sizeof(*input->starts));
  return parser->values != NULL && input->values != NULL && input->starts != NULL;
}

/**
 * Read the command line, and check it as a whole.
 *
 * @param struct console_parser *parser
 *   The parser, at its first argument and with its room for values.
 * @param struct console_input *input
 *   Receives the values. Its blocks are allocated.
 *
 * @return enum console_parse_result
 *   What the command line is.
 */
static enum console_parse_result parse_arguments(struct console_parser *parser, struct console_input *input) {
  if (!console_internal_read_arguments(parser)) {
    return parser->is_memory_missing ? CONSOLE_PARSE_NO_MEMORY : CONSOLE_PARSE_REFUSED;
  }
  group_values(parser, input);
  if (!accept_required(parser, input) || !accept_needs(parser, input)) {
    return CONSOLE_PARSE_REFUSED;
  }
  return CONSOLE_PARSE_DONE;
}

/** {@inheritdoc} */
enum console_parse_result console_internal_parse(const struct console_command *command, char *const *arguments, size_t argument_count, struct console_input *input_out, struct console_refusal *refusal_out) {
  struct console_parser parser = {.command = command, .arguments = arguments, .argument_count = argument_count, .refusal = refusal_out};

  // What is shown now: a run inside a run keeps what the outer one shows.
  parser.lowest_level = command->console->screen.lowest_level;
  *input_out = (struct console_input){.command = command};
  enum console_parse_result result = CONSOLE_PARSE_NO_MEMORY;
  if (allocate_values(&parser, input_out)) {
    result = parse_arguments(&parser, input_out);
  }
  input_out->lowest_level = parser.lowest_level;
  allocator_free(parser.values);
  if (result != CONSOLE_PARSE_DONE) {
    console_internal_input_clear(input_out);
  }
  return result;
}
