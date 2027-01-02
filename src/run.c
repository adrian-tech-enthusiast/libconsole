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
 * @file run.c
 * @brief Decide what a command line asks for: the help, the version, or a command, which
 *   run_command.c runs. When it is wrong, refuse it. This is the place to begin to read.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "closest.h"
#include "command.h"
#include "console_fields.h"
#include "help.h"
#include "input.h"
#include "library_options.h"
#include "needs.h"
#include "output.h"
#include "parse.h"
#include "read_arguments.h"
#include "refusal.h"
#include "run_command.h"
#include "writer.h"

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
 * @return enum console_exit_code
 *   CONSOLE_INVALID.
 */
static enum console_exit_code print_refusal(const struct console *console, const struct console_command *command, const struct console_refusal *refusal) {
  struct console_writer writer;
  console_internal_start_error(&writer, console->error_output);
  console_internal_refusal_write(&writer, refusal);
  console_internal_writer_add_byte(&writer, '\n');
  console_internal_help_write_usage(&writer, console, command);
  console_internal_writer_send(&writer);
  return CONSOLE_INVALID;
}

/**
 * Refuse a command that the program doesn't have.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   What stands in place of its name.
 *
 * @return enum console_exit_code
 *   CONSOLE_INVALID.
 */
static enum console_exit_code refuse_command(const struct console *console, const char *name) {
  size_t length = strlen(name);
  struct console_refusal refusal = {.kind = CONSOLE_REFUSAL_UNKNOWN_COMMAND, .text = name, .text_length = length};
  refusal.closest_name = console_internal_find_closest_command(console, name, length);
  return print_refusal(console, NULL, &refusal);
}

/**
 * Tell whether one of the commands has an option.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument that holds the option.
 * @param size_t length
 *   The length of its name, with the hyphens.
 *
 * @return bool
 *   true when it does; otherwise false.
 */
static bool is_command_option(const struct console *console, const char *text, size_t length) {
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = console_internal_get_command(console, i);
    if (console_internal_find_option(command, text, length) != NULL) {
      return true;
    }
  }
  return false;
}

/**
 * Refuse an option in the place of the command.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument that holds the option. It isn't one that console_run() answers.
 *
 * @return enum console_exit_code
 *   CONSOLE_INVALID.
 */
static enum console_exit_code refuse_first_option(const struct console *console, const char *text) {
  size_t length = strcspn(text, "=");
  struct console_refusal refusal = {.text = text, .text_length = length};
  const struct console_library_option *option = console_internal_find_library_option(text, length);
  if (option != NULL && option->replaces_command) {
    // Without a value, it was answered already.
    refusal.kind = CONSOLE_REFUSAL_FLAG_VALUE;
  } else if (option != NULL || is_command_option(console, text, length)) {
    refusal.kind = CONSOLE_REFUSAL_EARLY_OPTION;
  } else {
    refusal.kind = CONSOLE_REFUSAL_UNKNOWN_FIRST_OPTION;
    refusal.closest_name = console_internal_find_closest_first_option(text, length);
  }
  return print_refusal(console, NULL, &refusal);
}

/**
 * Refuse an argument that is one too many behind "help".
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The argument.
 *
 * @return enum console_exit_code
 *   CONSOLE_INVALID.
 */
static enum console_exit_code refuse_help_argument(const struct console *console, const char *text) {
  size_t length = strlen(text);
  struct console_refusal refusal = {.kind = CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT, .text = text, .text_length = length};
  return print_refusal(console, NULL, &refusal);
}

/**
 * Tell whether the arguments of a command ask for its help.
 *
 * @param char *const *arguments
 *   What follows the command's name.
 * @param size_t argument_count
 *   The number of arguments.
 *
 * @return bool
 *   true when --help stands among the options, wherever that is; otherwise false.
 */
static bool is_help_asked(char *const *arguments, size_t argument_count) {
  for (size_t i = 0; i < argument_count; i++) {
    if (strcmp(arguments[i], CONSOLE_HELP_OPTION) == 0) {
      return true;
    }

    // What follows are arguments, whatever they look like (POSIX, section 12.2,
    // guideline 10).
    if (strcmp(arguments[i], "--") == 0) {
      return false;
    }
  }
  return false;
}

