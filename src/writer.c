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
 * @file writer.c
 * @brief Collect what goes to a stream, so that it leaves in one piece.
 */

#include <stdio.h>
#include <utf8.h>
#include "writer.h"

/** {@inheritdoc} */
void console_internal_writer_start(struct console_writer *writer, FILE *stream) {
  writer->stream = stream;
  writer->length = 0;
}

/** {@inheritdoc} */
void console_internal_writer_add_byte(struct console_writer *writer, char byte) {
  if (writer->length == CONSOLE_WRITER_SIZE) {
    console_internal_writer_send(writer);
  }
  writer->bytes[writer->length] = byte;
  writer->length++;
}

/** {@inheritdoc} */
void console_internal_writer_add(struct console_writer *writer, const char *text) {
  for (const char *place = text; *place != '\0'; place++) {
    console_internal_writer_add_byte(writer, *place);
  }
}

/** {@inheritdoc} */
void console_internal_writer_add_clean(struct console_writer *writer, const char *text, size_t length) {
  const char *rest = text;
  while (rest < &text[length]) {
    char byte = utf8_take_clean_byte(&rest);
    console_internal_writer_add_byte(writer, byte);
  }
}

/** {@inheritdoc} */
void console_internal_writer_add_repeated(struct console_writer *writer, char character, size_t count) {
  for (size_t i = 0; i < count; i++) {
    console_internal_writer_add_byte(writer, character);
  }
}

/** {@inheritdoc} */
void console_internal_writer_send(struct console_writer *writer) {
  fwrite(writer->bytes, 1, writer->length, writer->stream);
  writer->length = 0;
}
