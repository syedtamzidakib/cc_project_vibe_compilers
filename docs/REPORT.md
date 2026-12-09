# Project Report — Vibe Compilers: a Mini Language Compiler using Flex and Bison

**Course:** Compiler Construction Lab · **Department of CSE, Metropolitan University, Bangladesh**
**Team:** `Syed Tamzid Akib (232-115-148)`, `Abdur Rahim Armaan (232-115-157)`, `Anjum Tabassum Anta (232-115-102)`
**Repository:** `https://github.com/syedtamzidakib/cc_project_vibe_compilers`

---

## 1. Introduction

A compiler translates a program written in one language into another form. Real compilers are built as a pipeline of phases, each phase taking the output of the previous one. During the semester we studied these phases separately — lexical analysis, syntax analysis, semantic analysis and intermediate code generation.

In this project we joined them into one working **compiler front-end** for the fixed mini language defined in the lab manual (we call it *MiniLang*). As an extension, the same front-end also accepts small subsets of **C, C++ and Java**, using one shared lexer and one shared parser, and the compiler can be used through a **web page**. The compiler reads a source program, checks it phase by phase, reports any error with its line number, and — for a correct program — produces **Three Address Code (TAC)**, a simple intermediate representation that a back-end could later turn into machine code.

## 2. Objectives

1. Implement a lexical analyzer with **Flex** that recognises all tokens of the language and reports invalid tokens.
2. Design an **unambiguous context-free grammar** for the language and implement it with **Bison**, with syntax error reporting and recovery.
3. Build an **Abstract Syntax Tree (AST)** during parsing and print it.
4. Implement a **symbol table** that supports nested scopes.
5. Implement a **semantic analyzer** that detects undeclared variables, redeclarations, scope violations, type mismatches, invalid assignments and invalid expressions.
6. Generate **Three Address Code** for expressions, `if`, `if-else`, `while` and `print`.
7. Show, with a test suite, that the phases work together and that invalid programs are rejected with clear messages.
8. *(Extension)* Accept C, C++ and Java subsets through the same lexer and parser, detect code written in the wrong language, and provide a web interface (GUI bonus, §14).

## 3. Language Specification

### 3.1 Overview
| Element | Description |
|---|---|
| Types | `int` (signed integer), `float` (floating point), `bool` (`true`/`false`) |
| Statements | declaration (`int x;`, `int x = 5;`), assignment, `if`, `if-else`, `while`, `print`, nested blocks `{ }` |
| Operators | arithmetic `+ - * / %`, relational `< > <= >= == !=`, logical `&& \|\| !`, unary `-` (bonus) |
| Lexical | identifiers `[a-zA-Z_][a-zA-Z0-9_]*`, integer literals `42`, float literals `3.14`, comments `//` and `/* */` |

Sample program (manual §5.5):
```c
int x;
int y;
bool flag;

x = 10;
y = 0;
flag = true;

while (x > 0) {
    y = y + x;
    x = x - 1;
}

if (flag == true) {
    print y;
} else {
    print x;
}
```

### 3.2 Formal grammar (CFG)

```
program        → item_list
item_list      → item_list item | ε
item           → declaration | statement
declaration    → type ID ';' | type ID '=' expr ';'
type           → 'int' | 'float' | 'bool'
statement      → ID '=' expr ';'
               | 'if' '(' expr ')' statement
               | 'if' '(' expr ')' statement 'else' statement
               | 'while' '(' expr ')' statement
               | 'print' expr ';'
               | block
block          → '{' item_list '}'
expr           → expr op expr          op ∈ { || && == != < > <= >= + - * / % }
               | '!' expr | '-' expr | '(' expr ')'
               | ID | INT_LIT | FLOAT_LIT | 'true' | 'false'
```
The ambiguity in `expr` and in `if`/`else` is removed by precedence declarations (Chapter 6). `docs/GRAMMAR.md` contains the full grammar, the token definitions, and an equivalent grammar written without precedence declarations (one non-terminal per precedence level, matched/unmatched statements).

### 3.3 Type rules
| Operator | Operands | Result |
|---|---|---|
| `+ - * /` | int/float | int if both int, else float |
| `%` | int, int | int |
| `< > <= >=` | int/float | bool |
| `== !=` | two numbers or two bools | bool |
| `&& \|\| !` | bool | bool |
| unary `-` | int/float | same type |

Assignment requires equal types, except that an int value may be stored in a float variable. Conditions of `if` and `while` must be bool.

## 4. Compiler Architecture

