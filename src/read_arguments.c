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
 * @file read_arguments.c
 * @brief Read what follows a command's name, one argument after another: an option with its
 *   value, a flag, or an argument without a name.
 */

#include <stdbool.h>
#include <string.h>
#include <str.h>
#include "closest.h"
#include "command.h"
#include "console_fields.h"
#include "library_options.h"
#include "read_arguments.h"
#include "refusal.h"
#include "value.h"

/**
 * Keep why the command line is refused. console_run() prints it.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param enum console_refusal_kind kind
 *   What is wrong.
 * @param const char *text
 *   What the user wrote, to be quoted whole; NULL for nothing.
 * @param const struct console_item *item
 *   The option or argument it is about; NULL for none.
 */
static void record_refusal(struct console_parser *parser, enum console_refusal_kind kind, const char *text, const struct console_item *item) {
  parser->refusal->kind = kind;
  parser->refusal->text = text;
  parser->refusal->text_length = (text == NULL) ? 0 : strlen(text);
  parser->refusal->item = item;
  parser->refusal->value_status = CONSOLE_VALUE_READ;
  parser->refusal->closest_name = NULL;
}

/**
 * Keep that an option is refused because of its name.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param enum console_refusal_kind kind
 *   What is wrong.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens: that much is quoted.
 */
static void record_option_refusal(struct console_parser *parser, enum console_refusal_kind kind, const char *text, size_t length) {
  record_refusal(parser, kind, text, NULL);
  parser->refusal->text_length = length;
}

/**
 * Read an option that the command doesn't describe: one that every command has, or
 * one that is refused.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return bool
 *   true on success; false when it is refused.
 */
