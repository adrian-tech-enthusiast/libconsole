/**
 * @file failed_write_unit_tests.c
 * @brief Test what a run still writes after a write that failed: nothing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/output.h"
#include "capture.h"
#include "failed_write_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_run()"

/**
 * The memory of a disk that fills up, and how much of it the disk takes.
 */
#define DISK_BUFFER_SIZE 1024
#define DISK_ROOM 8

/**
 * A result that is longer than this room.
 */
#define LONG_RESULT "100 photos"

/**
 * What every run here has to report, once.
 */
#define DISK_ERROR "Error: the results can't be written.\n"

/**
 * A command line whose result the disk doesn't take.
 */
struct late_case {

  /**
   * What it prints, or what the check shows.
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
};

/**
 * Print a result, as the command "print".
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
static int run_print(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print(console, LONG_RESULT, 0);
  return CONSOLE_SUCCESS;
}

/**
 * Print a table, as the command "table".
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
static int run_table(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  const char *const header[] = {"Photo"};
  struct console_table *table = console_table_create(console, header, 1);
  console_table_add(table, "sea.jpeg", 0);
  console_table_print(table);
  console_table_destroy(table);
  return CONSOLE_SUCCESS;
}

/**
 * Create the program with both commands.
 *
 * @return struct console*
 *   The program, which console_destroy() frees.
 */
static struct console *create_program(void) {
  struct console *console = console_create("photos", "1.2.0");
  // The run reports a command that can't be added.
  (void)console_add_command(console, "print", "prints a line", run_print, NULL);
  (void)console_add_command(console, "table", "prints a table", run_table, NULL);
  return console;
}

/**
 * Run a command line whose results go to a disk of the test's own.
 *
 * @param struct capture *capture
 *   The capture, which gets the errors only.
 * @param FILE *disk
 *   The disk.
 * @param const char *const *arguments
 *   What the user types, with a NULL at the end.
 *
 * @return int
 *   1 when the run ends in CONSOLE_FAILURE, and reports the disk once; otherwise 0.
 */
static int is_disk_reported(struct capture *capture, FILE *disk, const char *const *arguments) {
  struct console *console = create_program();
  FILE *output = capture->output;
  capture->output = disk;
  int exit_code = run_captured(capture, console, arguments);
  capture->output = output;
  console_destroy(console);
  int is_reported = has_written(capture, "", DISK_ERROR);
  return exit_code == CONSOLE_FAILURE && is_reported != 0;
}

/**
 * Check that a run on a disk which is full already writes nothing at all. After the
 * failure, the disk's memory takes bytes again, so everything that is written shows there.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_late_results(void) {
  static const struct late_case cases[] = {
    {"a line", {"print", NULL}},
    {"a table", {"table", NULL}},
    {"the help of the program", {"--help", NULL}},
    {"the help of a command", {"table", "--help", NULL}},
    {"the version", {"--version", NULL}}
  };
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char buffer[DISK_BUFFER_SIZE] = "";
    char earlier_buffer[DISK_BUFFER_SIZE];
    FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), DISK_ROOM);
    if (disk == NULL) {
      failures += unit_test_report(SUBJECT, 0, "a disk that fills up");
      break;
    }
    (void)fputs(LONG_RESULT, disk); // It fails, which is the start of the test.
    memcpy(earlier_buffer, buffer, sizeof(buffer));
    int is_right = is_disk_reported(&capture, disk, cases[i].arguments);
    int is_untouched = (memcmp(earlier_buffer, buffer, sizeof(buffer)) == 0);
    fclose(disk);
    char name[96];
    (void)snprintf(name, sizeof(name), "%s isn't written after a write that failed", cases[i].name);
    failures += unit_test_report(SUBJECT, is_right != 0 && is_untouched != 0, name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Check that nothing follows a result that the disk took only a part of. It would be the
 * first byte in the disk's memory, which is empty after a failure.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_half_results(void) {
  static const struct late_case cases[] = {
    {"nothing follows half a line", {"print", NULL}},
    {"nothing follows half a table", {"table", NULL}}
  };
  int failures = 0;
  struct capture capture;
  start_capture(&capture);
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    char buffer[DISK_BUFFER_SIZE] = "";
    FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), DISK_ROOM);
    if (disk == NULL) {
      failures += unit_test_report(SUBJECT, 0, "a disk that fills up");
      break;
    }
    char first_byte = buffer[0];
    int is_right = is_disk_reported(&capture, disk, cases[i].arguments);
    int is_untouched = (buffer[0] == first_byte);
    fclose(disk);
    failures += unit_test_report(SUBJECT, is_right != 0 && is_untouched != 0, cases[i].name);
  }
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_failed_write_unit_tests(void) {
  int failures = check_late_results();
  failures += check_half_results();
  if (failures > 0) {
    printf("%d checks of a failed write failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
