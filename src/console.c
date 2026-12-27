/**
 * @file console.c
 * @brief Make a console, and free it with everything that it owns.
 */

#include <allocator.h>
#include "describe.h"
#include "output.h"
#include "structs.h"
#include "text.h"

/** {@inheritdoc} */
struct console *console_create(const char *name, const char *version) {
  struct console *console = allocator_allocate(1, sizeof(*console));
  if (console == NULL) {
    return NULL;
  }
  // There is no command, no mistake, and nothing runs.
  *console = (struct console){.running_command = NULL};
  console_list_init(&console->commands);
  console_screen_init(&console->screen);
  console_set_streams(console, stdout, stderr);
  console->name = console_copy_text(name);
  console->version = console_copy_text(version);
  if (console->name == NULL || console->version == NULL) {
    console_destroy(console);
    return NULL;
  }
  return console;
}

/** {@inheritdoc} */
void console_destroy(struct console *console) {
  if (console == NULL) {
    return;
  }
  for (size_t i = 0; i < console->commands.count; i++) {
    console_command_destroy(console->commands.elements[i]);
  }
  allocator_free(console->commands.elements);
  allocator_free(console->name);
  allocator_free(console->version);
  allocator_free(console);
}
