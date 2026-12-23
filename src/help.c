#include <string.h>
#include "describe.h"
#include "form.h"
#include "help.h"
#include "output.h"
#include "value.h"

/**
 * The spaces between the two columns of a list.
 */
#define COLUMN_GAP 2

/**
 * An option that every command has.
 */
struct library_option {

  /**
   * The option as the user writes it.
   *
   * @var struct console_form form.
   */
  struct console_form form;

  /**
   * What it does.
   *
   * @var const char *description.
   */
  const char *description;
};

/**
 * The options that every command has, in the order of the help.
 */
static const struct library_option library_options[] = {
  {{{CONSOLE_HELP_OPTION, "", "", "", ""}}, "shows this help"},
  {{{CONSOLE_QUIET_OPTION, "", "", "", ""}}, "shows errors only"},
  {{{CONSOLE_VERBOSE_OPTION, "", "", "", ""}}, "shows details too"},
};

/**
 * The number of those options.
 */
#define LIBRARY_OPTION_COUNT (sizeof(library_options) / sizeof(library_options[0]))

/**
 * Write a text of the program on one line.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const char *text
 *   The text. A control character in it becomes a space.
 */
static void write_line_part(FILE *stream, const char *text) {
  size_t length = strlen(text);
  console_write_text(stream, text, length);
}

/**
 * Give the form of an option or argument as a list of the help shows it.
 *
 * @param const struct console_item *item
 *   The option or argument.
 *
 * @return struct console_form
 *   The form, with three dots after an argument that is repeated.
 */
static struct console_form make_listed_form(const struct console_item *item) {
  struct console_form form = console_form_of_item(item);
  int is_repeated = console_is_repeated(item->use);
  if ((item->is_argument != 0) && (is_repeated != 0)) {
    // An argument leaves its last two parts empty.
    form.parts[CONSOLE_FORM_SIZE - 1] = "...";
  }
  return form;
}

/**
 * Write the first column of a row, and the space after it.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_form *form
 *   What stands in the column.
 * @param size_t width
 *   The characters of the longest form in the column.
 */
static void write_first_column(FILE *stream, const struct console_form *form, size_t width) {
  fputs("  ", stream);
  console_form_write(stream, form);
  for (size_t i = console_form_width(form); i < (width + COLUMN_GAP); i++) {
    fputc(' ', stream);
  }
}

/**
 * Write what stands in front of a note: the parenthesis or a semicolon.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param size_t *note_count
 *   The number of notes so far. It gets one higher.
 */
static void start_note(FILE *stream, size_t *note_count) {
  fputs((*note_count == 0) ? " (" : "; ", stream);
  *note_count += 1;
}

/**
 * Write what the description says about a value, between parentheses. Nothing is
 * written when it says nothing.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_notes(FILE *stream, const struct console_item *item) {
  size_t note_count = 0;
  if (console_is_required(item->use) != 0) {
    start_note(stream, &note_count);
    fputs("required", stream);
  }
  if (item->default_text != NULL) {
    start_note(stream, &note_count);
    fputs("default: ", stream);
    write_line_part(stream, item->default_text);
  }
  if (console_is_repeated(item->use) != 0) {
    start_note(stream, &note_count);
    fputs("repeatable", stream);
  }
  // That a text isn't empty needs no word, and a flag has no value.
  if ((item->kind != CONSOLE_ITEM_TEXT) && (item->kind != CONSOLE_ITEM_FLAG)) {
    start_note(stream, &note_count);
    console_value_describe(stream, item, "");
  }
  if (item->needed_item != NULL) {
    start_note(stream, &note_count);
    fprintf(stream, "needs --%s", item->needed_item->name);
  }
  if (note_count > 0) {
    fputc(')', stream);
  }
}

/**
 * Write the list of a command's arguments, or the one of its options, after an
 * empty line. Nothing is written when it has none.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 * @param int is_argument
 *   1 for the arguments; 0 for the options.
 * @param size_t width
 *   The characters of the longest form in the first column.
 */
