/**
 * @file describe.c
 * @brief Take what a program describes: its commands, their options and their arguments.
 */

#include <math.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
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
 * The characters of the word for a value, such as <n> or <YYYY-MM-DD>.
 */
#define VALUE_NAME_CHARACTERS NAME_CHARACTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZ"

/**
 * What is wrong when an option or argument has no name.
 */
#define NAME_IS_MISSING "an option or argument has no name."

/**
 * What is wrong with a name whose second text is missing.
 */
#define TEXT_IS_EMPTY "has an empty text."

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
   * Whether it is an option or an argument.
   *
   * @var enum console_item_role role.
   */
  enum console_item_role role;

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
   * Its value when the user gives none; NULL for none.
   *
   * @var const char *default_value.
   */
  const char *default_value;

  /**
   * The name of the option that it needs; NULL for none.
   *
   * @var const char *needed_name.
   */
  const char *needed_name;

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
static const char *const library_options[] = {CONSOLE_HELP_NAME, CONSOLE_QUIET_NAME, CONSOLE_VERBOSE_NAME};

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
  if (text[length] != '\0' || length > CONSOLE_MAX_NAME_LENGTH) {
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
 * Take the last letter off a mistake that had no room for all of its bytes.
 *
 * @param struct console *console
 *   The console, whose mistake snprintf() has just written.
 */
static void drop_half_letter(struct console *console) {
  size_t length = strlen(console->mistake);
  size_t whole_length = st_text_start(console->mistake, length);
  console->mistake[whole_length] = '\0';
}

/**
 * Keep a mistake in the description of a command. Nothing is cut here: the command's name
 * was checked before, and the mistake is a short text of the library.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, which is right.
 * @param const char *text
 *   The mistake.
 */
static void keep_mistake(struct console *console, const char *command_name, const char *text) {
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': %s", command_name, text);
}

/**
 * Keep a mistake about one name of a command. Like the one below, it writes the whole text
 * at once, so that nothing follows a name that had no room.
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
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s", command_name, name, text);
  drop_half_letter(console);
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
  struct console *console = command->console;
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s '%s'.", command->name, name, text, second_text);
  drop_half_letter(console);
}

/**
 * Keep that a command, an option or an argument has a name of the library.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *command_name
 *   The command's name, as the program gave it.
 * @param const char *name
 *   The name that is taken: one of the library's, which are short.
 */
static void keep_taken_name(struct console *console, const char *command_name, const char *name) {
  (void)snprintf(console->mistake, sizeof(console->mistake), "the command '%s': the name '%s' is taken by the library.", command_name, name);
}

/**
 * Keep a mistake that belongs to no command.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const char *text
 *   The mistake, a short text of the library.
 */
static void keep_program_mistake(struct console *console, const char *text) {
  (void)snprintf(console->mistake, sizeof(console->mistake), "%s", text);
}

/**
 * Check that the program can still describe something. While a command runs it can't,
 * because the values of the run belong to the description it started with.
 *
 * @param struct console *console
 *   The console.
 *
 * @return int
 *   0 when it can. 1 while a command runs, which is reported at once as a mistake of that
 *   command, and after an earlier mistake.
 */
static int check_describing(struct console *console) {
  if (console->running_command != NULL) {
    console_internal_report_mistake(console, "described something while it ran.");
    return 1;
  }
  return (console->mistake[0] != '\0') ? 1 : 0;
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
  allocator_free(item->needed_name);
  allocator_free(item);
}

/**
 * Tell whether the program has described an option or argument with a name already.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const char *name
 *   The name.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int is_described(const struct console_command *command, const char *name) {
  size_t length = strlen(name);
  const struct console_item *item = console_internal_find_item(command, name, length);
  return item != NULL;
}

/**
 * Find the last argument of a command.
 *
 * @param const struct console_command *command
 *   The command.
 *
 * @return const struct console_item*
 *   The argument; NULL when there is none yet.
 */
static const struct console_item* find_last_argument(const struct console_command *command) {
  const struct console_item *last_argument = NULL;
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->role == CONSOLE_ROLE_ARGUMENT) {
      last_argument = item;
    }
  }
  return last_argument;
}

