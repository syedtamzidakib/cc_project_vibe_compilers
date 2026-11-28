# Screenshots (manual §11 deliverable)

These must be real screenshots taken by the team. Save them in this folder with these names:

| File | What to capture | Command (PowerShell, project folder) |
|---|---|---|
| `01_build.png` | Successful build, no warnings | `make clean` then `make` |
| `02_tests.png` | Test suite: 43 / 43 passed | `make test` |
| `03_tokens.png` | Token stream | `.\mcc.exe --tokens examples\mini\sample.mc` (top part) |
| `04_ast.png` | AST of the sample program | `.\mcc.exe examples\mini\sample.mc` (AST section) |
| `05_symbol_table_tac.png` | Symbol table and TAC | same run, bottom part |
| `06_scopes.png` | Shadowed variables, `x#2` in TAC | `.\mcc.exe examples\mini\scopes.mc` |
| `07_lexical_errors.png` | Lexical errors | `.\mcc.exe tests\invalid\lexical_01_invalid_characters.mc` |
| `08_syntax_errors.png` | Syntax errors + recovery | `.\mcc.exe tests\invalid\syntax_02_bad_condition.mc` |
| `09_semantic_errors.png` | Semantic errors | `.\mcc.exe examples\mini\errors.mc` |
| `11_web_success.png` | Web version, C sample compiled, pipeline all green | `make web`, open http://127.0.0.1:8000 |
| `14_web_terminal.png` | Terminal showing a program's output | web page, any example, press Run |
| `15_web_runtime_error.png` | Terminal showing a runtime error (division by zero) | C program with `10 / x` where x is 0 |
| `12_web_wrong_language.png` | C code compiled as C++: language errors + hint | in the web page: C sample → click C++ → Compile |
| `13_web_ast_tac.png` | AST tree and TAC tabs | web page, Java sample |
| `10_graphviz_ast.png` (optional) | Graphviz picture of the AST | `.\mcc.exe --dot ast.dot examples\mini\factorial.mc` then `dot -Tpng ast.dot -o docs\screenshots\10_graphviz_ast.png` |

Windows: `Win + Shift + S` to capture a region.
