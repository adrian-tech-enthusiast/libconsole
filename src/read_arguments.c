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

#include <string.h>
#include <strutils.h>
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
 *
 * @return int
 *   1.
 */
static int record_refusal(struct console_parser *parser, enum console_refusal_kind kind, const char *text, const struct console_item *item) {
  parser->refusal->kind = kind;
  parser->refusal->text = text;
  parser->refusal->text_length = (text == NULL) ? 0 : strlen(text);
  parser->refusal->item = item;
  parser->refusal->value_status = CONSOLE_VALUE_READ;
  parser->refusal->closest_name = NULL;
  return 1;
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
 *
 * @return int
 *   1.
 */
static int record_option_refusal(struct console_parser *parser, enum console_refusal_kind kind, const char *text, size_t length) {
  int status = record_refusal(parser, kind, text, NULL);
  parser->refusal->text_length = length;
  return status;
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
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_library_option(struct console_parser *parser, const char *text, size_t length) {
  const struct console_library_option *option = console_internal_find_library_option(text, length);
  if (option == NULL) {
    int status = record_option_refusal(parser, CONSOLE_REFUSAL_UNKNOWN_OPTION, text, length);
    parser->refusal->closest_name = console_internal_find_closest_option(parser->command, text, length);
    return status;
  }
  if (option->is_of_every_command == 0) {
    return record_option_refusal(parser, CONSOLE_REFUSAL_LATE_OPTION, text, length);
  }
  if (text[length] == '=') {
    return record_option_refusal(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }

  // Without a value, --help was answered before the first argument was read.
  parser->lowest_level = option->lowest_level;
  return 0;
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
 * @return int
 *   0 on success; 1 when the value is refused, or there is no memory left to read it.
 */
static int add_value(struct console_parser *parser, const struct console_item *item, const char *text) {
  struct console_value *value = &parser->values[parser->value_count];
  enum console_value_status value_status = console_internal_value_read(item, text, value);
  if (value_status == CONSOLE_VALUE_NO_MEMORY) {
    parser->is_memory_missing = 1;
    return 1;
  }
  if (value_status != CONSOLE_VALUE_READ) {
    int status = record_refusal(parser, CONSOLE_REFUSAL_WRONG_VALUE, text, item);
    parser->refusal->value_status = value_status;
    return status;
  }
  parser->value_count++;
  return 0;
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
  const struct console_list *items = &parser->command->items;
  for (size_t i = parser->next_item; i < items->count; i++) {
    const struct console_item *item = items->elements[i];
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
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_argument(struct console_parser *parser, const char *text) {
  const struct console_item *argument = find_next_argument(parser);
  if (argument == NULL) {
    return record_refusal(parser, CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, text, NULL);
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
 * @return int
 *   0 on success; 1 when the user gave it a value.
 */
static int read_flag(struct console_parser *parser, const struct console_item *flag, const char *text, size_t length) {
  if (text[length] == '=') {
    return record_option_refusal(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }
  parser->values[parser->value_count] = (struct console_value){.item = flag, .text = text};
  parser->value_count++;
  return 0;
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
  if (st_text_after(next_text, "--") != NULL) {
    return NULL;
  }
  parser->position++;
  return next_text;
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
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_option(struct console_parser *parser, const char *text) {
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
    return record_refusal(parser, CONSOLE_REFUSAL_NO_VALUE, NULL, option);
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
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_one(struct console_parser *parser, const char *text) {
  if (parser->are_options_over != 0 || !console_internal_is_option(text)) {
    return read_argument(parser, text);
  }
  if (strcmp(text, "--") == 0) {
    parser->are_options_over = 1;
    return 0;
  }
  return read_option(parser, text);
}

/** {@inheritdoc} */
int console_internal_is_option(const char *argument) {
  return argument[0] == '-' && argument[1] != '\0';
}

/** {@inheritdoc} */
int console_internal_read_arguments(struct console_parser *parser) {
  while (parser->position < parser->argument_count) {
    const char *text = parser->arguments[parser->position];
    parser->position++;
    if (read_one(parser, text) != 0) {
      return 1;
    }
  }
  return 0;
}
