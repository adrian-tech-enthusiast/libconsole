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
 * @file command.c
 * @brief A command with its options and arguments: make them, find them and free them.
 *   description_check.c has checked before what the program says about them.
 */

#include <stdbool.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "list.h"

/**
 * Copy the texts of an option or argument.
 *
 * @param struct console_item *item
 *   Receives the copies. It has none yet.
 * @param const struct console_item_description *description
 *   The option or argument, already checked.
 *
 * @return bool
 *   true on success. false when there is no memory left; the item then holds the copies
 *   that could be made.
 */
static bool copy_texts(struct console_item *item, const struct console_item_description *description) {
  int missing_count = st_copy_optional_string(description->name, &item->name);
  missing_count += st_copy_optional_string(description->text, &item->description);
  missing_count += st_copy_optional_string(description->value_name, &item->value_name);
  missing_count += st_copy_optional_string(description->default_value, &item->default_text);
  missing_count += st_copy_optional_string(description->needed_name, &item->needed_name);
  return missing_count == 0;
}

/**
 * Copy the words of a choice.
 *
 * @param struct console_item *item
 *   Receives the copies. It has none yet.
 * @param const struct console_item_description *description
 *   The option or argument, already checked.
 *
 * @return bool
 *   true on success, also when it has no words. false when there is no memory left; the
 *   item then holds the copies that could be made.
 */
static bool copy_choices(struct console_item *item, const struct console_item_description *description) {
  if (description->choice_count == 0) {
    return true;
  }
  item->choices = allocator_allocate(description->choice_count, sizeof(*item->choices));
  if (item->choices == NULL) {
    return false;
  }
  for (size_t i = 0; i < description->choice_count; i++) {
    item->choices[i] = st_copy_string(description->choices[i]);
    if (item->choices[i] == NULL) {
      return false;
    }

    // Only the words that were copied are counted, and freed.
    item->choice_count++;
  }
  return true;
}

/** {@inheritdoc} */
void console_internal_item_destroy(struct console_item *item) {
  st_free_texts(item->choices, item->choice_count);
  allocator_free(item->name);
  allocator_free(item->value_name);
  allocator_free(item->description);
  allocator_free(item->default_text);
  allocator_free(item->needed_name);
  allocator_free(item);
}

/** {@inheritdoc} */
struct console_item* console_internal_item_create(const struct console_item_description *description, size_t index) {
  struct console_item *item = allocator_allocate(1, sizeof(*item));
  if (item == NULL) {
    return NULL;
  }
  *item = (struct console_item){
    .kind = description->kind,
    .role = description->role,
    .index = index,
    .use = description->use,
    .minimum_number = description->minimum_number,
    .maximum_number = description->maximum_number,
    .minimum_decimal = description->minimum_decimal,
    .maximum_decimal = description->maximum_decimal,
  };
  if (!copy_texts(item, description) || !copy_choices(item, description)) {
    console_internal_item_destroy(item);
    return NULL;
  }
  return item;
}

/** {@inheritdoc} */
void console_internal_command_destroy(struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    console_internal_item_destroy(command->items.elements[i]);
  }
  allocator_free(command->items.elements);
  allocator_free(command->name);
  allocator_free(command->description);
  allocator_free(command);
}

/** {@inheritdoc} */
struct console_command* console_internal_command_create(struct console *console, const char *name, const char *description) {
  struct console_command *command = allocator_allocate(1, sizeof(*command));
  if (command == NULL) {
    return NULL;
  }
  *command = (struct console_command){.console = console};
  console_internal_list_init(&command->items);
  command->name = st_copy_string(name);
  command->description = st_copy_string(description);
  if (command->name == NULL || command->description == NULL) {
    console_internal_command_destroy(command);
    return NULL;
  }
  return command;
}

/** {@inheritdoc} */
struct console_command* console_internal_find_command(const struct console *console, const char *name) {
  for (size_t i = 0; i < console->commands.count; i++) {
    struct console_command *command = console->commands.elements[i];
    if (strcmp(command->name, name) == 0) {
      return command;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
const struct console_item* console_internal_find_item(const struct console_command *command, const char *name, size_t length) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (st_is_same_text(name, length, item->name)) {
      return item;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
const struct console_item* console_internal_find_option(const struct console_command *command, const char *text, size_t length) {
  // The name follows two hyphens. One hyphen alone names no option.
  if (text[1] != '-') {
    return NULL;
  }
  const struct console_item *item = console_internal_find_item(command, text + 2, length - 2);
  if (item == NULL || item->role == CONSOLE_ROLE_ARGUMENT) {
    return NULL;
  }
  return item;
}

/** {@inheritdoc} */
bool console_internal_is_required(enum console_use use) {
  return use == CONSOLE_REQUIRED || use == CONSOLE_AT_LEAST_ONCE;
}

/** {@inheritdoc} */
bool console_internal_is_repeated(enum console_use use) {
  return use == CONSOLE_REPEATED || use == CONSOLE_AT_LEAST_ONCE;
}
