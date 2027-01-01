# Upgrading libconsole

What a program has to change for each new major version of libconsole, with the newest first.

## From version 2 to version 3

The compiler finds each of the places in the tables. The type of a function says which kind of
answer it gives:

| Version 2 | Version 3 |
|---|---|
| `static int run_resize(…)`, the function of a command | `static enum console_exit_code run_resize(…)` |
| `console_destroy(console)` | `console_destroy(&console)`. The pointer is `NULL` afterwards, so a second call does nothing |
| `console_table_destroy(table)` | `console_table_destroy(&table)` |

A command reads an option with the description of it, and no longer with its name. An argument has
functions of its own:

| Version 2 | Version 3 |
|---|---|
| `console_input_text(input, "format")`, for an option | `console_input_text(input, &format)` |
| `console_input_number(input, "width")` | `console_input_number(input, &width)` |
| `console_input_decimal(input, "quality")` | `console_input_decimal(input, &quality)` |
| `console_input_count(input, "force") > 0` | `console_input_is_given(input, &force)` |
| `console_input_count(input, "tag")` | `console_input_count(input, &tag)` |
| `console_input_text_at(input, "tag", i)`, `console_input_number_at()`, `console_input_decimal_at()` | `console_input_text_at(input, &tag, i)`, and the same for the other two |
| `console_input_text(input, "photo")`, for an argument | `console_input_argument(input, &photo)` |
| `console_input_count(input, "photo") > 0` | `console_input_has_argument(input, &photo)` |
| `console_input_count(input, "photo")` | `console_input_argument_count(input, &photo)` |
| `console_input_text_at(input, "photo", i)` | `console_input_argument_at(input, &photo, i)` |

So the description moves from the function that adds it to the top of the file, where the command sees
it too. In version 2, a program had this:

```text
static int run_resize(struct console *console, const struct console_input *input, void *context) {
  uint64_t pixels = console_input_number(input, "width");
  …
}

static void describe(struct console_command *resize) {
  const struct console_option width = {.name = "width", .value_name = "n", .description = "the width"};
  console_add_number_option(resize, &width, 1, 20000);
}
```

In version 3, it has this:

```text
static const struct console_option width = {.name = "width", .value_name = "n", .description = "the width"};

static enum console_exit_code run_resize(struct console *console, const struct console_input *input, void *context) {
  size_t pixels = console_input_number(input, &width);
  …
}

static void describe(struct console_command *resize) {
  console_add_number_option(resize, &width, 1, 20000);
}
```

A whole number is a `size_t`, the type in which C counts:

| Version 2 | Version 3 |
|---|---|
| `uint64_t count = console_input_number(…)`, and the same for `console_input_number_at()` | `size_t count = console_input_number(…)` |
| `console_add_number_option(resize, &width, 1, UINT64_MAX)` | `console_add_number_option(resize, &width, 1, SIZE_MAX)` |
| `printf("%" PRIu64, count)` | `printf("%zu", count)` |

Version 2 only built where the two types are equally large. So an old call still compiles there and
gives the same number, and a `(size_t)` in front of it can go out. `console.h` no longer includes
`<stdint.h>`: a program that writes `SIZE_MAX` or `uint64_t` includes it.

A text with values in it is one call. Both functions are in a header of their own,
`#include <console_rule_exceptions.h>`:

| Version 2 | Version 3 |
|---|---|
| `length = snprintf(text, sizeof(text), "%zu photos.", count)` and then `console_print_formatted(console, text, length)` | `console_print_text(console, "%zu photos.", count)` |
| `length = snprintf(text, sizeof(text), "%.1f MB", size)` and then `console_table_add_formatted(table, text, length)` | `console_table_add_text(table, "%.1f MB", size)` |

The array and its size go out: a text can have any length. So nothing is cut off any more, and the
errors "that was cut off" and "that is longer than the given length" are gone. Look at each
`printf()` of your commands, too: `console_print_text()` notices a full disk, and writes the line
break itself.

