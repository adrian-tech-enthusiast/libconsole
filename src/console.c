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
 * @file console.c
 * @brief Make a console, and free it with everything that it owns.
 */

#include <stdbool.h>
#include <stdio.h>
#include <allocator.h>
#include <strutils.h>
#include "command.h"
#include "console_fields.h"
#include "list.h"
#include "mistake.h"
#include "output.h"
#include "screen.h"

/**
 * Copy the name and the version of a program. When one is missing, that is kept as the
 * mistake of the description, and console_run() reports it before it needs one of them.
 *
 * @param struct console *console
 *   The console, which has no mistake yet.
 * @param const struct console_program *program
 *   The program, or NULL, which has no name.
 *
 * @return bool
 *   true on success, also after a mistake. false when there is no memory left.
 */
static bool copy_texts(struct console *console, const struct console_program *program) {
  if (program == NULL || st_is_empty(program->name)) {
    console_internal_keep_mistake(console, "the program has no name.");
    return true;
  }
  if (st_is_empty(program->version)) {
    console_internal_keep_mistake(console, "the program has no version.");
    return true;
  }
  console->name = st_copy_string(program->name);
  console->version = st_copy_string(program->version);
  return console->name != NULL && console->version != NULL;
}

/**
 * Free a console that runs nothing, and everything described in it.
 *
 * @param struct console *console
 *   The console.
 */
static void destroy_console(struct console *console) {
  for (size_t i = 0; i < console->commands.count; i++) {
    console_internal_command_destroy(console->commands.elements[i]);
  }
  allocator_free(console->commands.elements);
  allocator_free(console->name);
  allocator_free(console->version);
  allocator_free(console);
}

/** {@inheritdoc} */
struct console* console_create(const struct console_program *program) {
  struct console *console = allocator_allocate(1, sizeof(*console));
  if (console == NULL) {
    return NULL;
  }

  // There is no command, no mistake, and nothing runs.
  *console = (struct console){.running_command = NULL};
  console_internal_list_init(&console->commands);
  console_internal_screen_init(&console->screen);
  console_internal_set_streams(console, stdout, stderr);
  if (!copy_texts(console, program)) {
    destroy_console(console);
    return NULL;
  }
  return console;
}

/** {@inheritdoc} */
void console_destroy(struct console **console) {
  if (console == NULL || *console == NULL) {
    return;
  }

  // The run goes on after its command, and still needs the console.
  if ((*console)->running_command != NULL) {
    console_internal_report_mistake(*console, "freed its own console.");
    return;
  }
  destroy_console(*console);
  *console = NULL;
}
