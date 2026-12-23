#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/console.h"
#include "../src/structs.h"
#include "console_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_create()"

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
    return unit_test_report(SUBJECT, 0, "a console is created");
  }
  int failures = unit_test_report(SUBJECT, 1, "a console is created");
  // What the program does with its texts afterwards doesn't reach the console.
  name[0] = 'X';
  version[0] = 'X';
  int is_name_kept = (strcmp(console->name, "photos") == 0);
  failures += unit_test_report(SUBJECT, is_name_kept, "the name is a copy");
  int is_version_kept = (strcmp(console->version, "1.2.0") == 0);
  failures += unit_test_report(SUBJECT, is_version_kept, "the version is a copy");
  int are_streams_right = (console->output == stdout) && (console->error_output == stderr);
  failures += unit_test_report(SUBJECT, are_streams_right, "it writes to stdout and stderr");
  int is_screen_right = (console->screen.stream.stream == stderr) && (console->screen.is_on == 0);
  failures += unit_test_report(SUBJECT, is_screen_right, "it shows messages on stderr, and only during a run");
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
    failures += unit_test_report(SUBJECT, (console == NULL), refusal_cases[i].description);
    console_destroy(console);
  }
  return failures;
}

/** {@inheritdoc} */
int run_console_unit_tests(void) {
  int failures = check_copies();
  failures += check_refusals();
  // This returns only when NULL is taken for nothing to free.
  console_destroy(NULL);
  failures += unit_test_report(SUBJECT, 1, "destroying NULL does nothing");
  if (failures > 0) {
    printf("%d checks of console_create() failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
