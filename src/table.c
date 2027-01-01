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
 * @file table.c
 * @brief Print a table whose columns line up.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <num.h>
#include <strutils.h>
#include "console_fields.h"
#include "list.h"
#include "mistake.h"
#include "output.h"
#include "print.h"
#include "texts.h"

/**
 * A table: its cells, and how wide its columns are.
 */
struct console_table {

  /**
   * The console that prints it. It isn't the table's.
   *
   * @var struct console *console.
   */
  struct console *console;

  /**
   * Copies of the cells, one row after another. The first row is the header.
   *
   * @var struct console_list cells.
   */
  struct console_list cells;

  /**
   * The characters of the longest cell of each column, column_count of them.
   *
   * @var size_t *widths.
   */
  size_t *widths;

  /**
   * The number of columns, at least 1.
   *
   * @var size_t column_count.
   */
  size_t column_count;

  /**
   * What is wrong with the first cell that was refused, such as "that is NULL";
   * NULL for nothing. It is never freed.
   *
   * @var const char *cell_problem.
   */
  const char *cell_problem;

  /**
   * true when there was no memory for a cell. The table takes no more cells then, as after
   * one that was refused.
   *
   * @var bool is_memory_missing.
   */
  bool is_memory_missing;
};

/**
 * Make a column as wide as a cell that is wider.
 *
 * @param struct console_table *table
 *   The table.
 * @param size_t column
 *   The number of the column, from 0.
 * @param const char *text
 *   The cell.
 */
static void widen_column(struct console_table *table, size_t column, const char *text) {
  size_t width = st_count_characters(text);
  table->widths[column] = num_larger_size(table->widths[column], width);
}

/**
 * Copy a cell to the end of a table.
 *
 * @param struct console_table *table
 *   The table.
 * @param const char *text
 *   The cell.
 *
 * @return bool
 *   true on success; false when there is no memory left, and the table is as before.
 */
static bool add_copy(struct console_table *table, const char *text) {
  char *copy = st_copy_string(text);
  if (copy == NULL) {
    return false;
  }

  // A row stays one line.
  st_replace_controls(copy);
  size_t column = table->cells.count % table->column_count;
  if (!console_internal_list_add(&table->cells, copy)) {
    allocator_free(copy);
    return false;
  }
  widen_column(table, column, copy);
  return true;
}

/**
 * Copy the header into a new table.
 *
 * @param struct console_table *table
 *   The table. It has no memory of its own yet but for itself.
 * @param const char *const *header
 *   The names of the columns.
 *
 * @return bool
 *   true on success; false when there is no memory left.
 */
static bool add_header(struct console_table *table, const char *const *header) {
  table->widths = allocator_allocate_zeroed(table->column_count, sizeof(*table->widths));
  if (table->widths == NULL) {
    return false;
  }
  for (size_t i = 0; i < table->column_count; i++) {
    if (!add_copy(table, header[i])) {
      return false;
    }
  }
  return true;
}

/**
 * Free a table and its cells.
 *
 * @param struct console_table *table
 *   The table. Its list of widths can be missing.
 */
static void destroy_table(struct console_table *table) {
  for (size_t i = 0; i < table->cells.count; i++) {
    allocator_free(table->cells.elements[i]);
  }
  allocator_free(table->cells.elements);
  allocator_free(table->widths);
  allocator_free(table);
}

/**
 * Make a table with its header.
 *
 * @param struct console *console
 *   The console that prints it.
 * @param const char *const *header
 *   The names of the columns.
 * @param size_t column_count
 *   The number of columns, at least 1.
 *
 * @return struct console_table*
 *   The table, which console_table_destroy() frees; NULL when there is no memory left.
 */
static struct console_table* make_table(struct console *console, const char *const *header, size_t column_count) {
  struct console_table *table = allocator_allocate(1, sizeof(*table));
  if (table == NULL) {
    return NULL;
  }
  *table = (struct console_table){.console = console, .column_count = column_count};
  console_internal_list_init(&table->cells);
  if (!add_header(table, header)) {
    destroy_table(table);
    return NULL;
  }
  return table;
}

/** {@inheritdoc} */
struct console_table* console_table_create(struct console *console, const char *const *header) {
  if (console == NULL) {
    return NULL;
  }
  size_t column_count = console_internal_count_texts(header);
  if (column_count == 0) {
    console_internal_report_mistake(console, "has a table without a header.");
    return NULL;
  }
  struct console_table *table = make_table(console, header, column_count);
  if (table == NULL) {
    console_internal_fail_command(console, CONSOLE_NO_MEMORY);
  }
  return table;
}

/**
 * Add the next cell, or keep what is wrong with it.
 *
 * @param struct console_table *table
 *   The table, or NULL, which does nothing.
 * @param const char *text
 *   The cell.
 * @param const char *problem
 *   What is wrong with it; NULL when it is right.
 */
