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
 * @file help.c
 * @brief Write the help, the version and the usage lines from what the program has described.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <num.h>
#include "command.h"
#include "console_fields.h"
#include "form.h"
#include "help.h"
#include "library_options.h"
#include "output.h"
#include "value.h"

/**
 * Write a text of the program on one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const char *text
 *   The text. A control character in it becomes a space.
 */
static void write_line_part(FILE *stream, const char *text) {
  size_t length = strlen(text);
  console_internal_write_text(stream, text, length);
}

/**
 * Give the form of an option or argument as a list of the help shows it.
 *
 * @param const struct console_item *item
 *   The option or argument.
 *
 * @return struct console_form
 *   The form, with three dots after an argument that is repeated.
 */
static struct console_form make_listed_form(const struct console_item *item) {
  struct console_form form = console_internal_form_of_item(item);
  bool is_repeated = console_internal_is_repeated(item->use);
  if (item->role == CONSOLE_ROLE_ARGUMENT && is_repeated) {
    // An argument leaves its last two parts empty.
    form.parts[CONSOLE_FORM_SIZE - 1] = "...";
  }
  return form;
}

/**
 * Write the first column of a row, and the space after it.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_form *form
 *   What stands in the column.
 * @param size_t width
 *   The characters of the longest form in the column.
 */
static void write_first_column(FILE *stream, const struct console_form *form, size_t width) {
  fputs("  ", stream);
  console_internal_form_write(stream, form);
  size_t form_width = console_internal_form_width(form);
  console_internal_write_repeated(stream, ' ', width - form_width + CONSOLE_COLUMN_GAP);
}

/**
 * Write a note, or its beginning, after the parenthesis or a semicolon.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param size_t *note_count
 *   The number of notes so far. It gets one higher.
 * @param const char *text
 *   The note, or what stands before the rest of it. It can be empty.
 */
static void write_note(FILE *stream, size_t *note_count, const char *text) {
  fputs((*note_count == 0) ? " (" : "; ", stream);
  fputs(text, stream);
  *note_count += 1;
}

/**
 * Tell whether the help says what a value must be. That a text isn't empty needs no
 * word, and a flag has no value.
 *
 * @param const struct console_item *item
 *   The option or argument.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool has_value_note(const struct console_item *item) {
  return item->kind != CONSOLE_ITEM_TEXT && item->kind != CONSOLE_ITEM_FLAG;
}

/**
 * Write what the description says about a value, between parentheses. Nothing is
 * written when it says nothing.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_notes(FILE *stream, const struct console_item *item) {
  // Five notes, each with its question. They count together, so they stay together.
  size_t note_count = 0;
  if (console_internal_is_required(item->use)) {
    write_note(stream, &note_count, "required");
  }
  if (item->default_text != NULL) {
    write_note(stream, &note_count, "default: ");
    write_line_part(stream, item->default_text);
  }
  if (console_internal_is_repeated(item->use)) {
    write_note(stream, &note_count, "repeatable");
  }
  if (has_value_note(item)) {
    write_note(stream, &note_count, "");
    console_internal_value_describe(stream, item, CONSOLE_VALUE_READ);
  }
  if (item->needed_item != NULL) {
    write_note(stream, &note_count, "needs --");
    fputs(item->needed_item->name, stream);
  }
  if (note_count > 0) {
    fputc(')', stream);
  }
}

/**
 * Tell whether a command has arguments, or whether it has options.
 *
 * @param const struct console_command *command
 *   The command.
 * @param enum console_item_role role
 *   Which of the two.
 *
 * @return bool
 *   true when it has one; otherwise false.
 */
static bool has_items(const struct console_command *command, enum console_item_role role) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == role) {
      return true;
    }
  }
  return false;
}

/**
 * Write the row of an option or argument.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_item(FILE *stream, const struct console_item *item, size_t width) {
  struct console_form form = make_listed_form(item);
  write_first_column(stream, &form, width);
  write_line_part(stream, item->description);
  write_notes(stream, item);
  fputc('\n', stream);
}

/**
 * Write the rows of a command's arguments, or those of its options.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 * @param enum console_item_role role
 *   Which of the two.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_items(FILE *stream, const struct console_command *command, enum console_item_role role, size_t width) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == role) {
      write_item(stream, item, width);
    }
  }
}

/**
 * Write each option that is required, for the usage line of a command.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
static void write_required_options(FILE *stream, const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_OPTION && console_internal_is_required(item->use)) {
      struct console_form form = console_internal_form_of_item(item);
      fputc(' ', stream);
      console_internal_form_write(stream, &form);
    }
  }
}

/**
 * Write each argument for the usage line of a command, in brackets when it can be left
 * out.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
static void write_usage_arguments(FILE *stream, const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_ARGUMENT) {
      bool is_required = console_internal_is_required(item->use);
      struct console_form form = make_listed_form(item);
      fputs(is_required ? " " : " [", stream);
      console_internal_form_write(stream, &form);
      fputs(is_required ? "" : "]", stream);
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_usage(FILE *stream, const struct console *console, const struct console_command *command) {
  fputs("Usage: ", stream);
  write_line_part(stream, console->name);
  if (command == NULL) {
    fputs(" <command> [options]\n", stream);
    return;
  }
  fprintf(stream, " %s", command->name);
  write_required_options(stream, command);
  fputs(" [options]", stream);
  write_usage_arguments(stream, command);
  fputc('\n', stream);
}

/**
 * Find how wide the column with the names of the commands is.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return size_t
 *   The characters of the longest name.
 */
