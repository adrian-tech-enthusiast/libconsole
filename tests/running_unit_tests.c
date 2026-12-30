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
 * @file running_unit_tests.c
 * @brief Test a command that uses its console while it runs.
 */

#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "running_unit_tests.h"
#include "sample_program.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * What the command "work" reports for each thing it describes while it runs.
 */
#define LATE_ERROR "Error: the command 'work': it described something while it ran.\n"

/**
 * The same for four things.
 */
#define FOUR_LATE_ERRORS LATE_ERROR LATE_ERROR LATE_ERROR LATE_ERROR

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
 * The command line that runs the command "work".
 */
static const char *const work_arguments[] = {"work", NULL};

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
  console_add_flag(command, &(struct console_option){.name = "extra", .description = "a flag"});
  console_add_text_option(command, &(struct console_option){.name = "title", .value_name = "text", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_number_option(command, &(struct console_option){.name = "width", .value_name = "n", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_decimal_option(command, &(struct console_option){.name = "scale", .value_name = "x", .description = "a number", .use = CONSOLE_OPTIONAL}, 0, 9);
  console_add_choice_option(command, &(struct console_option){.name = "format", .value_name = "name", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
  console_add_argument(command, &(struct console_argument){.name = "photo", .description = "a text", .use = CONSOLE_OPTIONAL});
  console_add_choice_argument(command, &(struct console_argument){.name = "order", .description = "a word", .use = CONSOLE_OPTIONAL}, words, 2);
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
 * Create a program with the command "work", which has a default.
 *
 * @param struct work_record *record
 *   What the command does. It receives the command.
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_work_program(struct work_record *record) {
  struct console *console = create_photos_console();
  record->command = console_add_command(console, "work", "describes something", work, record);
  console_add_text_option(record->command, &(struct console_option){.name = "size", .value_name = "text", .description = "a text", .default_value = "small"});
  return console;
}

/**
 * Check that a command which describes something while it runs is told so.
 *
 * @param struct capture *capture
 *   The capture of the program.
 * @param struct work_record *record
 *   What the command does.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_descriptions(struct capture *capture, struct work_record *record) {
  // One error for each of the eight functions that describe, and then one for the question.
  const struct expected_run expected = {
    .exit_code = CONSOLE_FAILURE,
    .errors = FOUR_LATE_ERRORS FOUR_LATE_ERRORS,
    .error = "the command 'work': it asked for 'extra', which isn't described.",
  };
  record->is_describing = 1;
  int is_refused = run_and_compare(capture, work_arguments, &expected);
  record->is_describing = 0;
  int failures = unit_test_report(SUBJECT, is_refused != 0 && record->has_new_command == 0, "each description during a run is refused");
  failures += unit_test_report(SUBJECT, record->is_text_kept != 0, "the text of a default stays valid during the run");
  return failures;
}

/**
 * Check that a command that describes something while it runs changes nothing, and
 * that everything can be described again after the run.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_late_descriptions(void) {
  const char *const extra_arguments[] = {"work", "--extra", NULL};
  const char *const new_arguments[] = {"new", NULL};
  const struct expected_run success = {.exit_code = CONSOLE_SUCCESS};
  const struct expected_run no_option = {.exit_code = CONSOLE_INVALID, .error = "unknown option '--extra'.", .usage = "photos work [options]"};
  const struct expected_run no_command = {.exit_code = CONSOLE_INVALID, .error = "unknown command 'new'.", .usage = "photos <command> [options]"};
  struct work_record record = {.is_describing = 0};
  struct capture capture;
  struct console *console = create_work_program(&record);
  start_capture(&capture, SUBJECT, console);
  int failures = check_refused_descriptions(&capture, &record);
  record.is_text_kept = 0;
  int is_right = run_and_compare(&capture, work_arguments, &success);
  failures += unit_test_report(SUBJECT, is_right != 0 && record.is_text_kept != 0, "the next run is right, with the same default");
  failures += check_run(&capture, extra_arguments, &no_option, "the option was not added");
  failures += check_run(&capture, new_arguments, &no_command, "the command was not added");
  console_add_flag(record.command, &(struct console_option){.name = "extra", .description = "a flag"});
  failures += check_run(&capture, extra_arguments, &success, "an option is added between two runs");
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
    console_add_flag(record->outer_command, &(struct console_option){.name = "extra", .description = "a flag"});
  }
  return CONSOLE_SUCCESS;
}

/**
 * Check that a command can run another one, and that each keeps its own mistakes.
 *
 * @param const struct nested_case *line
 *   What the two commands do.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_nested_run(const struct nested_case *line) {
  const char *const arguments[] = {"outer", NULL};
  const struct expected_run expected = {.exit_code = line->outer_exit_code, .error = line->error};
  struct nested_record record = {.line = line, .inner_exit_code = -1};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);
  record.outer_command = console_add_command(console, "outer", "runs the other one", run_outer, &record);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "inner", "does nothing", run_inner, &record);
  int is_right = run_and_compare(&capture, arguments, &expected);
  end_capture(&capture);
  return unit_test_report(SUBJECT, is_right != 0 && record.inner_exit_code == line->inner_exit_code, line->name);
}

/**
 * Run a command line that is refused, and return its exit code, as the command "ask".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return int
 *   CONSOLE_INVALID, as the inner run.
 */
static int run_ask(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  char program_name[] = "photos";
  char command_name[] = "free";
  char option[] = "--zebra";
  char *argv[] = {program_name, command_name, option, NULL};
  return console_run(console, 3, argv);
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
  console_print(console, "3 photos.");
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
  const struct expected_run expected = {.exit_code = CONSOLE_FAILURE, .results = "3 photos.\n", .error = "the command 'free': it freed its own console."};
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, "console_destroy()", console);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "free", "frees its console", run_free, NULL);
  int failures = check_run(&capture, arguments, &expected, "a command can't free its own console");
  failures += check_run(&capture, arguments, &expected, "it can't in a second run either");
  end_capture(&capture);
  return failures;
}

/**
 * Check that a command which returns the exit code of a refused run inside it prints its own usage
 * line behind the one of the inner command.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_two_usage_lines(void) {
  const char *const arguments[] = {"ask", NULL};
  const struct expected_run expected = {
    .exit_code = CONSOLE_INVALID,
    .errors = "Error: unknown option '--zebra'.\nUsage: photos free [options]\n",
    .usage = "photos ask [options]",
  };
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "free", "frees its console", run_free, NULL);
  (void)console_add_command(console, "ask", "runs a wrong command line", run_ask, NULL);
  int failures = check_run(&capture, arguments, &expected, "a refused run inside a run prints a usage line of each");
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_running_unit_tests(void) {
  int failures = check_late_descriptions();
  for (size_t i = 0; i < sizeof(nested_cases) / sizeof(nested_cases[0]); i++) {
    failures += check_nested_run(&nested_cases[i]);
  }
  failures += check_early_end();
  failures += check_two_usage_lines();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
