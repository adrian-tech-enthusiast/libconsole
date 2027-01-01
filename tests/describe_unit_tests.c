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
 * @file describe_unit_tests.c
 * @brief Test what a program can describe, and each mistake of a description.
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "describe_unit_tests.h"
#include "sample_program.h"

/**
 * The functions that these tests check.
 */
#define SUBJECT "console_add_command() and the others"

/**
 * A name with the most characters there can be, 63, and one with one more.
 */
#define LONGEST_NAME "a23456789-123456789-123456789-123456789-123456789-123456789-123"
#define TOO_LONG_NAME LONGEST_NAME "4"

/**
 * The most bytes of a name that a mistake shows. Three dots stand behind a longer one.
 */
#define SHOWN_LENGTH 80

/**
 * The length of a name that is much too long, and the room for one with a zero byte.
 */
#define LONG_LENGTH 249
#define LONG_SIZE (LONG_LENGTH + 1)

/**
 * The room for a whole mistake.
 */
#define ERROR_SIZE 400

/**
 * The lengths of the defaults that are refused: some are shown whole, and others are cut.
 */
#define FIRST_LENGTH 56
#define LENGTH_COUNT 50

/**
 * The most calls that a mistake takes.
 */
#define MAX_CALL_COUNT 5

/**
 * The function that a call goes to.
 */
enum call_kind {

  /**
   * None: the calls before this one were all.
   */
  NO_CALL,

  /**
   * console_add_command(). The calls after it go to the new command.
   */
  ADD_COMMAND,

  /**
   * console_add_command(), with NULL for the function.
   */
  ADD_IDLE_COMMAND,

  /**
   * console_add_flag().
   */
  ADD_FLAG,

  /**
   * console_add_text_option().
   */
  ADD_TEXT,

  /**
   * console_add_number_option().
   */
  ADD_NUMBER,

  /**
   * console_add_decimal_option().
   */
  ADD_DECIMAL,

  /**
   * console_add_choice_option().
   */
  ADD_CHOICE,

  /**
   * console_add_argument().
   */
  ADD_ARGUMENT,

  /**
   * console_add_choice_argument().
   */
  ADD_CHOICE_ARGUMENT,
};

/**
 * One call of a function that describes. Its function takes what it needs.
 */
struct call {

  /**
   * The function.
   *
   * @var enum call_kind kind.
   */
  enum call_kind kind;

  /**
   * The name of the command, the option or the argument.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The word for the value.
   *
   * @var const char *value.
   */
  const char *value;

  /**
   * The description.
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
   * The default.
   *
   * @var const char *default_value.
   */
  const char *default_value;

  /**
   * The name of the option that it needs.
   *
   * @var const char *needs.
   */
  const char *needs;

  /**
   * The smallest number.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The largest number.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * The words of a choice, which end with NULL.
   *
   * @var const char *const *words.
   */
  const char *const *words;
};

/**
 * A program with one mistake.
 */
struct mistake_case {

  /**
   * What is wrong.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The calls that make the mistake. The first ones go to the command "resize",
   * which has the argument "photo" and the options "width", "tag" and "force".
   *
   * @var struct call calls[MAX_CALL_COUNT].
   */
  struct call calls[MAX_CALL_COUNT];

