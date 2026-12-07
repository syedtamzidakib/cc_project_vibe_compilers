# Vibe Compilers — C · C++ · Java · MiniLang (Flex + Bison)

Compiler Construction Lab Project — Metropolitan University, Bangladesh, Dept. of CSE.

A compiler **front-end with intermediate code generation**. It accepts four languages through **one lexer and one parser**:

| Language | What it is |
|---|---|
| **MiniLang** | the language defined in the project manual (§5), with `print x;` |
| **C** | the manual's language with C's output: `printf("%d\n", x);` |
| **C++** | the manual's language with C++'s output: `cout << x << endl;` |
| **Java** | the manual's language with Java's output `System.out.println(x);` and Java's type names `double`, `boolean` |

All four support exactly what manual §5 asks for: `int`, `float` (`double` in Java), `bool` (`boolean` in Java), declarations, assignment, arithmetic / relational / logical expressions, `if`, `if-else`, `while`, printing, and nested blocks with their own scope. All four are written like the manual's sample program (§5.5): declarations and statements from top to bottom, with **no** `#include` lines, `main()` function or `class`.

If you compile code as the **wrong language** (for example C code as C++), the compiler reports a *Language error* for each construct that does not belong to the selected language, and says which language the code looks like.

It comes with a **web version** called *Vibe Compilers*: an editor in the browser that shows every phase (tokens, AST, symbol table, TAC, errors), plus a **terminal** that shows the program's output when you press **Run**. The command-line program is called `mcc`.

```
source → Lexer (Flex) → tokens → Parser (Bison) → AST → Language check → Semantic Analyzer
         (symbol table + type checking) → checked AST → TAC Generator → Three Address Code
```

## Team

| Member | Student ID | Main responsibility |
|---|---|---|
| `Syed Tamzid Akib` | `(232-115-148)` | Lexer + Parser |
| `Abdur Rahim Armaan` | `(232-115-157)` | AST + Symbol Table + Language checker |
| `Anjum Tabassum Anta` | `(232-115-102)` | Semantic Analysis + TAC + Web version |

(Every member must be able to explain every part — see `docs/VIVA_PREP.md`.)

## Features

- **Lexer** (one file for all languages): keywords of all four languages, identifiers, int/float/string literals, all operators (including `<<` for `cout`), `//` and `/* */` comments. Reports invalid characters (for example `#`), invalid identifiers (`2abc`), and unclosed comments and strings, with line numbers.
- **Parser** (one grammar for all languages): unambiguous (0 conflicts), precedence/associativity, dangling-else, syntax errors with line numbers and `error`-token recovery.
- **Language checker**: every language-specific construct (`print`, `printf`, `cout`, `System.out.println`, `float`/`bool`, `double`/`boolean`) is checked against the selected language. The hint at the end reads like "This code looks like C, but the selected language is C++."
- **AST**: built during parsing, printed as an indented tree (Graphviz output with `--dot`).
- **Symbol table**: name, type, scope, nesting level, line declared; nested scopes and shadowing.
- **Semantic analyzer**: undeclared variables, redeclarations, scope violations, type mismatches, invalid assignments, invalid expressions, non-boolean conditions, plus a check that `printf` formats match their values (C).
- **TAC generator**: temporaries, precedence, int→float conversions, `if` / `if-else` / `while` with labels and jumps, `print`.
- **Run**: `mcc --run` runs the checked program and prints its output in the selected language's style. For example, C++ prints a bool as `1`, Java prints `true` and `25.0`, and C `printf("%f")` prints `2.500000`. Division by zero, endless loops (more than 5,000,000 steps) and more than 100,000 characters of output stop the program with a runtime error.
- **Web version**: a **terminal** under the editor showing the program's output, an editor with syntax colouring, a language switcher, examples, error lines marked in the editor (click a problem to jump to it), a pipeline view showing which phase failed, and tabs for tokens, AST tree, symbol table and TAC.

**Bonus (manual §14):** GUI (the web version), unary minus, Graphviz AST, improved error messages. **Extra:** running programs (`--run`).

## Requirements

| Tool | Windows (tested) | Linux (Ubuntu) |
|---|---|---|
| Flex | `win_flex` 2.6.4 (WinFlexBison) | `flex` |
| Bison | `win_bison` 3.8.2 — **Bison 3.6 or newer is required** | `bison` |
| C compiler | `gcc` (MinGW-w64) | `gcc` |
| Make | GNU Make (optional on Windows) | `make` |
| Python 3 | for the tests and the web version (standard library only) | `python3` |

Ubuntu install: `sudo apt install flex bison gcc make python3`

## Build

```
make
```
Creates `mcc.exe` (Windows) or `mcc` (Linux). Generated files go to `build/`.
Windows without `make` (PowerShell, in the project folder): `.\build_windows.bat`
Clean: `make clean`

## Run — web version with XAMPP

