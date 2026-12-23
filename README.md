# libconsole

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libconsole/actions/workflows/unit-tests.yml) |

A C library for command-line programs. A program describes its commands and their options, and the
library reads the command line, checks it, and runs the command that the user asks for. It writes the
help from the same descriptions, and every error has the same shape.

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
  `Error: --width needs a whole number from 1 to 20000, not 'abc'.`, then how to use the command, and
  exit code 2. After a typing mistake, the closest name is given.
- **One place for mistakes:** the functions that describe return no error. The first mistake in a
  description is kept, and every run of the program reports it, so its first test finds it.
- **Its own copies:** the console keeps a copy of every text, so yours can change or go.
- **Your memory:** it comes from liballocator, so your program can replace `malloc()` in one place.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [4.1.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v4.1.0) or later | copies the texts, and reads and writes the numbers |

## Installation

There is no release yet. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `.github/build.sh install`, which writes to `/usr/local`, or to the
folder in `PREFIX`:

```bash
git clone https://github.com/adrian-tech-enthusiast/libconsole.git
cd libconsole
.github/build.sh
sudo .github/build.sh install
sudo ldconfig
```

To put the library into your program instead, link `libconsole.a`, and `libstr.a` and
`liballocator.a` after it.

## Usage

### Example: a program with one command

```c
#include <inttypes.h>
#include <stdio.h>
#include <console.h>

static int run_resize(struct console *console, const struct console_input *input, void *context) {
  (void)console;
  (void)context;
  uint64_t width = console_input_number(input, "width");
  const char *format = console_input_text(input, "format");
  size_t photo_count = console_input_count(input, "photo");
  for (size_t i = 0; i < photo_count; i++) {
    const char *photo = console_input_text_at(input, "photo", i);
    printf("%s: %" PRIu64 " pixels wide, as %s\n", photo, width, format);
  }
  return CONSOLE_SUCCESS;
}

int main(int argc, char **argv) {
  const char *formats[] = {"jpeg", "png", "webp"};
  struct console *console = console_create("photos", "1.2.0");
  if (console == NULL) {
    fprintf(stderr, "Error: there is no memory left.\n");
    return CONSOLE_FAILURE;
  }
  struct console_command *resize = console_add_command(console, "resize", "writes smaller copies of photos", run_resize, NULL);
  console_add_argument(resize, "photo", "the photos to copy", CONSOLE_AT_LEAST_ONCE);
  console_add_number_option(resize, "width", "n", "the width in pixels", CONSOLE_REQUIRED, 1, 20000);
  console_add_choice_option(resize, "format", "name", "how the copies are stored", CONSOLE_OPTIONAL, formats, 3);
  console_set_default(resize, "format", "jpeg");
  int exit_code = console_run(console, argc, argv);
  console_destroy(console);
  return exit_code;
}
```

This is what it answers:

```
$ ./photos resize --width 800 sea.jpg sun.jpg
sea.jpg: 800 pixels wide, as jpeg
sun.jpg: 800 pixels wide, as jpeg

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
```

### What the library answers itself

| What the user writes | What is printed |
|---|---|
| `photos --help`, `photos help` | the commands, each with what it does, and the exit codes |
| `photos resize --help`, `photos help resize` | how to use one command: its arguments and options |
| `photos --version` | `photos 1.2.0` |
| `photos` | the same as `photos --help`, but on stderr and with exit code 2: nothing was asked for |

`--help` works anywhere after the command, also when something else on the command line is wrong. Only
after `--` it is an argument like any other.

### How a command line is read

| What the user writes | What it is |
|---|---|
| `--width 800`, `--width=800` | an option with its value |
| `--force` | a flag |
| `sea.jpg`, `-` | the next argument without a name |
| `--title=--force` | a value that starts with two hyphens; without the `=`, it would be an option |
| `--` | the end of the options: everything after it is an argument |

Options and arguments can come in any order after the command. When an option that isn't repeated is
given twice, the last one counts, and both are checked.

### How a program ends

| Exit code | When |
|---|---|
| 0, `CONSOLE_SUCCESS` | the command did its work, or the help or the version was printed |
| 1, `CONSOLE_FAILURE` | the command failed, the description has a mistake, there is no memory left, or stdout can't be written |
| 2, `CONSOLE_INVALID` | the command line was refused, by the library or by the command |

A command returns `CONSOLE_INVALID` when only it can tell that the values are wrong, such as two that
don't fit together. It prints the reason, and the library adds how to use the command.

A command can run another one with `console_run()`, and gets its exit code. Everything is described
before the first run: a command that describes something while it runs ends in `CONSOLE_FAILURE`.

### Compiling

Save the example as `photos.c`, and link it with the library:

```bash
gcc -o photos photos.c -lconsole
```

## API

Each function is described in [`include/console.h`](include/console.h):

| Function | What it does |
|---|---|
| `console_create()`, `console_destroy()` | make the console of a program, and free it |
| `console_add_command()` | describes a command, with the function that does its work |
| `console_add_flag()`, `console_add_text_option()`, `console_add_number_option()`, `console_add_decimal_option()`, `console_add_choice_option()` | describe an option of a command |
| `console_add_argument()`, `console_add_choice_argument()` | describe a value without a name |
| `console_set_default()` | gives an option or an argument a value for when the user gives none |
| `console_set_need()` | refuses an option when another one isn't given with it |
| `console_run()` | reads the command line, and runs the command or prints the help |
| `console_input_count()` | says how many times a flag, an option or an argument was given |
| `console_input_text()`, `console_input_number()`, `console_input_decimal()` | give a command the last value of an option, or its default |
| `console_input_text_at()`, `console_input_number_at()`, `console_input_decimal_at()` | give one of the values of a repeated option or argument |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
