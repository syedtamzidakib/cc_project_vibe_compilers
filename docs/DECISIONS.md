# Design Decisions and Assumptions

Every choice the manual left open, what we chose, and why. Tags: **[ASSUMPTION]** = the manual is silent or unclear; **[DESIGN]** = our implementation choice; **[BONUS]** = Section 14 extra.

## Language

| # | Decision | Why |
|---|---|---|
| 1 | **[ASSUMPTION]** Declarations may have an initial value: `int x = 5;` | §5.2 only shows `int x;`, but §4.5 uses `bool b = 5 + 3.2;` as its type-mismatch example. |
| 2 | **[ASSUMPTION]** `print` takes any expression: `print a + 1;` | §4.6 shows `print a`; allowing an expression costs nothing extra. |
| 3 | **[DESIGN]** The body of `if` / `else` / `while` can be a block `{...}` **or** a single statement. Declarations are not allowed as a bare body (`if (c) int y;` is a syntax error, as in C). | The instructor may type on-the-spot tests without braces. A bare declaration as a body would have no sensible scope. |
| 4 | **[DESIGN]** Dangling else: `else` belongs to the nearest `if`. Solved with `%nonassoc LOWER_THAN_ELSE` / `%nonassoc ELSE`. | Standard C behaviour; grammar stays unambiguous (`%expect 0`). |
| 5 | **[BONUS]** Unary minus `-x` is supported. | §5.3 does not list it, but "Unary operators" is a §14 bonus item, and negative numbers are needed for a "signed integer" type. |
| 6 | **[DESIGN]** Comments: both `// ...` and `/* ... */`. An unclosed `/*` is a lexical error. | §4.1 allows "single-line and/or block". |
| 7 | **[DESIGN]** A float literal needs digits on both sides of the dot (`3.14`, not `3.` or `.5`). | Matches the manual's example; keeps the regex simple. |
| 8 | **[DESIGN]** `2abc` (digit followed by letters) is reported as one lexical error "invalid identifier". | Otherwise Flex would split it into `2` and `abc`, giving a confusing syntax error. |

## Type rules (the manual gives examples, not a full table)

| Operator | Allowed operands | Result |
|---|---|---|
| `+ - * /` | int, float (mixed allowed) | int if both int, otherwise float |
| `%` | int, int only | int |
| `< > <= >=` | int, float | bool |
| `== !=` | two numbers, **or** two bools | bool |
| `&& \|\| !` | bool only | bool |
| unary `-` | int or float | same as operand |

| Rule | Decision |
|---|---|
| Assignment / initialisation | Types must be equal. **Exception:** an int value may be stored in a float variable (widening, `float f = 2;`). float → int is an error (would lose the fraction). |
| `if` / `while` condition | must be bool; `if (x)` with int `x` is an error. |
| int / int | integer division (`7 / 2` is `3`), as in C. |

## Errors

| # | Decision | Why |
|---|---|---|
| 9 | **[ASSUMPTION]** Within a phase, keep going and report **all** errors; do **not** start the next phase if the previous one had errors. | Manual asks for error recovery but says nothing about later phases. Running semantic analysis on a broken tree would produce confusing follow-up errors. |
| 10 | **[DESIGN]** Format: `Line N: <Phase> error: <description>`. All output goes to standard output. | One format for all phases; one stream keeps messages in order (easy to capture for tests). |
| 11 | **[DESIGN]** After an invalid character the lexer skips it and continues. This can cause one follow-up syntax error on the same line. | Simplest form of lexical recovery. Documented as a limitation. |
| 12 | **[DESIGN]** Syntax error recovery: `statement : error ';'` plus `if ( error ) stmt` and `while ( error ) stmt`. | Basic `error`-token recovery as required by §4.2; the condition rules resume right after the `)` so the body is still checked. |
| 13 | **[DESIGN]** A missing `;` is detected at the first token of the next line (that is when the parser sees the problem), so the message adds "check the end of line N". | Explains the line number to the user. |
| 14 | **[DESIGN]** Undeclared vs scope violation: if a name is not visible but **was** declared in a block that has already closed, it is a *scope violation*; otherwise *undeclared*. | §4.5 lists them as separate errors. The symbol table keeps closed-scope entries (inactive) to tell them apart. |
| 15 | **[DESIGN]** Redeclaration = same name twice in the **same** scope. The same name in an inner block is allowed (shadowing). | §4.5 says "twice in the same scope". |
| 16 | **[DESIGN]** In `int x = x + 1;` the initial value is checked **before** the new `x` exists, so it refers to an outer `x` (or is undeclared). | Avoids using a variable before it has a value. |

## Symbol table

