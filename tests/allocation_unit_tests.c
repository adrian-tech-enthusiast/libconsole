#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/console.h"
#include "../src/structs.h"
#include "allocation_unit_tests.h"
#include "report.h"

/**
 * The room for what is said about one job.
 */
#define MAX_NAME_LENGTH 128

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
  return ((is_name_right != 0) && (is_version_right != 0)) ? JOB_DONE : JOB_WRONG;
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
  int is_as_expected = (result == JOB_DONE) && (call_count == job->call_count);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    enum job_result result_of_one = job->run();
    allocator_counter_fail_from(counter, i);
    enum job_result result_of_all = job->run();
    allocator_counter_fail_none(counter);
    size_t block_count = allocator_counter_blocks(counter);
    if ((result_of_one != JOB_REFUSED) || (result_of_all != JOB_REFUSED) || (block_count != 0)) {
      printf("  Allocation %zu fails: results %d and %d, and %zu blocks are left.\n", i, (int)result_of_one, (int)result_of_all, block_count);
      is_as_expected = 0;
    }
  }
  char name[MAX_NAME_LENGTH];
  snprintf(name, sizeof(name), "%s, %zu allocations of %zu, and each one failed in turn", job->name, call_count, job->call_count);
  return report_check(job->subject, is_as_expected, name);
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  // A console takes three blocks: itself, and a copy of each of its texts.
  const struct allocating_job jobs[] = {
    {"console_create()", "a console", create_console, 3}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += check_job(&jobs[i], counter);
  }
  if (failures > 0) {
    printf("%d checks without memory failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
