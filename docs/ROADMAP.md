# Vibe Compilers — Team Roadmap (start here)

> **Update (December 2026):** after these steps the team added input for all languages, `printf` with many values, optional `#include` / `main()` / Java class, and online hosting on **Render with Docker**. XAMPP was dropped (`docs/XAMPP.md` and the PHP files were removed), so ignore the XAMPP parts below. The test suite now has **59** tests. See `README.md` and `docs/DECISIONS.md` (57-68).

This is the step-by-step plan for our 3-member team, from "we have a zip file" to "submitted, presented, viva passed". Every step has a **number** and an **owner**, so we can split the work. Every step follows the **Compiler Construction Lab Project Manual**; the section in brackets, like (§9), says which part of the manual it comes from.

> **Read Part A first.** Then everyone does Part B and Part C. Then follow Part D's commit steps **in order**: step 7 cannot be pushed before step 6.

---

## Part A — What we have, and what the manual asks for

### A1. What the project is
The manual (§2, §4, §5) asks for a **compiler front-end** for one fixed mini language, built with **Flex + Bison**, with six modules: lexer, parser, AST, symbol table, semantic analyzer, and Three Address Code (TAC). **All six are finished** in the zip and pass 43 tests.

### A2. Where each manual requirement lives in the zip

| Manual | Requirement | Where it is | Rubric (§18) |
|---|---|---|---|
| §4.1 | Lexical analyzer (Flex) | `src/lexer/lexer.l` | 10% |
| §4.2 | Syntax analyzer (Bison), error recovery | `src/parser/parser.y` | 15% |
| §4.3 | Abstract Syntax Tree | `src/ast/` | 10% |
| §4.4 | Symbol table, nested scopes | `src/symbol_table/` | 10% |
| §4.5 | Semantic analysis (6 error types) | `src/semantic/` | 20% |
| §4.6 | Three Address Code | `src/codegen/` | 15% |
| §5 | The fixed language ("MiniLang") | all of the above; examples in `examples/mini/` | — |
| §8 | Folder structure, Makefile, README | project root | — |
| §11, §12 | README + project report | `README.md`, `docs/REPORT.md` | 10% |
| §12 | Formal CFG | `docs/GRAMMAR.md`, report chapter 3 | — |
| §13 | Presentation + live demo | `docs/DEMO.md` (slides: **still to make**) | 10% |
| §15 | Tests: valid, lexical, syntax, each semantic rule | `tests/` | — |
| §10, §18 | Individual viva: everyone explains everything | `docs/VIVA_PREP.md` | pass/fail |

### A3. Extras we added (NOT required by the manual)

| Extra | Where | Manual status |
|---|---|---|
| C, C++, Java modes (same grammar, different print syntax and Java type names) | `src/language/`, `examples/c|cpp|java` | §3 says the language is **fixed**; §14 allows bonus "language extensions" |
| Web page + terminal (runs the program) | `web/`, `src/interpreter/` | §14 lists a GUI as a bonus |
| XAMPP hosting, zip packaging | `web/public/api/*.php`, `tools/` | not in the manual |
| Unary minus, Graphviz AST | `parser.y`, `ast.c` | §14 bonus items |

⚠️ **Step 0 of the whole project: ask the instructor** (by email or in class, before the deadline, §16):
1. "Is our deadline 31 July of which year?" (the manual gives no year)
2. "We implemented the fixed §5 language completely. We also added a GUI and C/C++/Java syntax modes as bonus (§14). Is that acceptable?"
3. "Will the demo run on our laptop, or on a lab Linux PC?" (§7 recommends Linux)

If the instructor says **no extras**, tell Claude: "make a manual-only version". Removing the extras is a small change.

### A4. What is still missing (only we can do these)
| # | Missing deliverable (§11) | Who |
|---|---|---|
| M1 | Team names + IDs in `README.md` and `docs/REPORT.md` | Member 1 |
| M2 | GitHub repository with commits from **all three** members (§9) | everyone, Part D |
| M3 | Screenshots of builds, runs and errors | everyone, step 18 |
| M4 | Presentation slides (§13) | everyone, step 19 |
| M5 | Personal "Challenges" and "Conclusion" text in the report | everyone, steps 15–17 |
| M6 | Understanding every line for the viva (§10) | everyone, Part E |

