/**
 * @file screen.c
 * @brief Show the messages of liblogger on stderr while a command runs.
 */

#include "screen.h"

/** {@inheritdoc} */
void console_screen_init(struct console_screen *screen) {
  screen->stream.form = LOGGER_SHORT;
  screen->stream.write_time = NULL;
  screen->destination.write_message = logger_write_to_stream;
  screen->destination.context = &screen->stream;
  screen->destination.lowest_level = LOGGER_NOTICE;
  screen->is_on = 0;
}

/** {@inheritdoc} */
int console_screen_set(struct console_screen *screen, int is_on, enum logger_level lowest_level) {
  // The logger reads the destination as long as it has it, so it can't change then.
  if (screen->is_on != 0 && logger_remove(&screen->destination) != 0) {
    return 1;
  }
  screen->is_on = 0;
  screen->destination.lowest_level = lowest_level;
  if (is_on == 0) {
    return 0;
  }
  int status = logger_add(&screen->destination);
  screen->is_on = (status == 0) ? 1 : 0;
  return status;
}
