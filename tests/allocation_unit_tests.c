/**
 * @file allocation_unit_tests.c
 * @brief Test what the library does when there is no memory.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/console.h"
#include "../src/output.h"
#include "../src/structs.h"
#include "allocation_unit_tests.h"
#include "capture.h"
#include "sample_program.h"

/**
 * The room for what is said about one job.
 */
#define MAX_NAME_LENGTH 128

/**
 * The rows of the table that is printed.
 */
#define TABLE_ROW_COUNT 9

/**
 * How a job can end.
 */
enum job_result {
  JOB_DONE,
  JOB_REFUSED,
  JOB_WRONG
};

/**
 * One job that allocates.
 */
struct allocating_job {

  /**
   * The function that allocates.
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
   * Does the job, and frees everything. JOB_REFUSED says that memory was missing
   * and that the library reported it as its header says.
   *
   * @var enum job_result (*run)(void).
   */
  enum job_result (*run)(void);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Create a console, and compare its two texts with the right ones.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result create_console(void) {
  struct console *console = console_create("photos", "1.2.0");
  if (console == NULL) {
    return JOB_REFUSED;
  }
  int is_name_right = (strcmp(console->name, "photos") == 0);
  int is_version_right = (strcmp(console->version, "1.2.0") == 0);
  console_destroy(console);
  return (is_name_right != 0 && is_version_right != 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Describe the sample program, and run one of its commands. A description that
 * lacks memory keeps that as its mistake, and the run reports it.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result describe_and_run(void) {
  const char *const arguments[] = {"list", "here", "--depth", "2", NULL};
  struct sample_record record;
  struct console *console = create_sample_program(&record);
  if (console == NULL) {
    return JOB_REFUSED;
  }
  struct capture capture;
  start_capture(&capture);
  int exit_code = run_captured(&capture, console, arguments);
  enum job_result result = JOB_WRONG;
  if (exit_code == CONSOLE_SUCCESS && record.run_count == 1) {
    result = JOB_DONE;
  } else if (exit_code == CONSOLE_FAILURE && record.run_count == 0) {
    int is_error_right = has_only_error(&capture, "there is no memory left.");
    result = (is_error_right != 0) ? JOB_REFUSED : JOB_WRONG;
  } else {
    // Any other end is wrong.
  }
  console_destroy(console);
  end_capture(&capture);
  return result;
}

/**
 * Create, fill, print and free a table of two columns, with more cells than a new
 * list has room for.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result print_table(void) {
  const char *const header[] = {"A", "B"};
  char expected[MAX_CAPTURE_LENGTH] = "A  B\n-  -\n";
  struct console *console = console_create("photos", "1.2.0");
  if (console == NULL) {
    return JOB_REFUSED;
  }
  struct capture capture;
  start_capture(&capture);
  console_set_streams(console, capture.output, capture.error_output);
  struct console_table *table = console_table_create(console, header, 2);
  for (size_t i = 0; i < TABLE_ROW_COUNT; i++) {
    console_table_add(table, "1", 1);
    console_table_add(table, "", 0);
    append_text(expected, sizeof(expected), "1\n");
  }
  console_table_print(table);
  console_table_destroy(table);
  // It printed the whole table, or nothing of it and one error.
  size_t length = strlen(expected);
  int is_printed = unit_test_stream_holds(capture.output, expected, length);
  int is_silent = unit_test_stream_holds(capture.error_output, "", 0);
  int is_empty = unit_test_stream_holds(capture.output, "", 0);
  int is_reported = unit_test_stream_holds(capture.error_output, "Error: there is no memory left.\n", 32);
  console_destroy(console);
  end_capture(&capture);
  if (is_printed != 0 && is_silent != 0) {
    return JOB_DONE;
  }
  return (is_empty != 0 && is_reported != 0) ? JOB_REFUSED : JOB_WRONG;
}

/**
 * Check that a console works again after a run that had no memory.
 *
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_run_after_failure(struct allocator_counter *counter) {
  const char *const arguments[] = {"list", "here", NULL};
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  allocator_counter_fail_from(counter, 1);
  int failed_code = run_captured(&capture, console, arguments);
  allocator_counter_fail_none(counter);
  int exit_code = run_captured(&capture, console, arguments);
  console_destroy(console);
  end_capture(&capture);
  int is_right = failed_code == CONSOLE_FAILURE && exit_code == CONSOLE_SUCCESS && record.run_count == 1;
  return unit_test_report("console_run()", is_right, "a run after one without memory");
}

/**
 * Check that the help and the refusal of a command need no memory.
 *
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_help_without_memory(struct allocator_counter *counter) {
  const char *const help_arguments[] = {"--help", NULL};
  const char *const command_arguments[] = {"resize", "--width", "x", "--help", NULL};
  const char *const wrong_arguments[] = {"rezise", NULL};
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  allocator_counter_fail_from(counter, 1);
  int help_code = run_captured(&capture, console, help_arguments);
  int command_code = run_captured(&capture, console, command_arguments);
  int wrong_code = run_captured(&capture, console, wrong_arguments);
  allocator_counter_fail_none(counter);
  int is_refused = has_error_and_usage(&capture, "unknown command 'rezise'. Did you mean 'resize'?", SAMPLE_USAGE);
  console_destroy(console);
  end_capture(&capture);
  int is_right = help_code == CONSOLE_SUCCESS && command_code == CONSOLE_SUCCESS && wrong_code == CONSOLE_INVALID;
  return unit_test_report("console_run()", is_right != 0 && is_refused != 0, "the help and an unknown command need no memory");
}

/**
 * Do one job with enough memory, and then with each of its allocations failing.
 *
 * @param const struct allocating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter that is set as the allocator. It has no block now.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_job(const struct allocating_job *job, struct allocator_counter *counter) {
  size_t earlier_call_count = allocator_counter_calls(counter);
  enum job_result result = job->run();
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  int is_as_expected = result == JOB_DONE && call_count == job->call_count;
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    enum job_result result_of_one = job->run();
    allocator_counter_fail_from(counter, i);
    enum job_result result_of_all = job->run();
    allocator_counter_fail_none(counter);
    size_t block_count = allocator_counter_blocks(counter);
    if (result_of_one != JOB_REFUSED || result_of_all != JOB_REFUSED || block_count != 0) {
      printf("  Allocation %zu fails: results %d and %d, and %zu blocks are left.\n", i, (int)result_of_one, (int)result_of_all, block_count);
      is_as_expected = 0;
    }
  }
  char name[MAX_NAME_LENGTH];
  snprintf(name, sizeof(name), "%s, %zu allocations of %zu, and each one failed in turn", job->name, call_count, job->call_count);
  return unit_test_report(job->subject, is_as_expected, name);
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  // A console takes three blocks: itself, and a copy of each of its texts. The
  // program has 81 with its commands and options, and its run takes three more. The
  // table takes itself, the widths, a copy of each of its 20 cells, and its list
  // twice, because a new list has room for 16.
  const struct allocating_job jobs[] = {
    {"console_create()", "a console", create_console, 3},
    {"console_run()", "a program is described and run", describe_and_run, 84},
    {"console_table_print()", "a table is made and printed", print_table, 27}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += check_job(&jobs[i], counter);
  }
  failures += check_run_after_failure(counter);
  failures += check_help_without_memory(counter);
  if (failures > 0) {
    printf("%d checks without memory failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
