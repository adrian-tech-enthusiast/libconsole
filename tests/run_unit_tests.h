/**
 * @file run_unit_tests.h
 * @brief Test what each command line does, and how a run ends.
 */

#ifndef RUN_UNIT_TESTS_H
#define RUN_UNIT_TESTS_H

/**
 * Run the unit tests of console_run(): what a command gets from each command
 * line, the lines that are refused, and how a run ends.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_run_unit_tests(void);

#endif // RUN_UNIT_TESTS_H
