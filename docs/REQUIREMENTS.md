# Requirements (extracted from the Lab Project Manual)

Source: *Compiler Construction Lab: Project Manual*, Metropolitan University, Bangladesh, CSE Dept. (16 pages).

Tags: **[REQUIRED]** stated in the manual (page / section given) · **[INFERRED]** our reading of something the manual leaves open · **[OPTIONAL]** bonus (manual Section 14).

## 1. Project facts

| Item | Value | Ref |
|---|---|---|
| Title | Design and Implement a Mini Programming Language Compiler using Flex and Bison | p.1 |
| Weight | 40% of the lab course; replaces the lab final | p.1 |
| Deadline | 31 July, no extensions; commits after the deadline count as late | p.1, §16 |
| Evaluation | Implementation, Documentation, Demonstration, Presentation, Individual viva | §1 |
| Language | Fixed by the instructor (§5). No own language, no arbitrary grammar extensions | §3 |
| Source file extension | `.txt` / `.mc` | §2 diagram |

## 2. Pipeline [REQUIRED] (§2 diagram, §4)

Source code → **Lexical Analyzer (Flex)** → token stream → **Syntax Analyzer (Bison)** → AST → **Semantic Analyzer (symbol table + type checking)** → annotated/validated AST → **Intermediate Code Generator** → **Three Address Code** output.

## 3. Modules

### 3.1 Lexical analyzer — Flex (§4.1) — rubric 10%
- [REQUIRED] Keywords: `int float bool if else while print true false`
- [REQUIRED] Identifiers: start with letter or `_`, then letters/digits/`_` (§5.4)
- [REQUIRED] Integer literals (`42`), float literals (`3.14`), boolean literals (`true`, `false`)
- [REQUIRED] Operators: `+ - * / %`, `< > <= >= == !=`, `&& || !` (§5.3)
- [REQUIRED] Delimiters `{ } ( ) ;` — and `=` for assignment (§5.2)
- [REQUIRED] Comments discarded: single-line and/or block
- [REQUIRED] Whitespace discarded
- [REQUIRED] Invalid tokens reported as lexical errors **with line number**

### 3.2 Syntax analyzer — Bison (§4.2) — rubric 15%
- [REQUIRED] Complete, **unambiguous** CFG for the §5 language, implemented in Bison
- [REQUIRED] Syntax errors reported with line numbers
- [REQUIRED] At least basic error recovery using Bison's `error` token
- [REQUIRED] Formal CFG documented in the report (§5.5 reminder, §12)

### 3.3 AST (§4.3) — rubric 10%
- [REQUIRED] Built during parsing; parentheses/semicolons removed
- [REQUIRED] Nodes represent constructs (If, BinaryOp, Assign, ...)
- [REQUIRED] AST is the input to both the semantic analyzer and the code generator
- [REQUIRED] AST printable in readable form (indented text is enough)
- [OPTIONAL] Graphviz visualization

### 3.4 Symbol table (§4.4) — rubric 10%
- [REQUIRED] Entry fields: name, type (int/float/bool), scope, line declared
- [REQUIRED] Nested scopes: a variable declared in an `if`/`while` block is not visible outside it

### 3.5 Semantic analyzer (§4.5) — rubric 20%
Walks the AST. Must detect, with line number and clear message:
- [REQUIRED] Undeclared variable use
- [REQUIRED] Redeclaration in the same scope
- [REQUIRED] Scope violation (use outside the declaring block)
- [REQUIRED] Type mismatch (e.g. `bool b = 5 + 3.2;`)
- [REQUIRED] Invalid assignment (e.g. bool expression into an int variable)
- [REQUIRED] Invalid expressions (e.g. logical operators on numeric operands)

### 3.6 Intermediate code — TAC (§4.6) — rubric 15%
- [REQUIRED] At most three operands per instruction; temporaries `t1, t2, ...`
- [REQUIRED] Arithmetic respecting precedence; relational and logical expressions
- [REQUIRED] `if`, `if-else`, `while` with labels and conditional/unconditional jumps
- [REQUIRED] `print` statements
- [REQUIRED] TAC is the final output; no machine code, assembly, register allocation, linking, optimization (§6)

## 4. Language specification (§5 — authoritative)
- Types: `int`, `float`, `bool`
- Statements: declaration (`int x;`), assignment (`x = 5;`), arithmetic/relational/logical expressions, `if`, `if-else`, `while`, `print`, nested blocks `{ ... }` with proper scoping
- [INFERRED] Declaration with initializer (`bool b = 5 + 3.2;`) — the manual's own type-mismatch example in §4.5 uses this form, so it is supported.
- Sample program in §5.5 must compile (it is `tests/valid/01_manual_sample.mc`).

## 5. Tools and repository
- [REQUIRED] Flex, Bison, GCC, Makefile (`make` builds everything), Git, GitHub, Markdown (§7). Linux recommended; we also support Windows (`win_flex`/`win_bison`).
- [REQUIRED] Directory structure (suggested): `docs/ src/{lexer,parser,ast,semantic,symbol_table}/ tests/ examples/ Makefile README.md` (§8)
- [REQUIRED] Generated files kept out of version control via `.gitignore` (§8 tip)
- [REQUIRED] One shared GitHub repo; **every member commits**; regular commits through the project, not one big commit; meaningful messages. Commit history is inspected (§9)

