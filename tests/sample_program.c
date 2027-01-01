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
 * @file sample_program.c
 * @brief A program with two commands, for the tests of the command line and of the help.
 */

#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "capture.h"
#include "sample_program.h"

/**
 * The most values of one option that are written down.
 */
#define MAX_SHOWN_COUNT 8

/**
 * Add a text to what a command saw. What doesn't fit is left out, and the
 * comparison then fails.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const char *text
 *   The text.
 */
static void see(struct sample_record *record, const char *text) {
  append_text(record->seen, sizeof(record->seen), text);
}

/**
 * Write down the name of an option or argument, and how many times it is given.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const char *name
 *   The name.
 * @param size_t count
 *   How many times.
 */
static void see_name(struct sample_record *record, const char *name, size_t count) {
  char text[96];
  snprintf(text, sizeof(text), " %s[%zu]", name, count);
  see(record, text);
}

/**
 * Write down a flag.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The flag's name.
 */
static void see_flag(struct sample_record *record, const struct console_input *input, const char *name) {
  size_t count = console_input_count(input, name);
  if (count > 0) {
    see_name(record, name, count);
  }
}

/**
 * Write down a text, a choice or an argument, with all its values.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The name.
 */
static void see_text(struct sample_record *record, const struct console_input *input, const char *name) {
  size_t count = console_input_count(input, name);
  const char *last_text = console_input_text(input, name);
  if (last_text == NULL) {
    return;
  }
  see_name(record, name, count);
  see(record, "=");
  if (count == 0) {
    see(record, last_text);
    return;
  }
  for (size_t i = 0; i < count && i < MAX_SHOWN_COUNT; i++) {
    const char *text = console_input_text_at(input, name, i);
    see(record, (i > 0) ? "," : "");
    see(record, text);
  }

  // The last value is the one that counts, and there is none after it.
  const char *text_at_end = console_input_text_at(input, name, count - 1);
  const char *text_after_end = console_input_text_at(input, name, count);
  record->has_wrong_value |= text_at_end != last_text || text_after_end != NULL;
}

/**
 * Write down a whole number, with all its values.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The option's name.
 * @param uint64_t minimum
 *   The smallest number it takes.
 * @param uint64_t maximum
 *   The largest number it takes.
 */
static void see_number(struct sample_record *record, const struct console_input *input, const char *name, uint64_t minimum, uint64_t maximum) {
  size_t count = console_input_count(input, name);
  if (count == 0) {
    return;
  }
  see_name(record, name, count);
  for (size_t i = 0; i < count; i++) {
    uint64_t number = console_input_number_at(input, name, i);
    record->has_wrong_value |= number < minimum || number > maximum;
    if (i < MAX_SHOWN_COUNT) {
      char text[32];
      snprintf(text, sizeof(text), "%s%" PRIu64, (i > 0) ? "," : "=", number);
      see(record, text);
    }
  }
  uint64_t last_number = console_input_number(input, name);
  uint64_t number_at_end = console_input_number_at(input, name, count - 1);
  uint64_t number_after_end = console_input_number_at(input, name, count);
  record->has_wrong_value |= number_at_end != last_number || number_after_end != 0;
}

/**
 * Write down the default of a decimal number. A default of 0 or below isn't written.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const char *name
 *   The option's name.
 * @param double number
 *   The default; 0 when there is none.
 */
static void see_default_decimal(struct sample_record *record, const char *name, double number) {
  if (number <= 0) {
    return;
  }
  char text[32];
  (void)snprintf(text, sizeof(text), "=%g", number); // It always fits.
  see_name(record, name, 0);
  see(record, text);
}

/**
 * Compare the last value of a decimal option with the two places at the end of its list.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The option's name.
 * @param size_t count
 *   How many times it is given, at least 1.
 *
 * @return bool
 *   true when the last place has the value that counts, and the one after it has 0;
 *   otherwise false.
 */
static bool is_decimal_end_right(const struct console_input *input, const char *name, size_t count) {
  double last_number = console_input_decimal(input, name);
  double number_at_end = console_input_decimal_at(input, name, count - 1);
  double number_after_end = console_input_decimal_at(input, name, count);
  bool is_last = number_at_end <= last_number && number_at_end >= last_number;
  bool is_nothing_behind = number_after_end <= 0 && number_after_end >= 0;
  return is_last && is_nothing_behind;
}

/**
 * Write down a decimal number, with all its values, or its default.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const char *name
 *   The option's name.
 * @param double minimum
 *   The smallest number it takes.
 * @param double maximum
 *   The largest number it takes.
 */
static void see_decimal(struct sample_record *record, const struct console_input *input, const char *name, double minimum, double maximum) {
  size_t count = console_input_count(input, name);
  if (count == 0) {
    double default_number = console_input_decimal(input, name);
    see_default_decimal(record, name, default_number);
    return;
  }
  see_name(record, name, count);
  for (size_t i = 0; i < count; i++) {
    double number = console_input_decimal_at(input, name, i);
    record->has_wrong_value |= !isfinite(number) || number < minimum || number > maximum;
    if (i < MAX_SHOWN_COUNT) {
      char text[32];
      (void)snprintf(text, sizeof(text), "%s%g", (i > 0) ? "," : "=", number); // It always fits.
      see(record, text);
    }
  }
  record->has_wrong_value |= !is_decimal_end_right(input, name, count);
}

/**
 * Start to write down what a command sees.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const char *name
 *   The command's name.
 */
static void see_command(struct sample_record *record, const char *name) {
  record->run_count++;
  record->seen[0] = '\0';
  see(record, name);
}

/**
 * Write down what "resize" gets.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   The record.
 *
 * @return enum console_exit_code
 *   What the record says.
 */
