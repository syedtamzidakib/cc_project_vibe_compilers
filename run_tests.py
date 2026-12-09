"""
run_tests.py - runs every test program and compares the output with the expected output.

    python run_tests.py            run all tests (or: make test)
    python run_tests.py --update   re-create the .expected files from the current output
                                   (only after checking by hand that the new output is right!)

Layout:
    tests/valid/NAME.ext       programs that must compile        (exit code 0)
    tests/invalid/NAME.ext     programs that must be rejected    (exit code 1)
    tests/*/NAME.expected      the output we expect, checked by hand
    tests/output/NAME.out      the actual output of the last run (generated)

The language comes from the extension (.mc MiniLang, .c C, .cpp C++, .java Java),
unless the first line says otherwise, e.g.   // test-lang: cpp
(used by the tests that compile a program as the WRONG language on purpose).

If tests/*/NAME.input exists, it is given to the program as its input
(what read / scanf / cin / sc.nextInt() read). Otherwise the input is empty.
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
COMPILER = os.path.join(ROOT, "mcc.exe" if os.name == "nt" else "mcc")
OUTPUT_DIR = os.path.join(ROOT, "tests", "output")


EXTENSIONS = (".mc", ".c", ".cpp", ".java")


def read_first_line(program_path):
    with open(os.path.join(ROOT, program_path)) as f:
        return f.readline()


def run_compiler(program_path):
    """Run the compiler on one program; return (exit code, output text).

    The first line of a test may contain
        test-lang: X   compile as language X (for the wrong-language tests)
        test-run       also run the program (mcc --run) and check its output
    """
    command = [COMPILER]
    first_line = read_first_line(program_path)
    if "test-lang:" in first_line:
        command += ["--lang", first_line.split("test-lang:")[1].split()[0]]
    if "test-run" in first_line:
        command.append("--run")
    command.append(program_path)

    input_file = os.path.join(ROOT, os.path.splitext(program_path)[0] + ".input")
    program_input = ""
    if os.path.exists(input_file):
        with open(input_file) as f:
            program_input = f.read()

    result = subprocess.run(command, cwd=ROOT, input=program_input,
                            capture_output=True, text=True)
    # Same line endings on Windows and Linux, so the comparison is fair.
    output = (result.stdout + result.stderr).replace("\r\n", "\n")
    return result.returncode, output


def main():
    update = "--update" in sys.argv

    if not os.path.exists(COMPILER):
        print("Compiler not found - build it first with: make")
        return 1
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    passed = 0
    failed = []

    for folder, expected_exit in (("valid", 0), ("invalid", 1)):
        folder_path = os.path.join(ROOT, "tests", folder)
        for file_name in sorted(os.listdir(folder_path)):
            name, extension = os.path.splitext(file_name)
            if extension not in EXTENSIONS:
                continue
            program = "tests/" + folder + "/" + file_name   # relative path, same on every OS
            # runtime_* tests compile fine but fail while running: exit code 3
            wanted_exit = 3 if name.startswith("runtime_") else expected_exit
            expected_file = os.path.join(folder_path, name + ".expected")

            exit_code, output = run_compiler(program)

            with open(os.path.join(OUTPUT_DIR, name + ".out"), "w", newline="\n") as f:
                f.write(output)

            if update:
                with open(expected_file, "w", newline="\n") as f:
                    f.write(output)

            if not os.path.exists(expected_file):
                problem = "no .expected file"
            else:
                with open(expected_file) as f:
                    expected = f.read()
                if exit_code != wanted_exit:
                    problem = "exit code %d, expected %d" % (exit_code, wanted_exit)
                elif output != expected:
                    problem = "output differs from " + name + ".expected"
                else:
                    problem = None

            if problem is None:
                passed += 1
                print("PASS  %-8s %s" % (folder, name))
            else:
                failed.append(name)
                print("FAIL  %-8s %s  (%s)" % (folder, name, problem))

    total = passed + len(failed)
    print()
    print("%d / %d tests passed." % (passed, total))
    if failed:
        print("Failed: " + ", ".join(failed))
        print("Compare tests/output/NAME.out with the .expected file to see the difference.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
