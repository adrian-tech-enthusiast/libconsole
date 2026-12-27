/**
 * @file table.c
 * @brief Print a table whose columns line up.
 */

#include <allocator.h>
#include <string.h>
#include <strutils.h>
#include "output.h"
#include "structs.h"
#include "text.h"

/**
 * The room for what is wrong with a table, without the name of the command: more
 * than two numbers of 20 digits need.
 */
#define MISTAKE_SIZE 96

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
   * 1 when there was no memory for a cell; otherwise 0. The table takes no more
   * cells after either of the two.
   *
   * @var int is_memory_missing.
   */
  int is_memory_missing;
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
  size_t width = console_internal_count_characters(text);
  if (width > table->widths[column]) {
    table->widths[column] = width;
  }
}

/**
 * Copy a cell to the end of a table.
 *
 * @param struct console_table *table
 *   The table.
 * @param const char *text
 *   The cell.
 *
 * @return int
 *   0 on success; 1 when there is no memory left, and the table is as before.
 */
static int add_copy(struct console_table *table, const char *text) {
  char *copy = st_copy_string(text);
  if (copy == NULL) {
    return 1;
  }
  // A row stays one line.
  console_internal_replace_controls(copy);
  size_t column = table->cells.count % table->column_count;
  if (console_internal_list_add(&table->cells, copy) != 0) {
    allocator_free(copy);
    return 1;
  }
  widen_column(table, column, copy);
  return 0;
}

/**
 * Tell whether every column has a name.
 *
 * @param const char *const *header
 *   The names, or NULL.
 * @param size_t column_count
 *   The number of columns.
 *
 * @return int
 *   1 when there is a column, and none is without a name; otherwise 0.
 */
static int is_header_whole(const char *const *header, size_t column_count) {
  if (header == NULL || column_count == 0) {
    return 0;
  }
  for (size_t i = 0; i < column_count; i++) {
    if (header[i] == NULL) {
      return 0;
    }
  }
  return 1;
}

/**
 * Copy the header into a new table.
 *
 * @param struct console_table *table
 *   The table. It has no memory of its own yet but for itself.
 * @param const char *const *header
 *   The names of the columns.
 *
 * @return int
 *   0 on success; 1 when there is no memory left.
 */
static int add_header(struct console_table *table, const char *const *header) {
  table->widths = allocator_allocate_zeroed(table->column_count, sizeof(*table->widths));
  if (table->widths == NULL) {
    return 1;
  }
  for (size_t i = 0; i < table->column_count; i++) {
    if (add_copy(table, header[i]) != 0) {
      return 1;
    }
  }
  return 0;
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
  if (add_header(table, header) != 0) {
    console_table_destroy(table);
    return NULL;
  }
  return table;
}

/** {@inheritdoc} */
struct console_table* console_table_create(struct console *console, const char *const *header, size_t column_count) {
  if (console == NULL) {
    return NULL;
  }
  if (!is_header_whole(header, column_count)) {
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
  if (table == NULL || table->cell_problem != NULL || table->is_memory_missing != 0) {
    return;
  }
  table->cell_problem = problem;
  if (problem == NULL) {
    table->is_memory_missing = add_copy(table, text);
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
  *space_count += width - console_internal_count_characters(text) + CONSOLE_COLUMN_GAP;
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
 * Report that a cell of a table was refused.
 *
 * @param const struct console_table *table
 *   The table.
 */
static void report_wrong_cell(const struct console_table *table) {
  char mistake[MISTAKE_SIZE];
  (void)snprintf(mistake, sizeof(mistake), "has a table with a cell %s.", table->cell_problem);
  console_internal_report_mistake(table->console, mistake);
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
  char mistake[MISTAKE_SIZE];
  const char *ending = (cell_count == 1) ? "" : "s";
  (void)snprintf(mistake, sizeof(mistake), "has a table with a row of %zu cell%s, and %zu columns.", cell_count, ending, table->column_count);
  console_internal_report_mistake(table->console, mistake);
}

/**
 * Check a table before it is printed, and report what is wrong with it.
 *
 * @param const struct console_table *table
 *   The table.
 *
 * @return int
 *   0 when it is right; 1 after a mistake.
 */
static int check_table(const struct console_table *table) {
  if (table->is_memory_missing != 0) {
    console_internal_fail_command(table->console, CONSOLE_NO_MEMORY);
    return 1;
  }
  if (table->cell_problem != NULL) {
    report_wrong_cell(table);
    return 1;
  }
  size_t cell_count = table->cells.count % table->column_count;
  if (cell_count != 0) {
    report_short_row(table, cell_count);
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
void console_table_print(const struct console_table *table) {
  if (table == NULL || check_table(table) != 0) {
    return;
  }
  write_row(table, 0);
  write_line(table);
  for (size_t i = table->column_count; i < table->cells.count; i += table->column_count) {
    write_row(table, i);
  }
}

/** {@inheritdoc} */
void console_table_destroy(struct console_table *table) {
  if (table == NULL) {
    return;
  }
  for (size_t i = 0; i < table->cells.count; i++) {
    allocator_free(table->cells.elements[i]);
  }
  allocator_free(table->cells.elements);
  allocator_free(table->widths);
  allocator_free(table);
}
