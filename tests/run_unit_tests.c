/**
 * @file run_unit_tests.c
 * @brief Test what each command line does, and how a run ends.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/output.h"
#include "../src/refusal.h"
#include "capture.h"
#include "run_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * The photos of the longest command line: as many as a folder can give.
 */
#define PHOTO_COUNT 100000

/**
 * The room for the name of one of those photos.
 */
#define PHOTO_NAME_SIZE 8

/**
 * The room for what a run writes when its results can't be written.
 */
#define MAX_WRITTEN_LENGTH 128

/**
 * A command line, and what the command sees or why it is refused.
 */
struct line_case {

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[MAX_ARGUMENT_COUNT].
   */
  const char *arguments[MAX_ARGUMENT_COUNT];

  /**
   * What the command sees; empty when none runs.
   *
   * @var const char *seen.
   */
  const char *seen;

  /**
   * The error; empty when the command runs.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * What a command returns, and how the run ends.
 */
struct exit_case {

  /**
   * What this shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the command returns.
   *
   * @var int returned.
   */
  int returned;

  /**
   * What console_run() returns.
   *
   * @var int expected.
   */
  int expected;

  /**
   * What it returns when the results can't be written.
   *
   * @var int expected_on_full_disk.
   */
  int expected_on_full_disk;
};

/**
 * The command lines, with every form that an argument can have and every
 * refusal.
 */
static const struct line_case line_cases[] = {
  {{"resize", "--width", "5", "a.jpg"}, "resize photo[1]=a.jpg width[1]=5 quality[0]=0.9 format[0]=jpeg", ""},
  {{"resize", "--width=5", "a.jpg"}, "resize photo[1]=a.jpg width[1]=5 quality[0]=0.9 format[0]=jpeg", ""},
  {{"resize", "a", "--width", "5", "b", "--quality", "0.5", "c"}, "resize photo[3]=a,b,c width[1]=5 quality[1]=0.5 format[0]=jpeg", ""},
  {{"resize", "--width", "1", "--format", "webp", "--force", "a"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[1]=webp force[1]", ""},
  {{"resize", "--tag", "x", "a", "--tag=y", "--width", "1", "--tag", "z"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[0]=jpeg tag[3]=x,y,z", ""},
  {{"resize", "--tag-size", "9", "--width", "1", "a", "--tag", "x"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=x tag-size[1]=9", ""},
  {{"resize", "--tag=--force", "--tag=", "--width", "1", "a"}, "", "--tag needs a text that isn't empty."},
  {{"resize", "--tag=--force", "--width", "1", "a"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=--force", ""},
  {{"resize", "--tag=a=b", "--width", "1", "a=b"}, "resize photo[1]=a=b width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=a=b", ""},
  {{"resize", "--tag", "-", "--width", "1", "-"}, "resize photo[1]=- width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=-", ""},
  {{"resize", "--tag", "-x", "--width", "1", "a"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=-x", ""},
  {{"resize", "--width", "1", "--", "--force", "-w", "--"}, "resize photo[3]=--force,-w,-- width[1]=1 quality[0]=0.9 format[0]=jpeg", ""},
  {{"resize", "--width", "1", "--width", "2", "a"}, "resize photo[1]=a width[2]=1,2 quality[0]=0.9 format[0]=jpeg", ""},
  {{"resize", "--force", "--width", "1", "a", "--force"}, "resize photo[1]=a width[1]=1 quality[0]=0.9 format[0]=jpeg force[2]", ""},
  {{"resize", "--width", "0005", "a"}, "resize photo[1]=a width[1]=5 quality[0]=0.9 format[0]=jpeg", ""},
  {{"list", "here"}, "list folder[1]=here order[0]=name", ""},
  {{"list", "here", "size"}, "list folder[1]=here order[1]=size", ""},
  {{"list", "--depth", "0", "here", "--skip", "1", "size", "--skip=0"}, "list folder[1]=here order[1]=size depth[1]=0 skip[2]=1,0", ""},
  {{"list", "--shift", "-0.5", "here", "--scale", "-2e3", "--scale=1e-3"}, "list folder[1]=here order[0]=name shift[1]=-0.5 scale[2]=-2000,0.001", ""},
  {{"list", "--kind", "png", "here", "--kind", "jpeg", "--all"}, "list folder[1]=here order[0]=name kind[2]=png,jpeg all[1]", ""},
  {{"resize", "--tag=--help", "--width", "1", "--", "--help"}, "resize photo[1]=--help width[1]=1 quality[0]=0.9 format[0]=jpeg tag[1]=--help", ""},
  {{"list", "help"}, "list folder[1]=help order[0]=name", ""},
  {{"list", "--quiet", "here", "--verbose", "size", "--quiet"}, "list folder[1]=here order[1]=size", ""},
  {{"list", "quiet", "--", "size"}, "list folder[1]=quiet order[1]=size", ""},
  {{"resize", "--width", "1", "--", "--quiet", "--verbose=1"}, "resize photo[2]=--quiet,--verbose=1 width[1]=1 quality[0]=0.9 format[0]=jpeg", ""},

  {{"rezise"}, "", "unknown command 'rezise'. Did you mean 'resize'?"},
  {{"Resize"}, "", "unknown command 'Resize'. Did you mean 'resize'?"},
  {{"hlep"}, "", "unknown command 'hlep'. Did you mean 'help'?"},
  {{"delete"}, "", "unknown command 'delete'."},
  {{""}, "", "unknown command ''."},
  {{"-"}, "", "unknown command '-'."},
  {{"--quiet", "resize"}, "", "the option '--quiet' comes after the command."},
  {{"--quiet=1", "resize"}, "", "the option '--quiet' comes after the command."},
  {{"--verbose"}, "", "the option '--verbose' comes after the command."},
  {{"--width=5", "resize"}, "", "the option '--width' comes after the command."},
  {{"--all", "list", "here"}, "", "the option '--all' comes after the command."},
  {{"--folder", "list"}, "", "unknown option '--folder'."},
  {{"-quiet", "list"}, "", "unknown option '-quiet'."},
  {{"-w", "list"}, "", "unknown option '-w'."},
  {{"--resize"}, "", "unknown option '--resize'."},
  {{"--hepl"}, "", "unknown option '--hepl'. Did you mean '--help'?"},
  {{"-help"}, "", "unknown option '-help'. Did you mean '--help'?"},
  {{"--versoin=1"}, "", "unknown option '--versoin'. Did you mean '--version'?"},
  {{"--help=resize"}, "", "--help takes no value."},
  {{"--version="}, "", "--version takes no value."},
  {{"--", "resize"}, "", "unknown option '--'."},
  {{"help", "rezise"}, "", "unknown command 'rezise'. Did you mean 'resize'?"},
  {{"help", "--resize"}, "", "unknown command '--resize'. Did you mean 'resize'?"},
  {{"help", "--version"}, "", "unknown command '--version'."},
  {{"help", "delete", "list"}, "", "unknown command 'delete'."},
  {{"help", "resize", "list"}, "", "unexpected argument 'list'."},
  {{"help", "rezise", "--help"}, "", "unknown command 'rezise'. Did you mean 'resize'?"},
  {{"help", "resize", "--", "--help"}, "", "unexpected argument '--'."},
  {{"help", "resize", "--quiet"}, "", "unexpected argument '--quiet'."},
  {{"help", "help", "resize\n"}, "", "unexpected argument 'resize '."},
  {{"resize", "--widht", "5"}, "", "unknown option '--widht'. Did you mean '--width'?"},
  {{"resize", "--widht=5"}, "", "unknown option '--widht'. Did you mean '--width'?"},
  {{"resize", "--widt", "5"}, "", "unknown option '--widt'. Did you mean '--width'?"},
  {{"resize", "--widths", "5"}, "", "unknown option '--widths'. Did you mean '--width'?"},
  {{"resize", "--hlep"}, "", "unknown option '--hlep'. Did you mean '--help'?"},
  {{"resize", "--help=yes"}, "", "--help takes no value."},
  {{"resize", "--quite"}, "", "unknown option '--quite'. Did you mean '--quiet'?"},
  {{"resize", "--verbos"}, "", "unknown option '--verbos'. Did you mean '--verbose'?"},
  {{"resize", "-quiet"}, "", "unknown option '-quiet'. Did you mean '--quiet'?"},
  {{"resize", "--quiet=1", "--width", "5", "a"}, "", "--quiet takes no value."},
  {{"resize", "--verbose=", "--width", "5", "a"}, "", "--verbose takes no value."},
  {{"resize", "--width", "--quiet", "a"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--version"}, "", "the option '--version' comes without a command."},
  {{"resize", "--version=2"}, "", "the option '--version' comes without a command."},
  {{"resize", "-version"}, "", "unknown option '-version'."},
  {{"resize", "--zebra"}, "", "unknown option '--zebra'."},
  {{"resize", "-w", "5"}, "", "unknown option '-w'."},
  {{"resize", "-w=5"}, "", "unknown option '-w'."},
  {{"resize", "-width", "5"}, "", "unknown option '-width'. Did you mean '--width'?"},
  {{"resize", "--=5"}, "", "unknown option '--'."},
  {{"resize", "-=5"}, "", "unknown option '-'."},
  {{"resize", "-xforce"}, "", "unknown option '-xforce'. Did you mean '--force'?"},
  {{"resize", "--photo", "a"}, "", "unknown option '--photo'."},
  {{"list", "--orders", "size"}, "", "unknown option '--orders'."},
  {{"list", "--dept", "1"}, "", "unknown option '--dept'. Did you mean '--depth'?"},
  {{"resize", "--depth", "1"}, "", "unknown option '--depth'."},
  {{"resize", "a", "--width"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--width", "--force", "a"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--tag", "--"}, "", "--tag needs a value: --tag <text>."},
  {{"resize", "--force=yes", "a"}, "", "--force takes no value."},
  {{"resize", "--force=", "a"}, "", "--force takes no value."},
  {{"resize", "--width", "abc", "a"}, "", "--width needs a whole number from 1 to 20000, not 'abc'."},
  {{"resize", "--width", "", "a"}, "", "--width needs a whole number from 1 to 20000, not ''."},
  {{"resize", "--width=", "a"}, "", "--width needs a whole number from 1 to 20000, not ''."},
  {{"resize", "--width", "0", "--width", "5", "a"}, "", "--width needs a whole number from 1 to 20000, not '0'."},
  {{"resize", "--quality", "2", "--width", "5", "a"}, "", "--quality needs a number from 0 to 1, not '2'."},
  {{"resize", "--format", "gif", "--width", "5", "a"}, "", "--format needs one of jpeg, png, webp, not 'gif'."},
  {{"resize", "--format", "jpe", "--width", "5", "a"}, "", "--format needs one of jpeg, png, webp, not 'jpe'."},
  {{"resize", "--tag", "", "a"}, "", "--tag needs a text that isn't empty."},
  {{"resize", "--width", "5", "a", ""}, "", "<photo> needs a text that isn't empty."},
  {{"list", "here", "date"}, "", "<order> needs one of name, size, not 'date'."},
  {{"list", "here", "size", "sea.jpeg", "b"}, "", "unexpected argument 'sea.jpeg'."},
  {{"list", "here", "size", ""}, "", "unexpected argument ''."},
  {{"resize", "a"}, "", "--width <n> is required."},
  {{"resize", "--width", "5"}, "", "<photo> is required."},
  {{"resize", "--"}, "", "<photo> is required."},
  {{"list"}, "", "<folder> is required."},
  {{"resize", "--tag-size", "9", "--width", "5", "a"}, "", "--tag-size needs --tag <text>."},
  {{"resize", "--tag-size", "9", "a"}, "", "--width <n> is required."},
  {{"list", "here", "--kind", "png"}, "", "--kind needs --all."},

  {{"two\nlines\r\n"}, "", "unknown command 'two lines  '."},
  {{"resize", "--a\tb=\n"}, "", "unknown option '--a b'."},
  {{"resize", "--width", "1\n2\x1B[31m\x7F", "a"}, "", "--width needs a whole number from 1 to 20000, not '1 2 [31m '."},
  {{"list", "a", "size", "caf\xC3\xA9\n"}, "", "unexpected argument 'caf\xC3\xA9 '."},
};

/**
 * How a run ends. A command that failed already isn't changed by a full disk.
 */
static const struct exit_case exit_cases[] = {
  {"a command that did its work", CONSOLE_SUCCESS, CONSOLE_SUCCESS, CONSOLE_FAILURE},
  {"a command that failed", CONSOLE_FAILURE, CONSOLE_FAILURE, CONSOLE_FAILURE},
  {"a command that refuses its values", CONSOLE_INVALID, CONSOLE_INVALID, CONSOLE_INVALID},
  {"a command that returns 7", 7, CONSOLE_FAILURE, CONSOLE_FAILURE},
  {"a command that returns -1", -1, CONSOLE_FAILURE, CONSOLE_FAILURE},
};

/**
 * Write a command line as the name of its check. What doesn't fit is left out,
 * and a control character, which could cut the line in two, is a question mark.
 *
 * @param const char *const *arguments
 *   The arguments, with a NULL at the end.
 * @param char *name
 *   Receives the text.
 * @param size_t size
 *   The room for it, at least 1.
 */
static void name_line(const char *const *arguments, char *name, size_t size) {
  size_t length = 0;
  for (size_t i = 0; arguments[i] != NULL; i++) {
    const char *argument = arguments[i];
    size_t argument_length = strlen(argument);
    // Each argument stands between quotes, after a space.
    if ((argument_length + 4) > (size - length)) {
      break;
    }
    memcpy(name + length, " '", 2);
    memcpy(name + length + 2, argument, argument_length);
    name[length + 2 + argument_length] = '\'';
    length += argument_length + 3;
  }
  name[length] = '\0';
  for (size_t i = 0; i < length; i++) {
    int is_control = name[i] > 0 && name[i] < ' ';
    name[i] = (is_control != 0) ? '?' : name[i];
  }
}

/**
 * Run each command line of the table twice, on the same console.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_lines(void) {
  int failures = 0;
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  size_t case_count = sizeof(line_cases) / sizeof(line_cases[0]);
  for (size_t i = 0; i < (2 * case_count); i++) {
    const struct line_case *line = &line_cases[i % case_count];
    char name[256];
    name_line(line->arguments, name, sizeof(name));
    record.run_count = 0;
    record.seen[0] = '\0';
    int exit_code = run_captured(&capture, console, line->arguments);
    int is_refused = (line->error[0] != '\0');
    int expected_code = (is_refused != 0) ? CONSOLE_INVALID : CONSOLE_SUCCESS;
    int expected_run_count = (is_refused != 0) ? 0 : 1;
    int is_ended_right = (exit_code == expected_code);
    int is_run_right = record.run_count == expected_run_count && strcmp(record.seen, line->seen) == 0;
    if (is_run_right == 0) {
      printf("The command ran %d times, and saw \"%s\".\n", record.run_count, record.seen);
    }
    const char *usage = (is_refused != 0) ? find_sample_usage(line->arguments[0]) : "";
    int is_error_right = has_error_and_usage(&capture, line->error, usage);
    failures += unit_test_report(SUBJECT, is_ended_right != 0 && is_run_right != 0 && is_error_right != 0, name);
  }
  failures += unit_test_report(SUBJECT, (record.has_wrong_value == 0), "the values of each option agree");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Run the sample program with a full disk as its output, after one byte was
 * written to it.
 *
 * @param int returned
 *   What the command returns.
 * @param int buffer_mode
 *   _IOFBF when the byte waits in a buffer until the run ends; _IONBF when it
 *   could not be written before the run starts.
 *
 * @return int
 *   What console_run() returned; -1 when it didn't report the disk, or there is
 *   no such disk.
 */
static int run_on_full_disk(int returned, int buffer_mode) {
  FILE *full_disk = unit_test_open_full_disk();
  if (full_disk == NULL) {
    return -1;
  }
  setvbuf(full_disk, NULL, buffer_mode, BUFSIZ);
  fputc('x', full_disk);
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  record.exit_code = returned;
  console_set_streams(console, full_disk, capture.error_output);
  char program_name[] = "photos";
  char command_name[] = "list";
  char folder[] = "here";
  char *argv[] = {program_name, command_name, folder, NULL};
  int exit_code = console_run(console, 3, argv);
  const char *usage = (returned == CONSOLE_INVALID) ? "Usage: " SAMPLE_LIST_USAGE "\n" : "";
  char expected[MAX_WRITTEN_LENGTH];
  snprintf(expected, sizeof(expected), "%sError: the results can't be written.\n", usage);
  size_t length = strlen(expected);
  int is_reported = unit_test_stream_holds(capture.error_output, expected, length);
  console_destroy(console);
  end_capture(&capture);
  fclose(full_disk);
  return (is_reported != 0) ? exit_code : -1;
}

/**
 * Check how a run ends after what a command returns, also on a full disk.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_exit_codes(void) {
  const char *const arguments[] = {"list", "here", NULL};
  int failures = 0;
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  size_t case_count = sizeof(exit_cases) / sizeof(exit_cases[0]);
  for (size_t i = 0; i < case_count; i++) {
    const struct exit_case *line = &exit_cases[i];
    record.exit_code = line->returned;
    int exit_code = run_captured(&capture, console, arguments);
    const char *usage = (line->returned == CONSOLE_INVALID) ? SAMPLE_LIST_USAGE : "";
    int is_usage_right = has_error_and_usage(&capture, "", usage);
    failures += unit_test_report(SUBJECT, exit_code == line->expected && is_usage_right != 0, line->name);
    int full_code = run_on_full_disk(line->returned, _IOFBF);
    failures += unit_test_report(SUBJECT, (full_code == line->expected_on_full_disk), "the same when the disk is full at the end");
    full_code = run_on_full_disk(line->returned, _IONBF);
    failures += unit_test_report(SUBJECT, (full_code == line->expected_on_full_disk), "the same when the disk was full before");
  }
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check the runs that find no command to look for.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_empty_programs(void) {
  const char *const arguments[] = {"list", NULL};
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  int exit_code = console_run(NULL, 0, NULL);
  int failures = unit_test_report(SUBJECT, (exit_code == CONSOLE_FAILURE), "the console is NULL");
  struct console *console = console_create("photos", "1.2.0");
  exit_code = run_captured(&capture, console, arguments);
  int is_error_right = has_only_error(&capture, "the program has no commands.");
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_error_right != 0, "the program has no commands");
  console_destroy(console);

  console = create_sample_program(&record);
  console_set_streams(console, capture.output, capture.error_output);
  char program_name[] = "photos";
  char *argv[] = {program_name, NULL};
  exit_code = console_run(console, 1, NULL);
  failures += unit_test_report(SUBJECT, (exit_code == CONSOLE_INVALID), "the arguments are NULL");
  exit_code = console_run(console, 2, NULL);
  failures += unit_test_report(SUBJECT, (exit_code == CONSOLE_INVALID), "the arguments are NULL, and counted");
  exit_code = console_run(console, 0, argv + 1);
  failures += unit_test_report(SUBJECT, (exit_code == CONSOLE_INVALID), "not even the program's name is there");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check what is written for a kind of refusal that doesn't exist.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_unknown_refusal(void) {
  struct console_refusal refusal = {.kind = (enum console_refusal_kind)(CONSOLE_REFUSAL_NEED + 1)};
  struct capture capture;
  start_capture(&capture);
  console_refusal_write(capture.error_output, &refusal);
  int is_right = unit_test_stream_holds(capture.error_output, "the command line is refused.", 28);
  end_capture(&capture);
  return unit_test_report("console_refusal_write()", is_right, "a kind that doesn't exist");
}

/**
 * Check that two consoles don't touch each other.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_two_consoles(void) {
  const char *const first_arguments[] = {"list", "here", NULL};
  const char *const second_arguments[] = {"list", "there", "size", NULL};
  struct capture capture;
  struct sample_record first_record;
  struct sample_record second_record;
  start_capture(&capture);
  struct console *first = create_sample_program(&first_record);
  struct console *second = create_sample_program(&second_record);
  int first_code = run_captured(&capture, first, first_arguments);
  int second_code = run_captured(&capture, second, second_arguments);
  console_destroy(first);
  int is_first_right = first_code == CONSOLE_SUCCESS && strcmp(first_record.seen, "list folder[1]=here order[0]=name") == 0;
  int is_second_right = second_code == CONSOLE_SUCCESS && strcmp(second_record.seen, "list folder[1]=there order[1]=size") == 0;
  int failures = unit_test_report(SUBJECT, is_first_right != 0 && is_second_right != 0, "two consoles at once");
  second_code = run_captured(&capture, second, first_arguments);
  is_second_right = second_code == CONSOLE_SUCCESS && second_record.run_count == 2;
  failures += unit_test_report(SUBJECT, is_second_right, "one console after the other is gone");
  console_destroy(second);
  end_capture(&capture);
  return failures;
}

/**
 * Compare the photos of the longest command line with their names.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   An int that receives the number of photos that came in their order.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int count_photos(struct console *console, const struct console_input *input, void *context) {
  int *right_count = context;
  (void)console;
  size_t photo_count = console_input_count(input, "photo");
  for (size_t i = 0; i < photo_count; i++) {
    char expected[PHOTO_NAME_SIZE];
    snprintf(expected, sizeof(expected), "%06zu", i % PHOTO_COUNT);
    const char *photo = console_input_text_at(input, "photo", i);
    *right_count += (strcmp(photo, expected) == 0);
  }
  return CONSOLE_SUCCESS;
}

/**
 * Give a command as many arguments as a large folder has photos.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_many_arguments(void) {
  static char names[PHOTO_COUNT][PHOTO_NAME_SIZE];
  static char *argv[PHOTO_COUNT + 2];
  char program_name[] = "photos";
  char command_name[] = "count";
  argv[0] = program_name;
  argv[1] = command_name;
  for (size_t i = 0; i < PHOTO_COUNT; i++) {
    snprintf(names[i], sizeof(names[i]), "%06zu", i % PHOTO_COUNT);
    argv[i + 2] = names[i];
  }
  int right_count = 0;
  struct console *console = console_create("photos", "1.2.0");
  struct console_command *count = console_add_command(console, "count", "counts photos", count_photos, &right_count);
  console_add_argument(count, &(struct console_argument){.name = "photo", .description = "the photos", .use = CONSOLE_REPEATED});
  int exit_code = console_run(console, PHOTO_COUNT + 2, argv);
  console_destroy(console);
  return unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && right_count == PHOTO_COUNT, "100,000 arguments, in their order");
}

/** {@inheritdoc} */
int run_run_unit_tests(void) {
  int failures = check_lines();
  failures += check_exit_codes();
  failures += check_empty_programs();
  failures += check_unknown_refusal();
  failures += check_two_consoles();
  failures += check_many_arguments();
  if (failures > 0) {
    printf("%d checks of console_run() failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
