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
 * @file command.h
 * @brief A command with its options and arguments: what each of them is, and how it is made,
 *   found and freed.
 */

#ifndef COMMAND_H
#define COMMAND_H

#include <stdbool.h>
#include <stddef.h>
#include <allocator_list_type.h>
#include "../include/console.h"

/**
 * The most characters in a name.
 */
#define CONSOLE_MAX_NAME_LENGTH 63

/**
 * How the user gives a value.
 */
enum console_item_role {

  /**
   * An option: a name with two hyphens stands in front of it.
   */
  CONSOLE_ROLE_OPTION,

  /**
   * An argument: its place says which one it is.
   */
  CONSOLE_ROLE_ARGUMENT,
};

/**
 * What an option or an argument takes.
 */
enum console_item_kind {

  /**
   * Nothing: it is given or not.
   */
  CONSOLE_ITEM_FLAG,

  /**
   * A text that isn't empty.
   */
  CONSOLE_ITEM_TEXT,

  /**
   * A whole number.
   */
  CONSOLE_ITEM_NUMBER,

  /**
   * A decimal number.
   */
  CONSOLE_ITEM_DECIMAL,

  /**
   * One of a list of words.
   */
  CONSOLE_ITEM_CHOICE,
};

/**
 * One value that a command gets.
 */
struct console_value {

  /**
   * The option or argument it is for.
   *
   * @var const struct console_item *item.
   */
  const struct console_item *item;

  /**
   * The value as it was written, or the flag itself. It belongs to the command
   * line, or to the item when it is a default.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The whole number, when the item takes one; otherwise 0.
   *
   * @var size_t number.
   */
  size_t number;

  /**
   * The decimal number, when the item takes one; otherwise 0.
   *
   * @var double decimal.
   */
  double decimal;
};

/**
 * One option or one argument of a command. It owns its texts.
 */
struct console_item {

  /**
   * What it takes.
   *
   * @var enum console_item_kind kind.
   */
  enum console_item_kind kind;

  /**
   * Whether it is an option or an argument.
   *
   * @var enum console_item_role role.
   */
  enum console_item_role role;

  /**
   * Its place in the command's list, from 0.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * Its name, without hyphens.
   *
   * @var char *name.
   */
  char *name;

  /**
   * The word for its value; NULL for a flag and for an argument.
   *
   * @var char *value_name.
   */
  char *value_name;

  /**
   * What it does, in one line.
   *
   * @var char *description.
   */
  char *description;

  /**
   * How many times it is given.
   *
   * @var enum console_use use.
   */
  enum console_use use;

  /**
   * The smallest whole number it takes.
   *
   * @var size_t minimum_number.
   */
  size_t minimum_number;

  /**
   * The largest whole number it takes.
   *
   * @var size_t maximum_number.
   */
  size_t maximum_number;

  /**
   * The smallest decimal number it takes.
   *
   * @var double minimum_decimal.
   */
  double minimum_decimal;

  /**
   * The largest decimal number it takes.
   *
   * @var double maximum_decimal.
   */
  double maximum_decimal;

  /**
   * The words it takes, choice_count of them; NULL for another kind.
   *
   * @var char **choices.
   */
  char **choices;

  /**
   * The number of words.
   *
   * @var size_t choice_count.
   */
  size_t choice_count;

  /**
   * The text of its default; NULL without one.
   *
   * @var char *default_text.
   */
  char *default_text;

  /**
   * Its default, already checked. Its text is NULL without one.
   *
   * @var struct console_value default_value.
   */
  struct console_value default_value;

  /**
   * The name of the option it needs; NULL for none.
   *
   * @var char *needed_name.
   */
  char *needed_name;

  /**
   * That option. Each run looks for it before it begins, so until then it is NULL, as for
   * an option that needs none.
   *
   * @var const struct console_item *needed_item.
   */
  const struct console_item *needed_item;
};

/**
 * One command. It owns its texts and its items.
 */
struct console_command {

  /**
   * The console it belongs to, which keeps its mistakes.
   *
   * @var struct console *console.
   */
  struct console *console;

  /**
   * Its name.
   *
   * @var char *name.
   */
  char *name;

  /**
   * What it does, in one line.
   *
   * @var char *description.
   */
  char *description;

  /**
   * The function that does it.
   *
   * @var console_command_function run.
   */
  console_command_function run;

  /**
   * What the program wants its function to get.
   *
   * @var void *context.
   */
  void *context;

  /**
   * Its options and arguments, each a struct console_item *, in the order they were described.
   * Only command.c looks inside.
   *
   * @var struct allocator_list items.
   */
  struct allocator_list items;
};

/**
 * What a program says about an option or argument. The texts are the program's.
 */
struct console_item_description {

  /**
   * What it takes.
   *
   * @var enum console_item_kind kind.
   */
  enum console_item_kind kind;

  /**
   * Whether it is an option or an argument.
   *
   * @var enum console_item_role role.
   */
  enum console_item_role role;

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The word for its value. A flag and an argument have none.
   *
   * @var const char *value_name.
   */
  const char *value_name;

