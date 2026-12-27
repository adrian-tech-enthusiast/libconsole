/**
 * @file describe_unit_tests.c
 * @brief Test what a program can describe, and each mistake of a description.
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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
 * The room for a mistake that the console keeps, without its zero byte.
 */
#define KEPT_LENGTH 255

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

  /**
   * console_set_default().
   */
  SET_DEFAULT,

  /**
   * console_set_need().
   */
  SET_NEED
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
   * The word for the value, the default, or the name that is needed.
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
   * The words of a choice.
   *
   * @var const char *const *words.
   */
  const char *const *words;

  /**
   * The number of words.
   *
   * @var size_t word_count.
   */
  size_t word_count;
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
static const char *const words[] = {"jpeg", "png"};

/**
 * A list with an empty word.
 */
static const char *const words_with_empty[] = {"jpeg", ""};

/**
 * A list with a word that is NULL.
 */
static const char *const words_with_null[] = {NULL, "jpeg"};

/**
 * A list with the same word twice.
 */
static const char *const words_with_double[] = {"jpeg", "png", "jpeg"};

/**
 * Do nothing but count the run, as the command of a test.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   An int that counts the runs, or NULL.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_nothing(struct console *console, const struct console_input *input, void *context) {
  (void)console;
  (void)input;
  if (context != NULL) {
    int *run_count = context;
    (*run_count)++;
  }
  return CONSOLE_SUCCESS;
}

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
    "the command 'Show': 'Show' can't be a name.",
  },
  {
    "a command with an empty name",
    {{.kind = ADD_COMMAND, .name = "", .text = "does nothing"}},
    "the command '': '' can't be a name.",
  },
  {
    "a command named help",
    {{.kind = ADD_COMMAND, .name = "help", .text = "does nothing"}},
    "the command 'help': the name 'help' is taken by the library.",
  },
  {
    "a command described twice",
    {{.kind = ADD_COMMAND, .name = "other", .text = "does nothing"}},
    "the command 'other': 'other' is described twice.",
  },
  {
    "a command without a description",
    {{.kind = ADD_COMMAND, .name = "show"}},
    "the command 'show': 'show' has an empty text.",
  },
  {
    "a command with an empty description",
    {{.kind = ADD_COMMAND, .name = "show", .text = ""}},
    "the command 'show': 'show' has an empty text.",
  },
  {
    "a command without a function",
    {{.kind = ADD_IDLE_COMMAND, .name = "show", .text = "does nothing"}},
    "the command 'show': it has no function to run.",
  },
  {
    "an option without a name",
    {{.kind = ADD_FLAG, .text = "a flag"}},
    "the command 'resize': an option or argument has no name.",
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
    "the command 'resize': the name 'help' is taken by the library.",
  },
  {
    "an option named quiet",
    {{.kind = ADD_TEXT, .name = "quiet", .value = "text", .text = "a text"}},
    "the command 'resize': the name 'quiet' is taken by the library.",
  },
  {
    "an argument named verbose",
    {{.kind = ADD_ARGUMENT, .name = "verbose", .text = "a text"}},
    "the command 'resize': the name 'verbose' is taken by the library.",
  },
  {
    "an option named as an argument",
    {{.kind = ADD_FLAG, .name = "photo", .text = "a flag"}},
    "the command 'resize': 'photo' is described twice.",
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
    {{.kind = ADD_CHOICE, .name = "format", .value = "<name>", .text = "a word", .words = words, .word_count = 2}},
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
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .word_count = 2}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "a list without words",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "an empty word",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_empty, .word_count = 2}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "a word that is NULL",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_null, .word_count = 2}},
    "the command 'resize': 'format' has a list of words that is empty or wrong.",
  },
  {
    "the same word twice",
    {{.kind = ADD_CHOICE, .name = "format", .value = "name", .text = "a word", .words = words_with_double, .word_count = 3}},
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
    "a default that is refused",
    {
      {.kind = SET_DEFAULT, .name = "width", .value = "7"},
      {.kind = SET_DEFAULT, .name = "width", .value = "0"},
    },
    "the command 'resize': 'width' can't have the default '0'.",
  },
  {
    "an empty default",
    {
      {.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text"},
      {.kind = SET_DEFAULT, .name = "title", .value = ""},
    },
    "the command 'resize': 'title' can't have the default ''.",
  },
  {
    "a default that is NULL",
    {{.kind = SET_DEFAULT, .name = "width"}},
    "the command 'resize': 'width' has an empty text.",
  },
  {
    "a default for a flag",
    {{.kind = SET_DEFAULT, .name = "force", .value = "yes"}},
    "the command 'resize': 'force' can't have a default.",
  },
  {
    "a default for a repeated option",
    {{.kind = SET_DEFAULT, .name = "tag", .value = "sea"}},
    "the command 'resize': 'tag' can't have a default.",
  },
  {
    "a default for a required option",
    {
      {.kind = ADD_TEXT, .name = "title", .value = "text", .text = "a text", .use = CONSOLE_REQUIRED},
      {.kind = SET_DEFAULT, .name = "title", .value = "sea"},
    },
    "the command 'resize': 'title' can't have a default.",
  },
  {
    "a default for an unknown name",
    {{.kind = SET_DEFAULT, .name = "widht", .value = "7"}},
    "the command 'resize': 'widht' isn't described.",
  },
  {
    "a default without a name",
    {{.kind = SET_DEFAULT, .value = "7"}},
    "the command 'resize': an option or argument has no name.",
  },
  {
    "an option that needs itself",
    {{.kind = SET_NEED, .name = "tag", .value = "tag"}},
    "the command 'resize': 'tag' can't need 'tag'.",
  },
  {
    "an option that needs an argument",
    {{.kind = SET_NEED, .name = "tag", .value = "photo"}},
    "the command 'resize': 'tag' can't need 'photo'.",
  },
  {
    "an argument that needs an option",
    {{.kind = SET_NEED, .name = "photo", .value = "tag"}},
    "the command 'resize': 'photo' can't need 'tag'.",
  },
  {
    "an option that needs two others",
    {
      {.kind = SET_NEED, .name = "tag", .value = "force"},
      {.kind = SET_NEED, .name = "tag", .value = "width"},
    },
    "the command 'resize': 'tag' can't need 'width'.",
  },
  {
    "a need for an unknown name",
    {{.kind = SET_NEED, .name = "tag", .value = "forec"}},
    "the command 'resize': 'forec' isn't described.",
  },
  {
    "a need of an unknown name",
    {{.kind = SET_NEED, .name = "gat", .value = "force"}},
    "the command 'resize': 'gat' isn't described.",
  },
  {
    "a need without a name",
    {{.kind = SET_NEED, .name = "tag"}},
    "the command 'resize': an option or argument has no name.",
  },
  {
    "the first of three mistakes",
    {
      {.kind = SET_DEFAULT, .name = "force", .value = "yes"},
      {.kind = ADD_FLAG, .name = "Fast", .text = "a flag"},
      {.kind = ADD_COMMAND},
    },
    "the command 'resize': 'force' can't have a default.",
  },
};

/**
 * Make one call that describes an option or argument.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct call *call
 *   The call, for one of the functions that add.
 */