static enum console_exit_code run_resize(struct console *console, const struct console_input *input, void *context) {
  struct sample_record *record = context;
  record->has_wrong_value |= (console == NULL);
  see_command(record, "resize");
  see_text(record, input, "photo");
  see_number(record, input, "width", 1, 20000);
  see_decimal(record, input, "quality", 0, 1);
  see_text(record, input, "format");
  see_text(record, input, "tag");
  see_number(record, input, "tag-size", 1, UINT64_MAX);
  see_flag(record, input, "force");
  return record->exit_code;
}

/**
 * Write down what "list" gets.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   The values.
 * @param void *context
 *   The record.
 *
 * @return enum console_exit_code
 *   What the record says.
 */
static enum console_exit_code run_list(struct console *console, const struct console_input *input, void *context) {
  struct sample_record *record = context;
  record->has_wrong_value |= (console == NULL);
  see_command(record, "list");
  see_text(record, input, "folder");
  see_text(record, input, "order");
  see_number(record, input, "depth", 0, UINT64_MAX);
  see_number(record, input, "skip", 0, 9);
  see_decimal(record, input, "shift", -0.5, HUGE_VAL);
  see_decimal(record, input, "scale", -HUGE_VAL, HUGE_VAL);
  see_text(record, input, "kind");
  see_flag(record, input, "all");
  return record->exit_code;
}

/**
 * Describe the command "resize", which has an option of every kind.
 *
 * @param struct console *console
 *   The console.
 * @param struct sample_record *record
 *   Receives what the command sees.
 */
static void add_resize(struct console *console, struct sample_record *record) {
  const char *const formats[] = {"jpeg", "png", "webp"};
  struct console_command *resize = console_add_command(console, "resize", "writes smaller copies of photos", run_resize, record);
  console_add_argument(resize, &(struct console_argument){.name = "photo", .description = "the photos to copy", .use = CONSOLE_AT_LEAST_ONCE});
  console_add_number_option(resize, &(struct console_option){.name = "width", .value_name = "n", .description = "the width in pixels", .use = CONSOLE_REQUIRED}, 1, 20000);
  console_add_decimal_option(resize, &(struct console_option){.name = "quality", .value_name = "x", .description = "how much detail is kept", .default_value = "0.9"}, 0, 1);
  console_add_choice_option(resize, &(struct console_option){.name = "format", .value_name = "name", .description = "how the copies are stored", .default_value = "jpeg"}, formats, 3);
  console_add_text_option(resize, &(struct console_option){.name = "tag", .value_name = "text", .description = "a word to write into each copy", .use = CONSOLE_REPEATED});
  console_add_number_option(resize, &(struct console_option){.name = "tag-size", .value_name = "n", .description = "the height of the words in pixels", .needs = "tag"}, 1, UINT64_MAX);
  console_add_flag(resize, &(struct console_option){.name = "force", .description = "replaces copies that are already there"});
}

/**
 * Describe the command "list". Its options and arguments are mixed, and it has numbers
 * below 0 and without a limit.
 *
 * @param struct console *console
 *   The console.
 * @param struct sample_record *record
 *   Receives what the command sees.
 */
static void add_list(struct console *console, struct sample_record *record) {
  const char *const kinds[] = {"jpeg", "png", "webp"};
  const char *const orders[] = {"name", "size"};
  struct console_command *list = console_add_command(console, "list", "shows the photos of a folder", run_list, record);
  console_add_number_option(list, &(struct console_option){.name = "depth", .value_name = "n", .description = "how many folders deep"}, 0, UINT64_MAX);
  console_add_argument(list, &(struct console_argument){.name = "folder", .description = "where the photos are", .use = CONSOLE_REQUIRED});
  console_add_number_option(list, &(struct console_option){.name = "skip", .value_name = "n", .description = "photos with this rating", .use = CONSOLE_REPEATED}, 0, 9);
  console_add_choice_argument(list, &(struct console_argument){.name = "order", .description = "what comes first", .default_value = "name"}, orders, 2);
  console_add_decimal_option(list, &(struct console_option){.name = "shift", .value_name = "hours", .description = "added to each time"}, -0.5, HUGE_VAL);
  console_add_decimal_option(list, &(struct console_option){.name = "scale", .value_name = "x", .description = "sizes to show", .use = CONSOLE_REPEATED}, -HUGE_VAL, HUGE_VAL);
  console_add_choice_option(list, &(struct console_option){.name = "kind", .value_name = "name", .description = "which photos", .use = CONSOLE_REPEATED, .needs = "all"}, kinds, 3);
  console_add_flag(list, &(struct console_option){.name = "all", .description = "also shows hidden photos"});
}

/** {@inheritdoc} */
struct console* create_photos_console(void) {
  static const struct console_program program = {.name = "photos", .version = "1.2.0"};
  return console_create(&program);
}

/** {@inheritdoc} */
struct console* create_sample_program(struct sample_record *record) {
  *record = (struct sample_record){.exit_code = CONSOLE_SUCCESS};
  struct console *console = create_photos_console();
  add_resize(console, record);
  add_list(console, record);
  return console;
}

/** {@inheritdoc} */
enum console_exit_code count_run(struct console *console, const struct console_input *input, void *context) {
  (void)console;
  (void)input;
  if (context != NULL) {
    size_t *run_count = context;
    (*run_count)++;
  }
  return CONSOLE_SUCCESS;
}

/** {@inheritdoc} */
const char* find_sample_usage(const char *name) {
  if (strcmp(name, "resize") == 0) {
    return SAMPLE_RESIZE_USAGE;
  }
  if (strcmp(name, "list") == 0) {
    return SAMPLE_LIST_USAGE;
  }
  return SAMPLE_USAGE;
}
