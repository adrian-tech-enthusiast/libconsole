/**
 * @file help_unit_tests.c
 * @brief Test the help, the version and the usage lines.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/describe.h"
#include "../src/output.h"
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
  "  --quiet          shows errors only\n" \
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
  "  --quiet          shows errors only\n" \
  "  --verbose        shows details too\n"

/**
 * The end of a command's help when its first column is as wide as "--verbose".
 */
#define SHORT_HELP_END \
  "\nOptions of every command:\n" \
  "  --help     shows this help\n" \
  "  --quiet    shows errors only\n" \
  "  --verbose  shows details too\n"

/**
 * The lists in the help of a command with a repeated argument.
 */
#define REPEATED_LISTS \
  "\nArguments:\n" \
  "  <photo>...  the photos (repeatable)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows errors only\n" \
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
  "  --quiet     shows errors only\n" \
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
  "  --quiet     shows errors only\n" \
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
  "  --quiet      shows errors only\n" \
  "  --verbose    shows details too\n"

/**
 * The lists in the help of a command with control characters.
 */
#define CONTROL_LISTS \
  "\nOptions:\n" \
  "  --kind <k>  a kind (default: jp eg; one of jp eg, png)\n" \
  "\nOptions of every command:\n" \
  "  --help      shows this help\n" \
  "  --quiet     shows errors only\n" \
  "  --verbose   shows details too\n"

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
  {{"--version"}, "photos 1.2.0\n"},
  {{"--version", "resize", "--zebra"}, "photos 1.2.0\n"},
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
 * Check every way to ask for the help or the version, and that nothing runs.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_answers(void) {
  int failures = 0;
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  for (size_t i = 0; i < sizeof(answer_cases) / sizeof(answer_cases[0]); i++) {
    const struct answer_case *line = &answer_cases[i];
    int exit_code = run_captured(&capture, console, line->arguments);
    int is_answer_right = has_written(&capture, line->results, "");
    char name[64];
    const char *second = (line->arguments[1] == NULL) ? "" : line->arguments[1];
    snprintf(name, sizeof(name), "the answer to '%s' '%s', case %zu", line->arguments[0], second, i + 1);
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_answer_right != 0, name);
  }
  const char *const no_arguments[] = {NULL};
  int exit_code = run_captured(&capture, console, no_arguments);
  int is_answer_right = has_written(&capture, "", PROGRAM_HELP);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_INVALID && is_answer_right != 0, "no arguments: the help as an error");
  failures += unit_test_report(SUBJECT, (record.run_count == 0), "no command runs for the help");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Do nothing.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_nothing(struct console *console, const struct console_input *input, void *context) {
  (void)console;
  (void)input;
  (void)context;
  return CONSOLE_SUCCESS;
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
  console_add_flag(show, "all", "shows all");
  console_add_text_option(show, &(struct console_option){.name = "tag", .value_name = "t", .description = "a tag", .use = CONSOLE_AT_LEAST_ONCE});
  console_add_argument(show, &(struct console_argument){.name = "from", .description = "the start", .use = CONSOLE_REQUIRED});
  console_add_flag(show, "fast", "is fast");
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
  const char *const words[] = {"jpeg"};
  console_add_choice_option(show, &(struct console_option){.name = "kind", .value_name = "k", .description = "a kind", .use = CONSOLE_OPTIONAL}, words, 1);
  console_add_text_option(show, &(struct console_option){.name = "tag", .value_name = "t", .description = "a tag", .use = CONSOLE_OPTIONAL});
  console_set_default(show, "tag", "old");
  console_set_default(show, "tag", "new");
  console_add_text_option(show, &(struct console_option){.name = "word", .value_name = "w", .description = "a word", .use = CONSOLE_OPTIONAL});
  console_set_need(show, "word", "kind");
  console_add_flag(show, "fast", "is fast");
  console_set_need(show, "fast", "tag");
  console_add_number_option(show, &(struct console_option){.name = "size", .value_name = "n", .description = "a size", .use = CONSOLE_REQUIRED}, 0, UINT64_MAX);
  console_set_need(show, "size", "word");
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
  const char *const words[] = {"jp\neg", "png"};
  console_add_choice_option(show, &(struct console_option){.name = "kind", .value_name = "k", .description = "a\xC2\x9Bkind", .use = CONSOLE_OPTIONAL}, words, 2);
  console_set_default(show, "kind", "jp\neg");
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
 * Check the help of each command of the table.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_forms(void) {
  const char *const arguments[] = {"show", "--help", NULL};
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(form_cases) / sizeof(form_cases[0]); i++) {
    const struct form_case *line = &form_cases[i];
    struct console *console = console_create("photos", "1.2.0");
    struct console_command *show = console_add_command(console, "show", "does nothing", run_nothing, NULL);
    line->describe(show);
    char expected[MAX_CAPTURE_LENGTH];
    snprintf(expected, sizeof(expected), "Usage: photos show %s\n\ndoes nothing\n%s", line->expected_usage, line->expected_lists);
    int exit_code = run_captured(&capture, console, arguments);
    int is_right = has_written(&capture, expected, "");
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, line->name);
    console_destroy(console);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check that one more option of the sample program is one more line of its help.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_added_option(void) {
  const char *const arguments[] = {"resize", "--help", NULL};
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  struct console_command *resize = console_find_command(console, "resize");
  console_add_text_option(resize, &(struct console_option){.name = "title", .value_name = "text", .description = "a title for each copy", .use = CONSOLE_OPTIONAL});
  int exit_code = run_captured(&capture, console, arguments);
  int is_right = has_written(&capture, RESIZE_HELP_START "  --title <text>   a title for each copy\n" RESIZE_HELP_END, "");
  console_destroy(console);
  end_capture(&capture);
  return unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "one option more is one line more");
}