static void make_item_call(struct console_command *command, const struct call *call) {
  const struct console_option option = {.name = call->name, .value_name = call->value, .description = call->text, .use = call->use};
  const struct console_argument argument = {.name = call->name, .description = call->text, .use = call->use};
  switch (call->kind) {
    case ADD_FLAG:
      console_add_flag(command, call->name, call->text);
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
      console_add_choice_option(command, &option, call->words, call->word_count);
      break;
    case ADD_ARGUMENT:
      console_add_argument(command, &argument);
      break;
    case ADD_CHOICE_ARGUMENT:
      console_add_choice_argument(command, &argument, call->words, call->word_count);
      break;
    case NO_CALL:
    case ADD_COMMAND:
    case ADD_IDLE_COMMAND:
    case SET_DEFAULT:
    case SET_NEED:
    default:
      // make_calls() makes the calls that describe no option or argument.
      break;
  }
}

/**
 * Make the calls of a mistake.
 *
 * @param struct console *console
 *   The console.
 * @param struct console_command *command
 *   The command that the first calls go to.
 * @param const struct call *calls
 *   The calls, MAX_CALL_COUNT of them.
 */
static void make_calls(struct console *console, struct console_command *command, const struct call *calls) {
  struct console_command *last_command = command;
  for (size_t i = 0; i < MAX_CALL_COUNT; i++) {
    const struct call *call = &calls[i];
    if (call->kind == ADD_COMMAND) {
      last_command = console_add_command(console, call->name, call->text, run_nothing, NULL);
    } else if (call->kind == ADD_IDLE_COMMAND) {
      last_command = console_add_command(console, call->name, call->text, NULL, NULL);
    } else if (call->kind == SET_DEFAULT) {
      console_set_default(last_command, call->name, call->value);
    } else if (call->kind == SET_NEED) {
      console_set_need(last_command, call->name, call->value);
    } else {
      make_item_call(last_command, call);
    }
  }
}

