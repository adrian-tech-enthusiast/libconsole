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
 * @file help_unit_tests.c
 * @brief Test the help, the version and the usage lines.
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include "../src/command.h"
#include "capture.h"
#include "help_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * The end of every program's help.
 */
#define EXIT_CODES "\nExit codes:\n  0  done\n  1  failed\n  2  refused command line\n"

/**
 * The help of the sample program.
 */
#define PROGRAM_HELP \
  "Usage: photos <command> [options]\n" \
  "\n" \
  "Commands:\n" \
  "  resize  writes smaller copies of photos\n" \
  "  list    shows the photos of a folder\n" \
  "\n" \
  "photos <command> --help shows what a command takes.\n" \
  "photos --version shows the version.\n" \
  EXIT_CODES

/**
 * The help of its command "resize", up to its last option.
 */
#define RESIZE_HELP_START \
  "Usage: photos resize --width <n> [options] <photo>...\n" \
  "\n" \
  "writes smaller copies of photos\n" \
  "\n" \
  "Arguments:\n" \
  "  <photo>...       the photos to copy (required; repeatable)\n" \
  "\n" \
  "Options:\n" \
  "  --width <n>      the width in pixels (required; a whole number from 1 to 20000)\n" \
  "  --quality <x>    how much detail is kept (default: 0.9; a number from 0 to 1)\n" \
  "  --format <name>  how the copies are stored (default: jpeg; one of jpeg, png, webp)\n" \
  "  --tag <text>     a word to write into each copy (repeatable)\n" \
  "  --tag-size <n>   the height of the words in pixels (a whole number of at least 1; needs --tag)\n" \
  "  --force          replaces copies that are already there\n"

/**
 * The end of its help.
 */
#define RESIZE_HELP_END \
  "\n" \
  "Options of every command:\n" \
  "  --help           shows this help\n" \
  "  --quiet          shows results and errors only\n" \
  "  --verbose        shows details too\n"

/**
 * The help of its command "resize".
 */
#define RESIZE_HELP RESIZE_HELP_START RESIZE_HELP_END

/**
 * The help of its command "list".
 */
#define LIST_HELP \
  "Usage: photos list [options] <folder> [<order>]\n" \
  "\n" \
  "shows the photos of a folder\n" \
  "\n" \
  "Arguments:\n" \
  "  <folder>         where the photos are (required)\n" \
  "  <order>          what comes first (default: name; one of name, size)\n" \
  "\n" \
  "Options:\n" \
  "  --depth <n>      how many folders deep (a whole number)\n" \
  "  --skip <n>       photos with this rating (repeatable; a whole number of at most 9)\n" \
  "  --shift <hours>  added to each time (a number of at least -0.5)\n" \
  "  --scale <x>      sizes to show (repeatable; a number)\n" \
  "  --kind <name>    which photos (repeatable; one of jpeg, png, webp; needs --all)\n" \
  "  --all            also shows hidden photos\n" \
  "\n" \
  "Options of every command:\n" \
  "  --help           shows this help\n" \
  "  --quiet          shows results and errors only\n" \
  "  --verbose        shows details too\n"

/**
 * The end of a command's help when its first column is as wide as "--verbose".
 */
#define SHORT_HELP_END \
  "\nOptions of every command:\n" \
  "  --help     shows this help\n" \
  "  --quiet    shows results and errors only\n" \
  "  --verbose  shows details too\n"

/**
 * The lists in the help of a command with a repeated argument.
 */
#define REPEATED_LISTS \
  "\nArguments:\n" \
  "  <photo>...  the photos (repeatable)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows results and errors only\n" \
  "  --verbose   shows details too\n"

/**
 * The lists in the help of a command with two required options.
 */
#define REQUIRED_LISTS \
  "\nArguments:\n" \
  "  <from>      the start (required)\n" \
  "  <to>        the end\n" \
  "\nOptions:\n" \
  "  --all       shows all\n" \
  "  --tag <t>   a tag (required; repeatable)\n" \
  "  --fast      is fast\n" \
  "  --size <x>  a size (required; a number of at most 0.1)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows results and errors only\n" \
  "  --verbose   shows details too\n"

/**
 * The lists in the help of a command with every kind of note.
 */
#define NOTES_LISTS \
  "\nOptions:\n" \
  "  --kind <k>  a kind (one of jpeg)\n" \
  "  --tag <t>   a tag (default: new)\n" \
  "  --word <w>  a word (needs --kind)\n" \
  "  --fast      is fast (needs --tag)\n" \
  "  --size <n>  a size (required; a whole number; needs --word)\n" \
  "  --part <x>  a part (required; repeatable; a number from 0.1234567 to 1e+22)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows results and errors only\n" \
  "  --verbose   shows details too\n"

