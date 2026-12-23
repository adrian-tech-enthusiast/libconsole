#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/text.h"
#include "capture.h"
#include "random_unit_tests.h"
#include "report.h"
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
    console_append_text(text, MAX_RANDOM_LENGTH, pieces[index]);
  }
}

/**
 * Tell whether a run went the way it must: the command ran once, without an
 * error, or it didn't run, and one line says why.
 *
 * @param const struct capture *capture
 *   What it wrote.
 * @param int exit_code
 *   What console_run() returned.
 * @param int run_count
 *   How many times a command ran.
 *
 * @return int
 *   1 when it did; otherwise 0.
 */
static int is_run_right(const struct capture *capture, int exit_code, int run_count) {
  if (capture->results[0] != '\0') {
    return 0;
  }
  if (exit_code == CONSOLE_SUCCESS) {
    return (run_count == 1) && (capture->errors[0] == '\0');
  }
  size_t length = strlen(capture->errors);
  size_t line_length = strcspn(capture->errors, "\n");
  int is_one_line = (length > 0) && (line_length == (length - 1));
  int has_start = (strncmp(capture->errors, "Error: ", 7) == 0);
  int has_control = (strchr(capture->errors, '\x1B') != NULL);
  int is_text_right = (is_one_line != 0) && (has_start != 0) && (has_control == 0);
  return (exit_code == CONSOLE_INVALID) && (run_count == 0) && (is_text_right != 0);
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
  int success_count = 0;
  struct capture capture;
  struct sample_record record;
  start_capture(&capture);
  struct console *console = create_sample_program(&record);
  for (int i = 0; i < LINE_COUNT; i++) {
    char texts[MAX_RANDOM_COUNT][MAX_RANDOM_LENGTH];
    const char *arguments[MAX_RANDOM_COUNT + 2] = {(next_random(&state, 2) == 0) ? "resize" : "list"};
    uint32_t count = next_random(&state, MAX_RANDOM_COUNT + 1);
    for (uint32_t j = 0; j < count; j++) {
      make_argument(&state, texts[j]);
      arguments[j + 1] = texts[j];
    }
    record.run_count = 0;
    int exit_code = run_captured(&capture, console, arguments);
    success_count += (exit_code == CONSOLE_SUCCESS);
    if (is_run_right(&capture, exit_code, record.run_count) == 0) {
      wrong_count++;
      printf("Command line %d ended in %d and wrote \"%s\".\n", i, exit_code, capture.errors);
    }
  }
  console_destroy(console);
  end_capture(&capture);
  int failures = report_check("console_run()", (wrong_count == 0) && (record.has_wrong_value == 0), "100,000 random command lines");
  // Lines that are all refused would show nothing about the values.
  failures += report_check("console_run()", (success_count > (LINE_COUNT / 100)), "enough of them run a command");
  printf("%d of the random command lines ran a command.\n", success_count);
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