/**
 * Create the program that each mistake is made in.
 *
 * @param int *run_count
 *   Counts the runs of its commands.
 * @param struct console_command **resize
 *   Receives the command "resize".
 *
 * @return struct console*
 *   The program.
 */
static struct console *create_program(int *run_count, struct console_command **resize) {
  struct console *console = console_create("photos", "1.2.0");
  // The run reports a command that can't be added.
  (void)console_add_command(console, "other", "does nothing", run_nothing, run_count);
  *resize = console_add_command(console, "resize", "does nothing", run_nothing, run_count);
  console_add_argument(*resize, &(struct console_argument){.name = "photo", .description = "the photos", .use = CONSOLE_REPEATED});
  console_add_number_option(*resize, &(struct console_option){.name = "width", .value_name = "n", .description = "a number", .use = CONSOLE_OPTIONAL}, 1, 9);
  console_add_text_option(*resize, &(struct console_option){.name = "tag", .value_name = "text", .description = "a text", .use = CONSOLE_REPEATED});
  console_add_flag(*resize, "force", "a flag");
  return console;
}

/**
 * Check that each mistake is reported, for a right command line, for another
 * command, for a wrong command line, for the help, for the version and for no
 * arguments, and that no command runs.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_mistakes(void) {
  const char *const lines[][3] = {{"resize", "a", NULL}, {"other", NULL}, {"rezise", NULL}, {"--help", NULL}, {"--version", NULL}, {NULL}};
  size_t line_count = sizeof(lines) / sizeof(lines[0]);
  size_t case_count = sizeof(mistake_cases) / sizeof(mistake_cases[0]);
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < case_count; i++) {
    int run_count = 0;
    struct console_command *resize = NULL;
    struct console *console = create_program(&run_count, &resize);
    make_calls(console, resize, mistake_cases[i].calls);
    int is_right = 1;
    for (size_t j = 0; j < line_count; j++) {
      int exit_code = run_captured(&capture, console, lines[j]);
      int has_error = has_only_error(&capture, mistake_cases[i].error);
      is_right = is_right != 0 && exit_code == CONSOLE_FAILURE && has_error != 0;
    }
    failures += unit_test_report(SUBJECT, is_right != 0 && run_count == 0, mistake_cases[i].name);
    console_destroy(console);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check that a program without a mistake runs, with the longest name there is.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_right_program(void) {
  const char *const arguments[] = {"resize", "--" LONGEST_NAME, "a", NULL};
  struct capture capture;
  start_capture(&capture);
  int run_count = 0;
  struct console_command *resize = NULL;
  struct console *console = create_program(&run_count, &resize);
  console_add_flag(resize, LONGEST_NAME, "a flag");
  int exit_code = run_captured(&capture, console, arguments);
  int is_silent = has_only_error(&capture, "");
  int is_right = exit_code == CONSOLE_SUCCESS && run_count == 1 && is_silent != 0;
  console_destroy(console);
  end_capture(&capture);
  return unit_test_report(SUBJECT, is_right, "a name of 63 characters");
}

/**
 * Check that a required argument can follow another one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_required_arguments(void) {
  const char *const arguments[] = {"move", "here", "there", NULL};
  struct capture capture;
  start_capture(&capture);
  int run_count = 0;
  struct console *console = console_create("photos", "1.2.0");
  struct console_command *move = console_add_command(console, "move", "does nothing", run_nothing, &run_count);
  console_add_argument(move, &(struct console_argument){.name = "from", .description = "a text", .use = CONSOLE_REQUIRED});
  console_add_argument(move, &(struct console_argument){.name = "to", .description = "a text", .use = CONSOLE_REQUIRED});
  int exit_code = run_captured(&capture, console, arguments);
  int is_silent = has_only_error(&capture, "");
  console_destroy(console);
  end_capture(&capture);
  return unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && run_count == 1 && is_silent != 0, "two required arguments");
}

/**
 * Check that an option can need one that was described after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_later_need(void) {
  const char *const alone[] = {"show", "--first", NULL};
  const char *const together[] = {"show", "--first", "--second", NULL};
  struct capture capture;
  start_capture(&capture);
  int run_count = 0;
  struct console *console = console_create("photos", "1.2.0");
  struct console_command *show = console_add_command(console, "show", "does nothing", run_nothing, &run_count);
  console_add_flag(show, "first", "a flag");
  console_add_flag(show, "second", "a flag");
  console_set_need(show, "first", "second");
  int exit_code = run_captured(&capture, console, alone);
  int is_error_right = has_error_and_usage(&capture, "--first needs --second.", "photos show [options]");
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_INVALID && is_error_right != 0, "the first option needs a later one");
  exit_code = run_captured(&capture, console, together);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && run_count == 1, "the first option and the one it needs");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check that a mistake that is longer than its room is cut, and stays one line.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_long_mistake(void) {
  const char *const arguments[] = {"other", NULL};
  char name[2 * KEPT_LENGTH];
  memset(name, 'x', sizeof(name));
  name[3] = '\n';
  name[sizeof(name) - 1] = '\0';
  struct capture capture;
  start_capture(&capture);
  int run_count = 0;
  struct console_command *resize = NULL;
  struct console *console = create_program(&run_count, &resize);
  console_add_flag(resize, name, "a flag");
  int exit_code = run_captured(&capture, console, arguments);
  size_t length = strlen(capture.errors);
  size_t first_line_length = strcspn(capture.errors, "\n");
  int is_start_right = (strncmp(capture.errors, "Error: the command 'resize': 'xxx xxx", 37) == 0);
  // "Error: " comes before the kept text, and a line break after it.
  int is_length_right = length == (7 + KEPT_LENGTH + 1) && first_line_length == (length - 1);
  console_destroy(console);
  end_capture(&capture);
  return unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_start_right != 0 && is_length_right != 0, "a mistake that is cut");
}

/**
 * Check the words for a value that are taken. The last one is a description in the wrong
 * place: a single word can't be told from a right one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_value_names(void) {
  static const char *const value_names[] = {"YYYY-MM-DD", "0-9", LONGEST_NAME, "resizes"};
  const char *const arguments[] = {"resize", "--day=x", "a", NULL};
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(value_names) / sizeof(value_names[0]); i++) {
    int run_count = 0;
    struct console_command *resize = NULL;
    struct console *console = create_program(&run_count, &resize);
    console_add_text_option(resize, &(struct console_option){.name = "day", .value_name = value_names[i], .description = "a day", .use = CONSOLE_REQUIRED});
    int exit_code = run_captured(&capture, console, arguments);
    int is_silent = has_only_error(&capture, "");
    console_destroy(console);
    char name[96];
    (void)snprintf(name, sizeof(name), "the value name '%s'", value_names[i]);
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && run_count == 1 && is_silent != 0, name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Describe an option or argument with a description that is NULL.
 *
 * @param struct console_command *command
 *   The command.
 * @param int kind
 *   Which of the six functions takes it, from 0.
 */
