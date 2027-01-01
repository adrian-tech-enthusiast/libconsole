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
 * The photos of "resize".
 */
static const struct console_argument photo_argument = {
  .name = "photo",
  .description = "the photos to copy",
  .use = CONSOLE_AT_LEAST_ONCE,
};

/**
 * A whole number that has to be given.
 */
static const struct console_option width_option = {
  .name = "width",
  .value_name = "n",
  .description = "the width in pixels",
  .use = CONSOLE_REQUIRED,
};

/**
 * A decimal number with a default.
 */
static const struct console_option quality_option = {
  .name = "quality",
  .value_name = "x",
  .description = "how much detail is kept",
  .default_value = "0.9",
};

/**
 * A word of a list, with a default.
 */
static const struct console_option format_option = {
  .name = "format",
  .value_name = "name",
  .description = "how the copies are stored",
  .default_value = "jpeg",
};

/**
 * A text that can be repeated.
 */
static const struct console_option tag_option = {
  .name = "tag",
  .value_name = "text",
  .description = "a word to write into each copy",
  .use = CONSOLE_REPEATED,
};

/**
 * A whole number that needs another option.
 */
static const struct console_option tag_size_option = {
  .name = "tag-size",
  .value_name = "n",
  .description = "the height of the words in pixels",
  .needs = "tag",
};

/**
 * A flag.
 */
static const struct console_option force_flag = {
  .name = "force",
  .description = "replaces copies that are already there",
};

/**
 * A whole number without a limit.
 */
static const struct console_option depth_option = {
  .name = "depth",
  .value_name = "n",
  .description = "how many folders deep",
};

/**
 * The folder of "list".
 */
static const struct console_argument folder_argument = {
  .name = "folder",
  .description = "where the photos are",
  .use = CONSOLE_REQUIRED,
};

/**
 * A whole number that can be repeated.
 */
static const struct console_option skip_option = {
  .name = "skip",
  .value_name = "n",
  .description = "photos with this rating",
  .use = CONSOLE_REPEATED,
};

/**
 * A word of a list as an argument, with a default.
 */
static const struct console_argument order_argument = {
  .name = "order",
  .description = "what comes first",
  .default_value = "name",
};

/**
 * A decimal number that can be below 0.
 */
static const struct console_option shift_option = {
  .name = "shift",
  .value_name = "hours",
  .description = "added to each time",
};

/**
 * A decimal number that can be repeated, without a limit.
 */
static const struct console_option scale_option = {
  .name = "scale",
  .value_name = "x",
  .description = "sizes to show",
  .use = CONSOLE_REPEATED,
};

/**
 * A word of a list that can be repeated, and that needs a flag.
 */
static const struct console_option kind_option = {
  .name = "kind",
  .value_name = "name",
  .description = "which photos",
  .use = CONSOLE_REPEATED,
  .needs = "all",
};

/**
 * A flag that another option needs.
 */
static const struct console_option all_flag = {
  .name = "all",
  .description = "also shows hidden photos",
};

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
 * @param const struct console_option *flag
 *   The flag.
 */
static void see_flag(struct sample_record *record, const struct console_input *input, const struct console_option *flag) {
  size_t count = console_input_count(input, flag);
  if (count > 0) {
    see_name(record, flag->name, count);
  }
}

/**
 * Write down the texts of an option or argument, or its default.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const char *name
 *   The name of the option or argument.
 * @param const char *const *texts
 *   Its first texts, one for each time it was given, and MAX_SHOWN_COUNT at most.
 * @param size_t count
 *   How many times it was given.
 * @param const char *last_text
 *   The text that counts; NULL when it has none.
 */
static void see_texts(struct sample_record *record, const char *name, const char *const *texts, size_t count, const char *last_text) {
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
    see(record, (i > 0) ? "," : "");
    see(record, texts[i]);
  }
}

/**
 * Write down an option that takes a text or a word of a list, with all its values.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 */
static void see_text(struct sample_record *record, const struct console_input *input, const struct console_option *option) {
  const char *texts[MAX_SHOWN_COUNT];
  for (size_t i = 0; i < MAX_SHOWN_COUNT; i++) {
    texts[i] = console_input_text_at(input, option, i);
  }
  size_t count = console_input_count(input, option);
  const char *last_text = console_input_text(input, option);
  see_texts(record, option->name, texts, count, last_text);

  // The last value is the one that counts, and there is none after it.
  const char *text_at_end = (count == 0) ? last_text : console_input_text_at(input, option, count - 1);
  const char *text_after_end = console_input_text_at(input, option, count);
  record->has_wrong_value |= text_at_end != last_text || text_after_end != NULL;
}

/**
 * Write down an argument, with all its values.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_argument *argument
 *   The argument.
 */
static void see_argument(struct sample_record *record, const struct console_input *input, const struct console_argument *argument) {
  const char *texts[MAX_SHOWN_COUNT];
  for (size_t i = 0; i < MAX_SHOWN_COUNT; i++) {
    texts[i] = console_input_argument_at(input, argument, i);
  }
  size_t count = console_input_argument_count(input, argument);
  const char *last_text = console_input_argument(input, argument);
  see_texts(record, argument->name, texts, count, last_text);

  // The same as for an option.
  const char *text_at_end = (count == 0) ? last_text : console_input_argument_at(input, argument, count - 1);
  const char *text_after_end = console_input_argument_at(input, argument, count);
  record->has_wrong_value |= text_at_end != last_text || text_after_end != NULL;
}

