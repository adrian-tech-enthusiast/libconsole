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
 * @file console.h
 * @brief Describe the commands and options of a program, and run the one the
 *   user asks for.
 *
 * A program creates a console, describes its commands and their options, calls
 * console_run() and returns what that gives. The library reads and checks the
 * command line, writes the help, and gives every error one shape.
 *
 * The functions that describe return no error. The first mistake is kept, and
 * console_run() reports it whichever command is asked for. A wrong name in .needs is
 * found by the run itself, so every other mistake comes before it.
 *
 * Every text given to a function that describes is copied. One thread at a time
 * uses a console.
 *
 * Results go to stdout, with console_print() and console_print_formatted(). Messages go
 * through liblogger, with logger_log(), and console_run() shows them on stderr while a
 * command runs. So those of every library that the command uses are shown too.
 *
 * A program has one console. A command that runs a command of another console shows
 * each message twice.
 *
 * README.md says what the library takes from each of these, and what it doesn't:
 *
 * @see https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/V1_chap12.html
 *   POSIX.1-2024, Base Definitions, section 12.2, Utility Syntax Guidelines (2024).
 * @see https://www.gnu.org/prep/standards/html_node/Command_002dLine-Interfaces.html
 *   GNU Coding Standards, section 4.8, Standards for Command Line Interfaces.
 * @see https://sourceware.org/glibc/manual/2.44/html_node/Argument-Syntax.html
 *   The GNU C Library 2.44, section 26.1.1, Program Argument Syntax Conventions
 *   (2026).
 * @see https://www.rfc-editor.org/rfc/rfc5424
 *   RFC 5424, The Syslog Protocol (2009), section 6.2.1, for the levels.
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   RFC 3629, UTF-8, a transformation format of ISO 10646 (2003), section 3.
 */

#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * A program: its name and its commands.
 */
struct console;

/**
 * One command of a program: its options and its arguments.
 */
struct console_command;

/**
 * What the user gave to the command that runs, already checked.
 */
struct console_input;

/**
 * A table of results, while a command fills it.
 */
struct console_table;

/**
 * How a program ends.
 */
enum console_exit_code {

  /**
   * The command did its work.
   */
  CONSOLE_SUCCESS = 0,

  /**
   * The command failed, or the program describes its commands wrongly.
   */
  CONSOLE_FAILURE = 1,

  /**
   * The command line was refused. The usage line follows, so a command that returns
   * the exit code of a run inside it prints a second one.
   */
  CONSOLE_INVALID = 2,
};

/**
 * How many times an option or an argument is given.
 *
 * An argument is refused when it is given once more than that. An option never is: the user can
 * give each one again, all its values are kept, and the last one counts. So for an option,
 * CONSOLE_REPEATED and CONSOLE_AT_LEAST_ONCE change two things only: the help calls it repeatable,
 * and it can't have a default.
 */
enum console_use {

  /**
   * It can be left out. An argument is given at most once.
   */
  CONSOLE_OPTIONAL,

  /**
   * It has to be given. An argument is given exactly once.
   */
  CONSOLE_REQUIRED,

  /**
   * It can be left out, or given any number of times.
   */
  CONSOLE_REPEATED,

  /**
   * It has to be given, once or more.
   */
  CONSOLE_AT_LEAST_ONCE,
};

/**
 * A program, as it describes itself. The library copies the texts.
 *
 *   static const struct console_program program = {.name = "photos", .version = "1.2.0"};
 */
struct console_program {

  /**
   * Its name. Not empty.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Its version. Not empty.
   *
   * @var const char *version.
   */
  const char *version;
};

/**
 * An option, as a program describes it. The library copies the texts.
 *
 *   static const struct console_option quality = {
 *     .name = "quality",
 *     .value_name = "x",
 *     .description = "how much detail is kept",
 *     .default_value = "0.9",
 *   };
 *
 * A flag takes no value. So it has only a name, a description and an option that it
 * needs, and everything else is a mistake.
 */
struct console_option {

  /**
   * Its name, without its two hyphens.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * A word for its value, such as "dir" or "YYYY-MM-DD": up to 63 letters, digits and
   * hyphens. The help and the errors write <dir>.
   *
   * @var const char *value_name.
   */
  const char *value_name;

  /**
   * What it does, in one line.
   *
   * @var const char *description.
   */
  const char *description;

