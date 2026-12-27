/**
 * @file input_unit_tests.h
 * @brief Test how a command asks for its values.
 */

#ifndef INPUT_UNIT_TESTS_H
#define INPUT_UNIT_TESTS_H

/**
 * Run the unit tests of the functions that a command asks for its values:
 * defaults, values given more than once, and questions that are wrong.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_input_unit_tests(void);

#endif // INPUT_UNIT_TESTS_H