---

## Part B — Set up each computer (everyone, about 1 hour)

### B1. Install the tools (Windows)
Install these programs (keep the default options):

| Tool | Why | Where |
|---|---|---|
| **Git** | version control, pushing to GitHub (§7, §9) | https://git-scm.com/download/win |
| **Python 3** | runs the tests and the Python web server | https://www.python.org/downloads/ — tick **"Add python.exe to PATH"** |
| **GCC (MinGW-w64)** | compiles the C code (§7) | WinLibs: in PowerShell run `winget install BrechtSanders.WinLibs.POSIX.MSVCRT` |
| **WinFlexBison** | Flex + Bison for Windows (§7) | https://github.com/lexxmark/winflexbison/releases → download the zip, extract it to `C:\winflexbison`, then add `C:\winflexbison` to the **Path** environment variable |
| **XAMPP** (only for hosting the web page) | Apache + PHP | https://www.apachefriends.org |

How to add a folder to Path: Start menu → "Edit the system environment variables" → Environment Variables → select **Path** → Edit → New → type the folder → OK. Then **close and reopen** PowerShell.

> Linux alternative (manual §7 recommends Linux): `sudo apt install flex bison gcc make python3 git`. Then use `flex`/`bison`, `make`, `./mcc` instead of the Windows names.

### B2. Check the tools
Open **PowerShell** and run these one at a time. Each one must print a version number:
```powershell
git --version
python --version
gcc --version
win_flex --version
win_bison --version
```
`win_bison` must be **3.6 or newer** (we use `%define parse.error detailed`, which older versions do not have).
`make` is optional. WinLibs calls it `mingw32-make`. Without make, build with `.\build_windows.bat`.

### B3. Make a "reference copy" of the finished project
Member 1 sends `vibe-compilers.zip` to the others (Google Drive, Messenger, USB...). **Everyone** extracts it to the same place:
```
D:\vibe-reference\vibe-compilers\
```
This copy is **only for reading, studying and copying files from**. We never commit from it.

Try it:
```powershell
cd D:\vibe-reference\vibe-compilers
.\build_windows.bat
python run_tests.py
.\mcc.exe --run examples\mini\sample.mc
```
Expected: `Build successful`, `43 / 43 tests passed`, and the program prints `55`.

---

## Part C — Set up GitHub (Member 1 creates; everyone joins)

**Words you need:**
- **Repository (repo):** the project folder on GitHub.
- **Clone:** download the repo to your PC.
- **Commit:** save a snapshot of some files with a message.
- **Push:** upload your commits to GitHub.
- **Pull:** download the others' commits.

**C1. Everyone:** create a free account at https://github.com. Use your real name. Remember the **email** you used.

**C2. Member 1:** on GitHub click **New repository**.
- Name: `vibe-compilers`
- Public or Private: whatever the instructor allows. If private, add the instructor later.
- **Do not** tick "Add a README", ".gitignore" or a licence: the repo must start empty.

Then go to **Settings → Collaborators → Add people** and add Member 2 and Member 3. They must **accept the email invitation**.

**C3. Everyone, on your own PC** (replace the name, email and URL):
```powershell
cd D:\
git clone https://github.com/MEMBER1-USERNAME/vibe-compilers.git
cd D:\vibe-compilers
git config user.name "Your Full Name"
git config user.email "the-email-of-your-github-account@example.com"
```
If Git says **"You appear to have cloned an empty repository"**, that is normal: nothing has been pushed yet.
Now `D:\vibe-compilers` is **your working copy**. Every commit in Part D happens here, from **your own** account. Never commit for someone else, and never change commit dates: the instructor checks the history (§9).

