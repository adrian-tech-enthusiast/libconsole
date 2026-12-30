/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file closest_unit_tests.c
 * @brief Test the search for the name that a user probably meant.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../src/closest.h"
#include "capture.h"
#include "closest_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "console_internal_closest_compare()"

/**
 * The most names of one case.
 */
#define MAX_NAME_COUNT 4

/**
 * A name of 63 characters, the most there can be.
 */
#define LONGEST_NAME "a23456789-123456789-123456789-123456789-123456789-123456789-123"

/**
 * The room for a check's name, with a text and three names of that length in it.
 */
#define CHECK_NAME_SIZE 320

/**
 * The letters of the longest text that is typed.
 */
#define LONG_TEXT_LENGTH 100000

/**
 * What the user typed, the names there are, and the closest one.
 */
struct closest_case {

  /**
   * What the user typed.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The names, in the order they are compared, with a NULL after the last one when
   * there are fewer than MAX_NAME_COUNT.
   *
   * @var const char *names[MAX_NAME_COUNT].
   */
  const char *names[MAX_NAME_COUNT];

  /**
   * The closest name; NULL when none is close.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The cases: one letter wrong in each way, how many may be wrong, ties, and texts
 * that are no name.
 */
static const struct closest_case closest_cases[] = {
  {"width", {"height", "width"}, "width"},
  {"widt", {"height", "width"}, "width"},
  {"idth", {"height", "width"}, "width"},
  {"wdth", {"height", "width"}, "width"},
  {"widthh", {"height", "width"}, "width"},
  {"wwidth", {"height", "width"}, "width"},
  {"wixdth", {"height", "width"}, "width"},
  {"wixth", {"height", "width"}, "width"},
  {"Width", {"height", "width"}, "width"},
  {"widht", {"height", "width"}, "width"},
  {"wdht", {"height", "width"}, NULL},

  {"xxxwidth", {"width"}, "width"},
  {"xxxxwidth", {"width"}, NULL},
  {"widthxxx", {"width"}, "width"},
  {"widthxxxx", {"width"}, NULL},
  {"wxxth", {"width"}, "width"},
  {"wxxxh", {"width"}, NULL},
  {"wi", {"width"}, NULL},
  {"wid", {"width"}, NULL},
  {"wi", {"with"}, NULL},
  {"wi", {"wit"}, "wit"},
  {"w", {"w"}, "w"},
  {"w", {"wi"}, NULL},
  {"w", {"v"}, NULL},
  {"fo", {"to"}, "to"},
  {"foo", {"too"}, "too"},
  {"foo", {"tao"}, NULL},
  {"quxxxy", {"quality"}, NULL},
  {"quxxity", {"quality"}, "quality"},
  {"destination-xxxxer", {"destination-folder"}, NULL},
  {"destination-xxxder", {"destination-folder"}, "destination-folder"},
  {"destination-fol", {"destination-folder"}, "destination-folder"},
  {"destination-fo", {"destination-folder"}, NULL},

  {"tig", {"tag", "tin"}, "tag"},
  {"tig", {"tin", "tag"}, "tin"},
  {"tag", {"tig", "tag", "tog"}, "tag"},
  {"formal", {"force", "format", "normal", "form"}, "format"},

  {"--widht", {"width"}, "width"},
  {"-width", {"width"}, "width"},
  {"---width", {"width"}, "width"},
  {"wi-dth", {"width"}, "width"},
  {"--w", {"v"}, NULL},
  {"--", {"a"}, NULL},
  {"-", {"a"}, NULL},
  {"", {"a"}, NULL},
  {"caf\xC3\xA9s", {"cafes"}, "cafes"},
  {"a23456789-123456789-123456789-123456789-123456789-123456789-12x", {"a", LONGEST_NAME}, LONGEST_NAME},
  {LONGEST_NAME "456", {"a", LONGEST_NAME}, LONGEST_NAME},
  {LONGEST_NAME "4567", {"a", LONGEST_NAME}, NULL},
  {"width", {NULL}, NULL},
};

/**
 * Write what a case compares, as the name of its check.
 *
 * @param const struct closest_case *line
 *   The case.
 * @param const char *expected
 *   The closest name; empty when none is close.
 * @param char *name
 *   Receives the text; CHECK_NAME_SIZE bytes fit.
 */
static void name_case(const struct closest_case *line, const char *expected, char *name) {
  const char *start = (line->names[0] == NULL) ? " no names" : "";
  (void)snprintf(name, CHECK_NAME_SIZE, "'%s' among%s", line->text, start); // Every text fits.
  for (size_t i = 0; i < MAX_NAME_COUNT && line->names[i] != NULL; i++) {
    append_text(name, CHECK_NAME_SIZE, " '");
    append_text(name, CHECK_NAME_SIZE, line->names[i]);
    append_text(name, CHECK_NAME_SIZE, "'");
  }
  append_text(name, CHECK_NAME_SIZE, " gives '");
  append_text(name, CHECK_NAME_SIZE, expected);
  append_text(name, CHECK_NAME_SIZE, "'");
}

/**
 * Check the cases of the table.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_cases(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(closest_cases) / sizeof(closest_cases[0]); i++) {
    const struct closest_case *line = &closest_cases[i];
    struct console_closest closest;
    size_t length = strlen(line->text);
    console_internal_closest_start(&closest, line->text, length);
    for (size_t j = 0; j < MAX_NAME_COUNT && line->names[j] != NULL; j++) {
      console_internal_closest_compare(&closest, line->names[j]);
    }
    const char *found = (closest.name == NULL) ? "" : closest.name;
    const char *expected = (line->expected == NULL) ? "" : line->expected;
    char name[CHECK_NAME_SIZE];
    name_case(line, expected, name);
    int is_right = (strcmp(found, expected) == 0);
    failures += unit_test_report(SUBJECT, is_right, name);
  }
  return failures;
}

/**
 * Check that only the bytes that belong to the name are compared.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_length(void) {
  struct console_closest closest;
  console_internal_closest_start(&closest, "--widht=large", 7);
  console_internal_closest_compare(&closest, "width");
  int is_found = closest.name != NULL && strcmp(closest.name, "width") == 0;
  return unit_test_report(SUBJECT, is_found, "what follows the equals sign doesn't count");
}

/**
 * Check a text that is much longer than every name.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_long_text(void) {
  static char text[LONG_TEXT_LENGTH + 1];
  memset(text, 'a', LONG_TEXT_LENGTH);
  text[LONG_TEXT_LENGTH] = '\0';
  struct console_closest closest;
  console_internal_closest_start(&closest, text, LONG_TEXT_LENGTH);
  console_internal_closest_compare(&closest, "a");
  console_internal_closest_compare(&closest, LONGEST_NAME);
  return unit_test_report(SUBJECT, (closest.name == NULL), "100,000 letters");
}

/** {@inheritdoc} */
int run_closest_unit_tests(void) {
  int failures = check_cases();
  failures += check_length();
  failures += check_long_text();
  if (failures > 0) {
    printf("%d checks of the closest name failed.\n", failures);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
