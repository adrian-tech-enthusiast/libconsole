/**
 * @file closest.h
 * @brief Find the name that a user probably meant.
 */
#ifndef CLOSEST_H
#define CLOSEST_H

#include <stddef.h>

/**
 * A search for the name that is closest to what the user typed.
 */
struct console_closest {

  /**
   * What the user typed, without the hyphens in front.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number of its bytes.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The closest name so far; NULL while none is close.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * A name is closer when it takes fewer changes than this.
   *
   * @var size_t change_limit.
   */
  size_t change_limit;
};

/**
 * Start a search.
 *
 * A name is close when at most half of the letters typed, and never more than
 * three, have to be added, dropped or changed.
 *
 * @param struct console_closest *closest
 *   The search.
 * @param const char *text
 *   What the user typed. Hyphens in front don't count.
 * @param size_t length
 *   The number of its bytes, with those hyphens.
 */
void console_internal_closest_start(struct console_closest *closest, const char *text, size_t length);

/**
 * Compare one more name. Of two that are as close, the first one stays.
 *
 * @param struct console_closest *closest
 *   The search.
 * @param const char *name
 *   The name, without hyphens in front and at most CONSOLE_MAX_NAME_LENGTH
 *   characters long. The search keeps it, and doesn't copy it.
 */
void console_internal_closest_compare(struct console_closest *closest, const char *name);

#endif // CLOSEST_H
