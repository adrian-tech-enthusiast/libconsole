/**
 * @file list.c
 * @brief A list of pointers that grows.
 */

#include <allocator.h>
#include "list.h"

/** {@inheritdoc} */
void console_internal_list_init(struct console_list *list) {
  list->elements = NULL;
  list->count = 0;
  list->capacity = 0;
}

/** {@inheritdoc} */
int console_internal_list_add(struct console_list *list, void *element) {
  void **elements = allocator_make_room(list->elements, list->count, &list->capacity, sizeof(void *));
  if (elements == NULL) {
    return 1;
  }
  list->elements = elements;
  list->elements[list->count] = element;
  list->count++;
  return 0;
}