/**
 * Write down a whole number, with all its values.
 *
 * @param struct sample_record *record
 *   The record.
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 * @param uint64_t minimum
 *   The smallest number it takes.
 * @param uint64_t maximum
 *   The largest number it takes.
 */
static void see_number(struct sample_record *record, const struct console_input *input, const struct console_option *option, uint64_t minimum, uint64_t maximum) {
  size_t count = console_input_count(input, option);
  if (count == 0) {
    return;
  }
  see_name(record, option->name, count);
  for (size_t i = 0; i < count; i++) {
    uint64_t number = console_input_number_at(input, option, i);
    record->has_wrong_value |= number < minimum || number > maximum;
    if (i < MAX_SHOWN_COUNT) {
      char text[32];
      snprintf(text, sizeof(text), "%s%" PRIu64, (i > 0) ? "," : "=", number);
      see(record, text);
    }
  }
  uint64_t last_number = console_input_number(input, option);
  uint64_t number_at_end = console_input_number_at(input, option, count - 1);
  uint64_t number_after_end = console_input_number_at(input, option, count);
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
 * @param const struct console_option *option
 *   The option.
 * @param size_t count
 *   How many times it is given, at least 1.
 *
 * @return bool
 *   true when the last place has the value that counts, and the one after it has 0;
 *   otherwise false.
 */
static bool is_decimal_end_right(const struct console_input *input, const struct console_option *option, size_t count) {
  double last_number = console_input_decimal(input, option);
  double number_at_end = console_input_decimal_at(input, option, count - 1);
  double number_after_end = console_input_decimal_at(input, option, count);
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
 * @param const struct console_option *option
 *   The option.
 * @param double minimum
 *   The smallest number it takes.
 * @param double maximum
 *   The largest number it takes.
 */
static void see_decimal(struct sample_record *record, const struct console_input *input, const struct console_option *option, double minimum, double maximum) {
  size_t count = console_input_count(input, option);
  if (count == 0) {
    double default_number = console_input_decimal(input, option);
    see_default_decimal(record, option->name, default_number);
    return;
  }
  see_name(record, option->name, count);
  for (size_t i = 0; i < count; i++) {
    double number = console_input_decimal_at(input, option, i);
    record->has_wrong_value |= !isfinite(number) || number < minimum || number > maximum;
    if (i < MAX_SHOWN_COUNT) {
      char text[32];
      (void)snprintf(text, sizeof(text), "%s%g", (i > 0) ? "," : "=", number); // It always fits.
      see(record, text);
    }
  }
  record->has_wrong_value |= !is_decimal_end_right(input, option, count);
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
  see_argument(record, input, &photo_argument);
  see_number(record, input, &width_option, 1, 20000);
  see_decimal(record, input, &quality_option, 0, 1);
  see_text(record, input, &format_option);
  see_text(record, input, &tag_option);
  see_number(record, input, &tag_size_option, 1, UINT64_MAX);
  see_flag(record, input, &force_flag);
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
  see_argument(record, input, &folder_argument);
  see_argument(record, input, &order_argument);
  see_number(record, input, &depth_option, 0, UINT64_MAX);
  see_number(record, input, &skip_option, 0, 9);
  see_decimal(record, input, &shift_option, -0.5, HUGE_VAL);
  see_decimal(record, input, &scale_option, -HUGE_VAL, HUGE_VAL);
  see_text(record, input, &kind_option);
  see_flag(record, input, &all_flag);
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
  const char *const formats[] = {"jpeg", "png", "webp", NULL};
  struct console_command *resize = console_add_command(console, "resize", "writes smaller copies of photos", run_resize, record);
  console_add_argument(resize, &photo_argument);
  console_add_number_option(resize, &width_option, 1, 20000);
  console_add_decimal_option(resize, &quality_option, 0, 1);
  console_add_choice_option(resize, &format_option, formats);
  console_add_text_option(resize, &tag_option);
  console_add_number_option(resize, &tag_size_option, 1, UINT64_MAX);
  console_add_flag(resize, &force_flag);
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
  const char *const kinds[] = {"jpeg", "png", "webp", NULL};
  const char *const orders[] = {"name", "size", NULL};
  struct console_command *list = console_add_command(console, "list", "shows the photos of a folder", run_list, record);
  console_add_number_option(list, &depth_option, 0, UINT64_MAX);
  console_add_argument(list, &folder_argument);
  console_add_number_option(list, &skip_option, 0, 9);
  console_add_choice_argument(list, &order_argument, orders);
  console_add_decimal_option(list, &shift_option, -0.5, HUGE_VAL);
  console_add_decimal_option(list, &scale_option, -HUGE_VAL, HUGE_VAL);
  console_add_choice_option(list, &kind_option, kinds);
  console_add_flag(list, &all_flag);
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
