/**
 * @file print_unit_tests.c
 * @brief Test the results that a command prints.
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/output.h"
#include "capture.h"
#include "print_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_print()"

/**
 * The length of the longest result here.
 */
#define LONG_LENGTH 100000

/**
 * A text that a command prints, and what comes out.
 */
struct print_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What the command says that snprintf() gave.
   *
   * @var int length.
   */
  int length;

  /**
   * What stdout gets.
   *
   * @var const char *results.
   */
  const char *results;

  /**
   * What stderr gets when the command "print" does it. When it is empty, the run
   * ends in CONSOLE_SUCCESS; otherwise in CONSOLE_FAILURE.
   *
   * @var const char *errors.
   */
  const char *errors;
};

/**
 * What the command "print" does.
 */
struct print_order {

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What it says that snprintf() gave.
   *
   * @var int length.
   */
  int length;

  /**
   * 1 when it prints a good line before the text and one after it; otherwise 0.
   *
   * @var int has_neighbors.
   */
  int has_neighbors;

  /**
   * What it returns.
   *
   * @var int exit_code.
   */
  int exit_code;
};

/**
 * The texts.
 */
static const struct print_case print_cases[] = {
  {"a line", "3 photos.", 9, "3 photos.\n", ""},
  {"a text that wasn't built with snprintf()", "3 photos.", 0, "3 photos.\n", ""},
  {"a text that is longer than the program says", "3 photos.", 8, "3 photos.\n", ""},
  {"an empty line", "", 0, "\n", ""},
  {"a % means nothing", "100 % %s %n %% %d", 17, "100 % %s %n %% %d\n", ""},
  {"every byte is printed as it is", "a\tb\nc\x1B[m caf\xC3\xA9 \xFF", 15, "a\tb\nc\x1B[m caf\xC3\xA9 \xFF\n", ""},
  {"one byte is missing", "3 photos.", 10, "", "Error: the command 'print': it printed a result that was cut off.\n"},
  {"nothing is left of the text", "", 1, "", "Error: the command 'print': it printed a result that was cut off.\n"},
  {"snprintf() failed", "3 photos.", -1, "", "Error: the command 'print': it printed a result that couldn't be written as a text.\n"},
  {"the smallest number", "", INT_MIN, "", "Error: the command 'print': it printed a result that couldn't be written as a text.\n"},
  {"the text is NULL", NULL, 0, "", "Error: the command 'print': it printed a result that is NULL.\n"},
  {"the text is NULL, with a length", NULL, 5, "", "Error: the command 'print': it printed a result that is NULL.\n"},
};

/**
 * Print the text of an order, as the command "print".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A struct print_order.
 *
 * @return int
 *   What the order says.
 */
static int run_print(struct console *console, const struct console_input *input, void *context) {
  const struct print_order *order = context;
  (void)input;
  if (order->has_neighbors != 0) {
    console_print(console, "first", 5);
  }
  console_print(console, order->text, order->length);
  if (order->has_neighbors != 0) {
    console_print(console, "last", 4);
  }
  return order->exit_code;
}

/**
 * Create a program with the command "print".
 *
 * @param struct print_order *order
 *   What the command does.
 *
 * @return struct console*
 *   The program, which console_destroy() frees.
 */
static struct console *create_program(struct print_order *order) {
  struct console *console = console_create("photos", "1.2.0");
  // The run reports a command that can't be added.
  (void)console_add_command(console, "print", "prints a line", run_print, order);
  return console;
}

