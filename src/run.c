/**
 * @file run.c
 * @brief Read a command line, and do what it asks for.
 */

#include <string.h>
#include "closest.h"
#include "describe.h"
#include "help.h"
#include "output.h"
#include "parse.h"
#include "refusal.h"
#include "structs.h"
#include "text.h"

/**
 * Print why the command line is refused, and how to use the command.
 *
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL when the command line names none, and the program's usage
 *   line follows.
 * @param const struct console_refusal *refusal
 *   The reason.
 *
 * @return int
 *   CONSOLE_INVALID.
 */
static int refuse(const struct console *console, const struct console_command *command, const struct console_refusal *refusal) {
  fputs("Error: ", console->error_output);
  console_internal_refusal_write(console->error_output, refusal);
  fputc('\n', console->error_output);
  console_internal_help_write_usage(console->error_output, console, command);
  return CONSOLE_INVALID;
}

/**
 * Find the command that the user probably meant.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   What the user wrote.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The command's name; NULL when none is close.
 */
static const char* find_closest_command(const struct console *console, const char *name, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, name, length);
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console->commands.elements[i];
    console_internal_closest_compare(&closest, command->name);
  }
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  return closest.name;
}

/**
 * Refuse a command that the program doesn't have.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   What stands in place of its name.
 *
 * @return int
 *   CONSOLE_INVALID.
 */
static int refuse_command(const struct console *console, const char *name) {
  size_t length = strlen(name);
  struct console_refusal refusal = {.kind = CONSOLE_REFUSAL_UNKNOWN_COMMAND, .text = name, .text_length = length};
  refusal.closest_name = find_closest_command(console, name, length);
  return refuse(console, NULL, &refusal);
}

/**
 * Find the option that the user probably meant in the place of the command. Only two can
 * stand there.
 *
 * @param const char *text
 *   What the user wrote, with the hyphens.
 * @param size_t length
 *   The number of its bytes.
 *
 * @return const char*
 *   The name without hyphens; NULL when none is close.
 */
static const char* find_closest_first_option(const char *text, size_t length) {
  struct console_closest closest;
  console_internal_closest_start(&closest, text, length);
  console_internal_closest_compare(&closest, CONSOLE_HELP_NAME);
  console_internal_closest_compare(&closest, CONSOLE_VERSION_NAME);
  return closest.name;
}

/**
 * Tell whether an option belongs behind a command: every command has it, or one that the
 * program describes.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int is_command_option(const struct console *console, const char *text, size_t length) {
  if (console_internal_is_text(text, length, CONSOLE_QUIET_OPTION) || console_internal_is_text(text, length, CONSOLE_VERBOSE_OPTION)) {
    return 1;
  }
  for (size_t i = 0; i < console->commands.count; i++) {
    if (console_internal_find_option(console->commands.elements[i], text, length) != NULL) {
      return 1;
    }
  }
  return 0;
}

/**
 * Refuse an option in the place of the command.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument that holds the option. It isn't one that console_run() answers.
 *
 * @return int
 *   CONSOLE_INVALID.
 */
static int refuse_first_option(const struct console *console, const char *text) {
  size_t length = strcspn(text, "=");
  struct console_refusal refusal = {.text = text, .text_length = length};
  if (console_internal_is_text(text, length, CONSOLE_HELP_OPTION) || console_internal_is_text(text, length, CONSOLE_VERSION_OPTION)) {
    // Without a value, these two were answered already.
    refusal.kind = CONSOLE_REFUSAL_FLAG_VALUE;
  } else if (is_command_option(console, text, length)) {
    refusal.kind = CONSOLE_REFUSAL_EARLY_OPTION;
  } else {
    refusal.kind = CONSOLE_REFUSAL_UNKNOWN_OPTION;
    refusal.closest_name = find_closest_first_option(text, length);
  }
  return refuse(console, NULL, &refusal);
}

/**
 * Refuse an argument that is one too many behind "help".
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument.
 *
 * @return int
 *   CONSOLE_INVALID.
 */
static int refuse_help_argument(const struct console *console, const char *text) {
  size_t length = strlen(text);
  struct console_refusal refusal = {.kind = CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, .text = text, .text_length = length};
  return refuse(console, NULL, &refusal);
}

/**
 * Tell whether the arguments of a command ask for its help.
 *
 * @param char *const *arguments
 *   What follows the command's name.
 * @param size_t argument_count
 *   The number of arguments.
 *
 * @return int
 *   1 when --help stands among the options, wherever that is; otherwise 0.
 */