```
            ┌──────────────┐  tokens   ┌──────────────┐   AST    ┌────────────────────┐ checked AST ┌──────────────┐
 source ──► │    Lexer     │ ────────► │    Parser    │ ───────► │ Semantic Analyzer  │ ──────────► │ TAC Generator│ ──► TAC
  .mc       │ (lexer.l)    │  yylex()  │ (parser.y)   │ ast_root │ (semantic.c)       │  annotated  │ (tac.c)      │
            └──────────────┘           └──────────────┘          └─────────┬──────────┘             └──────────────┘
                                                                           │ insert / lookup
                                                                  ┌────────▼──────────┐
                                                                  │   Symbol Table    │
                                                                  │   (symtab.c)      │
                                                                  └───────────────────┘
   all phases report errors through report_error() in common.c  →  "Line N: <Phase> error: ..."
   the parser also calls the LANGUAGE CHECKER (language.c) for every language-specific construct
   → "Line N: Language error: printf() is not part of C++ ..."   (see Chapter 10A)
```

**How the modules interact**
- `main.c` opens the file and calls `yyparse()`. The **parser drives the lexer**: every time it needs a token it calls `yylex()`. So lexing and parsing happen together in one pass.
- While parsing, each grammar rule's action calls an AST constructor (`make_if`, `make_binary_op`, ...). When parsing finishes, `ast_root` holds the whole tree.
- If there were no lexical or syntax errors, `main.c` prints the AST and calls `analyze_program()`. The semantic analyzer walks the tree, opening and closing scopes in the **symbol table** as it enters and leaves blocks. It **annotates** the tree: each expression node gets its type (`expr_type`) and each variable reference gets the name used in the TAC (`unique_name`).
- If there were no semantic errors, `generate_tac()` walks the annotated tree and prints TAC.
- A phase only runs if all earlier phases succeeded, so a later phase never works on a broken input.

| File | Role |
|---|---|
| `src/main.c` | Driver, command-line options (`--lang`, `--tokens`, `--dot`, `-o`) |
| `src/language/language.[ch]` | Language checker: which construct belongs to which language |
| `src/common/common.[ch]` | `DataType`, `report_error()`, error counters |
| `src/lexer/lexer.l` | Flex rules |
| `src/parser/parser.y` | Bison grammar, AST building, error recovery |
| `src/ast/ast.[ch]` | Node definition, constructors, text printer, Graphviz writer |
| `src/symbol_table/symtab.[ch]` | Symbol table and scopes |
| `src/semantic/semantic.[ch]` | Scope and type checking |
| `src/codegen/tac.[ch]` | Three Address Code generation |
| `web/server.py`, `web/public/` | Web version (Python server and page; deployed on Render with `Dockerfile`, `render.yaml`) |
| `src/interpreter/interpreter.[ch]` | Runs checked programs (`--run`): input, output, runtime errors |

## 5. Lexer Design

The lexer is written in Flex (`src/lexer/lexer.l`). Flex turns it into a C function `yylex()` that returns one token per call.

**Token definitions**
```
DIGIT   [0-9]
LETTER  [a-zA-Z_]
ID      {LETTER}({LETTER}|{DIGIT})*
float literal:  {DIGIT}+"."{DIGIT}+
int literal:    {DIGIT}+
```
Keywords (`int float bool if else while print true false`), operators and delimiters are written as fixed strings.

**Design decisions**
- **Rule order and longest match.** Flex always takes the longest match; if two rules match the same length, the first one wins. Keywords are listed before `{ID}`, so `while` is a keyword but `while2` is an identifier. Two-character operators (`<=`, `==`, `&&`) are matched in preference to one-character ones automatically because they are longer.
- **Values passed to the parser.** For identifiers and literals, the text is copied to the heap (`copy_string(yytext)`) and passed in `yylval.text`, because `yytext` is overwritten by the next token.
- **Line numbers.** `%option yylineno` makes Flex count lines. The macro `YY_USER_ACTION` copies the line into `yylloc` before every action, so the parser knows the line of every token (`@1.first_line`).
- **Comments and whitespace** are matched and discarded (empty action). The block-comment pattern `"/*"([^*]|"*"+[^*/])*"*"+"/"` matches a complete comment across lines.
- **Lexical errors.**
  - Any character no rule accepts is caught by the last rule `.` → `invalid character '@'`; the character is skipped and scanning continues.
  - `{DIGIT}+{LETTER}...` (e.g. `2count`) → `invalid identifier`.
  - `"/*"` alone (the full comment rule did not match because there is no `*/`) → `unterminated comment`; scanning stops.
- **`--tokens` mode.** Every rule returns through a small function `token()` which prints the token when the option is on, and remembers the previous token's line (used for the "missing `;`" hint).

Example (`mcc --tokens`):
```
  line 10  WHILE        while
  line 10  LPAREN       (
  line 10  ID           x
  line 10  GT           >
  line 10  INT_LIT      0
```