**C4. Rules for every commit:**
1. `git pull` first, always.
2. Copy only **that step's** files from the reference copy.
3. **Study** those files (Part E) until you can explain them.
4. `git add` only those files, `git status` to check, `git commit`, `git push`.
5. One or two steps per day, spread over the weeks. **Not** everything on the last night (§9, §16). **No** commits after the deadline (§16).

If `git push` says **rejected / fetch first**: someone pushed before you. Run `git pull`, then `git push` again.

---

## Part D — The commit steps (in order)

Every step uses this pattern. Run it in **PowerShell**, line by line:
```powershell
cd D:\vibe-compilers
$REF = "D:\vibe-reference\vibe-compilers"
git pull
# ... the step's copy commands ...
git status
# ... the step's git add / git commit / git push ...
```
`$REF` is just a short name for the reference folder. Type it again each time you open a new PowerShell window.

### Suggested split
| Member | Owns (commits, presents, main viva topic) | Rubric weight |
|---|---|---|
| **Member 1** | project setup, error reporting, **lexer**, **parser**, grammar | 10% + 15% |
| **Member 2** | **AST**, **symbol table**, language checker, examples | 10% + 10% |
| **Member 3** | **semantic analyzer**, **TAC**, interpreter, driver, web | 20% + 15% |

Everyone still learns everything (§10: "any team member may be asked to explain any part").

---

### Week 1 — the manual's core (steps 1–11)

**Step 1 — Member 1 — project skeleton** (§8: folder structure, Makefile, README)
```powershell
Copy-Item -Force "$REF\.gitignore", "$REF\.gitattributes", "$REF\README.md", "$REF\Makefile", "$REF\build_windows.bat" .
New-Item -ItemType Directory -Force docs | Out-Null
Copy-Item -Force "$REF\docs\REQUIREMENTS.md", "$REF\docs\ROADMAP.md" docs\
git add .gitignore .gitattributes README.md Makefile build_windows.bat docs
git commit -m "Set up project structure, Makefile, build script and README"
git branch -M main
git push -u origin main
```
Study: what each line of `Makefile` does; why generated files are in `.gitignore` (§8 tip).
Members 2 and 3 can now `git pull` and see the files.

**Step 2 — Member 1 — shared types and error reporting**
```powershell
New-Item -ItemType Directory -Force src | Out-Null
Copy-Item -Recurse -Force "$REF\src\common" src\
git add src/common
git commit -m "Add shared data types and line-numbered error reporting"
git push
```
Study: `src/common/common.h` and `common.c`: `DataType`, `report_error()`, error counters.

**Step 3 — Member 1 — lexer** (§4.1)
```powershell
New-Item -ItemType Directory -Force src, tests\invalid | Out-Null
Copy-Item -Recurse -Force "$REF\src\lexer" src\
Copy-Item -Force "$REF\tests\invalid\lexical_*" tests\invalid\
git add src/lexer tests/invalid
git commit -m "Add Flex lexer for keywords, literals, operators, comments and lexical errors"
git push
```
Study: every rule in `lexer.l`; longest match and rule order; `yylineno`; why `copy_string(yytext)`.
Try (in the reference copy): `.\mcc.exe --tokens examples\mini\sample.mc` and `.\mcc.exe tests\invalid\lexical_01_invalid_characters.mc`.

**Step 4 — Member 1 — parser and grammar** (§4.2, formal CFG for §12)
```powershell
Copy-Item -Recurse -Force "$REF\src\parser" src\
Copy-Item -Force "$REF\docs\GRAMMAR.md" docs\
Copy-Item -Force "$REF\tests\invalid\syntax_*" tests\invalid\
git add src/parser docs/GRAMMAR.md tests/invalid
git commit -m "Add Bison grammar with precedence, dangling-else rule and error recovery"
git push
```
Study: `%left/%right` precedence, `LOWER_THAN_ELSE` (dangling else), `$$ $1 @1`, the `error` rules, `yyerror()`.

