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
 * @file table_unit_tests.c
 * @brief Test the tables that a command prints.
 */

#include <stdbool.h>
#include <stddef.h>
#include <test.h>
#include <test_surroundings.h>
#include "capture.h"
#include "sample_program.h"
#include "table_unit_tests.h"

/**
 * The function that most of these tests check.
 */
#define SUBJECT "console_table_print()"

/**
 * The most columns of a table here.
 */
#define MAX_COLUMN_COUNT 4

/**
 * The most cells of a table here, without the header.
 */
#define MAX_CELL_COUNT 12

/**
 * What stands in front of a mistake of the command "show".
 */
#define COMMAND_ERROR "Error: the command 'show': it has a table "

/**
 * A cell, and which function adds it.
 */
struct cell {

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What snprintf() gave, for console_table_add_formatted(); 0 for console_table_add().
   *
   * @var int length.
   */
  int length;
};

/**
 * A table, and what it prints.
 */
struct table_case {

  /**
   * What the case shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The names of the columns.
   *
   * @var const char *header[MAX_COLUMN_COUNT].
   */
  const char *header[MAX_COLUMN_COUNT];

  /**
   * The number of columns.
   *
   * @var size_t column_count.
   */
  size_t column_count;

  /**
   * The cells.
   *
   * @var struct cell cells[MAX_CELL_COUNT].
   */
  struct cell cells[MAX_CELL_COUNT];

  /**
   * The number of cells.
   *
   * @var size_t cell_count.
   */
  size_t cell_count;

  /**
   * What stdout gets.
   *
   * @var const char *results.
   */
  const char *results;

  /**
   * What stderr gets. When it is empty, the run ends in CONSOLE_SUCCESS; otherwise
   * in CONSOLE_FAILURE.
   *
   * @var const char *errors.
   */
  const char *errors;
};

/**
 * The tables that are printed.
 */