  /**
   * What it does.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many times it is given.
   *
   * @var enum console_use use.
   */
  enum console_use use;

  /**
   * Its value when the user gives none; NULL for none.
   *
   * @var const char *default_value.
   */
  const char *default_value;

  /**
   * The name of the option that it needs; NULL for none.
   *
   * @var const char *needed_name.
   */
  const char *needed_name;

  /**
   * The smallest whole number.
   *
   * @var size_t minimum_number.
   */
  size_t minimum_number;

  /**
   * The largest whole number.
   *
   * @var size_t maximum_number.
   */
  size_t maximum_number;

  /**
   * The smallest decimal number.
   *
   * @var double minimum_decimal.
   */
  double minimum_decimal;

  /**
   * The largest decimal number.
   *
   * @var double maximum_decimal.
   */
  double maximum_decimal;

  /**
   * The words of a choice, choice_count of them.
   *
   * @var const char *const *choices.
   */
  const char *const *choices;

  /**
   * The number of words; 0 for another kind.
   *
   * @var size_t choice_count.
   */
  size_t choice_count;
};

/**
 * Make an option or argument with copies of its texts.
 *
 * @param const struct console_item_description *description
 *   The option or argument, already checked.
 * @param size_t index
 *   Its place in the command's list.
 *
 * @return struct console_item*
 *   The option or argument, which console_internal_item_destroy() frees; NULL when there is no
 *   memory left.
 */
struct console_item* console_internal_item_create(const struct console_item_description *description, size_t index);

/**
 * Free an option or argument.
 *
 * @param struct console_item *item
 *   The option or argument.
 */
void console_internal_item_destroy(struct console_item *item);

/**
 * Make a command with copies of its texts. It has no function to run yet.
 *
 * @param struct console *console
 *   The console that it belongs to.
 * @param const char *name
 *   Its name.
 * @param const char *description
 *   What it does.
 *
 * @return struct console_command*
 *   The command, which console_internal_command_destroy() frees; NULL when there is no memory
 *   left.
 */
struct console_command* console_internal_command_create(struct console *console, const char *name, const char *description);

/**
 * Free a command, with its options and arguments.
 *
 * @param struct console_command *command
 *   The command.
 */
void console_internal_command_destroy(struct console_command *command);

/**
 * Add a command to a console, which frees it from now on.
 *
 * @param struct console *console
 *   The console.
 * @param struct console_command *command
 *   The command.
 *
 * @return bool
 *   true on success. false when there is no memory left; the command still belongs to the caller.
 */
bool console_internal_add_command(struct console *console, struct console_command *command);

/**
 * Add an option or argument to a command, which frees it from now on.
 *
 * @param struct console_command *command
 *   The command.
 * @param struct console_item *item
 *   The option or argument.
 *
 * @return bool
 *   true on success. false when there is no memory left; the item still belongs to the caller.
 */
bool console_internal_add_item(struct console_command *command, struct console_item *item);

/**
 * Get one of the commands of a console.
 *
 * @param const struct console *console
 *   The console.
 * @param size_t index
 *   Which one, from 0, and less than its count.
 *
 * @return struct console_command*
 *   The command.
 */
struct console_command* console_internal_get_command(const struct console *console, size_t index);

/**
 * Get one of the options and arguments of a command.
 *
 * @param const struct console_command *command
 *   The command.
 * @param size_t index
 *   Which one, from 0, and less than their count.
 *
 * @return struct console_item*
 *   The option or argument.
 */
struct console_item* console_internal_get_item(const struct console_command *command, size_t index);

/**
 * Find a command by its name.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   The name.
 *
 * @return struct console_command*
 *   The command; NULL when there is none with this name.
 */
struct console_command* console_internal_find_command(const struct console *console, const char *name);

/**
 * Find an option or argument by its name.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *name
 *   The name, without hyphens. It needs no zero byte at its end.
 * @param size_t length
 *   The length of the name.
 *
 * @return const struct console_item*
 *   The option or argument; NULL when there is none with this name.
 */
const struct console_item* console_internal_find_item(const struct console_command *command, const char *name, size_t length);

/**
 * Find the option of a command that an argument of the command line names.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *text
 *   The argument, which begins with a hyphen and has another character behind it.
 * @param size_t length
 *   The length of the name, with the hyphens.
 *
 * @return const struct console_item*
 *   The option; NULL when the command describes none with this name.
 */
const struct console_item* console_internal_find_option(const struct console_command *command, const char *text, size_t length);

/**
 * Tell whether an option or argument must be given.
 *
 * @param enum console_use use
 *   How many times it is given.
 *
 * @return bool
 *   true when it must; otherwise false.
 */
bool console_internal_is_required(enum console_use use);

/**
 * Tell whether an option or argument can be given more than once, each time with a
 * value of its own.
 *
 * @param enum console_use use
 *   How many times it is given.
 *
 * @return bool
 *   true when it can; otherwise false.
 */
bool console_internal_is_repeated(enum console_use use);

#endif // COMMAND_H
