#ifndef SAMPLE_PROGRAM_H
#define SAMPLE_PROGRAM_H

#include "../include/console.h"

/**
 * The room for what a command of the sample saw.
 */
#define MAX_SEEN_LENGTH 512

/**
 * What the commands of a sample program saw and do.
 */
struct sample_record {

  /**
   * How many times a command ran.
   *
   * @var int run_count.
   */
  int run_count;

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
   * @var int has_wrong_value.
   */
  int has_wrong_value;

  /**
   * What the commands return.
   *
   * @var int exit_code.
   */
  int exit_code;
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
struct console *create_sample_program(struct sample_record *record);

#endif // SAMPLE_PROGRAM_H
