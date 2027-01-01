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
 * @file mistake.c
 * @brief Say what the program did wrong: keep the first mistake of its description, or report
 *   the one of a command that runs. What the user did wrong is in refusal.c.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "output.h"

/**
 * What stands behind a name that is cut.
 */
static const char dots[] = "...";

/**
 * The most bytes of a name that a mistake shows, and the room for them with the dots.
 */
#define MAX_SHOWN_LENGTH 80
#define SHOWN_SIZE (MAX_SHOWN_LENGTH + sizeof(dots))

/**
 * A name as a mistake shows it.
 */
struct shown_name {

  /**
   * The name, or its beginning with three dots.
   *
   * @var char text[SHOWN_SIZE].
   */
  char text[SHOWN_SIZE];
};

/**
 * Cut a name that is too long for a mistake. What is wrong with it stands behind it, and the name
 * must not push that out.
 *
 * @param const char *name
 *   The name, of any length.
 *
 * @return struct shown_name
 *   The name. A long one ends with a whole letter and three dots.
 */
static struct shown_name cut_name(const char *name) {
  struct shown_name shown;
  bool is_cut = (st_copy_start(name, SIZE_MAX, shown.text, MAX_SHOWN_LENGTH + 1) != 0);
  if (is_cut) {
    size_t length = strlen(shown.text);
    memcpy(&shown.text[length], dots, sizeof(dots));
  }
  return shown;
}

/** {@inheritdoc} */
void console_internal_keep_mistake(struct console *console, const char *text) {
  // It fits: the text is a short one of the library.
  (void)st_copy_start(text, SIZE_MAX, console->mistake, sizeof(console->mistake));
}

/** {@inheritdoc} */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text) {
  struct shown_name shown_command = cut_name(command_name);

  // It fits, as the next one: each name is cut, and the rest is a short text of the library.
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s' %s", shown_command.text, text);
}

/** {@inheritdoc} */
void console_internal_keep_item_mistake(const struct console_command *command, const char *name, const char *text, const char *value) {
  struct console *console = command->console;
  struct shown_name shown = cut_name(name);
  if (value == NULL) {
    (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s", command->name, shown.text, text); // It fits.
    return;
  }
  struct shown_name shown_value = cut_name(value);
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s '%s'.", command->name, shown.text, text, shown_value.text); // It fits.
}

/**
 * Begin the line of an error about the program, or about the command of it that runs.
 *
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL when none runs.
 */
static void start_report(const struct console *console, const struct console_command *command) {
  console_internal_start_error(console->error_output);
  if (command == NULL) {
    fputs("the program ", console->error_output);
    return;
  }
  fprintf(console->error_output, "the command '%s': it ", command->name);
}

/**
 * End the line of an error. The run of the command that runs now ends in CONSOLE_FAILURE then.
 *
 * @param struct console *console
 *   The console.
 */
static void end_report(struct console *console) {
  fputc('\n', console->error_output);

  // Without a command, the next one doesn't fail for it: each starts without a mistake.
  console->has_command_mistake = true;
}

/** {@inheritdoc} */
void console_internal_fail_command(struct console *console, const char *error) {
  console_internal_start_error(console->error_output);
  fputs(error, console->error_output);
  end_report(console);
}

/** {@inheritdoc} */
void console_internal_report_mistake(struct console *console, const char *mistake) {
  start_report(console, console->running_command);
  fputs(mistake, console->error_output);
  end_report(console);
}

/** {@inheritdoc} */
void console_internal_report_problem(struct console *console, const char *thing, const char *problem) {
  start_report(console, console->running_command);
  fprintf(console->error_output, "%s %s.", thing, problem);
  end_report(console);
}

/** {@inheritdoc} */
void console_internal_report_wrong_question(const struct console_command *command, const char *name, const char *text) {
  struct console *console = command->console;
  struct shown_name shown = cut_name(name);
  size_t length = strlen(shown.text);
  start_report(console, command);
  fputs("asked for '", console->error_output);
  console_internal_write_text(console->error_output, shown.text, length);
  fprintf(console->error_output, "'%s", text);
  end_report(console);
}
