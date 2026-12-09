"""
web/server.py - the web version of the compiler.

    python web/server.py          then open  http://127.0.0.1:8000

Vibe Compilers - web version.
It serves the page in web/public/ and, when the user presses Run,
runs OUR compiler (mcc / mcc.exe, built with `make`) on the code with
--run, gives it the text of the page's Input box as its input, and sends
the result back as JSON: errors, tokens, AST, symbol table, TAC and the
program's output (shown in the page's terminal).
The web page does not compile anything itself: the C compiler built
from Flex + Bison does all the work.

    GET  /                the page (web/public/index.html, style.css, app.js)
    GET  /api/examples    the example programs of examples/<language>/
    POST /api/compile     {"language": "c", "code": "...", "input": "..."}

Only the Python standard library is used - nothing to install.
On your own PC it listens only on 127.0.0.1. On Render (see Dockerfile)
the environment variables HOST=0.0.0.0 and PORT make it reachable online.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

WEB_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(WEB_DIR)
STATIC_DIR = os.path.join(WEB_DIR, "public")
EXAMPLES_DIR = os.path.join(ROOT, "examples")
COMPILER = os.path.join(ROOT, "mcc.exe" if os.name == "nt" else "mcc")
HOST = os.environ.get("HOST", "127.0.0.1")   # 0.0.0.0 on Render, so others can reach it
PORT = int(os.environ.get("PORT", "8000"))   # Render tells us the port in PORT

# language id -> (file extension, folder in examples/)
LANGUAGES = {
    "mini": (".mc", "mini"),
    "c": (".c", "c"),
    "cpp": (".cpp", "cpp"),
    "java": (".java", "java"),
}
MAX_CODE_SIZE = 100_000   # characters
MAX_INPUT_SIZE = 20_000   # characters of program input

CONTENT_TYPES = {".html": "text/html", ".css": "text/css", ".js": "application/javascript",
                 ".svg": "image/svg+xml"}

# ---------------------------------------------------------------------------
# Turning the compiler's text output into JSON for the page
# ---------------------------------------------------------------------------

HEADER_RE = re.compile(r"^========== (.+) ==========$")
ERROR_RE = re.compile(r"^Line (\d+): (\w+) error: (.*)$")
TOKEN_RE = re.compile(r"^  line (\d+)\s+(\S+)\s+(.*)$")
OUTPUT_START = "========== PROGRAM OUTPUT =========="
OUTPUT_END = "========== END OF OUTPUT =========="
SYMBOL_RE = re.compile(r"^(\S+)\s+(\S+)\s+(global|block #\d+)\s+(\d+)\s+(\d+)\s+(\S+)$")


def split_sections(output):
    """{"LEXICAL AND SYNTAX ANALYSIS": [lines], "ABSTRACT SYNTAX TREE": [...], ...}"""
    sections = {}
    current = None
    for line in output.splitlines():
        match = HEADER_RE.match(line)
        if match:
            current = match.group(1)
            sections[current] = []
        elif current is not None:
            sections[current].append(line)
    return sections


def cut_program_output(output):
    """Split the compiler's output into (compiler messages, program output, run status).

    The program's own output is taken out first, so that a program printing
    something like "Line 3: Syntax error" is not mistaken for a compiler error.
    """
    lines = output.split("\n")
    if OUTPUT_START not in lines or OUTPUT_END not in lines:
        return output, None, None
    start = lines.index(OUTPUT_START)
    end = len(lines) - 1 - lines[::-1].index(OUTPUT_END)   # the LAST end marker
    program_output = "\n".join(lines[start + 1:end])
    status = lines[end + 1] if end + 1 < len(lines) else ""
    compiler_messages = "\n".join(lines[:start])
    return compiler_messages, program_output, status


def parse_output(raw_output, exit_code):
    output, program_output, run_status = cut_program_output(raw_output)
    sections = split_sections(output)
    result = {
        "success": exit_code in (0, 3),     # 3 = compiled, but a runtime error happened
        "program_output": program_output,   # None if the program was not run
        "run_status": run_status,           # "Program finished normally." / "Runtime error at ..."
        "runtime_error": exit_code == 3,
        "errors": [],
        "hint": None,
        "summary": "",
        "tokens": [],
        "ast": "",
        "symbols": [],
        "tac": "",
        "raw": raw_output,
    }

    for line in output.splitlines():
        error = ERROR_RE.match(line)
        if error:
            result["errors"].append({"line": int(error.group(1)),
                                     "phase": error.group(2).lower(),
                                     "message": error.group(3)})
        elif line.startswith("Hint: "):
            result["hint"] = line[len("Hint: "):]
        elif line.startswith("Compilation "):
            result["summary"] = line

    result["errors"].sort(key=lambda e: e["line"])

    for line in sections.get("LEXICAL AND SYNTAX ANALYSIS", []):
        token = TOKEN_RE.match(line)
        if token:
            result["tokens"].append({"line": int(token.group(1)), "type": token.group(2),
                                     "text": token.group(3)})

    ast_lines = [l for l in sections.get("ABSTRACT SYNTAX TREE", []) if l.strip()
                 and not l.startswith("(AST also")]
    result["ast"] = "\n".join(ast_lines)

    for line in sections.get("SYMBOL TABLE", []):
        symbol = SYMBOL_RE.match(line.strip())
        if symbol and symbol.group(1) != "Name":
            result["symbols"].append({"name": symbol.group(1), "type": symbol.group(2),
                                      "scope": symbol.group(3), "level": int(symbol.group(4)),
                                      "line": int(symbol.group(5)), "tac_name": symbol.group(6)})

    tac_lines = []
    for line in sections.get("THREE ADDRESS CODE", []):
        if line.startswith("Compilation") or line.startswith("(TAC also"):
            break
        tac_lines.append(line)
    result["tac"] = "\n".join(tac_lines).strip("\n")
    return result


def compile_code(language, code, program_input):
    """Save the code to a temporary file, run mcc on it, return the parsed result.

    program_input is what the program reads (read / scanf / cin / sc.nextInt()).
    It is always passed, even when empty, so the program never waits for
    input that will not come.
    """
    extension = LANGUAGES[language][0]
    folder = tempfile.mkdtemp(prefix="mcc_")
    try:
        source = os.path.join(folder, "program" + extension)
        with open(source, "w", encoding="utf-8", newline="\n") as f:
            f.write(code)
        completed = subprocess.run([COMPILER, "--lang", language, "--tokens", "--run", source],
                                   input=program_input, capture_output=True, text=True,
                                   timeout=10)
        output = (completed.stdout + completed.stderr).replace("\r\n", "\n")
        return parse_output(output, completed.returncode)
    except subprocess.TimeoutExpired:
        return {"success": False, "errors": [{"line": 0, "phase": "internal",
                "message": "the compiler took longer than 10 seconds"}],
                "hint": None, "summary": "Compilation stopped.", "tokens": [], "ast": "",
                "symbols": [], "tac": "", "raw": "", "program_output": None,
                "run_status": None, "runtime_error": False}
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def load_examples():
    """All programs in examples/<language>/, for the example menu."""
    examples = {}
    for language, (extension, folder) in LANGUAGES.items():
        examples[language] = []
        folder_path = os.path.join(EXAMPLES_DIR, folder)
        if not os.path.isdir(folder_path):
            continue
        for file_name in sorted(os.listdir(folder_path)):
            if file_name.endswith(extension):
                with open(os.path.join(folder_path, file_name), encoding="utf-8") as f:
                    example = {"name": file_name, "code": f.read()}
                # an example that reads input may come with NAME.input: sample input for the Input box
                input_path = os.path.join(folder_path, os.path.splitext(file_name)[0] + ".input")
                if os.path.exists(input_path):
                    with open(input_path, encoding="utf-8") as f:
                        example["input"] = f.read()
                examples[language].append(example)
    return examples

# ---------------------------------------------------------------------------
# The web server
# ---------------------------------------------------------------------------


class Handler(BaseHTTPRequestHandler):
    def send_json(self, data, status=200):
        body = json.dumps(data).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        path = self.path.split("?")[0]   # ignore anything after ? in the address
        if path == "/api/examples":
            self.send_json(load_examples())
            return

        # static files: "/" -> index.html, "/app.js" -> web/public/app.js
        relative = "index.html" if path in ("/", "/index.html") else path.lstrip("/")
        file_path = os.path.normpath(os.path.join(STATIC_DIR, relative))
        if not file_path.startswith(STATIC_DIR) or not os.path.isfile(file_path):
            self.send_error(404)
            return
        with open(file_path, "rb") as f:
            body = f.read()
        self.send_response(200)
        content_type = CONTENT_TYPES.get(os.path.splitext(file_path)[1], "application/octet-stream")
        self.send_header("Content-Type", content_type + "; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        if self.path.split("?")[0] != "/api/compile":
            self.send_error(404)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            request = json.loads(self.rfile.read(length).decode("utf-8"))
            language = request.get("language")
            code = request.get("code", "")
            program_input = request.get("input", "")
        except (ValueError, AttributeError):   # not JSON, or not a JSON object
            self.send_json({"error": "bad request"}, 400)
            return

        if not all(isinstance(value, str) for value in (code, language, program_input)):
            self.send_json({"error": "language, code and input must be text"}, 400)
            return
        if language not in LANGUAGES:
            self.send_json({"error": "unknown language"}, 400)
            return
        if len(code) > MAX_CODE_SIZE:
            self.send_json({"error": "program too large"}, 400)
            return
        if len(program_input) > MAX_INPUT_SIZE:
            self.send_json({"error": "input too large"}, 400)
            return
        self.send_json(compile_code(language, code, program_input))

    def log_message(self, format, *args):
        pass   # keep the terminal quiet


def main():
    if not os.path.exists(COMPILER):
        print("The compiler is not built yet. Run  make  (or .\\build_windows.bat) first.")
        sys.exit(1)
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    print("Vibe Compilers web version running at  http://%s:%d"
          % ("127.0.0.1" if HOST == "0.0.0.0" else HOST, PORT), flush=True)
    print("Press Ctrl+C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")


if __name__ == "__main__":
    main()
