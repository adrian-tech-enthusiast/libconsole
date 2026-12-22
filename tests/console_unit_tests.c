#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/console.h"
#include "../src/structs.h"
#include "console_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * The allocations of one console: the struct and its two texts.
 */
#define CREATE_ALLOCATION_COUNT 3

/**
 * Two texts that console_create() refuses.
 */
struct refusal_case {

  /**
   * What is wrong.
   *
   * @var const char *description.
   */
  const char *description;

  /**
   * The program's name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The program's version.
   *
   * @var const char *version.
   */
  const char *version;
};

/**
 * The texts that are refused.
 */
static const struct refusal_case refusal_cases[] = {
  {"the name is NULL", NULL, "1.0.0"},
  {"the name is empty", "", "1.0.0"},
  {"the version is NULL", "photos", NULL},
  {"the version is empty", "photos", ""},
  {"both are NULL", NULL, NULL},
};

/**
 * Print the result of one check.
 *
 * @param int has_passed
 *   1 when the check passed; otherwise 0.
 * @param const char *description
 *   What was checked.
 *
 * @return int
 *   0 when the check passed; otherwise 1.
 */
static int report(int has_passed, const char *description) {
  if (has_passed == 0) {
    printf("[Failed] console_create(): %s.\n", description);
    return 1;
  }
  printf("[Passed] console_create(): %s.\n", description);
  return 0;
}

/**
 * Check that the console keeps its own copy of both texts.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_copies(void) {
  char name[] = "photos";
  char version[] = "1.2.0";
  struct console *console = console_create(name, version);
  if (console == NULL) {
    return report(0, "a console is created");
  }
  int failures = report(1, "a console is created");
  // What the program does with its texts afterwards doesn't reach the console.
  name[0] = 'X';
  version[0] = 'X';
  int is_name_kept = (strcmp(console->name, "photos") == 0);
  failures += report(is_name_kept, "the name is a copy");
  int is_version_kept = (strcmp(console->version, "1.2.0") == 0);
  failures += report(is_version_kept, "the version is a copy");
  console_destroy(console);
  return failures;
}

/**
 * Check that each text of the table is refused.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refusals(void) {
  int failures = 0;
  size_t case_count = sizeof(refusal_cases) / sizeof(refusal_cases[0]);
  for (size_t i = 0; i < case_count; i++) {
    struct console *console = console_create(refusal_cases[i].name, refusal_cases[i].version);
    failures += report((console == NULL), refusal_cases[i].description);
    console_destroy(console);
  }
  return failures;
}

/**
 * Fail each allocation in turn, and check that no console comes back.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_failed_allocations(void) {
  int failures = 0;
  for (int call_number = 1; call_number <= CREATE_ALLOCATION_COUNT; call_number++) {
    malloc_wrapper_fail_call(call_number);
    struct console *console = console_create("photos", "1.2.0");
    int call_count = malloc_wrapper_call_count();
    malloc_wrapper_fail_call(0);
    int is_as_expected = (console == NULL) && (call_count >= call_number);
    failures += report(is_as_expected, "an allocation fails");
    console_destroy(console);
  }
  // One more than there are: nothing fails, so the loop above missed none.
  malloc_wrapper_fail_call(CREATE_ALLOCATION_COUNT + 1);
  struct console *console = console_create("photos", "1.2.0");
  int call_count = malloc_wrapper_call_count();
  malloc_wrapper_fail_call(0);
  int is_as_expected = (console != NULL) && (call_count == CREATE_ALLOCATION_COUNT);
  failures += report(is_as_expected, "every allocation was failed once");
  console_destroy(console);
  return failures;
}

/** {@inheritdoc} */
int run_console_unit_tests(void) {
  int failures = check_copies();
  failures += check_refusals();
  failures += check_failed_allocations();
  // This returns only when NULL is taken for nothing to free.
  console_destroy(NULL);
  failures += report(1, "destroying NULL does nothing");
  if (failures > 0) {
    printf("%d checks of console_create() failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