/**
 * Write out the results that are still in the buffer. When some can't be written, the outermost
 * run says so. A run inside it only ends in CONSOLE_FAILURE, so that the user reads it once.
 *
 * @param const struct console *console
 *   The console.
 * @param enum console_exit_code exit_code
 *   How the run ends so far.
 *
 * @return enum console_exit_code
 *   The same; CONSOLE_FAILURE for CONSOLE_SUCCESS when a result could not be
 *   written.
 */
static enum console_exit_code finish_output(const struct console *console, enum console_exit_code exit_code) {
  // ferror() tells of this write, and of every one before it.
  fflush(console->output);
  if (ferror(console->output) == 0) {
    return exit_code;
  }
  if (console->running_command == NULL) {
    console_internal_write_error(console->error_output, "the results can't be written.");
  }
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
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code print_help(const struct console *console, const struct console_command *command) {
  if (!console_internal_can_print(console)) {
    return finish_output(console, CONSOLE_SUCCESS);
  }
  struct console_writer writer;
  console_internal_writer_start(&writer, console->output);
  if (command == NULL) {
    console_internal_help_write_program(&writer, console);
  } else {
    console_internal_help_write_command(&writer, command);
  }
  console_internal_writer_send(&writer);
  return finish_output(console, CONSOLE_SUCCESS);
}

/**
 * Print the name and the version of the program as the result of the run.
 *
 * @param const struct console *console
 *   The console.
 *
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code print_version(const struct console *console) {
  if (console_internal_can_print(console)) {
    struct console_writer writer;
    console_internal_writer_start(&writer, console->output);
    console_internal_help_write_version(&writer, console);
    console_internal_writer_send(&writer);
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
 * @return bool
 *   true when it is; otherwise false.
 */
static bool is_help(const char *text) {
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
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code answer_help(const struct console *console, char *const *arguments, size_t argument_count) {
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
 * Print how to use a command, after the reason that the command gave.
 *
 * @param const struct console *console
 *   The console.
 * @param const struct console_command *command
 *   The command.
 */
static void print_usage(const struct console *console, const struct console_command *command) {
  struct console_writer writer;
  console_internal_writer_start(&writer, console->error_output);
  console_internal_help_write_usage(&writer, console, command);
  console_internal_writer_send(&writer);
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
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code answer_command(struct console *console, const struct console_command *command, char *const *arguments, size_t argument_count) {
  if (is_help_asked(arguments, argument_count)) {
    return print_help(console, command);
  }
  struct console_input input;
  struct console_refusal refusal;
  enum console_parse_result result = console_internal_parse(command, arguments, argument_count, &input, &refusal);
  if (result == CONSOLE_PARSE_REFUSED) {
    return print_refusal(console, command, &refusal);
  }
  if (result == CONSOLE_PARSE_NO_MEMORY) {
    console_internal_write_error(console->error_output, CONSOLE_NO_MEMORY);
    return CONSOLE_FAILURE;
  }
  enum console_exit_code exit_code = console_internal_run_command(console, command, &input);
  console_internal_input_clear(&input);
  if (exit_code == CONSOLE_INVALID) {
    print_usage(console, command);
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
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code answer(struct console *console, char *const *arguments, size_t argument_count) {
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

/**
 * Read the command line of a console, and run the command it asks for.
 *
 * @param struct console *console
 *   The console.
 * @param int argc
 *   The number of arguments, as main() receives it.
 * @param char **argv
 *   The arguments, as main() receives them.
 *
 * @return enum console_exit_code
 *   How the run ends.
 */
static enum console_exit_code run_console(struct console *console, int argc, char **argv) {
  console_internal_connect_needs(console);
  const char *mistake = find_program_mistake(console);
  if (mistake != NULL) {
    console_internal_write_error(console->error_output, mistake);
    return CONSOLE_FAILURE;
  }

  // argv[0] is the program itself.
  if (argv == NULL || argc < 2) {
    // Nothing was asked for, so the help isn't the result.
    struct console_writer writer;
    console_internal_writer_start(&writer, console->error_output);
    console_internal_help_write_program(&writer, console);
    console_internal_writer_send(&writer);
    return CONSOLE_INVALID;
  }
  return answer(console, argv + 1, (size_t)argc - 1);
}

/** {@inheritdoc} */
int console_run(struct console *console, int argc, char **argv) {
  enum console_exit_code exit_code = CONSOLE_FAILURE;
  if (console == NULL) {
    console_internal_write_error(stderr, "there is no console.");
  } else {
    exit_code = run_console(console, argc, argv);
  }
  return (int)exit_code;
}
