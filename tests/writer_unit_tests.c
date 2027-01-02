/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file writer_unit_tests.c
 * @brief Test that an error leaves in one piece: count the writes to a stream without a buffer, as
 *   stderr is one.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <test.h>
#include "../include/console.h"
#include "../src/output.h"
#include "../src/writer.h"
#include "sample_program.h"
#include "writer_unit_tests.h"

/**
 * The function that runs a program.
 */
#define SUBJECT "console_run()"

/**
 * The function that sends what waits.
 */
#define SEND_SUBJECT "console_internal_writer_send()"

/**
 * The room for what a stream gets: more than any test here writes.
 */
#define MAX_RECORD_LENGTH 16384

/**
 * The most arguments of a command line here, with the program's name and the NULL at its end.
 */
#define MAX_WORD_COUNT 5

/**
 * The room for one of them.
 */
#define MAX_WORD_SIZE 32

/**
 * What a stream got.
 */
struct write_record {

  /**
   * How many writes there were.
   *
   * @var size_t write_count.
   */
  size_t write_count;

  /**
   * How many bytes came.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The bytes, with a zero byte behind them.
   *
   * @var char text[MAX_RECORD_LENGTH].
   */
  char text[MAX_RECORD_LENGTH];
};

/**
 * A length, and the pieces in which a text of it leaves.
 */
struct length_case {

  /**
   * What this shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The length.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The number of writes.
   *
   * @var size_t write_count.
   */
  size_t write_count;
};

/**
 * A command line, and the one piece that it writes to stderr.
 */
struct error_case {

  /**
   * What this shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The command line, with the program's name and a NULL at the end.
   *
   * @var const char *words[MAX_WORD_COUNT].
   */
  const char *words[MAX_WORD_COUNT];

  /**
   * What stderr gets, or its beginning.
   *
   * @var const char *beginning.
   */
  const char *beginning;
};

/**
 * A command of the program here.
 */
struct test_command {

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What it does.
   *
   * @var console_command_function run.
   */
  console_command_function run;

  /**
   * What the function gets.
   *
   * @var void *context.
   */
  void *context;
};

/**
 * The lengths around the room of a writer.
 */
static const struct length_case length_cases[] = {
  {"nothing", 0, 0},
  {"one byte", 1, 1},
  {"one byte less than the room", CONSOLE_WRITER_SIZE - 1, 1},
  {"as much as the room", CONSOLE_WRITER_SIZE, 1},
  {"one byte more than the room", CONSOLE_WRITER_SIZE + 1, 2},
  {"twice the room", 2 * CONSOLE_WRITER_SIZE, 2},
  {"one byte more than twice the room", 2 * CONSOLE_WRITER_SIZE + 1, 3},
};

/**
 * An error of each place that writes one.
 */
static const struct error_case error_cases[] = {
  {"a refused option, with the usage line", {"photos", "ask", "--widht", NULL}, "Error: unknown option '--widht'.\nUsage: photos ask [options]\n"},
  {"nothing was asked for", {"photos", NULL}, "Usage: photos <command> [options]\n\nCommands:\n"},
  {"a question that is wrong", {"photos", "ask", NULL}, "Error: the command 'ask': it asked for 'size', which isn't described.\n"},
  {"a question with a line break in the name", {"photos", "ask-line", NULL}, "Error: the command 'ask-line': it asked for 'si ze', which isn't described.\n"},
  {"a result that is NULL", {"photos", "print", NULL}, "Error: the command 'print': it printed a result that is NULL.\n"},
  {"a number that is no exit code", {"photos", "return", NULL}, "Error: the command 'return': it returned 7, which isn't a value of enum console_exit_code.\n"},
  {"the usage line of a command that refuses", {"photos", "refuse", NULL}, "Usage: photos refuse [options]\n"},
};

/**
 * An option that no command here describes.
 */
static const struct console_option size_option = {
  .name = "size",
  .description = "the size",
};

