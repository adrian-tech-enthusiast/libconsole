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
 * @file input.c
 * @brief Give a command the values of its command line.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "command.h"
#include "input.h"
#include "mistake.h"

/**
 * Find the option or argument that a command asks for by its name.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const char *name
 *   The name; NULL when the description is missing or has none.
 * @param enum console_item_role role
 *   Which of the two it has to be.
 *
 * @return const struct console_item*
 *   The option or argument; NULL when there is none, which is reported.
 */
static const struct console_item* find_item(const struct console_input *input, const char *name, enum console_item_role role) {
  if (input == NULL) {
    return NULL;
  }
  if (name == NULL) {
    console_internal_report_mistake(input->command->console, "asked for a value without a name.");
    return NULL;
  }
  size_t length = strlen(name);
  const struct console_item *item = console_internal_find_item(input->command, name, length);
  if (item == NULL) {
    console_internal_report_wrong_question(input->command, name, ", which isn't described.");
    return NULL;
  }
  if (item->role != role) {
    const char *mistake = (role == CONSOLE_ROLE_OPTION) ? " as an option, and it is an argument." : " as an argument, and it is an option.";
    console_internal_report_wrong_question(input->command, name, mistake);
    return NULL;
  }
  return item;
}

/**
 * Find the option that a command asks for.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const struct console_option *option
 *   Its description, or NULL.
 *
 * @return const struct console_item*
 *   The option; NULL when there is none, which is reported.
 */
static const struct console_item* find_option(const struct console_input *input, const struct console_option *option) {
  const char *name = (option == NULL) ? NULL : option->name;
  return find_item(input, name, CONSOLE_ROLE_OPTION);
}

/**
 * Find the argument that a command asks for.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const struct console_argument *argument
 *   Its description, or NULL.
 *
 * @return const struct console_item*
 *   The argument; NULL when there is none, which is reported.
 */
static const struct console_item* find_argument(const struct console_input *input, const struct console_argument *argument) {
  const char *name = (argument == NULL) ? NULL : argument->name;
  return find_item(input, name, CONSOLE_ROLE_ARGUMENT);
}

/**
 * Accept an option or argument whose values are of the kind that a command asks for, or
 * report the wrong question.
 *
 * @param const struct console_input *input
 *   The input; NULL only when there is no item.
 * @param const struct console_item *item
 *   The option or argument; NULL when there is none, which was reported already.
 * @param enum console_item_kind kind
 *   The kind of value it asks for. CONSOLE_ITEM_TEXT stands for a choice too.
 *
 * @return bool
 *   true when it is of this kind; otherwise false.
 */
static bool accept_kind(const struct console_input *input, const struct console_item *item, enum console_item_kind kind) {
  if (item == NULL) {
    return false;
  }
  enum console_item_kind item_kind = (item->kind == CONSOLE_ITEM_CHOICE) ? CONSOLE_ITEM_TEXT : item->kind;
  if (item_kind != kind) {
    console_internal_report_wrong_question(input->command, item->name, " as another kind of value.");
    return false;
  }
  return true;
}

/**
 * Find the last value of an option or argument, or its default.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const struct console_item *item
 *   The option or argument, or NULL.
 * @param enum console_item_kind kind
 *   The kind of value the command asks for.
 *
 * @return const struct console_value*
 *   The value. Its text is NULL when there is neither. NULL after a wrong
 *   question.
 */
static const struct console_value* find_last_value(const struct console_input *input, const struct console_item *item, enum console_item_kind kind) {
  if (!accept_kind(input, item, kind)) {
    return NULL;
  }
  size_t count = console_internal_count_values(input, item);
  if (count == 0) {
    return &item->default_value;
  }
  return &input->values[input->starts[item->index] + count - 1];
}

/**
 * Find one of the values of an option or argument.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const struct console_item *item
 *   The option or argument, or NULL.
 * @param enum console_item_kind kind
 *   The kind of value the command asks for.
 * @param size_t index
 *   Which one, from 0.
 *
 * @return const struct console_value*
 *   The value; NULL when there are not that many, or after a wrong question.
 */
