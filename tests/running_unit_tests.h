/**
 * @file running_unit_tests.h
 * @brief Test a command that uses its console while it runs.
 */

#ifndef RUNNING_UNIT_TESTS_H
#define RUNNING_UNIT_TESTS_H

/**
 * Run the unit tests of a command that uses its console while it runs: it
 * describes something, or runs another command.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_running_unit_tests(void);

#endif // RUNNING_UNIT_TESTS_H
