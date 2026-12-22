#include <string.h>
#include "output.h"
#include "structs.h"

/**
 * The first character that isn't a control character: a space. The ones below
 * are control characters in ASCII and in UTF-8.
 */
#define FIRST_PRINTABLE 0x20

/**
 * The one control character above them: DEL.
 */
#define DELETE_CHARACTER 0x7F

/** {@inheritdoc} */
void console_set_streams(struct console *console, FILE *output, FILE *error_output) {
  console->output = output;
  console->error_output = error_output;
}

/** {@inheritdoc} */
void console_write_text(FILE *stream, const char *text, size_t length) {
  for (size_t i = 0; i < length; i++) {
    unsigned char character = (unsigned char)text[i];
    int is_control = (character < FIRST_PRINTABLE) || (character == DELETE_CHARACTER);
    fputc((is_control != 0) ? ' ' : character, stream);
  }
}

/** {@inheritdoc} */
void console_write_error(const struct console *console, const char *text) {
  size_t length = strlen(text);
  fputs("Error: ", console->error_output);
  console_write_text(console->error_output, text, length);
  fputc('\n', console->error_output);
}
