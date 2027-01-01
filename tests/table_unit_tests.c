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
#include <wchar.h>
#include <test.h>
#include <test_surroundings.h>
#include "../include/console_rule_exceptions.h"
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
 * How a cell is added.
 */
enum add_kind {

  /**
   * By console_table_add().
   */
  ADD_PLAIN,

  /**
   * By console_table_add_text(), as the value of a format. A text that is NULL stands for the
   * format.
   */
  ADD_VALUE,

  /**
   * By console_table_add_text(), with a wide character behind it that the language "C" can't
   * write.
   */
  ADD_LETTER,
};

/**
 * A cell, and how it is added.
 */
struct cell {

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How it is added.
   *
   * @var enum add_kind kind.
   */
  enum add_kind kind;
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
   * The names of the columns. The places behind them are NULL.
   *
   * @var const char *header[MAX_COLUMN_COUNT + 1].
   */
  const char *header[MAX_COLUMN_COUNT + 1];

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
  {"two columns", {"Photo", "Size"}, {{"caf\xC3\xA9.jpeg", ADD_PLAIN}, {"900 KB", ADD_VALUE}, {"sea.jpeg", ADD_PLAIN}, {"2.1 MB", ADD_VALUE}}, 4, "Photo      Size\n---------  ------\ncaf\xC3\xA9.jpeg  900 KB\nsea.jpeg   2.1 MB\n", ""},
  {"no rows", {"Photo", "Size"}, {{NULL, ADD_PLAIN}}, 0, "Photo  Size\n-----  ----\n", ""},
  {"one column", {"Photo"}, {{"a", ADD_VALUE}, {"", ADD_PLAIN}, {"sea.jpeg", ADD_VALUE}}, 3, "Photo\n--------\na\n\nsea.jpeg\n", ""},
  {"empty cells", {"A", "B", "C"}, {{"", ADD_PLAIN}, {"2", ADD_VALUE}, {"3", ADD_VALUE}, {"1", ADD_VALUE}, {"", ADD_PLAIN}, {"3", ADD_VALUE}, {"1", ADD_VALUE}, {"2", ADD_VALUE}, {"", ADD_PLAIN}, {"1", ADD_VALUE}, {"", ADD_PLAIN}, {"", ADD_PLAIN}}, 12, "A  B  C\n-  -  -\n   2  3\n1     3\n1  2\n1\n", ""},
  {"a row of empty cells", {"A", "B"}, {{"", ADD_PLAIN}, {"", ADD_PLAIN}, {"1", ADD_PLAIN}, {"2", ADD_PLAIN}}, 4, "A  B\n-  -\n\n1  2\n", ""},
  {"a column without a name", {"", "B"}, {{"1", ADD_PLAIN}, {"2", ADD_PLAIN}}, 2, "   B\n-  -\n1  2\n", ""},
  {"a last column without a name", {"Photo", ""}, {{"a", ADD_PLAIN}, {"new", ADD_PLAIN}}, 2, "Photo\n-----  ---\na      new\n", ""},
  {"a column with nothing in it", {"A", "", "C"}, {{"1", ADD_PLAIN}, {"", ADD_PLAIN}, {"3", ADD_PLAIN}}, 3, "A    C\n-    -\n1    3\n", ""},
  {"a last column with nothing in it", {"A", ""}, {{"1", ADD_PLAIN}, {"", ADD_PLAIN}}, 2, "A\n-\n1\n", ""},
  {"letters of two, three and four bytes", {"\xC3\xB1", "\xE2\x82\xAC\xE2\x82\xAC", "z"}, {{"\xF0\x9F\x98\x80\xF0\x9F\x98\x80", ADD_PLAIN}, {"a", ADD_PLAIN}, {"b", ADD_PLAIN}}, 3, "\xC3\xB1   \xE2\x82\xAC\xE2\x82\xAC  z\n--  --  -\n\xF0\x9F\x98\x80\xF0\x9F\x98\x80  a   b\n", ""},
  {"a control character is a space", {"A\tB", "C"}, {{"a\nb\r\n", ADD_PLAIN}, {"\x1B[m", ADD_PLAIN}, {"\n", ADD_PLAIN}, {"\x7F", ADD_PLAIN}}, 4, "A B    C\n-----  ---\na b     [m\n        \n", ""},
  {"a control character of two bytes is one space", {"A\xC2\x85" "B", "C"}, {{"a\xC2\x9B" "b", ADD_PLAIN}, {"\xC2\x80", ADD_PLAIN}, {"\xC2\xA0", ADD_PLAIN}, {"\xC3\x9F", ADD_PLAIN}}, 4, "A B  C\n---  -\na b   \n\xC2\xA0    \xC3\x9F\n", ""},
  {"spaces of a cell stay", {"A", "B"}, {{" a ", ADD_PLAIN}, {" b ", ADD_PLAIN}}, 2, "A    B\n---  ---\n a    b \n", ""},
  {"a % means nothing", {"%s", "%n"}, {{"%d", ADD_VALUE}, {"100 %%", ADD_VALUE}}, 2, "%s  %n\n--  ------\n%d  100 %%\n", ""},
  {"a cell is NULL", {"A", "B"}, {{"1", ADD_VALUE}, {NULL, ADD_PLAIN}}, 2, "", COMMAND_ERROR "with a cell that is NULL.\n"},
  {"the format of a cell is NULL", {"A", "B"}, {{"1", ADD_VALUE}, {NULL, ADD_VALUE}}, 2, "", COMMAND_ERROR "with a cell that is NULL.\n"},
  {"a value that can't be written", {"A", "B"}, {{"1", ADD_LETTER}, {"2", ADD_VALUE}}, 2, "", COMMAND_ERROR "with a cell that couldn't be written as a text.\n"},
  {"the first of three mistakes counts", {"A", "B"}, {{"1", ADD_VALUE}, {"2", ADD_LETTER}, {NULL, ADD_PLAIN}, {NULL, ADD_VALUE}, {"1", ADD_VALUE}}, 5, "", COMMAND_ERROR "with a cell that couldn't be written as a text.\n"},
  {"a row of one cell", {"A", "B"}, {{"1", ADD_VALUE}, {"2", ADD_VALUE}, {"3", ADD_VALUE}}, 3, "", COMMAND_ERROR "with a row of 1 cell, and 2 columns.\n"},
  {"a row of two cells", {"A", "B", "C"}, {{"1", ADD_VALUE}, {"2", ADD_VALUE}}, 2, "", COMMAND_ERROR "with a row of 2 cells, and 3 columns.\n"},
  {"no columns", {NULL}, {{"1", ADD_VALUE}}, 1, "", COMMAND_ERROR "without a header.\n"},
  {"the first name is NULL", {NULL, "B"}, {{"1", ADD_VALUE}}, 1, "", COMMAND_ERROR "without a header.\n"},
  {"the header ends at the first NULL", {"A", NULL, "C"}, {{"1", ADD_VALUE}, {"2", ADD_VALUE}}, 2, "A\n-\n1\n2\n", ""},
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
    switch (cell->kind) {
      case ADD_VALUE:
        console_table_add_text(table, (cell->text == NULL) ? NULL : "%s", cell->text);
        break;
      case ADD_LETTER:
        console_table_add_text(table, "%s %lc", cell->text, (wint_t)0x20AC);
        break;
      case ADD_PLAIN:
      default:
        console_table_add(table, cell->text);
        break;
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
  struct console_table *table = console_table_create(console, (*line)->header);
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
  const char *const header[] = {"Photo", "Size", NULL};
  const char *const other_header[] = {"Other", NULL};
  struct console_table *table = console_table_create(console, header);
  struct console_table *other_table = console_table_create(console, other_header);
  console_table_add(table, "sea");
  console_table_add(other_table, "sea");
  console_table_print(table);
  console_table_add(table, "1");
  console_table_print(table);
  console_table_print(other_table);
  console_table_add(table, "a long name");
  console_table_add_text(table, "%d", 2);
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
  const char *header[] = {name, "Size", NULL};
  struct console_table *table = console_table_create(console, header);
  console_table_add_text(table, "%s", cell);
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
  const char *const header[] = {"A", "B", NULL};
  struct console_table *table = console_table_create(console, header);
  console_table_add(table, NULL);
  console_table_destroy(&table);
  table = console_table_create(console, header);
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
  const char *const header[] = {"A", "B", NULL};
  struct console *console = create_photos_console();
  struct console_table *table = console_table_create(console, header);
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
  console_table_add_text(table, "%d", 1);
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
  const char *const header[] = {"A", "B", NULL};
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, "console_table_create()", console);
  const struct console_table *table = console_table_create(NULL, header);
  size_t failures = unit_test_report("console_table_create()", "the console is NULL", table == NULL);
  table = console_table_create(console, NULL);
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
  const char *const header[] = {"A", "B", NULL};
  struct capture capture;
  struct console *console = create_program();
  start_capture(&capture, SUBJECT, console);
  struct console_table *table = console_table_create(console, header);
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
