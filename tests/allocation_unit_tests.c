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
 * @file allocation_unit_tests.c
 * @brief Test what the library does when there is no memory.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/console.h"
#include "../include/console_rule_exceptions.h"
#include "../src/console_fields.h"
#include "allocation_unit_tests.h"
#include "capture.h"
#include "sample_program.h"

/**
 * The function that most of these tests check.
 */
#define SUBJECT "console_run()"

/**
 * What stderr gets when there is no memory left.
 */
#define NO_MEMORY "Error: there is no memory left.\n"

/**
 * More requests than any job here makes, for the one whose number isn't known.
 */
#define MOST_ROUNDS 500

/**
 * The room for the name of a check.
 */
#define MAX_NAME_LENGTH (ALLOCATOR_COUNTER_TEXT_SIZE + 80)

/**
 * The rows of the table that is printed: with its cells it has more elements than a new
 * list has room for.
 */
#define TABLE_ROW_COUNT 9

/**
 * What the table prints.
 */
#define TABLE_TEXT "A  B\n-  -\n1\n1\n1\n1\n1\n1\n1\n1\n1\n"

/**
 * 0.5 with so many zeros behind it that libstr has to ask for memory, to change the point into a
 * comma.
 */
#define TEN_ZEROS "0000000000"
#define FIFTY_ZEROS TEN_ZEROS TEN_ZEROS TEN_ZEROS TEN_ZEROS TEN_ZEROS
#define LONG_HALF "0.5" FIFTY_ZEROS FIFTY_ZEROS FIFTY_ZEROS

/**
 * An option with a long default.
 */
static const struct console_option default_option = {
  .name = "default",
  .value_name = "x",
  .description = "a number",
  .default_value = LONG_HALF,
};

/**
 * An option that gets a long value.
 */
static const struct console_option given_option = {
  .name = "given",
  .value_name = "x",
  .description = "a number",
};

/**
 * One job that asks for memory.
 */
struct allocating_job {

  /**
   * The function that asks.
   *
   * @var const char *subject.
   */
  const char *subject;

  /**
   * What the job is.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and frees everything. ALLOCATOR_JOB_FAILED says that memory was missing,
   * and that the library reported it as its header says. It takes no context.
   *
   * @var allocator_job_function run.
   */
  allocator_job_function run;

  /**
   * How often the job asks for memory. 0 when libstr asks for it too, because its next version
   * can ask more or less often. Then each request fails all the same.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * The language that the program has during the job, as setlocale() takes it.
   *
   * @var const char *language.
   */
  const char *language;

  /**
   * How that language writes 0.5.
   *
   * @var const char *half.
   */
  const char *half;
};

/**
 * Tell how a job ended by what it wrote.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param const char *results
 *   What stdout has to have when there was enough memory.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_FAILED for no result and one error that says so.
 */
