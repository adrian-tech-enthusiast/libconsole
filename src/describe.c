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
 * @file describe.c
 * @brief Take what a program describes: its commands, their options and their arguments.
 *   description_check.c looks at each one, and command.c makes a copy of it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "command.h"
#include "console_fields.h"
#include "description_check.h"
#include "list.h"
#include "mistake.h"
#include "output.h"
#include "texts.h"
#include "value.h"

/**
 * Let the program describe something, or say that it can't any more. While a command runs it can't,
 * because the values of the run belong to the description it started with.
 *
 * @param struct console *console
 *   The console.
 *
 * @return bool
 *   true when it can. false while a command runs, which is reported at once as a mistake of
 *   that command, and after an earlier mistake.
 */
static bool accept_describing(struct console *console) {
  if (console->running_command != NULL) {
    console_internal_report_mistake(console, "described something while it ran.");
    return false;
  }
  return console->mistake[0] == '\0';
}

/**
 * Read the default of a new option or argument as a value of the user is read, or keep the
 * mistake in it.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param struct console_item *item
 *   The option or argument, which may have a default.
 *
 * @return bool
 *   true when it is right, or there is none; false after a mistake.
 */
static bool read_default(const struct console_command *command, struct console_item *item) {
  if (item->default_text == NULL) {
    return true;
  }
  enum console_value_status status = console_internal_value_read(item, item->default_text, &item->default_value);
  if (status == CONSOLE_VALUE_READ) {
    return true;
  }
  if (status == CONSOLE_VALUE_NO_MEMORY) {
    console_internal_keep_mistake(command->console, CONSOLE_NO_MEMORY);
    return false;
  }
  console_internal_keep_item_mistake(command, item->name, "can't have the default", item->default_text);
  return false;
}

/**
 * Add an option or argument to a command, or keep the mistake in it.
 *
 * @param struct console_command *command
 *   The command, or NULL.
 * @param const struct console_item_description *description
 *   The option or argument.
 */
static void add_item(struct console_command *command, const struct console_item_description *description) {
  if (command == NULL || !accept_describing(command->console)) {
    return;
  }
  if (!console_internal_accept_item(command, description)) {
    return;
  }
  struct console_item *item = console_internal_item_create(description, command->items.count);
  if (item == NULL) {
    console_internal_keep_mistake(command->console, CONSOLE_NO_MEMORY);
    return;
  }
  if (!read_default(command, item)) {
    console_internal_item_destroy(item);
    return;
  }
  if (!console_internal_list_add(&command->items, item)) {
    console_internal_item_destroy(item);
    console_internal_keep_mistake(command->console, CONSOLE_NO_MEMORY);
  }
}

/**
 * Take what a program says about an option.
 *
 * @param enum console_item_kind kind
 *   What it takes.
 * @param const struct console_option *option
 *   The option, or NULL.
 *
 * @return struct console_item_description
 *   The same. For NULL it has no name, which console_internal_accept_item() reports.
 */
static struct console_item_description describe_option(enum console_item_kind kind, const struct console_option *option) {
  struct console_item_description description = {.role = CONSOLE_ROLE_OPTION, .kind = kind};
  if (option != NULL) {
    description.name = option->name;
    description.value_name = option->value_name;
    description.text = option->description;
    description.use = option->use;
    description.default_value = option->default_value;
    description.needed_name = option->needs;
  }
  return description;
}

/**
 * Take what a program says about an argument.
 *
 * @param enum console_item_kind kind
 *   What it takes.
 * @param const struct console_argument *argument
 *   The argument, or NULL.
 *
 * @return struct console_item_description
 *   The same. For NULL it has no name, which console_internal_accept_item() reports.
 */
static struct console_item_description describe_argument(enum console_item_kind kind, const struct console_argument *argument) {
  struct console_item_description description = {.role = CONSOLE_ROLE_ARGUMENT, .kind = kind};
  if (argument != NULL) {
    description.name = argument->name;
    description.text = argument->description;
    description.use = argument->use;
    description.default_value = argument->default_value;
  }
  return description;
}

/** {@inheritdoc} */
struct console_command* console_add_command(struct console *console, const char *name, const char *description, console_command_function run, void *context) {
  if (console == NULL || !accept_describing(console)) {
    return NULL;
  }
  if (!console_internal_accept_command(console, name, description, run)) {
    return NULL;
  }
  struct console_command *command = console_internal_command_create(console, name, description);
  if (command == NULL) {
    console_internal_keep_mistake(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  command->run = run;
  command->context = context;
  if (!console_internal_list_add(&console->commands, command)) {
    console_internal_command_destroy(command);
    console_internal_keep_mistake(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  return command;
}

/** {@inheritdoc} */
void console_add_flag(struct console_command *command, const struct console_option *flag) {
  const struct console_item_description description = describe_option(CONSOLE_ITEM_FLAG, flag);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_text_option(struct console_command *command, const struct console_option *option) {
  const struct console_item_description description = describe_option(CONSOLE_ITEM_TEXT, option);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_number_option(struct console_command *command, const struct console_option *option, uint64_t minimum, uint64_t maximum) {
  struct console_item_description description = describe_option(CONSOLE_ITEM_NUMBER, option);
  description.minimum_number = minimum;
  description.maximum_number = maximum;
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_decimal_option(struct console_command *command, const struct console_option *option, double minimum, double maximum) {
  struct console_item_description description = describe_option(CONSOLE_ITEM_DECIMAL, option);
  description.minimum_decimal = minimum;
  description.maximum_decimal = maximum;
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_choice_option(struct console_command *command, const struct console_option *option, const char *const *choices) {
  struct console_item_description description = describe_option(CONSOLE_ITEM_CHOICE, option);
  description.choices = choices;
  description.choice_count = console_internal_count_texts(choices);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_argument(struct console_command *command, const struct console_argument *argument) {
  const struct console_item_description description = describe_argument(CONSOLE_ITEM_TEXT, argument);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_choice_argument(struct console_command *command, const struct console_argument *argument, const char *const *choices) {
  struct console_item_description description = describe_argument(CONSOLE_ITEM_CHOICE, argument);
  description.choices = choices;
  description.choice_count = console_internal_count_texts(choices);
  add_item(command, &description);
}
