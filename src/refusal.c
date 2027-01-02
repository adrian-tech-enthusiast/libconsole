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
 * @file refusal.c
 * @brief Say what the user did wrong, so that the command line is refused. What the program did
 *   wrong is in mistake.c.
 */

#include <stdbool.h>
#include <stddef.h>
#include "form.h"
#include "refusal.h"
#include "value.h"
#include "writer.h"

/**
 * Write what the user typed, between quotes.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal, with the text.
 */
static void write_quoted(struct console_writer *writer, const struct console_refusal *refusal) {
  console_internal_writer_add_byte(writer, '\'');
  console_internal_writer_add_clean(writer, refusal->text, refusal->text_length);
  console_internal_writer_add_byte(writer, '\'');
}

/**
 * Write the name of an option or argument as the user writes it: --width or
 * <photo>.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_name(struct console_writer *writer, const struct console_item *item) {
  if (item->role == CONSOLE_ROLE_ARGUMENT) {
    console_internal_writer_add(writer, "<");
    console_internal_writer_add(writer, item->name);
    console_internal_writer_add(writer, ">");
    return;
  }
  console_internal_writer_add(writer, "--");
  console_internal_writer_add(writer, item->name);
}

/**
 * Write an option with the word for its value: --width <n>. A flag and an
 * argument have none.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_form(struct console_writer *writer, const struct console_item *item) {
  struct console_form form = console_internal_form_of_item(item);
  console_internal_form_write(writer, &form);
}

/**
 * Write a name that doesn't exist, and the one that the user probably meant.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 * @param const char *subject
 *   What the name should have been: a command or an option.
 * @param const char *hyphens
 *   What stands in front of such a name.
 */
static void write_unknown(struct console_writer *writer, const struct console_refusal *refusal, const char *subject, const char *hyphens) {
  console_internal_writer_add(writer, "unknown ");
  console_internal_writer_add(writer, subject);
  console_internal_writer_add(writer, " ");
  write_quoted(writer, refusal);
  console_internal_writer_add_byte(writer, '.');
  if (refusal->closest_name != NULL) {
    console_internal_writer_add(writer, " Did you mean '");
    console_internal_writer_add(writer, hyphens);
    console_internal_writer_add(writer, refusal->closest_name);
    console_internal_writer_add(writer, "'?");
  }
}

/**
 * Write an option that doesn't exist, and what to do. Somebody who wrote only one hyphen may have
 * meant an option, or an argument that begins with one.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_unknown_option(struct console_writer *writer, const struct console_refusal *refusal) {
  write_unknown(writer, refusal, "option", "--");
  if (refusal->closest_name == NULL && refusal->text[1] != '-') {
    // In the place of the command, -- is an unknown option itself.
    bool is_first = (refusal->kind == CONSOLE_REFUSAL_UNKNOWN_FIRST_OPTION);
    console_internal_writer_add(writer, is_first ? " The command comes first: see --help." : " See --help, or write -- before an argument that begins with a hyphen.");
  }
}

/**
 * Write what is wrong with a value.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_wrong_value(struct console_writer *writer, const struct console_refusal *refusal) {
  write_name(writer, refusal->item);
  console_internal_writer_add(writer, " needs ");
  console_internal_value_describe(writer, refusal->item, refusal->value_status);

  // A text is refused only when it is empty, so there is nothing to quote.
  if (refusal->item->kind != CONSOLE_ITEM_TEXT) {
    console_internal_writer_add(writer, ", not ");
    write_quoted(writer, refusal);
  }
  console_internal_writer_add_byte(writer, '.');
}

/**
 * Write that an option exists, and stands in the wrong place.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_wrong_place(struct console_writer *writer, const struct console_refusal *refusal) {
  const char *place = (refusal->kind == CONSOLE_REFUSAL_EARLY_OPTION) ? "after the command" : "without a command";
  console_internal_writer_add(writer, "the option ");
  write_quoted(writer, refusal);
  console_internal_writer_add(writer, " comes ");
  console_internal_writer_add(writer, place);
  console_internal_writer_add_byte(writer, '.');
}

/**
 * Write that an argument is one too many.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_unexpected_argument(struct console_writer *writer, const struct console_refusal *refusal) {
  console_internal_writer_add(writer, "unexpected argument ");
  write_quoted(writer, refusal);
  console_internal_writer_add_byte(writer, '.');
}

/**
 * Write that an option has no value after it. When an option stands there that could be the value,
 * the form with "=" is the way to give it.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_missing_value(struct console_writer *writer, const struct console_refusal *refusal) {
  write_name(writer, refusal->item);
  console_internal_writer_add(writer, " needs a value: ");
  write_form(writer, refusal->item);
  console_internal_writer_add_byte(writer, '.');
  if (refusal->text != NULL) {
    console_internal_writer_add(writer, " A value that begins with two hyphens needs an equals sign: '");
    write_name(writer, refusal->item);
    console_internal_writer_add_byte(writer, '=');
    console_internal_writer_add_clean(writer, refusal->text, refusal->text_length);
    console_internal_writer_add(writer, "'.");
  }
}

/**
 * Write that a flag has a value. The flag stands there as the user wrote it.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_flag_value(struct console_writer *writer, const struct console_refusal *refusal) {
  console_internal_writer_add_clean(writer, refusal->text, refusal->text_length);
  console_internal_writer_add(writer, " takes no value.");
}

/**
 * Write that an option or argument is missing.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_missing_item(struct console_writer *writer, const struct console_item *item) {
  write_form(writer, item);
  console_internal_writer_add(writer, " is required.");
}

/**
 * Write that an option is given without the one it needs.
 *
 * @param struct console_writer *writer
 *   Where it goes.
 * @param const struct console_item *option
 *   The option that is given.
 */
static void write_need(struct console_writer *writer, const struct console_item *option) {
  write_name(writer, option);
  console_internal_writer_add(writer, " needs ");
  write_form(writer, option->needed_item);
  console_internal_writer_add_byte(writer, '.');
}

/** {@inheritdoc} */
void console_internal_refusal_write(struct console_writer *writer, const struct console_refusal *refusal) {
  // One line for each kind, or for two that are alike. A longer case has a function of its own.
  switch (refusal->kind) {
    case CONSOLE_REFUSAL_UNKNOWN_COMMAND:
      write_unknown(writer, refusal, "command", "");
      break;
    case CONSOLE_REFUSAL_UNKNOWN_OPTION:
    case CONSOLE_REFUSAL_UNKNOWN_FIRST_OPTION:
      write_unknown_option(writer, refusal);
      break;
    case CONSOLE_REFUSAL_EARLY_OPTION:
    case CONSOLE_REFUSAL_LATE_OPTION:
      write_wrong_place(writer, refusal);
      break;
    case CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT:
      write_unexpected_argument(writer, refusal);
      break;
    case CONSOLE_REFUSAL_NO_VALUE:
      write_missing_value(writer, refusal);
      break;
    case CONSOLE_REFUSAL_FLAG_VALUE:
      write_flag_value(writer, refusal);
      break;
    case CONSOLE_REFUSAL_WRONG_VALUE:
      write_wrong_value(writer, refusal);
      break;
    case CONSOLE_REFUSAL_MISSING:
      write_missing_item(writer, refusal->item);
      break;
    case CONSOLE_REFUSAL_NEED:
      write_need(writer, refusal->item);
      break;
    default:
      console_internal_writer_add(writer, "the command line is refused.");
      break;
  }
}