/**
 * An option whose name no command can describe.
 */
static const struct console_option line_option = {
  .name = "si\nze",
  .description = "the size",
};

/**
 * Take a write of a stream, as the kernel would.
 *
 * @param void *cookie
 *   The struct write_record of the stream.
 * @param const char *bytes
 *   The bytes.
 * @param size_t size
 *   The number of bytes.
 *
 * @return ssize_t
 *   The number of bytes that were taken: all of them, or 0 when they have no room.
 */
static ssize_t take_write(void *cookie, const char *bytes, size_t size) {
  struct write_record *record = cookie;
  if (size >= MAX_RECORD_LENGTH - record->length) {
    return 0;
  }
  memcpy(&record->text[record->length], bytes, size);
  record->length += size;
  record->text[record->length] = '\0';
  record->write_count++;
  return (ssize_t)size;
}

/**
 * Open a stream without a buffer that counts its writes.
 *
 * @param struct write_record *record
 *   Receives what the stream gets. It is emptied first.
 *
 * @return FILE*
 *   The stream, which the caller closes; NULL when there is none.
 */
static FILE* open_counted_stream(struct write_record *record) {
  record->write_count = 0;
  record->length = 0;
  record->text[0] = '\0';
  cookie_io_functions_t functions = {.write = take_write};
  FILE *stream = fopencookie(record, "w", functions);
  if (stream != NULL) {
    (void)setvbuf(stream, NULL, _IONBF, 0); // The counts of the writes show that it has none.
  }
  return stream;
}

/**
 * Check in how many pieces a text leaves.
 *
 * @param const struct length_case *line
 *   The length, and the number of pieces.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_length(const struct length_case *line) {
  static struct write_record record;
  FILE *stream = open_counted_stream(&record);
  if (stream == NULL) {
    return unit_test_report(SEND_SUBJECT, "a stream for the pieces", false);
  }
  struct console_writer writer;
  console_internal_writer_start(&writer, stream);
  console_internal_writer_add_repeated(&writer, 'x', line->length);
  console_internal_writer_send(&writer);
  size_t letter_count = strspn(record.text, "x");
  (void)fclose(stream); // Nothing waits in it.
  return unit_test_report(SEND_SUBJECT, line->name, record.write_count == line->write_count && letter_count == line->length);
}

/**
 * Check that a writer goes on after it has sent something, and sends nothing twice.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_second_piece(void) {
  static struct write_record record;
  FILE *stream = open_counted_stream(&record);
  if (stream == NULL) {
    return unit_test_report(SEND_SUBJECT, "a stream for two pieces", false);
  }
  struct console_writer writer;
  console_internal_writer_start(&writer, stream);
  console_internal_writer_add(&writer, "one ");
  console_internal_writer_send(&writer);
  console_internal_writer_add_clean(&writer, "two\nthree", 4);
  console_internal_writer_send(&writer);
  console_internal_writer_send(&writer);
  (void)fclose(stream); // Nothing waits in it.
  size_t failures = unit_test_text("what two pieces give", record.text, "one two ");
  failures += unit_test_size("the writes of two pieces", record.write_count, 2);
  return failures;
}

/**
 * Ask for an option that isn't described, as the commands "ask" and "ask-line".
 *
 * @param struct console *console
 *   Not used.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   The option.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_ask(struct console *console, const struct console_input *input, void *context) {
  const struct console_option *option = context;
  (void)console;
  bool is_given = console_input_is_given(input, option);
  return is_given ? CONSOLE_FAILURE : CONSOLE_SUCCESS;
}

/**
 * Print a result that is missing, as the command "print".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_print(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  console_print(console, NULL);
  return CONSOLE_SUCCESS;
}

/**
 * Give back a number, as the commands "return" and "refuse".
 *
 * @param struct console *console
 *   Not used.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   An int with the number.
 *
 * @return enum console_exit_code
 *   The number.
 */
