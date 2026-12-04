"""
tools/make_zip.py - packs the whole project into dist/vibe-compilers.zip

    python tools/make_zip.py        (or: make dist)

Everything inside the zip is in one folder, vibe-compilers/, so extracting
the zip into C:\\xampp\\htdocs\\ gives C:\\xampp\\htdocs\\vibe-compilers\\.

Included : all source code, tests, examples, docs, the web page, the PHP API,
           and the BUILT compiler (mcc.exe / mcc), so XAMPP can run it
           without Flex / Bison / GCC installed.
Left out : generated build files, test outputs, the dist folder itself,
           local tool settings and our AI prompt files.
"""
import os
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIST = os.path.join(ROOT, "dist")
ZIP_PATH = os.path.join(DIST, "vibe-compilers.zip")
TOP_FOLDER = "vibe-compilers"

SKIP_FOLDERS = {"build", "dist", ".claude", ".git", "__pycache__", ".vscode"}
SKIP_PATHS = {os.path.join("tests", "output")}


def skip_file(relative_path):
    name = os.path.basename(relative_path)
    if name.startswith("master_prompt"):
        return True                      # our AI prompts, not part of the project
    if os.path.dirname(relative_path) == "" and name.endswith((".dot", ".tac")):
        return True                      # files made while trying the compiler
    return False


def main():
    compiler = "mcc.exe" if os.name == "nt" else "mcc"
    if not os.path.exists(os.path.join(ROOT, compiler)):
        print("%s not found - build it first with: make" % compiler)
        return 1

    os.makedirs(DIST, exist_ok=True)
    count = 0
    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED) as archive:
        for folder, sub_folders, files in os.walk(ROOT):
            relative_folder = os.path.relpath(folder, ROOT)
            # do not walk into folders we skip
            sub_folders[:] = sorted(d for d in sub_folders
                                    if d not in SKIP_FOLDERS
                                    and os.path.normpath(os.path.join(relative_folder, d)) not in SKIP_PATHS)
            for file_name in sorted(files):
                relative_path = os.path.normpath(os.path.join(relative_folder, file_name))
                if skip_file(relative_path):
                    continue
                archive_name = TOP_FOLDER + "/" + relative_path.replace(os.sep, "/")
                archive.write(os.path.join(folder, file_name), archive_name)
                count += 1

    size_kb = os.path.getsize(ZIP_PATH) / 1024
    print("Wrote %s  (%d files, %.0f KB)" % (os.path.relpath(ZIP_PATH, ROOT), count, size_kb))
    return 0


if __name__ == "__main__":
    sys.exit(main())
