/**
 * @file parse.c
 * @brief Turn a command line into the values that a command gets.
 */

#include <string.h>
#include <allocator.h>
#include "closest.h"
#include "describe.h"
#include "parse.h"
#include "text.h"
#include "value.h"

/**
 * A command line while it is read.
 */
struct parser {

  /**
   * The command.
   *
   * @var const struct console_command *command.
   */
  const struct console_command *command;

  /**
   * What follows the command's name.
   *
   * @var char *const *arguments.
   */
  char *const *arguments;

  /**
   * The number of arguments.
   *
   * @var size_t argument_count.
   */
  size_t argument_count;

  /**
   * The next argument to read.
   *
   * @var size_t position.
   */
  size_t position;

  /**
   * 1 behind "--": what follows are arguments, whatever they look like (POSIX, section
   * 12.2, guideline 10). Otherwise 0.
   *
   * @var int are_options_over.
   */
  int are_options_over;

  /**
   * The values so far, in the order they were given. There is room for one from
   * each argument.
   *
   * @var struct console_value *values.
   */
  struct console_value *values;

  /**
   * The number of values so far.
   *
   * @var size_t value_count.
   */
  size_t value_count;

  /**
   * The place in the command's list from which the next argument without a name is
   * searched.
   *
   * @var size_t next_item.
   */
  size_t next_item;

  /**
   * The reason when the command line is refused.
   *
   * @var struct console_refusal *refusal.
   */
  struct console_refusal *refusal;

  /**
   * The least important message to show, by the last --quiet or --verbose so far.
   *
   * @var enum logger_level lowest_level.
   */
  enum logger_level lowest_level;

  /**
   * 1 when a value couldn't be read because there is no memory left: the command line
   * isn't refused then. Otherwise 0.
   *
   * @var int is_memory_missing.
   */
  int is_memory_missing;
};

/**
 * Refuse the command line.
 *
 * @param struct parser *parser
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
static int refuse(struct parser *parser, enum console_refusal_kind kind, const char *text, const struct console_item *item) {
  parser->refusal->kind = kind;
  parser->refusal->text = text;
  parser->refusal->text_length = (text == NULL) ? 0 : strlen(text);
  parser->refusal->item = item;
  parser->refusal->value_status = CONSOLE_VALUE_READ;
  parser->refusal->closest_name = NULL;
  return 1;
}

/**
 * Refuse an option because of its name.
 *
 * @param struct parser *parser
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
static int refuse_option(struct parser *parser, enum console_refusal_kind kind, const char *text, size_t length) {
  int status = refuse(parser, kind, text, NULL);
  parser->refusal->text_length = length;
  return status;
}

/**
 * Find the option that the user probably meant, among those of the command and those that
 * every command has.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *text
 *   What the user wrote, with the hyphens.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The name without hyphens; NULL when none is close.
 */
static const char* find_closest_option(const struct console_command *command, const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->role == CONSOLE_ROLE_OPTION) {
      console_internal_closest_compare(&closest, item->name);
    }
  }
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  console_internal_closest_compare(&closest, CONSOLE_QUIET_NAME);
  console_internal_closest_compare(&closest, CONSOLE_VERBOSE_NAME);
  return closest.name;
}

/**
 * Refuse an option that isn't described.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return int
 *   1.
 */
