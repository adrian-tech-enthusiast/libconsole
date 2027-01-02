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
#include <string.h>
#include <num.h>
#include <str.h>
#include "command.h"
#include "console_fields.h"
#include "form.h"
#include "help.h"
#include "library_options.h"
#include "output.h"
#include "value.h"
#include "writer.h"

/**
 * Write a text of the program on one line.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const char *text
 *   The text. A control character in it becomes a space.
 */
static void write_line_part(struct console_writer *writer, const char *text) {
  size_t length = strlen(text);
  console_internal_writer_add_clean(writer, text, length);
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
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_form *form
 *   What stands in the column.
 * @param size_t width
 *   The characters of the longest form in the column.
 */
static void write_first_column(struct console_writer *writer, const struct console_form *form, size_t width) {
  console_internal_writer_add(writer, "  ");
  console_internal_form_write(writer, form);
  size_t form_width = console_internal_form_width(form);
  console_internal_writer_add_repeated(writer, ' ', width - form_width + CONSOLE_COLUMN_GAP);
}

/**
 * Write a note, or its beginning, after the parenthesis or a semicolon.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param size_t *note_count
 *   The number of notes so far. It gets one higher.
 * @param const char *text
 *   The note, or what stands before the rest of it. It can be empty.
 */
static void write_note(struct console_writer *writer, size_t *note_count, const char *text) {
  console_internal_writer_add(writer, (*note_count == 0) ? " (" : "; ");
  console_internal_writer_add(writer, text);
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
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_notes(struct console_writer *writer, const struct console_item *item) {
  // Five notes, each with its question. They count together, so they stay together.
  size_t note_count = 0;
  if (console_internal_is_required(item->use)) {
    write_note(writer, &note_count, "required");
  }
  if (item->default_text != NULL) {
    write_note(writer, &note_count, "default: ");
    write_line_part(writer, item->default_text);
  }
  if (console_internal_is_repeated(item->use)) {
    write_note(writer, &note_count, "repeatable");
  }
  if (has_value_note(item)) {
    write_note(writer, &note_count, "");
    console_internal_value_describe(writer, item, CONSOLE_VALUE_READ);
  }
  if (item->needed_item != NULL) {
    write_note(writer, &note_count, "needs --");
    console_internal_writer_add(writer, item->needed_item->name);
  }
  if (note_count > 0) {
    console_internal_writer_add_byte(writer, ')');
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
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_item(struct console_writer *writer, const struct console_item *item, size_t width) {
  struct console_form form = make_listed_form(item);
  write_first_column(writer, &form, width);
  write_line_part(writer, item->description);
  write_notes(writer, item);
  console_internal_writer_add_byte(writer, '\n');
}

/**
 * Write the rows of a command's arguments, or those of its options.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 * @param enum console_item_role role
 *   Which of the two.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_items(struct console_writer *writer, const struct console_command *command, enum console_item_role role, size_t width) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == role) {
      write_item(writer, item, width);
    }
  }
}

/**
 * Write each option that is required, for the usage line of a command.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
static void write_required_options(struct console_writer *writer, const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_OPTION && console_internal_is_required(item->use)) {
      struct console_form form = console_internal_form_of_item(item);
      console_internal_writer_add_byte(writer, ' ');
      console_internal_form_write(writer, &form);
    }
  }
}

/**
 * Write each argument for the usage line of a command, in brackets when it can be left
 * out.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
static void write_usage_arguments(struct console_writer *writer, const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_ARGUMENT) {
      bool is_required = console_internal_is_required(item->use);
      struct console_form form = make_listed_form(item);
      console_internal_writer_add(writer, is_required ? " " : " [");
      console_internal_form_write(writer, &form);
      console_internal_writer_add(writer, is_required ? "" : "]");
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_usage(struct console_writer *writer, const struct console *console, const struct console_command *command) {
  console_internal_writer_add(writer, "Usage: ");
  write_line_part(writer, console->name);
  if (command == NULL) {
    console_internal_writer_add(writer, " <command> [options]\n");
    return;
  }
  console_internal_writer_add(writer, " ");
  console_internal_writer_add(writer, command->name);
  write_required_options(writer, command);
  console_internal_writer_add(writer, " [options]");
  write_usage_arguments(writer, command);
  console_internal_writer_add_byte(writer, '\n');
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
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
static void write_commands(struct console_writer *writer, const struct console *console) {
  size_t width = find_name_width(console);
  console_internal_writer_add(writer, "\nCommands:\n");
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    struct console_form form = {.parts = {command->name, "", "", "", ""}};
    write_first_column(writer, &form, width);
    write_line_part(writer, command->description);
    console_internal_writer_add_byte(writer, '\n');
  }
}

/**
 * Write what an exit code means.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param enum console_exit_code exit_code
 *   The exit code.
 * @param const char *meaning
 *   What it means.
 */
static void write_exit_code(struct console_writer *writer, enum console_exit_code exit_code, const char *meaning) {
  char number[STR_SIZE_TEXT_SIZE];
  str_write_size((size_t)exit_code, number);
  console_internal_writer_add(writer, "  ");
  console_internal_writer_add(writer, number);
  console_internal_writer_add(writer, "  ");
  console_internal_writer_add(writer, meaning);
  console_internal_writer_add_byte(writer, '\n');
}

/**
 * Write what each exit code means.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 */
static void write_exit_codes(struct console_writer *writer) {
  console_internal_writer_add(writer, "\nExit codes:\n");
  write_exit_code(writer, CONSOLE_SUCCESS, "done");
  write_exit_code(writer, CONSOLE_FAILURE, "failed");
  write_exit_code(writer, CONSOLE_INVALID, "refused command line");
}

/**
 * Write a line for each option that only the program has, and no command.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console *console
 *   The console.
 */
static void write_program_options(struct console_writer *writer, const struct console *console) {
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (!options[i].is_of_every_command) {
      write_line_part(writer, console->name);
      console_internal_writer_add(writer, " --");
      console_internal_writer_add(writer, options[i].name);
      console_internal_writer_add(writer, " ");
      console_internal_writer_add(writer, options[i].description);
      console_internal_writer_add(writer, ".\n");
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_program(struct console_writer *writer, const struct console *console) {
  console_internal_help_write_usage(writer, console, NULL);
  write_commands(writer, console);
  console_internal_writer_add_byte(writer, '\n');
  write_line_part(writer, console->name);
  console_internal_writer_add(writer, " <command> --help shows what a command takes.\n");
  write_program_options(writer, console);
  write_exit_codes(writer);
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
 * @param struct console_writer *writer
 *   Where it goes.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_library_options(struct console_writer *writer, size_t width) {
  console_internal_writer_add(writer, "\nOptions of every command:\n");
  const struct console_library_option *options = console_internal_get_library_options();
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (options[i].is_of_every_command) {
      struct console_form form = make_library_form(&options[i]);
      write_first_column(writer, &form, width);
      console_internal_writer_add(writer, options[i].description);
      console_internal_writer_add_byte(writer, '\n');
    }
  }
}

/** {@inheritdoc} */
void console_internal_help_write_command(struct console_writer *writer, const struct console_command *command) {
  size_t width = find_form_width(command);
  console_internal_help_write_usage(writer, command->console, command);
  console_internal_writer_add_byte(writer, '\n');
  write_line_part(writer, command->description);
  console_internal_writer_add_byte(writer, '\n');
  if (has_items(command, CONSOLE_ROLE_ARGUMENT)) {
    console_internal_writer_add(writer, "\nArguments:\n");
    write_items(writer, command, CONSOLE_ROLE_ARGUMENT, width);
  }
  if (has_items(command, CONSOLE_ROLE_OPTION)) {
    console_internal_writer_add(writer, "\nOptions:\n");
    write_items(writer, command, CONSOLE_ROLE_OPTION, width);
  }
  write_library_options(writer, width);
}

/** {@inheritdoc} */
void console_internal_help_write_version(struct console_writer *writer, const struct console *console) {
  write_line_part(writer, console->name);
  console_internal_writer_add_byte(writer, ' ');
  write_line_part(writer, console->version);
  console_internal_writer_add_byte(writer, '\n');
}
