#include <math.h>
#include <string.h>
#include <allocator.h>
#include "describe.h"
#include "output.h"
#include "text.h"
#include "value.h"

/**
 * The letters of a name. The first character is one of them.
 */
#define NAME_LETTERS "abcdefghijklmnopqrstuvwxyz"

/**
 * The characters of a name.
 */
#define NAME_CHARACTERS NAME_LETTERS "0123456789-"

/**
 * What a program says about an option or argument. The texts are the program's.
 */
struct item_description {

  /**
   * What it takes.
   *
   * @var enum console_item_kind kind.
   */
  enum console_item_kind kind;

  /**
   * 1 for an argument; 0 for an option.
   *
   * @var int is_argument.
   */
  int is_argument;

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The word for its value. A flag and an argument have none.
   *
   * @var const char *value_name.
   */
  const char *value_name;

  /**
   * What it does.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How many times it is given.
   *
   * @var enum console_use use.
   */
  enum console_use use;

  /**
   * The smallest whole number.
   *
   * @var uint64_t minimum_number.
   */
  uint64_t minimum_number;

  /**
   * The largest whole number.
   *
   * @var uint64_t maximum_number.
   */
  uint64_t maximum_number;

  /**
   * The smallest decimal number.
   *
   * @var double minimum_decimal.
   */
  double minimum_decimal;

  /**
   * The largest decimal number.
   *
   * @var double maximum_decimal.
   */
  double maximum_decimal;

  /**
   * The words of a choice, choice_count of them.
   *
   * @var const char *const *choices.
   */
  const char *const *choices;

  /**
   * The number of words; 0 for another kind.
   *
   * @var size_t choice_count.
   */
  size_t choice_count;
};

/**
 * The names of the options that the library has itself.
 */
static const char *const library_options[] = {CONSOLE_HELP_NAME, "quiet", "verbose"};

/**
 * Tell whether a text is missing.
 *
 * @param const char *text
 *   The text, or NULL.
 *
 * @return int
 *   1 when it is NULL or empty; otherwise 0.
 */
static int is_missing(const char *text) {
  return (text == NULL) || (text[0] == '\0');
}

/**
 * Tell whether a text can be a name.
 *
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int is_name(const char *text) {
  size_t length = strspn(text, NAME_CHARACTERS);
  if ((text[length] != '\0') || (length > CONSOLE_MAX_NAME_LENGTH)) {
    return 0;
  }
  size_t letter_count = strspn(text, NAME_LETTERS);
  return letter_count > 0;
}

/**
 * Tell whether a name is one of the library's options.
 *
 * @param const char *name
 *   The name.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_library_option(const char *name) {
  size_t option_count = sizeof(library_options) / sizeof(library_options[0]);
  for (size_t i = 0; i < option_count; i++) {
    if (strcmp(library_options[i], name) == 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Add a text to the mistake that the console keeps. What has no room is cut.
 *
 * @param struct console *console
 *   The console.
 * @param const char *text
 *   The text.
 */
static void add_to_mistake(struct console *console, const char *text) {
  console_append_text(console->mistake, sizeof(console->mistake), text);
}

/**
 * Keep a mistake in the description of a command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *text
 *   The mistake.
 */
static void keep_mistake(struct console *console, const char *command_name, const char *text) {
  add_to_mistake(console, "the command '");
  add_to_mistake(console, command_name);
  add_to_mistake(console, "': ");
  add_to_mistake(console, text);
}

/**
 * Keep a mistake about one name of a command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *name
 *   The name that the mistake is about.
 * @param const char *text
 *   What is wrong with it, after the name.
 */
static void keep_name_mistake(struct console *console, const char *command_name, const char *name, const char *text) {
  keep_mistake(console, command_name, "'");
  add_to_mistake(console, name);
  add_to_mistake(console, "' ");
  add_to_mistake(console, text);
}

/**
 * Keep a mistake about one name of a command and a second text.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The name that the mistake is about.
 * @param const char *text
 *   What is wrong with it, between the name and the second text.
 * @param const char *second_text
 *   The second text, which is quoted too.
 */
static void keep_pair_mistake(const struct console_command *command, const char *name, const char *text, const char *second_text) {
  keep_name_mistake(command->console, command->name, name, text);
  add_to_mistake(command->console, " '");
  add_to_mistake(command->console, second_text);
  add_to_mistake(command->console, "'.");
}

