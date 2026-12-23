#include <allocator.h>
#include "../include/console.h"
#include "structs.h"
#include "text.h"

/** {@inheritdoc} */
struct console *console_create(const char *name, const char *version) {
  struct console *console = allocator_allocate(1, sizeof(struct console));
  if (console == NULL) {
    return NULL;
  }
  console->name = console_copy_text(name);
  console->version = console_copy_text(version);
  if ((console->name == NULL) || (console->version == NULL)) {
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
  allocator_free(console->name);
  allocator_free(console->version);
  allocator_free(console);
}
