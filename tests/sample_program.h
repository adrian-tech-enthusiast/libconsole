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
 * @file sample_program.h
 * @brief A program with two commands, for the tests of the command line and of the help,
 *   and a command that does nothing.
 */

#ifndef SAMPLE_PROGRAM_H
#define SAMPLE_PROGRAM_H

#include <stdbool.h>
#include "../include/console.h"

/**
 * The room for what a command of the sample saw.
 */
#define MAX_SEEN_LENGTH 512

/**
 * How to use the program, as its usage line says after "Usage: ".
 */
#define SAMPLE_USAGE "photos <command> [options]"

/**
 * How to use its command "resize".
 */
#define SAMPLE_RESIZE_USAGE "photos resize --width <n> [options] <photo>..."

/**
 * How to use its command "list".
 */
#define SAMPLE_LIST_USAGE "photos list [options] <folder> [<order>]"

/**
 * What the commands of a sample program saw and do.
 */
struct sample_record {

  /**
   * How many times a command ran.
   *
   * @var size_t run_count.
   */
  size_t run_count;

  /**
   * What the last command saw: its name, and then each option and argument that
   * has a value, in the form name[count]=value. The count is 0 for a default.
   *
   * @var char seen[MAX_SEEN_LENGTH].
   */
  char seen[MAX_SEEN_LENGTH];

  /**
   * 1 when a value was outside its limits or the functions didn't agree about
   * it; otherwise 0.
   *
   * @var bool has_wrong_value.
   */
  bool has_wrong_value;

  /**
   * What the commands return.
   *
   * @var enum console_exit_code exit_code.
   */
  enum console_exit_code exit_code;
};

/**
 * Create a program for photos, with two commands and an option of every kind.
 *
 * @param struct sample_record *record
 *   Receives what the commands see. It starts empty, with 0 to return.
 *
 * @return struct console*
 *   The program, which console_destroy() frees; NULL when there is no memory
 *   left for the console itself.
 */
struct console* create_sample_program(struct sample_record *record);

/**
 * Create the console of the program "photos 1.2.0", which describes nothing yet.
 *
 * @return struct console*
 *   The console, which console_destroy() frees; NULL when there is no memory left.
 */
struct console* create_photos_console(void);

/**
 * Do nothing but count the run, as the command of a test.
 *
 * @param struct console *console
 *   Not used.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A size_t that counts the runs, or NULL.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
enum console_exit_code count_run(struct console *console, const struct console_input *input, void *context);

/**
 * Give the usage line that follows a refusal of the sample program.
 *
 * @param const char *name
 *   The first argument of the command line that is refused.
 *
 * @return const char*
 *   One of the texts above: the command's when the first argument names one.
 */
const char* find_sample_usage(const char *name);

#endif // SAMPLE_PROGRAM_H