  /**
   * How many times it is given; CONSOLE_OPTIONAL when it is left out here.
   *
   * @var enum console_use use.
   */
  enum console_use use;

  /**
   * Its value when the user gives none; NULL for no default. It is written and checked as
   * a value of the user is. Only an option that is CONSOLE_OPTIONAL can have one.
   *
   * @var const char *default_value.
   */
  const char *default_value;

  /**
   * The name of another option of the command, without its two hyphens; NULL for none.
   * When the user gives this option and not the other one, the command line is refused.
   * A default isn't given by the user: this option needs nothing when it only has its
   * default, and the other one isn't there when it only has its own.
   *
   * The other option can be described later. An argument can't be needed.
   *
   * @var const char *needs.
   */
  const char *needs;
};

/**
 * An argument, as a program describes it: a value without a name in front of it. The
 * library copies the texts.
 */
struct console_argument {

  /**
   * Its name. The library writes <photo> for "photo".
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * What it is, in one line.
   *
   * @var const char *description.
   */
  const char *description;

  /**
   * How many times it is given; CONSOLE_OPTIONAL when it is left out here.
   *
   * @var enum console_use use.
   */
  enum console_use use;

  /**
   * Its value when the user gives none, as for an option; NULL for no default.
   *
   * @var const char *default_value.
   */
  const char *default_value;
};

/**
 * The work of one command. It starts only when the whole command line is right.
 *
 * It returns, and doesn't call exit(): the end of the run looks whether all results could
 * be written, and after an exit() nobody does.
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   What the user gave. It is gone when the function returns.
 * @param void *context
 *   What the program gave to console_add_command().
 *
 * @return enum console_exit_code
 *   How the command ends, and the program with it. A program has no exit codes of its own:
 *   any other number counts as CONSOLE_FAILURE.
 *   CONSOLE_FAILURE says that the work wasn't done. The library adds nothing to it, so
 *   the function sends the reason before that, as an error.
 *   CONSOLE_INVALID says that the values are wrong, such as two that don't fit
 *   together. The library then prints how to use the command, and the function
 *   sends the reason before that, as an error.
 */
typedef enum console_exit_code (*console_command_function)(struct console *console, const struct console_input *input, void *context);

/**
 * Create a console.
 *
 * A name or a version that is missing is a mistake of the description, so console_run()
 * reports it.
 *
 * @param const struct console_program *program
 *   The program. NULL is a program without a name.
 *
 * @return struct console*
 *   The console, which console_destroy() frees; NULL when there is no memory left.
 */
struct console* console_create(const struct console_program *program);

/**
 * Free a console and everything described in it, and set the pointer to it to NULL.
 *
 * A command that runs can't free its own console: that does nothing but print an error, and
 * the run ends in CONSOLE_FAILURE. The pointer stays then, and the program frees the console
 * after the run.
 *
 * @param struct console **console
 *   The address of the pointer to the console. NULL does nothing, and so does a pointer that is
 *   NULL.
 */
void console_destroy(struct console **console);

/**
 * Describe a command.
 *
 * A name, also that of an option or an argument, has up to 63 lower-case letters,
 * digits and hyphens, and starts with a letter. "help" is the library's. Two options or
 * arguments of one command with the same name are a mistake; two commands may share one.
 *
 * @param struct console *console
 *   The console.
 * @param const char *name
 *   The command's name, which no other command has.
 * @param const char *description
 *   What it does, in one line.
 * @param console_command_function run
 *   The function that does it.
 * @param void *context
 *   Handed to that function as it is. It may be NULL.
 *
 * @return struct console_command*
 *   The command, for the functions below. The console owns it. NULL after a
 *   mistake, which console_run() reports, and while a command runs; every function
 *   below takes that NULL and does nothing.
 */
struct console_command* console_add_command(struct console *console, const char *name, const char *description, console_command_function run, void *context);

/**
 * Describe an option without a value, such as --force. All options are long ones,
 * as in section 4.8 of the GNU Coding Standards.
 *
 * "help", "quiet" and "verbose" are the library's.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_option *flag
 *   The flag. Its .value_name and .default_value are NULL, and its .use is
 *   CONSOLE_OPTIONAL: that is what they are when they are left out.
 */
void console_add_flag(struct console_command *command, const struct console_option *flag);

/**
 * Describe an option whose value is a text that isn't empty, such as
 * --out <dir>.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_option *option
 *   The option.
 */
void console_add_text_option(struct console_command *command, const struct console_option *option);