| # | Decision | Why |
|---|---|---|
| 17 | **[DESIGN]** One array of symbols in declaration order, each with name, type, scope id, nesting level, line, active flag, TAC name. A small stack holds the ids of the open scopes. | Easiest structure to explain; programs are small (max 1000 symbols, 100 nesting levels). |
| 18 | **[DESIGN]** Leaving a block marks its symbols inactive instead of deleting them. | Lets us print the full table and detect scope violations. |
| 19 | **[DESIGN]** Every `{ }` block is a scope, including the bodies of `if`/`while`. Scope ids count blocks in the order they open (global = 0). | §4.4: "A variable declared inside an if or while block must not be visible outside that block". |

## TAC

| # | Decision | Why |
|---|---|---|
| 20 | **[DESIGN]** Instruction forms: `x = y`, `t = y op z`, `t = op y` (`!`, `uminus`), `t = (float) y`, `ifFalse t goto L`, `goto L`, `L:`, `print y`. Temporaries `t1, t2, ...`; labels `L1, L2, ...`. | Matches the manual's example style. |
| 21 | **[DESIGN]** `if` uses `ifFalse cond goto Lelse/Lend`; `while` puts a label before the condition and jumps back to it. | Standard textbook translation. |
| 22 | **[DESIGN]** `&&` and `||` are translated as ordinary binary operators (both sides are always computed — no short-circuit jumps). | Our expressions have no side effects, so the result is the same, and the TAC is much simpler. |
| 23 | **[DESIGN]** When int and float are mixed, an explicit `tN = (float) x` conversion is emitted. | Shows that the generator uses the types found by the semantic analyzer. |
| 24 | **[DESIGN]** `int x;` produces no instruction; `int x = 5;` produces `x = 5`. | The manual's TAC example omits declarations. |
| 25 | **[DESIGN]** Variables that would clash in the TAC are renamed with `#`: an inner `x` that shadows an outer `x` becomes `x#2`; a variable named like a temporary (`t1`) becomes `t1#1`. | `#` cannot appear in identifiers, so names never clash. |

## Tooling

| # | Decision | Why |
|---|---|---|
| 26 | **[DESIGN]** Generated files go into `build/` (ignored by Git). | Manual §8 tip. Keeps `src/` for hand-written code. |
| 27 | **[DESIGN]** TAC generator lives in `src/codegen/` (not in the manual's suggested list). | The suggested layout has no folder for this phase. |
| 28 | **[DESIGN]** Makefile picks `win_flex`/`win_bison` on Windows and `flex`/`bison` elsewhere. `build_windows.bat` builds without `make`. | Team works on Windows; manual recommends Linux. |
| 29 | **[DESIGN]** The Windows script is called `build_windows.bat`, not `build.bat`. | On the development PC a `build.bat` from MASM32 is on the PATH and was run instead of ours. |
| 30 | **[BONUS]** `--dot FILE` writes the AST in Graphviz format. | §14 "AST visualization with Graphviz". |
| 31 | **[DESIGN]** Tests are run by `run_tests.py` (Python 3), `make test`. | One script that works on Windows and Linux. |

## Multi-language support (added on the team's request)

The team asked for a web compiler that accepts C, C++ and Java, each with its own syntax but all going through **one lexer and one parser**, and that reports an error when code is compiled as the wrong language. Later the team asked to keep only what manual §5 lists: headers (`#include`, `using namespace`, `std::`) and the `main()` / `class` wrappers were removed, so all four languages are written like the manual's sample program. Manual §3 says groups must implement the fixed §5 language and must not substitute another one. So the §5 language is kept as the **MiniLang** mode and the C/C++/Java modes are **added** on top, not swapped in. The team should confirm with the instructor that the extra modes are acceptable (§14 lists language extensions and a GUI as bonus areas).

| # | Decision | Why |
|---|---|---|
| 32 | **[DESIGN]** One lexer recognises the keywords and symbols of **all** languages; one grammar accepts the **union** of all languages' constructs. A separate **language checker** (`src/language/`) is called from the grammar actions and decides whether a construct belongs to the selected language. | Requirement "one unified lexer/parser". Accepting the union means wrong-language code still parses, so the user gets "printf() is not part of C++" instead of a confusing syntax error. |
| 33 | **[DESIGN]** Each language is one bit (MiniLang 1, C 2, C++ 4, Java 8). Each feature has a mask of the languages that allow it. Allowed? = `mask & bit(selected)`. The hint ANDs the masks of all features used, which leaves the set of languages that could have written the program. | One small table drives every language rule and the "looks like" hint. |
| 34 | **[DESIGN]** Language errors are a separate phase ("Language error"), checked in the same pass as parsing. Semantic analysis does not run if there are any. | The tree of a wrong-language program should not be type-checked. |
| 35 | **[DESIGN]** Program shape: in **every** language the program is written like the manual's sample (§5.5) — declarations and statements from top to bottom. There is no `#include`, `using namespace`, `main()`, `class` or `return`. | The team asked to implement only what manual §5 lists and to remove these extras. |
| 36 | **[DESIGN]** Output: MiniLang `print e;` · C `printf("fmt");` / `printf("fmt", e);` (at most one value) · C++ `cout << item << ... ;` with strings, expressions and `endl` · Java `System.out.println(...)` / `System.out.print(...)` with one value or string. | Each language's common printing style, kept small. |
| 37 | **[DESIGN]** Types: C/C++ `int float bool`; Java `int double boolean`. Java's `float` is rejected (Java needs `2.5f` literals, which we don't support). Internally `double` = float type and `boolean` = bool type; messages and the symbol table show the Java names. | Keeps one type system. `bool`/`true`/`false` are keywords in C23, so C needs no `<stdbool.h>`. |
| 38 | **[DESIGN]** `#include` lines are not part of any language: `#` is an invalid character (lexical error), like any other character outside the language. | Removed on the team's request (was: headers recognised per language). |
| 39 | **[DESIGN]** C-specific semantic check: the `printf` format must match its value (`%d` int/bool, `%f` float, number of conversions = number of values). | A language-specific rule that real C compilers warn about; a few lines. |
| 40 | **[ASSUMPTION]** The manual's strict type rules apply in **every** language (e.g. `if (x)` with int `x`, and `int i = 2.5;`, are errors in C/C++ too). | Manual §4.5 requires type-mismatch detection; using one rule set keeps the semantic analyzer shared. Documented as a limitation. |
| 41 | **[DESIGN]** Words such as `print printf cout endl System out println double boolean` are reserved in all modes. | Consequence of one lexer for all languages; programs cannot use them as variable names. |
| 42 | **[DESIGN]** (Removed) There is no "outside main()" check any more, because no language has a `main()`. | See 35. |
| 43 | **[DESIGN]** TAC is the same for every language: `print x` / `print "text"` / `print "\n"` for output; C keeps its format: `print "%d\n", x`. In Java, conversions are written `(double)`. | The front-ends differ but share one intermediate representation, which is the point of an IR. |
| 44 | **[DESIGN]** (Removed) No preprocessor rule in the lexer. | See 38. |