/**
 * Keep that there was no memory left for the description.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 */
static void keep_no_memory(struct console *console) {
  add_to_mistake(console, "there is no memory left.");
}

/**
 * Refuse a description that comes while a command runs, because the values of the
 * run belong to the description it started with. It is a mistake of that command,
 * and is reported at once.
 *
 * @param struct console *console
 *   The console.
 *
 * @return int
 *   1 when a command runs; otherwise 0.
 */
static int refuse_late_description(struct console *console) {
  if (console->running_command == NULL) {
    return 0;
  }
  // The longest name has 63 characters, so this always fits.
  char mistake[CONSOLE_MISTAKE_SIZE];
  (void)snprintf(mistake, sizeof(mistake), "the command '%s': it described something while it ran.", console->running_command->name);
  console_write_error(console, mistake);
  console->has_command_mistake = 1;
  return 1;
}

/**
 * Tell whether a command can still be described: it exists, no command runs, and
 * there was no mistake before.
 *
 * @param const struct console_command *command
 *   The command, or NULL.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int can_describe(const struct console_command *command) {
  if (command == NULL) {
    return 0;
  }
  int is_late = refuse_late_description(command->console);
  return (is_late == 0) && (command->console->mistake[0] == '\0');
}

/**
 * Free an option or argument.
 *
 * @param struct console_item *item
 *   The option or argument.
 */
static void destroy_item(struct console_item *item) {
  for (size_t i = 0; i < item->choice_count; i++) {
    allocator_free(item->choices[i]);
  }
  allocator_free(item->choices);
  allocator_free(item->name);
  allocator_free(item->value_name);
  allocator_free(item->description);
  allocator_free(item->default_text);
  allocator_free(item);
}

/**
 * Find an option or argument that must be described already, and keep a mistake
 * when it isn't.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The name, or NULL.
 *
 * @return struct console_item*
 *   The option or argument; NULL after a mistake.
 */
static struct console_item *find_described_item(const struct console_command *command, const char *name) {
  if (name == NULL) {
    keep_mistake(command->console, command->name, "an option or argument has no name.");
    return NULL;
  }
  size_t length = strlen(name);
  struct console_item *item = console_find_item(command, name, length);
  if (item == NULL) {
    keep_name_mistake(command->console, command->name, name, "isn't described.");
  }
  return item;
}

/**
 * Check the name of a new option or argument, and keep a mistake when it is
 * wrong.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The name, or NULL.
 *
 * @return int
 *   0 when it is right; 1 after a mistake.
 */
static int check_item_name(const struct console_command *command, const char *name) {
  struct console *console = command->console;
  if (name == NULL) {
    keep_mistake(console, command->name, "an option or argument has no name.");
    return 1;
  }
  if (is_name(name) == 0) {
    keep_name_mistake(console, command->name, name, "can't be a name.");
    return 1;
  }
  if (is_library_option(name) != 0) {
    keep_mistake(console, command->name, "the name '");
    add_to_mistake(console, name);
    add_to_mistake(console, "' is taken by the library.");
    return 1;
  }
  size_t length = strlen(name);
  if (console_find_item(command, name, length) != NULL) {
    keep_name_mistake(console, command->name, name, "is described twice.");
    return 1;
  }
  return 0;
}

/**
 * Check that a new argument can follow the last one, and keep a mistake when it
 * can't.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const char *name
 *   The new argument's name.
 * @param enum console_use use
 *   How many times it is given.
 *
 * @return int
 *   0 when it can; 1 after a mistake.
 */
static int check_argument_order(const struct console_command *command, const char *name, enum console_use use) {
  const struct console_item *last_argument = NULL;
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->is_argument != 0) {
      last_argument = item;
    }
  }
  if (last_argument == NULL) {
    return 0;
  }
  // A repeated one takes all the rest. After one that may be left out, nobody
  // could tell which of the two was given.
  int is_last_repeated = console_is_repeated(last_argument->use);
  int is_required = console_is_required(use);
  if ((is_last_repeated != 0) || ((is_required != 0) && (last_argument->use == CONSOLE_OPTIONAL))) {
    keep_name_mistake(command->console, command->name, name, "can't follow the argument before it.");
    return 1;
  }
  return 0;
}

