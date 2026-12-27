/**
 * @file output.c
 * @brief Write results and errors, and report what a program did wrong.
 */

#include <string.h>
#include <strutils.h>
#include "output.h"
#include "structs.h"

/**
 * The room for what a program did wrong, without the name of the command.
 */
#define MISTAKE_SIZE 64

/** {@inheritdoc} */
void console_internal_set_streams(struct console *console, FILE *output, FILE *error_output) {
  console->output = output;
  console->error_output = error_output;
  console->screen.stream.stream = error_output;
}

/** {@inheritdoc} */
int console_internal_can_print(const struct console *console) {
  return ferror(console->output) == 0;
}

/** {@inheritdoc} */
void console_internal_write_text(FILE *stream, const char *text, size_t length) {
  size_t place = 0;
  while (place < length) {
    size_t control_length = st_control_length(&text[place]);
    fputc((control_length > 0) ? ' ' : text[place], stream);
    place += (control_length > 0) ? control_length : 1;
  }
}

/** {@inheritdoc} */
void console_internal_write_error(const struct console *console, const char *text) {
  size_t length = strlen(text);
  fputs("Error: ", console->error_output);
  console_internal_write_text(console->error_output, text, length);
  fputc('\n', console->error_output);
}

/** {@inheritdoc} */
void console_internal_write_repeated(FILE *stream, char character, size_t count) {
  for (size_t i = 0; i < count; i++) {
    fputc(character, stream);
  }
}

/** {@inheritdoc} */
void console_internal_fail_command(struct console *console, const char *error) {
  console_internal_write_error(console, error);
  // Without a command, the next one doesn't fail for it: each starts at 0.
  console->has_command_mistake = 1;
}

/** {@inheritdoc} */
void console_internal_report_mistake(struct console *console, const char *mistake) {
  // The longest name has 63 characters, so this always fits.
  char text[CONSOLE_MISTAKE_SIZE];
  if (console->running_command == NULL) {
    (void)snprintf(text, sizeof(text), "the program %s", mistake);
  } else {
    (void)snprintf(text, sizeof(text), "the command '%s': it %s", console->running_command->name, mistake);
  }
  console_internal_fail_command(console, text);
}

/** {@inheritdoc} */
const char* console_internal_find_text_problem(const char *text) {
  return (text == NULL) ? "that is NULL" : NULL;
}

/** {@inheritdoc} */
const char* console_internal_find_formatted_problem(const char *text, int length) {
  const char *problem = console_internal_find_text_problem(text);
  if (problem != NULL) {
    return problem;
  }
  if (length < 0) {
    return "that couldn't be written as a text";
  }
  // snprintf() tells how long the text would be with enough room.
  if ((size_t)length > strlen(text)) {
    return "that was cut off";
  }
  return NULL;
}

/**
 * Report that a result was refused.
 *
 * @param struct console *console
 *   The console.
 * @param const char *problem
 *   What is wrong with the text, such as "that is NULL".
 */
static void report_wrong_result(struct console *console, const char *problem) {
  char mistake[MISTAKE_SIZE];
  // The longest problem has 34 characters.
  (void)snprintf(mistake, sizeof(mistake), "printed a result %s.", problem);
  console_internal_report_mistake(console, mistake);
}

/**
 * Print one line of results, or report what is wrong with it.
 *
 * @param struct console *console
 *   The console, or NULL, which does nothing.
 * @param const char *text
 *   The line.
 * @param const char *problem
 *   What is wrong with it; NULL when it is right.
 */
static void print_line(struct console *console, const char *text, const char *problem) {
  if (console == NULL) {
    return;
  }
  if (problem != NULL) {
    report_wrong_result(console, problem);
    return;
  }
  // The line break is a write of its own, and must not end half a line.
  if (console_internal_can_print(console) && fputs(text, console->output) != EOF) {
    fputc('\n', console->output);
  }
}

/** {@inheritdoc} */
void console_print(struct console *console, const char *text) {
  const char *problem = console_internal_find_text_problem(text);
  print_line(console, text, problem);
}

/** {@inheritdoc} */
void console_print_formatted(struct console *console, const char *text, int length) {
  const char *problem = console_internal_find_formatted_problem(text, length);
  print_line(console, text, problem);
}