## Web version

| # | Decision | Why |
|---|---|---|
| 45 | **[DESIGN]** `web/server.py` uses only Python's standard library (`http.server`). It saves the code to a temporary file, runs `mcc --lang L --tokens`, turns the text output into JSON and deletes the file. | The C compiler stays the single place where compiling happens; nothing to install. |
| 46 | **[DESIGN]** The server listens on 127.0.0.1 only, limits programs to 100,000 characters and stops the compiler after 10 seconds. Static files are served only from `web/public/` (never `.php` source). | Safe to run on a student PC. |
| 47 | **[DESIGN]** The page is plain HTML/CSS/JavaScript with no libraries or CDN. Syntax colouring uses a transparent `<textarea>` over a coloured `<pre>`. | Works offline; simple to explain. The colouring is display only — the real lexer is `lexer.l`. |
| 48 | **[DESIGN]** Switching the language does **not** change the code in the editor. | So you can demonstrate wrong-language errors (load the C example, switch to C++, compile). |

## Running programs and the terminal (added on the team's request)

| # | Decision | Why |
|---|---|---|
| 49 | **[DESIGN]** `mcc --run` runs the program with an **interpreter that walks the checked AST** (`src/interpreter/`). It does not generate machine code. | The manual excludes machine-code generation (§6); an AST interpreter is the simplest correct way to show output, and reuses the annotations (types, unique names). |
| 50 | **[DESIGN]** The interpreter short-circuits `&&` / `\|\|` (the TAC still evaluates both sides). | Real C/C++/Java programs rely on it (`x != 0 && 10 / x > 1`). |
| 51 | **[DESIGN]** Output formats follow each language: C `%d`/`%f` (6 decimals); C++ `cout` like `%g`, bool as 1/0; Java shortest double with `.0`, `true`/`false`; MiniLang one value per line, `true`/`false`. | So the terminal shows what the real language would print. |
| 52 | **[DESIGN]** Runtime errors: division or `%` by zero (also for floats) and more than 5,000,000 steps. Exit code 3. Variables declared without a value start at 0 / 0.0 / false. | Keeps the web server safe from endless loops and gives clear messages. |
| 53 | **[DESIGN]** Program output is wrapped in `PROGRAM OUTPUT` / `END OF OUTPUT` markers; the server removes it before searching for compiler errors and uses the **last** end marker. | A program could print text that looks like an error or a marker. |
| 54 | **[DESIGN]** The web button is **Run** (compile + run); the terminal shows the command, the output, and "[Process finished normally]", a runtime error, or "Build failed". | Behaves like an online compiler. |
| 55 | **[DESIGN]** Font ligatures are turned off in the editor and output. | Some code fonts draw `>=` as `≥` and `<<` as `≪`, which confused readers. |
| 56 | **[DESIGN]** The product is named **Vibe Compilers** (page title, README, report). The executable stays `mcc` so all commands and tests keep working. | Team's request. |

