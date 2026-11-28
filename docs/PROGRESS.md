# Progress

_Last updated: 2026-11-26_

## Status: all required modules + multi-language extension + web version complete and tested

| Phase | State |
|---|---|
| Manual analysed → `docs/REQUIREMENTS.md` | done |
| Lexer, parser, AST, symbol table, semantic analyzer, TAC generator (MiniLang = manual §5) | done |
| Extension: C, C++, Java through the same lexer/parser, limited to manual §5 (no headers, no main/class); language checker with "looks like" hint | done |
| Web version "Vibe Compilers" with output terminal: Python (`make web`) or XAMPP (`docs/XAMPP.md`, zip via `make dist`) | Python: tested in a browser; XAMPP/PHP: not tested here (no PHP on this PC) |
| Run programs: `mcc --run` (interpreter for the checked AST) | done |
| Build: `make`, `build_windows.bat`; Makefile also targets Linux | done (Linux not tested here) |
| Tests: 43 programs with expected output, `make test` | 43 / 43 pass |
| README, REPORT (incl. chapter 10A), GRAMMAR, DECISIONS, DEMO, VIVA_PREP, GIT_PLAN | done |
| Bonus: GUI (web), unary minus, Graphviz `--dot`, improved error hints | done |

## Still to do (team)
- Ask the instructor whether the extra C/C++/Java modes are acceptable as bonus work (manual §3 fixes the language; MiniLang mode implements it unchanged).
- Fill in team names / IDs in `README.md` and `docs/REPORT.md`; personalise Challenges and Conclusion.
- Create the GitHub repo and commit in stages by all three members (`docs/GIT_PLAN.md`).
- Take the screenshots listed in `docs/screenshots/README.md`.
- Presentation slides (manual §11, §13) — not made yet.
- Study each module; practise with `docs/VIVA_PREP.md` and `docs/DEMO.md`.

## Environment used
Windows 11 · gcc 16.2.0 (MinGW-w64) · win_flex 2.6.4 · win_bison 3.8.2 · GNU Make 3.81 · Python 3.13.
The older `flex 2.5.35` / `bison 2.4.2` on this PC are too old (Bison ≥ 3.6 is required); use `win_flex` / `win_bison`.
