/**
 * @file capture.c
 * @brief Run a console, and read what it wrote.
 */

#include <string.h>
#include <test.h>
#include "../src/output.h"
#include "capture.h"

/**
 * The room for all the arguments of a command line, each with a zero byte.
 */
#define MAX_LINE_LENGTH 1024

/**
 * Read a file from its start to where it was written to. The next run writes from its
 * start again.
 *
 * @param FILE *stream
 *   The file.
 * @param char *text
 *   Receives the text and a zero byte; MAX_CAPTURE_LENGTH bytes fit.
 *
 * @return int
 *   0 on success; 1 when the file holds more than that, or can't go back to its start.
 */
static int read_back(FILE *stream, char *text) {
  long length = ftell(stream);
  text[0] = '\0';
  if (length < 0 || length >= MAX_CAPTURE_LENGTH || fseek(stream, 0, SEEK_SET) != 0) {
    printf("A run wrote more than there is room for, or it can't be read.\n");
    return 1;
  }
  size_t read_length = fread(text, 1, (size_t)length, stream);
  text[read_length] = '\0';
  return (fseek(stream, 0, SEEK_SET) == 0) ? 0 : 1;
}

/**
 * Copy the arguments of a command line, because main() gets texts that a program
 * may change.
 *
 * @param const char *const *arguments
 *   The arguments, with a NULL at the end.
 * @param char *line
 *   Receives the program's name and the texts; MAX_LINE_LENGTH bytes fit.
 * @param char **argv
 *   Receives where each text starts, with a NULL at the end; MAX_ARGUMENT_COUNT + 1
 *   pointers fit.
 *
 * @return int
 *   The number of texts, with the program's name; 0 when they don't fit.
 */
static int copy_arguments(const char *const *arguments, char *line, char **argv) {
  const char program_name[] = "photos";
  memcpy(line, program_name, sizeof(program_name));
  argv[0] = line;
  size_t position = sizeof(program_name);
  int argc = 1;
  for (size_t i = 0; arguments[i] != NULL; i++) {
    size_t size = strlen(arguments[i]) + 1;
    if (argc == MAX_ARGUMENT_COUNT || size > (MAX_LINE_LENGTH - position)) {
      printf("A command line is too long.\n");
      return 0;
    }
    argv[argc] = line + position;
    memcpy(argv[argc], arguments[i], size);
    argc++;
    position += size;
  }
  argv[argc] = NULL;
  return argc;
}

/** {@inheritdoc} */
void append_text(char *text, size_t size, const char *addition) {
  size_t length = strlen(text);
  snprintf(text + length, size - length, "%s", addition);
}

/** {@inheritdoc} */
void start_capture(struct capture *capture) {
  capture->output = unit_test_open_text("", 0);
  capture->error_output = unit_test_open_text("", 0);
  capture->results[0] = '\0';
  capture->errors[0] = '\0';
}

/** {@inheritdoc} */
int run_captured(struct capture *capture, struct console *console, const char *const *arguments) {
  if (capture->output == NULL || capture->error_output == NULL) {
    printf("A temporary file can't be made.\n");
    return CAPTURE_PROBLEM;
  }
  char line[MAX_LINE_LENGTH];
  char *argv[MAX_ARGUMENT_COUNT + 1];
  int argc = copy_arguments(arguments, line, argv);
  if (argc == 0) {
    return CAPTURE_PROBLEM;
  }
  console_set_streams(console, capture->output, capture->error_output);
  int exit_code = console_run(console, argc, argv);
  int status = read_back(capture->output, capture->results);
  status += read_back(capture->error_output, capture->errors);
  return (status == 0) ? exit_code : CAPTURE_PROBLEM;
}

/** {@inheritdoc} */
int has_written(const struct capture *capture, const char *results, const char *errors) {
  if (strcmp(capture->results, results) == 0 && strcmp(capture->errors, errors) == 0) {
    return 1;
  }
  printf("It wrote \"%s\" as a result, and \"%s\" as an error.\n", capture->results, capture->errors);
  return 0;
}

/** {@inheritdoc} */
int has_only_error(const struct capture *capture, const char *error) {
  return has_error_and_usage(capture, error, "");
}

/** {@inheritdoc} */
int has_error_and_usage(const struct capture *capture, const char *error, const char *usage) {
  char expected[MAX_CAPTURE_LENGTH] = "";
  const char *const error_parts[] = {"Error: ", error, "\n"};
  const char *const usage_parts[] = {"Usage: ", usage, "\n"};
  for (size_t i = 0; error[0] != '\0' && i < 3; i++) {
    append_text(expected, sizeof(expected), error_parts[i]);
  }
  for (size_t i = 0; usage[0] != '\0' && i < 3; i++) {
    append_text(expected, sizeof(expected), usage_parts[i]);
  }
  if (strcmp(capture->errors, expected) == 0 && capture->results[0] == '\0') {
    return 1;
  }
  printf("It wrote \"%s\" as an error, and \"%s\" as a result.\n", capture->errors, capture->results);
  return 0;
}

/** {@inheritdoc} */
void end_capture(struct capture *capture) {
  if (capture->output != NULL) {
    fclose(capture->output);
  }
  if (capture->error_output != NULL) {
    fclose(capture->error_output);
  }
}
