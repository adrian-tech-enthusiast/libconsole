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
#include <string.h>
#include <str.h>
#include <str_rule_exceptions.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "output.h"
#include "writer.h"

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
  str_copy_text_into(name, shown.text, MAX_SHOWN_LENGTH + 1);
  if (strlen(name) > MAX_SHOWN_LENGTH) {
    size_t length = strlen(shown.text);
    memcpy(&shown.text[length], dots, sizeof(dots));
  }
  return shown;
}

/** {@inheritdoc} */
void console_internal_keep_mistake(struct console *console, const char *text) {
  // It fits: the text is a short one of the library.
  str_copy_text_into(text, console->mistake, sizeof(console->mistake));
}

/** {@inheritdoc} */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text) {
  struct shown_name shown_command = cut_name(command_name);

  // It fits, as the next one: each name is cut, and the rest is a short text of the library.
  str_format_text(console->mistake, sizeof(console->mistake), "the command '%s' %s", shown_command.text, text);
}

/** {@inheritdoc} */
void console_internal_keep_item_mistake(const struct console_command *command, const char *name, const char *text, const char *value) {
  struct console *console = command->console;
  struct shown_name shown = cut_name(name);
  if (value == NULL) {
    str_format_text(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s", command->name, shown.text, text);
    return;
  }
  struct shown_name shown_value = cut_name(value);
  str_format_text(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s '%s'.", command->name, shown.text, text, shown_value.text);
}

/**
 * Start a writer with the beginning of an error about the program, or about the command of it that
 * runs.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL when none runs.
 */
static void start_report(struct console_writer *writer, const struct console *console, const struct console_command *command) {
  console_internal_start_error(writer, console->error_output);
  if (command == NULL) {
    console_internal_writer_add(writer, "the program ");
    return;
  }
  console_internal_writer_add(writer, "the command '");
  console_internal_writer_add(writer, command->name);
  console_internal_writer_add(writer, "': it ");
}

/**
 * End the line of an error, and send it. The run of the command that runs now ends in
 * CONSOLE_FAILURE then.
 *
 * @param struct console_writer *writer
 *   The writer, with the error.
 * @param struct console *console
 *   The console.
 */
static void end_report(struct console_writer *writer, struct console *console) {
  console_internal_writer_add_byte(writer, '\n');
  console_internal_writer_send(writer);

  // Without a command, the next one doesn't fail for it: each starts without a mistake.
  console->has_command_mistake = true;
}

/** {@inheritdoc} */
void console_internal_fail_command(struct console *console, const char *error) {
  struct console_writer writer;
  console_internal_start_error(&writer, console->error_output);
  console_internal_writer_add(&writer, error);
  end_report(&writer, console);
}

/** {@inheritdoc} */
void console_internal_report_mistake(struct console *console, const char *mistake) {
  struct console_writer writer;
  start_report(&writer, console, console->running_command);
  console_internal_writer_add(&writer, mistake);
  end_report(&writer, console);
}

/** {@inheritdoc} */
void console_internal_report_problem(struct console *console, const char *thing, const char *problem) {
  struct console_writer writer;
  start_report(&writer, console, console->running_command);
  console_internal_writer_add(&writer, thing);
  console_internal_writer_add_byte(&writer, ' ');
  console_internal_writer_add(&writer, problem);
  console_internal_writer_add_byte(&writer, '.');
  end_report(&writer, console);
}

/** {@inheritdoc} */
void console_internal_report_wrong_question(const struct console_command *command, const char *name, const char *text) {
  struct console *console = command->console;
  struct shown_name shown = cut_name(name);
  size_t length = strlen(shown.text);
  struct console_writer writer;
  start_report(&writer, console, command);
  console_internal_writer_add(&writer, "asked for '");
  console_internal_writer_add_clean(&writer, shown.text, length);
  console_internal_writer_add_byte(&writer, '\'');
  console_internal_writer_add(&writer, text);
  end_report(&writer, console);
}
