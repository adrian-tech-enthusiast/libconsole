/**
 * @file running_unit_tests.c
 * @brief Test a command that uses its console while it runs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "running_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * What the command "work" reports for each thing it describes while it runs.
 */
#define LATE_ERROR "Error: the command 'work': it described something while it ran.\n"

/**
 * The same for five things.
 */
#define FIVE_LATE_ERRORS LATE_ERROR LATE_ERROR LATE_ERROR LATE_ERROR LATE_ERROR

/**
 * What the command "work" does, and what it saw.
 */
struct work_record {

  /**
   * The command itself, for the functions that describe.
   *
   * @var struct console_command *command.
   */
  struct console_command *command;

  /**
   * 1 when it describes something; otherwise 0.
   *
   * @var int is_describing.
   */
  int is_describing;

  /**
   * 1 when console_add_command() gave it a command; otherwise 0.
   *
   * @var int has_new_command.
   */
  int has_new_command;

  /**
   * 1 when the text it got at its start is the same at its end; otherwise 0.
   *
   * @var int is_text_kept.
   */
  int is_text_kept;
};

/**
 * A command that runs another one: what the two do, and how both runs end.
 */
struct nested_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * 1 when the outer command asks for something it doesn't have, before it runs the
   * inner one; otherwise 0.
   *
   * @var int is_outer_asking.
   */
  int is_outer_asking;

  /**
   * 1 when the inner command asks for something it doesn't have; otherwise 0.
   *
   * @var int is_inner_asking.
   */
  int is_inner_asking;

  /**
   * 1 when the outer command describes something after it ran the inner one;
   * otherwise 0.
   *
   * @var int is_outer_describing.
   */
  int is_outer_describing;

  /**
   * What the inner run returns.
   *
   * @var int inner_exit_code.
   */
  int inner_exit_code;

  /**
   * What the outer run returns.
   *
   * @var int outer_exit_code.
   */
  int outer_exit_code;

  /**
   * The error, without "Error: " in front; empty for none.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * What the two commands of a nested run know.
 */
struct nested_record {

  /**
   * What they do.
   *
   * @var const struct nested_case *line.
   */
  const struct nested_case *line;

  /**
   * The outer command.
   *
   * @var struct console_command *outer_command.
   */
  struct console_command *outer_command;

  /**
   * What the inner run returned.
   *
   * @var int inner_exit_code.
   */
  int inner_exit_code;
};

/**
 * A run inside a run.
 */
static const struct nested_case nested_cases[] = {
  {"a command runs another one", 0, 0, 0, CONSOLE_SUCCESS, CONSOLE_SUCCESS, ""},
  {"the outer command keeps its mistake", 1, 0, 0, CONSOLE_SUCCESS, CONSOLE_FAILURE, "the command 'outer': it asked for 'size', which isn't described."},
  {"the inner command keeps its mistake to itself", 0, 1, 0, CONSOLE_FAILURE, CONSOLE_SUCCESS, "the command 'inner': it asked for 'size', which isn't described."},
  {"the outer command still runs after the inner one", 0, 0, 1, CONSOLE_SUCCESS, CONSOLE_FAILURE, "the command 'outer': it described something while it ran."},
};

/**
 * Call each function that describes something once.
 *
 * @param struct console *console
 *   The console.
 * @param struct console_command *command
 *   The command "work".
 *
 * @return int
 *   1 when console_add_command() gave a command; otherwise 0.
 */
