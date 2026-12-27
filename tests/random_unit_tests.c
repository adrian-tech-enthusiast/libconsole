/**
 * @file random_unit_tests.c
 * @brief Run many random command lines.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "capture.h"
#include "random_unit_tests.h"
#include "sample_program.h"

/**
 * The command lines to run.
 */
#define LINE_COUNT 100000

/**
 * The most arguments of a random line after the command.
 */
#define MAX_RANDOM_COUNT 12

/**
 * The room for one random argument.
 */
#define MAX_RANDOM_LENGTH 32

/**
 * The start of the random numbers. With the same one, every run of the tests
 * makes the same command lines.
 */
#define SEED 20261222U

/**
 * What the arguments are made of.
 */
static const char *const pieces[] = {
  "resize", "list", "--", "-", "--width", "--quality", "--format", "--tag", "--tag-size", "--force",
  "--depth", "--skip", "--shift", "--scale", "--kind", "=", "1", "0", "5", "9",
  "20000", "0.5", "-0.5", "1e3", "jpeg", "png", "webp", "gif", "name", "size",
  "a.jpg", "sea photos", "", "\n", "\x1B", "\xC3\xA9", "%s", "%n", "--widt", "--photo",
  "help", "--help", "--help=", "--version", "--hlep", "lsit",
  "--quiet", "--verbose", "--quiet=", "--verbose=1", "--quite",
};

/**
 * Give the next random number, by the method of xorshift.
 *
 * @param uint32_t *state
 *   The last number, never 0.
 * @param uint32_t limit
 *   The number of different results, at least 1.
 *
 * @return uint32_t
 *   A number below the limit.
 */
static uint32_t next_random(uint32_t *state, uint32_t limit) {
  *state ^= *state << 13;
  *state ^= *state >> 17;
  *state ^= *state << 5;
  return *state % limit;
}

/**
 * Make one random argument. Most are a whole piece, and some are two or three.
 *
 * @param uint32_t *state
 *   The random numbers.
 * @param char *text
 *   Receives the argument; MAX_RANDOM_LENGTH bytes fit.
 */
static void make_argument(uint32_t *state, char *text) {
  uint32_t piece_count = (uint32_t)(sizeof(pieces) / sizeof(pieces[0]));
  uint32_t part_count = 1;
  uint32_t choice = next_random(state, 8);
  if (choice < 2) {
    part_count = 2 + choice;
  }
  text[0] = '\0';
  for (uint32_t i = 0; i < part_count; i++) {
    uint32_t index = next_random(state, piece_count);
    append_text(text, MAX_RANDOM_LENGTH, pieces[index]);
  }
}

/**
 * Tell whether a run printed only the help or the version, or a command ran and
 * nothing was printed.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param int run_count
 *   How many times a command ran.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_success_right(const struct capture *capture, int run_count) {
  if (capture->errors[0] != '\0') {
    return 0;
  }
  if (run_count == 0) {
    int is_help = (strncmp(capture->results, "Usage: photos ", 14) == 0);
    int is_version = (strcmp(capture->results, "photos 1.2.0\n") == 0);
    return is_help != 0 || is_version != 0;
  }
  return run_count == 1 && capture->results[0] == '\0';
}

/**
 * Tell whether a run printed nothing but two lines: why the command line is
 * refused, and how to use the command.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param const char *first_argument
 *   The first argument of the command line.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_refusal_right(const struct capture *capture, const char *first_argument) {
  char expected_end[128];
  const char *usage = find_sample_usage(first_argument);
  snprintf(expected_end, sizeof(expected_end), "\nUsage: %s\n", usage);
  size_t line_length = strcspn(capture->errors, "\n");
  if (strcmp(capture->errors + line_length, expected_end) != 0 || capture->results[0] != '\0') {
    return 0;
  }
  int has_start = (strncmp(capture->errors, "Error: ", 7) == 0);
  int has_control = (strchr(capture->errors, '\x1B') != NULL);
  return has_start != 0 && has_control == 0;
}

/**
 * Tell whether a run went the way it must: a command ran once, the help or the
 * version was printed, or the command line was refused and nothing ran.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param const char *first_argument
 *   The first argument of the command line.
 * @param int exit_code
 *   What console_run() returned.
 * @param int run_count
 *   How many times a command ran.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_run_right(const struct capture *capture, const char *first_argument, int exit_code, int run_count) {
  if (exit_code == CONSOLE_SUCCESS) {
    return is_success_right(capture, run_count);
  }
  if (exit_code == CONSOLE_INVALID && run_count == 0) {
    return is_refusal_right(capture, first_argument);
  }
  return 0;
}

/**
 * Run the random command lines on one console.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_random_lines(void) {
  uint32_t state = SEED;
  int wrong_count = 0;
  int run_count = 0;
  int help_count = 0;
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  for (int i = 0; i < LINE_COUNT; i++) {
    char texts[MAX_RANDOM_COUNT][MAX_RANDOM_LENGTH];
    const char *arguments[MAX_RANDOM_COUNT + 2] = {(next_random(&state, 2) == 0) ? "resize" : "list"};
    char first_text[MAX_RANDOM_LENGTH];
    if (next_random(&state, 8) == 0) {
      make_argument(&state, first_text);
      arguments[0] = first_text;
    }
    uint32_t count = next_random(&state, MAX_RANDOM_COUNT + 1);
    for (uint32_t j = 0; j < count; j++) {
      make_argument(&state, texts[j]);
      arguments[j + 1] = texts[j];
    }
    record.run_count = 0;
    int exit_code = run_captured(&capture, console, arguments);
    run_count += record.run_count;
    help_count += (exit_code == CONSOLE_SUCCESS && record.run_count == 0) ? 1 : 0;
    if (!is_run_right(&capture, arguments[0], exit_code, record.run_count)) {
      wrong_count++;
      printf("Command line %d ended in %d and wrote \"%s\".\n", i, exit_code, capture.errors);
    }
  }
  console_destroy(console);
  end_capture(&capture);
  int failures = unit_test_report("console_run()", wrong_count == 0 && record.has_wrong_value == 0, "100,000 random command lines");
  // Lines that are all refused would show nothing about the values.
  failures += unit_test_report("console_run()", (run_count > (LINE_COUNT / 100)), "enough of them run a command");
  failures += unit_test_report("console_run()", (help_count > (LINE_COUNT / 100)), "enough of them ask for help");
  printf("%d of the random command lines ran a command, and %d asked for help.\n", run_count, help_count);
  return failures;
}

/** {@inheritdoc} */
int run_random_unit_tests(void) {
  int failures = check_random_lines();
  if (failures > 0) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
