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
 * @file console_fields.h
 * @brief What the library knows about a program, and the names that can stand in the place of a
 *   command.
 */

#ifndef CONSOLE_FIELDS_H
#define CONSOLE_FIELDS_H

#include <stdbool.h>
#include <stdio.h>
#include <allocator_list_type.h>
#include "../include/console.h"
#include "mistake.h"
#include "screen.h"

/**
 * The library's own command, and an option of it. library_options.h has all of them.
 */
#define CONSOLE_HELP_NAME "help"

/**
 * That option as the user writes it.
 */
#define CONSOLE_HELP_OPTION "--" CONSOLE_HELP_NAME

/**
 * The library's option that stands without a command.
 */
#define CONSOLE_VERSION_NAME "version"

/**
 * That option as the user writes it.
 */
#define CONSOLE_VERSION_OPTION "--" CONSOLE_VERSION_NAME

/**
 * A program. It owns its texts and its commands.
 */
struct console {

  /**
   * The program's name; NULL when it is missing, which is a mistake.
   *
   * @var char *name.
   */
  char *name;

  /**
   * The program's version; NULL when it or the name is missing.
   *
   * @var char *version.
   */
  char *version;

  /**
   * Its commands, each a struct console_command *, in the order they were described. Only
   * command.c looks inside.
   *
   * @var struct allocator_list commands.
   */
  struct allocator_list commands;

  /**
   * The first mistake of the description; empty without one.
   *
   * @var char mistake[CONSOLE_MISTAKE_SIZE].
   */
  char mistake[CONSOLE_MISTAKE_SIZE];

  /**
   * The command that runs now; NULL when none does. When a command runs another
   * one, it is the inner one.
   *
   * @var const struct console_command *running_command.
   */
  const struct console_command *running_command;

  /**
   * true when the command that runs asked for something it doesn't have, or
   * described something.
   *
   * @var bool has_command_mistake.
   */
  bool has_command_mistake;

  /**
   * Where results go. It is the program's, and is never closed here.
   *
   * @var FILE *output.
   */
  FILE *output;

  /**
   * Where errors go. It is the program's, and is never closed here.
   *
   * @var FILE *error_output.
   */
  FILE *error_output;

  /**
   * Shows the messages of liblogger on the error output while a command runs.
   *
   * @var struct console_screen screen.
   */
  struct console_screen screen;
};

#endif // CONSOLE_FIELDS_H
