/**
 * @file structs.h
 * @brief The structs that several files of the library share.
 */
#ifndef STRUCTS_H
#define STRUCTS_H

#include <stdio.h>
#include "../include/console.h"
#include "list.h"
#include "screen.h"

/**
 * The room for the first mistake of a description. A longer text is cut.
 */
#define CONSOLE_MISTAKE_SIZE 256

/**
 * The most characters in a name.
 */
#define CONSOLE_MAX_NAME_LENGTH 63

/**
 * The library's own command, and its option of every command.
 */
#define CONSOLE_HELP_NAME "help"

/**
 * That option as the user writes it.
 */
#define CONSOLE_HELP_OPTION "--" CONSOLE_HELP_NAME

/**
 * The option of every command that shows errors only.
 */
#define CONSOLE_QUIET_NAME "quiet"

/**
 * That option as the user writes it.
 */
#define CONSOLE_QUIET_OPTION "--" CONSOLE_QUIET_NAME

/**
 * The option of every command that shows details too.
 */
#define CONSOLE_VERBOSE_NAME "verbose"

/**
 * That option as the user writes it.
 */
#define CONSOLE_VERBOSE_OPTION "--" CONSOLE_VERBOSE_NAME

/**
 * The library's option that stands without a command.
 */
#define CONSOLE_VERSION_NAME "version"

/**
 * That option as the user writes it.
 */
#define CONSOLE_VERSION_OPTION "--" CONSOLE_VERSION_NAME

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
  CONSOLE_ROLE_ARGUMENT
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
  CONSOLE_ITEM_CHOICE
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
   * @var uint64_t number.
   */
  uint64_t number;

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
   * @var uint64_t minimum_number.
   */
  uint64_t minimum_number;

  /**
   * The largest whole number it takes.
   *
   * @var uint64_t maximum_number.
   */
  uint64_t maximum_number;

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
   * Its options and arguments, each a struct console_item, in the order they
   * were described.
   *
   * @var struct console_list items.
   */
  struct console_list items;
};

/**
 * A program. It owns its texts and its commands.
 */
struct console {

  /**
   * The program's name; NULL when it is missing, which is a mistake.
   *
   * @var char *name.
   */
  char *name;

  /**
   * The program's version; NULL when it or the name is missing.
   *
   * @var char *version.
   */
  char *version;

  /**
   * Its commands, each a struct console_command, in the order they were
   * described.
   *
   * @var struct console_list commands.
   */
  struct console_list commands;

  /**
   * The first mistake of the description; empty without one.
   *
   * @var char mistake[CONSOLE_MISTAKE_SIZE].
   */
  char mistake[CONSOLE_MISTAKE_SIZE];

  /**
   * The command that runs now; NULL when none does. When a command runs another
   * one, it is the inner one.
   *
   * @var const struct console_command *running_command.
   */
  const struct console_command *running_command;

  /**
   * 1 when the command that runs asked for something it doesn't have, or
   * described something; otherwise 0.
   *
   * @var int has_command_mistake.
   */
  int has_command_mistake;

  /**
   * Where results go. It is the program's, and is never closed here.
   *
   * @var FILE *output.
   */
  FILE *output;

  /**
   * Where errors go. It is the program's, and is never closed here.
   *
   * @var FILE *error_output.
   */
  FILE *error_output;

  /**
   * Shows the messages of liblogger on the error output while a command runs.
   *
   * @var struct console_screen screen.
   */
  struct console_screen screen;
};

/**
 * The values of one command line. The texts belong to the command line.
 */
struct console_input {

  /**
   * The command they are for.
   *
   * @var const struct console_command *command.
   */
  const struct console_command *command;

  /**
   * The values, the ones of one item after another. Those of one item are in
   * the order they were given.
   *
   * @var struct console_value *values.
   */
  struct console_value *values;

  /**
   * Where the values of each item start. One more number follows the last item,
   * so the values of item i end where those of item i + 1 start.
   *
   * @var size_t *starts.
   */
  size_t *starts;

  /**
   * The least important message that is shown while the command runs.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;
};

#endif // STRUCTS_H