## 6. Parser Design

The parser is written in Bison (`src/parser/parser.y`) — an LALR(1) parser generator. Bison turns the grammar into `yyparse()`.

**Grammar.** Exactly the CFG in Chapter 3. Lists of statements are built with the left-recursive rule `item_list → item_list item`, which Bison handles efficiently (no deep stack). Declarations and statements are separate non-terminals so that a declaration cannot be the bare body of `if`/`while` (like C).

**Precedence and associativity.**
```
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
%left OR
%left AND
%left EQ NE
%left LT GT LE GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%right NOT UMINUS
```
Later lines bind more tightly. `%left` makes `a - b - c` mean `(a - b) - c`. `%right` makes `!!x` mean `!(!x)`. `MINUS expr %prec UMINUS` gives unary minus the highest precedence even though it shares the `-` token with subtraction.

**Conflict resolution.** Without the declarations the expression grammar has many shift/reduce conflicts (e.g. in `a + b * c` after `a + b`: reduce `a + b`, or shift `*`?). Bison resolves each one by comparing the precedence of the rule and the lookahead token. The **dangling else** conflict (after `if (a) if (b) s1` with lookahead `else`) is resolved by giving the if-without-else rule precedence `LOWER_THAN_ELSE`, lower than `ELSE`, so the parser shifts and the `else` attaches to the nearest `if`. The file declares `%expect 0`: the build fails if a conflict is ever introduced. Bison currently reports **0 conflicts**.

**Error reporting.** `%define parse.error detailed` makes Bison describe the problem (`unexpected ';', expecting identifier`). Our `yyerror()` adds:
- the line number of the offending token (`yylloc.first_line`),
- the actual text for identifiers and numbers (`unexpected identifier ('y')`),
- a hint when the offending token starts a new line — `check the end of line 4 (missing ';'?)` — because a missing semicolon is only noticed at the next token,
- a hint at end of file — `the program ended too early (missing ';' or '}'?)`.

**Error recovery.** Productions with Bison's special `error` token:
```
statement : error ';'
          | IF '(' error ')' statement  [ELSE statement]
          | WHILE '(' error ')' statement
```
When a syntax error occurs, Bison pops states until it can shift `error`, discards input tokens until it sees `;` (or `)` for a bad condition), and continues. `yyerrok` tells Bison recovery is complete. So one run reports several syntax errors:
```
Line 3: Syntax error: unexpected ')'
Line 6: Syntax error: unexpected integer literal ('1')
Line 9: Syntax error: unexpected 'int'
```

## 7. Abstract Syntax Tree

**Node structure** (`src/ast/ast.h`). One `struct ASTNode` is used for every construct; a `kind` field says which one:

| Kind | Fields used |
|---|---|
| `NODE_PROGRAM`, `NODE_BLOCK` | `statements` (linked by `next`) |
| `NODE_DECLARATION` | `declared_type`, `name`, `value` (optional initial value) |
| `NODE_ASSIGN` | `name`, `value` |
| `NODE_IF` | `condition`, `then_branch`, `else_branch` |
| `NODE_WHILE` | `condition`, `body` |
| `NODE_PRINT` | `value` |
| `NODE_BINARY_OP` | `op`, `left`, `right` |
| `NODE_UNARY_OP` | `op`, `operand` |
| `NODE_IDENTIFIER` | `name` |
| `NODE_INT/FLOAT/BOOL_LITERAL` | `literal` (text as written) |

Every node stores its source `line`. Two fields are **annotations** filled later by the semantic analyzer: `expr_type` and `unique_name`. We chose named fields (instead of a generic child array) so that the code reads like the language: `node->condition`, `node->then_branch`.

**Construction strategy.** Bottom-up, inside the Bison actions. When the parser reduces a rule, its children's nodes already exist (`$1`, `$3`), so the action creates the parent:
```
expr : expr PLUS expr   { $$ = make_binary_op("+", $1, $3, @2.first_line); }
```
Parentheses and semicolons produce no nodes: `'(' expr ')'` simply returns `$2`. Because of precedence, `a + b * 2` reduces `b * 2` first, so the multiplication node ends up below the addition node.

**Printing.** `print_ast()` prints an indented tree (labels such as `Condition:` / `Then:` / `Else:` make `if` readable). `--dot FILE` writes the same tree in Graphviz format (bonus).
```
While  (line 10)
  Condition:
    BinaryOp: >
      Identifier: x
      IntLiteral: 0
  Body:
    Block
      Assign: y  (line 11)
        BinaryOp: +
          Identifier: y
          Identifier: x
```

## 8. Semantic Analysis