static enum console_exit_code run_return(struct console *console, const struct console_input *input, void *context) {
  const int *number = context;
  (void)console;
  (void)input;
  return (enum console_exit_code)*number;
}

/**
 * Run a command line of a program with the commands above.
 *
 * @param const char *const *words
 *   The command line, with the program's name and a NULL at the end.
 * @param FILE *output
 *   Where the results go.
 * @param FILE *error_output
 *   Where the errors go.
 */
static void run_words(const char *const *words, FILE *output, FILE *error_output) {
  static int own_number = 7;
  static int refusal_number = (int)CONSOLE_INVALID;
  struct console_option asked_option = size_option;
  struct console_option asked_line_option = line_option;
  struct console *console = create_photos_console();
  const struct test_command commands[] = {
    {"ask", run_ask, &asked_option},
    {"ask-line", run_ask, &asked_line_option},
    {"print", run_print, NULL},
    {"return", run_return, &own_number},
    {"refuse", run_return, &refusal_number},
  };
  for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
    (void)console_add_command(console, commands[i].name, "a command of the test", commands[i].run, commands[i].context); // It needs no option.
  }
  console_internal_set_streams(console, output, error_output);
  char texts[MAX_WORD_COUNT][MAX_WORD_SIZE];
  char *argv[MAX_WORD_COUNT] = {NULL};
  int argc = 0;
  for (size_t i = 0; i < MAX_WORD_COUNT && words[i] != NULL; i++) {
    (void)snprintf(texts[i], sizeof(texts[i]), "%s", words[i]); // Every word fits.
    argv[i] = texts[i];
    argc++;
  }
  (void)console_run(console, argc, argv); // What it writes is compared.
  console_destroy(&console);
}

/**
 * Run a command line, and count the writes to each of its two streams.
 *
 * @param const char *const *words
 *   The command line, with the program's name and a NULL at the end.
 * @param struct write_record *results
 *   Receives what stdout would get.
 * @param struct write_record *errors
 *   Receives what stderr would get.
 *
 * @return bool
 *   true when it ran; false when there are no streams for it.
 */
static bool run_counted(const char *const *words, struct write_record *results, struct write_record *errors) {
  FILE *output = open_counted_stream(results);
  FILE *error_output = open_counted_stream(errors);
  bool has_streams = output != NULL && error_output != NULL;
  if (has_streams) {
    run_words(words, output, error_output);
  }
  if (output != NULL) {
    (void)fclose(output); // Nothing waits in it.
  }
  if (error_output != NULL) {
    (void)fclose(error_output); // Nothing waits in it.
  }
  return has_streams;
}

/**
 * Check that an error is one write.
 *
 * @param const struct error_case *line
 *   The command line, and what it writes.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_error(const struct error_case *line) {
  static struct write_record results;
  static struct write_record errors;
  size_t length = strlen(line->beginning);
  bool has_run = run_counted(line->words, &results, &errors);
  bool is_right = has_run && strncmp(errors.text, line->beginning, length) == 0;
  if (!is_right || errors.write_count != 1) {
    printf("%zu writes came: \"%s\".\n", errors.write_count, errors.text);
  }
  return unit_test_report(SUBJECT, line->name, is_right && errors.write_count == 1);
}

/**
 * Check that the help of a command is one write too.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_help(void) {
  static struct write_record results;
  static struct write_record errors;
  const char *const words[] = {"photos", "ask", "--help", NULL};
  bool has_run = run_counted(words, &results, &errors);
  return unit_test_report(SUBJECT, "the help in one piece", has_run && results.write_count == 1 && errors.write_count == 0);
}

/** {@inheritdoc} */
size_t run_writer_unit_tests(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(length_cases) / sizeof(length_cases[0]); i++) {
    failures += check_length(&length_cases[i]);
  }
  failures += check_second_piece();
  for (size_t i = 0; i < sizeof(error_cases) / sizeof(error_cases[0]); i++) {
    failures += check_error(&error_cases[i]);
  }
  failures += check_help();
  return failures;
}
