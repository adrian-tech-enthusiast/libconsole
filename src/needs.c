/**
 * @file needs.c
 * @brief Connect each option with the one that it needs, before a run: then everything is
 *   described.
 */

#include <string.h>
#include "command.h"
#include "console_fields.h"
#include "mistake.h"
#include "needs.h"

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
    console_internal_keep_name_mistake(command->console, command->name, item->needed_name, "isn't described.");
    return 1;
  }
  if (needed_item == item || needed_item->role == CONSOLE_ROLE_ARGUMENT) {
    console_internal_keep_pair_mistake(command, item->name, "can't need", item->needed_name);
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

/**
 * Find a command that is going to be changed.
 *
 * @param struct console *console
 *   The console, which owns the command.
 * @param size_t index
 *   The command's place in the console's list.
 *
 * @return struct console_command*
 *   The command.
 */
static struct console_command* command_at(struct console *console, size_t index) {
  return console->commands.elements[index];
}

/** {@inheritdoc} */
void console_internal_connect_needs(struct console *console) {
  if (console->mistake[0] != '\0') {
    return;
  }
  for (size_t i = 0; i < console->commands.count; i++) {
    const struct console_command *command = command_at(console, i);
    if (connect_command(command) != 0) {
      return;
    }
  }
}
