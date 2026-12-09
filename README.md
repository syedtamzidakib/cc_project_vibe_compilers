# Vibe Compilers

**▶ Try it online: <https://vibe-compilers.onrender.com>**

[![Deploy to Render](https://render.com/images/deploy-to-render-button.svg)](https://render.com/deploy?repo=https://github.com/syedtamzidakib/cc_project_vibe_compilers)

Vibe Compilers is our compiler-construction project for the CSE lab at Metropolitan University, Bangladesh. It uses Flex and Bison to process MiniLang and small C-, C++-, and Java-style subsets, then generates three-address code. The project includes a command-line compiler (`mcc`) and a browser-based interface with a terminal that runs your program, including programs that read input.

These are teaching-language subsets, not full implementations of C, C++, or Java. See [Limitations](#limitations) for details.

## Team

| Member | Student ID | Main responsibility |
|---|---|---|
| Syed Tamzid Akib | 232-115-148 | Lexer and parser |
| Abdur Rahim Armaan | 232-115-157 | AST, symbol table, and language checks |
| Anjum Tabassum Anta | 232-115-102 | Semantic analysis, TAC, and web interface |

## What it does

The compiler runs the source through these stages:

```text
source -> lexer -> parser and AST -> language checks -> semantic analysis -> TAC -> (run)
```

It checks syntax, scopes, declarations, types, and language-specific statements. The `--run` option interprets a successfully checked program. The web interface shows compiler results, including tokens, the AST, symbol table, TAC, errors, and program output.

The supported constructs are integers, floats, booleans, declarations, assignments, arithmetic and logical expressions, `if`/`else`, `while`, printing, reading input, and nested blocks. Each language uses its own spelling:

| | MiniLang | C | C++ | Java |
|---|---|---|---|---|
| Output | `print x;` | `printf("%d %f\n", a, b);` | `cout << a << endl;` | `System.out.println(a);` |
| Input | `read a, b;` | `scanf("%d %f", &a, &b);` | `cin >> a >> b;` | `a = sc.nextInt();` |
| Types | `int float bool` | `int float bool` | `int float bool` | `int double boolean` |
| Program shape | statements | statements, or `#include` + `int main()` | statements, or `#include` + `using namespace std;` + `int main()` | statements, or `import` + `class` + `main` |

`#include`, `main()`, `using namespace std;`, `std::`, `import` and a Java `class` are **optional**: a program can be written like the manual's sample (statements from top to bottom) or like a normal C, C++, or Java program. Java input needs `Scanner sc = new Scanner(System.in);` first. Using a construct from another language (for example `printf` in C++) is reported as a language error, with a hint saying which language the code looks like.

## Use it online

Open <https://vibe-compilers.onrender.com>. Choose a language, type a program or load an example, write the program's input in the **Input** box (values separated by spaces or new lines), and press **Run** (or Ctrl+Enter). The output appears in the terminal under the editor.

The site runs on Render's free plan: after 15 minutes without visitors it sleeps, so the first visit can take about a minute to load.

### Deploying it again (Render + Docker)

The repository contains everything Render needs: [`Dockerfile`](Dockerfile) builds the compiler on Linux, runs all tests and starts the web server; [`render.yaml`](render.yaml) describes the service. To deploy a copy: click **Deploy to Render** above (or in Render choose **New → Blueprint** and select this repository), sign in with GitHub, and confirm. Render rebuilds the site after every push to `main`.

To try the same container on your own PC (needs Docker Desktop):

```sh
docker build -t vibe-compilers .
docker run -p 10000:10000 vibe-compilers
```

Then open <http://localhost:10000>.

## Requirements (to build it yourself)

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

## Run the web interface on your PC

```sh
make web
# or: python web/server.py
```

Open <http://127.0.0.1:8000>. The server listens on the local computer only; stop it with Ctrl+C.

## Run from the command line

```sh
mcc examples/c/sample.c
mcc --run examples/cpp/sample.cpp
mcc --run examples/c/scanf_and_printf.c < examples/c/scanf_and_printf.input
mcc --lang cpp examples/c/sample.c
mcc --tokens examples/mini/sample.mc
mcc --dot ast.dot examples/java/Sample.java
mcc -o out.tac examples/cpp/sample.cpp
```

The language is selected from the file extension (`.c`, `.cpp`, or `.java`); other files use MiniLang. Use `--lang` to select one explicitly (`mini`, `c`, `cpp`, or `java`). With `--run`, a program that reads input reads it from the keyboard, or from a file with `< file`. On Windows, run `mcc.exe`; on Linux, use `./mcc` if needed.

The compiler prints each phase and stops after an error. Exit codes are `0` for success, `1` for program errors, `2` for invalid usage or a missing file, and `3` for a runtime error when using `--run` (for example division by zero, missing input, or input of the wrong type).

## Tests

```sh
make test
# or: python run_tests.py
```

The test runner checks programs in `tests/valid/` and `tests/invalid/` against their expected output. A `test-run` marker in a test file also checks the program's output, and a `NAME.input` file next to a test is given to it as input. The current suite has 59 tests covering valid programs in all four languages, input and output, lexer/parser/semantic errors, language mismatches, program-structure rules, and runtime errors. GitHub Actions runs the build, the tests, and the Docker build after every push ([`.github/workflows/build.yml`](.github/workflows/build.yml)).

## Directory structure

```text
cc_project_vibe_compilers/
├── src/                          compiler source code (C, Flex, Bison)
│   ├── main.c                    driver: options (--lang, --run, --tokens, ...), runs the phases in order
│   ├── common/
│   │   ├── common.h              Language and DataType types, error reporting interface
│   │   └── common.c              error messages with line numbers, error counters
│   ├── lexer/
│   │   └── lexer.l               Flex specification: one lexer for all four languages
│   ├── parser/
│   │   └── parser.y              Bison grammar: one parser for all four languages, builds the AST
│   ├── ast/
│   │   ├── ast.h                 AST node kinds and fields
│   │   └── ast.c                 node constructors, tree printer, Graphviz output
│   ├── language/
│   │   ├── language.h            language-specific features (printf, cin, Scanner, main, ...)
│   │   └── language.c            checks each construct belongs to the selected language
│   ├── symbol_table/
│   │   ├── symtab.h              symbol table interface
│   │   └── symtab.c              symbols with nested scopes and shadowing
│   ├── semantic/
│   │   ├── semantic.h            semantic analyzer interface
│   │   └── semantic.c            declarations, scopes, types, printf/scanf formats
│   ├── codegen/
│   │   ├── tac.h                 TAC generator interface
│   │   └── tac.c                 three-address code generation
│   └── interpreter/
│       ├── interpreter.h         interpreter interface (--run)
│       └── interpreter.c         runs the checked program: input, output, runtime errors
├── web/
│   ├── server.py                 web server: runs mcc for the page, returns JSON
│   └── public/
│       ├── index.html            the page: editor, Input box, terminal, result tabs
│       ├── style.css             the page's look
│       └── app.js                editor colouring, sending code + input, showing results
├── examples/                     sample programs (shown in the web page's example menu)
│   ├── mini/                     MiniLang programs (*.mc)
│   ├── c/                        C programs (*.c)
│   ├── cpp/                      C++ programs (*.cpp)
│   └── java/                     Java programs (*.java)
│                                 NAME.input next to an example = its sample input
├── tests/
│   ├── valid/                    programs that must compile (+ .expected output, .input)
│   └── invalid/                  programs that must be rejected (+ .expected output, .input)
├── docs/                         report, grammar, design decisions, demo, viva notes, roadmap
│   └── screenshots/              screenshots for the report
├── tools/
│   └── make_zip.py               packs the project into one zip file (make dist)
├── .github/workflows/build.yml   GitHub Actions: build + test + Docker build on every push
├── .devcontainer/                GitHub Codespaces setup
├── Dockerfile                    container used by Render: build, test, start the web server
├── .dockerignore                 files left out of the container
├── render.yaml                   Render service description (Deploy to Render)
├── Makefile                      make, make test, make web, make dist, make clean
├── build_windows.bat             Windows build without Make
└── run_tests.py                  test runner
```

For more detail, see [docs/REPORT.md](docs/REPORT.md), [docs/GRAMMAR.md](docs/GRAMMAR.md), [docs/DECISIONS.md](docs/DECISIONS.md), [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md), [docs/DEMO.md](docs/DEMO.md), and [docs/VIVA_PREP.md](docs/VIVA_PREP.md).

## Limitations

- C, C++, and Java modes implement the constructs required by the project manual plus input and output; they do not support functions of your own, arrays, `for` loops, or strings as variables.
- `printf` and `scanf` support the `%d`, `%i`, `%f` and `%%` conversions. `scanf` cannot read into a `bool`.
- Input is given before the program runs (the **Input** box, or `< file` on the command line); the web terminal is not interactive while the program runs.
- Type checking follows the manual's stricter rules, so some expressions accepted by real C or C++ are rejected here.
- Some language-specific words are reserved in every mode because the compiler uses one lexer for all four.
- `--run` interprets the checked AST rather than generating machine code. It reports division by zero, missing or wrong input, and stops programs that exceed the interpreter's step or output limits.

## AI use

Claude was used during development, as permitted by section 10 of the project manual. The team is responsible for understanding and explaining the project.