/**
 * The lists in the help of a command with letters of several bytes.
 */
#define LETTERS_LISTS \
  "\nOptions:\n" \
  "  --a <size>   the size of a caf\xC3\xA9\n" \
  "  --b <price>  a price in \xE2\x82\xAC\n" \
  "  --c <face>   a face, \xF0\x9F\x98\x80\n" \
  "\nOptions of every command:\n" \
  "  --help       shows this help\n" \
  "  --quiet      shows results and errors only\n" \
  "  --verbose    shows details too\n"

/**
 * The lists in the help of a command with control characters.
 */
#define CONTROL_LISTS \
  "\nOptions:\n" \
  "  --kind <k>  a kind (default: jp eg; one of jp eg, png)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows results and errors only\n" \
  "  --verbose   shows details too\n"

/**
 * The help of a program whose texts have control characters.
 */
#define UNCLEAN_HELP \
  "Usage: my photos <command> [options]\n" \
  "\n" \
  "Commands:\n" \
  "  show  does nothing\n" \
  "\n" \
  "my photos <command> --help shows what a command takes.\n" \
  "my photos --version shows the version.\n" \
  EXIT_CODES

/**
 * What the library answers itself: a command line, and what it prints.
 */
struct answer_case {

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[MAX_ARGUMENT_COUNT].
   */
  const char *arguments[MAX_ARGUMENT_COUNT];

  /**
   * What stdout gets.
   *
   * @var const char *results.
   */
  const char *results;
};

/**
 * Every way to ask for the help or the version. The answer is the same whatever
 * else is wrong with the command line.
 */
static const struct answer_case answer_cases[] = {
  {{"--help"}, PROGRAM_HELP},
  {{"help"}, PROGRAM_HELP},
  {{"help", "help"}, PROGRAM_HELP},
  {{"help", "--help"}, PROGRAM_HELP},
  {{"--help", "resize", "--zebra"}, PROGRAM_HELP},
  {{"--help", "rezise"}, PROGRAM_HELP},
  {{"--version"}, "photos 1.2.0\n"},
  {{"--version", "resize", "--zebra"}, "photos 1.2.0\n"},
  {{"--version", "rezise"}, "photos 1.2.0\n"},
  {{"resize", "--help"}, RESIZE_HELP},
  {{"help", "resize"}, RESIZE_HELP},
  {{"resize", "--help", "--width", "5", "a.jpg"}, RESIZE_HELP},
  {{"resize", "--width", "5", "a.jpg", "--help"}, RESIZE_HELP},
  {{"resize", "--width", "abc", "--zebra", "--help"}, RESIZE_HELP},
  {{"resize", "--width", "--help"}, RESIZE_HELP},
  {{"resize", "--help", "--", "a.jpg"}, RESIZE_HELP},
  {{"resize", "--help=no", "--help"}, RESIZE_HELP},
  {{"list", "--help"}, LIST_HELP},
  {{"help", "list"}, LIST_HELP},
  {{"help", "resize", "--help"}, RESIZE_HELP},
  {{"help", "list", "resize", "--help"}, LIST_HELP},
  {{"help", "--help", "--help"}, PROGRAM_HELP},
  {{"resize", "--quiet", "--help"}, RESIZE_HELP},
  {{"resize", "--help", "--verbose=1"}, RESIZE_HELP},
};

/**
 * A command, and its help.
 */
struct form_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Describes the options and arguments of the command "show".
   *
   * @var void (*describe)(struct console_command *show).
   */
  void (*describe)(struct console_command *show);

  /**
   * The help of the command, after the line that says what it does.
   *
   * @var const char *expected_lists.
   */
  const char *expected_lists;

  /**
   * What the usage line says after the command's name.
   *
   * @var const char *expected_usage.
   */
  const char *expected_usage;
};

/**
 * The command line without any argument, and how that run ends.
 */
static const char *const no_arguments[] = {NULL};
static const struct expected_run help_as_error = {.exit_code = CONSOLE_INVALID, .errors = PROGRAM_HELP};

