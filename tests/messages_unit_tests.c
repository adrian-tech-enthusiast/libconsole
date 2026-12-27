/**
 * @file messages_unit_tests.c
 * @brief Test the messages that a run shows on stderr.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <logger.h>
#include <test.h>
#include "../src/output.h"
#include "../src/structs.h"
#include "capture.h"
#include "messages_unit_tests.h"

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
   * @var int counts[LEVEL_COUNT].
   */
  int counts[LEVEL_COUNT];
};

/**
 * What the commands do, and what they saw.
 */
struct message_record {

  /**
   * How many times the command "talk" ran.
   *
   * @var int talk_count.
   */
  int talk_count;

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
   * @var int run_count.
   */
  int run_count;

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
 * Send one message of each level.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A struct message_record.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_talk(struct console *console, const struct console_input *input, void *context) {
  struct message_record *record = context;
  (void)input;
  record->talk_count++;
  for (int level = LOGGER_EMERGENCY; level <= LOGGER_DEBUG; level++) {
    char text[WORD_SIZE];
    int length = snprintf(text, sizeof(text), "message %d", level);
    logger_log_formatted((enum logger_level)level, "talk", text, length);
  }
  console_print(console, "done.", 0);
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
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_fail(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print(console, NULL, 0);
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
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_outer(struct console *console, const struct console_input *input, void *context) {
  struct message_record *record = context;
  (void)input;
  // main() gets texts that a program may change.
  char program_name[] = "photos";
  char words[3][WORD_SIZE];
  char *argv[] = {program_name, NULL, NULL, NULL, NULL};
  int argc = 1;
  for (size_t i = 0; i < 3 && record->inner_words[i] != NULL; i++) {
    snprintf(words[i], sizeof(words[i]), "%s", record->inner_words[i]);
    argv[argc] = words[i];
    argc++;
  }
  send_outer_messages();
  record->inner_exit_code = console_run(console, argc, argv);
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
static struct console *create_program(struct message_record *record) {
  struct console *console = console_create("photos", "1.2.0");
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
 * @return int
 *   0.
 */
static int count_message(const struct logger_message *message, void *context) {
  struct level_counter *counter = context;
  counter->counts[message->level]++;
  return 0;
}

/**
 * Tell whether each level came as often as the others, and forget them.
 *
 * @param struct level_counter *counter
 *   The counter.
 * @param int expected
 *   How often each has to have come.
 *
 * @return int
 *   1 when they did; otherwise 0.
 */
static int has_counted(struct level_counter *counter, int expected) {
  int is_right = 1;
  for (size_t i = 0; i < LEVEL_COUNT; i++) {
    if (counter->counts[i] != expected) {
      printf("Level %zu came %d times.\n", i, counter->counts[i]);
      is_right = 0;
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
    int status = logger_add_destination(&destinations[i]);
    added_count += (status == 0);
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
    int status = logger_remove_destination(&destinations[i]);
    removed_count += (status == 0);
  }
  return removed_count;
}

/**
 * Tell whether the logger has room for all of its destinations, so that nothing of
 * a console is left in it.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int is_logger_empty(void) {
  struct logger_destination destinations[LOGGER_DESTINATION_LIMIT];
  struct level_counter counter = {{0}};
  size_t count = add_destinations(destinations, LOGGER_DESTINATION_LIMIT, &counter);
  size_t removed_count = remove_destinations(destinations, count);
  return count == LOGGER_DESTINATION_LIMIT && removed_count == count;
}

/**
 * Check which levels each command line shows, and that a log of the program gets
 * all of them.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_levels(void) {
  int failures = 0;
  struct level_counter counter = {{0}};
  struct logger_destination log;
  struct message_record record = {.talk_count = 0};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&record);
  for (size_t i = 0; i < sizeof(level_cases) / sizeof(level_cases[0]); i++) {
    const struct level_case *line = &level_cases[i];
    size_t added_count = add_destinations(&log, 1, &counter);
    int exit_code = run_captured(&capture, console, line->arguments);
    size_t removed_count = remove_destinations(&log, 1);
    int is_right = has_written(&capture, "done.\n", line->errors);
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, line->name);
    is_right = has_counted(&counter, 1);
    int is_own_log_right = added_count == 1 && removed_count == 1 && is_right != 0;
    failures += unit_test_report(SUBJECT, is_own_log_right, "the program's own log gets every message once");
    is_right = is_logger_empty();
    failures += unit_test_report(SUBJECT, is_right, "nothing is left in the logger");
  }
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check what a run inside a run shows, and what the outer one shows after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_inner_runs(void) {
  int failures = 0;
  struct message_record record = {.talk_count = 0};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&record);
  for (size_t i = 0; i < sizeof(inner_cases) / sizeof(inner_cases[0]); i++) {
    const struct inner_case *line = &inner_cases[i];
    memcpy(record.inner_words, line->inner_words, sizeof(record.inner_words));
    record.inner_exit_code = -1;
    int exit_code = run_captured(&capture, console, line->arguments);
    const char *results = (line->inner_exit_code == CONSOLE_SUCCESS) ? "done.\n" : "";
    int is_right = has_written(&capture, results, line->errors);
    int is_ended_right = exit_code == CONSOLE_SUCCESS && record.inner_exit_code == line->inner_exit_code;
    failures += unit_test_report(SUBJECT, is_ended_right != 0 && is_right != 0, line->name);
    is_right = is_logger_empty();
    failures += unit_test_report(SUBJECT, is_right, "nothing is left in the logger after both");
  }
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check that no message is shown while no command runs.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_outside_command(void) {
  const char *const refused_arguments[] = {"talk", "--zebra", "--verbose", NULL};
  const char *const help_arguments[] = {"talk", "--verbose", "--help", NULL};
  const char *const talk_arguments[] = {"talk", NULL};
  struct message_record record = {.talk_count = 0};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&record);
  console_set_streams(console, capture.output, capture.error_output);
  logger_log(LOGGER_ERROR, "main", "before the run");
  int exit_code = run_captured(&capture, console, refused_arguments);
  int is_right = has_error_and_usage(&capture, "unknown option '--zebra'.", "photos talk [options] [<word>]");
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_INVALID && is_right != 0, "no message is shown before a run");
  is_right = is_logger_empty();
  failures += unit_test_report(SUBJECT, is_right, "a command line that is refused leaves nothing in the logger");
  exit_code = run_captured(&capture, console, help_arguments);
  is_right = is_logger_empty();
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "a help leaves nothing in the logger");

  exit_code = run_captured(&capture, console, talk_arguments);
  logger_log(LOGGER_ERROR, "main", "after the run");
  long length = ftell(capture.error_output);
  failures += unit_test_report(SUBJECT, (length == 0), "no message is shown after a run");
  is_right = has_written(&capture, "done.\n", NORMAL_LINES);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "a --verbose that was refused doesn't count for the next run");
  int status = console_screen_set(&console->screen, 0, LOGGER_NOTICE);
  failures += unit_test_report("console_screen_set()", (status == 0), "a screen that is off is turned off");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Check a run while the logger has no place left, and one with a single place.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_full_logger(void) {
  const char *const verbose_arguments[] = {"talk", "--verbose", NULL};
  const char *const talk_arguments[] = {"talk", NULL};
  const char *const outer_arguments[] = {"outer", NULL};
  struct logger_destination destinations[LOGGER_DESTINATION_LIMIT];
  struct level_counter counter = {{0}};
  struct message_record record = {.talk_count = 0, .inner_words = {"talk", NULL, NULL}};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&record);
  size_t count = add_destinations(destinations, LOGGER_DESTINATION_LIMIT, &counter);
  int exit_code = run_captured(&capture, console, verbose_arguments);
  int is_right = has_only_error(&capture, NO_PLACE);
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_right != 0, "eight destinations before the run");
  is_right = has_counted(&counter, 0);
  failures += unit_test_report(SUBJECT, record.talk_count == 0 && is_right != 0, "the command doesn't run then");

  size_t removed_count = remove_destinations(destinations, 1);
  exit_code = run_captured(&capture, console, talk_arguments);
  is_right = has_written(&capture, "done.\n", NORMAL_LINES);
  failures += unit_test_report(SUBJECT, removed_count == 1 && exit_code == CONSOLE_SUCCESS && is_right != 0, "seven destinations, and the --verbose before is forgotten");
  is_right = has_counted(&counter, LOGGER_DESTINATION_LIMIT - 1);
  failures += unit_test_report(SUBJECT, is_right, "each of the seven gets every message");
  exit_code = run_captured(&capture, console, outer_arguments);
  is_right = has_written(&capture, "done.\n", OUTER_NORMAL NORMAL_LINES OUTER_NORMAL);
  failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "a run inside a run needs one place only");
  removed_count += remove_destinations(destinations + 1, count - 1);
  is_right = is_logger_empty();
  failures += unit_test_report(SUBJECT, removed_count == count && is_right != 0, "nothing is left in the logger at the end");
  console_destroy(console);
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
 * @return int
 *   0.
 */
static int run_at_first_message(const struct logger_message *message, void *context) {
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
  return 0;
}

/**
 * Check that a destination can't run a command, and that the command which sent
 * the message goes on as before.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_run_in_destination(void) {
  const char *const arguments[] = {"talk", NULL};
  struct message_record record = {.talk_count = 0};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&record);
  struct running_destination running = {.console = console, .exit_code = -1};
  struct logger_destination destination = {.write_message = run_at_first_message, .context = &running, .lowest_level = LOGGER_DEBUG};
  int status = logger_add_destination(&destination);
  int exit_code = run_captured(&capture, console, arguments);
  status += logger_remove_destination(&destination);
  int is_right = has_written(&capture, "done.\n", "Error: " NO_PLACE "\n" NORMAL_LINES);
  int failures = unit_test_report(SUBJECT, status == 0 && exit_code == CONSOLE_SUCCESS && is_right != 0, "a command goes on after a destination tried to run one");
  int is_refused = running.exit_code == CONSOLE_FAILURE && record.talk_count == 1;
  failures += unit_test_report(SUBJECT, is_refused, "a destination can't run a command");
  is_right = is_logger_empty();
  failures += unit_test_report(SUBJECT, is_right, "nothing is left in the logger after that");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_messages_unit_tests(void) {
  int failures = check_levels();
  failures += check_inner_runs();
  failures += check_outside_command();
  failures += check_full_logger();
  failures += check_run_in_destination();
  if (failures > 0) {
    printf("%d checks of the messages of a run failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