static int is_help_asked(char *const *arguments, size_t argument_count) {
  for (size_t i = 0; i < argument_count; i++) {
    if (strcmp(arguments[i], CONSOLE_HELP_OPTION) == 0) {
      return 1;
    }
    // What follows are arguments, whatever they look like (POSIX, section 12.2,
    // guideline 10).
    if (strcmp(arguments[i], "--") == 0) {
      return 0;
    }
  }
  return 0;
}

/**
 * Work out how a run ends from what its command gave back.
 *
 * @param int exit_code
 *   What the command gave back. It can be any number.
 * @param int has_mistake
 *   1 when the command asked for something it doesn't have, or described something;
 *   otherwise 0.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int find_exit_code(int exit_code, int has_mistake) {
  int is_known = exit_code == CONSOLE_SUCCESS || exit_code == CONSOLE_INVALID;
  return (is_known != 0 && has_mistake == 0) ? exit_code : CONSOLE_FAILURE;
}

/**
 * Run a command with its checked values.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_input *input
 *   The values.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int run_command(struct console *console, const struct console_command *command, const struct console_input *input) {
  // This can be a run inside a run. What the outer command has comes back after it.
  const struct console_command *outer_command = console->running_command;
  int has_outer_mistake = console->has_command_mistake;
  console->running_command = command;
  console->has_command_mistake = 0;
  int answer = command->run(console, input, command->context);
  int exit_code = find_exit_code(answer, console->has_command_mistake);
  console->running_command = outer_command;
  console->has_command_mistake = has_outer_mistake;
  return exit_code;
}

/**
 * Write that the logger can't show the messages of a command.
 *
 * @param const struct console *console
 *   The console.
 */
static void write_logger_error(const struct console *console) {
  char text[CONSOLE_MISTAKE_SIZE];
  (void)snprintf(text, sizeof(text), "the logger can't take the messages: it has %d destinations, or one of them started this run.", LOGGER_DESTINATION_LIMIT);
  console_internal_write_error(console, text);
}

/**
 * Run a command, and show the messages of liblogger on stderr meanwhile.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param const struct console_input *input
 *   The values, and which messages the user wants.
 *
 * @return int
 *   One of enum console_exit_code. CONSOLE_FAILURE, after an error, when the logger
 *   can't take the messages; the command then didn't run.
 */
static int run_with_messages(struct console *console, const struct console_command *command, const struct console_input *input) {
  // In a run inside a run, the screen shows what the outer command line asks for.
  int is_outer_on = console->screen.is_on;
  enum logger_level outer_level = console->screen.destination.lowest_level;
  int exit_code = CONSOLE_FAILURE;
  if (console_internal_screen_set(&console->screen, 1, input->lowest_level) == 0) {
    exit_code = run_command(console, command, input);
  } else {
    write_logger_error(console);
  }
  (void)console_internal_screen_set(&console->screen, is_outer_on, outer_level);
  return exit_code;
}

/**
 * Write out the results that are still in the buffer.
 *
 * @param const struct console *console
 *   The console.
 * @param int exit_code
 *   How the run ends so far.
 *
 * @return int
 *   The same; CONSOLE_FAILURE for CONSOLE_SUCCESS when a result could not be
 *   written.
 */
static int finish_output(const struct console *console, int exit_code) {
  // ferror() tells of this write, and of every one before it.
  fflush(console->output);
  if (ferror(console->output) == 0) {
    return exit_code;
  }
  console_internal_write_error(console, "the results can't be written.");
  return (exit_code == CONSOLE_SUCCESS) ? CONSOLE_FAILURE : exit_code;
}