static void add_nothing(struct console_command *command, int kind) {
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
      console_add_choice_option(command, NULL, words, 2);
      break;
    case 4:
      console_add_argument(command, NULL);
      break;
    default:
      console_add_choice_argument(command, NULL, words, 2);
      break;
  }
}

/**
 * Check that a mistake is cut in front of a letter that has no room for all of its bytes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_cut_letter(void) {
  const char *const arguments[] = {"other", NULL};
  // One letter of one byte, and then letters of two: the room ends inside one of them.
  char name[2 * KEPT_LENGTH] = "x";
  for (size_t i = 1; i < sizeof(name) - 2; i += 2) {
    memcpy(&name[i], "\xC3\xA9", 3);
  }
  char expected[KEPT_LENGTH + 1];
  (void)snprintf(expected, sizeof(expected), "the command 'resize': '%s", name);
  expected[KEPT_LENGTH - 1] = '\0';
  struct capture capture;
  start_capture(&capture);
  int run_count = 0;
  struct console_command *resize = NULL;
  struct console *console = create_program(&run_count, &resize);
  console_add_flag(resize, name, "a flag");
  int exit_code = run_captured(&capture, console, arguments);
  int is_right = has_only_error(&capture, expected);
  console_destroy(console);
  end_capture(&capture);
  return unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_right != 0, "a mistake that is cut keeps whole letters");
}

/**
 * Check that a description which is NULL is an option or argument without a name.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_descriptions(void) {
  const char *const arguments[] = {"other", NULL};
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (int kind = 0; kind < 6; kind++) {
    int run_count = 0;
    struct console_command *resize = NULL;
    struct console *console = create_program(&run_count, &resize);
    add_nothing(resize, kind);
    int exit_code = run_captured(&capture, console, arguments);
    int is_right = has_only_error(&capture, "the command 'resize': an option or argument has no name.");
    console_destroy(console);
    char name[64];
    (void)snprintf(name, sizeof(name), "function %d reports a description that is NULL", kind);
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_right != 0, name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Compare the format that a command gets with "png".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   An int that receives 1 when they are the same; otherwise 0.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int compare_format(struct console *console, const struct console_input *input, void *context) {
  int *is_same = context;
  (void)console;
  const char *format = console_input_text(input, "format");
  *is_same = (strcmp(format, "png") == 0);
  return CONSOLE_SUCCESS;
}

/**
 * Check that nothing the program does with its texts afterwards reaches the
 * console.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_copies(void) {
  const char *const arguments[] = {"show", "--format", "gif", NULL};
  const char *const default_arguments[] = {"show", NULL};
  char command_name[] = "show";
  char name[] = "format";
  char first_word[] = "jpeg";
  char second_word[] = "png";
  char default_word[] = "png";
  const char *list[] = {first_word, second_word};
  int is_default_right = 0;
  struct capture capture;
  start_capture(&capture);
  struct console *console = console_create("photos", "1.2.0");
  struct console_command *show = console_add_command(console, command_name, "does nothing", compare_format, &is_default_right);
  console_add_choice_option(show, &(struct console_option){.name = name, .value_name = "name", .description = "a word", .use = CONSOLE_OPTIONAL}, list, 2);
  console_set_default(show, name, default_word);
  command_name[0] = 'X';
  name[0] = 'X';
  first_word[0] = 'X';
  default_word[0] = 'X';
  list[1] = NULL;
  int exit_code = run_captured(&capture, console, arguments);
  int is_error_right = has_error_and_usage(&capture, "--format needs one of jpeg, png, not 'gif'.", "photos show [options]");
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_INVALID && is_error_right != 0, "the texts are copies");
  exit_code = run_captured(&capture, console, default_arguments);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_default_right != 0, "the default is a copy");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check that every function takes NULL in place of a console or a command.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_null(void) {
  struct console_command *command = console_add_command(NULL, "show", "does nothing", run_nothing, NULL);
  console_add_flag(NULL, "fast", "a flag");
  console_add_text_option(NULL, &(struct console_option){.name = "title", .value_name = "text", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_number_option(NULL, &(struct console_option){.name = "width", .value_name = "n", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_decimal_option(NULL, &(struct console_option){.name = "scale", .value_name = "x", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_choice_option(NULL, &(struct console_option){.name = "format", .value_name = "name", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
  console_add_argument(NULL, &(struct console_argument){.name = "photo", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_choice_argument(NULL, &(struct console_argument){.name = "order", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
  console_set_default(NULL, "width", "5");
  console_set_need(NULL, "width", "scale");
  // This is reached only when none of them used the NULL.
  return unit_test_report(SUBJECT, (command == NULL), "each takes NULL for a command");
}

/** {@inheritdoc} */
int run_describe_unit_tests(void) {
  int failures = check_mistakes();
  failures += check_right_program();
  failures += check_value_names();
  failures += check_long_mistake();
  failures += check_cut_letter();
  failures += check_missing_descriptions();
  failures += check_copies();
  failures += check_null();
  failures += check_required_arguments();
  failures += check_later_need();
  if (failures > 0) {
    printf("%d checks of the descriptions failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