static const struct table_case table_cases[] = {
  {"two columns", {"Photo", "Size"}, 2, {{"caf\xC3\xA9.jpeg", 0}, {"900 KB", 6}, {"sea.jpeg", 0}, {"2.1 MB", 6}}, 4, "Photo      Size\n---------  ------\ncaf\xC3\xA9.jpeg  900 KB\nsea.jpeg   2.1 MB\n", ""},
  {"no rows", {"Photo", "Size"}, 2, {{NULL, 0}}, 0, "Photo  Size\n-----  ----\n", ""},
  {"one column", {"Photo"}, 1, {{"a", 1}, {"", 0}, {"sea.jpeg", 8}}, 3, "Photo\n--------\na\n\nsea.jpeg\n", ""},
  {"empty cells", {"A", "B", "C"}, 3, {{"", 0}, {"2", 1}, {"3", 1}, {"1", 1}, {"", 0}, {"3", 1}, {"1", 1}, {"2", 1}, {"", 0}, {"1", 1}, {"", 0}, {"", 0}}, 12, "A  B  C\n-  -  -\n   2  3\n1     3\n1  2\n1\n", ""},
  {"a row of empty cells", {"A", "B"}, 2, {{"", 0}, {"", 0}, {"1", 0}, {"2", 0}}, 4, "A  B\n-  -\n\n1  2\n", ""},
  {"a column without a name", {"", "B"}, 2, {{"1", 0}, {"2", 0}}, 2, "   B\n-  -\n1  2\n", ""},
  {"a last column without a name", {"Photo", ""}, 2, {{"a", 0}, {"new", 0}}, 2, "Photo\n-----  ---\na      new\n", ""},
  {"a column with nothing in it", {"A", "", "C"}, 3, {{"1", 0}, {"", 0}, {"3", 0}}, 3, "A    C\n-    -\n1    3\n", ""},
  {"a last column with nothing in it", {"A", ""}, 2, {{"1", 0}, {"", 0}}, 2, "A\n-\n1\n", ""},
  {"letters of two, three and four bytes", {"\xC3\xB1", "\xE2\x82\xAC\xE2\x82\xAC", "z"}, 3, {{"\xF0\x9F\x98\x80\xF0\x9F\x98\x80", 0}, {"a", 0}, {"b", 0}}, 3, "\xC3\xB1   \xE2\x82\xAC\xE2\x82\xAC  z\n--  --  -\n\xF0\x9F\x98\x80\xF0\x9F\x98\x80  a   b\n", ""},
  {"a control character is a space", {"A\tB", "C"}, 2, {{"a\nb\r\n", 0}, {"\x1B[m", 0}, {"\n", 0}, {"\x7F", 0}}, 4, "A B    C\n-----  ---\na b     [m\n        \n", ""},
  {"a control character of two bytes is one space", {"A\xC2\x85" "B", "C"}, 2, {{"a\xC2\x9B" "b", 0}, {"\xC2\x80", 0}, {"\xC2\xA0", 0}, {"\xC3\x9F", 0}}, 4, "A B  C\n---  -\na b   \n\xC2\xA0    \xC3\x9F\n", ""},
  {"spaces of a cell stay", {"A", "B"}, 2, {{" a ", 0}, {" b ", 0}}, 2, "A    B\n---  ---\n a    b \n", ""},
  {"a % means nothing", {"%s", "%n"}, 2, {{"%d", 2}, {"100 %%", 6}}, 2, "%s  %n\n--  ------\n%d  100 %%\n", ""},
  {"a cell is NULL", {"A", "B"}, 2, {{"1", 1}, {NULL, 0}}, 2, "", COMMAND_ERROR "with a cell that is NULL.\n"},
  {"a formatted cell is NULL", {"A", "B"}, 2, {{"1", 1}, {NULL, 4}}, 2, "", COMMAND_ERROR "with a cell that is NULL.\n"},
  {"a cell was cut off", {"A", "B"}, 2, {{"1", 2}, {"2", 1}}, 2, "", COMMAND_ERROR "with a cell that was cut off.\n"},
  {"a cell is longer than the program says", {"A", "B"}, 2, {{"%d", 1}, {"2", 1}}, 2, "", COMMAND_ERROR "with a cell that is longer than the given length.\n"},
  {"snprintf() failed for a cell", {"A", "B"}, 2, {{"1", -1}, {"2", 1}}, 2, "", COMMAND_ERROR "with a cell that couldn't be written as a text.\n"},
  {"the first of three mistakes counts", {"A", "B"}, 2, {{"1", 1}, {"2", -1}, {NULL, 0}, {"1", 5}, {"1", 1}}, 5, "", COMMAND_ERROR "with a cell that couldn't be written as a text.\n"},
  {"a row of one cell", {"A", "B"}, 2, {{"1", 1}, {"2", 1}, {"3", 1}}, 3, "", COMMAND_ERROR "with a row of 1 cell, and 2 columns.\n"},
  {"a row of two cells", {"A", "B", "C"}, 3, {{"1", 1}, {"2", 1}}, 2, "", COMMAND_ERROR "with a row of 2 cells, and 3 columns.\n"},
  {"no columns", {"A"}, 0, {{"1", 1}}, 1, "", COMMAND_ERROR "without a header.\n"},
  {"the first name is NULL", {NULL, "B"}, 2, {{"1", 1}}, 1, "", COMMAND_ERROR "without a header.\n"},
  {"the last name is NULL", {"A", "B", NULL}, 3, {{"1", 1}}, 1, "", COMMAND_ERROR "without a header.\n"},
};

/**
 * The command line of a command that prints no table.
 */
static const char *const keep_arguments[] = {"keep", NULL};

/**
 * Add the cells of a case to a table.
 *
 * @param struct console_table *table
 *   The table.
 * @param const struct table_case *line
 *   The case.
 */