1. Extract `vibe-compilers.zip` into `C:\xampp\htdocs\` (you get `C:\xampp\htdocs\vibe-compilers\`).
2. Start **Apache** in the XAMPP Control Panel.
3. Open **http://localhost/vibe-compilers/**.

The zip already contains the built compiler `mcc.exe`, so Flex/Bison/GCC are not needed just to host it. Details and troubleshooting: `docs/XAMPP.md`. To make a new zip after changes: `make` then `make dist` → `dist/vibe-compilers.zip`.

## Run — web version with Python (no XAMPP)

```
make web               # or:  python web/server.py
```
Then open **http://127.0.0.1:8000** in a browser. Choose a language, load an example or type code, and press **▶ Run** (or Ctrl+Enter). The compiler runs every phase; if there are no errors, the program runs and its output appears in the **terminal** under the editor. The server only listens on your own computer. Stop it with Ctrl+C.

## Run — command line

```
mcc examples/c/sample.c                       # language from the extension (.c .cpp .java, else MiniLang)
mcc --run examples/cpp/sample.cpp             # compile, then run and show the program's output
mcc --lang cpp examples/c/sample.c            # force a language (mini, c, cpp, java)
mcc --tokens examples/mini/sample.mc          # also print the token stream
mcc --dot ast.dot examples/java/Sample.java   # also write the AST for Graphviz
mcc -o out.tac examples/cpp/sample.cpp        # also save the TAC to a file
```
On Windows use `.\mcc.exe` with `\` in paths; on Linux use `./mcc`.

The output shows each phase in order. A phase only runs if the earlier phases had no errors.
Exit code: `0` success, `1` errors in the program, `2` bad usage / file not found, `3` compiled but a runtime error happened (with `--run`).

### Example: the same program in four languages

| MiniLang | C | C++ | Java |
|---|---|---|---|
| `print y;` | `printf("%d\n", y);` | `cout << y << endl;` | `System.out.println(y);` |
| `bool flag;` | `bool flag;` | `bool flag;` | `boolean flag;` |
| `float f;` | `float f;` | `float f;` | `double f;` |

Everything else — declarations, assignments, expressions, `if`, `if-else`, `while`, `{ }` blocks — is written the same way in all four. The full versions are in `examples/mini/sample.mc`, `examples/c/sample.c`, `examples/cpp/sample.cpp`, `examples/java/Sample.java`.

### Example: C code compiled as C++

```
mcc --lang cpp examples/c/sample.c
Line 16: Language error: printf() is not part of C++ (it belongs to C). In C++, print with: cout << x << endl;
Line 18: Language error: printf() is not part of C++ (it belongs to C). In C++, print with: cout << x << endl;
Compilation failed: 0 lexical error(s), 0 syntax error(s), 2 language error(s).
Hint: this code looks like C, but the selected language is C++.
```

## Tests

```
make test          # or: python run_tests.py
```
Runs every program in `tests/valid/` (must compile) and `tests/invalid/` (must be rejected) and compares the output with the hand-checked `.expected` file next to it. The language comes from the file extension, or from a first line `// test-lang: cpp` (used by the wrong-language tests). A first line containing `test-run` also runs the program, so its output is checked too.

| Category | Tests |
|---|---|
| Valid MiniLang programs | 6 (incl. the manual's sample and TAC example) |
| Valid C / C++ / Java programs | 2 + 2 + 2 |
| Run tests (program output checked) | 4 (MiniLang, C, C++, Java) |
| Lexical errors | 3 |
| Syntax errors | 3 |
| Semantic errors | 6 — one per rule in manual §4.5 |
| Wrong-language programs | 7 (C as C++/Java, C++ as C/Java, Java as C/C++, MiniLang as C) |
| Language-specific errors | 4 (printf formats, Java types in C++, C types in Java, Java boolean conditions) |
| `#include` / `main()` are not part of the language | 1 |
| Runtime errors | 3 (division by zero, endless loop, too much output) |

Current result: **43 / 43 passed**.

## Project structure

```
├── src/
│   ├── main.c                 driver: --lang, --run, runs the phases in order
│   ├── common/                Language + DataType enums, error reporting
│   ├── lexer/lexer.l          ONE Flex specification for all languages
│   ├── parser/parser.y        ONE Bison grammar for all languages (+ AST building, recovery)
│   ├── language/              language checker: which construct belongs to which language
│   ├── ast/                   AST node definition, constructors, printing, Graphviz
│   ├── symbol_table/          symbol table with nested scopes
│   ├── semantic/              semantic analyzer (scope + type checking)
│   ├── codegen/               Three Address Code generator
│   └── interpreter/           runs the checked program (--run, web terminal)
├── index.html                 XAMPP entry page (opens web/public/)
├── web/
│   ├── server.py              Python web server: runs mcc --run, returns JSON
│   └── public/                index.html, style.css, app.js (the page)
│       └── api/               compile.php, examples.php (the same job, for XAMPP)
├── tools/make_zip.py          packs the project into dist/vibe-compilers.zip (make dist)
├── tests/valid, tests/invalid test programs + .expected outputs
├── examples/mini, c, cpp, java example programs (also shown in the web version)
├── docs/                      report, grammar, design decisions, demo script, viva prep
├── Makefile                   make / make test / make web / make clean
├── build_windows.bat          Windows build without make
└── run_tests.py               test runner
```

## Documentation

- `docs/REPORT.md` — project report (manual §12 structure)
- `docs/GRAMMAR.md` — formal CFG and token definitions
- `docs/DECISIONS.md` — every design decision and assumption
- `docs/REQUIREMENTS.md` — requirements from the manual, with status
- `docs/DEMO.md` — demonstration script
- `docs/VIVA_PREP.md` — viva questions and answers
- `docs/XAMPP.md` — hosting with XAMPP, step by step

## Limitations

- C, C++ and Java support only the manual's §5 features: no `#include`, no `main()` or `class`, no functions, arrays, `for` loops or input, and `printf` takes at most one value.
- Type checking follows the manual's strict rules in **all** languages. Real C/C++ would also allow `if (x)` with an int `x`, or `int i = 2.5;`; our compiler reports these as errors.
- Words like `print`, `printf`, `cout`, `endl`, `System`, `out`, `println` are reserved in every language mode, because one lexer serves all languages.
- Programs cannot read input; the terminal only shows output.
- Running uses an interpreter for the checked AST, not real machine code (the manual excludes code generation). Division by zero is a runtime error for float values too (real C/C++/Java would give infinity).

## AI usage

AI tools (Claude) were used while building this project, as permitted by §10 of the manual. Every team member is responsible for understanding and being able to explain every part of the code.
