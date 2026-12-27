/**
 * @file value_unit_tests.h
 * @brief Test which texts are a number, and what an option says about the others.
 */

#ifndef VALUE_UNIT_TESTS_H
#define VALUE_UNIT_TESTS_H

/**
 * Run the unit tests of the numbers: which texts are one, both sides of each
 * limit, and how a refusal shows the limits, also in languages with another
 * decimal sign.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int run_value_unit_tests(void);

#endif // VALUE_UNIT_TESTS_H