  /**
   * The error that every run then reports.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * Two words for a choice.
 */
static const char *const words[] = {"jpeg", "png", NULL};

/**
 * A list without words.
 */
static const char *const no_words[] = {NULL};

/**
 * A list with an empty word.
 */
static const char *const words_with_empty[] = {"jpeg", "", NULL};

/**
 * A list whose first word is NULL, so that it ends there.
 */
static const char *const words_with_null[] = {NULL, "jpeg", NULL};

/**
 * A list with the same word twice.
 */
static const char *const words_with_double[] = {"jpeg", "png", "jpeg", NULL};

/**
 * A list with the same word twice, side by side.
 */
static const char *const words_with_pair[] = {"jpeg", "png", "png", NULL};

/**
 * The mistakes, each with the text that every run reports.
 */
static const struct mistake_case mistake_cases[] = {
  {
    "a command without a name",
    {{.kind = ADD_COMMAND, .text = "does nothing"}},
    "a command has no name.",
  },
  {
    "a command with a capital",
    {{.kind = ADD_COMMAND, .name = "Show", .text = "does nothing"}},
    "the command 'Show' can't have this name.",
  },
  {
    "a command with an empty name",
    {{.kind = ADD_COMMAND, .name = "", .text = "does nothing"}},
    "the command '' can't have this name.",
  },
  {
    "a command named help",
    {{.kind = ADD_COMMAND, .name = "help", .text = "does nothing"}},
    "the command 'help' is taken by the library.",
  },
  {
    "a command described twice",
    {{.kind = ADD_COMMAND, .name = "other", .text = "does nothing"}},
    "the command 'other' is described twice.",
  },
  {
    "a command without a description",
    {{.kind = ADD_COMMAND, .name = "show"}},
    "the command 'show' has an empty text.",
  },
  {
    "a command with an empty description",
    {{.kind = ADD_COMMAND, .name = "show", .text = ""}},
    "the command 'show' has an empty text.",
  },
  {
    "a command without a function",
    {{.kind = ADD_IDLE_COMMAND, .name = "show", .text = "does nothing"}},
    "the command 'show' has no function to run.",
  },
  {
    "an option without a name",
    {{.kind = ADD_FLAG, .text = "a flag"}},
    "the command 'resize' has an option or argument without a name.",
  },
  {
    "a name of 64 characters",
    {{.kind = ADD_FLAG, .name = TOO_LONG_NAME, .text = "a flag"}},
    "the command 'resize': '" TOO_LONG_NAME "' can't be a name.",
  },
  {
    "a name that starts with a digit",
    {{.kind = ADD_TEXT, .name = "2x", .value = "text", .text = "a text"}},
    "the command 'resize': '2x' can't be a name.",
  },
  {
    "a name that starts with a hyphen",
    {{.kind = ADD_FLAG, .name = "-force", .text = "a flag"}},
    "the command 'resize': '-force' can't be a name.",
  },
  {
    "a name with an underscore",
    {{.kind = ADD_FLAG, .name = "tag_size", .text = "a flag"}},
    "the command 'resize': 'tag_size' can't be a name.",
  },
  {
    "an option named help",
    {{.kind = ADD_FLAG, .name = "help", .text = "a flag"}},
    "the command 'resize': 'help' is taken by the library.",
  },
  {
    "an option named quiet",
    {{.kind = ADD_TEXT, .name = "quiet", .value = "text", .text = "a text"}},
    "the command 'resize': 'quiet' is taken by the library.",
  },
  {
    "an argument named verbose",
    {{.kind = ADD_ARGUMENT, .name = "verbose", .text = "a text"}},
    "the command 'resize': 'verbose' is taken by the library.",
  },
  {
    "an option named as an argument",
    {{.kind = ADD_FLAG, .name = "photo", .text = "a flag"}},
    "the command 'resize': 'photo' is described twice.",
  },
  {
    "an argument named as an option",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag"}, {.kind = ADD_ARGUMENT, .name = "fast", .text = "a text"}},
    "the command 'resize': 'fast' is described twice.",
  },
  {
    "two options with one name",
    {{.kind = ADD_NUMBER, .name = "size", .value = "n", .text = "a number", .maximum = 9}, {.kind = ADD_TEXT, .name = "size", .value = "text", .text = "a text"}},
    "the command 'resize': 'size' is described twice.",
  },
  {
    "an option without a description",
    {{.kind = ADD_FLAG, .name = "fast"}},
    "the command 'resize': 'fast' has an empty text.",
  },
  {
    "an option with an empty description",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = ""}},
    "the command 'resize': 'title' has an empty text.",
  },
  {
    "an option without a word for its value",
    {{.kind = ADD_TEXT, .name = "title", .text = "a text"}},
    "the command 'resize': 'title' has an empty text.",
  },
  {
    "an option with an empty word for its value",
    {{.kind = ADD_NUMBER, .name = "height", .value = "", .text = "a number", .maximum = 9}},
    "the command 'resize': 'height' has an empty text.",
  },
  {
    "a minimum above the maximum",
    {
      {.kind = ADD_NUMBER, .name = "one", .value = "n", .text = "a number", .minimum = 5, .maximum = 5},
      {.kind = ADD_NUMBER, .name = "height", .value = "n", .text = "a number", .minimum = 6, .maximum = 5},
    },
    "the command 'resize': 'height' has limits that no number fits.",
  },
  {
    "a decimal minimum above the maximum",
    {
      {.kind = ADD_DECIMAL, .name = "one", .value = "x", .text = "a number", .minimum = 0.5, .maximum = 0.5},
      {.kind = ADD_DECIMAL, .name = "scale", .value = "x", .text = "a number", .minimum = 0.5, .maximum = 0.25},
    },
    "the command 'resize': 'scale' has limits that no number fits.",
  },
  {
    "a minimum that isn't a number",
    {{.kind = ADD_DECIMAL, .name = "scale", .value = "x", .text = "a number", .minimum = (double)NAN, .maximum = 1}},
    "the command 'resize': 'scale' has limits that no number fits.",
  },
  {
    "a maximum that isn't a number",
    {{.kind = ADD_DECIMAL, .name = "scale", .value = "x", .text = "a number", .maximum = (double)NAN}},
    "the command 'resize': 'scale' has limits that no number fits.",
  },
  {
    "a minimum of INFINITY",
    {{.kind = ADD_DECIMAL, .name = "scale", .value = "x", .text = "a number", .minimum = HUGE_VAL, .maximum = HUGE_VAL}},
    "the command 'resize': 'scale' has limits that no number fits.",
  },
  {
    "a maximum of -INFINITY",
    {{.kind = ADD_DECIMAL, .name = "scale", .value = "x", .text = "a number", .minimum = -HUGE_VAL, .maximum = -HUGE_VAL}},
    "the command 'resize': 'scale' has limits that no number fits.",
  },
  {
    "a word for the value and a description in the wrong order",
    {{.kind = ADD_TEXT, .name = "out", .value = "where the copies go", .text = "dir"}},
    "the command 'resize': 'out' can't have the value name 'where the copies go'.",
  },
  {
    "a word for the value with a letter outside of ASCII",
    {{.kind = ADD_NUMBER, .name = "size", .value = "tama\xC3\xB1o", .text = "a number", .maximum = 9}},
    "the command 'resize': 'size' can't have the value name 'tama\xC3\xB1o'.",
  },
  {
    "a word for the value with its own brackets",
    {{.kind = ADD_CHOICE, .name = "format", .value = "<name>", .text = "a word", .words = words}},
    "the command 'resize': 'format' can't have the value name '<name>'.",
  },
  {
    "a word for the value of 64 characters",
    {{.kind = ADD_DECIMAL, .name = "scale", .value = LONGEST_NAME "x", .text = "a number", .maximum = 9}},
    "the command 'resize': 'scale' can't have the value name '" LONGEST_NAME "x'.",
  },
  {
    "a use that doesn't exist",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .use = (enum console_use)(CONSOLE_AT_LEAST_ONCE + 1)}},
    "the command 'resize': 'title' has a use that doesn't exist.",
  },
  {
    "an argument with a use that doesn't exist",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "photo", .text = "a text", .use = (enum console_use)100},
    },
    "the command 'show': 'photo' has a use that doesn't exist.",
  },
  {
    "a required argument after an optional and a required one",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "first", .text = "a text", .use = CONSOLE_REQUIRED},
      {.kind = ADD_ARGUMENT, .name = "second", .text = "a text"},
      {.kind = ADD_ARGUMENT, .name = "third", .text = "a text", .use = CONSOLE_REQUIRED},
    },
    "the command 'show': 'third' can't follow the argument before it.",
  },
  {
    "a list of words that is NULL",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word"}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "a list without words",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = no_words}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "an empty word",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_empty}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "a word that is NULL",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_null}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "the same word twice",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_double}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "the same word twice, side by side",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_pair}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "an argument without words",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_CHOICE_ARGUMENT, .name = "order", .text = "a word"},
    },
    "the command 'show': 'order' has a list of words that is empty or wrong.",
  },
  {
    "a required argument after an optional one",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "first", .text = "a text"},
      {.kind = ADD_FLAG, .name = "fast", .text = "a flag"},
      {.kind = ADD_ARGUMENT, .name = "second", .text = "a text"},
      {.kind = ADD_ARGUMENT, .name = "third", .text = "a text", .use = CONSOLE_REQUIRED},
    },
    "the command 'show': 'third' can't follow the argument before it.",
  },
  {
    "one that is given at least once after an optional one",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "first", .text = "a text"},
      {.kind = ADD_ARGUMENT, .name = "second", .text = "a text", .use = CONSOLE_AT_LEAST_ONCE},
    },
    "the command 'show': 'second' can't follow the argument before it.",
  },
  {
    "an argument after a repeated one",
    {{.kind = ADD_ARGUMENT, .name = "folder", .text = "a text"}},
    "the command 'resize': 'folder' can't follow the argument before it.",
  },
  {
    "an argument after one that is given at least once",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "first", .text = "a text", .use = CONSOLE_AT_LEAST_ONCE},
      {.kind = ADD_ARGUMENT, .name = "second", .text = "a text", .use = CONSOLE_REPEATED},
    },
    "the command 'show': 'second' can't follow the argument before it.",
  },
  {
    "a flag with a word for its value",
    {{.kind = ADD_FLAG, .name = "fast", .value = "n", .text = "a flag"}},
    "the command 'resize': 'fast' is a flag, so it can't have a word for its value.",
  },
  {
    "a required flag",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag", .use = CONSOLE_REQUIRED}},
    "the command 'resize': 'fast' is a flag, so it can't be required or repeated.",
  },
  {
    "a repeated flag",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag", .use = CONSOLE_REPEATED}},
    "the command 'resize': 'fast' is a flag, so it can't be required or repeated.",
  },
  {
    "a default that is refused",
    {
      {.kind = ADD_NUMBER, .name = "height", .value = "n", .text = "a number", .default_value = "1", .minimum = 1, .maximum = 9},
      {.kind = ADD_NUMBER, .name = "depth", .value = "n", .text = "a number", .default_value = "0", .minimum = 1, .maximum = 9},
    },
    "the command 'resize': 'depth' can't have the default '0'.",
  },
  {
    "a default that isn't one of the words",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .default_value = "gif", .words = words}},
    "the command 'resize': 'format' can't have the default 'gif'.",
  },
  {
    "an argument with a default that isn't one of the words",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_CHOICE_ARGUMENT, .name = "order", .text = "a word", .default_value = "gif", .words = words},
    },
    "the command 'show': 'order' can't have the default 'gif'.",
  },
  {
    "an empty default",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .default_value = ""}},
    "the command 'resize': 'title' can't have the default ''.",
  },
  {
    "a default for a flag",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag", .default_value = "yes"}},
    "the command 'resize': 'fast' can't have a default.",
  },
  {
    "a default for a repeated option",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .use = CONSOLE_REPEATED, .default_value = "sea"}},
    "the command 'resize': 'title' can't have a default.",
  },
  {
    "a default for a required option",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .use = CONSOLE_REQUIRED, .default_value = "sea"}},
    "the command 'resize': 'title' can't have a default.",
  },
  {
    "a default for a required argument",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_ARGUMENT, .name = "folder", .text = "a text", .use = CONSOLE_REQUIRED, .default_value = "sea"},
    },
    "the command 'show': 'folder' can't have a default.",
  },
  {
    "an option that needs itself",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .needs = "title"}},
    "the command 'resize': 'title' can't need 'title'.",
  },
  {
    "an option that needs an argument",
    {{.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .needs = "photo"}},
    "the command 'resize': 'title' can't need 'photo'.",
  },
  {
    "a need for an unknown name",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag", .needs = "forec"}},
    "the command 'resize': 'forec' isn't described.",
  },
  {
    "a need for an empty name",
    {{.kind = ADD_FLAG, .name = "fast", .text = "a flag", .needs = ""}},
    "the command 'resize': '' isn't described.",
  },
  {
    "a need for an option of another command",
    {
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_FLAG, .name = "fast", .text = "a flag", .needs = "width"},
    },
    "the command 'show': 'width' isn't described.",
  },
  {
    "the first of three wrong needs",
    {
      {.kind = ADD_FLAG, .name = "fast", .text = "a flag", .needs = "one"},
      {.kind = ADD_FLAG, .name = "slow", .text = "a flag", .needs = "two"},
      {.kind = ADD_COMMAND, .name = "show", .text = "does nothing"},
      {.kind = ADD_FLAG, .name = "all", .text = "a flag", .needs = "three"},
    },
    "the command 'resize': 'one' isn't described.",
  },
  {
    "a wrong need, and another mistake after it",
    {
      {.kind = ADD_FLAG, .name = "fast", .text = "a flag", .needs = "forec"},
      {.kind = ADD_FLAG, .name = "Slow", .text = "a flag"},
    },
    "the command 'resize': 'Slow' can't be a name.",
  },
  {
    "the first of three mistakes",
    {
      {.kind = ADD_FLAG, .name = "fast", .text = "a flag", .default_value = "yes"},
      {.kind = ADD_FLAG, .name = "Slow", .text = "a flag"},
      {.kind = ADD_COMMAND},
    },
    "the command 'resize': 'fast' can't have a default.",
  },
};