**Step 5 — Member 2 — AST** (§4.3)
```powershell
New-Item -ItemType Directory -Force src | Out-Null
Copy-Item -Recurse -Force "$REF\src\ast" src\
git add src/ast
git commit -m "Add AST node definitions, constructors, tree printer and Graphviz output"
git push
```
Study: `ASTNode` fields, the `make_*` constructors, `print_ast()`, why parentheses make no node.

**Step 6 — Member 2 — symbol table** (§4.4)
```powershell
Copy-Item -Recurse -Force "$REF\src\symbol_table" src\
git add src/symbol_table
git commit -m "Add symbol table with nested scopes and shadowing"
git push
```
Study: enter/exit scope, why closed scopes are kept "inactive" (scope violation), `x#2` TAC names.

**Step 7 — Member 2 — language checker** (extra; the parser already calls it)
```powershell
Copy-Item -Recurse -Force "$REF\src\language" src\
git add src/language
git commit -m "Add language checker so one lexer and parser serve MiniLang, C, C++ and Java"
git push
```
Study: the feature table, the bit masks (MiniLang 1, C 2, C++ 4, Java 8), how the "looks like" hint works.

**Step 8 — Member 3 — semantic analyzer** (§4.5)
```powershell
New-Item -ItemType Directory -Force src, tests\invalid | Out-Null
Copy-Item -Recurse -Force "$REF\src\semantic" src\
Copy-Item -Force "$REF\tests\invalid\semantic_*" tests\invalid\
git add src/semantic tests/invalid
git commit -m "Add semantic analyzer for declarations, scopes and type checking"
git push
```
Study: each of the 6 rules from §4.5 and which function detects it; `TYPE_ERROR`; the type rules table.

**Step 9 — Member 3 — Three Address Code** (§4.6)
```powershell
Copy-Item -Recurse -Force "$REF\src\codegen" src\
git add src/codegen
git commit -m "Add Three Address Code generator for expressions, if, if-else, while and print"
git push
```
Study: "places" and temporaries, `ifFalse`/`goto`/labels for `if` and `while`, `(float)` conversions.

**Step 10 — Member 3 — interpreter (runs programs)** (extra, for the terminal)
```powershell
New-Item -ItemType Directory -Force tests\valid | Out-Null
Copy-Item -Recurse -Force "$REF\src\interpreter" src\
Copy-Item -Force "$REF\tests\valid\run_01_*" tests\valid\
Copy-Item -Force "$REF\tests\invalid\runtime_02_*", "$REF\tests\invalid\runtime_03_*" tests\invalid\
git add src/interpreter tests
git commit -m "Add interpreter that runs checked programs, with runtime error checks"
git push
```
Study: `evaluate()`, `execute_statement()`, short-circuit `&&`, the step and output limits.

**Step 11 — Member 3 — driver, test runner, first tests → THE COMPILER BUILDS** (§8 "make builds everything", §15)
```powershell
Copy-Item -Force "$REF\src\main.c" src\
Copy-Item -Force "$REF\run_tests.py" .
New-Item -ItemType Directory -Force examples | Out-Null
Copy-Item -Recurse -Force "$REF\examples\mini" examples\
Copy-Item -Force "$REF\tests\valid\0*" tests\valid\
.\build_windows.bat
python run_tests.py
```
Expected: `Build successful` and **`21 / 21 tests passed`**. Only then:
```powershell
git add src/main.c run_tests.py examples/mini tests/valid
git commit -m "Add compiler driver, test runner, MiniLang examples and valid tests"
git push
```
✅ **Checkpoint:** Members 1 and 2 now `git pull`, run `.\build_windows.bat` and `python run_tests.py` on their own PCs, and see **21 / 21**. Everything the manual requires (§4, §5, §15) is now on GitHub.

---

### Week 2 — extras and documentation (steps 12–17)

**Step 12 — Member 2 — C / C++ / Java examples and their tests**
```powershell
Copy-Item -Recurse -Force "$REF\examples\c", "$REF\examples\cpp", "$REF\examples\java" examples\
Copy-Item -Force "$REF\tests\valid\c_0*", "$REF\tests\valid\cpp_0*", "$REF\tests\valid\java_0*" tests\valid\
Copy-Item -Force "$REF\tests\invalid\lang_*", "$REF\tests\invalid\structure_*" tests\invalid\
Copy-Item -Force "$REF\docs\DECISIONS.md" docs\
python run_tests.py
git add examples tests docs/DECISIONS.md
git commit -m "Add C, C++ and Java examples, language-specific tests and design decisions"
git push
```
Expected: **32 / 32 tests passed**.