static bool read_library_option(struct console_parser *parser, const char *text, size_t length) {
  const struct console_library_option *option = console_internal_find_library_option(text, length);
  if (option == NULL) {
    record_option_refusal(parser, CONSOLE_REFUSAL_UNKNOWN_OPTION, text, length);
    parser->refusal->closest_name = console_internal_find_closest_option(parser->command, text, length);
    return false;
  }
  if (!option->is_of_every_command) {
    record_option_refusal(parser, CONSOLE_REFUSAL_LATE_OPTION, text, length);
    return false;
  }
  if (text[length] == '=') {
    record_option_refusal(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
    return false;
  }

  // Without a value, --help was answered before the first argument was read.
  parser->lowest_level = option->lowest_level;
  return true;
}

/**
 * Check a value, and keep it.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const struct console_item *item
 *   The option or argument; not a flag.
 * @param const char *text
 *   The value as it was written.
 *
 * @return bool
 *   true on success; false when the value is refused, or there is no memory left to read it.
 */
static bool add_value(struct console_parser *parser, const struct console_item *item, const char *text) {
  struct console_value *value = &parser->values[parser->value_count];
  enum console_value_status value_status = console_internal_value_read(item, text, value);
  if (value_status == CONSOLE_VALUE_NO_MEMORY) {
    parser->is_memory_missing = true;
    return false;
  }
  if (value_status != CONSOLE_VALUE_READ) {
    record_refusal(parser, CONSOLE_REFUSAL_WRONG_VALUE, text, item);
    parser->refusal->value_status = value_status;
    return false;
  }
  parser->value_count++;
  return true;
}

/**
 * Find the argument that the next text without a name in front of it belongs to.
 *
 * @param const struct console_parser *parser
 *   The parser.
 *
 * @return const struct console_item*
 *   The argument; NULL when the command takes no more.
 */
static const struct console_item* find_next_argument(const struct console_parser *parser) {
  const struct console_command *command = parser->command;
  for (size_t i = parser->next_item; i < command->items.count; i++) {
    const struct console_item *item = console_internal_get_item(command, i);
    if (item->role == CONSOLE_ROLE_ARGUMENT) {
      return item;
    }
  }
  return NULL;
}

/**
 * Read an argument without a name in front of it.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const char *text
 *   The argument.
 *
 * @return bool
 *   true on success; false when it is refused.
 */
static bool read_argument(struct console_parser *parser, const char *text) {
  const struct console_item *argument = find_next_argument(parser);
  if (argument == NULL) {
    record_refusal(parser, CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, text, NULL);
    return false;
  }

  // One that is repeated takes all the rest.
  if (!console_internal_is_repeated(argument->use)) {
    parser->next_item = argument->index + 1;
  }
  return add_value(parser, argument, text);
}

/**
 * Keep a flag, which has no value.
 *
 * @param struct console_parser *parser
 *   The parser.
 * @param const struct console_item *flag
 *   The flag.
 * @param const char *text
 *   The argument that holds it.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return bool
 *   true on success; false when the user gave it a value.
 */
static bool read_flag(struct console_parser *parser, const struct console_item *flag, const char *text, size_t length) {
  if (text[length] == '=') {
    record_option_refusal(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
    return false;
  }
  parser->values[parser->value_count] = (struct console_value){.item = flag, .text = text};
  parser->value_count++;
  return true;
}

/**
 * Take the value of an option: what stands behind its "=", or the next argument.
 *
 * @param struct console_parser *parser
 *   The parser, whose next argument is the one after the option.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return const char*
 *   The value; NULL when there is none.
 */
static const char* take_value_text(struct console_parser *parser, const char *text, size_t length) {
  if (text[length] == '=') {
    return text + length + 1;
  }
  if (parser->position == parser->argument_count) {
    return NULL;
  }
  const char *next_text = parser->arguments[parser->position];

  // The next option isn't a value: the value was forgotten.
  if (str_text_after(next_text, "--") != NULL) {
    return NULL;
  }
  parser->position++;
  return next_text;
}

/**
 * Keep that an option has no value. When the next argument is an option that could be the value,
 * the message shows how to write it.
 *
 * @param struct console_parser *parser
 *   The parser, whose next argument is the one after the option.
 * @param const struct console_item *option
 *   The option.
 */
static void record_missing_value(struct console_parser *parser, const struct console_item *option) {
  const char *text = NULL;
  if (parser->position < parser->argument_count) {
    struct console_value value;
    const char *next_text = parser->arguments[parser->position];
    enum console_value_status status = console_internal_value_read(option, next_text, &value);
    text = (status == CONSOLE_VALUE_READ) ? next_text : NULL;
  }
  record_refusal(parser, CONSOLE_REFUSAL_NO_VALUE, text, option);
}

/**
 * Read an option, and its value when it takes one: --name value, or --name=value
 * (the GNU C Library, section 26.1.1). A value can't be left out (POSIX, section 12.2,
 * guideline 7).
 *
 * @param struct console_parser *parser
 *   The parser, whose next argument is the one after the option.
 * @param const char *text
 *   The argument that holds the option's name.
 *
 * @return bool
 *   true on success; false when it is refused.
 */
static bool read_option(struct console_parser *parser, const char *text) {
  size_t length = strcspn(text, "=");
  const struct console_item *option = console_internal_find_option(parser->command, text, length);
  if (option == NULL) {
    return read_library_option(parser, text, length);
  }
  if (option->kind == CONSOLE_ITEM_FLAG) {
    return read_flag(parser, option, text, length);
  }
  const char *value_text = take_value_text(parser, text, length);
  if (value_text == NULL) {
    record_missing_value(parser, option);
    return false;
  }
  return add_value(parser, option, value_text);
}

/**
 * Read one argument of the command line.
 *
 * @param struct console_parser *parser
 *   The parser, whose next argument is the one after this.
 * @param const char *text
 *   The argument.
 *
 * @return bool
 *   true on success; false when it is refused.
 */
static bool read_one(struct console_parser *parser, const char *text) {
  if (parser->are_options_over || !console_internal_is_option(text)) {
    return read_argument(parser, text);
  }
  if (strcmp(text, "--") == 0) {
    parser->are_options_over = true;
    return true;
  }
  return read_option(parser, text);
}

/** {@inheritdoc} */
bool console_internal_is_option(const char *argument) {
  return argument[0] == '-' && argument[1] != '\0';
}

/** {@inheritdoc} */
bool console_internal_read_arguments(struct console_parser *parser) {
  while (parser->position < parser->argument_count) {
    const char *text = parser->arguments[parser->position];
    parser->position++;
    if (!read_one(parser, text)) {
      return false;
    }
  }
  return true;
}
