# libconsole

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libconsole/actions/workflows/unit-tests.yml) |

A C library for command-line programs. A program will describe its commands and options, and the
library will read the command line, check it, write the help and give every error the same shape.

## Features

- **The console:** `console_create()` gives a program its console, with its name and its version, and
  `console_destroy()` frees it. The commands and their options come next.
- **Its own copies:** the console keeps a copy of every text, so yours can change or go.
- **Your memory:** it comes from liballocator, so your program can replace `malloc()` in one place.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [4.0.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v4.0.0) or later | copies the texts |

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

### Example: create a console

```c
#include <stdio.h>
#include <stdlib.h>
#include <console.h>

int main(void) {
  struct console *console = console_create("photos", "1.2.0");
  if (console == NULL) {
    fprintf(stderr, "Error: there is no memory left.\n");
    return EXIT_FAILURE;
  }
  console_destroy(console);
  return EXIT_SUCCESS;
}
```

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lconsole
```

## API

Each function is described in [`include/console.h`](include/console.h):

| Function | What it does |
|---|---|
| `console_create()`, `console_destroy()` | make the console of a program, and free it |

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