`src/semantic/semantic.c` walks the AST recursively (`check_statement`, `check_expression`). `check_expression` returns the type of an expression and stores it in the node. The special type `TYPE_ERROR` means "an error was already reported here", so the parent does not report a second error for the same mistake.

| Rule | How it is detected | Example message |
|---|---|---|
| Undeclared variable | `symtab_lookup()` finds no visible symbol, and no closed-scope symbol has that name | `Line 3: Semantic error: undeclared variable: 'y' is used but has not been declared` |
| Redeclaration | `symtab_insert()` finds the name already in the **current** scope | `Line 5: ... redeclaration: variable 'x' is already declared in this scope (at line 3)` |
| Scope violation | not visible, but `symtab_lookup_inactive()` finds it in a block that has ended | `Line 7: ... scope violation: variable 'inside' is used outside its scope (it was declared at line 4 inside a block that has already ended)` |
| Type mismatch | initial value's type not assignable to declared type; non-bool `if`/`while` condition | `Line 2: ... type mismatch: cannot initialize bool variable 'b' with a value of type float` |
| Invalid assignment | assigned value's type not assignable to the variable's type | `Line 5: ... invalid assignment: cannot assign a value of type bool to int variable 'count'` |
| Invalid expression | operand types not allowed for the operator (table in 3.3) | `Line 6: ... invalid expression: logical operator '&&' needs bool operands, but got int and bool` |

All semantic errors of a program are reported in one run; the TAC is generated only if there are none.

## 9. Symbol Table

**Data structure** (`src/symbol_table/symtab.c`): an array of `Symbol` records in declaration order:

| Field | Meaning |
|---|---|
| `name` | identifier |
| `type` | int / float / bool |
| `scope_id` | which block (0 = global; blocks numbered in the order they open) |
| `scope_level` | nesting depth (0 = global) |
| `line_declared` | for error messages |
| `active` | 1 while its block is open |
| `unique_name` | name used in the TAC |

A small stack `open_scopes[]` holds the ids of the scopes currently open; the top is the current scope.

**Scope handling.**
- `symtab_enter_scope()` — at `{`: push a new scope id.
- `symtab_exit_scope()` — at `}`: mark the scope's symbols inactive, pop.
- `symtab_insert()` — refuse if the name exists in the current scope (redeclaration).
- `symtab_lookup()` — search **backwards** through active symbols; the first match is the innermost visible declaration (symbols of inner open scopes were added later). This gives correct **shadowing**.
- `symtab_lookup_inactive()` — finds closed-scope symbols, used only to report scope violations.

Keeping inactive entries (instead of deleting them) costs almost nothing and gives two benefits: the complete table can be printed at the end, and we can explain *why* a variable is not visible.

**TAC names.** When an inner block declares a variable with the same name as an outer one, both would be called `x` in the flat TAC. The second gets the TAC name `x#2` (third `x#3`). A variable named like a temporary (`t1`) becomes `t1#1`. `#` cannot appear in identifiers, so these names never clash.

Example (`tests/valid/03_nested_scopes.mc`):
```
Name         Type   Scope          Level  Line   TAC name
x            int    global         0      3      x
total        int    global         0      4      total
average      float  global         0      5      average
done         bool   global         0      6      done
x            int    block #1       1      9      x#2
y            int    block #2       2      12     y
```

## 10. Intermediate Code

`src/codegen/tac.c` walks the annotated AST. The central function `generate_expression()` emits the instructions for an expression and returns its **place** — a variable, a literal, or a new temporary `tN`. A binary operator first generates both operands, then emits `tN = left op right`. Since precedence is already encoded in the tree shape, the TAC respects it automatically.

**Instruction forms:** `x = y` · `t = y op z` · `t = ! y` · `t = uminus y` · `t = (float) y` · `ifFalse t goto L` · `goto L` · `L:` · `print y`.

**Control flow**
```
if (c) A else B                 while (c) A
    t = c                       L1:
    ifFalse t goto L1               t = c
    ... A ...                       ifFalse t goto L2
    goto L2                         ... A ...
L1:                                 goto L1
    ... B ...                   L2:
L2:
```

**Types in the TAC.** Where an int value meets a float (mixed arithmetic, or `float f = 2;`), an explicit conversion `tN = (float) x` is emitted, using the types recorded by the semantic analyzer. `&&` and `||` are emitted as ordinary operators (no short-circuit jumps); since expressions have no side effects the result is the same.

**Example 1** (manual §4.6): `c = a + b * 2;`
```
    t1 = b * 2
    t2 = a + t1
    c = t2
```

**Example 2** (manual §5.5 sample, full output):
```
    x = 10
    y = 0
    flag = true
L1:
    t1 = x > 0
    ifFalse t1 goto L2
    t2 = y + x
    y = t2
    t3 = x - 1
    x = t3
    goto L1
L2:
    t4 = flag == true
    ifFalse t4 goto L3
    print y
    goto L4
L3:
    print x
L4:
```

