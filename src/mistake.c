/**
 * @file mistake.c
 * @brief Say what the program did wrong: keep the first mistake of its description, or report
 *   the one of a command that runs. What the user did wrong is in refusal.c.
 *
 * Each function writes the whole text at once, so that nothing follows a name that had no room.
 */

#include <stdio.h>
#include <string.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "output.h"

/**
 * Take the last letter off a mistake that had no room for all of its bytes. A name of the
 * program can be that long, and the beginning of a mistake says the most.
 *
 * @param char *mistake
 *   The mistake, as snprintf() wrote it into CONSOLE_MISTAKE_SIZE bytes.
 * @param int length
 *   What snprintf() gave back.
 */
static void drop_half_letter(char *mistake, int length) {
  if ((size_t)length < CONSOLE_MISTAKE_SIZE) {
    return;
  }
  size_t cut_length = strlen(mistake);
  size_t whole_length = st_text_start(mistake, cut_length);
  mistake[whole_length] = '\0';
}

/** {@inheritdoc} */
void console_internal_keep_mistake(struct console *console, const char *text) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "%s", text);
  drop_half_letter(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_command_mistake(struct console *console, const char *command_name, const char *text) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': %s", command_name, text);
  drop_half_letter(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_name_mistake(struct console *console, const char *command_name, const char *name, const char *text) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s", command_name, name, text);
  drop_half_letter(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_pair_mistake(const struct console_command *command, const char *name, const char *text, const char *second_text) {
  struct console *console = command->console;
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': '%s' %s '%s'.", command->name, name, text, second_text);
  drop_half_letter(console->mistake, length);
}

/** {@inheritdoc} */
void console_internal_keep_taken_name(struct console *console, const char *command_name, const char *name) {
  int length = snprintf(console->mistake, sizeof(console->mistake), "the command '%s': the name '%s' is taken by the library.", command_name, name);
  drop_half_letter(console->mistake, length);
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
  drop_half_letter(text, length);
  console_internal_fail_command(console, text);
}

/** {@inheritdoc} */
void console_internal_report_problem(struct console *console, const char *thing, const char *problem) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  int length = snprintf(mistake, sizeof(mistake), "%s %s.", thing, problem);
  drop_half_letter(mistake, length);
  console_internal_report_mistake(console, mistake);
}

/** {@inheritdoc} */
void console_internal_report_wrong_question(const struct console_command *command, const char *name, const char *text) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  int length = snprintf(mistake, sizeof(mistake), "the command '%s': it asked for '%s'%s", command->name, name, text);
  drop_half_letter(mistake, length);
  console_internal_fail_command(command->console, mistake);
}

/** {@inheritdoc} */
void console_internal_report_missing_name(const struct console_command *command) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  int length = snprintf(mistake, sizeof(mistake), "the command '%s': it asked for a value without a name.", command->name);
  drop_half_letter(mistake, length);
  console_internal_fail_command(command->console, mistake);
}
