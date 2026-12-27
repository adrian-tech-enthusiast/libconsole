/**
 * @file random_unit_tests.h
 * @brief Run many random command lines.
 */

#ifndef RANDOM_UNIT_TESTS_H
#define RANDOM_UNIT_TESTS_H

/**
 * Run many random command lines. Each one either runs a command with checked
 * values or is refused in one line.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_random_unit_tests(void);

#endif // RANDOM_UNIT_TESTS_H