**Step 13 — Member 1 — wrong-language and run tests**
```powershell
Copy-Item -Force "$REF\tests\invalid\cross_*", "$REF\tests\invalid\runtime_01_*" tests\invalid\
Copy-Item -Force "$REF\tests\valid\run_02_*", "$REF\tests\valid\run_03_*", "$REF\tests\valid\run_04_*" tests\valid\
python run_tests.py
git add tests
git commit -m "Add tests for code compiled as the wrong language and for program output"
git push
```
Expected: **43 / 43 tests passed** — the full suite.

**Step 14 — Member 3 — web version and XAMPP hosting** (§14 GUI bonus)
```powershell
Copy-Item -Recurse -Force "$REF\web", "$REF\tools" .
Copy-Item -Force "$REF\index.html" .
Copy-Item -Force "$REF\docs\XAMPP.md" docs\
git add web tools index.html docs/XAMPP.md
git commit -m "Add web version with terminal, PHP API for XAMPP and zip packaging"
git push
```
Try: `python web\server.py`, then open http://127.0.0.1:8000 (or use XAMPP, see `docs/XAMPP.md`).

**Steps 15–17 — the report** (§12). Each member **reads** their chapters in `docs/REPORT.md`, checks them against the code, and **writes their own text** where it says `[...]`.

| Step | Member | Chapters of `docs/REPORT.md` | Commit message |
|---|---|---|---|
| 15 | Member 1 | 1 Introduction, 2 Objectives, 3 Language Specification, 4 Architecture, 5 Lexer, 6 Parser; **fill in team names/IDs** in REPORT and README | `Add report chapters 1-6 and team information` |
| 16 | Member 2 | 7 AST, 8 Semantic Analysis, 9 Symbol Table, 10A Extensions | `Add report chapters 7-9 and extensions chapter` |
| 17 | Member 3 | 10 Intermediate Code, 11 Challenges, 12 Testing, 13 Conclusion, 14 References | `Add report chapters 10-14` |

Step 15 copies the report into the repo for the first time:
```powershell
Copy-Item -Force "$REF\docs\REPORT.md", "$REF\docs\PROGRESS.md" docs\
# edit docs\REPORT.md and README.md now (Notepad or VS Code), then:
git add docs/REPORT.md docs/PROGRESS.md README.md
git commit -m "Add report chapters 1-6 and team information"
git push
```
Steps 16 and 17 only **edit** `docs/REPORT.md` (no copying): `git pull`, edit, `git add docs/REPORT.md`, commit, push.
The report must describe **what we built**. Write "Challenges" and "Conclusion" in your own words (§12).

---

### Week 3 — demo, slides, screenshots, viva (steps 18–22)

