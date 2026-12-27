/**
 * @file console_unit_tests.c
 * @brief Test how a console is made and freed.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/console.h"
#include "../src/structs.h"
#include "capture.h"
#include "console_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_create()"

/**
 * A name and a version of which one is missing.
 */
struct mistake_case {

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

  /**
   * What each run then reports.
   *
   * @var const char *error.
   */
  const char *error;
};

/**
 * The texts that are missing.
 */
static const struct mistake_case mistake_cases[] = {
  {"the name is NULL", NULL, "1.0.0", "the program has no name."},
  {"the name is empty", "", "1.0.0", "the program has no name."},
  {"the version is NULL", "photos", NULL, "the program has no version."},
  {"the version is empty", "photos", "", "the program has no version."},
  {"both are missing", NULL, NULL, "the program has no name."},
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
  int are_streams_right = console->output == stdout && console->error_output == stderr;
  failures += unit_test_report(SUBJECT, are_streams_right, "it writes to stdout and stderr");
  int is_screen_right = console->screen.stream.stream == stderr && console->screen.is_on == 0;
  failures += unit_test_report(SUBJECT, is_screen_right, "it shows messages on stderr, and only during a run");
  console_destroy(console);
  return failures;
}

/**
 * Check that a text that is missing is a mistake, which every run reports: also after more
 * was described, for the help and for the version.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_mistakes(void) {
  const char *const lines[][2] = {{"show", NULL}, {"--help", NULL}, {"--version", NULL}, {NULL}};
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(mistake_cases) / sizeof(mistake_cases[0]); i++) {
    struct console *console = console_create(mistake_cases[i].name, mistake_cases[i].version);
    int is_right = (console != NULL);
    // The run reports a command that can't be added.
    (void)console_add_command(console, "show", "does nothing", NULL, NULL);
    for (size_t j = 0; j < sizeof(lines) / sizeof(lines[0]); j++) {
      int exit_code = run_captured(&capture, console, lines[j]);
      int has_error = has_only_error(&capture, mistake_cases[i].error);
      is_right = is_right != 0 && exit_code == CONSOLE_FAILURE && has_error != 0;
    }
    failures += unit_test_report(SUBJECT, is_right, mistake_cases[i].description);
    console_destroy(console);
  }
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_console_unit_tests(void) {
  int failures = check_copies();
  failures += check_mistakes();
  // This returns only when NULL is taken for nothing to free.
  console_destroy(NULL);
  failures += unit_test_report(SUBJECT, 1, "destroying NULL does nothing");
  if (failures > 0) {
    printf("%d checks of console_create() failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
