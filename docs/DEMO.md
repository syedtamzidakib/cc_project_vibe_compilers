# Demonstration Script

About 8–10 minutes. Commands are for **PowerShell in the project folder** (`D:\CC project`). On Linux, use `./mcc` and `/` instead of `.\mcc.exe` and `\`.

**Before the demo:** run `make clean`, then `make`, then `make test` once to be sure everything works (expect `43 / 43 tests passed`). Increase the terminal font size.

**Fallback:** if something fails live, the saved outputs are in `tests/valid/*.expected` and `tests/invalid/*.expected`, and the screenshots are in `docs/screenshots/`.

---

## 1. Build from scratch (≈1 min)
```
make clean
make
```
Point out: Bison runs first (creates the parser and the token header), then Flex (needs the token numbers), then GCC compiles everything. **No warnings, 0 grammar conflicts.**

## 2. A valid program, phase by phase (≈3 min)
```
.\mcc.exe --tokens examples\mini\sample.mc
```
Scroll through and explain each section:
1. **Token stream** — line, token type, text (lexer).
2. **No lexical, syntax or language errors** (parser and language checker accepted it).
3. **AST** — show the `While` node with `Condition` and `Body`; parentheses/semicolons are gone.
4. **Semantic analysis** — no errors.
5. **Symbol table** — name, type, scope, level, line.
6. **TAC** — show `L1:` / `ifFalse t1 goto L2` / `goto L1` for the while loop, and the if-else labels.

Precedence demo (manual's own example):
```
.\mcc.exe tests\valid\02_manual_tac_example.mc
```
`b * 2` is computed first (`t1`), then `a + t1`.

## 3. Nested scopes (≈1 min)
```
.\mcc.exe examples\mini\scopes.mc
```
Symbol table shows two `x` in different scopes; TAC uses `x` and `x#2`.

## 4. Error handling (≈3 min)
Lexical:
```
.\mcc.exe tests\invalid\lexical_01_invalid_characters.mc
```
Syntax (recovery — several errors in one run, and the missing-`;` hint):
```
.\mcc.exe tests\invalid\syntax_01_missing_semicolon.mc
.\mcc.exe tests\invalid\syntax_02_bad_condition.mc
```
Semantic (all rule types in one program):
```
.\mcc.exe examples\mini\errors.mc
```
Point out: line numbers, clear descriptions, and **no TAC** is produced when there are errors.

## 5. Test suite (≈30 s)
```
make test
```
43 tests: 12 valid (6 MiniLang + 2 each C, C++, Java), 4 run tests (program output checked), 3 lexical, 3 syntax, 6 semantic (one per rule of manual §4.5), 7 wrong-language, 4 language-specific, 1 for `#include`/`main()`, 3 runtime errors.

## 6. Bonus: Graphviz AST (optional)
```
.\mcc.exe --dot ast.dot examples\mini\factorial.mc
dot -Tpng ast.dot -o ast.png
```
(Only if Graphviz is installed; otherwise show the `.dot` text.)

## 6b. Web version and multiple languages (≈3 min)
With XAMPP: start Apache and open http://localhost/vibe-compilers/ (see `docs/XAMPP.md`).
Without XAMPP:
```
make web
```
and open http://127.0.0.1:8000 in the browser.
1. The C sample loads and compiles. Point at the **pipeline** (all green), then the **AST**, **Symbol table** and **TAC** tabs.
2. Click **C++** in the language switcher (the code stays) and press **Run**: 2 *Language errors*, the lines are marked red, the pipeline stops at *Language check*, and the hint says **"This code looks like C, but the selected language is C++."**
3. Load the C++ and Java samples: the same program in each language gives the same TAC structure. One back half, several front-ends.
4. Load `errors.mc` (MiniLang): semantic errors, pipeline stops at *Semantic*. Click a problem to jump to its line.
5. Type a mistake live (e.g. delete a `;`) and press Ctrl+Enter.

Command-line equivalent:
```
.\mcc.exe --lang cpp examples\c\sample.c
```

## 7. On-the-spot input from the instructor
Have an empty file ready and type the program the instructor gives:
```
notepad test.mc
.\mcc.exe test.mc
```
Things the instructor may try, and what our compiler does:
| Input | Result |
|---|---|
| `if (x > 0) print x;` (no braces) | accepted |
| `if (a) if (b) x = 1; else x = 2;` | else attaches to inner if |
| `int x = 5.5;` | type mismatch |
| `float f = 5;` | accepted (int widened, TAC shows `(float) 5`) |
| `bool b = 1;` | type mismatch |
| `x = 3 + true;` | invalid expression |
| `if (5) {...}` | condition must be bool |
| `int 9x;` | lexical error: invalid identifier |
| `x = 5` (no `;`) | syntax error with hint about the previous line |
| `int t1;` | accepted; TAC renames it `t1#1` so it does not clash with temporaries |
| `-x`, `!flag` | accepted (unary operators) |
| `x++`, `for`, functions, arrays | **not supported** (not in the manual's language; §14 bonus only) |
| C code with `printf("%d", 2.5)` | semantic error: `%d` expects int |
| `#include <stdio.h>` or `int main() { ... }` | rejected: not part of the language (write statements directly, like the manual's sample) |
| Java with `float f = 1.5;` | language error: use `double` in Java |
| Any program in the wrong language mode | language errors + "looks like X" hint |