/**
 * Print the help of the program or of a command as the result of the run.
 *
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command; NULL for the program.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int print_help(const struct console *console, const struct console_command *command) {
  if (!console_internal_can_print(console)) {
    return finish_output(console, CONSOLE_SUCCESS);
  }
  if (command == NULL) {
    console_internal_help_write_program(console->output, console);
  } else {
    console_internal_help_write_command(console->output, command);
  }
  return finish_output(console, CONSOLE_SUCCESS);
}

/**
 * Print the name and the version of the program as the result of the run.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int print_version(const struct console *console) {
  if (console_internal_can_print(console)) {
    console_internal_help_write_version(console->output, console);
  }
  return finish_output(console, CONSOLE_SUCCESS);
}

/**
 * Tell whether a word behind "help" is the library's own: "help help" and "help --help"
 * ask for the program's help too.
 *
 * @param const char *text
 *   The word.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_help(const char *text) {
  return strcmp(text, CONSOLE_HELP_NAME) == 0 || strcmp(text, CONSOLE_HELP_OPTION) == 0;
}

/**
 * Answer the command "help".
 *
 * @param const struct console *console
 *   The console.
 * @param char *const *arguments
 *   What follows "help".
 * @param size_t argument_count
 *   The number of arguments.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int answer_help(const struct console *console, char *const *arguments, size_t argument_count) {
  const struct console_command *command = NULL;
  if (argument_count > 0 && !is_help(arguments[0])) {
    command = console_internal_find_command(console, arguments[0]);
    if (command == NULL) {
      return refuse_command(console, arguments[0]);
    }
  }
  // "help resize --help" is one question asked twice.
  if (argument_count > 1 && !is_help_asked(arguments + 1, argument_count - 1)) {
    return refuse_help_argument(console, arguments[1]);
  }
  return print_help(console, command);
}

/**
 * Read what follows a command's name, and run the command or print its help.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 * @param char *const *arguments
 *   What follows its name.
 * @param size_t argument_count
 *   The number of arguments.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int answer_command(struct console *console, const struct console_command *command, char *const *arguments, size_t argument_count) {
  if (is_help_asked(arguments, argument_count)) {
    return print_help(console, command);
  }
  struct console_input input;
  struct console_refusal refusal;
  enum console_parse_result result = console_internal_parse(command, arguments, argument_count, &input, &refusal);
  if (result == CONSOLE_PARSE_REFUSED) {
    return refuse(console, command, &refusal);
  }
  if (result == CONSOLE_PARSE_NO_MEMORY) {
    console_internal_write_error(console, CONSOLE_NO_MEMORY);
    return CONSOLE_FAILURE;
  }
  int exit_code = run_with_messages(console, command, &input);
  console_internal_input_clear(&input);
  if (exit_code == CONSOLE_INVALID) {
    console_internal_help_write_usage(console->error_output, console, command);
  }
  return finish_output(console, exit_code);
}

/**
 * Do what the first argument asks for.
 *
 * @param struct console *console
 *   The console.
 * @param char *const *arguments
 *   What follows the program's name.
 * @param size_t argument_count
 *   The number of arguments, at least 1.
 *
 * @return int
 *   One of enum console_exit_code.
 */
static int answer(struct console *console, char *const *arguments, size_t argument_count) {
  const char *name = arguments[0];
  // What follows one of these two is ignored (GNU Coding Standards, sections 4.8.1 and
  // 4.8.2).
  if (strcmp(name, CONSOLE_HELP_OPTION) == 0) {
    return print_help(console, NULL);
  }
  if (strcmp(name, CONSOLE_VERSION_OPTION) == 0) {
    return print_version(console);
  }
  if (strcmp(name, CONSOLE_HELP_NAME) == 0) {
    return answer_help(console, arguments + 1, argument_count - 1);
  }
  // The options come after the command.
  if (console_internal_is_option(name)) {
    return refuse_first_option(console, name);
  }
  const struct console_command *command = console_internal_find_command(console, name);
  if (command == NULL) {
    return refuse_command(console, name);
  }
  return answer_command(console, command, arguments + 1, argument_count - 1);
}

/**
 * Find what is wrong with the program itself, so that no command line can be answered.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return const char*
 *   The mistake; NULL when there is none.
 */
static const char* find_program_mistake(const struct console *console) {
  if (console->mistake[0] != '\0') {
    return console->mistake;
  }
  return (console->commands.count == 0) ? "the program has no commands." : NULL;
}

/** {@inheritdoc} */
int console_run(struct console *console, int argc, char **argv) {
  if (console == NULL) {
    fputs("Error: there is no console.\n", stderr);
    return CONSOLE_FAILURE;
  }
  console_internal_connect_needs(console);
  const char *mistake = find_program_mistake(console);
  if (mistake != NULL) {
    console_internal_write_error(console, mistake);
    return CONSOLE_FAILURE;
  }
  // argv[0] is the program itself.
  if (argv == NULL || argc < 2) {
    // Nothing was asked for, so the help isn't the result.
    console_internal_help_write_program(console->error_output, console);
    return CONSOLE_INVALID;
  }
  return answer(console, argv + 1, (size_t)argc - 1);
}
