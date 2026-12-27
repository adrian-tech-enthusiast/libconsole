/**
 * @file failed_write_unit_tests.h
 * @brief Test what a run still writes after a write that failed: nothing.
 */

#ifndef FAILED_WRITE_UNIT_TESTS_H
#define FAILED_WRITE_UNIT_TESTS_H

/**
 * Run the unit tests of a disk that fills up: before a run, and in the middle of a result.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_failed_write_unit_tests(void);

#endif // FAILED_WRITE_UNIT_TESTS_H
