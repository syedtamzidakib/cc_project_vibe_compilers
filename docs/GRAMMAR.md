# Language Specification and Formal Grammar

## 1. Tokens (regular definitions used in `src/lexer/lexer.l`)

```
digit      → [0-9]
letter     → [a-zA-Z_]
ID         → letter (letter | digit)*
INT_LIT    → digit+
FLOAT_LIT  → digit+ "." digit+
```

| Token | Lexeme(s) | Token | Lexeme(s) |
|---|---|---|---|
| INT, FLOAT, BOOL | `int` `float` `bool` | PLUS MINUS STAR SLASH PERCENT | `+ - * / %` |
| IF, ELSE, WHILE, PRINT | `if` `else` `while` `print` | LT GT LE GE EQ NE | `< > <= >= == !=` |
| TRUE_LIT, FALSE_LIT | `true` `false` | AND OR NOT | `&& \|\| !` |
| ID | identifier | ASSIGN | `=` |
| INT_LIT, FLOAT_LIT | `42`, `3.14` | LPAREN RPAREN LBRACE RBRACE SEMICOLON | `( ) { } ;` |

Discarded: whitespace `[ \t\r\n]+`, line comments `// ...`, block comments `/* ... */`.
Lexical errors: any other character; a digit sequence followed by letters (`2abc`); an unclosed `/*`.

Keywords are written before the `ID` rule. Flex takes the longest match, and when two rules match the same length, the first rule wins — so `int` is the keyword, while `integer` (longer match) is an identifier.

## 2. Context-Free Grammar

Start symbol: `program`. Terminals are in UPPER CASE (tokens) or quotes. `ε` = empty.

```
program        → item_list

item_list      → item_list item
               | ε

item           → declaration
               | statement

declaration    → type ID ';'
               | type ID '=' expr ';'

type           → 'int' | 'float' | 'bool'

statement      → ID '=' expr ';'
               | 'if' '(' expr ')' statement
               | 'if' '(' expr ')' statement 'else' statement
               | 'while' '(' expr ')' statement
               | 'print' expr ';'
               | block

block          → '{' item_list '}'

expr           → expr '||' expr
               | expr '&&' expr
               | expr '==' expr  | expr '!=' expr
               | expr '<' expr   | expr '>' expr
               | expr '<=' expr  | expr '>=' expr
               | expr '+' expr   | expr '-' expr
               | expr '*' expr   | expr '/' expr  | expr '%' expr
               | '!' expr
               | '-' expr
               | '(' expr ')'
               | ID | INT_LIT | FLOAT_LIT | 'true' | 'false'
```

Error-recovery productions (Bison's `error` token, not part of the language):
```
statement      → error ';'
               | 'if' '(' error ')' statement
               | 'if' '(' error ')' statement 'else' statement
               | 'while' '(' error ')' statement
```

## 3. Removing the ambiguity

The `expr` rules and the two `if` rules above are ambiguous on their own. Bison's precedence declarations make the grammar unambiguous (Bison reports **0 conflicts**; `%expect 0` enforces this).

| Precedence (low → high) | Operators | Associativity |
|---|---|---|
| 1 | `LOWER_THAN_ELSE` (pseudo-token) | nonassoc |
| 2 | `else` | nonassoc |
| 3 | `\|\|` | left |
| 4 | `&&` | left |
| 5 | `==` `!=` | left |
| 6 | `<` `>` `<=` `>=` | left |
| 7 | `+` `-` | left |
| 8 | `*` `/` `%` | left |
| 9 | `!`, unary `-` (`UMINUS`) | right |

**Dangling else.** In `if (a) if (b) s1; else s2;` the parser, after `s1`, can either reduce the inner `if` (no else) or shift the `else`. The rule without `else` is marked `%prec LOWER_THAN_ELSE`, which is lower than `ELSE`, so Bison shifts: the `else` belongs to the nearest `if`.

**Unary minus.** `-` is both binary and unary. The rule `'-' expr %prec UMINUS` gives the unary form the highest precedence, so `-a * b` is `(-a) * b`.

### Equivalent unambiguous grammar (for the report)

The same language written with one non-terminal per precedence level, without precedence declarations:

```
expr        → expr '||' and_expr        | and_expr
and_expr    → and_expr '&&' eq_expr     | eq_expr
eq_expr     → eq_expr ('=='|'!=') rel_expr      | rel_expr
rel_expr    → rel_expr ('<'|'>'|'<='|'>=') add_expr | add_expr
add_expr    → add_expr ('+'|'-') mul_expr        | mul_expr
mul_expr    → mul_expr ('*'|'/'|'%') unary       | unary
unary       → '!' unary | '-' unary | primary
primary     → '(' expr ')' | ID | INT_LIT | FLOAT_LIT | 'true' | 'false'

statement   → matched | unmatched
matched     → 'if' '(' expr ')' matched 'else' matched
            | 'while' '(' expr ')' matched
            | simple
unmatched   → 'if' '(' expr ')' statement
            | 'if' '(' expr ')' matched 'else' unmatched
            | 'while' '(' expr ')' unmatched
simple      → ID '=' expr ';' | 'print' expr ';' | block
```
We implemented the precedence-declaration version because it is shorter and is the standard Bison technique; both describe the same language.

## 4. Static semantics (type rules)

See the tables in `DECISIONS.md` ("Type rules"). In short: arithmetic on numbers, `%` on ints, comparisons give bool, `==`/`!=` on two numbers or two bools, logical operators on bools; int may widen to float on assignment; conditions must be bool.

## 5. Multi-language extension (C, C++, Java)

The same lexer and grammar accept all four languages. All of them are written like the manual's sample program: `program → item_list`, with no `#include`, `main()` or `class`. Additional tokens: `double boolean printf cout endl System out println`, string literals `"..."`, and the symbols `<< , .`.

Additional productions (the core rules above are shared by all languages):

```
type           → 'int' | 'float' | 'bool' | 'double' | 'boolean'
                                       ('float', 'bool': MiniLang, C, C++   'double', 'boolean': Java)

statement      → ...                                            (shared rules)
               | 'print' expr ';'                               MiniLang
               | 'printf' '(' STRING ')' ';'                    C
               | 'printf' '(' STRING ',' expr ')' ';'           C
               | 'cout' output_list ';'                         C++
               | 'System' '.' 'out' '.' 'println' '(' ')' ';'                Java
               | 'System' '.' 'out' '.' 'println' '(' print_value ')' ';'    Java
               | 'System' '.' 'out' '.' 'print' '(' print_value ')' ';'      Java

output_list    → '<<' output_item | output_list '<<' output_item
output_item    → expr | STRING | 'endl'
print_value    → expr | STRING
```

The grammar describes the **union** of the four languages. Which productions a program may use is decided by the language checker (`src/language/language.c`), called from the actions of these rules. The language annotations on the right are enforced there, not by the grammar. Bison still reports **0 conflicts**.
