#include <string.h>
#include "output.h"
#include "refusal.h"
#include "value.h"

/**
 * Write what the user typed, between quotes.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal, with the text.
 */
static void write_quoted(FILE *stream, const struct console_refusal *refusal) {
  fputc('\'', stream);
  console_write_text(stream, refusal->text, refusal->text_length);
  fputc('\'', stream);
}

/**
 * Write the name of an option or argument as the user writes it: --width or
 * <photo>.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_name(FILE *stream, const struct console_item *item) {
  if (item->is_argument != 0) {
    fprintf(stream, "<%s>", item->name);
    return;
  }
  fprintf(stream, "--%s", item->name);
}

/**
 * Write an option with the word for its value: --width <n>. A flag and an
 * argument have none.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_item *item
 *   The option or argument.
 */
static void write_form(FILE *stream, const struct console_item *item) {
  write_name(stream, item);
  if (item->value_name != NULL) {
    size_t length = strlen(item->value_name);
    fputs(" <", stream);
    console_write_text(stream, item->value_name, length);
    fputc('>', stream);
  }
}

/**
 * Write what is wrong with a value.
 *
 * @param FILE *stream
 *   Where it goes.
 * @param const struct console_refusal *refusal
 *   The refusal.
 */
static void write_wrong_value(FILE *stream, const struct console_refusal *refusal) {
  write_name(stream, refusal->item);
  fputs(" needs ", stream);
  console_value_describe(stream, refusal->item, refusal->text);
  // A text is refused only when it is empty, so there is nothing to quote.
  if (refusal->item->kind != CONSOLE_ITEM_TEXT) {
    fputs(", not ", stream);
    write_quoted(stream, refusal);
  }
  fputc('.', stream);
}

/** {@inheritdoc} */
void console_refusal_write(FILE *stream, const struct console_refusal *refusal) {
  switch (refusal->kind) {
    case CONSOLE_REFUSAL_NO_COMMAND:
      fputs("no command is given.", stream);
      break;
    case CONSOLE_REFUSAL_UNKNOWN_COMMAND:
      fputs("unknown command ", stream);
      write_quoted(stream, refusal);
      fputc('.', stream);
      break;
    case CONSOLE_REFUSAL_UNKNOWN_OPTION:
      fputs("unknown option ", stream);
      write_quoted(stream, refusal);
      fputc('.', stream);
      break;
    case CONSOLE_REFUSAL_UNEXPECTED_ARGUMENT:
      fputs("unexpected argument ", stream);
      write_quoted(stream, refusal);
      fputc('.', stream);
      break;
    case CONSOLE_REFUSAL_NO_VALUE:
      write_name(stream, refusal->item);
      fputs(" needs a value: ", stream);
      write_form(stream, refusal->item);
      fputc('.', stream);
      break;
    case CONSOLE_REFUSAL_FLAG_VALUE:
      write_name(stream, refusal->item);
      fputs(" takes no value.", stream);
      break;
    case CONSOLE_REFUSAL_WRONG_VALUE:
      write_wrong_value(stream, refusal);
      break;
    case CONSOLE_REFUSAL_MISSING:
      write_form(stream, refusal->item);
      fputs(" is required.", stream);
      break;
    case CONSOLE_REFUSAL_NEED:
      write_name(stream, refusal->item);
      fputs(" needs ", stream);
      write_form(stream, refusal->item->needed_item);
      fputc('.', stream);
      break;
    default:
      fputs("the command line is refused.", stream);
      break;
  }
}
