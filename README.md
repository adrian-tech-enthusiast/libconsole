# libconsole

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libconsole/actions/workflows/unit-tests.yml) |

A C library for command-line programs. A program describes its commands and their options, and the
library reads the command line, checks it, and runs the command that the user asks for. It writes
the help from the same descriptions, and every error has the same shape. The command line follows
the conventions of [POSIX](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/V1_chap12.html)
and of [GNU](https://www.gnu.org/prep/standards/html_node/Command_002dLine-Interfaces.html), with
long options only.

## Features

- **Commands:** `photos resize` and `photos list` are two functions of your program. The library
  runs the right one, and only when the whole command line is right.
- **Options with a kind:** a flag, a text, a whole number, a decimal number or one of a list of
  words. Numbers have limits, and a wrong value is refused with what it must be. The decimal sign is
  a point, whatever language your program is set to.
- **Arguments:** the values without a name, such as files. The last one can be repeated.
- **Rules:** an option can be required, repeated, have a default, or need another option.
- **Help that is never out of date:** `photos --help` lists the commands, and `photos resize --help`
  every option with its default, its limits and its words. `photos --version` prints the version.
- **Errors that say what to do:** one line on stderr, such as
  `Error: --width needs a whole number from 1 to 20000, not 'abc'.`, then how to use the command,
  and exit code 2. After a typing mistake, the closest name is given.
- **Results on stdout, messages on stderr:** `console_print()` and `console_print_text()` write a
  result, and the program ends in 1 when the disk is full. Messages go through
  [liblogger](https://github.com/adrian-tech-enthusiast/liblogger), also those of the libraries that
  your command calls. Every command understands `--quiet`, which shows results and errors only, and
  `--verbose`, which shows details too.
- **Tables:** results in columns that line up, also with letters such as `é`.
- **One place for mistakes:** the functions that describe return no error. The first mistake in a
  description is kept, and every run of the program reports it, so its first test finds it.
- **Its own copies:** the console keeps a copy of every text, so yours can change or go.
- **Your memory:** it comes from liballocator, so your program can replace `malloc()` in one place.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [POSIX.1-2024, Base Definitions, section 12.2, Utility Syntax Guidelines](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/V1_chap12.html) (IEEE and The Open Group, 2024) | four of the 14 guidelines. 7: the value of an option can't be left out. 10: `--` ends the options. 11: the order of the options doesn't matter, and the values of a repeated one keep theirs. 13: `-` alone is an argument, and your command decides what it means | `console_run()` |
| [GNU Coding Standards, section 4.8, Standards for Command Line Interfaces](https://www.gnu.org/prep/standards/html_node/Command_002dLine-Interfaces.html) (Free Software Foundation) | long options, and `--help` and `--version`, which print to stdout and end the program with success | `console_run()` |
| [The GNU C Library 2.44, section 26.1.1, Program Argument Syntax Conventions](https://sourceware.org/glibc/manual/2.44/html_node/Argument-Syntax.html) (Free Software Foundation, 2026) | the form `--name=value`, and names that are words with hyphens between them | `console_run()`, `console_add_flag()` and the other options |
| [RFC 5424, The Syslog Protocol](https://www.rfc-editor.org/rfc/rfc5424) (IETF, 2009, standards track), section 6.2.1 | the levels of the messages behind `--quiet` and `--verbose`; liblogger does this part | `console_run()` |
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | which bytes start a character, to count the characters of a text | `console_table_print()` |

- **There are no short options** such as `-w`. POSIX has only those (guidelines 3 to 5), the long
  ones come from GNU, and GNU asks for both. A long name can't be abbreviated, as it can in GNU
  programs.
- **Options and arguments come in any order,** as in GNU programs. Guideline 9 of POSIX has the
  options first.
- **A value that starts with two hyphens** needs the form `--title=--force`. For POSIX, whatever
  follows the option is its value.
- **`--version` prints one line,** the name and the version. GNU also asks for the copyright and the
  license, and for an address for mistakes in the text of `--help`.

## Requirements

You need a C compiler with C11 atomics, such as `gcc` or `clang`. One header,
`console_rule_exceptions.h`, also needs an attribute that these two have. A program for another
compiler can leave it out. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.3.0) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.8.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.8.0) or later | copies, compares and cuts the texts, and reads and writes the numbers |
| [liblogger](https://github.com/adrian-tech-enthusiast/liblogger#installation) | [3.1.0](https://github.com/adrian-tech-enthusiast/liblogger/releases/tag/v3.1.0) or later | takes the messages of your program and of its libraries |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libconsole doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.3.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.3.0) or later | compares sizes, and tells whether a number is between its limits |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.2](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.2) or later | counts the characters of a cell, and gives a text without its control characters |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libconsole/releases). After the three
libraries above, these commands install version 3.1.2:

1. Download the library and its two headers:

   ```bash
   VERSION=v3.1.2
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libconsole/releases/download/$VERSION/libconsole.so.3 -o /usr/local/lib/libconsole.so.3
   sudo ln -sf libconsole.so.3 /usr/local/lib/libconsole.so
   for header in console console_rule_exceptions; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libconsole/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libconsole.so
   ```

To put the library into your program instead, take `libconsole.a` from the same release;
[Compiling](#compiling) has the command. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `sudo .github/build.sh install`, which writes to `/usr/local`, or to
the folder in `PREFIX`.

## Usage

### Example: a program with one command

```c
#include <stdio.h>
#include <console.h>
#include <console_rule_exceptions.h>
#include <logger.h>

static const struct console_argument photo = {
  .name = "photo",
  .description = "the photos to copy",
  .use = CONSOLE_AT_LEAST_ONCE,
};

static const struct console_option width = {
  .name = "width",
  .value_name = "n",
  .description = "the width in pixels",
  .use = CONSOLE_REQUIRED,
};

static const struct console_option format = {
  .name = "format",
  .value_name = "name",
  .description = "how the copies are stored",
  .default_value = "jpeg",
};

static enum console_exit_code run_resize(struct console *console, const struct console_input *input, void *context) {
  (void)context;
  size_t pixels = console_input_number(input, &width);
  const char *type = console_input_text(input, &format);
  size_t photo_count = console_input_argument_count(input, &photo);
  for (size_t i = 0; i < photo_count; i++) {
    const char *path = console_input_argument_at(input, &photo, i);
    logger_log(LOGGER_INFO, "resize", path);
    console_print_text(console, "%s: %zu pixels wide, as %s", path, pixels, type);
  }
  if (pixels < 100) {
    logger_log(LOGGER_WARNING, "resize", "the copies are very small.");
  }
  return CONSOLE_SUCCESS;
}

static const struct console_program program = {
  .name = "photos",
  .version = "1.2.0",
};

static const char *const formats[] = {"jpeg", "png", "webp", NULL};

int main(int argc, char **argv) {
  struct console *console = console_create(&program);
  if (console == NULL) {
    fprintf(stderr, "Error: there is no memory left.\n");
    return CONSOLE_FAILURE;
  }
  struct console_command *resize = console_add_command(console, "resize", "writes smaller copies of photos", run_resize, NULL);
  console_add_argument(resize, &photo);
  console_add_number_option(resize, &width, 1, 20000);
  console_add_choice_option(resize, &format, formats);
  int exit_code = console_run(console, argc, argv);
  console_destroy(&console);
  return exit_code;
}
```

Each option has one description, which stands at the top of the file. `main()` adds it to the
command, and the command reads the value with it. So a typing error in `&width` doesn't compile.

The `NULL` in `formats` ends the list: the library counts the words up to it. Without one, it reads
what stands behind the list. The columns of a table end in the same way.

This is what it answers:

```console
$ ./photos resize --width 800 sea.jpg sun.jpg
sea.jpg: 800 pixels wide, as jpeg
sun.jpg: 800 pixels wide, as jpeg

$ ./photos resize --width 50 sea.jpg --verbose
Info: sea.jpg
sea.jpg: 50 pixels wide, as jpeg
Warning: the copies are very small.

$ ./photos resize --width 0 sea.jpg
Error: --width needs a whole number from 1 to 20000, not '0'.
Usage: photos resize --width <n> [options] <photo>...

$ ./photos resize --widht 800 sea.jpg
Error: unknown option '--widht'. Did you mean '--width'?
Usage: photos resize --width <n> [options] <photo>...

$ ./photos resize --help
Usage: photos resize --width <n> [options] <photo>...

writes smaller copies of photos

Arguments:
  <photo>...       the photos to copy (required; repeatable)

Options:
  --width <n>      the width in pixels (required; a whole number from 1 to 20000)
  --format <name>  how the copies are stored (default: jpeg; one of jpeg, png, webp)

Options of every command:
  --help           shows this help
  --quiet          shows results and errors only
  --verbose        shows details too
```

### What the library answers itself

| What the user writes | What is printed |
|---|---|
| `photos --help`, `photos help` | the commands, each with what it does, and the exit codes |
| `photos resize --help`, `photos help resize`, `photos help resize --help` | how to use one command: its arguments and options |
| `photos --version` | `photos 1.2.0` |
| `photos` | the same as `photos --help`, but on stderr and with exit code 2: nothing was asked for |

`--help` works anywhere after the command, also when something else on the command line is wrong.
Only after `--` it is an argument like any other.

What follows `photos --help` and `photos --version` is ignored, as sections 4.8.1 and 4.8.2 of the
GNU Coding Standards ask for. `photos help` is a command, so it refuses a word that it doesn't know.

### How a command line is read

| What the user writes | What it is |
|---|---|
| `--width 800`, `--width=800` | an option with its value |
| `--force` | a flag |
| `sea.jpg`, `-` | the next argument without a name |
| `--title=--force` | a value that starts with two hyphens; without the `=`, it would be an option |
| `--` | the end of the options: everything after it is an argument |
| `-- -x.jpg`, `-- -5` | an argument that begins with a hyphen; without the `--`, it would be an unknown option |

Options and arguments can come in any order after the command. When an option is given twice, both
values are checked, and the last one counts. A repeated one gives all its values to the command.

### Results and messages

A **result** is what the user asked for. `console_print()` writes a finished text to stdout, and a
line break behind it. `console_print_text()` does the same with a text that has values in it, as
`printf()` takes them. The text can have any length. A value that can't be written never gives half
a line: an error takes its place, and the program ends in 1.

`console_print_text()` and `console_table_add_text()` have a header of their own. They take any
number of values, and have an attribute for the compiler. Both aren't in the rules for the code of
this library, and the header says why they have them all the same. In your program, the compiler
warns when a value doesn't fit its `%zu` or `%s`.

A **message** tells the user about the work. Send it with `logger_log()` of
[liblogger](https://github.com/adrian-tech-enthusiast/liblogger), and so does every library that
your command calls. While a command runs, `console_run()` shows the messages on stderr:

| What the user writes | What stderr shows |
|---|---|
| `photos resize --quiet` | errors, and what is more important |
| `photos resize` | also warnings and notices |
| `photos resize --verbose` | also info and debug |

- When both are given, the last one counts. The results are printed in any case.
- An error leaves in one piece of up to 4096 bytes, and so does each message. So the errors of
  programs that run side by side don't mix.
- When stdout and stderr go into one file, as with `> both.txt 2>&1`, the messages can stand before
  the results: C writes the results into a file in large pieces, and the messages at once. On a
  screen, both come in the order in which they were written.
- For a log file, add the file to liblogger yourself, with `logger_add_stream()`. It gets the
  messages that you choose there, whatever the user writes.
- When you add stderr to liblogger yourself, it shows what you chose, and `--quiet` and `--verbose`
  change nothing.
- Seven destinations of your own are the most. With eight, there is no place for the messages, and
  the command doesn't start.
- A command that starts threads waits for them before it returns, and before it runs another
  command, because liblogger can't change its destinations while another thread sends a message.

### Tables

A command fills a table cell by cell, from left to right, and prints it at the end. The library
copies each cell:

```c
struct photo {
  const char *name;
  double megabytes;
};

static void print_sizes(struct console *console, const struct photo *photos, size_t photo_count) {
  static const char *const header[] = {"Photo", "Size", NULL};
  struct console_table *table = console_table_create(console, header);
  for (size_t i = 0; i < photo_count; i++) {
    console_table_add(table, photos[i].name);
    console_table_add_text(table, "%.1f MB", photos[i].megabytes);
  }
  console_table_print(table);
  console_table_destroy(&table);
}
```

```text
Photo      Size
---------  ------
café.jpeg  0.9 MB
sea.jpeg   2.1 MB
```

- Two spaces stand between columns. A line break or a tab in a cell is printed as a space, so that a
  row stays one line.
- The table is looked at before the first line is printed. After a cell that is `NULL`, a row that
  isn't full or memory that was missing, an error takes its place, and the program ends in 1.
- None of these functions needs a check: they take the `NULL` of a table that couldn't be made.
- A column counts one place for each character. A Chinese letter or an emoji takes two places on
  most screens, and an accent that is a character of its own takes none, so a row with them doesn't
  line up.
- The table is in memory until it is freed. For a million rows, print each with `console_print()`.

### How a program ends

| Exit code | When |
|---|---|
| 0, `CONSOLE_SUCCESS` | the command did its work, or the help or the version was printed |
| 1, `CONSOLE_FAILURE` | the command failed, returned a number that isn't in this table, or printed a text that is `NULL` or can't be written, the description has a mistake, there is no memory left, liblogger can't take the messages, or stdout can't be written |
| 2, `CONSOLE_INVALID` | the command line was refused, by the library or by the command |

A command returns `CONSOLE_INVALID` when only it can tell that the values are wrong, such as two
that don't fit together. It sends the reason as an error, and the library adds how to use the
command. It sends the reason for a `CONSOLE_FAILURE` too, because the library adds nothing to that.

These three are all there are. When a command returns any other number, such as `3`, an error says
so, and the program ends in 1.

A command returns, and doesn't call `exit()`. The end of the run looks whether all results could be
written, and after an `exit()` nobody does.

A command can run another one with `console_run()`, and gets its exit code. The inner one shows the
same messages as the outer one, unless its own command line has `--quiet` or `--verbose`. Everything
is described before the first run: a command that describes something while it runs ends in
`CONSOLE_FAILURE`.

### Compiling

Save the example as `photos.c`, and link it with the library:

```bash
gcc -o photos photos.c -lconsole -llogger
```

With the static libraries, the program needs none of them when it runs. Each one stands in front of
those that it calls:

```bash
gcc -o photos photos.c libconsole.a libstr.a liblogger.a liballocator.a
```

## API

Each function is described in [`include/console.h`](include/console.h), and the two with `_text` at
the end in [`include/console_rule_exceptions.h`](include/console_rule_exceptions.h):

| Function | What it does |
|---|---|
| `console_create()`, `console_destroy()` | make the console of a program, and free it |
| `console_add_command()` | describes a command, with the function that does its work |
| `console_add_flag()`, `console_add_text_option()`, `console_add_number_option()`, `console_add_decimal_option()`, `console_add_choice_option()` | describe an option of a command |
| `console_add_argument()`, `console_add_choice_argument()` | describe a value without a name |
| `console_run()` | reads the command line, and runs the command or prints the help |
| `console_input_is_given()` | says whether the user gave a flag or an option |
| `console_input_text()`, `console_input_number()`, `console_input_decimal()` | give a command the last value of an option, or its default |
| `console_input_count()` | says how many times an option was given that can be repeated |
| `console_input_text_at()`, `console_input_number_at()`, `console_input_decimal_at()` | give one of the values of a repeated option |
| `console_input_has_argument()`, `console_input_argument()` | say whether the user gave an argument, and give its last value or its default |
| `console_input_argument_count()`, `console_input_argument_at()` | say how many times a repeated argument was given, and give one of its values |
| `console_print()` | prints a result and a line break |
| `console_print_text()` | does the same with values in the text, as `printf()` writes them |
| `console_table_create()`, `console_table_destroy()` | start a table with the names of its columns, and free it |
| `console_table_add()` | adds the next cell |
| `console_table_add_text()` | does the same with values in the text, as `printf()` writes them |
| `console_table_print()` | prints the table |

## How it is built

Each file of `src/` is one part, and each one calls only those above it. A program calls the
functions of `console.c`, `describe.c`, `input.c`, `run.c`, `print.c` and `table.c`; the others are
for the library itself. The structs of a console and of a command stand in `console_fields.h` and
`command.h`, and every file reads them there, also one above `command.c`.

| File | What it does |
|---|---|
| **For all of them** | |
| `writer.c` | collects what goes to a stream, so that an error leaves in one piece, and keeps a text on its line |
| `output.c` | knows the two streams, and how an error looks |
| `mistake.c` | says what the program did wrong: keeps the first mistake of its description, or reports the one of a command that runs |
| `library_options.c` | has the library's own options in one table: `--help`, `--quiet`, `--verbose` and `--version` |
| `screen.c` | shows the messages of liblogger during a run: `console.c` makes it, and `run_command.c` turns it on |
| **What a program describes** | |
| `command.c` | has a command with its options and arguments: makes them, finds them and frees them |
| `console.c` | makes a console, and frees it with its commands |
| `value.c` | turns a text into a checked value, and says what a value must be |
| `description_check.c` | finds what is wrong with a new command, option or argument |
| `describe.c` | takes a command, an option or an argument from the program |
| `needs.c` | connects each option with the one that it needs, when everything is described |
| **A run** | |
| `closest.c` | finds the name that the user probably meant |
| `input.c` | has the values of one command line, and gives them to the command |
| `read_arguments.c` | reads one argument after another: an option with its value, a flag, or an argument without a name |
| `parse.c` | turns the command line into the values of the command, or says why it is refused: puts what was read in groups, and checks that nothing is missing |
| `form.c` | writes an option as the user writes it: `--width <n>` |
| `refusal.c` | says what the user did wrong |
| `help.c` | writes the help, the version and the usage lines |
| `run_command.c` | runs one command, and works out the exit code |
| `run.c` | decides what a command line asks for |
| **The results** | |
| `print.c` | prints a line |
| `table.c` | prints a table whose columns line up |

So `console_add_number_option()` in `describe.c` lets `description_check.c` look at the option, and
`command.c` make a copy of it. When something is wrong, `mistake.c` keeps that, and `console_run()`
reports it before anything else. For `photos resize --width 800 sea.jpg`, `run.c` finds the command,
and `parse.c` lets `read_arguments.c` read the rest, with `value.c` for the 800. When the user has
made a mistake, `refusal.c` writes it, and `help.c` a usage line. Otherwise `run_command.c` calls
the function of the program. That one gets its values from `input.c`, and prints with `print.c` and
`table.c`.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 2.2.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libconsole by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libconsole

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