/**
 * Describe an option whose value is a whole number, such as --width <n>: digits
 * only, without a sign.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_option *option
 *   The option.
 * @param uint64_t minimum
 *   The smallest number it takes. 0 is no limit. Two limits in the wrong order are a
 *   mistake.
 * @param uint64_t maximum
 *   The largest number it takes. UINT64_MAX is no limit.
 */
void console_add_number_option(struct console_command *command, const struct console_option *option, uint64_t minimum, uint64_t maximum);

/**
 * Describe an option whose value is a decimal number, such as --quality <x>.
 *
 * It starts with a digit and may have a dot and an exponent: 0.5 and 1e-3, but
 * not .5, +1, 0x2, inf or nan. A minus sign may stand before the digit when the
 * minimum is below 0. The dot stays a dot when the program calls setlocale(), also
 * for a language that writes 0,5.
 *
 * A number that a double can't hold is refused: 1e999, and also 1e-400, which would
 * become 0.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_option *option
 *   The option.
 * @param double minimum
 *   The smallest number it takes. -INFINITY is no limit. Two limits in the wrong order are
 *   a mistake.
 * @param double maximum
 *   The largest number it takes. INFINITY is no limit.
 */
void console_add_decimal_option(struct console_command *command, const struct console_option *option, double minimum, double maximum);

/**
 * Describe an option whose value is one of a list of words, such as
 * --format <name>.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_option *option
 *   The option.
 * @param const char *const *choices
 *   The words, choice_count of them, each one different and not empty. They are copied.
 * @param size_t choice_count
 *   The number of words, at least 1.
 */
void console_add_choice_option(struct console_command *command, const struct console_option *option, const char *const *choices, size_t choice_count);

/**
 * Describe an argument, a value without a name in front of it: a text that isn't
 * empty.
 *
 * Arguments are given in the order they are described. One that must be given
 * can't follow one that may be left out, and only the last can be repeated.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_argument *argument
 *   The argument.
 */
void console_add_argument(struct console_command *command, const struct console_argument *argument);

/**
 * Describe an argument that is one of a list of words.
 *
 * @param struct console_command *command
 *   The command.
 * @param const struct console_argument *argument
 *   The argument.
 * @param const char *const *choices
 *   The words, choice_count of them, each one different and not empty. They are copied.
 * @param size_t choice_count
 *   The number of words, at least 1.
 */
void console_add_choice_argument(struct console_command *command, const struct console_argument *argument, const char *const *choices, size_t choice_count);

/**
 * Read the command line, and run the command it asks for.
 *
 * The first argument is the command. Everything is checked before it runs, and
 * a command line that is wrong is refused on stderr: one line says why, and a
 * second one how to use the command. The options stand behind the command, and only
 * --help and --version can stand in its place.
 *
 * It follows guidelines 7, 10, 11 and 13 of POSIX, section 12.2: the value of an
 * option can't be left out, "--" ends the options, their order doesn't matter, and
 * "-" alone is an argument. The form --name=value is that of the GNU C Library,
 * section 26.1.1.
 *
 * "help" and "--help" print the commands of the program, "help" and a command or
 * "--help" after it print what the command takes, and "--version" prints the
 * program's name and version, as in sections 4.8.1 and 4.8.2 of the GNU Coding
 * Standards. What follows "--help" or "--version" in the place of a command is ignored,
 * as those sections ask. "help" is a command, and refuses a word that it doesn't know.
 * Without any argument, the commands are printed on stderr and the command line counts as
 * refused.
 *
 * While a command runs, the messages of liblogger are shown on stderr: errors,
 * warnings and notices. With --quiet, only errors are, and what is more important;
 * with --verbose, everything is. Every command understands the two, and the last
 * one counts. A line that this function prints by itself is an error, and is shown
 * under --quiet too.
 *
 * To show them, this function adds a destination to the logger, and removes it when
 * the command returns. So no other thread may use the logger at those two moments:
 * a command waits for its threads before it returns, and also before it runs another
 * command. And the function of a destination can't call this one: the logger lets it add none.
 *
 * A command that runs can't describe anything: that comes before. Every function
 * that describes then changes nothing and prints an error, and the run ends in
 * CONSOLE_FAILURE.
 *
 * A command can call this function to run another one. Each of the two runs ends in
 * its own exit code, and the outer command decides what the inner one's means. The
 * inner run shows the same messages as the outer one, unless its own command line
 * has --quiet or --verbose.
 *
 * @param struct console *console
 *   The console.
 * @param int argc
 *   The number of arguments, as main() receives it.
 * @param char **argv
 *   The arguments, as main() receives them.
 *
 * @return int
 *   One of enum console_exit_code, for main() to return. CONSOLE_INVALID when the
 *   command line is refused, or the command returns it. CONSOLE_FAILURE when the
 *   command fails, when the console is NULL, when the description has a mistake,
 *   when there is no memory left, or when the logger can't take the messages: it has
 *   LOGGER_DESTINATION_LIMIT destinations, or one of them started this run. When
 *   stdout could not be written, an error says so, and CONSOLE_FAILURE takes the
 *   place of CONSOLE_SUCCESS.
 */