/**
 * Check every way to ask for the help or the version, and that nothing runs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_answers(void) {
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(answer_cases) / sizeof(answer_cases[0]); i++) {
    const struct answer_case *line = &answer_cases[i];
    const struct expected_run expected = {.results = line->results};
    const char *second = (line->arguments[1] == NULL) ? "" : line->arguments[1];
    char name[64];
    (void)snprintf(name, sizeof(name), "the answer to '%s' '%s', case %zu", line->arguments[0], second, i + 1);
    failures += check_run(&capture, line->arguments, &expected, name);
  }
  failures += check_run(&capture, no_arguments, &help_as_error, "no arguments: the help as an error");
  failures += unit_test_report(SUBJECT, "no command runs for the help", record.run_count == 0);
  end_capture(&capture);
  return failures;
}

/**
 * Describe nothing.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_nothing(struct console_command *show) {
  (void)show;
}

/**
 * Describe an argument that may be left out, and may be repeated.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_repeated_argument(struct console_command *show) {
  console_add_argument(show, &(struct console_argument){.name = "photo", .description = "the photos", .use = CONSOLE_REPEATED});
}

/**
 * Describe required options between others, and arguments between them.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_required_options(struct console_command *show) {
  console_add_flag(show, &(struct console_option){.name = "all", .description = "shows all"});
  console_add_text_option(show, &(struct console_option){.name = "tag", .value_name = "t", .description = "a tag", .use = CONSOLE_AT_LEAST_ONCE});
  console_add_argument(show, &(struct console_argument){.name = "from", .description = "the start", .use = CONSOLE_REQUIRED});
  console_add_flag(show, &(struct console_option){.name = "fast", .description = "is fast"});
  console_add_decimal_option(show, &(struct console_option){.name = "size", .value_name = "x", .description = "a size", .use = CONSOLE_REQUIRED}, -HUGE_VAL, 0.1);
  console_add_argument(show, &(struct console_argument){.name = "to", .description = "the end", .use = CONSOLE_OPTIONAL});
}

/**
 * Describe options with every pair of notes that the sample program lacks.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_notes(struct console_command *show) {
  const char *const words[] = {"jpeg", NULL};
  console_add_choice_option(show, &(struct console_option){.name = "kind", .value_name = "k", .description = "a kind", .use = CONSOLE_OPTIONAL}, words);
  console_add_text_option(show, &(struct console_option){.name = "tag", .value_name = "t", .description = "a tag", .default_value = "new"});
  console_add_text_option(show, &(struct console_option){.name = "word", .value_name = "w", .description = "a word", .needs = "kind"});
  console_add_flag(show, &(struct console_option){.name = "fast", .description = "is fast", .needs = "tag"});
  console_add_number_option(show, &(struct console_option){.name = "size", .value_name = "n", .description = "a size", .use = CONSOLE_REQUIRED, .needs = "word"}, 0, SIZE_MAX);
  console_add_decimal_option(show, &(struct console_option){.name = "part", .value_name = "x", .description = "a part", .use = CONSOLE_AT_LEAST_ONCE}, 0.1234567, 1e22);
}

/**
 * Describe options whose texts have letters of one to four bytes in UTF-8.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_letters(struct console_command *show) {
  console_add_text_option(show, &(struct console_option){.name = "a", .value_name = "size", .description = "the size of a caf\xC3\xA9", .use = CONSOLE_OPTIONAL});
  console_add_text_option(show, &(struct console_option){.name = "b", .value_name = "price", .description = "a price in \xE2\x82\xAC", .use = CONSOLE_OPTIONAL});
  console_add_text_option(show, &(struct console_option){.name = "c", .value_name = "face", .description = "a face, \xF0\x9F\x98\x80", .use = CONSOLE_OPTIONAL});
}

/**
 * Describe options whose texts have control characters.
 *
 * @param struct console_command *show
 *   The command.
 */
static void describe_control_characters(struct console_command *show) {
  const char *const words[] = {"jp\neg", "png", NULL};
  console_add_choice_option(show, &(struct console_option){.name = "kind", .value_name = "k", .description = "a\xC2\x9Bkind", .default_value = "jp\neg"}, words);
}

/**
 * The commands with few options or special texts.
 */
static const struct form_case form_cases[] = {
  {"a command without options and arguments", describe_nothing, SHORT_HELP_END, "[options]"},
  {"an argument that may be left out or repeated", describe_repeated_argument, REPEATED_LISTS, "[options] [<photo>...]"},
  {"two required options and two arguments", describe_required_options, REQUIRED_LISTS, "--tag <t> --size <x> [options] <from> [<to>]"},
  {"every kind of note", describe_notes, NOTES_LISTS, "--size <n> --part <x> [options]"},
  {"letters of several bytes stay", describe_letters, LETTERS_LISTS, "[options]"},
  {"a control character is a space", describe_control_characters, CONTROL_LISTS, "[options]"},
};