/**
 * Tell whether a list of words is right: not empty, and each word there, not
 * empty and different.
 *
 * @param const char *const *choices
 *   The words, or NULL.
 * @param size_t choice_count
 *   The number of words.
 *
 * @return int
 *   1 when it is right; otherwise 0.
 */
static int are_choices(const char *const *choices, size_t choice_count) {
  if ((choices == NULL) || (choice_count == 0)) {
    return 0;
  }
  for (size_t i = 0; i < choice_count; i++) {
    if (is_missing(choices[i]) != 0) {
      return 0;
    }
    for (size_t j = 0; j < i; j++) {
      if (strcmp(choices[i], choices[j]) == 0) {
        return 0;
      }
    }
  }
  return 1;
}

/**
 * Tell whether at least one number lies between the limits of an option.
 *
 * @param const struct item_description *description
 *   The option.
 *
 * @return int
 *   1 when one does, or the option takes no number; otherwise 0.
 */
static int are_limits(const struct item_description *description) {
  if (description->kind == CONSOLE_ITEM_NUMBER) {
    return (description->minimum_number <= description->maximum_number);
  }
  if (description->kind == CONSOLE_ITEM_DECIMAL) {
    // A NAN is neither smaller nor larger than another number. HUGE_VAL is
    // INFINITY as a double, and no number is as large, or as small as -HUGE_VAL.
    int is_ordered = (description->minimum_decimal <= description->maximum_decimal);
    return (is_ordered != 0) && (description->minimum_decimal < HUGE_VAL) && (description->maximum_decimal > -HUGE_VAL);
  }
  return 1;
}

/**
 * Tell whether an option or argument has a word for its value.
 *
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return int
 *   1 when it has one; 0 for a flag and for an argument.
 */
static int has_value_name(const struct item_description *description) {
  return (description->is_argument == 0) && (description->kind != CONSOLE_ITEM_FLAG);
}

/**
 * Check a new option or argument, and keep a mistake when it is wrong.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return int
 *   0 when it is right; 1 after a mistake.
 */
static int check_item(const struct console_command *command, const struct item_description *description) {
  if (check_item_name(command, description->name) != 0) {
    return 1;
  }
  int is_text_missing = is_missing(description->text);
  if ((has_value_name(description) != 0) && (is_text_missing == 0)) {
    is_text_missing = is_missing(description->value_name);
  }
  if (is_text_missing != 0) {
    keep_name_mistake(command->console, command->name, description->name, "has an empty text.");
    return 1;
  }
  if (are_limits(description) == 0) {
    keep_name_mistake(command->console, command->name, description->name, "has limits that no number fits.");
    return 1;
  }
  if ((description->kind == CONSOLE_ITEM_CHOICE) && (are_choices(description->choices, description->choice_count) == 0)) {
    keep_name_mistake(command->console, command->name, description->name, "has a list of words that is empty or wrong.");
    return 1;
  }
  if (description->is_argument != 0) {
    return check_argument_order(command, description->name, description->use);
  }
  return 0;
}

/**
 * Copy the texts and the words of an option or argument.
 *
 * @param struct console_item *item
 *   Receives the copies. It has none yet.
 * @param const struct item_description *description
 *   The option or argument, already checked.
 *
 * @return int
 *   0 on success; 1 when there is no memory left. The item then holds the copies
 *   that could be made.
 */
static int copy_texts(struct console_item *item, const struct item_description *description) {
  item->name = console_copy_text(description->name);
  item->description = console_copy_text(description->text);
  if ((item->name == NULL) || (item->description == NULL)) {
    return 1;
  }
  if (has_value_name(description) != 0) {
    item->value_name = console_copy_text(description->value_name);
    if (item->value_name == NULL) {
      return 1;
    }
  }
  if (description->choice_count == 0) {
    return 0;
  }
  item->choices = allocator_allocate(description->choice_count, sizeof(char *));
  if (item->choices == NULL) {
    return 1;
  }
  for (size_t i = 0; i < description->choice_count; i++) {
    item->choices[i] = console_copy_text(description->choices[i]);
    if (item->choices[i] == NULL) {
      return 1;
    }
    // Only the words that were copied are counted, and freed.
    item->choice_count++;
  }
  return 0;
}

