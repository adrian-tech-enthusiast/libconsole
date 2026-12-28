/**
 * @file list.h
 * @brief A list of pointers that grows.
 */

#ifndef LIST_H
#define LIST_H

#include <stddef.h>

/**
 * A list of pointers. The list owns its block, and not what the pointers show.
 */
struct console_list {

  /**
   * The pointers, count of them; NULL when the list is new.
   *
   * @var void **elements.
   */
  void **elements;

  /**
   * The number of pointers.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The number of pointers there is room for.
   *
   * @var size_t capacity.
   */
  size_t capacity;
};

/**
 * Prepare a list that has no pointers yet.
 *
 * @param struct console_list *list
 *   The list.
 */
void console_internal_list_init(struct console_list *list);

/**
 * Add a pointer at the end of a list.
 *
 * @param struct console_list *list
 *   The list.
 * @param void *element
 *   The pointer.
 *
 * @return int
 *   0 on success; 1 when there is no memory left.
 */
int console_internal_list_add(struct console_list *list, void *element);

#endif // LIST_H
