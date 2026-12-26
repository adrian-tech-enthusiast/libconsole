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
   * Where the search for the next argument without a name starts in the
   * command's list.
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
  refuse(parser, kind, text, NULL);
  parser->refusal->text_length = length;
  return 1;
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
  if (console_is_text(text, length, CONSOLE_HELP_OPTION) != 0) {
    return refuse_option(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
  }
  struct console_closest closest;
  console_closest_start(&closest, text, length);
  for (size_t i = 0; i < parser->command->items.count; i++) {
    const struct console_item *item = parser->command->items.elements[i];
    if (item->is_argument == 0) {
      console_closest_compare(&closest, item->name);
    }
  }
  console_closest_compare(&closest, CONSOLE_HELP_NAME);
  console_closest_compare(&closest, CONSOLE_QUIET_NAME);
  console_closest_compare(&closest, CONSOLE_VERBOSE_NAME);
  // Its return is always 1; the refusal is recorded in parser->refusal, and this function returns 1 after adding the closest name.
  (void)refuse_option(parser, CONSOLE_REFUSAL_UNKNOWN_OPTION, text, length);
  parser->refusal->closest_name = closest.name;
  return 1;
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
  int is_quiet = console_is_text(text, length, CONSOLE_QUIET_OPTION);
  int is_verbose = console_is_text(text, length, CONSOLE_VERBOSE_OPTION);
  if ((is_quiet == 0) && (is_verbose == 0)) {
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
 *   0 on success; 1 when the value is refused.
 */
static int add_value(struct parser *parser, const struct console_item *item, const char *text) {
  struct console_value *value = &parser->values[parser->value_count];
  if (console_value_read(item, text, value) != 0) {
    return refuse(parser, CONSOLE_REFUSAL_WRONG_VALUE, text, item);
  }
  parser->value_count++;
  return 0;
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
  const struct console_list *items = &parser->command->items;
  const struct console_item *item = NULL;
  while ((item == NULL) && (parser->next_item < items->count)) {
    const struct console_item *next_item = items->elements[parser->next_item];
    if (next_item->is_argument != 0) {
      item = next_item;
    } else {
      parser->next_item++;
    }
  }
  if (item == NULL) {
    return refuse(parser, CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, text, NULL);
  }
  // One that is repeated takes all the rest.
  if (console_is_repeated(item->use) == 0) {
    parser->next_item++;
  }
  return add_value(parser, item, text);
}

/**
 * Keep a flag.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const struct console_item *flag
 *   The flag.
 * @param const char *text
 *   The argument that holds it.
 */
static void add_flag(struct parser *parser, const struct console_item *flag, const char *text) {
  struct console_value *value = &parser->values[parser->value_count];
  value->item = flag;
  value->text = text;
  value->number = 0;
  value->decimal = 0;
  parser->value_count++;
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
  const char *value_text = (text[length] == '=') ? (text + length + 1) : NULL;
  const struct console_item *item = NULL;
  // The name follows two hyphens. One hyphen alone names no option.
  if (text[1] == '-') {
    item = console_find_item(parser->command, text + 2, length - 2);
  }
  if ((item == NULL) || (item->is_argument != 0)) {
    return read_library_option(parser, text, length);
  }
  if (item->kind == CONSOLE_ITEM_FLAG) {
    if (value_text != NULL) {
      return refuse_option(parser, CONSOLE_REFUSAL_FLAG_VALUE, text, length);
    }
    add_flag(parser, item, text);
    return 0;
  }
  if ((value_text == NULL) && (parser->position < parser->argument_count)) {
    const char *next_text = parser->arguments[parser->position];
    // The next option isn't a value: the value was forgotten.
    if (strncmp(next_text, "--", 2) != 0) {
      value_text = next_text;
      parser->position++;
    }
  }
  if (value_text == NULL) {
    return refuse(parser, CONSOLE_REFUSAL_NO_VALUE, NULL, item);
  }
  return add_value(parser, item, value_text);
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
  int is_option_possible = 1;
  int status = 0;
  while ((parser->position < parser->argument_count) && (status == 0)) {
    const char *text = parser->arguments[parser->position];
    parser->position++;
    // One hyphen alone is an argument: many programs take it for stdin (POSIX, section
    // 12.2, guideline 13).
    int is_option = (is_option_possible != 0) && (text[0] == '-') && (text[1] != '\0');
    if (is_option == 0) {
      status = read_argument(parser, text);
    } else if (strcmp(text, "--") == 0) {
      // Guideline 10: what follows are arguments.
      is_option_possible = 0;
    } else {
      status = read_option(parser, text);
    }
  }
  return status;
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
  for (size_t i = 0; i <= item_count; i++) {
    input->starts[i] = 0;
  }
  // How many values each item has, one place further than the item.
  for (size_t i = 0; i < parser->value_count; i++) {
    input->starts[parser->values[i].item->index + 1]++;
  }
  // Where each item's values start: after those of the items before it.
  for (size_t i = 0; i < item_count; i++) {
    input->starts[i + 1] += input->starts[i];
  }
  // From the last value to the first, each goes to the end of its group. What
  // stands in starts[i + 1] is then where the group of item i starts.
  for (size_t i = parser->value_count; i > 0; i--) {
    const struct console_value *value = &parser->values[i - 1];
    input->starts[value->item->index + 1]--;
    input->values[input->starts[value->item->index + 1]] = *value;
  }
  // So each start moves one place back, and the end of the last group follows.
  for (size_t i = 0; i < item_count; i++) {
    input->starts[i] = input->starts[i + 1];
  }
  input->starts[item_count] = parser->value_count;
}

/**
 * Look for what must be given and isn't.
 *
 * @param struct parser *parser
 *   The parser.
 * @param const struct console_input *input
 *   The values.
 *
 * @return int
 *   0 when nothing is missing; 1 when the command line is refused.
 */
static int check_missing(struct parser *parser, const struct console_input *input) {
  const struct console_list *items = &parser->command->items;
  for (size_t i = 0; i < items->count; i++) {
    const struct console_item *item = items->elements[i];
    int is_required = console_is_required(item->use);
    int is_given = (input->starts[i + 1] > input->starts[i]);
    if ((is_required != 0) && (is_given == 0)) {
      return refuse(parser, CONSOLE_REFUSAL_MISSING, NULL, item);
    }
  }
  for (size_t i = 0; i < items->count; i++) {
    const struct console_item *item = items->elements[i];
    int is_given = (input->starts[i + 1] > input->starts[i]);
    if ((item->needed_item != NULL) && (is_given != 0)) {
      size_t needed_index = item->needed_item->index;
      if (input->starts[needed_index + 1] == input->starts[needed_index]) {
        return refuse(parser, CONSOLE_REFUSAL_NEED, NULL, item);
      }
    }
  }
  return 0;
}

/** {@inheritdoc} */
enum console_parse_result console_parse(const struct console_command *command, char *const *arguments, size_t argument_count, struct console_input *input, struct console_refusal *refusal) {
  struct parser parser = {.command = command, .arguments = arguments, .argument_count = argument_count, .refusal = refusal};
  // What is shown now: a run inside a run keeps what the outer one shows.
  parser.lowest_level = command->console->screen.destination.lowest_level;
  // One more than there can be, because no block has room for nothing.
  size_t value_room = argument_count + 1;
  parser.values = allocator_allocate(value_room, sizeof(struct console_value));
  input->command = command;
  input->values = allocator_allocate(value_room, sizeof(struct console_value));
  input->starts = allocator_allocate(command->items.count + 1, sizeof(size_t));
  enum console_parse_result result = CONSOLE_PARSE_DONE;
  if ((parser.values == NULL) || (input->values == NULL) || (input->starts == NULL)) {
    result = CONSOLE_PARSE_NO_MEMORY;
  } else if (read_all(&parser) != 0) {
    result = CONSOLE_PARSE_REFUSED;
  } else {
    group_values(&parser, input);
    if (check_missing(&parser, input) != 0) {
      result = CONSOLE_PARSE_REFUSED;
    }
  }
  input->lowest_level = parser.lowest_level;
  allocator_free(parser.values);
  if (result != CONSOLE_PARSE_DONE) {
    console_input_clear(input);
  }
  return result;
}

/** {@inheritdoc} */
void console_input_clear(struct console_input *input) {
  allocator_free(input->values);
  allocator_free(input->starts);
  input->values = NULL;
  input->starts = NULL;
}
