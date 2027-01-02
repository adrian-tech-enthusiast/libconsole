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
 * @file run_unit_tests.c
 * @brief Test what each command line does, and how a run ends.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../src/refusal.h"
#include "../src/writer.h"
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
   * @var enum console_exit_code expected.
   */
  enum console_exit_code expected;

  /**
   * What it returns when the results can't be written.
   *
   * @var enum console_exit_code expected_on_full_disk.
   */
  enum console_exit_code expected_on_full_disk;

  /**
   * What the library prints about it; NULL for nothing.
   *
   * @var const char *errors.
   */
  const char *errors;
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
  {{"-quiet", "list"}, "", "unknown option '-quiet'. The command comes first: see --help."},
  {{"-w", "list"}, "", "unknown option '-w'. The command comes first: see --help."},
  {{"-x.jpg"}, "", "unknown option '-x.jpg'. The command comes first: see --help."},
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
  {{"resize", "-xquiet"}, "", "unknown option '-xquiet'. Did you mean '--quiet'?"},
  {{"resize", "--quilit", "1"}, "", "unknown option '--quilit'. Did you mean '--quality'?"},
  {{"resize", "--width", "1", "-5.jpeg"}, "", "unknown option '-5.jpeg'. See --help, or write -- before an argument that begins with a hyphen."},
  {{"resize", "--quiet=1", "--width", "5", "a"}, "", "--quiet takes no value."},
  {{"resize", "--verbose=", "--width", "5", "a"}, "", "--verbose takes no value."},
  {{"resize", "--width", "--quiet", "a"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--version"}, "", "the option '--version' comes without a command."},
  {{"resize", "--version=2"}, "", "the option '--version' comes without a command."},
  {{"resize", "-version"}, "", "unknown option '-version'. See --help, or write -- before an argument that begins with a hyphen."},
  {{"resize", "--zebra"}, "", "unknown option '--zebra'."},
  {{"resize", "-w", "5"}, "", "unknown option '-w'. See --help, or write -- before an argument that begins with a hyphen."},
  {{"resize", "-w=5"}, "", "unknown option '-w'. See --help, or write -- before an argument that begins with a hyphen."},
  {{"resize", "-width", "5"}, "", "unknown option '-width'. Did you mean '--width'?"},
  {{"resize", "--=5"}, "", "unknown option '--'."},
  {{"resize", "-=5"}, "", "unknown option '-'. See --help, or write -- before an argument that begins with a hyphen."},
  {{"resize", "-xforce"}, "", "unknown option '-xforce'. Did you mean '--force'?"},
  {{"resize", "--photo", "a"}, "", "unknown option '--photo'."},
  {{"list", "--orders", "size"}, "", "unknown option '--orders'."},
  {{"list", "--dept", "1"}, "", "unknown option '--dept'. Did you mean '--depth'?"},
  {{"resize", "--depth", "1"}, "", "unknown option '--depth'."},
  {{"resize", "a", "--width"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--width", "--force", "a"}, "", "--width needs a value: --width <n>."},
  {{"resize", "--tag", "--"}, "", "--tag needs a value: --tag <text>. A value that begins with two hyphens needs an equals sign: '--tag=--'."},
  {{"resize", "--tag", "--force", "a"}, "", "--tag needs a value: --tag <text>. A value that begins with two hyphens needs an equals sign: '--tag=--force'."},
  {{"resize", "--tag", "--a\n\x1B", "a"}, "", "--tag needs a value: --tag <text>. A value that begins with two hyphens needs an equals sign: '--tag=--a  '."},
  {{"resize", "--tag"}, "", "--tag needs a value: --tag <text>."},
  {{"resize", "--format", "--force", "a"}, "", "--format needs a value: --format <name>."},
  {{"resize", "--quality", "--1", "a"}, "", "--quality needs a value: --quality <x>."},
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
  {"a command that did its work", CONSOLE_SUCCESS, CONSOLE_SUCCESS, CONSOLE_FAILURE, NULL},
  {"a command that failed", CONSOLE_FAILURE, CONSOLE_FAILURE, CONSOLE_FAILURE, NULL},
  {"a command that refuses its values", CONSOLE_INVALID, CONSOLE_INVALID, CONSOLE_INVALID, "Usage: " SAMPLE_LIST_USAGE "\n"},
  {"a command that returns 7", 7, CONSOLE_FAILURE, CONSOLE_FAILURE, "Error: the command 'list': it returned 7, which isn't a value of enum console_exit_code.\n"},
  {"a command that returns the first number after the exit codes", CONSOLE_INVALID + 1, CONSOLE_FAILURE, CONSOLE_FAILURE, "Error: the command 'list': it returned 3, which isn't a value of enum console_exit_code.\n"},
  {"a command that returns -1", -1, CONSOLE_FAILURE, CONSOLE_FAILURE, "Error: the command 'list': it returned -1, which isn't a value of enum console_exit_code.\n"},
};

/**
 * A command line that is right.
 */
static const char *const list_arguments[] = {"list", "here", NULL};

/**
 * Write a command line as the name of its check. What doesn't fit is left out,
 * and a control character, which could cut the line in two, is a question mark.
 *
 * @param const char *const *arguments
 *   The arguments, with a NULL at the end.
 * @param const char *ending
 *   What stands behind them.
 * @param char *name
 *   Receives the text.
 * @param size_t size
 *   The room for it, at least 1.
 */
static void name_line(const char *const *arguments, const char *ending, char *name, size_t size) {
  name[0] = '\0';
  for (size_t i = 0; arguments[i] != NULL; i++) {
    append_text(name, size, " '");
    append_text(name, size, arguments[i]);
    append_text(name, size, "'");
  }
  append_text(name, size, ending);
  for (size_t i = 0; name[i] != '\0'; i++) {
    bool is_control = name[i] > 0 && name[i] < ' ';
    name[i] = (is_control) ? '?' : name[i];
  }
}

/**
 * Run a command line.
 *
 * @param struct capture *capture
 *   The capture of the sample program.
 * @param struct sample_record *record
 *   What the program saw.
 * @param const struct line_case *line
 *   The command line.
 * @param const char *ending
 *   What the name of the check says about the run, behind the command line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_line(struct capture *capture, struct sample_record *record, const struct line_case *line, const char *ending) {
  bool is_refused = (line->error[0] != '\0');
  struct expected_run expected = {.exit_code = CONSOLE_SUCCESS};
  if (is_refused) {
    const char *usage = find_sample_usage(line->arguments[0]);
    expected = (struct expected_run){.exit_code = CONSOLE_INVALID, .error = line->error, .usage = usage};
  }
  record->run_count = 0;
  record->seen[0] = '\0';
  bool is_ended_right = run_and_compare(capture, line->arguments, &expected);
  size_t expected_run_count = is_refused ? 0 : 1;
  bool is_seen_right = record->run_count == expected_run_count && strcmp(record->seen, line->seen) == 0;
  if (!is_seen_right) {
    printf("The command ran %zu times, and saw \"%s\".\n", record->run_count, record->seen);
  }
  char name[256];
  name_line(line->arguments, ending, name, sizeof(name));
  return unit_test_report(SUBJECT, name, is_ended_right && is_seen_right);
}

/**
 * Run each command line of the table twice, on the same console.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_lines(void) {
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t case_count = sizeof(line_cases) / sizeof(line_cases[0]);
  size_t failures = 0;
  for (size_t i = 0; i < case_count; i++) {
    failures += check_line(&capture, &record, &line_cases[i], "");
  }
  for (size_t i = 0; i < case_count; i++) {
    failures += check_line(&capture, &record, &line_cases[i], " for the second time");
  }
  failures += unit_test_report(SUBJECT, "the values of each option agree", !record.has_wrong_value);
  end_capture(&capture);
  return failures;
}

/**
 * Let the sample program write to a full disk that got one byte already.
 *
 * @param struct capture *capture
 *   The capture of the program.
 * @param int buffer_mode
 *   _IOFBF when the byte waits in a buffer until the run ends; _IONBF when it
 *   could not be written before the run starts.
 */
static void send_to_full_disk(struct capture *capture, int buffer_mode) {
  FILE *full_disk = unit_test_open_full_disk();
  if (full_disk != NULL) {
    (void)setvbuf(full_disk, NULL, buffer_mode, BUFSIZ); // The runs show which one it has.
    (void)fputc('x', full_disk); // It fails, now or later: the disk is full.
  }
  send_results(capture, full_disk);
}

/**
 * Check how a run on a full disk ends.
 *
 * @param const struct exit_case *line
 *   What the command returns, and how the run ends.
 * @param int buffer_mode
 *   When the disk is full, as for send_to_full_disk().
 * @param const char *name
 *   What the check shows.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_full_disk(const struct exit_case *line, int buffer_mode, const char *name) {
  const struct expected_run expected = {.exit_code = line->expected_on_full_disk, .errors = line->errors, .error = "the results can't be written."};
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  record.exit_code = (enum console_exit_code)line->returned;
  send_to_full_disk(&capture, buffer_mode);
  size_t failures = check_run(&capture, list_arguments, &expected, name);
  end_capture(&capture);
  return failures;
}

/**
 * Check how a run ends after what a command returns, also on a full disk.
 *
 * @param const struct exit_case *line
 *   What the command returns, and how the run ends.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_exit_code(const struct exit_case *line) {
  const struct expected_run expected = {.exit_code = line->expected, .errors = line->errors};
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  record.exit_code = (enum console_exit_code)line->returned;
  size_t failures = check_run(&capture, list_arguments, &expected, line->name);
  end_capture(&capture);
  char name[96];
  (void)snprintf(name, sizeof(name), "%s, when the disk is full at the end", line->name); // Every name fits.
  failures += check_full_disk(line, _IOFBF, name);
  (void)snprintf(name, sizeof(name), "%s, when the disk was full before", line->name); // Every name fits.
  failures += check_full_disk(line, _IONBF, name);
  return failures;
}

/**
 * Run a console that is missing.
 *
 * @param void *context
 *   An int that receives what console_run() returns.
 */
static void run_nothing(void *context) {
  int *exit_code = context;
  *exit_code = console_run(NULL, 0, NULL);
}

/**
 * Check the runs of a program without commands, and of none at all.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_empty_programs(void) {
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .error = "the program has no commands."};
  int exit_code = -1;
  size_t failures = unit_test_error_text("console_run(): a missing console is said on stderr", "Error: there is no console.\n", run_nothing, &exit_code);
  failures += unit_test_report(SUBJECT, "the console is NULL", exit_code == CONSOLE_FAILURE);
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  failures += check_run(&capture, list_arguments, &expected, "the program has no commands");
  end_capture(&capture);
  return failures;
}

/**
 * Check the runs whose arguments are missing, as main() can get them.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_arguments(void) {
  char program_name[] = "photos";
  char *argv[] = {program_name, NULL};
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  int exit_code = console_run(console, 1, NULL);
  size_t failures = unit_test_report(SUBJECT, "the arguments are NULL", exit_code == CONSOLE_INVALID);
  exit_code = console_run(console, 2, NULL);
  failures += unit_test_report(SUBJECT, "the arguments are NULL, and counted", exit_code == CONSOLE_INVALID);
  exit_code = console_run(console, 0, &argv[1]);
  failures += unit_test_report(SUBJECT, "not even the program's name is there", exit_code == CONSOLE_INVALID);
  end_capture(&capture);
  return failures;
}

/**
 * Check what is written for a kind of refusal that doesn't exist.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_unknown_refusal(void) {
  struct console_refusal refusal = {.kind = (enum console_refusal_kind)(CONSOLE_REFUSAL_NEED + 1)};
  FILE *stream = unit_test_open_text("");
  if (stream == NULL) {
    return unit_test_report("console_internal_refusal_write()", "a file for the refusal", false);
  }
  struct console_writer writer;
  console_internal_writer_start(&writer, stream);
  console_internal_refusal_write(&writer, &refusal);
  console_internal_writer_send(&writer);
  bool is_right = unit_test_has_stream_bytes(stream, "the command line is refused.", 28);
  (void)fclose(stream); // It was read already.
  return unit_test_report("console_internal_refusal_write()", "a kind that doesn't exist", is_right);
}

/**
 * Check that two consoles don't touch each other.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_two_consoles(void) {
  const char *const size_arguments[] = {"list", "there", "size", NULL};
  struct sample_record first_record;
  struct sample_record second_record;
  struct capture first_capture;
  struct capture second_capture;
  struct console *first = create_sample_program(&first_record);
  struct console *second = create_sample_program(&second_record);
  start_capture(&first_capture, SUBJECT, first);
  start_capture(&second_capture, SUBJECT, second);
  int first_code = run_captured(&first_capture, list_arguments);
  int second_code = run_captured(&second_capture, size_arguments);
  size_t failures = unit_test_report(SUBJECT, "two consoles at once", first_code == CONSOLE_SUCCESS && second_code == CONSOLE_SUCCESS);
  failures += unit_test_text("what the first console gave its command", first_record.seen, "list folder[1]=here order[0]=name");
  failures += unit_test_text("what the second console gave its command", second_record.seen, "list folder[1]=there order[1]=size");
  end_capture(&first_capture);
  second_code = run_captured(&second_capture, list_arguments);
  failures += unit_test_report(SUBJECT, "one console after the other is gone", second_code == CONSOLE_SUCCESS && second_record.run_count == 2);
  end_capture(&second_capture);
  return failures;
}

/**
 * The photos of the longest command line.
 */
static const struct console_argument photo_argument = {
  .name = "photo",
  .description = "the photos",
  .use = CONSOLE_REPEATED,
};

/**
 * Compare the photos of the longest command line with their names.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A size_t that receives the number of photos that came in their order.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code count_photos(struct console *console, const struct console_input *input, void *context) {
  size_t *right_count = context;
  (void)console;
  size_t photo_count = console_input_argument_count(input, &photo_argument);
  for (size_t i = 0; i < photo_count; i++) {
    char expected[PHOTO_NAME_SIZE];
    (void)snprintf(expected, sizeof(expected), "%06zu", i % PHOTO_COUNT); // It always fits.
    const char *photo = console_input_argument_at(input, &photo_argument, i);
    *right_count += (strcmp(photo, expected) == 0);
  }
  return CONSOLE_SUCCESS;
}

/**
 * Give a command as many arguments as a large folder has photos.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_many_arguments(void) {
  static char names[PHOTO_COUNT][PHOTO_NAME_SIZE];
  static char *argv[PHOTO_COUNT + 2];
  char program_name[] = "photos";
  char command_name[] = "count";
  argv[0] = program_name;
  argv[1] = command_name;
  for (size_t i = 0; i < PHOTO_COUNT; i++) {
    (void)snprintf(names[i], sizeof(names[i]), "%06zu", i % PHOTO_COUNT); // It always fits.
    argv[i + 2] = names[i];
  }
  size_t right_count = 0;
  struct console *console = create_photos_console();
  struct console_command *count = console_add_command(console, "count", "counts photos", count_photos, &right_count);
  console_add_argument(count, &photo_argument);
  int exit_code = console_run(console, PHOTO_COUNT + 2, argv);
  console_destroy(&console);
  return unit_test_report(SUBJECT, "100,000 arguments, in their order", exit_code == CONSOLE_SUCCESS && right_count == PHOTO_COUNT);
}

/** {@inheritdoc} */
size_t run_run_unit_tests(void) {
  size_t failures = check_lines();
  for (size_t i = 0; i < sizeof(exit_cases) / sizeof(exit_cases[0]); i++) {
    failures += check_exit_code(&exit_cases[i]);
  }
  failures += check_empty_programs();
  failures += check_missing_arguments();
  failures += check_unknown_refusal();
  failures += check_two_consoles();
  failures += check_many_arguments();
  return failures;
}