static void add_cell(struct console_table *table, const char *text, const char *problem) {
  // Only the first mistake is kept.
  if (table == NULL || table->cell_problem != NULL || table->is_memory_missing) {
    return;
  }
  table->cell_problem = problem;
  if (problem == NULL) {
    table->is_memory_missing = !add_copy(table, text);
  }
}

/** {@inheritdoc} */
void console_table_add(struct console_table *table, const char *text) {
  const char *problem = console_internal_find_text_problem(text);
  add_cell(table, text, problem);
}

/** {@inheritdoc} */
void console_table_add_formatted(struct console_table *table, const char *text, int length) {
  const char *problem = console_internal_find_formatted_problem(text, length);
  add_cell(table, text, problem);
}

/**
 * Write a part of a table, unless an earlier write failed. Each part asks again, because the
 * disk can have room for the next one, which would then stand behind half a line.
 *
 * @param const struct console *console
 *   The console.
 * @param const char *text
 *   The part.
 */
static void write_part(const struct console *console, const char *text) {
  if (console_internal_can_print(console)) {
    fputs(text, console->output);
  }
}

/**
 * Write a character several times, each one like write_part().
 *
 * @param const struct console *console
 *   The console.
 * @param char character
 *   The character.
 * @param size_t count
 *   How often.
 */
static void write_repeated(const struct console *console, char character, size_t count) {
  for (size_t i = 0; i < count && console_internal_can_print(console); i++) {
    fputc(character, console->output);
  }
}

/**
 * Write one cell, and the spaces that wait before it. The spaces behind a cell wait until
 * the next one that isn't empty, so that no line ends in them.
 *
 * @param const struct console_table *table
 *   The table.
 * @param size_t index
 *   The number of the cell.
 * @param size_t *space_count
 *   The number of spaces that wait. It becomes the number that waits after this cell.
 */
static void write_cell(const struct console_table *table, size_t index, size_t *space_count) {
  const char *text = table->cells.elements[index];
  if (text[0] != '\0') {
    write_repeated(table->console, ' ', *space_count);
    write_part(table->console, text);
    *space_count = 0;
  }
  size_t width = table->widths[index % table->column_count];
  *space_count += width - st_count_characters(text) + CONSOLE_COLUMN_GAP;
}

/**
 * Write one row.
 *
 * @param const struct console_table *table
 *   The table.
 * @param size_t first
 *   The number of the row's first cell.
 */
static void write_row(const struct console_table *table, size_t first) {
  size_t space_count = 0;
  for (size_t i = 0; i < table->column_count; i++) {
    write_cell(table, first + i, &space_count);
  }
  write_part(table->console, "\n");
}

/**
 * Write the line under the header: hyphens as wide as each column. Like a cell, a column
 * without a character leaves its spaces to the next one.
 *
 * @param const struct console_table *table
 *   The table.
 */
static void write_line(const struct console_table *table) {
  size_t space_count = 0;
  for (size_t i = 0; i < table->column_count; i++) {
    if (table->widths[i] > 0) {
      write_repeated(table->console, ' ', space_count);
      write_repeated(table->console, '-', table->widths[i]);
      space_count = 0;
    }
    space_count += CONSOLE_COLUMN_GAP;
  }
  write_part(table->console, "\n");
}

/**
 * Report that the last row of a table isn't whole.
 *
 * @param const struct console_table *table
 *   The table.
 * @param size_t cell_count
 *   The number of cells in that row.
 */
static void report_short_row(const struct console_table *table, size_t cell_count) {
  char mistake[CONSOLE_MISTAKE_SIZE];
  const char *ending = (cell_count == 1) ? "" : "s";

  // It fits: a number has at most 20 digits.
  (void)snprintf(mistake, sizeof(mistake), "has a table with a row of %zu cell%s, and %zu columns.", cell_count, ending, table->column_count);
  console_internal_report_mistake(table->console, mistake);
}

/**
 * Accept a table that can be printed, or report what is wrong with it.
 *
 * @param const struct console_table *table
 *   The table.
 *
 * @return bool
 *   true when it is right; false after a mistake.
 */
static bool accept_table(const struct console_table *table) {
  if (table->is_memory_missing) {
    console_internal_fail_command(table->console, CONSOLE_NO_MEMORY);
    return false;
  }
  if (table->cell_problem != NULL) {
    console_internal_report_problem(table->console, "has a table with a cell", table->cell_problem);
    return false;
  }
  size_t cell_count = table->cells.count % table->column_count;
  if (cell_count != 0) {
    report_short_row(table, cell_count);
    return false;
  }
  return true;
}

/** {@inheritdoc} */
void console_table_print(const struct console_table *table) {
  if (table == NULL || !accept_table(table)) {
    return;
  }
  write_row(table, 0);
  write_line(table);
  for (size_t i = table->column_count; i < table->cells.count; i += table->column_count) {
    write_row(table, i);
  }
}

/** {@inheritdoc} */
void console_table_destroy(struct console_table **table) {
  if (table == NULL || *table == NULL) {
    return;
  }
  destroy_table(*table);
  *table = NULL;
}