/**
 * Print each text of the table, alone and between two good lines.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_texts(void) {
  const char *const arguments[] = {"print", NULL};
  int failures = 0;
  struct print_order order = {.exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&order);
  for (size_t i = 0; i < sizeof(print_cases) / sizeof(print_cases[0]); i++) {
    const struct print_case *line = &print_cases[i];
    int expected_exit_code = (line->errors[0] == '\0') ? CONSOLE_SUCCESS : CONSOLE_FAILURE;
    order.text = line->text;
    order.length = line->length;
    order.has_neighbors = 0;
    int exit_code = run_captured(&capture, console, arguments);
    int is_right = has_written(&capture, line->results, line->errors);
    failures += unit_test_report(SUBJECT, exit_code == expected_exit_code && is_right != 0, line->name);

    char results[128];
    snprintf(results, sizeof(results), "first\n%slast\n", line->results);
    order.has_neighbors = 1;
    exit_code = run_captured(&capture, console, arguments);
    is_right = has_written(&capture, results, line->errors);
    failures += unit_test_report(SUBJECT, exit_code == expected_exit_code && is_right != 0, "the same between two good lines");
  }
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Print while no command runs.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_outside_command(void) {
  const char *const arguments[] = {"print", NULL};
  struct print_order order = {.text = "3 photos.", .length = 9, .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  start_capture(&capture);
  // This returns only when NULL is taken for nothing to do.
  console_print(NULL, "3 photos.", 9);
  int failures = unit_test_report(SUBJECT, 1, "the console is NULL");

  struct console *console = create_program(&order);
  console_set_streams(console, capture.output, capture.error_output);
  console_print(console, "before", 6);
  console_print(console, NULL, 0);
  int exit_code = run_captured(&capture, console, arguments);
  int is_right = has_written(&capture, "before\n3 photos.\n", "Error: the program printed a result that is NULL.\n");
  failures += unit_test_report(SUBJECT, is_right, "before a run");
  failures += unit_test_report(SUBJECT, (exit_code == CONSOLE_SUCCESS), "a mistake before a run doesn't belong to the command");
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/**
 * Print a text that is longer than every buffer, to a file and to a full disk.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_long_text(void) {
  const char *const arguments[] = {"print", NULL};
  static char text[LONG_LENGTH + 2];
  memset(text, 'x', LONG_LENGTH);
  struct print_order order = {.text = text, .length = LONG_LENGTH, .exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  start_capture(&capture);
  struct console *console = create_program(&order);
  FILE *output = capture.output;
  FILE *long_output = unit_test_open_text("", 0);
  FILE *full_disk = unit_test_open_full_disk();
  int failures = unit_test_report(SUBJECT, long_output != NULL && full_disk != NULL, "the files for a long text");
  if (failures == 0) {
    capture.output = full_disk;
    int exit_code = run_captured(&capture, console, arguments);
    int is_right = has_only_error(&capture, "the results can't be written.");
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_right != 0, "a full disk ends a good command in 1");
    order.has_neighbors = 1;
    exit_code = run_captured(&capture, console, arguments);
    is_right = has_only_error(&capture, "the results can't be written.");
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_FAILURE && is_right != 0, "three results on a full disk give one error");
    order.has_neighbors = 0;
    order.exit_code = CONSOLE_INVALID;
    exit_code = run_captured(&capture, console, arguments);
    failures += unit_test_report(SUBJECT, (exit_code == CONSOLE_INVALID), "a full disk doesn't change a 2");

    order.exit_code = CONSOLE_SUCCESS;
    console_set_streams(console, long_output, capture.error_output);
    char program_name[] = "photos";
    char command_name[] = "print";
    char *argv[] = {program_name, command_name, NULL};
    exit_code = console_run(console, 2, argv);
    text[LONG_LENGTH] = '\n';
    is_right = unit_test_stream_holds(long_output, text, LONG_LENGTH + 1);
    failures += unit_test_report(SUBJECT, exit_code == CONSOLE_SUCCESS && is_right != 0, "a text of 100,000 bytes");
  }
  if (long_output != NULL) {
    fclose(long_output);
  }
  if (full_disk != NULL) {
    fclose(full_disk);
  }
  capture.output = output;
  console_destroy(console);
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
int run_print_unit_tests(void) {
  int failures = check_texts();
  failures += check_outside_command();
  failures += check_long_text();
  if (failures > 0) {
    printf("%d checks of console_print() failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