/**
 * Add an option or argument to a command, or keep the mistake in it.
 *
 * @param struct console_command *command
 *   The command, or NULL.
 * @param const struct item_description *description
 *   The option or argument.
 */
static void add_item(struct console_command *command, const struct item_description *description) {
  if (can_describe(command) == 0) {
    return;
  }
  if (check_item(command, description) != 0) {
    return;
  }
  struct console_item *item = allocator_allocate(1, sizeof(struct console_item));
  if (item == NULL) {
    keep_no_memory(command->console);
    return;
  }
  *item = (struct console_item){
    .kind = description->kind,
    .is_argument = description->is_argument,
    .index = command->items.count,
    .use = description->use,
    .minimum_number = description->minimum_number,
    .maximum_number = description->maximum_number,
    .minimum_decimal = description->minimum_decimal,
    .maximum_decimal = description->maximum_decimal,
  };
  int status = copy_texts(item, description);
  if (status == 0) {
    status = console_list_add(&command->items, item);
  }
  if (status != 0) {
    destroy_item(item);
    keep_no_memory(command->console);
  }
}

/**
 * Check a new command, and keep a mistake when it is wrong.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *name
 *   The command's name.
 * @param const char *description
 *   What it does.
 * @param console_command_function run
 *   The function that does it.
 *
 * @return int
 *   0 when it is right; 1 after a mistake.
 */
