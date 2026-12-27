/**
 * @file form.c
 * @brief How an option or argument is written in a message and in the help.
 */

#include <string.h>
#include "form.h"
#include "output.h"
#include "text.h"

/** {@inheritdoc} */
struct console_form console_form_of_item(const struct console_item *item) {
  if (item->is_argument != 0) {
    struct console_form argument = {{"<", item->name, ">", "", ""}};
    return argument;
  }
  if (item->value_name == NULL) {
    struct console_form flag = {{"--", item->name, "", "", ""}};
    return flag;
  }
  struct console_form option = {{"--", item->name, " <", item->value_name, ">"}};
  return option;
}

/** {@inheritdoc} */
size_t console_form_width(const struct console_form *form) {
  size_t width = 0;
  for (size_t i = 0; i < CONSOLE_FORM_SIZE; i++) {
    width += console_count_characters(form->parts[i]);
  }
  return width;
}

/** {@inheritdoc} */
void console_form_write(FILE *stream, const struct console_form *form) {
  for (size_t i = 0; i < CONSOLE_FORM_SIZE; i++) {
    size_t length = strlen(form->parts[i]);
    console_write_text(stream, form->parts[i], length);
  }
}
