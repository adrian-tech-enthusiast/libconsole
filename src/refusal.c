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

#include <stdio.h>
#include "form.h"
#include "output.h"
#include "refusal.h"
#include "value.h"

/**
 * Write what the user typed, between quotes.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal, with the text.
 */
static void write_quoted(FILE *stream, const struct console_refusal *refusal) {
  fputc('\'', stream);
  console_internal_write_text(stream, refusal->text, refusal->text_length);
  fputc('\'', stream);
}

/**
 * Write the name of an option or argument as the user writes it: --width or
 * <photo>.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_name(FILE *stream, const struct console_item *item) {
  if (item->role == CONSOLE_ROLE_ARGUMENT) {
    fprintf(stream, "<%s>", item->name);
    return;
  }
  fprintf(stream, "--%s", item->name);
}

/**
 * Write an option with the word for its value: --width <n>. A flag and an
 * argument have none.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_form(FILE *stream, const struct console_item *item) {
  struct console_form form = console_internal_form_of_item(item);
  console_internal_form_write(stream, &form);
}

/**
 * Write a name that doesn't exist, and the one that the user probably meant.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 * @param const char *subject
 *   What the name should have been: a command or an option.
 * @param const char *hyphens
 *   What stands in front of such a name.
 */
static void write_unknown(FILE *stream, const struct console_refusal *refusal, const char *subject, const char *hyphens) {
  fprintf(stream, "unknown %s ", subject);
  write_quoted(stream, refusal);
  fputc('.', stream);
  if (refusal->closest_name != NULL) {
    fprintf(stream, " Did you mean '%s%s'?", hyphens, refusal->closest_name);
  }
}

/**
 * Write an option that doesn't exist, and what to do. Somebody who wrote only one hyphen may have
 * meant an option, or an argument that begins with one.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_unknown_option(FILE *stream, const struct console_refusal *refusal) {
  write_unknown(stream, refusal, "option", "--");
  if (refusal->closest_name == NULL && refusal->text[1] != '-') {
    fputs(" See --help, or write -- before an argument that begins with a hyphen.", stream);
  }
}

/**
 * Write what is wrong with a value.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_wrong_value(FILE *stream, const struct console_refusal *refusal) {
  write_name(stream, refusal->item);
  fputs(" needs ", stream);
  console_internal_value_describe(stream, refusal->item, refusal->value_status);

  // A text is refused only when it is empty, so there is nothing to quote.
  if (refusal->item->kind != CONSOLE_ITEM_TEXT) {
    fputs(", not ", stream);
    write_quoted(stream, refusal);
  }
  fputc('.', stream);
}

/**
 * Write that an option exists, and stands in the wrong place.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 * @param const char *place
 *   The right place.
 */
static void write_wrong_place(FILE *stream, const struct console_refusal *refusal, const char *place) {
  fputs("the option ", stream);
  write_quoted(stream, refusal);
  fprintf(stream, " comes %s.", place);
}

/**
 * Write that an argument is one too many.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_unexpected_argument(FILE *stream, const struct console_refusal *refusal) {
  fputs("unexpected argument ", stream);
  write_quoted(stream, refusal);
  fputc('.', stream);
}

/**
 * Write that an option has no value after it.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *option
 *   The option.
 */
static void write_missing_value(FILE *stream, const struct console_item *option) {
  write_name(stream, option);
  fputs(" needs a value: ", stream);
  write_form(stream, option);
  fputc('.', stream);
}

/**
 * Write that a flag has a value. The flag stands there as the user wrote it.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_flag_value(FILE *stream, const struct console_refusal *refusal) {
  console_internal_write_text(stream, refusal->text, refusal->text_length);
  fputs(" takes no value.", stream);
}

/**
 * Write that an option or argument is missing.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_missing_item(FILE *stream, const struct console_item *item) {
  write_form(stream, item);
  fputs(" is required.", stream);
}

/**
 * Write that an option is given without the one it needs.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *option
 *   The option that is given.
 */
static void write_need(FILE *stream, const struct console_item *option) {
  write_name(stream, option);
  fputs(" needs ", stream);
  write_form(stream, option->needed_item);
  fputc('.', stream);
}

/** {@inheritdoc} */
void console_internal_refusal_write(FILE *stream, const struct console_refusal *refusal) {
  // One line for each kind. A longer case has a function of its own above.
  switch (refusal->kind) {
    case CONSOLE_REFUSAL_UNKNOWN_COMMAND:
      write_unknown(stream, refusal, "command", "");
      break;
    case CONSOLE_REFUSAL_UNKNOWN_OPTION:
      write_unknown_option(stream, refusal);
      break;
    case CONSOLE_REFUSAL_EARLY_OPTION:
      write_wrong_place(stream, refusal, "after the command");
      break;
    case CONSOLE_REFUSAL_LATE_OPTION:
      write_wrong_place(stream, refusal, "without a command");
      break;
    case CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT:
      write_unexpected_argument(stream, refusal);
      break;
    case CONSOLE_REFUSAL_NO_VALUE:
      write_missing_value(stream, refusal->item);
      break;
    case CONSOLE_REFUSAL_FLAG_VALUE:
      write_flag_value(stream, refusal);
      break;
    case CONSOLE_REFUSAL_WRONG_VALUE:
      write_wrong_value(stream, refusal);
      break;
    case CONSOLE_REFUSAL_MISSING:
      write_missing_item(stream, refusal->item);
      break;
    case CONSOLE_REFUSAL_NEED:
      write_need(stream, refusal->item);
      break;
    default:
      fputs("the command line is refused.", stream);
      break;
  }
}
