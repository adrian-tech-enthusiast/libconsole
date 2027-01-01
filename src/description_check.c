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
 * @file description_check.c
 * @brief Find what is wrong with a new command, option or argument, and keep it as the mistake
 *   of the description. One question has one function, and the last two ask them all.
 */

#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "description_check.h"
#include "library_options.h"
#include "mistake.h"

/**
 * The letters of a name. The first character is one of them.
 */
#define NAME_LETTERS "abcdefghijklmnopqrstuvwxyz"

/**
 * The characters of a name.
 */
#define NAME_CHARACTERS NAME_LETTERS "0123456789-"

/**
 * The characters of the word for a value, such as <n> or <YYYY-MM-DD>.
 */
#define VALUE_NAME_CHARACTERS NAME_CHARACTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZ"

/**
 * What is wrong with a name whose second text is missing.
 */
#define TEXT_IS_EMPTY "has an empty text."

/**
 * What is wrong with a name that the library has itself.
 */
#define NAME_IS_TAKEN "is taken by the library."

/**
 * Tell whether every command has an option of the library with a name.
 *
 * @param const char *name
 *   The name.
 *
 * @return bool
 *   true when it has; otherwise false.
 */
static bool is_library_name(const char *name) {
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].is_of_every_command && strcmp(options[i].name, name) == 0) {
      return true;
    }
  }
  return false;
}

/**
 * Tell whether a text can be a name.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   true when it can; otherwise false.
 */
static bool is_name(const char *text) {
  size_t length = strspn(text, NAME_CHARACTERS);
  if (text[length] != '\0' || length > CONSOLE_MAX_NAME_LENGTH) {
    return false;
  }
  size_t letter_count = strspn(text, NAME_LETTERS);
  return letter_count > 0;
}

/**
 * Tell whether the program has described an option or argument with a name already.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *name
 *   The name.
 *
 * @return bool
 *   true when it has; otherwise false.
 */
static bool is_described(const struct console_command *command, const char *name) {
  size_t length = strlen(name);
  const struct console_item *item = console_internal_find_item(command, name, length);
  return item != NULL;
}

/**
 * Find the last argument of a command.
 *
 * @param const struct console_command *command
 *   The command.
 *
 * @return const struct console_item*
 *   The argument; NULL when there is none yet.
 */
static const struct console_item* find_last_argument(const struct console_command *command) {
  const struct console_item *last_argument = NULL;
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->role == CONSOLE_ROLE_ARGUMENT) {
      last_argument = item;
    }
  }
  return last_argument;
}

/**
 * Tell whether an option or argument can stand behind the ones that are described. Only
 * an argument can be in the wrong place.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_item_description *description
 *   The new option or argument.
 *
 * @return bool
 *   true when it can; otherwise false.
 */
static bool is_in_order(const struct console_command *command, const struct console_item_description *description) {
  const struct console_item *last_argument = find_last_argument(command);
  if (description->role == CONSOLE_ROLE_OPTION || last_argument == NULL) {
    return true;
  }

  // A repeated one takes all the rest.
  if (console_internal_is_repeated(last_argument->use)) {
    return false;
  }

  // After one that may be left out, nobody could tell which of the two was given.
  return last_argument->use != CONSOLE_OPTIONAL || !console_internal_is_required(description->use);
}

/**
 * Tell whether the words of a choice are right: there is one, and each is there, not
 * empty and different.
 *
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return bool
 *   true when they are, or it is no choice; otherwise false.
 */
static bool are_choices(const struct console_item_description *description) {
  if (description->kind != CONSOLE_ITEM_CHOICE) {
    return true;
  }
  if (description->choices == NULL || description->choice_count == 0) {
    return false;
  }
  for (size_t i = 0; i < description->choice_count; i++) {
    const char *choice = description->choices[i];
    if (st_is_empty(choice) || st_find_text(choice, description->choices, i) < i) {
      return false;
    }
  }
  return true;
}

/**
 * Tell whether at least one number lies between the limits of an option.
 *
 * @param const struct console_item_description *description
 *   The option.
 *
 * @return bool
 *   true when one does, or the option takes no number; otherwise false.
 */
static bool are_limits(const struct console_item_description *description) {
  if (description->kind == CONSOLE_ITEM_NUMBER) {
    return description->minimum_number <= description->maximum_number;
  }
  if (description->kind == CONSOLE_ITEM_DECIMAL) {
    // A NAN is neither smaller nor larger than another number. HUGE_VAL is
    // INFINITY as a double, and no number is as large, or as small as -HUGE_VAL.
    bool is_ordered = (description->minimum_decimal <= description->maximum_decimal);
    return is_ordered && description->minimum_decimal < HUGE_VAL && description->maximum_decimal > -HUGE_VAL;
  }
  return true;
}

/**
 * Tell whether an option or argument has a word for its value.
 *
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return bool
 *   true when it has one; false for a flag and for an argument.
 */
static bool has_value_name(const struct console_item_description *description) {
  return description->role == CONSOLE_ROLE_OPTION && description->kind != CONSOLE_ITEM_FLAG;
}

/**
 * Tell whether a new option or argument has every text that it needs.
 *
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return bool
 *   true when it has; otherwise false.
 */
static bool has_texts(const struct console_item_description *description) {
  if (st_is_empty(description->text)) {
    return false;
  }
  return !has_value_name(description) || !st_is_empty(description->value_name);
}

