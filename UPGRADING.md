# Upgrading libconsole

What a program has to change for each new major version of libconsole, with the newest first.

## From version 2 to version 3

The type of a function says which kind of answer it gives. The compiler finds each of these places:

| Version 2 | Version 3 |
|---|---|
| `static int run_resize(…)`, the function of a command | `static enum console_exit_code run_resize(…)` |
| `console_destroy(console)` | `console_destroy(&console)`. The pointer is `NULL` afterwards, so a second call does nothing |
| `console_table_destroy(table)` | `console_table_destroy(&table)` |

An old compiler only warns of a command's function that gives an `int`. Change it all the same.

`console_run()` still gives an `int`, for `main()` to return. So a command that returns what an inner
run gave writes the type: `return (enum console_exit_code)exit_code;`.

Look at what each command returns, too. A status of a library and a `bool` were an `int` like any other,
and a `true` ended the program in 1. Now the compiler finds a status of another library, with `-Wextra`.
It doesn't find a `bool`.

This is new, and can make your program shorter:

- **`console_input_is_given(input, "force")`** says whether the user gave a flag, an option or an
  argument. Version 2 needed `console_input_count(input, "force") > 0`.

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