**Example 3** — mixed types (`f = a / b + 1.5;` with int `a`, `b`):
```
    t1 = a / b
    t2 = (float) t1
    t3 = t2 + 1.5
    f = t3
```

## 10A. Extension: Multiple Languages and the Web Version

*This chapter describes work beyond the manual's required scope. The MiniLang mode implements manual §5 exactly; the other modes are additions.*

### 10A.1 Goal
One compiler that accepts **MiniLang, C, C++ and Java**, each with its own syntax, while using **one lexer file and one parser file**. Compiling a program as the wrong language must give an error.

### 10A.2 What differs between the languages
All four languages implement the features of manual §5, plus reading input. A program may be written like the manual's sample program (§5.5), with declarations and statements from top to bottom, **or** like a normal C, C++ or Java program: `#include`, `using namespace std;`, `int main()`, `import` and a Java `class` are optional. The differences are:

| | MiniLang | C | C++ | Java |
|---|---|---|---|---|
| Output | `print x;` | `printf("%d %f\n", a, b);` | `cout << x << endl;` | `System.out.println(x);` |
| Input | `read a, b;` | `scanf("%d %f", &a, &b);` | `cin >> a >> b;` | `int n = sc.nextInt();` (after `Scanner sc = new Scanner(System.in);`) |
| Type names | int, float, bool | int, float, bool | int, float, bool | int, double, boolean |
| Optional structure | – | `#include <stdio.h>`, `int main() { ... return 0; }` | `#include <iostream>`, `using namespace std;`, `int main()`, `std::` | `import java.util.Scanner;`, `public class Main { public static void main(String[] args) { ... } }` |

Everything else (declarations, expressions, `if`, `if-else`, `while`, blocks, scoping, type rules) is identical and shared.

### 10A.3 Design: accept the union, then check the language
- The **lexer** knows the keywords and symbols of all four languages (`print`, `printf`, `cout`, `endl`, `System`, `out`, `println`, `read`, `scanf`, `cin`, `Scanner`, `nextInt`, `main`, `class`, `#include <...>`, `double`, `boolean`, `<<`, `>>`, `&`, strings).
- The **grammar** accepts the union of all four languages' constructs (`GRAMMAR.md` §5).
- Each language-specific rule's action calls the **language checker**, e.g. `language_use_feature(FEAT_PRINTF, line)`.
- The checker holds one table: for every feature, the set of languages that allow it, stored as a **bit mask** (MiniLang = 1, C = 2, C++ = 4, Java = 8). If `allowed & bit(selected) == 0`, it reports a *Language error*.
- It also ANDs together the masks of every feature it sees. What remains is the set of languages that could have written the program, which gives the hint *"this code looks like C, but the selected language is C++"*.

Why accept the union instead of writing four grammars? With separate grammars, C code in C++ mode would stop at the first unknown token with a generic syntax error. With the union grammar the program parses completely, and every wrong construct gets a precise message.

Example — `examples/c/sample.c` compiled as C++:
```
Line 16: Language error: printf() is not part of C++ (it belongs to C). In C++, print with: cout << x << endl;
Line 18: Language error: printf() is not part of C++ (it belongs to C). In C++, print with: cout << x << endl;
Hint: this code looks like C, but the selected language is C++.
```

Language-specific checks:
- C: `printf` and `scanf` formats must match their values in order (`%d` for int, also bool for printf; `%f` for float; as many conversions as values); `scanf` needs `&` before each variable and cannot read a bool.
- Java: `float` and `bool` are not allowed (use `double` and `boolean`); C/C++ do not accept `double` and `boolean`. `x.nextInt()` needs `x` to be a `Scanner`.
- Headers belong to one language (`<stdio.h>` is C, `<iostream>` is C++).
- Structure: when a program has a `main()` or a Java class, every statement must be inside it (C/C++ may keep global variables outside); `main()` must return `int` in C/C++.