static enum allocator_job_result find_job_result(const struct capture *capture, const char *results) {
  if (strcmp(capture->results, results) == 0 && capture->errors[0] == '\0') {
    return ALLOCATOR_JOB_DONE;
  }
  bool is_reported = capture->results[0] == '\0' && strcmp(capture->errors, NO_MEMORY) == 0;
  return (is_reported) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Create a console, and compare its two texts with the right ones.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result create_console(void *context) {
  (void)context;
  struct console *console = create_photos_console();
  if (console == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  bool is_right = strcmp(console->name, "photos") == 0 && strcmp(console->version, "1.2.0") == 0;
  console_destroy(&console);
  return (is_right) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Run a command line, and free its console.
 *
 * @param struct console *console
 *   The console.
 * @param const char *const *arguments
 *   What the user types, with a NULL at the end.
 * @param const size_t *run_count
 *   How often the command has run, which the run changes.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result run_job(struct console *console, const char *const *arguments, const size_t *run_count) {
  struct capture capture;
  start_capture(&capture, SUBJECT, console);
  int exit_code = run_captured(&capture, arguments);
  enum allocator_job_result result = find_job_result(&capture, "");
  end_capture(&capture);

  // The command ran when there was enough memory, and only then.
  bool is_done = result == ALLOCATOR_JOB_DONE && exit_code == CONSOLE_SUCCESS && *run_count == 1;
  bool is_failed = result == ALLOCATOR_JOB_FAILED && exit_code == CONSOLE_FAILURE && *run_count == 0;
  return (is_done || is_failed) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Describe the sample program, and run one of its commands with a decimal number. A
 * description that lacks memory keeps that as its mistake, and the run reports it.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result describe_and_run(void *context) {
  (void)context;
  const char *const arguments[] = {"list", "here", "--scale", "0.5", NULL};
  struct sample_record record;
  struct console *console = create_sample_program(&record);
  if (console == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  return run_job(console, arguments, &record.run_count);
}

/**
 * Count a run that gets 0.5 from both options.
 *
 * @param struct console *console
 *   Not used.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   The count, a size_t.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code count_halves(struct console *console, const struct console_input *input, void *context) {
  size_t *run_count = context;
  (void)console;
  double default_number = console_input_decimal(input, &default_option);
  double given_number = console_input_decimal(input, &given_option);
  double distance = fabs(default_number - 0.5) + fabs(given_number - 0.5);
  *run_count += (distance > 0) ? 0 : 1;
  return CONSOLE_SUCCESS;
}

/**
 * Describe a command whose option has a long number as its default, and run it with another long
 * number.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result read_long_numbers(void *context) {
  (void)context;
  const char *const arguments[] = {"scale", "--given", LONG_HALF, NULL};
  size_t run_count = 0;
  struct console *console = create_photos_console();
  if (console == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  struct console_command *scale = console_add_command(console, "scale", "reads two numbers", count_halves, &run_count);
  console_add_decimal_option(scale, &default_option, 0, 1);
  console_add_decimal_option(scale, &given_option, 0, 1);
  return run_job(console, arguments, &run_count);
}

/**
 * Print a table of two columns, whose second one is empty.
 *
 * @param struct console *console
 *   The console.
 */
static void print_rows(struct console *console) {
  const char *const header[] = {"A", "B", NULL};
  struct console_table *table = console_table_create(console, header);
  for (size_t i = 0; i < TABLE_ROW_COUNT; i++) {
    console_table_add(table, "1");
    console_table_add_text(table, "%s", "");
  }
  console_table_print(table);
  console_table_destroy(&table);
}

/**
 * Create, fill, print and free a table. It prints the whole table, or nothing of it and
 * one error.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result print_table(void *context) {
  (void)context;
  struct console *console = create_photos_console();
  if (console == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  struct capture capture;
  start_capture(&capture, "console_table_print()", console);
  print_rows(console);
  bool is_read = read_capture(&capture);
  enum allocator_job_result result = find_job_result(&capture, TABLE_TEXT);
  end_capture(&capture);
  return is_read ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Do one job with too little memory in every way.
 *
 * @param void *context
 *   The job, a struct allocating_job.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_job(void *context) {
  const struct allocating_job *job = context;
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .request_count = job->call_count, .most_rounds = MOST_ROUNDS};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
  char name[MAX_NAME_LENGTH];
  (void)snprintf(name, sizeof(name), "%s: %s", job->name, result.text); // The room is enough for both.
  return unit_test_report(job->subject, name, result.is_right);
}

/**
 * Check that a console works again after a run that had no memory.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_run_after_failure(void) {
  const char *const arguments[] = {"list", "here", NULL};
  struct allocator_counter *counter = allocator_counter_of_program();
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  allocator_counter_fail_from(counter, 1);
  int failed_code = run_captured(&capture, arguments);
  allocator_counter_fail_none(counter);
  int exit_code = run_captured(&capture, arguments);
  end_capture(&capture);
  bool is_right = failed_code == CONSOLE_FAILURE && exit_code == CONSOLE_SUCCESS && record.run_count == 1;
  return unit_test_report(SUBJECT, "a run after one without memory", is_right);
}

/**
 * Check that the help and the refusal of a command need no memory.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_help_without_memory(void) {
  const char *const help_arguments[] = {"--help", NULL};
  const char *const command_arguments[] = {"resize", "--width", "x", "--help", NULL};
  const char *const wrong_arguments[] = {"rezise", NULL};
  const struct expected_run refusal = {.exit_code = CONSOLE_INVALID, .error = "unknown command 'rezise'. Did you mean 'resize'?", .usage = SAMPLE_USAGE};
  struct allocator_counter *counter = allocator_counter_of_program();
  struct sample_record record;
  struct capture capture;
  struct console *console = create_sample_program(&record);
  start_capture(&capture, SUBJECT, console);
  allocator_counter_fail_from(counter, 1);
  int help_code = run_captured(&capture, help_arguments);
  int command_code = run_captured(&capture, command_arguments);
  bool is_refused = run_and_compare(&capture, wrong_arguments, &refusal);
  allocator_counter_fail_none(counter);
  end_capture(&capture);
  bool is_helped = help_code == CONSOLE_SUCCESS && command_code == CONSOLE_SUCCESS;
  return unit_test_report(SUBJECT, "the help and an unknown command need no memory", is_helped && is_refused);
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  // A console takes three blocks: itself, and a copy of each of its texts. The program has
  // 83 with its commands and options, and its run takes three more. In Spanish, libstr copies
  // a long decimal number to change its point into a comma: here the default of an option, and
  // the value in the command line. The table takes itself, the widths, a copy of each of its
  // 20 cells, and its list twice, because a new list has room for 16.
  struct allocating_job jobs[] = {
    {"console_create()", "a console", create_console, 3, "C", "0.5"},
    {SUBJECT, "a program is described and run", describe_and_run, 86, "C", "0.5"},
    {SUBJECT, "a program is described and run in Spanish", describe_and_run, 0, "es_ES.utf8", "0,5"},
    {SUBJECT, "two long numbers are read in Spanish", read_long_numbers, 0, "es_ES.utf8", "0,5"},
    {"console_table_print()", "a table is made and printed", print_table, 27, "C", "0.5"},
  };
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += unit_test_in_language(jobs[i].language, jobs[i].half, check_job, &jobs[i]);
  }
  failures += check_run_after_failure();
  failures += check_help_without_memory();
  return failures;
}
