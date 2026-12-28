/**
 * @file mistake.c
 * @brief Say what the program did wrong: keep the first mistake of its description, or report
 *   the one of a command that runs. What the user did wrong is in refusal.c.
 *
 * Each function writes the whole text at once, so that nothing follows a name that had no room.
 */

#include <stdint.h>
#include <stdio.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "output.h"

/**
 * The room for what was done and what is wrong with it.
 */
#define PROBLEM_SIZE 100

/**
 * End a mistake with a whole letter when it had no room for all of its bytes. A name of the
 * program can be that long.
 *
 * @param char *mistake
 *   The mistake, as snprintf() wrote it into CONSOLE_MISTAKE_SIZE bytes.
 * @param int length
 *   What snprintf() gave back.
 */
static void end_mistake(char *mistake, int length) {
  // A mistake that is cut is still reported: its beginning says the most.
  (void)st_end_cut_text(mistake, CONSOLE_MISTAKE_SIZE, length);
}

/** {@inheritdoc} */
void console_internal_keep_mistake(struct console *console, const char *text) {
  // It fits: the text is a short one of the library.
  (void)st_copy_start(text, SIZE_MAX, console->mistake, sizeof(console->mistake));
}

/** {@inheritdoc} */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': %s", command_name, text);
  end_mistake(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_name_mistake(struct console *console, const char *command_name, const char *name, const char *text) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s", command_name, name, text);
  end_mistake(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_pair_mistake(const struct console_command *command, const char *name, const char *text, const char *second_text) {
  struct console *console = command->console;
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s '%s'.", command->name, name, text, second_text);
  end_mistake(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_taken_name(struct console *console, const char *command_name, const char *name) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': the name '%s' is taken by the library.", command_name, name);
  end_mistake(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_fail_command(struct console *console, const char *error) {
  console_internal_write_error(console, error);
  // Without a command, the next one doesn't fail for it: each starts at 0.
  console->has_command_mistake = 1;
}

/** {@inheritdoc} */
void console_internal_report_mistake(struct console *console, const char *mistake) {
  char text[CONSOLE_MISTAKE_SIZE];
  int length = 0;
  if (console->running_command == NULL) {
    length = snprintf(text, sizeof(text), "the program %s", mistake);
  } else {
    length = snprintf(text, sizeof(text), "the command '%s': it %s", console->running_command->name, mistake);
  }
  end_mistake(text, length);
  console_internal_fail_command(console, text);
}

/** {@inheritdoc} */
void console_internal_report_problem(struct console *console, const char *thing, const char *problem) {
  char mistake[PROBLEM_SIZE];
  // It fits: both are short texts of the library, with at most 59 bytes together.
  (void)snprintf(mistake, sizeof(mistake), "%s %s.", thing, problem);
  console_internal_report_mistake(console, mistake);
}

/** {@inheritdoc} */
void console_internal_report_wrong_question(const struct console_command *command, const char *name, const char *text) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  int length = snprintf(mistake, sizeof(mistake), "the command '%s': it asked for '%s'%s", command->name, name, text);
  end_mistake(mistake, length);
  console_internal_fail_command(command->console, mistake);
}

/** {@inheritdoc} */
void console_internal_report_missing_name(const struct console_command *command) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  int length = snprintf(mistake, sizeof(mistake), "the command '%s': it asked for a value without a name.", command->name);
  end_mistake(mistake, length);
  console_internal_fail_command(command->console, mistake);
}