static size_t find_name_width(const struct console *console) {
  size_t width = 0;
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    size_t length = strlen(command->name);
    width = num_larger_size(width, length);
  }
  return width;
}

/**
 * Write the list of the commands.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
static void write_commands(FILE *stream, const struct console *console) {
  size_t width = find_name_width(console);
  fputs("\nCommands:\n", stream);
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    struct console_form form = {.parts = {command->name, "", "", "", ""}};
    write_first_column(stream, &form, width);
    write_line_part(stream, command->description);
    fputc('\n', stream);
  }
}

/**
 * Write what each exit code means.
 *
 * @param FILE *stream
 *   Where it goes.
 */
static void write_exit_codes(FILE *stream) {
  fputs("\nExit codes:\n", stream);
  fprintf(stream, "  %d  done\n", CONSOLE_SUCCESS);
  fprintf(stream, "  %d  failed\n", CONSOLE_FAILURE);
  fprintf(stream, "  %d  refused command line\n", CONSOLE_INVALID);
}

/**
 * Write a line for each option that only the program has, and no command.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
static void write_program_options(FILE *stream, const struct console *console) {
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (!options[i].is_of_every_command) {
      write_line_part(stream, console->name);
      fprintf(stream, " --%s %s.\n", options[i].name, options[i].description);
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_program(FILE *stream, const struct console *console) {
  console_internal_help_write_usage(stream, console, NULL);
  write_commands(stream, console);
  fputc('\n', stream);
  write_line_part(stream, console->name);
  fputs(" <command> --help shows what a command takes.\n", stream);
  write_program_options(stream, console);
  write_exit_codes(stream);
}

/**
 * Give the form of an option of the library.
 *
 * @param const struct console_library_option *option
 *   The option.
 *
 * @return struct console_form
 *   The form, such as --quiet.
 */
static struct console_form make_library_form(const struct console_library_option *option) {
  struct console_form form = {.parts = {"--", option->name, "", "", ""}};
  return form;
}

/**
 * Find how wide the first column of a command's help is. All its lists line up.
 *
 * @param const struct console_command *command
 *   The command.
 *
 * @return size_t
 *   The characters of the longest option or argument, among those of every command too.
 */
static size_t find_form_width(const struct console_command *command) {
  size_t width = 0;
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].is_of_every_command) {
      struct console_form form = make_library_form(&options[i]);
      size_t form_width = console_internal_form_width(&form);
      width = num_larger_size(width, form_width);
    }
  }
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    struct console_form form = make_listed_form(item);
    size_t form_width = console_internal_form_width(&form);
    width = num_larger_size(width, form_width);
  }
  return width;
}

/**
 * Write the list of the options that every command has.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_library_options(FILE *stream, size_t width) {
  fputs("\nOptions of every command:\n", stream);
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].is_of_every_command) {
      struct console_form form = make_library_form(&options[i]);
      write_first_column(stream, &form, width);
      fprintf(stream, "%s\n", options[i].description);
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_command(FILE *stream, const struct console_command *command) {
  size_t width = find_form_width(command);
  console_internal_help_write_usage(stream, command->console, command);
  fputc('\n', stream);
  write_line_part(stream, command->description);
  fputc('\n', stream);
  if (has_items(command, CONSOLE_ROLE_ARGUMENT)) {
    fputs("\nArguments:\n", stream);
    write_items(stream, command, CONSOLE_ROLE_ARGUMENT, width);
  }
  if (has_items(command, CONSOLE_ROLE_OPTION)) {
    fputs("\nOptions:\n", stream);
    write_items(stream, command, CONSOLE_ROLE_OPTION, width);
  }
  write_library_options(stream, width);
}

/** {@inheritdoc} */
void console_internal_help_write_version(FILE *stream, const struct console *console) {
  write_line_part(stream, console->name);
  fputc(' ', stream);
  write_line_part(stream, console->version);
  fputc('\n', stream);
}