/**
 * Tell whether an option or argument can stand behind the ones that are described. Only
 * an argument can be in the wrong place.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct item_description *description
 *   The new option or argument.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int is_in_order(const struct console_command *command, const struct item_description *description) {
  const struct console_item *last_argument = find_last_argument(command);
  if (description->role == CONSOLE_ROLE_OPTION || last_argument == NULL) {
    return 1;
  }
  // A repeated one takes all the rest.
  if (console_internal_is_repeated(last_argument->use)) {
    return 0;
  }
  // After one that may be left out, nobody could tell which of the two was given.
  return last_argument->use != CONSOLE_OPTIONAL || !console_internal_is_required(description->use);
}

/**
 * Tell whether a word is different from all words before it.
 *
 * @param const char *const *choices
 *   The words.
 * @param size_t index
 *   The place of the word.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_new_choice(const char *const *choices, size_t index) {
  for (size_t i = 0; i < index; i++) {
    if (strcmp(choices[i], choices[index]) == 0) {
      return 0;
    }
  }
  return 1;
}

/**
 * Tell whether the words of a choice are right: there is one, and each is there, not
 * empty and different.
 *
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return int
 *   1 when they are, or it is no choice; otherwise 0.
 */
static int are_choices(const struct item_description *description) {
  if (description->kind != CONSOLE_ITEM_CHOICE) {
    return 1;
  }
  if (description->choices == NULL || description->choice_count == 0) {
    return 0;
  }
  for (size_t i = 0; i < description->choice_count; i++) {
    if (console_internal_is_missing(description->choices[i]) || !is_new_choice(description->choices, i)) {
      return 0;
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
    return description->minimum_number <= description->maximum_number;
  }
  if (description->kind == CONSOLE_ITEM_DECIMAL) {
    // A NAN is neither smaller nor larger than another number. HUGE_VAL is
    // INFINITY as a double, and no number is as large, or as small as -HUGE_VAL.
    int is_ordered = description->minimum_decimal <= description->maximum_decimal;
    return is_ordered != 0 && description->minimum_decimal < HUGE_VAL && description->maximum_decimal > -HUGE_VAL;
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
  return description->role == CONSOLE_ROLE_OPTION && description->kind != CONSOLE_ITEM_FLAG;
}

/**
 * Tell whether a new option or argument has every text that it needs.
 *
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int has_texts(const struct item_description *description) {
  if (console_internal_is_missing(description->text)) {
    return 0;
  }
  return !has_value_name(description) || !console_internal_is_missing(description->value_name);
}

/**
 * Tell whether the word for a value can stand between < and >. A description of the option
 * in its place has a space, so two texts in the wrong order are noticed here.
 *
 * @param const struct item_description *description
 *   The option or argument, which has every text that it needs.
 *
 * @return int
 *   1 when it can, or there is none; otherwise 0.
 */
static int is_value_name_allowed(const struct item_description *description) {
  if (!has_value_name(description)) {
    return 1;
  }
  size_t length = strspn(description->value_name, VALUE_NAME_CHARACTERS);
  return description->value_name[length] == '\0' && length <= CONSOLE_MAX_NAME_LENGTH;
}

/**
 * Tell whether a use is one of the enum.
 *
 * @param enum console_use use
 *   The use, as the program gave it.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_known_use(enum console_use use) {
  switch (use) {
    case CONSOLE_OPTIONAL:
    case CONSOLE_REQUIRED:
    case CONSOLE_REPEATED:
    case CONSOLE_AT_LEAST_ONCE:
      return 1;
    default:
      return 0;
  }
}

/**
 * Tell whether an option or argument may have the default that it has. Only one that takes
 * a value and is optional can have one.
 *
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return int
 *   1 when it may, or has none; otherwise 0.
 */
static int is_default_allowed(const struct item_description *description) {
  if (description->default_value == NULL) {
    return 1;
  }
  return description->kind != CONSOLE_ITEM_FLAG && description->use == CONSOLE_OPTIONAL;
}

/**
 * Find what is wrong with the texts of a new option or argument.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct item_description *description
 *   The option or argument, which has a name.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_text_mistake(const struct console_command *command, const struct item_description *description) {
  if (!is_name(description->name)) {
    return "can't be a name.";
  }
  if (is_described(command, description->name)) {
    return "is described twice.";
  }
  if (!has_texts(description)) {
    return TEXT_IS_EMPTY;
  }
  return NULL;
}

/**
 * Find what is wrong with the values that a new option or argument takes, and with its
 * place.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_value_mistake(const struct console_command *command, const struct item_description *description) {
  if (!is_known_use(description->use)) {
    return "has a use that doesn't exist.";
  }
  if (!are_limits(description)) {
    return "has limits that no number fits.";
  }
  if (!are_choices(description)) {
    return "has a list of words that is empty or wrong.";
  }
  if (!is_in_order(command, description)) {
    return "can't follow the argument before it.";
  }
  if (!is_default_allowed(description)) {
    return "can't have a default.";
  }
  return NULL;
}

/**
 * Find what a flag has that belongs to an option with a value.
 *
 * @param const struct item_description *description
 *   The option or argument.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none, or it is no flag.
 */
static const char* find_flag_mistake(const struct item_description *description) {
  if (description->kind != CONSOLE_ITEM_FLAG) {
    return NULL;
  }
  if (description->value_name != NULL) {
    return "is a flag, so it can't have a word for its value.";
  }
  if (description->use != CONSOLE_OPTIONAL) {
    return "is a flag, so it can't be required or repeated.";
  }
  return NULL;
}

/**
 * Find what is wrong with a new option or argument, but for the word for its value.
 *
 * @param const struct console_command *command
 *   The command.
 * @param const struct item_description *description
 *   The option or argument, which has a name.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_item_mistake(const struct console_command *command, const struct item_description *description) {
  const char *mistake = find_text_mistake(command, description);
  if (mistake == NULL) {
    mistake = find_value_mistake(command, description);
  }
  if (mistake == NULL) {
    mistake = find_flag_mistake(description);
  }
  return mistake;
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
  if (description->name == NULL) {
    keep_mistake(command->console, command->name, NAME_IS_MISSING);
    return 1;
  }
  if (is_library_option(description->name)) {
    keep_taken_name(command->console, command->name, description->name);
    return 1;
  }
  const char *mistake = find_item_mistake(command, description);
  if (mistake != NULL) {
    keep_name_mistake(command->console, command->name, description->name, mistake);
    return 1;
  }
  if (!is_value_name_allowed(description)) {
    keep_pair_mistake(command, description->name, "can't have the value name", description->value_name);
    return 1;
  }
  return 0;
}

/**
 * Copy a text that may be missing.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param char **copy
 *   Receives the copy. It stays as it is when there is no text.
 *
 * @return int
 *   0 on success, also without a text; 1 when there is no memory left.
 */
static int copy_text(const char *text, char **copy) {
  if (text == NULL) {
    return 0;
  }
  *copy = st_copy_string(text);
  return (*copy == NULL) ? 1 : 0;
}

/**
 * Copy the texts of an option or argument.
 *
 * @param struct console_item *item
 *   Receives the copies. It has none yet.
 * @param const struct item_description *description
 *   The option or argument, already checked.
 *
 * @return int
 *   0 on success. 1 when there is no memory left; the item then holds the copies
 *   that could be made.
 */
static int copy_texts(struct console_item *item, const struct item_description *description) {
  int missing_count = copy_text(description->name, &item->name);
  missing_count += copy_text(description->text, &item->description);
  missing_count += copy_text(description->value_name, &item->value_name);
  missing_count += copy_text(description->default_value, &item->default_text);
  missing_count += copy_text(description->needed_name, &item->needed_name);
  return (missing_count > 0) ? 1 : 0;
}

/**
 * Copy the words of a choice.
 *
 * @param struct console_item *item
 *   Receives the copies. It has none yet.
 * @param const struct item_description *description
 *   The option or argument, already checked.
 *
 * @return int
 *   0 on success, also when it has no words. 1 when there is no memory left; the item
 *   then holds the copies that could be made.
 */
static int copy_choices(struct console_item *item, const struct item_description *description) {
  if (description->choice_count == 0) {
    return 0;
  }
  item->choices = allocator_allocate(description->choice_count, sizeof(*item->choices));
  if (item->choices == NULL) {
    return 1;
  }
  for (size_t i = 0; i < description->choice_count; i++) {
    item->choices[i] = st_copy_string(description->choices[i]);
    if (item->choices[i] == NULL) {
      return 1;
    }
    // Only the words that were copied are counted, and freed.
    item->choice_count++;
  }
  return 0;
}

/**
 * Make an option or argument with copies of its texts.
 *
 * @param const struct item_description *description
 *   The option or argument, already checked.
 * @param size_t index
 *   Its place in the command's list.
 *
 * @return struct console_item*
 *   The option or argument, which destroy_item() frees; NULL when there is no memory
 *   left.
 */
static struct console_item* make_item(const struct item_description *description, size_t index) {
  struct console_item *item = allocator_allocate(1, sizeof(*item));
  if (item == NULL) {
    return NULL;
  }
  *item = (struct console_item){
    .kind = description->kind,
    .role = description->role,
    .index = index,
    .use = description->use,
    .minimum_number = description->minimum_number,
    .maximum_number = description->maximum_number,
    .minimum_decimal = description->minimum_decimal,
    .maximum_decimal = description->maximum_decimal,
  };
  if (copy_texts(item, description) != 0 || copy_choices(item, description) != 0) {
    destroy_item(item);
    return NULL;
  }
  return item;
}

/**
 * Read the default of a new option or argument as a value of the user is read, or keep the
 * mistake in it.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param struct console_item *item
 *   The option or argument, which may have a default.
 *
 * @return int
 *   0 when it is right, or there is none; 1 after a mistake.
 */
static int read_default(const struct console_command *command, struct console_item *item) {
  if (item->default_text == NULL) {
    return 0;
  }
  enum console_value_status status = console_internal_value_read(item, item->default_text, &item->default_value);
  if (status == CONSOLE_VALUE_READ) {
    return 0;
  }
  if (status == CONSOLE_VALUE_NO_MEMORY) {
    keep_program_mistake(command->console, CONSOLE_NO_MEMORY);
    return 1;
  }
  keep_pair_mistake(command, item->name, "can't have the default", item->default_text);
  return 1;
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
  if (command == NULL || check_describing(command->console) != 0) {
    return;
  }
  if (check_item(command, description) != 0) {
    return;
  }
  struct console_item *item = make_item(description, command->items.count);
  if (item == NULL) {
    keep_program_mistake(command->console, CONSOLE_NO_MEMORY);
    return;
  }
  if (read_default(command, item) != 0) {
    destroy_item(item);
    return;
  }
  if (console_internal_list_add(&command->items, item) != 0) {
    destroy_item(item);
    keep_program_mistake(command->console, CONSOLE_NO_MEMORY);
  }
}

/**
 * Find what is wrong with a new command.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   The command's name.
 * @param const char *description
 *   What it does.
 *
 * @return const char*
 *   The mistake, to be read behind the name; NULL when there is none.
 */
static const char* find_command_mistake(const struct console *console, const char *name, const char *description) {
  if (!is_name(name)) {
    return "can't be a name.";
  }
  if (console_internal_find_command(console, name) != NULL) {
    return "is described twice.";
  }
  if (console_internal_is_missing(description)) {
    return TEXT_IS_EMPTY;
  }
  return NULL;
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
    keep_program_mistake(console, "a command has no name.");
    return 1;
  }
  if (strcmp(name, CONSOLE_HELP_NAME) == 0) {
    keep_taken_name(console, name, name);
    return 1;
  }
  const char *mistake = find_command_mistake(console, name, description);
  if (mistake != NULL) {
    keep_name_mistake(console, name, name, mistake);
    return 1;
  }
  if (run == NULL) {
    keep_mistake(console, name, "it has no function to run.");
    return 1;
  }
  return 0;
}

/**
 * Make a command with copies of its texts. It has no function to run yet.
 *
 * @param struct console *console
 *   The console that it belongs to.
 * @param const char *name
 *   Its name.
 * @param const char *description
 *   What it does.
 *
 * @return struct console_command*
 *   The command, which console_internal_command_destroy() frees; NULL when there is no memory
 *   left.
 */
static struct console_command* make_command(struct console *console, const char *name, const char *description) {
  struct console_command *command = allocator_allocate(1, sizeof(*command));
  if (command == NULL) {
    return NULL;
  }
  *command = (struct console_command){.console = console};
  console_internal_list_init(&command->items);
  command->name = st_copy_string(name);
  command->description = st_copy_string(description);
  if (command->name == NULL || command->description == NULL) {
    console_internal_command_destroy(command);
    return NULL;
  }
  return command;
}

/** {@inheritdoc} */
struct console_command* console_internal_find_command(const struct console *console, const char *name) {
  for (size_t i = 0; i < console->commands.count; i++) {
    struct console_command *command = console->commands.elements[i];
    if (strcmp(command->name, name) == 0) {
      return command;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
struct console_item* console_internal_find_item(const struct console_command *command, const char *name, size_t length) {
  for (size_t i = 0; i < command->items.count; i++) {
    struct console_item *item = command->items.elements[i];
    if (console_internal_is_text(name, length, item->name)) {
      return item;
    }
  }
  return NULL;
}

/** {@inheritdoc} */
const struct console_item* console_internal_find_option(const struct console_command *command, const char *text, size_t length) {
  // The name follows two hyphens. One hyphen alone names no option.
  if (text[1] != '-') {
    return NULL;
  }
  const struct console_item *item = console_internal_find_item(command, text + 2, length - 2);
  if (item == NULL || item->role == CONSOLE_ROLE_ARGUMENT) {
    return NULL;
  }
  return item;
}

/** {@inheritdoc} */
int console_internal_is_required(enum console_use use) {
  return use == CONSOLE_REQUIRED || use == CONSOLE_AT_LEAST_ONCE;
}

/** {@inheritdoc} */
int console_internal_is_repeated(enum console_use use) {
  return use == CONSOLE_REPEATED || use == CONSOLE_AT_LEAST_ONCE;
}

/** {@inheritdoc} */
void console_internal_command_destroy(struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    destroy_item(command->items.elements[i]);
  }
  allocator_free(command->items.elements);
  allocator_free(command->name);
  allocator_free(command->description);
  allocator_free(command);
}

/** {@inheritdoc} */
struct console_command* console_add_command(struct console *console, const char *name, const char *description, console_command_function run, void *context) {
  if (console == NULL || check_describing(console) != 0) {
    return NULL;
  }
  if (check_command(console, name, description, run) != 0) {
    return NULL;
  }
  struct console_command *command = make_command(console, name, description);
  if (command == NULL) {
    keep_program_mistake(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  command->run = run;
  command->context = context;
  if (console_internal_list_add(&console->commands, command) != 0) {
    console_internal_command_destroy(command);
    keep_program_mistake(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  return command;
}

/**
 * Connect an option with the one that it needs, or keep the mistake in its need.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 * @param struct console_item *item
 *   The option, or an argument, which needs nothing.
 *
 * @return int
 *   0 when it is right, or needs nothing; 1 after a mistake.
 */
static int connect_need(const struct console_command *command, struct console_item *item) {
  if (item->needed_name == NULL) {
    return 0;
  }
  size_t length = strlen(item->needed_name);
  const struct console_item *needed_item = console_internal_find_item(command, item->needed_name, length);
  if (needed_item == NULL) {
    keep_name_mistake(command->console, command->name, item->needed_name, "isn't described.");
    return 1;
  }
  if (needed_item == item || needed_item->role == CONSOLE_ROLE_ARGUMENT) {
    keep_pair_mistake(command, item->name, "can't need", item->needed_name);
    return 1;
  }
  item->needed_item = needed_item;
  return 0;
}

/**
 * Connect the options of one command with those that they need, up to the first mistake.
 *
 * @param const struct console_command *command
 *   The command, whose console has no mistake yet.
 *
 * @return int
 *   0 when all of them are right; 1 after a mistake.
 */
static int connect_command(const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    if (connect_need(command, command->items.elements[i]) != 0) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
void console_internal_connect_needs(struct console *console) {
  if (console->mistake[0] != '\0') {
    return;
  }
  for (size_t i = 0; i < console->commands.count; i++) {
    if (connect_command(console->commands.elements[i]) != 0) {
      return;
    }
  }
}

/**
 * Take what a program says about an option.
 *
 * @param enum console_item_kind kind
 *   What it takes.
 * @param const struct console_option *option
 *   The option, or NULL.
 *
 * @return struct item_description
 *   The same. For NULL it has no name, which check_item() reports.
 */
static struct item_description describe_option(enum console_item_kind kind, const struct console_option *option) {
  struct item_description description = {.role = CONSOLE_ROLE_OPTION, .kind = kind};
  if (option != NULL) {
    description.name = option->name;
    description.value_name = option->value_name;
    description.text = option->description;
    description.use = option->use;
    description.default_value = option->default_value;
    description.needed_name = option->needs;
  }
  return description;
}

/**
 * Take what a program says about an argument.
 *
 * @param enum console_item_kind kind
 *   What it takes.
 * @param const struct console_argument *argument
 *   The argument, or NULL.
 *
 * @return struct item_description
 *   The same. For NULL it has no name, which check_item() reports.
 */
static struct item_description describe_argument(enum console_item_kind kind, const struct console_argument *argument) {
  struct item_description description = {.role = CONSOLE_ROLE_ARGUMENT, .kind = kind};
  if (argument != NULL) {
    description.name = argument->name;
    description.text = argument->description;
    description.use = argument->use;
    description.default_value = argument->default_value;
  }
  return description;
}

/** {@inheritdoc} */
void console_add_flag(struct console_command *command, const struct console_option *flag) {
  const struct item_description description = describe_option(CONSOLE_ITEM_FLAG, flag);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_text_option(struct console_command *command, const struct console_option *option) {
  const struct item_description description = describe_option(CONSOLE_ITEM_TEXT, option);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_number_option(struct console_command *command, const struct console_option *option, uint64_t minimum, uint64_t maximum) {
  struct item_description description = describe_option(CONSOLE_ITEM_NUMBER, option);
  description.minimum_number = minimum;
  description.maximum_number = maximum;
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_decimal_option(struct console_command *command, const struct console_option *option, double minimum, double maximum) {
  struct item_description description = describe_option(CONSOLE_ITEM_DECIMAL, option);
  description.minimum_decimal = minimum;
  description.maximum_decimal = maximum;
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_choice_option(struct console_command *command, const struct console_option *option, const char *const *choices, size_t choice_count) {
  struct item_description description = describe_option(CONSOLE_ITEM_CHOICE, option);
  description.choices = choices;
  description.choice_count = choice_count;
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_argument(struct console_command *command, const struct console_argument *argument) {
  const struct item_description description = describe_argument(CONSOLE_ITEM_TEXT, argument);
  add_item(command, &description);
}

/** {@inheritdoc} */
void console_add_choice_argument(struct console_command *command, const struct console_argument *argument, const char *const *choices, size_t choice_count) {
  struct item_description description = describe_argument(CONSOLE_ITEM_CHOICE, argument);
  description.choices = choices;
  description.choice_count = choice_count;
  add_item(command, &description);
}
