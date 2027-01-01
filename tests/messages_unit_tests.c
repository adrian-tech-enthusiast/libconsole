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
 * @file messages_unit_tests.c
 * @brief Test the messages that a run shows on stderr.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <logger.h>
#include <logger_rule_exceptions.h>
#include <test.h>
#include "../src/console_fields.h"
#include "../src/output.h"
#include "capture.h"
#include "messages_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * How many levels the logger has.
 */
#define LEVEL_COUNT 8

/**
 * The room for a word of a command line that a command runs.
 */
#define WORD_SIZE 16

/**
 * What stderr shows of one message of each level, with --quiet.
 */
#define QUIET_LINES \
  "Emergency: message 0\n" \
  "Alert: message 1\n" \
  "Critical: message 2\n" \
  "Error: message 3\n"

/**
 * The same, without an option.
 */
#define NORMAL_LINES QUIET_LINES "Warning: message 4\nNotice: message 5\n"

/**
 * The same, with --verbose.
 */
#define VERBOSE_LINES NORMAL_LINES "Info: message 6\nDebug: message 7\n"

/**
 * The error when the logger can't take the messages.
 */
#define NO_PLACE "the logger can't take the messages: it has 8 destinations, or one of them started this run."

/**
 * How often each level came to a destination of the program.
 */
struct level_counter {

  /**
   * The number of messages, by the number of the level.
   *
   * @var size_t counts[LEVEL_COUNT].
   */
  size_t counts[LEVEL_COUNT];
};

/**
 * What the commands do, and what they saw.
 */
struct message_record {

  /**
   * How many times the command "talk" ran.
   *
   * @var size_t talk_count.
   */
  size_t talk_count;

  /**
   * The console whose command "outer" runs; NULL for its own.
   *
   * @var struct console *inner_console.
   */
  struct console *inner_console;

  /**
   * What the command "outer" runs after "photos", up to three words; NULL for one
   * that is missing.
   *
   * @var const char *inner_words[3].
   */
  const char *inner_words[3];

  /**
   * What that run returned.
   *
   * @var int inner_exit_code.
   */
  int inner_exit_code;
};

/**
 * A destination that runs a command when it gets a message.
 */
struct running_destination {

  /**
   * The console.
   *
   * @var struct console *console.
   */
  struct console *console;

  /**
   * How many times it ran a command: only at its first message.
   *
   * @var size_t run_count.
   */
  size_t run_count;

  /**
   * What console_run() returned.
   *
   * @var int exit_code.
   */
  int exit_code;
};

/**
 * A command line, and what stderr shows.
 */
struct level_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[MAX_ARGUMENT_COUNT].
   */
  const char *arguments[MAX_ARGUMENT_COUNT];

  /**
   * What stderr gets.
   *
   * @var const char *errors.
   */
  const char *errors;
};

/**
 * A run inside a run, and what stderr shows of both.
 */
struct inner_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What the user types after the program's name, with a NULL at the end.
   *
   * @var const char *arguments[4].
   */
  const char *arguments[4];

  /**
   * What the command "outer" runs.
   *
   * @var const char *inner_words[3].
   */
  const char *inner_words[3];

  /**
   * What stderr gets.
   *
   * @var const char *errors.
   */
  const char *errors;

  /**
   * What the inner run returns.
   *
   * @var int inner_exit_code.
   */
  int inner_exit_code;
};

/**
 * The command lines of one run.
 */
static const struct level_case level_cases[] = {
  {"neither option", {"talk"}, NORMAL_LINES},
  {"--quiet", {"talk", "--quiet"}, QUIET_LINES},
  {"--verbose", {"talk", "--verbose"}, VERBOSE_LINES},
  {"--verbose after --quiet", {"talk", "--quiet", "--verbose"}, VERBOSE_LINES},
  {"--quiet after --verbose", {"talk", "--verbose", "--quiet"}, QUIET_LINES},
  {"three of them", {"talk", "--verbose", "--quiet", "word", "--verbose"}, VERBOSE_LINES},
  {"--quiet after an argument", {"talk", "word", "--quiet"}, QUIET_LINES},
  {"--quiet as an argument", {"talk", "--", "--quiet"}, NORMAL_LINES},
  {"--quiet before an argument that is --verbose", {"talk", "--quiet", "--", "--verbose"}, QUIET_LINES},
};

/**
 * What the command "outer" shows before the inner run and after it, by its level.
 */
#define OUTER_QUIET "Error: outer\n"
#define OUTER_NORMAL OUTER_QUIET "Notice: outer\n"
#define OUTER_VERBOSE OUTER_NORMAL "Debug: outer\n"