/**
 * Check the help of a command.
 *
 * @param const struct form_case *line
 *   The command, and its help.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_form(const struct form_case *line) {
  const char *const arguments[] = {"show", "--help", NULL};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  struct console_command *show = console_add_command(console, "show", "does nothing", count_run, NULL);
  line->describe(show);
  char results[MAX_CAPTURE_LENGTH];
  (void)snprintf(results, sizeof(results), "Usage: photos show %s\n\ndoes nothing\n%s", line->expected_usage, line->expected_lists); // A cut text isn't what comes out.
  const struct expected_run expected = {.results = results};
  size_t failures = check_run(&capture, arguments, &expected, line->name);
  end_capture(&capture);
  return failures;
}

/**
 * Check that one more option of the sample program is one more line of its help.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_added_option(void) {
  const char *const arguments[] = {"resize", "--help", NULL};
  const struct expected_run expected = {.results = RESIZE_HELP_START "  --title <text>   a title for each copy\n" RESIZE_HELP_END};
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  if (console == NULL) {
    end_capture(&capture);
    return unit_test_report(SUBJECT, "one option more needs a program", false);
  }
  struct console_command *resize = console_internal_find_command(console, "resize");
  console_add_text_option(resize, &(struct console_option){.name = "title", .value_name = "text", .description = "a title for each copy"});
  size_t failures = check_run(&capture, arguments, &expected, "one option more is one line more");
  end_capture(&capture);
  return failures;
}

/**
 * Create a program whose texts have control characters, and change the texts afterwards.
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_unclean_program(void) {
  char program_name[] = "my\nphotos";
  char version[] = "1.2\r";
  char command_name[] = "show";
  char description[] = "does\nnothing";
  const struct console_program program = {.name = program_name, .version = version};
  struct console *console = console_create(&program);

  // The run reports a command that can't be added.
  (void)console_add_command(console, command_name, description, count_run, NULL);
  memset(program_name, 'X', sizeof(program_name) - 1);
  memset(version, 'X', sizeof(version) - 1);
  memset(command_name, 'X', sizeof(command_name) - 1);
  memset(description, 'X', sizeof(description) - 1);
  return console;
}

/**
 * Check the names, the version and the descriptions of a program: they are copies,
 * and each stays on one line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_program_texts(void) {
  const char *const help_arguments[] = {"--help", NULL};
  const char *const version_arguments[] = {"--version", NULL};
  const char *const command_arguments[] = {"show", "--help", NULL};
  const struct expected_run help = {.results = UNCLEAN_HELP};
  const struct expected_run version = {.results = "my photos 1.2 \n"};
  const struct expected_run command_help = {.results = "Usage: my photos show [options]\n\ndoes nothing\n" SHORT_HELP_END};
  struct capture capture;
  struct console *console = create_unclean_program();
  start_capture(&capture, SUBJECT, console);
  size_t failures = check_run(&capture, help_arguments, &help, "the texts of the program in its help");
  failures += check_run(&capture, version_arguments, &version, "the texts of the program in its version");
  failures += check_run(&capture, command_arguments, &command_help, "the texts of the program in a command's help");
  end_capture(&capture);
  return failures;
}

/**
 * Run a command line of the sample program with a full disk as its output.
 *
 * @param const char *const *arguments
 *   What the user types, with a NULL at the end.
 * @param const struct expected_run *expected
 *   How the run has to end.
 * @param const char *name
 *   What the check shows.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_on_full_disk(const char *const *arguments, const struct expected_run *expected, const char *name) {
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  FILE *full_disk = unit_test_open_full_disk();
  send_results(&capture, full_disk);
  size_t failures = check_run(&capture, arguments, expected, name);
  end_capture(&capture);
  return failures;
}

/**
 * Check that a help or a version that can't be written is an error, and that a
 * refusal needs no output.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_full_disk(void) {
  const char *const help_arguments[] = {"--help", NULL};
  const char *const word_arguments[] = {"help", "list", NULL};
  const char *const command_arguments[] = {"list", "--help", NULL};
  const char *const version_arguments[] = {"--version", NULL};
  const struct expected_run failure = {.exit_code = CONSOLE_FAILURE, .error = "the results can't be written."};
  size_t failures = check_on_full_disk(help_arguments, &failure, "the program's help on a full disk");
  failures += check_on_full_disk(word_arguments, &failure, "'help' and a command on a full disk");
  failures += check_on_full_disk(command_arguments, &failure, "a command's help on a full disk");
  failures += check_on_full_disk(version_arguments, &failure, "the version on a full disk");
  failures += check_on_full_disk(no_arguments, &help_as_error, "no arguments on a full disk");
  return failures;
}

/** {@inheritdoc} */
size_t run_help_unit_tests(void) {
  size_t failures = check_answers();
  for (size_t i = 0; i < sizeof(form_cases) / sizeof(form_cases[0]); i++) {
    failures += check_form(&form_cases[i]);
  }
  failures += check_added_option();
  failures += check_program_texts();
  failures += check_full_disk();
  return failures;
}