static int check_command(struct console *console, const char *name, const char *description, console_command_function run) {
  if (name == NULL) {
    add_to_mistake(console, "a command has no name.");
    return 1;
  }
  if (is_name(name) == 0) {
    keep_name_mistake(console, name, name, "can't be a name.");
    return 1;
  }
  if (strcmp(name, CONSOLE_HELP_NAME) == 0) {
    keep_mistake(console, name, "the name 'help' is taken by the library.");
    return 1;
  }
  if (console_find_command(console, name) != NULL) {
    keep_name_mistake(console, name, name, "is described twice.");
    return 1;
  }
  if (is_missing(description) != 0) {
    keep_name_mistake(console, name, name, "has an empty text.");
    return 1;
  }
  if (run == NULL) {
    keep_mistake(console, name, "it has no function to run.");
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
struct console_command *console_find_command(const struct console *console, const char *name) {
  for (size_t i = 0; i < console->commands.count; i++) {
    struct console_command *command = console->commands.elements[i];
    if (strcmp(command->name, name) == 0) {
      return command;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
struct console_item *console_find_item(const struct console_command *command, const char *name, size_t length) {
  for (size_t i = 0; i < command->items.count; i++) {
    struct console_item *item = command->items.elements[i];
    if (console_is_text(name, length, item->name) != 0) {
      return item;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
int console_is_required(enum console_use use) {
  return (use == CONSOLE_REQUIRED) || (use == CONSOLE_AT_LEAST_ONCE);
}

/** {@inheritdoc} */
int console_is_repeated(enum console_use use) {
  return (use == CONSOLE_REPEATED) || (use == CONSOLE_AT_LEAST_ONCE);
}

/** {@inheritdoc} */
void console_command_destroy(struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    destroy_item(command->items.elements[i]);
  }
  allocator_free(command->items.elements);
  allocator_free(command->name);
  allocator_free(command->description);
  allocator_free(command);
}

/** {@inheritdoc} */
struct console_command *console_add_command(struct console *console, const char *name, const char *description, console_command_function run, void *context) {
  if ((console == NULL) || (console->mistake[0] != '\0')) {
    return NULL;
  }
  int is_late = refuse_late_description(console);
  if (is_late != 0) {
    return NULL;
  }
  if (check_command(console, name, description, run) != 0) {
    return NULL;
  }
  struct console_command *command = allocator_allocate(1, sizeof(struct console_command));
  if (command == NULL) {
    keep_no_memory(console);
    return NULL;
  }
  command->console = console;
  command->name = console_copy_text(name);
  command->description = console_copy_text(description);
  command->run = run;
  command->context = context;
  console_list_init(&command->items);
  int status = ((command->name != NULL) && (command->description != NULL)) ? 0 : 1;
  if (status == 0) {
    status = console_list_add(&console->commands, command);
  }
  if (status != 0) {
    console_command_destroy(command);
    keep_no_memory(console);
    return NULL;
  }
  return command;
}

/** {@inheritdoc} */
void console_add_flag(struct console_command *command, const char *name, const char *description) {
  struct item_description flag = {.kind = CONSOLE_ITEM_FLAG, .name = name, .text = description, .use = CONSOLE_OPTIONAL};
  add_item(command, &flag);
}

/** {@inheritdoc} */
void console_add_text_option(struct console_command *command, const char *name, const char *value_name, const char *description, enum console_use use) {
  struct item_description option = {.kind = CONSOLE_ITEM_TEXT, .name = name, .value_name = value_name, .text = description, .use = use};
  add_item(command, &option);
}

/** {@inheritdoc} */
void console_add_number_option(struct console_command *command, const char *name, const char *value_name, const char *description, enum console_use use, uint64_t minimum, uint64_t maximum) {
  struct item_description option = {.kind = CONSOLE_ITEM_NUMBER, .name = name, .value_name = value_name, .text = description, .use = use};
  option.minimum_number = minimum;
  option.maximum_number = maximum;
  add_item(command, &option);
}

/** {@inheritdoc} */
void console_add_decimal_option(struct console_command *command, const char *name, const char *value_name, const char *description, enum console_use use, double minimum, double maximum) {
  struct item_description option = {.kind = CONSOLE_ITEM_DECIMAL, .name = name, .value_name = value_name, .text = description, .use = use};
  option.minimum_decimal = minimum;
  option.maximum_decimal = maximum;
  add_item(command, &option);
}

/** {@inheritdoc} */
void console_add_choice_option(struct console_command *command, const char *name, const char *value_name, const char *description, enum console_use use, const char *const *choices, size_t choice_count) {
  struct item_description option = {.kind = CONSOLE_ITEM_CHOICE, .name = name, .value_name = value_name, .text = description, .use = use};
  option.choices = choices;
  option.choice_count = choice_count;
  add_item(command, &option);
}

/** {@inheritdoc} */
void console_add_argument(struct console_command *command, const char *name, const char *description, enum console_use use) {
  struct item_description argument = {.kind = CONSOLE_ITEM_TEXT, .is_argument = 1, .name = name, .text = description, .use = use};
  add_item(command, &argument);
}

/** {@inheritdoc} */
void console_add_choice_argument(struct console_command *command, const char *name, const char *description, enum console_use use, const char *const *choices, size_t choice_count) {
  struct item_description argument = {.kind = CONSOLE_ITEM_CHOICE, .is_argument = 1, .name = name, .text = description, .use = use};
  argument.choices = choices;
  argument.choice_count = choice_count;
  add_item(command, &argument);
}

/** {@inheritdoc} */
void console_set_default(struct console_command *command, const char *name, const char *value) {
  if (can_describe(command) == 0) {
    return;
  }
  struct console_item *item = find_described_item(command, name);
  if (item == NULL) {
    return;
  }
  if ((item->kind == CONSOLE_ITEM_FLAG) || (item->use != CONSOLE_OPTIONAL)) {
    keep_name_mistake(command->console, command->name, name, "can't have a default.");
    return;
  }
  if (value == NULL) {
    keep_name_mistake(command->console, command->name, name, "has an empty text.");
    return;
  }
  struct console_value checked_value;
  if (console_value_read(item, value, &checked_value) != 0) {
    keep_pair_mistake(command, name, "can't have the default", value);
    return;
  }
  char *text = console_copy_text(value);
  if (text == NULL) {
    keep_no_memory(command->console);
    return;
  }
  allocator_free(item->default_text);
  item->default_text = text;
  item->default_value = checked_value;
  item->default_value.text = text;
}

/** {@inheritdoc} */
void console_set_need(struct console_command *command, const char *name, const char *needed_name) {
  if (can_describe(command) == 0) {
    return;
  }
  struct console_item *item = find_described_item(command, name);
  if (item == NULL) {
    return;
  }
  const struct console_item *needed_item = find_described_item(command, needed_name);
  if (needed_item == NULL) {
    return;
  }
  int is_between_options = (item->is_argument == 0) && (needed_item->is_argument == 0) && (item != needed_item);
  if ((is_between_options == 0) || (item->needed_item != NULL)) {
    keep_pair_mistake(command, name, "can't need", needed_name);
    return;
  }
  item->needed_item = needed_item;
}