/**
 * The runs inside a run.
 */
static const struct inner_case inner_cases[] = {
  {"no option in either", {"outer"}, {"talk"}, OUTER_NORMAL NORMAL_LINES OUTER_NORMAL, CONSOLE_SUCCESS},
  {"the inner run keeps --quiet", {"outer", "--quiet"}, {"talk"}, OUTER_QUIET QUIET_LINES OUTER_QUIET, CONSOLE_SUCCESS},
  {"the inner run keeps --verbose", {"outer", "--verbose"}, {"talk"}, OUTER_VERBOSE VERBOSE_LINES OUTER_VERBOSE, CONSOLE_SUCCESS},
  {"--quiet inside --verbose", {"outer", "--verbose"}, {"talk", "--quiet"}, OUTER_VERBOSE QUIET_LINES OUTER_VERBOSE, CONSOLE_SUCCESS},
  {"--verbose inside --quiet", {"outer", "--quiet"}, {"talk", "--verbose"}, OUTER_QUIET VERBOSE_LINES OUTER_QUIET, CONSOLE_SUCCESS},
  {"--quiet inside nothing", {"outer"}, {"talk", "--quiet"}, OUTER_NORMAL QUIET_LINES OUTER_NORMAL, CONSOLE_SUCCESS},
  {"the last option of the inner run counts", {"outer", "--quiet"}, {"talk", "--quiet", "--verbose"}, OUTER_QUIET VERBOSE_LINES OUTER_QUIET, CONSOLE_SUCCESS},
  {"an inner command line that is refused", {"outer", "--quiet"}, {"talk", "--zebra"}, OUTER_QUIET "Error: unknown option '--zebra'.\nUsage: photos talk [options] [<word>]\n" OUTER_QUIET, CONSOLE_INVALID},
  {"an inner command that prints a wrong result", {"outer", "--quiet"}, {"fail", "--verbose"}, OUTER_QUIET "Error: the command 'fail': it printed a result that is NULL.\n" OUTER_QUIET, CONSOLE_FAILURE},
};

/**
 * The command line that runs the command "talk", and how that run ends.
 */
static const char *const talk_arguments[] = {"talk", NULL};
static const struct expected_run normal_run = {.exit_code = CONSOLE_SUCCESS, .results = "done.\n", .errors = NORMAL_LINES};

/**
 * Send one message of each level.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A struct message_record.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_talk(struct console *console, const struct console_input *input, void *context) {
  struct message_record *record = context;
  (void)input;
  record->talk_count++;
  for (int level = LOGGER_EMERGENCY; level <= LOGGER_DEBUG; level++) {
    logger_log_text((enum logger_level)level, "talk", "message %d", level);
  }
  console_print(console, "done.");
  return CONSOLE_SUCCESS;
}

/**
 * Print a result that is refused.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_fail(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print(console, NULL);
  return CONSOLE_SUCCESS;
}

/**
 * Send three messages of the command "outer".
 */
static void send_outer_messages(void) {
  logger_log(LOGGER_ERROR, "outer", "outer");
  logger_log(LOGGER_NOTICE, "outer", "outer");
  logger_log(LOGGER_DEBUG, "outer", "outer");
}

/**
 * Run another command, with messages before and after it.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A struct message_record.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_outer(struct console *console, const struct console_input *input, void *context) {
  struct message_record *record = context;
  (void)input;

  // main() gets texts that a program may change.
  char program_name[] = "photos";
  char words[3][WORD_SIZE];
  char *argv[] = {program_name, NULL, NULL, NULL, NULL};
  int argc = 1;
  for (size_t i = 0; i < 3 && record->inner_words[i] != NULL; i++) {
    (void)snprintf(words[i], sizeof(words[i]), "%s", record->inner_words[i]); // Every word of the table fits.
    argv[argc] = words[i];
    argc++;
  }
  struct console *inner_console = (record->inner_console != NULL) ? record->inner_console : console;
  send_outer_messages();
  record->inner_exit_code = console_run(inner_console, argc, argv);
  send_outer_messages();
  return CONSOLE_SUCCESS;
}

/**
 * Create the program of these tests.
 *
 * @param struct message_record *record
 *   What its commands do and see.
 *
 * @return struct console*
 *   The program, which console_destroy() frees.
 */
static struct console* create_program(struct message_record *record) {
  struct console *console = create_photos_console();
  struct console_command *talk = console_add_command(console, "talk", "sends messages", run_talk, record);
  console_add_argument(talk, &(struct console_argument){.name = "word", .description = "a word", .use = CONSOLE_OPTIONAL});