/**
 * Check the names, the version and the descriptions of a program: they are copies,
 * and each stays on one line.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_program_texts(void) {
  const char *const help_arguments[] = {"--help", NULL};
  const char *const version_arguments[] = {"--version", NULL};
  const char *const command_arguments[] = {"show", "--help", NULL};
  char program_name[] = "my\nphotos";
  char version[] = "1.2\r";
  char command_name[] = "show";
  char description[] = "does\nnothing";
  struct capture capture;
  start_capture(&capture);
  struct console *console = console_create(program_name, version);
  // The run reports a command that can't be added.
  (void)console_add_command(console, command_name, description, run_nothing, NULL);
  memset(program_name, 'X', sizeof(program_name) - 1);
  memset(version, 'X', sizeof(version) - 1);
  memset(command_name, 'X', sizeof(command_name) - 1);
  memset(description, 'X', sizeof(description) - 1);

  int exit_code = run_captured(&capture, console, help_arguments);
  int is_right = has_written(&capture, "Usage: my photos <command> [options]\n\nCommands:\n  show  does nothing\n\nmy photos <command> --help shows what a command takes.\nmy photos --version shows the version.\n" EXIT_CODES, "");
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "the texts of the program in its help");
  exit_code = run_captured(&capture, console, version_arguments);
  is_right = has_written(&capture, "my photos 1.2 \n", "");
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "the texts of the program in its version");
  exit_code = run_captured(&capture, console, command_arguments);
  is_right = has_written(&capture, "Usage: my photos show [options]\n\ndoes nothing\n" SHORT_HELP_END, "");
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "the texts of the program in a command's help");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Run the sample program with a full disk as its output.
 *
 * @param struct capture *capture
 *   The capture, which gets the errors.
 * @param const char *word
 *   The first argument, or NULL.
 * @param const char *second_word
 *   The second argument, or NULL.
 *
 * @return int
 *   What console_run() returned; CAPTURE_PROBLEM when there is no such disk.
 */
static int run_on_full_disk(struct capture *capture, const char *word, const char *second_word) {
  const char *const arguments[] = {word, second_word, NULL};
  FILE *full_disk = unit_test_open_full_disk();
  if (full_disk == NULL) {
    return CAPTURE_PROBLEM;
  }
  struct sample_record record;
  struct console *console = create_sample_program(&record);
  FILE *output = capture->output;
  capture->output = full_disk;
  int exit_code = run_captured(capture, console, arguments);
  capture->output = output;
  console_destroy(console);
  fclose(full_disk);
  return exit_code;
}

/**
 * Check that a help or a version that can't be written is an error, and that a
 * refusal needs no output.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_full_disk(void) {
  const char *const error = "the results can't be written.";
  struct capture capture;
  start_capture(&capture);
  int exit_code = run_on_full_disk(&capture, "--help", NULL);
  int is_error_right = has_only_error(&capture, error);
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_error_right != 0, "the program's help on a full disk");
  exit_code = run_on_full_disk(&capture, "help", "list");
  is_error_right = has_only_error(&capture, error);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_error_right != 0, "'help' and a command on a full disk");
  exit_code = run_on_full_disk(&capture, "list", "--help");
  is_error_right = has_only_error(&capture, error);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_error_right != 0, "a command's help on a full disk");
  exit_code = run_on_full_disk(&capture, "--version", NULL);
  is_error_right = has_only_error(&capture, error);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_error_right != 0, "the version on a full disk");
  exit_code = run_on_full_disk(&capture, NULL, NULL);
  is_error_right = has_written(&capture, "", PROGRAM_HELP);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_INVALID && is_error_right != 0, "no arguments on a full disk");
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_help_unit_tests(void) {
  int failures = check_answers();
  failures += check_forms();
  failures += check_added_option();
  failures += check_program_texts();
  failures += check_full_disk();
  if (failures > 0) {
    printf("%d checks of the help failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