### 10A.4 Shared back half
After the language check, all four languages produce the **same AST node kinds** (plus `String` and `Newline` for print items, `Read` for input statements, `Input` for Java's `sc.nextInt()`, and `Main`/`Return` for programs with a main). So the symbol table, semantic analyzer and TAC generator are shared. Only small details depend on the language: Java type names in messages and `(double)` conversions. This shows why compilers use an intermediate representation: different front-ends, one back half.

C's `printf` and `scanf` are written as TAC function calls; `cout << "y = " << y << endl;` and `cin >> a;` become simple instructions:
```
    param "%d %f\n"          printf("%d %f\n", a, b * 2);
    param a
    t1 = b * 2
    param t1
    call printf, 3

    param "%d"               scanf("%d", &n);
    param &n
    call scanf, 2

    print "y = "             cout << "y = " << y << endl;
    print y
    print "\n"

    read a                   cin >> a;
```

### 10A.5 Web version
- `web/server.py` — a small server using only Python's standard library, listening on 127.0.0.1:8000. `POST /api/compile` saves the code to a temporary file, runs `mcc --lang L --tokens`, parses the text output (sections, `Line N: ... error:` lines, token lines, symbol table rows, TAC) into JSON, and deletes the file. `GET /api/examples` lists `examples/<language>/`.
- `web/public/` — the page: editor with line numbers and syntax colouring, language switcher, example menu, **pipeline view** (Lexer → Parser → Language check → Semantic → TAC, each green/red/grey), and tabs for Problems (click to jump to the line), Tokens, AST (collapsible tree), Symbol table, TAC and raw Console output.
- The page does no compiling itself. All results come from the Flex/Bison compiler.

Start it with `make web` (or `python web/server.py`) and open http://127.0.0.1:8000.

**Online on Render (Docker).** The same server runs on the internet at <https://vibe-compilers.onrender.com>. The `Dockerfile` starts from a small Linux image with Python, installs Flex, Bison and GCC, builds the compiler with `make`, runs **all tests** (if one fails, nothing is deployed), and starts `web/server.py` as a non-root user, listening on `0.0.0.0` and the port Render provides (`HOST`/`PORT` environment variables). `render.yaml` describes the service, so Render rebuilds the site after every push. GitHub Actions also builds and tests on Linux and builds the Docker image after every push.

### 10A.6 Running programs: interpreter and terminal
The manual stops at TAC. To make the web version behave like an online compiler, `mcc --run` also **runs** the program after it passed every phase. `src/interpreter/interpreter.c` walks the checked, annotated AST, in the same recursive style as the semantic analyzer and the TAC generator:
- every value is a `Value` (type + number); variables are stored by their TAC name, so shadowed variables stay separate;
- `&&` and `||` stop early, as in C, C++ and Java, so `x != 0 && 10 / x > 1` is safe;
- printing follows the selected language: C `printf` formats (`%d`, `%f` gives `2.500000`), C++ `cout` (bool prints `1`, `25.0` prints `25`), Java `println` (`true`, `25.0`), MiniLang `print` (one value per line);
- division or `%` by zero and endless loops (more than 5,000,000 steps) stop the program with a runtime error and exit code 3;
- input (`read`, `scanf`, `cin`, `sc.nextInt()`) is read from standard input as words separated by spaces or new lines; missing input or a word of the wrong type (`abc` for an int) is a runtime error. On the web page the text of the **Input** box is the program's standard input.

The output is printed between `========== PROGRAM OUTPUT ==========` and `========== END OF OUTPUT ==========`. The web server cuts this part out before it looks for compiler errors, so a program that *prints* "Line 3: Syntax error" is not mistaken for one. The page shows it in a **terminal** panel under the editor, with "[Process finished normally]" or the runtime error, and a sixth pipeline stage, **Run**.

The web page is branded **Vibe Compilers**; the command-line program is still `mcc`.

### 10A.7 Limitations of the extension
The C/C++/Java modes cover the manual's §5 features plus input and output: no user functions, arrays, `for` loops or string variables; `printf`/`scanf` support `%d`, `%i`, `%f` and `%%`. Input is given before the program runs (not interactive). The manual's strict type rules are applied in all modes (stricter than real C/C++). Words like `cout` or `println` are reserved in every mode.

## 11. Challenges

| Challenge | Resolution |
|---|---|
| **Dangling else** produced a shift/reduce conflict once single-statement bodies were allowed. | `%nonassoc LOWER_THAN_ELSE` / `%nonassoc ELSE` and `%prec LOWER_THAN_ELSE`; `%expect 0` guards against new conflicts. |
| **Wrong line for a missing `;`** — the parser only notices it at the first token of the next line. | The lexer remembers the previous token's line; `yyerror()` adds "check the end of line N (missing ';'?)". |
| **Unreadable Bison messages** (e.g. `unexpected SEMICOLON`). | Gave every token a readable alias (`SEMICOLON "';'"`) and used `%define parse.error detailed`. |
| **Undeclared vs. scope violation** — both look like "name not found". | Symbols of closed blocks are kept as inactive entries, so we can tell whether the name existed in an ended block. |
| **Shadowed variables in TAC** — inner and outer `x` would become the same TAC variable. | Unique TAC names (`x#2`) assigned in the symbol table and copied into the AST by the semantic analyzer. Same fix for user variables named like temporaries (`t1`). |
| **Cascading errors** — one bad operand could produce errors at every enclosing operator. | `TYPE_ERROR` result type: parents stay silent if a child already failed. Later phases do not run after errors. |
| **Windows build** — `make` invoked `win_flex`/`win_bison`; and on the development PC a different `build.bat` (from MASM32, on the PATH) ran instead of ours. | Makefile chooses tool names by OS; our script was renamed `build_windows.bat` and is run as `.\build_windows.bat`. |
| **Line endings** — expected-output files compared unequal on Windows (CRLF vs LF). | The test runner normalises line endings; `.gitattributes` stores files with LF. |
| **Wrong-language code gave useless syntax errors** in a first design with one grammar per language. | Accept the union of all languages in one grammar and check each construct in the language checker. |
| **Misleading "missing ';'?" hint** when Bison already knew it expected `}`. | Hint only added when the message has no "expecting" list or the list contains `';'`. |


## 12. Testing

Tests live in `tests/valid/` (must compile, exit code 0) and `tests/invalid/` (must be rejected, exit code 1). Each `.mc` file has a hand-checked `.expected` file containing the full compiler output. `make test` (`python run_tests.py`) runs all of them, writes the actual outputs to `tests/output/`, and compares.

| Test | Purpose | Result |
|---|---|---|
| `valid/01_manual_sample` | manual §5.5 sample: while, if-else, print | PASS — TAC generated |
| `valid/02_manual_tac_example` | manual §4.6 example, precedence | PASS — matches manual's TAC |
| `valid/03_nested_scopes` | nested blocks, shadowing, `&&`/`\|\|`, comments | PASS |
| `valid/04_expressions` | all operators, parentheses, unary, int→float | PASS |
| `valid/05_dangling_else` | bodies without braces, else-if chain, dangling else | PASS |
| `valid/06_full_program` | non-trivial program using every feature | PASS |
| `invalid/lexical_01_invalid_characters` | `@ # $` | PASS — 3 lexical errors |
| `invalid/lexical_02_bad_identifier` | `2count`, `^` | PASS — 2 lexical errors |
| `invalid/lexical_03_unterminated_comment` | `/*` never closed | PASS — 1 lexical error |
| `invalid/syntax_01_missing_semicolon` | missing `;`, incomplete expression; recovery | PASS — 2 syntax errors |
| `invalid/syntax_02_bad_condition` | broken conditions, declaration as if-body | PASS — 3 syntax errors |
| `invalid/syntax_03_missing_brace` | unclosed block | PASS — 1 syntax error |
| `invalid/semantic_01_undeclared` | undeclared variables | PASS — 2 errors |
| `invalid/semantic_02_redeclaration` | same scope vs. inner scope | PASS — 2 errors |
| `invalid/semantic_03_scope_violation` | use after the block ended | PASS — 2 errors |
| `invalid/semantic_04_type_mismatch` | wrong initial values, non-bool conditions | PASS — 5 errors |
| `invalid/semantic_05_invalid_assignment` | wrong assigned types; int→float allowed | PASS — 5 errors |
| `invalid/semantic_06_invalid_expression` | wrong operand types for each operator group | PASS — 7 errors |
| `valid/c_01_sample`, `c_02_average` | C: manual sample, printf formats | PASS |
| `valid/cpp_01_sample`, `cpp_02_grades` | C++: cout with strings and endl, else-if chain, mixed types | PASS |
| `valid/java_01_sample`, `java_02_countdown` | Java: `double`, `boolean`, print/println | PASS |
| `invalid/cross_c_compiled_as_cpp` / `_as_java` | C code in the wrong mode | PASS — language errors + "looks like C" |
| `invalid/cross_cpp_compiled_as_c` / `_as_java` | C++ code in the wrong mode | PASS — "looks like C++" |
| `invalid/cross_java_compiled_as_c` / `_as_cpp` | Java code in the wrong mode | PASS — "looks like Java" |
| `invalid/cross_mini_compiled_as_c` | MiniLang code as C | PASS — `print` is not C |
| `invalid/lang_c_printf_errors` | printf format/value mismatches | PASS — 4 semantic errors |
| `invalid/lang_cpp_java_types` | Java's `double`/`boolean` in C++ | PASS — 2 language errors |
| `invalid/lang_java_c_types` | C's `float`/`bool` in Java | PASS — 2 language errors |
| `valid/c_03`, `cpp_03`, `java_03_full_program` | optional `#include`, `using namespace std`, `import`, `int main()`, Java class, `printf` with 3 values | PASS |
| `invalid/structure_01` … `structure_04` | statement outside `main()`, wrong/unknown header, Java variable outside the class, `main()` not returning int | PASS — language errors |
| `invalid/lang_c_scanf_errors` | scanf format/variable mismatches, bool target, undeclared variable | PASS — 5 semantic errors |
| `invalid/lang_java_scanner_errors` | `nextInt()` on a non-Scanner, undeclared Scanner, Scanner used as a value | PASS — 4 semantic errors |
| `invalid/syntax_04_scanf_missing_ampersand` | `scanf("%d", n)` | PASS — "expecting '&'" |
| `invalid/cross_input_styles` | scanf and read in C++ | PASS — language errors |
| `valid/run_05` … `run_08` | input with `read`, `scanf`, `cin`, `Scanner` (with `.input` files) | PASS — e.g. `37.5`, `total = 8.750000`, `adult student`, `3.0` |
| `invalid/runtime_04_bad_input`, `runtime_05_no_input` | `abc` for an int; reading past the end of the input | PASS — runtime errors, exit 3 |
| `invalid/lang_java_semantic` | int condition, int/boolean mixing in Java | PASS — 3 semantic errors |
| `valid/run_01` … `run_04` | `--run` in MiniLang, C, C++, Java: program output checked | PASS — e.g. `120`, `3.000000`, `Sum: 13`, `25.0` |
| `invalid/runtime_01_division_by_zero` | runs until `10 / x` with x = 0 | PASS — prints "before", then runtime error, exit 3 |
| `invalid/runtime_02_endless_loop` | `while (true)` | PASS — stopped after 5,000,000 steps |
| `invalid/runtime_03_too_much_output` | prints in an endless loop | PASS — stopped after 100,000 characters of output |

**Result: 59 / 59 tests passed** (Windows 11, MinGW.org GCC 9.2.0, win_flex 2.6.4, win_bison 3.8.2). GitHub Actions and the Docker build for Render run the same tests on Linux after every push.

The web version was tested in a browser: compiling each example, switching C code to C++ (3 language errors, hint shown, lines marked), editing code and compiling with Ctrl+Enter, the AST/Symbol/TAC tabs, and the server API with empty code, an unknown language, an over-sized program and path-traversal URLs (all rejected or handled).

The manual's requirements (§15) are covered: a non-trivial valid program compiling to TAC (01, 06), lexical errors (3 tests), syntax errors (3 tests), and one test for **each** semantic rule of §4.5 (6 tests).

Additional checks run by hand: empty file, file with only comments, missing input file, no arguments, `--dot` and `-o` output, a variable named `t1`, blocks nested five deep.

**Known limitations**
- After an invalid character the lexer skips it, which can cause one follow-up syntax error on the same line.
- Syntax error recovery is basic: an error inside a block can make the parser skip to the next `;`, sometimes producing a second message.
- No warnings for variables used before being given a value, or for division by a constant zero (not required).
- `&&`/`||` are not short-circuit in the TAC (no effect on results, since expressions have no side effects).
- Not yet built/tested on Linux in this environment (Makefile supports it).

## 13. Conclusion

The project produced a complete compiler front-end in which every phase depends on the previous one: the lexer feeds the parser, the parser builds the AST, the semantic analyzer checks and annotates the AST using the symbol table, and the TAC generator relies on those annotations (types for conversions, unique names for shadowed variables). Building the phases together showed why each design choice matters — for example, operator precedence in the grammar directly determines the order of TAC instructions, and keeping closed scopes in the symbol table is what makes a precise "scope violation" message possible. A compiler that rejects wrong programs with clear messages turned out to require as much design as one that accepts correct programs.

`As beginners, semantic analysis was the hardest part for us because we had to track scopes, check types, and write clear error messages all at once without letting one mistake trigger a chain of messy errors. Connecting the phases showed us how much each step depends on the previous one—grammar rules shape the AST, which sets the TAC order, and keeping closed scopes in the symbol table lets us report true scope violations. Next time, we would plan for edge cases like error recovery, shadowed variable names, and Windows build quirks from the start instead of fixing them late in testing.`

## 14. References

1. A. V. Aho, M. S. Lam, R. Sethi, J. D. Ullman, *Compilers: Principles, Techniques, and Tools*, 2nd ed., Pearson, 2006 — TAC, syntax-directed translation, symbol tables, dangling else.
2. J. Levine, *flex & bison*, O'Reilly, 2009.
3. GNU Bison Manual — https://www.gnu.org/software/bison/manual/ (precedence, `%prec`, `error` token, `parse.error`, locations).
4. Flex Manual — https://westes.github.io/flex/manual/ (patterns, `yylineno`, `YY_USER_ACTION`).
5. WinFlexBison — https://github.com/lexxmark/winflexbison.
6. Compiler Construction Lab Project Manual, Metropolitan University, Bangladesh.
7. AI assistance: Claude (Anthropic) was used to help design and write the code and documentation, as permitted by §10 of the manual.