/**
 * How a right run ends.
 */
static const struct expected_run success = {.exit_code = CONSOLE_SUCCESS};

/**
 * The command line of a command that has no mistake of its own.
 */
static const char *const other_arguments[] = {"other", NULL};

/**
 * Make one call that describes something.
 *
 * @param struct console *console
 *   The console, for a call that adds a command.
 * @param struct console_command *command
 *   The command, for every other call.
 * @param const struct call *call
 *   The call.
 *
 * @return struct console_command*
 *   The command that the next call goes to: the new one, or the same as before.
 */
static struct console_command* make_call(struct console *console, struct console_command *command, const struct call *call) {
  const struct console_option option = {.name = call->name, .value_name = call->value, .description = call->text, .use = call->use, .default_value = call->default_value, .needs = call->needs};
  const struct console_argument argument = {.name = call->name, .description = call->text, .use = call->use, .default_value = call->default_value};

  // One case for each function of the library.
  switch (call->kind) {
    case ADD_COMMAND:
      return console_add_command(console, call->name, call->text, count_run, NULL);
    case ADD_IDLE_COMMAND:
      return console_add_command(console, call->name, call->text, NULL, NULL);
    case ADD_FLAG:
      console_add_flag(command, &option);
      break;
    case ADD_TEXT:
      console_add_text_option(command, &option);
      break;
    case ADD_NUMBER:
      console_add_number_option(command, &option, (uint64_t)call->minimum, (uint64_t)call->maximum);
      break;
    case ADD_DECIMAL:
      console_add_decimal_option(command, &option, call->minimum, call->maximum);
      break;
    case ADD_CHOICE:
      console_add_choice_option(command, &option, call->words);
      break;
    case ADD_ARGUMENT:
      console_add_argument(command, &argument);
      break;
    case ADD_CHOICE_ARGUMENT:
      console_add_choice_argument(command, &argument, call->words);
      break;
    case NO_CALL:
    default:
      break;
  }
  return command;
}

