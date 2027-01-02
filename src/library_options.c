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
 * @file library_options.c
 * @brief The options that the library has itself.
 */

#include <stdbool.h>
#include <str.h>
#include "console_fields.h"
#include "library_options.h"

/**
 * The options, in the order of the help.
 */
static const struct console_library_option library_options[CONSOLE_LIBRARY_OPTION_COUNT] = {
  {
    .name = CONSOLE_HELP_NAME,
    .description = "shows this help",
    .is_of_every_command = true,
    .replaces_command = true,
    .lowest_level = LOGGER_NOTICE,
  },
  {
    .name = "quiet",
    .description = "shows results and errors only",
    .is_of_every_command = true,
    .lowest_level = LOGGER_ERROR,
  },
  {
    .name = "verbose",
    .description = "shows details too",
    .is_of_every_command = true,
    .lowest_level = LOGGER_DEBUG,
  },
  {
    .name = CONSOLE_VERSION_NAME,
    .description = "shows the version",
    .replaces_command = true,
    .lowest_level = LOGGER_NOTICE,
  },
};

/** {@inheritdoc} */
const struct console_library_option* console_internal_get_library_options(void) {
  return library_options;
}

/** {@inheritdoc} */
const struct console_library_option* console_internal_find_library_option(const char *text, size_t length) {
  const char *name = str_text_after(text, "--");
  if (name == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < CONSOLE_LIBRARY_OPTION_COUNT; i++) {
    if (str_is_same_text(name, length - 2, library_options[i].name)) {
      return &library_options[i];
    }
  }
  return NULL;
}