A list of words and the header of a table end with `NULL`, as `argv` does, and nobody counts them:

| Version 2 | Version 3 |
|---|---|
| `formats[] = {"jpeg", "png"}` and `console_add_choice_option(resize, &format, formats, 2)` | `formats[] = {"jpeg", "png", NULL}` and `console_add_choice_option(resize, &format, formats)` |
| `console_add_choice_argument(list, &order, orders, 2)` | `console_add_choice_argument(list, &order, orders)`, with `NULL` at the end of `orders` |
| `header[] = {"Photo", "Size"}` and `console_table_create(console, header, 2)` | `header[] = {"Photo", "Size", NULL}` and `console_table_create(console, header)` |

The compiler finds the count that is too much, and it doesn't find a `NULL` that is missing. So write
the `NULL` first, and take the count out then.

The library needs new versions of the three that it is linked with: liballocator 4, libstr 6.1 and
liblogger 3. Each has an `UPGRADING.md` of its own. What a command sends to liblogger looks the same
on stderr as before, and one thing is new: a program that adds stderr to liblogger itself sees each
message once. In version 2 it came twice.

An old compiler only warns of a command's function that gives an `int`. Change it all the same.

`console_run()` still gives an `int`, for `main()` to return. So a command that returns what an inner
run gave writes the type: `return (enum console_exit_code)exit_code;`.

Look at what each command returns, too. A status of a library and a `bool` were an `int` like any other,
and a `true` ended the program in 1. Now the compiler finds a status of another library, with `-Wextra`.
It doesn't find a `bool`.

## From version 1 to version 2

A program, an option and an argument are described by a struct now, so that two texts can't change
places. A text from `snprintf()` has functions of its own. The compiler finds each of these calls:

| Version 1 | Version 2 |
|---|---|
| `console_create("photos", "1.2.0")` | `console_create(&program)`, with a `struct console_program`: its `.name` and `.version` |
| `console_add_flag(resize, "force", "replaces copies")` | `console_add_flag(resize, &force)`, with a `struct console_option`: its `.name` and `.description` |
| `console_add_text_option(resize, "tag", "text", "a word", CONSOLE_REPEATED)` | `console_add_text_option(resize, &tag)`, with a `struct console_option`: its `.name`, `.value_name`, `.description` and `.use` |
| `console_add_number_option()`, `console_add_decimal_option()`, `console_add_choice_option()` | the same struct, and behind it the limits or the words, as before |
| `console_add_argument(resize, "photo", "the photos", CONSOLE_REPEATED)`, `console_add_choice_argument()` | `console_add_argument(resize, &photo)`, with a `struct console_argument`: its `.name`, `.description` and `.use` |
| `console_set_default(resize, "format", "jpeg")` | `.default_value = "jpeg"` in the struct of the option or argument |
| `console_set_need(resize, "tag-size", "tag")` | `.needs = "tag"` in the struct of `--tag-size` |
| `console_print(console, text, length)`, `console_table_add(table, text, length)` | `console_print_formatted(console, text, length)`, `console_table_add_formatted(table, text, length)` |
| `console_print(console, "done.", 0)`, `console_table_add(table, "sea.jpg", 0)` | `console_print(console, "done.")`, `console_table_add(table, "sea.jpg")` |

Here the compiler finds nothing, but the library does something else:

- **`console_create()` gives `NULL` only when there is no memory left.** A name or a version that is
  missing is a mistake of the description now, and `console_run()` reports it.
- **The word for a value** has up to 63 letters, digits and hyphens. Version 1 took any text that
  isn't empty.
- **After a write to stdout that failed,** no more results are printed. Version 1 could write the
  next one behind half a line.
- **A command that frees its own console** gets an error, and ends in 1. Version 1 read freed
  memory.
- **Two errors say more:** `photos --quiet resize` was an unknown option, and now it "comes after
  the command"; for `1e999`, the option needs a number "that a double can hold".