## 6. AI usage (§10)
- AI tools are **permitted**. Every member must understand and be able to explain **every line**; any member may be asked about any part. Failing to explain → significant deduction.

## 7. Deliverables (§11)
- [REQUIRED] Complete buildable source · GitHub link · README (build/run, team list, feature summary) · Project report (§12 structure) · Presentation slides · Sample input programs (valid + invalid) · Sample output for each · Screenshots of builds/runs and error handling · Compilation instructions · Execution instructions
- [OPTIONAL] Video demonstration

## 8. Report chapters (§12)
Introduction · Objectives · Language Specification (with CFG) · Compiler Architecture · Lexer Design · Parser Design · AST · Semantic Analysis · Symbol Table · Intermediate Code · Challenges · Testing · Conclusion · References

## 9. Presentation (§13)
Overview, architecture diagram, walkthrough of each phase, live demo on ≥1 valid and ≥1 invalid program, lexical/syntax/semantic error demo, TAC demo, challenges, lessons learned. Instructor may give **on-the-spot inputs**.

## 10. Testing (§15)
- [REQUIRED] ≥1 non-trivial valid program compiling to TAC
- [REQUIRED] ≥1 lexical-error program
- [REQUIRED] ≥1 syntax-error program
- [REQUIRED] ≥1 program **per semantic rule** in §4.5 (6 rules)
- [REQUIRED] Each test paired with expected/actual output

## 11. Rubric (§18, indicative)
Lexer 10 · Parser 15 · AST 10 · Symbol table 10 · Semantic 20 · TAC 15 · Docs 10 · Presentation/demo 10 · Individual viva = pass/fail gate that can scale everything.

## 12. Ambiguities and risks
1. **Declaration with initializer** not listed in §5.2 but used in §4.5 → supported ([INFERRED]).
2. **Type rules** (int/float mixing, `%` on floats, `==` on bools) not specified → see `DECISIONS.md`.
3. **Stop vs continue after errors** not specified → we continue and report all errors within a phase, and stop before the next phase.
4. **Unary minus** is not in the §5.3 operator list; "Unary operators" is a §14 bonus → implemented as a bonus.
5. **Deadline year** not given ("31 July").
6. **Commit history** is graded → the code must be committed in real, meaningful steps by all three members.

## 13. Completion checklist

| # | Requirement | Status |
|---|---|---|
| 1 | Lexer: all tokens, comments, whitespace, invalid tokens with line no. | ✅ |
| 2 | Parser: unambiguous CFG in Bison, zero conflicts | ✅ |
| 3 | Syntax errors with line numbers + `error`-token recovery | ✅ |
| 4 | AST built, printable | ✅ |
| 5 | Symbol table: name/type/scope/line, nested scopes | ✅ |
| 6 | Semantic: undeclared, redeclaration, scope violation, type mismatch, invalid assignment, invalid expression | ✅ |
| 7 | TAC: arithmetic, relational, logical, if, if-else, while, print | ✅ |
| 8 | `make` builds the project; `.gitignore` for generated files | ✅ |
| 9 | Directory structure per §8 | ✅ |
| 10 | Tests: valid + lexical + syntax + one per semantic rule, with expected output | ✅ |
| 11 | README (build, run, team list, features) | ✅ (team names to fill in) |
| 12 | Report with all §12 chapters and formal CFG | ✅ (Challenges/Conclusion to personalise) |
| 13 | Presentation slides | ❌ not yet made |
| 14 | Screenshots of builds/runs/errors | ❌ must be taken by the team |
| 15 | GitHub repo with commits from all members | ❌ team action (see `docs/GIT_PLAN.md`) |

## 14. Team extension (beyond the manual)

The team asked for: a **web compiler** supporting **C, C++ and Java**, each with its own syntax, all through **one lexer and one parser**, with an error when code is compiled as the wrong language.

- The manual does **not** require a web version. A GUI is listed only as an optional bonus (§14).
- Manual §3 forbids replacing the fixed language. The §5 language is therefore kept unchanged as the **MiniLang** mode (all manual requirements above refer to it), and C/C++/Java are **additional** modes. **Ask the instructor** whether the extra modes count as bonus work.

| # | Extension requirement | Status |
|---|---|---|
| E1 | C, C++, Java with exactly the manual's §5 features (no headers, no main()/class) | ✅ |
| E2 | One lexer file and one parser file for all languages | ✅ `lexer.l`, `parser.y` |
| E3 | Error when code is compiled as the wrong language, with a "looks like" hint | ✅ language checker |
| E4 | Web version | ✅ `web/` (`make web`) |
| E5 | Tests for each language and for wrong-language compiling | ✅ 18 extra tests |
| E6 | Output terminal in the web version (programs are run) | ✅ `--run` + terminal, 6 tests |
| E7 | Product name "Vibe Compilers" | ✅ |
| E8 | Input in every language (`read`, `scanf`, `cin`, `Scanner`) and an Input box on the web page | ✅ |
| E9 | `printf` with many values; `#include`, `main()`, Java class optional | ✅ |
| E10 | Online on Render via Docker (XAMPP dropped) | ✅ files ready (`Dockerfile`, `render.yaml`); deployed by the team |
