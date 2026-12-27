/**
 * @file list.c
 * @brief A list of pointers that grows.
 */

#include <allocator.h>
#include "list.h"

/**
 * The room of a new list: more than most programs have commands, and most
 * commands options.
 */
#define FIRST_CAPACITY 16

/** {@inheritdoc} */
void console_list_init(struct console_list *list) {
  list->elements = NULL;
  list->count = 0;
  list->capacity = 0;
}

/** {@inheritdoc} */
int console_list_add(struct console_list *list, void *element) {
  if (list->count == list->capacity) {
    // The doubling can't wrap around, because the block of the old room exists.
    // The allocator refuses a size that a size_t can't say.
    size_t capacity = (list->capacity == 0) ? FIRST_CAPACITY : list->capacity * 2;
    void **elements = allocator_resize(list->elements, capacity, sizeof(void *));
    if (elements == NULL) {
      return 1;
    }
    list->elements = elements;
    list->capacity = capacity;
  }
  list->elements[list->count] = element;
  list->count++;
  return 0;
}