static void write_items(FILE *stream, const struct console_command *command, int is_argument, size_t width) {
  const char *title = (is_argument != 0) ? "\nArguments:\n" : "\nOptions:\n";
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    if (item->is_argument == is_argument) {
      struct console_form form = make_listed_form(item);
      fputs(title, stream);
      write_first_column(stream, &form, width);
      write_line_part(stream, item->description);
      write_notes(stream, item);
      fputc('\n', stream);
      // It stands above the first one only.
      title = "";
    }
  }
}

/**
 * Write what the usage line of a command says after the command's name: each option
 * that is required, and then the arguments.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_command *command
 *   The command.
 */
static void write_usage_items(FILE *stream, const struct console_command *command) {
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    int is_required = console_is_required(item->use);
    if ((item->is_argument == 0) && (is_required != 0)) {
      struct console_form form = console_form_of_item(item);
      fputc(' ', stream);
      console_form_write(stream, &form);
    }
  }
  fputs(" [options]", stream);
  for (size_t i = 0; i < command->items.count; i++) {
    const struct console_item *item = command->items.elements[i];
    int is_required = console_is_required(item->use);
    if (item->is_argument != 0) {
      struct console_form form = make_listed_form(item);
      fputs((is_required != 0) ? " " : " [", stream);
      console_form_write(stream, &form);
      fputs((is_required != 0) ? "" : "]", stream);
    }
  }
}

/** {@inheritdoc} */
void console_help_write_usage(FILE *stream, const struct console *console, const struct console_command *command) {
  fputs("Usage: ", stream);
  write_line_part(stream, console->name);
  if (command == NULL) {
    fputs(" <command> [options]\n", stream);
    return;
  }
  fprintf(stream, " %s", command->name);
  write_usage_items(stream, command);
  fputc('\n', stream);
}

/** {@inheritdoc} */
void console_help_write_program(FILE *stream, const struct console *console) {
  size_t width = 0;
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console->commands.elements[i];
    size_t length = strlen(command->name);
    width = (length > width) ? length : width;
  }
  console_help_write_usage(stream, console, NULL);
  fputs("\nCommands:\n", stream);
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console->commands.elements[i];
    struct console_form form = {{command->name, "", "", "", ""}};
    write_first_column(stream, &form, width);
    write_line_part(stream, command->description);
    fputc('\n', stream);
  }
  fputc('\n', stream);
  write_line_part(stream, console->name);
  fputs(" <command> --help shows what a command takes.\n", stream);
  write_line_part(stream, console->name);
  fputs(" --version shows the version.\n", stream);
  fputs("\nExit codes:\n", stream);
  fprintf(stream, "  %d  done\n", CONSOLE_SUCCESS);
  fprintf(stream, "  %d  failed\n", CONSOLE_FAILURE);
  fprintf(stream, "  %d  refused command line\n", CONSOLE_INVALID);
}

/** {@inheritdoc} */
void console_help_write_command(FILE *stream, const struct console_command *command) {
  // The columns of all the lists line up.
  size_t width = 0;
  for (size_t i = 0; i < LIBRARY_OPTION_COUNT; i++) {
    size_t form_width = console_form_width(&library_options[i].form);
    width = (form_width > width) ? form_width : width;
  }
  for (size_t i = 0; i < command->items.count; i++) {
    struct console_form form = make_listed_form(command->items.elements[i]);
    size_t form_width = console_form_width(&form);
    width = (form_width > width) ? form_width : width;
  }
  console_help_write_usage(stream, command->console, command);
  fputc('\n', stream);
  write_line_part(stream, command->description);
  fputc('\n', stream);
  write_items(stream, command, 1, width);
  write_items(stream, command, 0, width);
  fputs("\nOptions of every command:\n", stream);
  for (size_t i = 0; i < LIBRARY_OPTION_COUNT; i++) {
    write_first_column(stream, &library_options[i].form, width);
    fprintf(stream, "%s\n", library_options[i].description);
  }
}

/** {@inheritdoc} */
void console_help_write_version(FILE *stream, const struct console *console) {
  write_line_part(stream, console->name);
  fputc(' ', stream);
  write_line_part(stream, console->version);
  fputc('\n', stream);
}
