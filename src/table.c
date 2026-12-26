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
  size_t column = table->cells.count % table->column_count;
  if (console_list_add(&table->cells, copy) != 0) {
    allocator_free(copy);
    return 1;
  }
  size_t width = console_count_characters(copy);
  if (width > table->widths[column]) {
    table->widths[column] = width;
  }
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
  if ((header == NULL) || (column_count == 0)) {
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
  table->widths = allocator_allocate(table->column_count, sizeof(size_t));
  if (table->widths == NULL) {
    return 1;
  }
  for (size_t i = 0; i < table->column_count; i++) {
    table->widths[i] = 0;
    if (add_copy(table, header[i]) != 0) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
struct console_table *console_table_create(struct console *console, const char *const *header, size_t column_count) {
  if (console == NULL) {
    return NULL;
  }
  if (is_header_whole(header, column_count) == 0) {
    console_report_mistake(console, "has a table without a header.");
    return NULL;
  }
  struct console_table *table = allocator_allocate(1, sizeof(struct console_table));
  if (table == NULL) {
    console_fail_command(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  table->console = console;
  console_list_init(&table->cells);
  table->column_count = column_count;
  table->cell_problem = NULL;
  table->is_memory_missing = 0;
  if (add_header(table, header) != 0) {
    console_table_destroy(table);
    console_fail_command(console, CONSOLE_NO_MEMORY);
    return NULL;
  }
  return table;
}

/** {@inheritdoc} */
void console_table_add(struct console_table *table, const char *text, int length) {
  // Only the first mistake is kept.
  if ((table == NULL) || (table->cell_problem != NULL) || (table->is_memory_missing != 0)) {
    return;
  }
  table->cell_problem = console_find_text_problem(text, length);
  if (table->cell_problem == NULL) {
    table->is_memory_missing = add_copy(table, text);
  }
}

/**
 * Write one row. The spaces between two columns wait until the next cell that isn't
 * empty, so that no line ends in them.
 *
 * @param const struct console_table *table
 *   The table.
 * @param size_t first
 *   The number of the row's first cell.
 */
static void write_row(const struct console_table *table, size_t first) {
  FILE *stream = table->console->output;
  size_t space_count = 0;
  for (size_t i = 0; i < table->column_count; i++) {
    const char *text = table->cells.elements[first + i];
    size_t length = strlen(text);
    if (length > 0) {
      console_write_repeated(stream, ' ', space_count);
      console_write_text(stream, text, length);
      space_count = 0;
    }
    size_t character_count = console_count_characters(text);
    space_count += (table->widths[i] - character_count) + CONSOLE_COLUMN_GAP;
  }
  fputc('\n', stream);
}

/**
 * Write the line under the header: hyphens as wide as each column.
 *
 * @param const struct console_table *table
 *   The table.
 */
static void write_line(const struct console_table *table) {
  FILE *stream = table->console->output;
  size_t space_count = 0;
  for (size_t i = 0; i < table->column_count; i++) {
    if (table->widths[i] > 0) {
      console_write_repeated(stream, ' ', space_count);
      console_write_repeated(stream, '-', table->widths[i]);
      space_count = 0;
    }
    space_count += CONSOLE_COLUMN_GAP;
  }
  fputc('\n', stream);
}

/**
 * Report what is wrong with a table.
 *
 * @param const struct console_table *table
 *   The table.
 *
 * @return int
 *   1 when it has a mistake, which is printed; otherwise 0.
 */
static int report_table_mistake(const struct console_table *table) {
  if (table->is_memory_missing != 0) {
    console_fail_command(table->console, CONSOLE_NO_MEMORY);
    return 1;
  }
  char mistake[MISTAKE_SIZE];
  if (table->cell_problem != NULL) {
    (void)snprintf(mistake, sizeof(mistake), "has a table with a cell %s.", table->cell_problem);
    console_report_mistake(table->console, mistake);
    return 1;
  }
  size_t cell_count = table->cells.count % table->column_count;
  if (cell_count != 0) {
    const char *ending = (cell_count == 1) ? "" : "s";
    (void)snprintf(mistake, sizeof(mistake), "has a table with a row of %zu cell%s, and %zu columns.", cell_count, ending, table->column_count);
    console_report_mistake(table->console, mistake);
    return 1;
  }
  return 0;
}

/** {@inheritdoc} */
void console_table_print(const struct console_table *table) {
  if (table == NULL) {
    return;
  }
  if (report_table_mistake(table) != 0) {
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
