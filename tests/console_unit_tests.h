/**
 * @file console_unit_tests.h
 * @brief Test how a console is made and freed.
 */

#ifndef CONSOLE_UNIT_TESTS_H
#define CONSOLE_UNIT_TESTS_H

/**
 * Run the unit tests of console_create() and console_destroy(): the copies of
 * the two texts, and each refusal.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_console_unit_tests(void);

#endif // CONSOLE_UNIT_TESTS_H