  // The run reports a command that can't be added.
  (void)console_add_command(console, "fail", "prints a wrong result", run_fail, record);
  (void)console_add_command(console, "outer", "runs another command", run_outer, record);
  return console;
}

/**
 * Count a message: the function of a destination.
 *
 * @param const struct logger_message *message
 *   The message.
 * @param void *context
 *   A struct level_counter.
 *
 * @return bool
 *   true: the message is taken.
 */
static bool count_message(const struct logger_message *message, void *context) {
  struct level_counter *counter = context;
  counter->counts[message->level]++;
  return true;
}

/**
 * Tell whether each level came as often as the others, and forget them.
 *
 * @param struct level_counter *counter
 *   The counter.
 * @param size_t expected
 *   How often each has to have come.
 *
 * @return bool
 *   true when they did; otherwise false.
 */
static bool has_counted(struct level_counter *counter, size_t expected) {
  bool is_right = true;
  for (size_t i = 0; i < LEVEL_COUNT; i++) {
    if (counter->counts[i] != expected) {
      printf("Level %zu came %zu times.\n", i, counter->counts[i]);
      is_right = false;
    }
    counter->counts[i] = 0;
  }
  return is_right;
}

/**
 * Add destinations of the program to the logger.
 *
 * @param struct logger_destination *destinations
 *   Receives them. They stay there until remove_destinations().
 * @param size_t count
 *   How many.
 * @param struct level_counter *counter
 *   Counts what they get.
 *
 * @return size_t
 *   How many the logger took.
 */
static size_t add_destinations(struct logger_destination *destinations, size_t count, struct level_counter *counter) {
  size_t added_count = 0;
  for (size_t i = 0; i < count; i++) {
    destinations[i].write_message = count_message;
    destinations[i].context = counter;
    destinations[i].lowest_level = LOGGER_DEBUG;
    enum logger_status status = logger_add_destination(&destinations[i]);
    added_count += (status == LOGGER_OK);
  }
  return added_count;
}

/**
 * Take destinations of the program out of the logger again.
 *
 * @param const struct logger_destination *destinations
 *   The destinations.
 * @param size_t count
 *   How many.
 *
 * @return size_t
 *   How many the logger gave back.
 */
static size_t remove_destinations(const struct logger_destination *destinations, size_t count) {
  size_t removed_count = 0;
  for (size_t i = 0; i < count; i++) {
    enum logger_status status = logger_remove_destination(&destinations[i]);
    removed_count += (status == LOGGER_OK);
  }
  return removed_count;
}

/**
 * Check that the logger has room for all of its destinations, so that nothing of a
 * console is left in it.
 *
 * @param const char *run_name
 *   What the console did before.
 *
 * @return size_t
 *   The number of checks that failed: 0 or 1.
 */
static size_t check_empty_logger(const char *run_name) {
  struct logger_destination destinations[LOGGER_DESTINATION_LIMIT];
  struct level_counter counter = {{0}};
  size_t count = add_destinations(destinations, LOGGER_DESTINATION_LIMIT, &counter);
  size_t removed_count = remove_destinations(destinations, count);
  char name[128];
  (void)snprintf(name, sizeof(name), "%s: nothing is left in the logger", run_name); // Every name fits.
  return unit_test_report(SUBJECT, name, count == LOGGER_DESTINATION_LIMIT && removed_count == count);
}

