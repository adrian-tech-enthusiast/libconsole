/**
 * @file needs.h
 * @brief Connect each option with the one that it needs.
 */

#ifndef NEEDS_H
#define NEEDS_H

#include "../include/console.h"

/**
 * Connect each option with the one that it needs. An option can need one that is described
 * after it, so this waits for the run, when everything is described. A need that is wrong
 * is kept as the mistake of the description, unless there is one already.
 *
 * @param struct console *console
 *   The console.
 */
void console_internal_connect_needs(struct console *console);

#endif // NEEDS_H