static void add_cells(struct console_table *table, const struct table_case *line) {
  for (size_t i = 0; i < line->cell_count; i++) {
    const struct cell *cell = &line->cells[i];
    if (cell->length == 0) {
      console_table_add(table, cell->text);
    } else {
      console_table_add_formatted(table, cell->text, cell->length);
    }
  }
}

/**
 * Print the table of a case, as the command "show".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   A pointer to the struct table_case.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_show(struct console *console, const struct console_input *input, void *context) {
  const struct table_case *const *line = context;
  (void)input;
  struct console_table *table = console_table_create(console, (*line)->header, (*line)->column_count);
  add_cells(table, *line);
  console_table_print(table);
  console_table_destroy(&table);
  return CONSOLE_SUCCESS;
}

/**
 * Print each table of the list.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_tables(void) {
  const char *const arguments[] = {"show", NULL};
  const struct table_case *line = NULL;
  struct capture capture;
  struct console *console = create_photos_console();
  start_capture(&capture, SUBJECT, console);

  // The run reports a command that can't be added.
  (void)console_add_command(console, "show", "prints a table", run_show, &line);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(table_cases) / sizeof(table_cases[0]); i++) {
    line = &table_cases[i];
    struct expected_run expected = {.results = line->results, .errors = line->errors};
    expected.exit_code = (line->errors[0] == '\0') ? CONSOLE_SUCCESS : CONSOLE_FAILURE;
    failures += check_run(&capture, arguments, &expected, line->name);
  }
  end_capture(&capture);
  return failures;
}

/**
 * Print a table that isn't full, then two that are, as the command "grow".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_grow(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  const char *const header[] = {"Photo", "Size"};
  const char *const other_header[] = {"Other"};
  struct console_table *table = console_table_create(console, header, 2);
  struct console_table *other_table = console_table_create(console, other_header, 1);
  console_table_add(table, "sea");
  console_table_add(other_table, "sea");
  console_table_print(table);
  console_table_add(table, "1");
  console_table_print(table);
  console_table_print(other_table);
  console_table_add(table, "a long name");
  console_table_add_formatted(table, "2", 1);
  console_table_print(table);
  console_table_destroy(&table);
  console_table_destroy(&other_table);
  return CONSOLE_SUCCESS;
}

/**
 * Change the texts of a table after the table has them, as the command "copy".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_copy(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  char name[] = "Photo";
  char cell[] = "sea";
  const char *header[] = {name, "Size"};
  struct console_table *table = console_table_create(console, header, 2);
  console_table_add_formatted(table, cell, 3);
  console_table_add(table, "1");
  name[0] = 'X';
  cell[0] = 'X';
  header[1] = NULL;
  console_table_print(table);
  console_table_destroy(&table);
  return CONSOLE_SUCCESS;
}

/**
 * Make tables with mistakes, and print none of them, as the command "keep".
 *
 * @param struct console *console
 *   The console.
 * @param const struct console_input *input
 *   Not used.
 * @param void *context
 *   Not used.
 *
 * @return enum console_exit_code
 *   CONSOLE_SUCCESS.
 */
static enum console_exit_code run_keep(struct console *console, const struct console_input *input, void *context) {
  (void)input;
  (void)context;
  const char *const header[] = {"A", "B"};
  struct console_table *table = console_table_create(console, header, 2);
  console_table_add(table, NULL);
  console_table_destroy(&table);
  table = console_table_create(console, header, 2);
  console_table_add(table, "1");
  console_table_destroy(&table);
  return CONSOLE_SUCCESS;
}

/**
 * Create a program with a command for each way to use a table.
 *
 * @return struct console*
 *   The program.
 */
static struct console* create_program(void) {
  struct console *console = create_photos_console();

  // The run reports a command that can't be added.
  (void)console_add_command(console, "grow", "prints a table that grows", run_grow, NULL);
  (void)console_add_command(console, "copy", "prints a table whose texts change", run_copy, NULL);
  (void)console_add_command(console, "keep", "prints no table", run_keep, NULL);
  return console;
}

