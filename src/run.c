#include <string.h>
#include "describe.h"
#include "output.h"
#include "parse.h"
#include "refusal.h"
#include "structs.h"

/**
 * Print why the command line is refused.
 *
 * @param const struct console *console
 *   The console.
 * @param const struct console_refusal *refusal
 *   The reason.
 *
 * @return int
 *   CONSOLE_INVALID.
 */
static int refuse(const struct console *console, const struct console_refusal *refusal) {
  fputs("Error: ", console->error_output);
  console_refusal_write(console->error_output, refusal);
  fputc('\n', console->error_output);
  return CONSOLE_INVALID;
}

/**
 * Find the command that the command line names.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *name
 *   The first argument; NULL when there is none.
 * @param struct console_refusal *refusal
 *   Receives the reason when there is no such command.
 *
 * @return const struct console_command*
 *   The command; NULL when the command line is refused.
 */
static const struct console_command *find_command(const struct console *console, const char *name, struct console_refusal *refusal) {
  refusal->text = name;
  refusal->text_length = 0;
  refusal->item = NULL;
  if (name == NULL) {
    refusal->kind = CONSOLE_REFUSAL_NO_COMMAND;
    return NULL;
  }
  // The options come after the command.
  if ((name[0] == '-') && (name[1] != '\0')) {
    refusal->kind = CONSOLE_REFUSAL_UNKNOWN_OPTION;
    refusal->text_length = strcspn(name, "=");
    return NULL;
  }
  refusal->kind = CONSOLE_REFUSAL_UNKNOWN_COMMAND;
  refusal->text_length = strlen(name);
  return console_find_command(console, name);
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
  int exit_code = command->run(console, input, command->context);
  int has_mistake = console->has_command_mistake;
  console->running_command = outer_command;
  console->has_command_mistake = has_outer_mistake;
  if (has_mistake != 0) {
    return CONSOLE_FAILURE;
  }
  if ((exit_code == CONSOLE_SUCCESS) || (exit_code == CONSOLE_INVALID)) {
    return exit_code;
  }
  return CONSOLE_FAILURE;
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
  console_write_error(console, "the results can't be written.");
  return (exit_code == CONSOLE_SUCCESS) ? CONSOLE_FAILURE : exit_code;
}

/** {@inheritdoc} */
int console_run(struct console *console, int argc, char **argv) {
  if (console == NULL) {
    fputs("Error: there is no console.\n", stderr);
    return CONSOLE_FAILURE;
  }
  if (console->mistake[0] != '\0') {
    console_write_error(console, console->mistake);
    return CONSOLE_FAILURE;
  }
  if (console->commands.count == 0) {
    console_write_error(console, "the program has no commands.");
    return CONSOLE_FAILURE;
  }
  // argv[0] is the program itself, and argv[1] the command.
  const char *command_name = ((argv != NULL) && (argc > 1)) ? argv[1] : NULL;
  struct console_refusal refusal;
  const struct console_command *command = find_command(console, command_name, &refusal);
  if (command == NULL) {
    return refuse(console, &refusal);
  }
  struct console_input input;
  enum console_parse_result result = console_parse(command, argv + 2, (size_t)argc - 2, &input, &refusal);
  if (result == CONSOLE_PARSE_REFUSED) {
    return refuse(console, &refusal);
  }
  if (result == CONSOLE_PARSE_NO_MEMORY) {
    console_write_error(console, "there is no memory left.");
    return CONSOLE_FAILURE;
  }
  int exit_code = run_command(console, command, &input);
  console_input_clear(&input);
  return finish_output(console, exit_code);
}