static int describe_everything(struct console *console, struct console_command *command) {
  const char *const words[] = {"jpeg", "png"};
  const struct console_command *new_command = console_add_command(console, "new", "does nothing", NULL, NULL);
  console_add_flag(command, "extra", "a flag");
  console_add_text_option(command, &(struct console_option){.name = "title", .value_name = "text", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_number_option(command, &(struct console_option){.name = "width", .value_name = "n", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_decimal_option(command, &(struct console_option){.name = "scale", .value_name = "x", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_choice_option(command, &(struct console_option){.name = "format", .value_name = "name", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
  console_add_argument(command, &(struct console_argument){.name = "photo", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_choice_argument(command, &(struct console_argument){.name = "order", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
  console_set_default(command, "size", "large");
  console_set_need(command, "size", "color");
  return new_command != NULL;
}

/**
 * Describe something and ask for it when the record says so, as the command "work".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A struct work_record.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int work(struct console *console, const struct console_input *input, void *context) {
  struct work_record *record = context;
  const char *size = console_input_text(input, "size");
  if (record->is_describing != 0) {
    record->has_new_command = describe_everything(console, record->command);
    (void)console_input_count(input, "extra");
  }
  record->is_text_kept = (strcmp(size, "small") == 0);
  return CONSOLE_SUCCESS;
}

/**
 * Run the console with one or two words, and compare how it ends.
 *
 * @param struct capture *capture
 *   The capture.
 * @param struct console *console
 *   The console.
 * @param const char *command_name
 *   The command.
 * @param const char *option
 *   The option after it, or NULL.
 * @param int expected_exit_code
 *   What console_run() has to return.
 * @param const char *error
 *   The error, without "Error: " in front; empty for none.
 * @param const char *usage
 *   The usage line after it, without "Usage: " in front; empty for none.
 *
 * @return int
 *   1 when it ends so; otherwise 0.
 */
static int is_run_right(struct capture *capture, struct console *console, const char *command_name, const char *option, int expected_exit_code, const char *error, const char *usage) {
  const char *const arguments[] = {command_name, option, NULL};
  int exit_code = run_captured(capture, console, arguments);
  int is_error_right = has_error_and_usage(capture, error, usage);
  return exit_code == expected_exit_code && is_error_right != 0;
}

/**
 * Check that a command that describes something while it runs changes nothing, and
 * that everything can be described again after the run.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_late_descriptions(void) {
  const char *const arguments[] = {"work", NULL};
  // One for each of the ten functions that describe, and then one for the question.
  const char *const errors = FIVE_LATE_ERRORS FIVE_LATE_ERRORS "Error: the command 'work': it asked for 'extra', which isn't described.\n";
  struct work_record record = {.is_describing = 1};
  struct capture capture;
  start_capture(&capture);
  struct console *console = console_create("photos", "1.2.0");
  record.command = console_add_command(console, "work", "describes something", work, &record);
  console_add_text_option(record.command, &(struct console_option){.name = "size", .value_name = "text", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_text_option(record.command, &(struct console_option){.name = "color", .value_name = "text", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_set_default(record.command, "size", "small");

  int exit_code = run_captured(&capture, console, arguments);
  int is_refused = strcmp(capture.errors, errors) == 0 && record.has_new_command == 0;
  int failures = unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_refused != 0, "each description during a run is refused");
  failures += unit_test_report(SUBJECT, (record.is_text_kept != 0), "the text of a default stays valid during the run");

  record.is_describing = 0;
  int is_right = is_run_right(&capture, console, "work", NULL, CONSOLE_SUCCESS, "", "");
  failures += unit_test_report(SUBJECT, is_right != 0 && record.is_text_kept != 0, "the next run is right, with the same default");
  is_right = is_run_right(&capture, console, "work", "--extra", CONSOLE_INVALID, "unknown option '--extra'.", "photos work [options]");
  failures += unit_test_report(SUBJECT, is_right, "the option was not added");
  is_right = is_run_right(&capture, console, "new", NULL, CONSOLE_INVALID, "unknown command 'new'.", "photos <command> [options]");
  failures += unit_test_report(SUBJECT, is_right, "the command was not added");

  console_add_flag(record.command, "extra", "a flag");
  is_right = is_run_right(&capture, console, "work", "--extra", CONSOLE_SUCCESS, "", "");
  failures += unit_test_report(SUBJECT, is_right, "an option is added between two runs");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Do the work of the inner command of a nested run.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A struct nested_record.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_inner(struct console *console, const struct console_input *input, void *context) {
  const struct nested_record *record = context;
  (void)console;
  if (record->line->is_inner_asking != 0) {
    (void)console_input_count(input, "size");
  }
  return CONSOLE_SUCCESS;
}

/**
 * Do the work of the outer command of a nested run.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   A struct nested_record.
 *
 * @return int
 *   CONSOLE_SUCCESS.
 */
static int run_outer(struct console *console, const struct console_input *input, void *context) {
  struct nested_record *record = context;
  char program_name[] = "photos";
  char command_name[] = "inner";
  char *argv[] = {program_name, command_name, NULL};
  if (record->line->is_outer_asking != 0) {
    (void)console_input_count(input, "size");
  }
  record->inner_exit_code = console_run(console, 2, argv);
  if (record->line->is_outer_describing != 0) {
    console_add_flag(record->outer_command, "extra", "a flag");
  }
  return CONSOLE_SUCCESS;
}

/**
 * Check that a command can run another one, and that each keeps its own mistakes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_nested_runs(void) {
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(nested_cases) / sizeof(nested_cases[0]); i++) {
    const struct nested_case *line = &nested_cases[i];
    struct nested_record record = {.line = line, .inner_exit_code = -1};
    struct console *console = console_create("photos", "1.2.0");
    record.outer_command = console_add_command(console, "outer", "runs the other one", run_outer, &record);
    // The run reports a command that can't be added.
    (void)console_add_command(console, "inner", "does nothing", run_inner, &record);
    int is_right = is_run_right(&capture, console, "outer", NULL, line->outer_exit_code, line->error, "");
    failures += unit_test_report(SUBJECT, is_right != 0 && record.inner_exit_code == line->inner_exit_code, line->name);
    console_destroy(console);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Free the own console, and print a result afterwards, as the command "free".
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
static int run_free(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_destroy(console);
  console_print(console, "3 photos.", 0);
  return CONSOLE_SUCCESS;
}

/**
 * Check that a command which frees its own console does nothing but fail, and that the
 * program can run it again and free the console itself.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_early_end(void) {
  const char *const arguments[] = {"free", NULL};
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  struct console *console = console_create("photos", "1.2.0");
  // The run reports a command that can't be added.
  (void)console_add_command(console, "free", "frees its console", run_free, NULL);
  for (int i = 0; i < 2; i++) {
    int exit_code = run_captured(&capture, console, arguments);
    int is_right = has_written(&capture, "3 photos.\n", "Error: the command 'free': it freed its own console.\n");
    failures += unit_test_report("console_destroy()", exit_code == CONSOLE_FAILURE && is_right != 0, "a command can't free its own console");
  }
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_running_unit_tests(void) {
  int failures = check_late_descriptions();
  failures += check_nested_runs();
  failures += check_early_end();
  if (failures > 0) {
    printf("%d checks of a command that runs failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
