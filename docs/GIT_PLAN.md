# Git and GitHub Plan

The rules from the manual that the plan follows:
- **One shared repository**, with commits from **every** member (§9).
- **Regular** commits throughout the project, not one big commit at the end (§9, §16).
- **Meaningful** commit messages that describe the change (§9, §17).
- **No commits after the deadline**: they count as late work (§16).
- Each member commits from **their own** GitHub account. Never commit for someone else, and never change commit dates.

Not committed (listed in `.gitignore`): generated build files (`build/`, `mcc.exe`), test outputs (`tests/output/`), the zip (`dist/`), local tool settings, and our AI prompt files (`master_prompt*`). Anyone can recreate the build and the zip with `make` / `.\build_windows.bat` and `make dist`.
