/**
 * @file input.c
 * @brief Give a command the values of its command line.
 */

#include <string.h>
#include "describe.h"
#include "output.h"
#include "parse.h"
#include "structs.h"

/**
 * Report that a command asked for something it doesn't have. The run then ends
 * in CONSOLE_FAILURE.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The name it asked for.
 * @param const char *text
 *   What is wrong with it, after the name.
 */
static void report_wrong_question(const struct console_input *input, const char *name, const char *text) {
  // A mistake that is longer than its room is cut.
  char mistake[CONSOLE_MISTAKE_SIZE];
  (void)snprintf(mistake, sizeof(mistake), "the command '%s': it asked for '%s'%s", input->command->name, name, text);
  console_internal_fail_command(input->command->console, mistake);
}

/**
 * Report that a command asked for a value and gave no name. The run then ends in
 * CONSOLE_FAILURE.
 *
 * @param const struct console_input *input
 *   The input.
 */
static void report_missing_name(const struct console_input *input) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  (void)snprintf(mistake, sizeof(mistake), "the command '%s': it asked for a value without a name.", input->command->name);
  console_internal_fail_command(input->command->console, mistake);
}

/**
 * Find the option or argument that a command asks for.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const char *name
 *   The name, or NULL.
 *
 * @return const struct console_item*
 *   The option or argument; NULL when there is none, which is reported.
 */
static const struct console_item* find_item(const struct console_input *input, const char *name) {
  if (input == NULL) {
    return NULL;
  }
  if (name == NULL) {
    report_missing_name(input);
    return NULL;
  }
  size_t length = strlen(name);
  const struct console_item *item = console_internal_find_item(input->command, name, length);
  if (item == NULL) {
    report_wrong_question(input, name, ", which isn't described.");
  }
  return item;
}

/**
 * Find the option or argument that a command asks for, and check its kind.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const char *name
 *   The name, or NULL.
 * @param enum console_item_kind kind
 *   The kind of value it asks for. CONSOLE_ITEM_TEXT stands for a choice too.
 *
 * @return const struct console_item*
 *   The option or argument; NULL when there is none of this kind, which is
 *   reported.
 */
static const struct console_item* find_item_of_kind(const struct console_input *input, const char *name, enum console_item_kind kind) {
  const struct console_item *item = find_item(input, name);
  if (item == NULL) {
    return NULL;
  }
  enum console_item_kind item_kind = (item->kind == CONSOLE_ITEM_CHOICE) ? CONSOLE_ITEM_TEXT : item->kind;
  if (item_kind != kind) {
    report_wrong_question(input, name, " as another kind of value.");
    return NULL;
  }
  return item;
}

/**
 * Find the last value of an option or argument, or its default.
 *
 * @param const struct console_input *input
 *   The input, or NULL.
 * @param const char *name
 *   The name, or NULL.
 * @param enum console_item_kind kind
 *   The kind of value it asks for.
 *
 * @return const struct console_value*
 *   The value. Its text is NULL when there is neither. NULL after a wrong
 *   question.
 */
static const struct console_value* find_last_value(const struct console_input *input, const char *name, enum console_item_kind kind) {
  const struct console_item *item = find_item_of_kind(input, name, kind);
  if (item == NULL) {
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
 * @param const char *name
 *   The name, or NULL.
 * @param enum console_item_kind kind
 *   The kind of value it asks for.
 * @param size_t index
 *   Which one, from 0.
 *
 * @return const struct console_value*
 *   The value; NULL when there are not that many, or after a wrong question.
 */
static const struct console_value* find_value_at(const struct console_input *input, const char *name, enum console_item_kind kind, size_t index) {
  const struct console_item *item = find_item_of_kind(input, name, kind);
  if (item == NULL) {
    return NULL;
  }
  size_t count = console_internal_count_values(input, item);
  if (index >= count) {
    return NULL;
  }
  return &input->values[input->starts[item->index] + index];
}

/** {@inheritdoc} */
size_t console_input_count(const struct console_input *input, const char *name) {
  const struct console_item *item = find_item(input, name);
  if (item == NULL) {
    return 0;
  }
  return console_internal_count_values(input, item);
}

/** {@inheritdoc} */
const char* console_input_text(const struct console_input *input, const char *name) {
  const struct console_value *value = find_last_value(input, name, CONSOLE_ITEM_TEXT);
  return (value == NULL) ? NULL : value->text;
}

/** {@inheritdoc} */
uint64_t console_input_number(const struct console_input *input, const char *name) {
  const struct console_value *value = find_last_value(input, name, CONSOLE_ITEM_NUMBER);
  return (value == NULL) ? 0 : value->number;
}

/** {@inheritdoc} */
double console_input_decimal(const struct console_input *input, const char *name) {
  const struct console_value *value = find_last_value(input, name, CONSOLE_ITEM_DECIMAL);
  return (value == NULL) ? 0 : value->decimal;
}

/** {@inheritdoc} */
const char* console_input_text_at(const struct console_input *input, const char *name, size_t index) {
  const struct console_value *value = find_value_at(input, name, CONSOLE_ITEM_TEXT, index);
  return (value == NULL) ? NULL : value->text;
}

/** {@inheritdoc} */
uint64_t console_input_number_at(const struct console_input *input, const char *name, size_t index) {
  const struct console_value *value = find_value_at(input, name, CONSOLE_ITEM_NUMBER, index);
  return (value == NULL) ? 0 : value->number;
}

/** {@inheritdoc} */
double console_input_decimal_at(const struct console_input *input, const char *name, size_t index) {
  const struct console_value *value = find_value_at(input, name, CONSOLE_ITEM_DECIMAL, index);
  return (value == NULL) ? 0 : value->decimal;
}