int console_run(struct console *console, int argc, char **argv);

/**
 * Tell whether the user gave a flag or an option.
 *
 * This function and the eleven below read what the user gave. Each takes the description
 * that the command has of an option or an argument: the same struct that described it, so
 * that the compiler finds a wrong one.
 *
 *   uint64_t pixels = console_input_number(input, &width);
 *
 * Each command has its own options, and only the name of a description is compared. So the
 * description of another command's option asks for the option of that name in this command.
 * When this one has none, or its value is of another kind, that is a mistake of the program:
 * the function prints an error and gives false, 0 or NULL, and console_run() ends in
 * CONSOLE_FAILURE.
 *
 * NULL in place of the input gives the same, but in silence: without it there is no console
 * that could report it.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The flag or option.
 *
 * @return bool
 *   true when it was given, once or more. A default doesn't count.
 */
bool console_input_is_given(const struct console_input *input, const struct console_option *option);

/**
 * Count how many times the user gave an option that can be repeated. Whether one was given
 * at all is the question of console_input_is_given().
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 *
 * @return size_t
 *   The count. A default doesn't count.
 */
size_t console_input_count(const struct console_input *input, const struct console_option *option);

/**
 * Get the value of an option that takes a text or one of a list of words.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 *
 * @return const char*
 *   The last value given, or the default; NULL without either. It is valid until
 *   the command returns.
 */
const char* console_input_text(const struct console_input *input, const struct console_option *option);

/**
 * Get the value of an option that takes a whole number.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 *
 * @return uint64_t
 *   The last value given, or the default; 0 without either.
 */
uint64_t console_input_number(const struct console_input *input, const struct console_option *option);

/**
 * Get the value of an option that takes a decimal number.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 *
 * @return double
 *   The last value given, or the default; 0 without either.
 */
double console_input_decimal(const struct console_input *input, const struct console_option *option);

/**
 * Get one of the values of a repeated option that takes a text or one of a list of words.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 * @param size_t index
 *   Which one, from 0, in the order they were given.
 *
 * @return const char*
 *   The value; NULL when there are not that many.
 */
const char* console_input_text_at(const struct console_input *input, const struct console_option *option, size_t index);

/**
 * Get one of the values of a repeated option that takes a whole number.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 * @param size_t index
 *   Which one, from 0, in the order they were given.
 *
 * @return uint64_t
 *   The value; 0 when there are not that many.
 */
uint64_t console_input_number_at(const struct console_input *input, const struct console_option *option, size_t index);

/**
 * Get one of the values of a repeated option that takes a decimal number.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_option *option
 *   The option.
 * @param size_t index
 *   Which one, from 0, in the order they were given.
 *
 * @return double
 *   The value; 0 when there are not that many.
 */
double console_input_decimal_at(const struct console_input *input, const struct console_option *option, size_t index);

/**
 * Tell whether the user gave an argument.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_argument *argument
 *   The argument.
 *
 * @return bool
 *   true when it was given, once or more. A default doesn't count.
 */
bool console_input_has_argument(const struct console_input *input, const struct console_argument *argument);

/**
 * Count how many times the user gave an argument that can be repeated.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_argument *argument
 *   The argument.
 *
 * @return size_t
 *   The count. A default doesn't count.
 */
size_t console_input_argument_count(const struct console_input *input, const struct console_argument *argument);

/**
 * Get the value of an argument, which is always a text.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_argument *argument
 *   The argument.
 *
 * @return const char*
 *   The last value given, or the default; NULL without either. It is valid until
 *   the command returns.
 */
const char* console_input_argument(const struct console_input *input, const struct console_argument *argument);

