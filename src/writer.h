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
 * @file writer.h
 * @brief Collect what goes to a stream, so that it leaves in one piece.
 *
 * stderr has no buffer, so each fputs() on it is a write of its own. When two programs write to the
 * same terminal or file at that moment, their errors mix. With a writer, an error is one write.
 */

#ifndef WRITER_H
#define WRITER_H

#include <stddef.h>
#include <stdio.h>

/**
 * The most bytes that leave in one piece. A pipe takes as many at once on Linux (PIPE_BUF). A
 * longer text leaves in several pieces.
 */
#define CONSOLE_WRITER_SIZE 4096

/**
 * A text on its way to a stream. It stands on the stack of whoever writes, so an error needs no
 * memory.
 */
struct console_writer {

  /**
   * Where the text goes.
   *
   * @var FILE *stream.
   */
  FILE *stream;

  /**
   * How many bytes wait.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The bytes that wait. Those behind them have no value.
   *
   * @var char bytes[CONSOLE_WRITER_SIZE].
   */
  char bytes[CONSOLE_WRITER_SIZE];
};

/**
 * Start a writer. Nothing waits in it.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param FILE *stream
 *   Where the text goes.
 */
void console_internal_writer_start(struct console_writer *writer, FILE *stream);

/**
 * Add one byte.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param char byte
 *   The byte.
 */
void console_internal_writer_add_byte(struct console_writer *writer, char byte);

/**
 * Add a text as it is.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param const char *text
 *   The text.
 */
void console_internal_writer_add(struct console_writer *writer, const char *text);

/**
 * Add a text with one space in place of each control character, also of one with two
 * bytes, so that it stays on one line and gives no command to a terminal.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param const char *text
 *   The text, with its closing zero byte.
 * @param size_t length
 *   The number of its bytes to add, at most all before the closing one.
 */
void console_internal_writer_add_clean(struct console_writer *writer, const char *text, size_t length);

/**
 * Add a character several times.
 *
 * @param struct console_writer *writer
 *   The writer.
 * @param char character
 *   The character.
 * @param size_t count
 *   How often.
 */
void console_internal_writer_add_repeated(struct console_writer *writer, char character, size_t count);

/**
 * Send what waits to the stream. Nothing waits afterwards, so the writer can go on. Without this
 * call, the last piece is lost.
 *
 * @param struct console_writer *writer
 *   The writer.
 */
void console_internal_writer_send(struct console_writer *writer);

#endif // WRITER_H
