#include <stddef.h>
#include "malloc_wrapper.h"

/**
 * The C library's malloc(): the linker gives it this name when it sends the
 * calls of malloc() to __wrap_malloc().
 *
 * @param size_t size
 *   The number of bytes.
 *
 * @return void*
 *   The block, or NULL.
 */
void *__real_malloc(size_t size);

/**
 * Take a call of malloc(): count it, and fail it when it is the one that the
 * test chose.
 *
 * @param size_t size
 *   The number of bytes.
 *
 * @return void*
 *   The block, or NULL.
 */
void *__wrap_malloc(size_t size);

/**
 * The number of calls since malloc_wrapper_fail_call().
 */
static int call_count = 0;

/**
 * The call that fails, from 1; 0 for none.
 */
static int failing_call_number = 0;

/** {@inheritdoc} */
void malloc_wrapper_fail_call(int call_number) {
  call_count = 0;
  failing_call_number = call_number;
}

/** {@inheritdoc} */
int malloc_wrapper_call_count(void) {
  return call_count;
}

/** {@inheritdoc} */
void *__wrap_malloc(size_t size) {
  call_count++;
  if (call_count == failing_call_number) {
    return NULL;
  }
  return __real_malloc(size);
}