/**
 * Check a table that is printed more than once, two at the same time, one whose texts
 * change, and one that is never printed.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_growing_table(void) {
  const char *const grow_arguments[] = {"grow", NULL};
  const char *const copy_arguments[] = {"copy", NULL};
  const struct expected_run grown = {
    .exit_code = CONSOLE_FAILURE,
    .results = "Photo  Size\n-----  ----\nsea    1\nOther\n-----\nsea\nPhoto        Size\n-----------  ----\nsea          1\na long name  2\n",
    .error = "the command 'grow': it has a table with a row of 1 cell, and 2 columns.",
  };
  const struct expected_run copied = {.results = "Photo  Size\n-----  ----\nsea    1\n"};
  const struct expected_run nothing = {.exit_code = CONSOLE_SUCCESS};
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, SUBJECT, console);
  size_t failures = check_run(&capture, grow_arguments, &grown, "a table that grows, beside another one");
  failures += check_run(&capture, copy_arguments, &copied, "the texts of a table are copies");
  failures += check_run(&capture, keep_arguments, &nothing, "a table that isn't printed reports nothing");
  end_capture(&capture);
  return failures;
}

/**
 * Check that a pointer to a table is NULL when the table is freed. Otherwise a second call
 * would free it again.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_destroyed_pointer(void) {
  const char *const header[] = {"A", "B"};
  struct console *console = create_photos_console();
  struct console_table *table = console_table_create(console, header, 2);
  bool was_there = (table != NULL);
  console_table_destroy(&table);
  console_destroy(&console);
  return unit_test_report("console_table_destroy()", "the pointer is NULL afterwards", was_there && table == NULL);
}

/**
 * Use a table that is missing in every way.
 *
 * @param void *context
 *   Not used.
 */
static void use_no_table(void *context) {
  (void)context;
  struct console_table *table = NULL;
  console_table_add(table, "1");
  console_table_add_formatted(table, "1", 1);
  console_table_print(table);
  console_table_destroy(&table);
  console_table_destroy(NULL);
}

/**
 * Check the tables that don't exist.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_tables(void) {
  const char *const header[] = {"A", "B"};
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, "console_table_create()", console);
  const struct console_table *table = console_table_create(NULL, header, 2);
  size_t failures = unit_test_report("console_table_create()", "the console is NULL", table == NULL);
  table = console_table_create(console, NULL, 2);
  failures += unit_test_report("console_table_create()", "the header is NULL", table == NULL);
  const struct expected_run expected = {.error = "the program has a table without a header."};
  failures += check_run(&capture, keep_arguments, &expected, "the program reports the missing header");
  end_capture(&capture);

  failures += unit_test_error_text(SUBJECT ": the table is NULL", "", use_no_table, NULL);
  return failures;
}

/**
 * Check a table of a program that runs no command. It is printed when it is right, and
 * its mistake doesn't belong to the next command.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_outside_command(void) {
  const char *const header[] = {"A", "B"};
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, SUBJECT, console);
  struct console_table *table = console_table_create(console, header, 2);
  console_table_add(table, "1");
  console_table_add(table, "2");

  // Printing only reads the table, so a pointer to const has to do.
  const struct console_table *const_table = table;
  console_table_print(const_table);
  console_table_add(table, "3");
  console_table_print(const_table);
  console_table_destroy(&table);
  const struct expected_run expected = {.results = "A  B\n-  -\n1  2\n", .error = "the program has a table with a row of 1 cell, and 2 columns."};
  size_t failures = check_run(&capture, keep_arguments, &expected, "a table outside a command, given as const");
  end_capture(&capture);
  return failures;
}

/** {@inheritdoc} */
size_t run_table_unit_tests(void) {
  size_t failures = check_tables();
  failures += check_growing_table();
  failures += check_missing_tables();
  failures += check_destroyed_pointer();
  failures += check_outside_command();
  return failures;
}