/**
 * Create the program that each mistake is made in.
 *
 * @param size_t *run_count
 *   Counts the runs of its commands.
 * @param struct console_command **resize
 *   Receives the command "resize".
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_program(size_t *run_count, struct console_command **resize) {
  struct console *console = create_photos_console();

  // The run reports a command that can't be added.
  (void)console_add_command(console, "other", "does nothing", count_run, run_count);
  *resize = console_add_command(console, "resize", "does nothing", count_run, run_count);
  console_add_argument(*resize, &(struct console_argument){.name = "photo", .description = "the photos", .use = CONSOLE_REPEATED});
  console_add_number_option(*resize, &(struct console_option){.name = "width", .value_name = "n", .description = "a number"}, 1, 9);
  console_add_text_option(*resize, &(struct console_option){.name = "tag", .value_name = "text", .description = "a text", .use = CONSOLE_REPEATED});
  console_add_flag(*resize, &(struct console_option){.name = "force", .description = "a flag"});
  return console;
}

/**
 * Check that a mistake is reported, for a right command line, for another command, for a
 * wrong command line, for the help, for the version and for no arguments, and that no
 * command runs.
 *
 * @param const struct mistake_case *line
 *   The mistake.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_mistake(const struct mistake_case *line) {
  const char *const lines[][3] = {{"resize", "a", NULL}, {"other", NULL}, {"rezise", NULL}, {"--help", NULL}, {"--version", NULL}, {NULL}};
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = line->error};
  size_t run_count = 0;
  struct console_command *command = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &command);
  start_capture(&capture, SUBJECT, console);
  for (size_t i = 0; i < MAX_CALL_COUNT; i++) {
    command = make_call(console, command, &line->calls[i]);
  }
  size_t line_count = sizeof(lines) / sizeof(lines[0]);
  size_t right_count = 0;
  for (size_t i = 0; i < line_count; i++) {
    bool is_right = run_and_compare(&capture, lines[i], &expected);
    right_count += (is_right);
  }
  end_capture(&capture);
  return unit_test_report(SUBJECT, line->name, right_count == line_count && run_count == 0);
}

/**
 * Check that a program without a mistake runs, with a certain name of an option.
 *
 * @param const char *option_name
 *   The name of the option, which takes no value.
 * @param const char *argument
 *   The option as the user writes it.
 * @param const char *name
 *   What the check shows.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_right_program(const char *option_name, const char *argument, const char *name) {
  const char *const arguments[] = {"resize", argument, "a", NULL};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  console_add_flag(resize, &(struct console_option){.name = option_name, .description = "a flag"});
  bool is_right = run_and_compare(&capture, arguments, &success);
  end_capture(&capture);
  return unit_test_report(SUBJECT, name, is_right && run_count == 1);
}

/**
 * Check that a required argument can follow another one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_required_arguments(void) {
  const char *const arguments[] = {"move", "here", "there", NULL};
  size_t run_count = 0;
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *move = console_add_command(console, "move", "does nothing", count_run, &run_count);
  console_add_argument(move, &(struct console_argument){.name = "from", .description = "a text", .use = CONSOLE_REQUIRED});
  console_add_argument(move, &(struct console_argument){.name = "to", .description = "a text", .use = CONSOLE_REQUIRED});
  bool is_right = run_and_compare(&capture, arguments, &success);
  end_capture(&capture);
  return unit_test_report(SUBJECT, "two required arguments", is_right && run_count == 1);
}

/**
 * Check that an option or argument is optional when the program doesn't say how many times
 * it is given.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_use(void) {
  const char *const arguments[] = {"show", NULL};
  const char *const full_arguments[] = {"show", "--day", "x", "a", NULL};
  size_t run_count = 0;
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *show = console_add_command(console, "show", "does nothing", count_run, &run_count);
  console_add_text_option(show, &(struct console_option){.name = "day", .value_name = "date", .description = "a day"});
  console_add_argument(show, &(struct console_argument){.name = "photo", .description = "a photo"});
  size_t failures = check_run(&capture, arguments, &success, "without .use, nothing has to be given");
  failures += check_run(&capture, full_arguments, &success, "without .use, each can be given once");
  failures += unit_test_report(SUBJECT, "the command runs both times", run_count == 2);
  end_capture(&capture);
  return failures;
}

/**
 * Check that an option can need one that was described after it.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_later_need(void) {
  const char *const alone[] = {"show", "--first", NULL};
  const char *const together[] = {"show", "--first", "--second", NULL};
  const struct expected_run refusal = {.exit_code = CONSOLE_INVALID, .error = "--first needs --second.", .usage = "photos show [options]"};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *show = console_add_command(console, "show", "does nothing", count_run, NULL);
  console_add_flag(show, &(struct console_option){.name = "first", .description = "a flag", .needs = "second"});
  console_add_flag(show, &(struct console_option){.name = "second", .description = "a flag"});
  size_t failures = check_run(&capture, alone, &refusal, "the first option needs a later one");
  failures += check_run(&capture, together, &success, "the first option and the one it needs");
  end_capture(&capture);
  return failures;
}

/**
 * Check what the console says about a name that no option can have.
 *
 * @param const char *option_name
 *   The name.
 * @param const char *shown_name
 *   What the mistake shows of it.
 * @param const char *name
 *   What the check shows.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shown_name(const char *option_name, const char *shown_name, const char *name) {
  char error[ERROR_SIZE] = "the command 'resize': '";
  append_text(error, sizeof(error), shown_name);
  append_text(error, sizeof(error), "' can't be a name.");
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  console_add_flag(resize, &(struct console_option){.name = option_name, .description = "a flag"});
  size_t failures = check_run(&capture, other_arguments, &expected, name);
  end_capture(&capture);
  return failures;
}

/**
 * Check that a long name of an option is cut, that what is wrong with it stays, and that the
 * mistake is one line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_long_name(void) {
  char name[LONG_SIZE] = "";
  memset(name, 'x', LONG_LENGTH);
  name[3] = '\n';
  char shown_name[LONG_SIZE] = "xxx ";
  memset(&shown_name[4], 'x', SHOWN_LENGTH - 4);
  append_text(shown_name, sizeof(shown_name), "...");
  return check_shown_name(name, shown_name, "a mistake with a long name says what is wrong, on one line");
}

/**
 * Check that a long name of a command is cut too.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_long_command(void) {
  char name[LONG_SIZE] = "";
  memset(name, 'x', LONG_LENGTH);
  char error[ERROR_SIZE] = "the command '";
  size_t start = strlen(error);
  memset(&error[start], 'x', SHOWN_LENGTH);
  append_text(error, sizeof(error), "...' can't have this name.");
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);

  // The run reports it.
  (void)console_add_command(console, name, "does nothing", count_run, &run_count);
  size_t failures = check_run(&capture, other_arguments, &expected, "a mistake with a long name of a command says what is wrong");
  end_capture(&capture);
  return failures;
}

/**
 * Check that the longest mistake is whole: the names of the command and of the option are as long
 * as they can be, and the word for the value is cut.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_longest_mistake(void) {
  char value_name[LONG_SIZE] = "";
  memset(value_name, 'v', LONG_LENGTH);
  char error[ERROR_SIZE] = "the command '" LONGEST_NAME "': '" LONGEST_NAME "' can't have the value name '";
  size_t start = strlen(error);
  memset(&error[start], 'v', SHOWN_LENGTH);
  append_text(error, sizeof(error), "...'.");
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  struct console_command *command = console_add_command(console, LONGEST_NAME, "does nothing", count_run, &run_count);
  console_add_text_option(command, &(struct console_option){.name = LONGEST_NAME, .value_name = value_name, .description = "a text"});
  size_t failures = check_run(&capture, other_arguments, &expected, "the longest mistake is whole");
  end_capture(&capture);
  return failures;
}

/**
 * Check a word for a value that is taken.
 *
 * @param const char *value_name
 *   The word.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_value_name(const char *value_name) {
  const char *const arguments[] = {"resize", "--day=x", "a", NULL};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  console_add_text_option(resize, &(struct console_option){.name = "day", .value_name = value_name, .description = "a day", .use = CONSOLE_REQUIRED});
  bool is_right = run_and_compare(&capture, arguments, &success);
  end_capture(&capture);
  char name[96];
  (void)snprintf(name, sizeof(name), "the value name '%s'", value_name);
  return unit_test_report(SUBJECT, name, is_right && run_count == 1);
}

/**
 * Describe an option or argument with a description that is NULL.
 *
 * @param struct console_command *command
 *   The command.
 * @param size_t kind
 *   Which of the seven functions takes it, from 0.
 */