/**
 * Check which levels a command line shows, and that a log of the program gets all of
 * them.
 *
 * @param struct capture *capture
 *   The capture of the program.
 * @param const struct level_case *line
 *   The command line.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_level(struct capture *capture, const struct level_case *line) {
  const struct expected_run expected = {.results = "done.\n", .errors = line->errors};
  struct level_counter counter = {{0}};
  struct logger_destination log;
  size_t added_count = add_destinations(&log, 1, &counter);
  size_t failures = check_run(capture, line->arguments, &expected, line->name);
  size_t removed_count = remove_destinations(&log, 1);
  bool is_counted = has_counted(&counter, 1);
  bool is_own_log_right = added_count == 1 && removed_count == 1 && is_counted;
  char name[128];
  (void)snprintf(name, sizeof(name), "%s: the program's own log gets every message once", line->name); // Every name fits.
  failures += unit_test_report(SUBJECT, name, is_own_log_right);
  failures += check_empty_logger(line->name);
  return failures;
}

/**
 * Check which levels each command line shows.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_levels(void) {
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(level_cases) / sizeof(level_cases[0]); i++) {
    failures += check_level(&capture, &level_cases[i]);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check what a run inside a run shows, and what the outer one shows after it.
 *
 * @param const struct inner_case *line
 *   The two runs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_inner_run(const struct inner_case *line) {
  struct expected_run expected = {.exit_code = CONSOLE_SUCCESS, .errors = line->errors};
  expected.results = (line->inner_exit_code == CONSOLE_SUCCESS) ? "done.\n" : "";
  struct message_record record = {.inner_exit_code = -1};
  memcpy(record.inner_words, line->inner_words, sizeof(record.inner_words));
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  bool is_right = run_and_compare(&capture, line->arguments, &expected);
  end_capture(&capture);
  size_t failures = unit_test_report(SUBJECT, line->name, is_right && record.inner_exit_code == line->inner_exit_code);
  failures += check_empty_logger(line->name);
  return failures;
}

/**
 * Check that a command line which runs no command leaves nothing in the logger, and that
 * its options are forgotten.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_idle_runs(void) {
  const char *const refused_arguments[] = {"talk", "--zebra", "--verbose", NULL};
  const char *const help_arguments[] = {"talk", "--verbose", "--help", NULL};
  const struct expected_run refusal = {.exit_code = CONSOLE_INVALID, .error = "unknown option '--zebra'.", .usage = "photos talk [options] [<word>]"};
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t failures = check_run(&capture, refused_arguments, &refusal, "a command line that is refused");
  failures += check_empty_logger("a command line that is refused");
  int exit_code = run_captured(&capture, help_arguments);
  failures += unit_test_report(SUBJECT, "a help with --verbose", exit_code == CONSOLE_SUCCESS);
  failures += check_empty_logger("a help with --verbose");
  failures += check_run(&capture, talk_arguments, &normal_run, "a --verbose that was refused doesn't count for the next run");
  end_capture(&capture);
  return failures;
}

/**
 * Check that no message is shown while no command runs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_outside_command(void) {
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  logger_log(LOGGER_ERROR, "main", "before the run");
  size_t failures = check_run(&capture, talk_arguments, &normal_run, "no message is shown before a run");
  logger_log(LOGGER_ERROR, "main", "after the run");
  bool is_read = read_capture(&capture);
  bool is_silent = has_written(&capture, "", "");
  failures += unit_test_report(SUBJECT, "no message is shown after a run", is_read && is_silent);
  end_capture(&capture);
  return failures;
}

/**
 * Check a program that gave its error stream to the logger itself. It shows every level there,
 * and the run adds nothing: no message comes twice, and --quiet changes nothing.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_own_stream(void) {
  const char *const quiet_arguments[] = {"talk", "--quiet", NULL};
  const struct expected_run verbose_run = {.results = "done.\n", .errors = VERBOSE_LINES};
  const struct expected_run silent_run = {.results = "done.\n", .errors = QUIET_LINES};
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  enum logger_status added_status = logger_add_stream(console->error_output, LOGGER_DEBUG, LOGGER_SHORT);
  size_t failures = check_run(&capture, quiet_arguments, &verbose_run, "the program shows the messages on stderr itself: each comes once");
  enum logger_status removed_status = logger_remove_stream(console->error_output);
  failures += unit_test_report(SUBJECT, "the stream of the program is still there after the run", added_status == LOGGER_OK && removed_status == LOGGER_OK);
  failures += check_run(&capture, quiet_arguments, &silent_run, "without it, --quiet counts again");
  failures += check_empty_logger("a program that shows the messages itself");
  end_capture(&capture);
  return failures;
}

/**
 * Check a command that runs a command of another console, on the same stream. No message comes
 * twice, and the first command line decides which are shown, also after the inner run.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_two_consoles(void) {
  const char *const arguments[] = {"outer", "--verbose", NULL};
  const struct expected_run expected = {.results = "done.\n", .errors = OUTER_VERBOSE VERBOSE_LINES OUTER_VERBOSE};
  struct message_record record = {.inner_words = {"talk", "--quiet", NULL}, .inner_exit_code = -1};
  struct capture capture;
  struct console *console = create_program(&record);
  record.inner_console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  console_internal_set_streams(record.inner_console, console->output, console->error_output);
  size_t failures = check_run(&capture, arguments, &expected, "a command of another console: each message comes once");
  failures += unit_test_report(SUBJECT, "the command of the other console ran", record.talk_count == 1 && record.inner_exit_code == CONSOLE_SUCCESS);
  failures += check_empty_logger("two consoles");
  end_capture(&capture);
  console_destroy(&record.inner_console);
  return failures;
}

/**
 * Check a run while the logger has no place left.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_full_logger(void) {
  const char *const verbose_arguments[] = {"talk", "--verbose", NULL};
  const struct expected_run refusal = {.exit_code = CONSOLE_FAILURE, .error = NO_PLACE};
  struct logger_destination destinations[LOGGER_DESTINATION_LIMIT];
  struct level_counter counter = {{0}};
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t added_count = add_destinations(destinations, LOGGER_DESTINATION_LIMIT, &counter);
  size_t failures = check_run(&capture, verbose_arguments, &refusal, "eight destinations before the run");
  bool is_silent = has_counted(&counter, 0);
  failures += unit_test_report(SUBJECT, "the command doesn't run then", record.talk_count == 0 && is_silent);
  size_t removed_count = remove_destinations(destinations, added_count);
  failures += unit_test_report(SUBJECT, "the logger gives all eight back", removed_count == LOGGER_DESTINATION_LIMIT);
  failures += check_run(&capture, talk_arguments, &normal_run, "the --verbose before is forgotten");
  end_capture(&capture);
  return failures;
}

/**
 * Check the runs while the logger has one place left.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_last_place(void) {
  const char *const outer_arguments[] = {"outer", NULL};
  const struct expected_run nested_run = {.results = "done.\n", .errors = OUTER_NORMAL NORMAL_LINES OUTER_NORMAL};
  struct logger_destination destinations[LOGGER_DESTINATION_LIMIT - 1];
  struct level_counter counter = {{0}};
  struct message_record record = {.inner_words = {"talk", NULL, NULL}};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  size_t added_count = add_destinations(destinations, LOGGER_DESTINATION_LIMIT - 1, &counter);
  size_t failures = check_run(&capture, talk_arguments, &normal_run, "seven destinations before the run");
  bool is_counted = has_counted(&counter, LOGGER_DESTINATION_LIMIT - 1);
  failures += unit_test_report(SUBJECT, "each of the seven gets every message", is_counted);
  failures += check_run(&capture, outer_arguments, &nested_run, "a run inside a run needs one place only");
  size_t removed_count = remove_destinations(destinations, added_count);
  failures += unit_test_report(SUBJECT, "the logger gives all seven back", removed_count == LOGGER_DESTINATION_LIMIT - 1);
  failures += check_empty_logger("two runs with seven destinations");
  end_capture(&capture);
  return failures;
}

/**
 * Run a command at the first message: the function of a destination.
 *
 * @param const struct logger_message *message
 *   Not used.
 * @param void *context
 *   A struct running_destination.
 *
 * @return bool
 *   true: the message is taken.
 */