/**
 * Get one of the values of a repeated argument.
 *
 * @param const struct console_input *input
 *   The input.
 * @param const struct console_argument *argument
 *   The argument.
 * @param size_t index
 *   Which one, from 0, in the order they were given.
 *
 * @return const char*
 *   The value; NULL when there are not that many.
 */
const char* console_input_argument_at(const struct console_input *input, const struct console_argument *argument, size_t index);

/**
 * Print a result to stdout, and end it with a line break.
 *
 * The bytes are printed as they are, and a % means nothing here. A text that is NULL is
 * never printed as a result: an error takes its place, and while a command runs,
 * console_run() ends in CONSOLE_FAILURE. Before a run and after it, there is only the
 * error, and the program decides how it ends.
 *
 * After a write to stdout that failed, nothing more is printed there, because the next
 * result would stand right behind half a line. The run reports it at its end. rewind()
 * and clearerr() on stdout take away the mark of such a write, so a command calls neither.
 *
 * @param struct console *console
 *   The console; NULL does nothing.
 * @param const char *text
 *   The result.
 */
void console_print(struct console *console, const char *text);

/**
 * Print a finished text that snprintf() wrote, and format nothing here: a % means nothing. The
 * command hands over what snprintf() gave, and doesn't have to check it:
 *
 *   int length = snprintf(text, sizeof(text), "%zu photos.", photo_count);
 *   console_print_formatted(console, text, length);
 *
 * It does the same as console_print(). A text that isn't whole is never printed either: an
 * error takes its place, as for one that is NULL.
 *
 * @param struct console *console
 *   The console; NULL does nothing.
 * @param const char *text
 *   The result.
 * @param int length
 *   What snprintf() gave, and nothing else: neither the size of the text's array nor a value for
 *   the text. When it is larger than the length of the text, the text was cut off. When it is
 *   smaller, it isn't what snprintf() gave. When it is negative, snprintf() failed, and nobody
 *   reads the text. An error takes the place of the text each time.
 */
void console_print_formatted(struct console *console, const char *text, int length);

/**
 * Start a table. Every function below takes the NULL of a table that couldn't be
 * made, and does nothing.
 *
 * @param struct console *console
 *   The console, which has to outlive the table.
 * @param const char *const *header
 *   The names of the columns, column_count of them. They are copied.
 * @param size_t column_count
 *   The number of columns, at least 1.
 *
 * @return struct console_table*
 *   The table, which console_table_destroy() frees; NULL when something is missing
 *   or there is no memory left. The error is printed, and console_run() ends in
 *   CONSOLE_FAILURE.
 */
struct console_table* console_table_create(struct console *console, const char *const *header, size_t column_count);

/**
 * Add the next cell. The cells fill one row after another, from left to right.
 *
 * @param struct console_table *table
 *   The table.
 * @param const char *text
 *   The cell, which is copied; "" for an empty one. Each control character, of one byte
 *   or of two, is printed as a space, so that a row stays one line. A column counts one
 *   place for each character of UTF-8 (RFC 3629, section 3), also for a letter that
 *   is wider on the screen.
 */
void console_table_add(struct console_table *table, const char *text);

/**
 * Add the next cell, a finished text that snprintf() wrote, and format nothing here.
 *
 * @param struct console_table *table
 *   The table.
 * @param const char *text
 *   The cell, as for console_table_add().
 * @param int length
 *   What snprintf() gave, and nothing else, as for console_print_formatted().
 */
void console_table_add_formatted(struct console_table *table, const char *text, int length);

/**
 * Print a table to stdout: the header, a line under it, and the rows, in columns
 * that line up.
 *
 * It looks at the whole table first. After a cell that was refused, a row that isn't full, or
 * memory that was missing, it prints the error and nothing of the table, and console_run()
 * ends in CONSOLE_FAILURE. After a write to stdout that failed it prints nothing, as
 * console_print(). When stdout fails in the middle of the table, the rest of it is missing, and
 * the run reports that.
 *
 * @param const struct console_table *table
 *   The table. It stays, and can get more rows. A second call prints the header
 *   again, together with all rows.
 */
void console_table_print(const struct console_table *table);

/**
 * Free a table, and set the pointer to it to NULL. A command frees its tables before it returns.
 *
 * @param struct console_table **table
 *   The address of the pointer to the table. NULL does nothing, and so does a pointer that is
 *   NULL.
 */
void console_table_destroy(struct console_table **table);

#endif // CONSOLE_H