**Step 18 — everyone — screenshots** (§11)
`docs/screenshots/README.md` lists which screenshots to take and which command to run for each. Split them: Member 1 takes 01–05, Member 2 takes 06–10, Member 3 takes 11–15. Use `Win + Shift + S`. Save into `docs\screenshots\` with the listed names. Each member commits their own:
```powershell
New-Item -ItemType Directory -Force docs\screenshots | Out-Null
Copy-Item -Force "$REF\docs\screenshots\README.md" docs\screenshots\
git add docs/screenshots
git commit -m "Add screenshots of build, tests and error handling"
git push
```

**Step 19 — everyone — presentation slides** (§13). Must cover:
- project overview and language;
- the pipeline diagram (report chapter 4);
- each phase (each member presents the phases they own);
- a **live demo** of one valid and one invalid program;
- lexical, syntax and semantic errors;
- TAC output;
- challenges and lessons learned.

Put the slides file (PDF or PPTX) in `docs/` and commit it. (Claude can draft the slides; ask "make the presentation slides".)

**Step 20 — Member 1 — demo guide and viva notes**
```powershell
Copy-Item -Force "$REF\docs\DEMO.md", "$REF\docs\VIVA_PREP.md", "$REF\docs\GIT_PLAN.md" docs\
git add docs
git commit -m "Add demo script and viva preparation notes"
git push
```

**Step 21 — everyone — final check** (§11 "complete, buildable source")
One member clones the repo into a **new, empty** folder and runs the build and the tests there:
```powershell
cd D:\
git clone https://github.com/MEMBER1-USERNAME/vibe-compilers.git final-check
cd D:\final-check
.\build_windows.bat
python run_tests.py
```
It must say `43 / 43 tests passed`. Check `git log --oneline` too: commits from all three of us, over several days.

**Step 22 — submit** (§11, before the deadline, §16): the GitHub link, the report (`docs/REPORT.md`, or exported to PDF/Word if the instructor wants a file), the slides, the screenshots, the sample inputs and outputs (`tests/` and `examples/`), and the build and run instructions (`README.md`). A video is optional.

---

## Part E — How to study each part (for the viva, §10)

For every step you commit:
1. Open the file in VS Code or Notepad++. Read the comment at the top, then every function.
2. Read that topic in `docs/VIVA_PREP.md` and the matching chapter in `docs/REPORT.md`.
3. Run it on the reference copy and connect the output to the code:

| Topic | Command (in `D:\vibe-reference\vibe-compilers`) |
|---|---|
| Lexer | `.\mcc.exe --tokens examples\mini\sample.mc` |
| Lexical errors | `.\mcc.exe tests\invalid\lexical_01_invalid_characters.mc` |
| Parser errors + recovery | `.\mcc.exe tests\invalid\syntax_02_bad_condition.mc` |
| AST + symbol table + TAC | `.\mcc.exe examples\mini\scopes.mc` |
| Semantic errors | `.\mcc.exe examples\mini\errors.mc` |
| Running a program | `.\mcc.exe --run examples\cpp\grades.cpp` |
| Wrong language | `.\mcc.exe --lang cpp examples\c\sample.c` |

4. **Change something small** and see what happens (in the reference copy, not the repo). For example, remove `%left STAR SLASH PERCENT` from `parser.y`, rebuild, and watch Bison report conflicts. Then undo it.
5. Explain your part out loud to the other two members. Then swap parts (§10: anyone can be asked about anything).
6. In Claude, type `explain lexer`, `explain parser`, `explain symbol table` and so on for a guided walkthrough with a quiz.

---

## Part F — Quick reference

| I want to... | Command (PowerShell, in the project folder) |
|---|---|
| build | `.\build_windows.bat` (or `make` / `mingw32-make`) |
| run all tests | `python run_tests.py` |
| compile one program | `.\mcc.exe examples\mini\sample.mc` |
| compile and run | `.\mcc.exe --run examples\java\Sample.java` |
| choose the language | `.\mcc.exe --lang cpp myprogram.txt` |
| start the web page (Python) | `python web\server.py` → http://127.0.0.1:8000 |
| use the web page online | https://vibe-compilers.onrender.com (deployed with `Dockerfile` + `render.yaml`) |
| make a new zip | `make dist` (or `python tools\make_zip.py`) |
| see what changed | `git status` |
| get the others' work | `git pull` |
| see the history | `git log --oneline` |

| Git problem | Fix |
|---|---|
| `Author identity unknown` | run the two `git config` lines from C3 |
| `rejected ... fetch first` | `git pull`, then `git push` |
| `src refspec main does not match any` | you have not committed anything yet, or forgot `git branch -M main` (step 1) |
| `Permission denied` on push | Member 1 has not added you as a collaborator, or you did not accept the invitation |
| `untracked working tree files would be overwritten` | you copied files from a later step too early: delete those files and `git pull` again |
| GitHub asks for a password | sign in through the browser window Git opens (GitHub does not accept account passwords in the terminal) |