static void add_nothing(struct console_command *command, size_t kind) {
  switch (kind) {
    case 0:
      console_add_text_option(command, NULL);
      break;
    case 1:
      console_add_number_option(command, NULL, 0, 9);
      break;
    case 2:
      console_add_decimal_option(command, NULL, 0, 9);
      break;
    case 3:
      console_add_choice_option(command, NULL, words);
      break;
    case 4:
      console_add_argument(command, NULL);
      break;
    case 5:
      console_add_flag(command, NULL);
      break;
    default:
      console_add_choice_argument(command, NULL, words);
      break;
  }
}

/**
 * Fill a text with letters of two bytes. When its length is odd, a letter of one byte stands in
 * front of them.
 *
 * @param char *text
 *   Receives the text and a zero byte.
 * @param size_t length
 *   The number of its bytes, at least 1.
 */
static void fill_with_letters(char *text, size_t length) {
  text[0] = 'x';
  for (size_t i = length % 2; i < length; i += 2) {
    memcpy(&text[i], "\xC3\xA9", 2);
  }
  text[length] = '\0';
}

/**
 * Check that a name is cut in front of a letter that has no room for all of its bytes.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_cut_letter(void) {
  char name[LONG_SIZE];
  char shown_name[LONG_SIZE];
  fill_with_letters(name, LONG_LENGTH);
  fill_with_letters(shown_name, SHOWN_LENGTH - 1);
  append_text(shown_name, sizeof(shown_name), "...");
  return check_shown_name(name, shown_name, "a mistake that is cut keeps whole letters");
}

/**
 * Tell whether the mistake about a default that is refused shows it as it should: whole, or cut
 * behind a whole letter.
 *
 * @param size_t length
 *   The number of bytes of the default.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool is_default_shown_right(size_t length) {
  char value[LONG_SIZE];
  char shown_value[LONG_SIZE];
  fill_with_letters(value, length);
  fill_with_letters(shown_value, length);
  if (length > SHOWN_LENGTH) {
    fill_with_letters(shown_value, SHOWN_LENGTH - length % 2);
    append_text(shown_value, sizeof(shown_value), "...");
  }
  char error[ERROR_SIZE] = "the command 'resize': 'depth' can't have the default '";
  append_text(error, sizeof(error), shown_value);
  append_text(error, sizeof(error), "'.");
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = error};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  console_add_number_option(resize, &(struct console_option){.name = "depth", .value_name = "n", .description = "a number", .default_value = value}, 0, 9);
  bool is_right = run_and_compare(&capture, other_arguments, &expected);
  end_capture(&capture);
  return is_right;
}

/**
 * Check that a default is shown whole as long as there is room for it, and that a longer one
 * keeps whole letters.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_cut_defaults(void) {
  size_t right_count = 0;
  for (size_t i = 0; i < LENGTH_COUNT; i++) {
    bool is_right = is_default_shown_right(FIRST_LENGTH + i);
    right_count += (is_right);
  }
  return unit_test_report(SUBJECT, "a default that is cut keeps whole letters, in 50 lengths", right_count == LENGTH_COUNT);
}

/**
 * Check that a description which is NULL is an option or argument without a name.
 *
 * @param size_t kind
 *   Which of the seven functions takes it, as for add_nothing().
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_description(size_t kind) {
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = "the command 'resize' has an option or argument without a name."};
  size_t run_count = 0;
  struct console_command *resize = NULL;
  struct capture capture;
  struct console *console = create_program(&run_count, &resize);
  start_capture(&capture, SUBJECT, console);
  add_nothing(resize, kind);
  char name[64];
  (void)snprintf(name, sizeof(name), "function %zu reports a description that is NULL", kind);
  size_t failures = check_run(&capture, other_arguments, &expected, name);
  end_capture(&capture);
  return failures;
}

/**
 * Compare the format that a command gets with "png". It asks with a description of its own,
 * because the one of the program has changed.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A bool that receives true when they are the same, and otherwise false.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code compare_format(struct console *console, const struct console_input *input, void *context) {
  bool *is_same = context;
  (void)console;
  const struct console_option format_option = {.name = "format"};
  const char *format = console_input_text(input, &format_option);
  *is_same = (strcmp(format, "png") == 0);
  return CONSOLE_SUCCESS;
}

/**
 * Create a program with the command "show", and change every text of its description
 * afterwards.
 *
 * @param bool *is_default_right
 *   Receives true when the command gets the right default, and otherwise false.
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_changed_program(bool *is_default_right) {
  char command_name[] = "show";
  char name[] = "format";
  char first_word[] = "jpeg";
  char default_word[] = "png";
  char needed_name[] = "format";
  const char *list[] = {first_word, "png", NULL};
  struct console *console = create_photos_console();
  struct console_command *show = console_add_command(console, command_name, "does nothing", compare_format, is_default_right);
  console_add_choice_option(show, &(struct console_option){.name = name, .value_name = "name", .description = "a word", .default_value = default_word}, list);
  console_add_flag(show, &(struct console_option){.name = "fast", .description = "a flag", .needs = needed_name});
  command_name[0] = 'X';
  name[0] = 'X';
  first_word[0] = 'X';
  default_word[0] = 'X';
  needed_name[0] = 'X';
  list[1] = NULL;
  return console;
}

/**
 * Check that nothing the program does with its texts afterwards reaches the
 * console.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_copies(void) {
  const char *const wrong_arguments[] = {"show", "--format", "gif", NULL};
  const char *const default_arguments[] = {"show", NULL};
  const char *const lonely_arguments[] = {"show", "--fast", NULL};
  const struct expected_run refusal = {.exit_code = CONSOLE_INVALID, .error = "--format needs one of jpeg, png, not 'gif'.", .usage = "photos show [options]"};
  const struct expected_run need = {.exit_code = CONSOLE_INVALID, .error = "--fast needs --format <name>.", .usage = "photos show [options]"};
  bool is_default_right = false;
  struct capture capture;
  struct console *console = create_changed_program(&is_default_right);
  start_capture(&capture, SUBJECT, console);
  size_t failures = check_run(&capture, wrong_arguments, &refusal, "the texts are copies");
  bool is_right = run_and_compare(&capture, default_arguments, &success);
  failures += unit_test_report(SUBJECT, "the default is a copy", is_right && is_default_right);
  failures += check_run(&capture, lonely_arguments, &need, "the name that is needed is a copy");
  end_capture(&capture);
  return failures;
}

/**
 * Check that a list of words ends at its first NULL, for an option and for an argument.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_list_end(void) {
  const char *const list[] = {"jpeg", "png", NULL, "webp", NULL};
  const char *const option_arguments[] = {"show", "--format", "webp", NULL};
  const char *const argument_arguments[] = {"show", "webp", NULL};
  const struct expected_run option_refusal = {.exit_code = CONSOLE_INVALID, .error = "--format needs one of jpeg, png, not 'webp'.", .usage = "photos show [options] [<kind>]"};
  const struct expected_run argument_refusal = {.exit_code = CONSOLE_INVALID, .error = "<kind> needs one of jpeg, png, not 'webp'.", .usage = "photos show [options] [<kind>]"};
  struct capture capture;
  struct console *console = create_photos_console();
  struct console_command *show = console_add_command(console, "show", "does nothing", count_run, NULL);
  console_add_choice_option(show, &(struct console_option){.name = "format", .value_name = "name", .description = "a word"}, list);
  console_add_choice_argument(show, &(struct console_argument){.name = "kind", .description = "a word"}, list);
  start_capture(&capture, SUBJECT, console);
  size_t failures = check_run(&capture, option_arguments, &option_refusal, "the words of an option end at the first NULL");
  failures += check_run(&capture, argument_arguments, &argument_refusal, "the words of an argument end at the first NULL");
  end_capture(&capture);
  return failures;
}

/**
 * Check that every function takes NULL in place of a console or a command.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_null(void) {
  const struct console_command *command = console_add_command(NULL, "show", "does nothing", count_run, NULL);
  console_add_flag(NULL, &(struct console_option){.name = "fast", .description = "a flag"});
  console_add_text_option(NULL, &(struct console_option){.name = "title", .value_name = "text", .description = "a text"});
  console_add_number_option(NULL, &(struct console_option){.name = "width", .value_name = "n", .description = "a number"}, 0, 9);
  console_add_decimal_option(NULL, &(struct console_option){.name = "scale", .value_name = "x", .description = "a number"}, 0, 9);
  console_add_choice_option(NULL, &(struct console_option){.name = "format", .value_name = "name", .description = "a word"}, words);
  console_add_argument(NULL, &(struct console_argument){.name = "photo", .description = "a text"});
  console_add_choice_argument(NULL, &(struct console_argument){.name = "order", .description = "a word"}, words);

  // This is reached only when none of them used the NULL.
  return unit_test_report(SUBJECT, "each takes NULL for a command", command == NULL);
}

/** {@inheritdoc} */
size_t run_describe_unit_tests(void) {
  // The last one is a description in the wrong place: a single word can't be told from a
  // right one.
  static const char *const value_names[] = {"YYYY-MM-DD", "0-9", LONGEST_NAME, "resizes"};
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(mistake_cases) / sizeof(mistake_cases[0]); i++) {
    failures += check_mistake(&mistake_cases[i]);
  }
  for (size_t i = 0; i < sizeof(value_names) / sizeof(value_names[0]); i++) {
    failures += check_value_name(value_names[i]);
  }
  for (size_t kind = 0; kind < 7; kind++) {
    failures += check_missing_description(kind);
  }
  failures += check_right_program(LONGEST_NAME, "--" LONGEST_NAME, "a name of 63 characters");
  failures += check_right_program("version", "--version", "an option named version, which no command has from the library");
  failures += check_long_name();
  failures += check_long_command();
  failures += check_longest_mistake();
  failures += check_cut_letter();
  failures += check_cut_defaults();
  failures += check_copies();
  failures += check_list_end();
  failures += check_null();
  failures += check_required_arguments();
  failures += check_missing_use();
  failures += check_later_need();
  return failures;
}