## Input, full printf, optional program structure, Render (December 2026, team's request)

These replace decisions 35, 36, 38, 39, 42, 43, 44 (statements-only programs, `printf` with at most one value, no `#include`) and 45–48 where they mention XAMPP.

| # | Decision | Why |
|---|---|---|
| 57 | **[DESIGN]** Program structure is **optional**: a program may be written like the manual's sample (statements only), or with `#include <...>` + `int main()` (C), `#include <iostream>` + `using namespace std;` + `int main()` (C++), `import java.util.Scanner;` + `class X { public static void main(String[] args) { ... } }` (Java). | The team wanted normal-looking C/C++/Java to work, without breaking the manual-style programs and tests. |
| 58 | **[DESIGN]** With a `main()` / class, every statement must be inside it (one language error for the first one outside). C/C++ may still declare global variables outside `main()`; Java may not declare anything outside the class. `main()` must return `int` in C/C++. | Matches real C, C++ and Java. |
| 59 | **[DESIGN]** Headers belong to one language: `<stdio.h> <stdbool.h> <stdlib.h>` are C, `<iostream> <bits/stdc++.h>` are C++; any other header is an error. Headers are never *required*. | Wrong-language detection still works; statements-only programs need no header. |
| 60 | **[DESIGN]** Input: MiniLang `read a, b;` · C `scanf("%d %f", &a, &b);` · C++ `cin >> a >> b;` (also `std::cin`) · Java `Scanner sc = new Scanner(System.in);` then `sc.nextInt()`, `sc.nextDouble()`, `sc.nextBoolean()` as expressions. | Each language's usual input style. Java's input is an expression, so `int n = sc.nextInt();` works like real Java. |
| 61 | **[DESIGN]** A new type `TYPE_SCANNER` (shown as `Scanner`) is used only for Java's Scanner variables. `x.nextInt()` on a non-Scanner, printing a Scanner, or reading into a Scanner are semantic errors. | Keeps the type checker in charge of Scanner mistakes. |
| 62 | **[DESIGN]** `printf` takes any number of values. `printf` and `scanf` formats are checked in order: `%d`/`%i` need int (printf also accepts bool), `%f` needs float, the number of conversions must equal the number of values, `scanf` cannot read a bool, and `scanf` needs `&` before each variable (a syntax error otherwise). | Real C behaviour that a compiler can check statically. |
| 63 | **[DESIGN]** TAC: `printf`/`scanf` are function calls: `param "fmt"`, `param x` (or `param &x` for scanf), `call printf, n`. `read x` for MiniLang/C++ input, `read tN` for Java's `sc.nextInt()`. `main:` label and `return x` for programs with a main. | The dragon book's standard TAC for calls; one instruction per argument. |
| 64 | **[DESIGN]** The interpreter reads input as words separated by spaces or new lines. Missing input, or a word that is not a valid int / float / bool, is a runtime error (exit code 3). C++ reads a bool as 0/1; Java and MiniLang as true/false. `return` ends the program normally. | Simple, like an online judge's input box, with clear messages. |
| 65 | **[DESIGN]** The web page has an **Input** box; its text is sent with the code and given to the program as standard input. Input is not interactive while the program runs. Examples that read input come with a `NAME.input` file that fills the box. | An interactive terminal would need a live connection to a running process; an input box is how most online compilers work and is simple and safe. |
| 66 | **[DESIGN]** XAMPP/PHP hosting was removed. The site is deployed on **Render** from a `Dockerfile` (Python image + Flex, Bison, GCC; build, run all tests, start `web/server.py`) and `render.yaml`. The server reads `HOST`/`PORT` from the environment (0.0.0.0 and Render's port in the container, 127.0.0.1:8000 on a PC). | The team chose Render over XAMPP. Running the tests inside the Docker build means a broken compiler is never deployed. |
| 67 | **[DESIGN]** GitHub Actions builds and tests on Linux and builds the Docker image after every push. | The team develops on Windows; Render runs Linux. CI catches Linux-only problems before they reach the website. |
| 68 | **[DESIGN]** The server always passes the input (even empty) to the program, limits it to 20,000 characters, and runs the container as a non-root user. | A program must never wait for input that will not come; safer public hosting. |