static int refuse_unknown_option(struct parser *parser, const char *text, size_t length) {
  // Without a value it was answered before the first argument was read.
  if (console_internal_is_text(text, length, CONSOLE_HELP_OPTION)) {
    return refuse_option(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }
  if (console_internal_is_text(text, length, CONSOLE_VERSION_OPTION)) {
    return refuse_option(parser, CONSOLE_REFUSAL_LATE_OPTION, text, length);
  }
  int status = refuse_option(parser, CONSOLE_REFUSAL_UNKNOWN_OPTION, text, length);
  parser->refusal->closest_name = find_closest_option(parser->command, text, length);
  return status;
}

/**
 * Read an option that the command doesn't describe: one that every command has, or
 * one that is refused.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_library_option(struct parser *parser, const char *text, size_t length) {
  int is_quiet = console_internal_is_text(text, length, CONSOLE_QUIET_OPTION);
  int is_verbose = console_internal_is_text(text, length, CONSOLE_VERBOSE_OPTION);
  if (is_quiet == 0 && is_verbose == 0) {
    return refuse_unknown_option(parser, text, length);
  }
  if (text[length] == '=') {
    return refuse_option(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }
  parser->lowest_level = (is_quiet != 0) ? LOGGER_ERROR : LOGGER_DEBUG;
  return 0;
}

/**
 * Check a value, and keep it.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const struct console_item *item
 *   The option or argument; not a flag.
 * @param const char *text
 *   The value as it was written.
 *
 * @return int
 *   0 on success; 1 when the value is refused, or there is no memory left to read it.
 */
static int add_value(struct parser *parser, const struct console_item *item, const char *text) {
  struct console_value *value = &parser->values[parser->value_count];
  enum console_value_status value_status = console_internal_value_read(item, text, value);
  if (value_status == CONSOLE_VALUE_NO_MEMORY) {
    parser->is_memory_missing = 1;
    return 1;
  }
  if (value_status != CONSOLE_VALUE_READ) {
    int status = refuse(parser, CONSOLE_REFUSAL_WRONG_VALUE, text, item);
    parser->refusal->value_status = value_status;
    return status;
  }
  parser->value_count++;
  return 0;
}

/**
 * Find the argument that the next text without a name in front of it belongs to.
 *
 * @param const struct parser *parser
 *   The parser.
 *
 * @return const struct console_item*
 *   The argument; NULL when the command takes no more.
 */
static const struct console_item* find_next_argument(const struct parser *parser) {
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
 * @param struct parser *parser
 *   The parser.
 * @param const char *text
 *   The argument.
 *
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_argument(struct parser *parser, const char *text) {
  const struct console_item *argument = find_next_argument(parser);
  if (argument == NULL) {
    return refuse(parser, CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, text, NULL);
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
 * @param struct parser *parser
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
static int read_flag(struct parser *parser, const struct console_item *flag, const char *text, size_t length) {
  if (text[length] == '=') {
    return refuse_option(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }
  parser->values[parser->value_count] = (struct console_value){.item = flag, .text = text};
  parser->value_count++;
  return 0;
}

/**
 * Take the value of an option: what stands behind its "=", or the next argument.
 *
 * @param struct parser *parser
 *   The parser, whose next argument is the one after the option.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return const char*
 *   The value; NULL when there is none.
 */
static const char* take_value_text(struct parser *parser, const char *text, size_t length) {
  if (text[length] == '=') {
    return text + length + 1;
  }
  if (parser->position == parser->argument_count) {
    return NULL;
  }
  const char *next_text = parser->arguments[parser->position];
  // The next option isn't a value: the value was forgotten.
  if (strncmp(next_text, "--", 2) == 0) {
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
 * @param struct parser *parser
 *   The parser, whose next argument is the one after the option.
 * @param const char *text
 *   The argument that holds the option's name.
 *
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_option(struct parser *parser, const char *text) {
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
    return refuse(parser, CONSOLE_REFUSAL_NO_VALUE, NULL, option);
  }
  return add_value(parser, option, value_text);
}

/**
 * Read one argument of the command line.
 *
 * @param struct parser *parser
 *   The parser, whose next argument is the one after this.
 * @param const char *text
 *   The argument.
 *
 * @return int
 *   0 on success; 1 when it is refused.
 */
static int read_one(struct parser *parser, const char *text) {
  if (parser->are_options_over != 0 || !console_internal_is_option(text)) {
    return read_argument(parser, text);
  }
  if (strcmp(text, "--") == 0) {
    parser->are_options_over = 1;
    return 0;
  }
  return read_option(parser, text);
}

/**
 * Read every argument.
 *
 * @param struct parser *parser
 *   The parser, at its first argument.
 *
 * @return int
 *   0 on success; 1 when one is refused.
 */
static int read_all(struct parser *parser) {
  while (parser->position < parser->argument_count) {
    const char *text = parser->arguments[parser->position];
    parser->position++;
    if (read_one(parser, text) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Copy the values of one option or argument, in the order they were given.
 *
 * It looks at every value, also at those of the others. A command line is read once, so
 * that costs nothing that a user notices, not even with 100,000 files.
 *
 * @param const struct parser *parser
 *   The parser, which has read every argument.
 * @param size_t item_index
 *   The place of the option or argument in the command's list.
 * @param struct console_value *values
 *   Receives the values.
 *
 * @return size_t
 *   The number of values.
 */
static size_t copy_values_of(const struct parser *parser, size_t item_index, struct console_value *values) {
  size_t count = 0;
  for (size_t i = 0; i < parser->value_count; i++) {
    if (parser->values[i].item->index == item_index) {
      values[count] = parser->values[i];
      count++;
    }
  }
  return count;
}

/**
 * Put the values in groups, one for each option or argument, and keep the order
 * inside a group (POSIX, section 12.2, guideline 11).
 *
 * @param const struct parser *parser
 *   The parser, which has read every argument.
 * @param struct console_input *input
 *   Receives the values. Its blocks are allocated.
 */
static void group_values(const struct parser *parser, struct console_input *input) {
  size_t item_count = parser->command->items.count;
  size_t value_count = 0;
  for (size_t i = 0; i < item_count; i++) {
    input->starts[i] = value_count;
    value_count += copy_values_of(parser, i, &input->values[value_count]);
  }
  input->starts[item_count] = value_count;
}

/** {@inheritdoc} */
size_t console_internal_count_values(const struct console_input *input, const struct console_item *item) {
  return input->starts[item->index + 1] - input->starts[item->index];
}

/**
 * Check that everything is given that must be.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const struct console_input *input
 *   The values.
 *
 * @return int
 *   0 when it is; 1 when the command line is refused.
 */
static int check_required(struct parser *parser, const struct console_input *input) {
  const struct console_list *items = &parser->command->items;
  for (size_t i = 0; i < items->count; i++) {
    const struct console_item *item = items->elements[i];
    if (console_internal_is_required(item->use) && console_internal_count_values(input, item) == 0) {
      return refuse(parser, CONSOLE_REFUSAL_MISSING, NULL, item);
    }
  }
  return 0;
}

/**
 * Tell whether an option is given without the one it needs.
 *
 * @param const struct console_input *input
 *   The values.
 * @param const struct console_item *option
 *   The option.
 *
 * @return int
 *   1 when the other one is missing; otherwise 0.
 */
static int is_need_missing(const struct console_input *input, const struct console_item *option) {
  if (option->needed_item == NULL || console_internal_count_values(input, option) == 0) {
    return 0;
  }
  return console_internal_count_values(input, option->needed_item) == 0;
}

/**
 * Check that each option comes with the one it needs.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const struct console_input *input
 *   The values.
 *
 * @return int
 *   0 when it does; 1 when the command line is refused.
 */
static int check_needs(struct parser *parser, const struct console_input *input) {
  const struct console_list *items = &parser->command->items;
  for (size_t i = 0; i < items->count; i++) {
    const struct console_item *item = items->elements[i];
    if (is_need_missing(input, item)) {
      return refuse(parser, CONSOLE_REFUSAL_NEED, NULL, item);
    }
  }
  return 0;
}

/**
 * Give a parser and an input the room for every value there can be.
 *
 * @param struct parser *parser
 *   The parser.
 * @param struct console_input *input
 *   The input.
 *
 * @return int
 *   0 on success. 1 when there is no memory left; the caller frees what there is.
 */
static int allocate_values(struct parser *parser, struct console_input *input) {
  // One more than there can be, because no block has room for nothing.
  size_t value_room = parser->argument_count + 1;
  parser->values = allocator_allocate(value_room, sizeof(*parser->values));
  input->values = allocator_allocate(value_room, sizeof(*input->values));
  input->starts = allocator_allocate(parser->command->items.count + 1, sizeof(*input->starts));
  if (parser->values == NULL || input->values == NULL || input->starts == NULL) {
    return 1;
  }
  return 0;
}

/**
 * Read the command line, and check it as a whole.
 *
 * @param struct parser *parser
 *   The parser, at its first argument and with its room for values.
 * @param struct console_input *input
 *   Receives the values. Its blocks are allocated.
 *
 * @return enum console_parse_result
 *   What the command line is.
 */
static enum console_parse_result parse_arguments(struct parser *parser, struct console_input *input) {
  if (read_all(parser) != 0) {
    return (parser->is_memory_missing != 0) ? CONSOLE_PARSE_NO_MEMORY : CONSOLE_PARSE_REFUSED;
  }
  group_values(parser, input);
  if (check_required(parser, input) != 0 || check_needs(parser, input) != 0) {
    return CONSOLE_PARSE_REFUSED;
  }
  return CONSOLE_PARSE_DONE;
}

/** {@inheritdoc} */
enum console_parse_result console_internal_parse(const struct console_command *command, char *const *arguments, size_t argument_count, struct console_input *input, struct console_refusal *refusal) {
  struct parser parser = {.command = command, .arguments = arguments, .argument_count = argument_count, .refusal = refusal};
  // What is shown now: a run inside a run keeps what the outer one shows.
  parser.lowest_level = command->console->screen.destination.lowest_level;
  *input = (struct console_input){.command = command};
  enum console_parse_result result = CONSOLE_PARSE_NO_MEMORY;
  if (allocate_values(&parser, input) == 0) {
    result = parse_arguments(&parser, input);
  }
  input->lowest_level = parser.lowest_level;
  allocator_free(parser.values);
  if (result != CONSOLE_PARSE_DONE) {
    console_internal_input_clear(input);
  }
  return result;
}

/** {@inheritdoc} */
void console_internal_input_clear(struct console_input *input) {
  allocator_free(input->values);
  allocator_free(input->starts);
  input->values = NULL;
  input->starts = NULL;
}