static bool run_at_first_message(const struct logger_message *message, void *context) {
  struct running_destination *destination = context;
  (void)message;
  if (destination->run_count == 0) {
    char program_name[] = "photos";
    char command_name[] = "talk";
    char option[] = "--verbose";
    char *argv[] = {program_name, command_name, option, NULL};
    destination->run_count++;
    destination->exit_code = console_run(destination->console, 3, argv);
  }
  return true;
}

/**
 * Check that a destination can't run a command, and that the command which sent
 * the message goes on as before.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_run_in_destination(void) {
  const struct expected_run expected = {.results = "done.\n", .errors = "Error: " NO_PLACE "\n" NORMAL_LINES};
  struct message_record record = {0};
  struct capture capture;
  struct console *console = create_program(&record);
  start_capture(&capture, SUBJECT, console);
  struct running_destination running = {.console = console, .exit_code = -1};
  struct logger_destination destination = {.write_message = run_at_first_message, .context = &running, .lowest_level = LOGGER_DEBUG};
  enum logger_status added_status = logger_add_destination(&destination);
  size_t failures = check_run(&capture, talk_arguments, &expected, "a command goes on after a destination tried to run one");
  enum logger_status removed_status = logger_remove_destination(&destination);
  failures += unit_test_report(SUBJECT, "the logger takes the destination, and gives it back", added_status == LOGGER_OK && removed_status == LOGGER_OK);
  bool is_refused = running.exit_code == CONSOLE_FAILURE && record.talk_count == 1;
  failures += unit_test_report(SUBJECT, "a destination can't run a command", is_refused);
  failures += check_empty_logger("a destination that tried to run a command");
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
size_t run_messages_unit_tests(void) {
  size_t failures = check_levels();
  for (size_t i = 0; i < sizeof(inner_cases) / sizeof(inner_cases[0]); i++) {
    failures += check_inner_run(&inner_cases[i]);
  }
  failures += check_idle_runs();
  failures += check_outside_command();
  failures += check_own_stream();
  failures += check_two_consoles();
  failures += check_full_logger();
  failures += check_last_place();
  failures += check_run_in_destination();
  return failures;
}