/**
 * Tell whether the word for a value can stand between < and >. A description of the option
 * in its place has a space, so two texts in the wrong order are noticed here.
 *
 * @param const struct console_item_description *description
 *   The option or argument, which has every text that it needs.
 *
 * @return bool
 *   true when it can, or there is none; otherwise false.
 */
static bool is_value_name_allowed(const struct console_item_description *description) {
  if (!has_value_name(description)) {
    return true;
  }
  size_t length = strspn(description->value_name, VALUE_NAME_CHARACTERS);
  return description->value_name[length] == '\0' && length <= CONSOLE_MAX_NAME_LENGTH;
}

/**
 * Tell whether a use is one of the enum.
 *
 * @param enum console_use use
 *   The use, as the program gave it.
 *
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_known_use(enum console_use use) {
  switch (use) {
    case CONSOLE_OPTIONAL:
    case CONSOLE_REQUIRED:
    case CONSOLE_REPEATED:
    case CONSOLE_AT_LEAST_ONCE:
      return true;
    default:
      return false;
  }
}

/**
 * Tell whether an option or argument may have the default that it has. Only one that takes
 * a value and is optional can have one.
 *
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return bool
 *   true when it may, or has none; otherwise false.
 */
static bool is_default_allowed(const struct console_item_description *description) {
  if (description->default_value == NULL) {
    return true;
  }
  return description->kind != CONSOLE_ITEM_FLAG && description->use == CONSOLE_OPTIONAL;
}

/**
 * Find what is wrong with the texts of a new option or argument.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_item_description *description
 *   The option or argument, which has a name.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_text_mistake(const struct console_command *command, const struct console_item_description *description) {
  if (is_library_name(description->name)) {
    return NAME_IS_TAKEN;
  }
  if (!is_name(description->name)) {
    return "can't be a name.";
  }
  if (is_described(command, description->name)) {
    return "is described twice.";
  }
  if (!has_texts(description)) {
    return TEXT_IS_EMPTY;
  }
  return NULL;
}

/**
 * Find what is wrong with the values that a new option or argument takes, and with its
 * place.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_value_mistake(const struct console_command *command, const struct console_item_description *description) {
  if (!is_known_use(description->use)) {
    return "has a use that doesn't exist.";
  }
  if (!are_limits(description)) {
    return "has limits that no number fits.";
  }
  if (!are_choices(description)) {
    return "has a list of words that is empty or wrong.";
  }
  if (!is_in_order(command, description)) {
    return "can't follow the argument before it.";
  }
  if (!is_default_allowed(description)) {
    return "can't have a default.";
  }
  return NULL;
}

/**
 * Find what a flag has that belongs to an option with a value.
 *
 * @param const struct console_item_description *description
 *   The option or argument.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none, or it is no flag.
 */
static const char* find_flag_mistake(const struct console_item_description *description) {
  if (description->kind != CONSOLE_ITEM_FLAG) {
    return NULL;
  }
  if (description->value_name != NULL) {
    return "is a flag, so it can't have a word for its value.";
  }
  if (description->use != CONSOLE_OPTIONAL) {
    return "is a flag, so it can't be required or repeated.";
  }
  return NULL;
}

/**
 * Find what is wrong with a new option or argument, but for the word for its value.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_item_description *description
 *   The option or argument, which has a name.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_item_mistake(const struct console_command *command, const struct console_item_description *description) {
  const char *mistake = find_text_mistake(command, description);
  if (mistake == NULL) {
    mistake = find_value_mistake(command, description);
  }
  if (mistake == NULL) {
    mistake = find_flag_mistake(description);
  }
  return mistake;
}

/**
 * Find what is wrong with a new command.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   The command's name.
 * @param const char *description
 *   What it does.
 * @param console_command_function run
 *   The function that does it.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_command_mistake(const struct console *console, const char *name, const char *description, console_command_function run) {
  if (strcmp(name, CONSOLE_HELP_NAME) == 0) {
    return NAME_IS_TAKEN;
  }
  if (!is_name(name)) {
    return "can't have this name.";
  }
  if (console_internal_find_command(console, name) != NULL) {
    return "is described twice.";
  }
  if (st_is_empty(description)) {
    return TEXT_IS_EMPTY;
  }
  return (run == NULL) ? "has no function to run." : NULL;
}

/** {@inheritdoc} */
bool console_internal_accept_command(struct console *console, const char *name, const char *description, console_command_function run) {
  if (name == NULL) {
    console_internal_keep_mistake(console, "a command has no name.");
    return false;
  }
  const char *mistake = find_command_mistake(console, name, description, run);
  if (mistake != NULL) {
    console_internal_keep_command_mistake(console, name, mistake);
    return false;
  }
  return true;
}

/** {@inheritdoc} */
bool console_internal_accept_item(const struct console_command *command, const struct console_item_description *description) {
  if (description->name == NULL) {
    console_internal_keep_command_mistake(command->console, command->name, "has an option or argument without a name.");
    return false;
  }
  const char *mistake = find_item_mistake(command, description);
  if (mistake != NULL) {
    console_internal_keep_item_mistake(command, description->name, mistake, NULL);
    return false;
  }
  if (!is_value_name_allowed(description)) {
    console_internal_keep_item_mistake(command, description->name, "can't have the value name", description->value_name);
    return false;
  }
  return true;
}