static const struct console_value* find_value_at(const struct console_input *input, const struct console_item *item, enum console_item_kind kind, size_t index) {
  if (!accept_kind(input, item, kind)) {
    return NULL;
  }
  size_t count = console_internal_count_values(input, item);
  if (index >= count) {
    return NULL;
  }
  return &input->values[input->starts[item->index] + index];
}

/** {@inheritdoc} */
size_t console_internal_count_values(const struct console_input *input, const struct console_item *item) {
  return input->starts[item->index + 1] - input->starts[item->index];
}

/** {@inheritdoc} */
void console_internal_input_clear(struct console_input *input) {
  allocator_free(input->values);
  allocator_free(input->starts);
  input->values = NULL;
  input->starts = NULL;
}

/** {@inheritdoc} */
bool console_input_is_given(const struct console_input *input, const struct console_option *option) {
  const struct console_item *item = find_option(input, option);
  return item != NULL && console_internal_count_values(input, item) > 0;
}

/** {@inheritdoc} */
size_t console_input_count(const struct console_input *input, const struct console_option *option) {
  const struct console_item *item = find_option(input, option);
  return (item == NULL) ? 0 : console_internal_count_values(input, item);
}

/** {@inheritdoc} */
const char* console_input_text(const struct console_input *input, const struct console_option *option) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_last_value(input, item, CONSOLE_ITEM_TEXT);
  return (value == NULL) ? NULL : value->text;
}

/** {@inheritdoc} */
uint64_t console_input_number(const struct console_input *input, const struct console_option *option) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_last_value(input, item, CONSOLE_ITEM_NUMBER);
  return (value == NULL) ? 0 : value->number;
}

/** {@inheritdoc} */
double console_input_decimal(const struct console_input *input, const struct console_option *option) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_last_value(input, item, CONSOLE_ITEM_DECIMAL);
  return (value == NULL) ? 0 : value->decimal;
}

/** {@inheritdoc} */
const char* console_input_text_at(const struct console_input *input, const struct console_option *option, size_t index) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_value_at(input, item, CONSOLE_ITEM_TEXT, index);
  return (value == NULL) ? NULL : value->text;
}

/** {@inheritdoc} */
uint64_t console_input_number_at(const struct console_input *input, const struct console_option *option, size_t index) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_value_at(input, item, CONSOLE_ITEM_NUMBER, index);
  return (value == NULL) ? 0 : value->number;
}

/** {@inheritdoc} */
double console_input_decimal_at(const struct console_input *input, const struct console_option *option, size_t index) {
  const struct console_item *item = find_option(input, option);
  const struct console_value *value = find_value_at(input, item, CONSOLE_ITEM_DECIMAL, index);
  return (value == NULL) ? 0 : value->decimal;
}

/** {@inheritdoc} */
bool console_input_has_argument(const struct console_input *input, const struct console_argument *argument) {
  const struct console_item *item = find_argument(input, argument);
  return item != NULL && console_internal_count_values(input, item) > 0;
}

/** {@inheritdoc} */
size_t console_input_argument_count(const struct console_input *input, const struct console_argument *argument) {
  const struct console_item *item = find_argument(input, argument);
  return (item == NULL) ? 0 : console_internal_count_values(input, item);
}

/** {@inheritdoc} */
const char* console_input_argument(const struct console_input *input, const struct console_argument *argument) {
  const struct console_item *item = find_argument(input, argument);
  const struct console_value *value = find_last_value(input, item, CONSOLE_ITEM_TEXT);
  return (value == NULL) ? NULL : value->text;
}

/** {@inheritdoc} */
const char* console_input_argument_at(const struct console_input *input, const struct console_argument *argument, size_t index) {
  const struct console_item *item = find_argument(input, argument);
  const struct console_value *value = find_value_at(input, item, CONSOLE_ITEM_TEXT, index);
  return (value == NULL) ? NULL : value->text;
}
