/**
 * @file allocation_unit_tests.c
 * @brief Test what the library does when there is no memory.
 */

#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/console.h"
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
 * The room for the name of a check.
 */
#define MAX_NAME_LENGTH 128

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
   * How often the job asks for memory.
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
  int is_reported = capture->results[0] == '\0' && strcmp(capture->errors, NO_MEMORY) == 0;
  return (is_reported != 0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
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
  int is_right = strcmp(console->name, "photos") == 0 && strcmp(console->version, "1.2.0") == 0;
  console_destroy(console);
  return (is_right != 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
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
  struct capture capture;
  start_capture(&capture, SUBJECT, console);
  int exit_code = run_captured(&capture, arguments);
  enum allocator_job_result result = find_job_result(&capture, "");
  end_capture(&capture);
  // The command ran when there was enough memory, and only then.
  int is_done = result == ALLOCATOR_JOB_DONE && exit_code == CONSOLE_SUCCESS && record.run_count == 1;
  int is_failed = result == ALLOCATOR_JOB_FAILED && exit_code == CONSOLE_FAILURE && record.run_count == 0;
  return (is_done != 0 || is_failed != 0) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Print a table of two columns, whose second one is empty.
 *
 * @param struct console *console
 *   The console.
 */
static void print_rows(struct console *console) {
  const char *const header[] = {"A", "B"};
  struct console_table *table = console_table_create(console, header, 2);
  for (size_t i = 0; i < TABLE_ROW_COUNT; i++) {
    console_table_add(table, "1");
    console_table_add_formatted(table, "", 0);
  }
  console_table_print(table);
  console_table_destroy(table);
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
  int status = read_capture(&capture);
  enum allocator_job_result result = find_job_result(&capture, TABLE_TEXT);
  end_capture(&capture);
  return (status == 0) ? result : ALLOCATOR_JOB_WRONG;
}

/**
 * Check that a job gives its result, and count its requests for memory.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_whole_job(const struct allocating_job *job) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_call_count = allocator_counter_calls(counter);
  enum allocator_job_result result = job->run(NULL);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[MAX_NAME_LENGTH];
  (void)snprintf(name, sizeof(name), "%s: %zu requests for memory of %zu", job->name, call_count, job->call_count);
  return unit_test_report(job->subject, result == ALLOCATOR_JOB_DONE && call_count == job->call_count, name);
}

/**
 * Check that a job reports each request that fails alone.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_single_failures(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  struct allocator_counter_report report = allocator_counter_fail_each(counter, job->run, NULL, job->call_count + 1);
  char name[MAX_NAME_LENGTH];
  (void)snprintf(name, sizeof(name), "%s: each request fails alone (%zu wrong, the first is %zu)", job->name, report.wrong_count, report.first_wrong);
  return unit_test_report(job->subject, report.wrong_count == 0 && report.failed_count == job->call_count, name);
}

/**
 * Check that a job reports each request that fails together with all after it, and leaves
 * no block.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_last_failures(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t block_count = allocator_counter_blocks(counter);
  size_t wrong_count = 0;
  for (size_t request = 1; request <= job->call_count; request++) {
    allocator_counter_fail_from(counter, request);
    enum allocator_job_result result = job->run(NULL);
    allocator_counter_fail_none(counter);
    wrong_count += result != ALLOCATOR_JOB_FAILED || allocator_counter_blocks(counter) != block_count;
  }
  char name[MAX_NAME_LENGTH];
  (void)snprintf(name, sizeof(name), "%s: each request fails with all after it (%zu wrong)", job->name, wrong_count);
  return unit_test_report(job->subject, wrong_count == 0, name);
}

/**
 * Do one job in its language, with enough memory and with too little.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_job(const struct allocating_job *job) {
  if (setlocale(LC_ALL, job->language) == NULL) {
    return unit_test_report(job->subject, 0, "the language isn't on this machine");
  }
  int failures = check_whole_job(job);
  failures += check_single_failures(job);
  failures += check_last_failures(job);
  (void)setlocale(LC_ALL, "C"); // Every machine has this one.
  return failures;
}

/**
 * Check that a console works again after a run that had no memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_run_after_failure(void) {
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
  int is_right = failed_code == CONSOLE_FAILURE && exit_code == CONSOLE_SUCCESS && record.run_count == 1;
  return unit_test_report(SUBJECT, is_right, "a run after one without memory");
}

/**
 * Check that the help and the refusal of a command need no memory.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_help_without_memory(void) {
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
  int is_refused = run_and_compare(&capture, wrong_arguments, &refusal);
  allocator_counter_fail_none(counter);
  end_capture(&capture);
  int is_helped = help_code == CONSOLE_SUCCESS && command_code == CONSOLE_SUCCESS;
  return unit_test_report(SUBJECT, is_helped != 0 && is_refused != 0, "the help and an unknown command need no memory");
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  // A console takes three blocks: itself, and a copy of each of its texts. The program has
  // 83 with its commands and options, and its run takes three more. In Spanish, each
  // decimal number is copied to change its point into a comma: here the default of an
  // option, and the value in the command line. The table takes itself, the widths, a copy
  // of each of its 20 cells, and its list twice, because a new list has room for 16.
  static const struct allocating_job jobs[] = {
    {"console_create()", "a console", create_console, 3, "C"},
    {SUBJECT, "a program is described and run", describe_and_run, 86, "C"},
    {SUBJECT, "a program is described and run in Spanish", describe_and_run, 88, "es_ES.utf8"},
    {"console_table_print()", "a table is made and printed", print_table, 27, "C"}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += check_job(&jobs[i]);
  }
  failures += check_run_after_failure();
  failures += check_help_without_memory();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
