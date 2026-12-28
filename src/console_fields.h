/**
 * @file console_fields.h
 * @brief What the library knows about a program, and the names of its own options.
 */

#ifndef CONSOLE_FIELDS_H
#define CONSOLE_FIELDS_H

#include <stdio.h>
#include "../include/console.h"
#include "list.h"
#include "mistake.h"
#include "screen.h"

/**
 * The library's own command, and its option of every command.
 */
#define CONSOLE_HELP_NAME "help"

/**
 * That option as the user writes it.
 */
#define CONSOLE_HELP_OPTION "--" CONSOLE_HELP_NAME

/**
 * The option of every command that shows errors only.
 */
#define CONSOLE_QUIET_NAME "quiet"

/**
 * That option as the user writes it.
 */
#define CONSOLE_QUIET_OPTION "--" CONSOLE_QUIET_NAME

/**
 * The option of every command that shows details too.
 */
#define CONSOLE_VERBOSE_NAME "verbose"

/**
 * That option as the user writes it.
 */
#define CONSOLE_VERBOSE_OPTION "--" CONSOLE_VERBOSE_NAME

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
   * Its commands, each a struct console_command, in the order they were
   * described.
   *
   * @var struct console_list commands.
   */
  struct console_list commands;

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
   * 1 when the command that runs asked for something it doesn't have, or
   * described something; otherwise 0.
   *
   * @var int has_command_mistake.
   */
  int has_command_mistake;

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
