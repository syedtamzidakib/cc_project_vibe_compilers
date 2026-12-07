# Vibe Compilers

Vibe Compilers is our compiler-construction project for the CSE lab at Metropolitan University, Bangladesh. It uses Flex and Bison to process MiniLang and small C-, C++-, and Java-style subsets, then generates three-address code. The project includes a command-line compiler (`mcc`) and a browser-based interface.

These are teaching-language subsets, not full implementations of C, C++, or Java. Programs use declarations and statements directly, without `#include`, `main()`, or a Java `class`. See [Limitations](#limitations) for details.

## Team

| Member | Student ID | Main responsibility |
|---|---|---|
| Syed Tamzid Akib | 232-115-148 | Lexer and parser |
| Abdur Rahim Armaan | 232-115-157 | AST, symbol table, and language checks |
| Anjum Tabassum Anta | 232-115-102 | Semantic analysis, TAC, and web interface |

## What it does

The compiler runs the source through these stages:

```text
source -> lexer -> parser and AST -> language checks -> semantic analysis -> TAC
```

It checks syntax, scopes, declarations, types, and language-specific output statements. The `--run` option interprets a successfully checked program. The web interface shows compiler results, including tokens, the AST, symbol table, TAC, errors, and program output.

The supported constructs are integers, floats, booleans, declarations, assignments, arithmetic and logical expressions, `if`/`else`, `while`, printing, and nested blocks. The manual's types and print statements have language-specific spellings: for example, Java uses `double`, `boolean`, and `System.out.println`, while C uses `float`, `bool`, and `printf`.

## Requirements

| Tool | Windows | Ubuntu/Linux |
|---|---|---|
| Flex | `win_flex` 2.6.4 (WinFlexBison) | `flex` |
| Bison | `win_bison` 3.8.2 (3.6 or newer) | `bison` |
| C compiler | `gcc` (MinGW-w64) | `gcc` |
| Make | GNU Make (optional) | `make` |
| Python 3 | tests and web server | tests and web server |

On Ubuntu, install the tools with:

```sh
sudo apt install flex bison gcc make python3
```

## Build

```sh
make
```

This creates `mcc` on Linux or `mcc.exe` on Windows; generated files are placed in `build/`. On Windows without Make, run `build_windows.bat` from PowerShell. Use `make clean` to remove generated build files.

## Run the web interface

### Python server

```sh
make web
# or: python web/server.py
```

Open <http://127.0.0.1:8000>. Choose a language, enter a program or load an example, then press Run (or Ctrl+Enter). The server listens on the local computer; stop it with Ctrl+C.

### XAMPP

1. Extract `vibe-compilers.zip` into `C:\xampp\htdocs\`.
2. Start Apache in the XAMPP Control Panel.
3. Open <http://localhost/vibe-compilers/>.

The zip includes a built `mcc.exe`, so the compiler tools are not needed just to host it. For setup help, see [docs/XAMPP.md](docs/XAMPP.md). To rebuild the archive, run `make` and then `make dist`.

## Run from the command line

```sh
mcc examples/c/sample.c
mcc --run examples/cpp/sample.cpp
mcc --lang cpp examples/c/sample.c
mcc --tokens examples/mini/sample.mc
mcc --dot ast.dot examples/java/Sample.java
mcc -o out.tac examples/cpp/sample.cpp
```

The language is selected from the file extension (`.c`, `.cpp`, or `.java`); other files use MiniLang. Use `--lang` to select one explicitly (`mini`, `c`, `cpp`, or `java`). On Windows, run `mcc.exe`; on Linux, use `./mcc` if needed.

The compiler prints each phase and stops after an error. Exit codes are `0` for success, `1` for program errors, `2` for invalid usage or a missing file, and `3` for a runtime error when using `--run`.

## Tests

```sh
make test
# or: python run_tests.py
```

The test runner checks programs in `tests/valid/` and `tests/invalid/` against their expected output. A `test-run` marker in a test file also checks interpreter output. The current suite has 43 tests covering valid programs, lexer/parser/semantic errors, language mismatches, and runtime errors.

## Project layout

```text
src/                 compiler source: lexer, parser, AST, analysis, TAC, interpreter
web/                 Python server and browser interface
examples/             sample programs for each language mode
tests/                valid and invalid programs with expected output
docs/                 report, grammar, design notes, demo, and setup guides
Makefile              build, test, web, and clean targets
build_windows.bat     Windows build script
run_tests.py          test runner
```

For more detail, see [docs/REPORT.md](docs/REPORT.md), [docs/GRAMMAR.md](docs/GRAMMAR.md), [docs/DECISIONS.md](docs/DECISIONS.md), [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md), [docs/DEMO.md](docs/DEMO.md), [docs/VIVA_PREP.md](docs/VIVA_PREP.md), and [docs/XAMPP.md](docs/XAMPP.md).

## Limitations

- C, C++, and Java modes implement only the constructs required by the project manual; they do not support functions, arrays, `for` loops, or input.
- Programs do not use `#include`, `main()`, or Java classes. C's `printf` accepts at most one value.
- Type checking follows the manual's stricter rules, so some expressions accepted by real C or C++ are rejected here.
- Some language-specific words are reserved in every mode because the compiler uses one lexer for all four.
- `--run` interprets the checked AST rather than generating machine code. It reports division by zero and stops programs that exceed the interpreter's step or output limits.

## AI use

Claude was used during development, as permitted by section 10 of the project manual. The team is responsible for understanding and explaining the project.