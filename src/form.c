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
 * @file form.c
 * @brief How an option or argument is written in a message and in the help.
 */

#include <string.h>
#include "form.h"
#include "writer.h"

/** {@inheritdoc} */
struct console_form console_internal_form_of_item(const struct console_item *item) {
  if (item->role == CONSOLE_ROLE_ARGUMENT) {
    struct console_form argument = {.parts = {"<", item->name, ">", "", ""}};
    return argument;
  }
  if (item->value_name == NULL) {
    struct console_form flag = {.parts = {"--", item->name, "", "", ""}};
    return flag;
  }
  struct console_form option = {.parts = {"--", item->name, " <", item->value_name, ">"}};
  return option;
}

/** {@inheritdoc} */
size_t console_internal_form_width(const struct console_form *form) {
  size_t width = 0;
  for (size_t i = 0; i < CONSOLE_FORM_SIZE; i++) {
    width += strlen(form->parts[i]);
  }
  return width;
}

/** {@inheritdoc} */
void console_internal_form_write(struct console_writer *writer, const struct console_form *form) {
  // No control character can stand in a name or in the word for a value: the description
  // refuses it. So the parts go out as they are.
  for (size_t i = 0; i < CONSOLE_FORM_SIZE; i++) {
    console_internal_writer_add(writer, form->parts[i]);
  }
}
