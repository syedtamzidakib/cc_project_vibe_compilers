/*
 * app.js - the web page of Vibe Compilers.
 *
 * The page only shows things. Compiling and running is done by OUR
 * compiler (mcc --run): the page sends the code and the text of the Input
 * box to web/server.py, which runs mcc and returns its results as JSON
 * (errors, tokens, AST, symbol table, TAC, and the program's output for
 * the terminal).
 */

const LANGUAGES = {
  mini: { name: "MiniLang", file: "program.mc" },
  c:    { name: "C",        file: "program.c" },
  cpp:  { name: "C++",      file: "program.cpp" },
  java: { name: "Java",     file: "Main.java" },
};

const LINE_HEIGHT = 21;   // must match --line-height in style.css
const EDITOR_PADDING = 12;

const $ = (id) => document.getElementById(id);
const codeBox = $("code");
const highlightBox = $("highlight");
const gutter = $("gutter");
const lineMarks = $("line-marks");
const inputBox = $("program-input");   // what the program reads (its standard input)

let currentLanguage = "mini";
let examples = {};
let errorLines = new Set();

// ------------------------------------------------------------------
// Small helpers
// ------------------------------------------------------------------

function escapeHtml(text) {
  return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function element(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

// ------------------------------------------------------------------
// Syntax colouring for the editor (display only - the real lexer is in C)
// ------------------------------------------------------------------

const KEYWORDS = new Set(["if", "else", "while", "true", "false", "return", "main", "public",
  "class", "static", "void", "using", "namespace", "std", "import", "new"]);
const TYPES = new Set(["int", "float", "bool", "double", "boolean", "String", "Scanner"]);
const IO_WORDS = new Set(["print", "printf", "cout", "endl", "System", "out", "println",
  "read", "scanf", "cin", "in", "nextInt", "nextDouble", "nextBoolean"]);

const TOKEN_PATTERN = /(\/\/[^\n]*|\/\*[\s\S]*?\*\/)|(^[ \t]*#[^\n]*)|("(?:[^"\\\n]|\\.)*")|(\b\d+(?:\.\d+)?\b)|(\b[A-Za-z_]\w*\b)/gm;

function colourCode(code) {
  let html = "";
  let last = 0;
  code.replace(TOKEN_PATTERN, (match, comment, preprocessor, string, number, word, offset) => {
    html += escapeHtml(code.slice(last, offset));
    let cls = "";
    if (comment) cls = "tok-comment";
    else if (preprocessor) cls = "tok-pre";
    else if (string) cls = "tok-string";
    else if (number) cls = "tok-number";
    else if (TYPES.has(word)) cls = "tok-type";
    else if (KEYWORDS.has(word)) cls = "tok-keyword";
    else if (IO_WORDS.has(word)) cls = "tok-io";
    html += cls ? `<span class="${cls}">${escapeHtml(match)}</span>` : escapeHtml(match);
    last = offset + match.length;
    return match;
  });
  html += escapeHtml(code.slice(last));
  // an extra line so the <pre> is as tall as the textarea when the code ends with "\n"
  return html + "\n ";
}

function refreshEditor() {
  const code = codeBox.value;
  highlightBox.innerHTML = colourCode(code);

  const lineCount = code.split("\n").length;
  let numbers = "";
  for (let i = 1; i <= lineCount; i++) {
    numbers += `<div${errorLines.has(i) ? ' class="error-line"' : ""}>${i}</div>`;
  }
  gutter.innerHTML = numbers;

  lineMarks.innerHTML = "";
  errorLines.forEach((line) => {
    const mark = element("div");
    mark.style.top = `${EDITOR_PADDING + (line - 1) * LINE_HEIGHT}px`;
    lineMarks.appendChild(mark);
  });
  syncScroll();
}

function syncScroll() {
  highlightBox.scrollTop = codeBox.scrollTop;
  highlightBox.scrollLeft = codeBox.scrollLeft;
  gutter.scrollTop = codeBox.scrollTop;
  lineMarks.style.transform = `translateY(${-codeBox.scrollTop}px)`;
}

function updateCursorPosition() {
  const before = codeBox.value.slice(0, codeBox.selectionStart).split("\n");
  $("status-position").textContent = `Ln ${before.length}, Col ${before[before.length - 1].length + 1}`;
}

function jumpToLine(line) {
  const lines = codeBox.value.split("\n");
  if (line < 1 || line > lines.length) return;
  let start = 0;
  for (let i = 0; i < line - 1; i++) start += lines[i].length + 1;
  codeBox.focus();
  codeBox.setSelectionRange(start, start + lines[line - 1].length);
  codeBox.scrollTop = Math.max(0, (line - 1) * LINE_HEIGHT - codeBox.clientHeight / 3);
  syncScroll();
  updateCursorPosition();
}

// ------------------------------------------------------------------
// Language and examples
// ------------------------------------------------------------------

function setLanguage(language) {
  currentLanguage = language;
  document.querySelectorAll("#language-buttons button").forEach((button) => {
    button.setAttribute("aria-checked", button.dataset.lang === language ? "true" : "false");
  });
  $("file-name").textContent = LANGUAGES[language].file;
  $("status-language").textContent = LANGUAGES[language].name;
  localStorage.setItem("mcc.language", language);
}

async function loadExamples() {
  // a relative URL, so the page works on this PC (http://127.0.0.1:8000/) and on Render alike
  const response = await fetch("api/examples");
  examples = await response.json();
  const select = $("example-select");
  for (const [language, list] of Object.entries(examples)) {
    if (list.length === 0) continue;
    const group = element("optgroup");
    group.label = LANGUAGES[language].name;
    list.forEach((example, index) => {
      const option = element("option", "", example.name);
      option.value = `${language}:${index}`;
      group.appendChild(option);
    });
    select.appendChild(group);
  }
}

function loadExample(value) {
  if (!value) return;
  const [language, index] = value.split(":");
  setLanguage(language);
  const example = examples[language][Number(index)];
  codeBox.value = example.code;
  inputBox.value = example.input || "";   // examples that read input come with sample input
  saveCode();
  errorLines = new Set();
  codeBox.setSelectionRange(0, 0);
  codeBox.scrollTop = 0;
  refreshEditor();
  updateCursorPosition();
  compile();
}

function saveCode() {
  localStorage.setItem("mcc.code", codeBox.value);
  localStorage.setItem("mcc.input", inputBox.value);
}

// ------------------------------------------------------------------
// Terminal (the program's output)
// ------------------------------------------------------------------

const terminal = $("terminal");

function terminalLine(text, className) {
  const span = element("span", className || "", text);
  terminal.append(span);
}

function setTerminalState(text, className) {
  const state = $("terminal-state");
  state.textContent = text;
  state.className = `terminal-state ${className || ""}`;
}

/* Shown while the server compiles and runs the program. */
function showTerminalRunning() {
  terminal.replaceChildren();
  const file = LANGUAGES[currentLanguage].file;
  terminalLine("$ ", "prompt");
  terminalLine(`mcc --lang ${currentLanguage} --run ${file}\n`, "command");
  terminalLine("Compiling…\n", "note-muted");
  setTerminalState("running…");
}

function showTerminalResult(result) {
  terminal.replaceChildren();
  const file = LANGUAGES[currentLanguage].file;
  terminalLine("$ ", "prompt");
  terminalLine(`mcc --lang ${currentLanguage} --run ${file}\n`, "command");

  if (!result.success) {
    const count = result.errors.length;
    terminalLine(`Build failed: ${count} error(s). The program was not run - see the Problems tab.\n`, "note-error");
    setTerminalState("build failed", "failed");
    return;
  }

  const output = result.program_output || "";
  if (output.length === 0) {
    terminalLine("(the program printed nothing)\n", "note-muted");
  } else {
    terminalLine(output.endsWith("\n") ? output : output + "\n");
  }

  if (result.runtime_error) {
    terminalLine(`\n${result.run_status}\n`, "note-error");
    setTerminalState("runtime error", "failed");
  } else {
    terminalLine("\n[Process finished normally]\n", "note-ok");
    setTerminalState("finished", "ok");
  }
}

// ------------------------------------------------------------------
// Compiling
// ------------------------------------------------------------------

async function compile() {
  const button = $("compile-button");
  button.disabled = true;
  showTerminalRunning();
  $("status-result").textContent = "Compiling…";
  $("status-result").className = "status-result";
  try {
    const response = await fetch("api/compile", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ language: currentLanguage, code: codeBox.value, input: inputBox.value }),
    });
    // If something went wrong the server (or Render, while it is waking up) may send
    // an HTML page instead of JSON: show the start of it, so the problem can be found.
    const text = await response.text();
    let result;
    try {
      result = JSON.parse(text);
    } catch (parseError) {
      throw new Error(`the server did not answer with JSON (HTTP ${response.status}): ${text.slice(0, 300)}`);
    }
    if (result.error) throw new Error(result.error);
    showResult(result);
  } catch (error) {
    showResult({
      success: false, hint: null, summary: "Could not reach the compiler server.",
      errors: [{ line: 0, phase: "internal", message: String(error.message || error) }],
      tokens: [], ast: "", symbols: [], tac: "", raw: "",
      program_output: null, run_status: null, runtime_error: false,
    });
  } finally {
    button.disabled = false;
  }
}

function showResult(result) {
  errorLines = new Set(result.errors.filter((e) => e.line > 0).map((e) => e.line));
  refreshEditor();
  showPipeline(result);
  showProblems(result);
  showTokens(result.tokens);
  showAst(result.ast);
  showSymbols(result.symbols);
  showTac(result.tac);
  showTerminalResult(result);
  $("tab-console").replaceChildren(element("pre", "raw", result.raw || "(no output)"));

  const count = $("problem-count");
  count.textContent = result.errors.length;
  count.classList.toggle("has-errors", result.errors.length > 0);

  const status = $("status-result");
  if (result.runtime_error) {
    status.textContent = "Compiled, but a runtime error happened";
    status.className = "status-result failed";
  } else {
    status.textContent = result.success ? "Compiled and ran successfully" : `${result.errors.length} problem(s)`;
    status.className = `status-result ${result.success ? "ok" : "failed"}`;
  }

  if (!result.success) selectTab("problems");
}

/* Colour the 5 pipeline stages: ok, failed, or skipped. */
function showPipeline(result) {
  const phases = new Set(result.errors.map((e) => e.phase));
  const firstPassFailed = phases.has("lexical") || phases.has("syntax") || phases.has("language")
    || phases.has("internal");
  const state = {
    lexical: phases.has("lexical") ? "failed" : "ok",
    syntax: phases.has("syntax") ? "failed" : "ok",
    language: phases.has("language") ? "failed" : "ok",
    semantic: firstPassFailed ? "skipped" : (phases.has("semantic") ? "failed" : "ok"),
    tac: result.success ? "ok" : "skipped",
    run: !result.success ? "skipped" : (result.runtime_error ? "failed" : "ok"),
  };
  if (phases.has("internal")) { state.lexical = state.syntax = state.language = "skipped"; }
  document.querySelectorAll(".stage").forEach((stage) => {
    stage.className = `stage ${state[stage.dataset.stage]}`;
  });
}

function showProblems(result) {
  const box = $("tab-problems");
  box.replaceChildren();

  if (result.success) {
    const banner = element("div", "banner success");
    banner.append(element("span", "icon", "✓"));
    const text = element("div");
    text.append(element("strong", "", `Compiled successfully as ${LANGUAGES[currentLanguage].name}`));
    text.append(element("span", "", result.runtime_error
      ? "All compiler phases passed, but the program stopped with a runtime error - see the terminal."
      : "All phases passed. The program's output is in the terminal; the Three Address Code is in the TAC tab."));
    const stats = element("div", "stats");
    const tacCount = result.tac.split("\n").filter((l) => l.trim() && !/:$/.test(l.trim())).length;
    [[result.tokens.length, "tokens"], [result.symbols.length, "variables"],
     [tacCount, "TAC instructions"]].forEach(([value, label]) => {
      const stat = element("div", "stat");
      stat.append(element("b", "", String(value)), element("span", "", label));
      stats.append(stat);
    });
    text.append(stats);
    banner.append(text);
    box.append(banner);
    return;
  }

  const failure = element("div", "banner failure");
  failure.append(element("span", "icon", "✕"));
  const failureText = element("div");
  failureText.append(element("strong", "", "Compilation failed"));
  failureText.append(element("span", "", (result.summary || "").replace(/^Compilation failed:\s*/, "")));
  failure.append(failureText);
  box.append(failure);

  if (result.hint) {
    const hint = element("div", "banner hint");
    hint.append(element("span", "icon", "💡"));
    hint.append(element("div", "", result.hint.charAt(0).toUpperCase() + result.hint.slice(1)));
    box.append(hint);
  }

  result.errors.forEach((error) => {
    const row = element("button", "problem");
    row.type = "button";
    row.append(element("span", "where", error.line > 0 ? `Ln ${error.line}` : ""));
    row.append(element("span", `badge ${error.phase}`, error.phase));
    row.append(element("span", "", error.message));
    row.addEventListener("click", () => jumpToLine(error.line));
    box.append(row);
  });
}

function showTokens(tokens) {
  const box = $("tab-tokens");
  if (tokens.length === 0) {
    box.replaceChildren(element("p", "empty", "No tokens."));
    return;
  }
  const table = element("table");
  table.innerHTML = "<thead><tr><th>#</th><th>Line</th><th>Token</th><th>Lexeme</th></tr></thead>";
  const body = element("tbody");
  tokens.forEach((token, index) => {
    const row = element("tr");
    row.append(element("td", "mono", String(index + 1)), element("td", "mono", String(token.line)));
    const type = element("td");
    type.append(element("span", "type-pill", token.type));
    row.append(type, element("td", "mono", token.text));
    body.append(row);
  });
  table.append(body);
  box.replaceChildren(table);
}

/* The compiler prints the AST as indented text (2 spaces per level); rebuild it as a tree. */
function showAst(text) {
  const box = $("tab-ast");
  if (!text.trim()) {
    box.replaceChildren(element("p", "empty", "No AST (the program has lexical, syntax or language errors)."));
    return;
  }
  const root = { children: [] };
  const stack = [{ depth: -1, node: root }];
  text.split("\n").forEach((line) => {
    const depth = (line.length - line.trimStart().length) / 2;
    const node = { text: line.trim(), children: [] };
    while (stack[stack.length - 1].depth >= depth) stack.pop();
    stack[stack.length - 1].node.children.push(node);
    stack.push({ depth, node });
  });

  function label(textLine) {
    const span = element("span");
    const lineMatch = textLine.match(/^(.*?)\s+\(line (\d+)\)$/);
    const main = lineMatch ? lineMatch[1] : textLine;
    if (/^[A-Za-z ]+:$/.test(main)) {
      span.append(element("span", "node-label", main));
    } else {
      const colon = main.indexOf(":");
      if (colon > 0) {
        span.append(element("span", "node-kind", main.slice(0, colon)), document.createTextNode(main.slice(colon)));
      } else {
        span.append(element("span", "node-kind", main));
      }
    }
    if (lineMatch) span.append(element("span", "node-line", `  line ${lineMatch[2]}`));
    return span;
  }

  function build(node) {
    const item = element("li");
    if (node.children.length === 0) {
      item.className = "leaf";
      item.append(label(node.text));
      return item;
    }
    const details = element("details");
    details.open = true;
    const summary = element("summary");
    summary.append(label(node.text));
    const list = element("ul");
    node.children.forEach((child) => list.append(build(child)));
    details.append(summary, list);
    item.append(details);
    return item;
  }

  const tree = element("ul", "tree");
  root.children.forEach((child) => tree.append(build(child)));
  box.replaceChildren(tree);
}

function showSymbols(symbols) {
  const box = $("tab-symbols");
  if (symbols.length === 0) {
    box.replaceChildren(element("p", "empty", "No symbol table (the semantic phase did not run, or nothing was declared)."));
    return;
  }
  const table = element("table");
  table.innerHTML = "<thead><tr><th>Name</th><th>Type</th><th>Scope</th><th>Level</th><th>Line</th><th>TAC name</th></tr></thead>";
  const body = element("tbody");
  symbols.forEach((symbol) => {
    const row = element("tr");
    const type = element("td");
    type.append(element("span", "type-pill", symbol.type));
    row.append(element("td", "mono", symbol.name), type, element("td", "", symbol.scope),
      element("td", "mono", String(symbol.level)), element("td", "mono", String(symbol.line)),
      element("td", "mono", symbol.tac_name));
    body.append(row);
  });
  table.append(body);
  box.replaceChildren(table);
}

function showTac(tac) {
  const box = $("tab-tac");
  if (!tac.trim()) {
    box.replaceChildren(element("p", "empty", "No TAC - it is only generated when the program has no errors."));
    return;
  }
  const block = element("pre", "code-block");
  tac.split("\n").forEach((line) => {
    const row = element("div");
    const content = element("span", "tac-code");   // keeps the indentation
    row.append(content);
    const trimmed = line.trim();
    if (/^[\w.#]+:$/.test(trimmed)) {
      content.append(element("span", "tac-label", trimmed));
    } else {
      // colour jumps, prints and temporaries; everything else stays plain
      const html = escapeHtml(line)
        .replace(/\b(ifFalse|goto|return)\b/g, '<span class="tac-jump">$1</span>')
        .replace(/^(\s*)print\b/, '$1<span class="tac-print">print</span>')
        .replace(/\b(t\d+)\b(?!#)/g, '<span class="tac-temp">$1</span>')
        .replace(/\b(L\d+)\b/g, '<span class="tac-label">$1</span>');
      content.innerHTML = html;
    }
    block.append(row);
  });
  box.replaceChildren(block);
}

// ------------------------------------------------------------------
// Tabs and events
// ------------------------------------------------------------------

function selectTab(name) {
  document.querySelectorAll(".tabs button").forEach((button) => {
    button.classList.toggle("active", button.dataset.tab === name);
  });
  document.querySelectorAll(".tab-body").forEach((body) => {
    body.hidden = body.id !== `tab-${name}`;
  });
}

document.querySelectorAll(".tabs button").forEach((button) => {
  button.addEventListener("click", () => selectTab(button.dataset.tab));
});

document.querySelectorAll("#language-buttons button").forEach((button) => {
  button.addEventListener("click", () => setLanguage(button.dataset.lang));
});

$("example-select").addEventListener("change", (event) => {
  loadExample(event.target.value);
  event.target.value = "";
});

$("compile-button").addEventListener("click", compile);
$("terminal-clear").addEventListener("click", () => {
  terminal.replaceChildren();
  setTerminalState("");
});

codeBox.addEventListener("input", () => {
  errorLines = new Set();   // old error marks no longer match the edited code
  refreshEditor();
  saveCode();
});
inputBox.addEventListener("input", saveCode);
inputBox.addEventListener("keydown", (event) => {
  if (event.key === "Enter" && (event.ctrlKey || event.metaKey)) {
    event.preventDefault();
    compile();
  }
});
codeBox.addEventListener("scroll", syncScroll);
["keyup", "click"].forEach((name) => codeBox.addEventListener(name, updateCursorPosition));

codeBox.addEventListener("keydown", (event) => {
  if (event.key === "Enter" && (event.ctrlKey || event.metaKey)) {
    event.preventDefault();
    compile();
  } else if (event.key === "Tab") {
    // insert 4 spaces instead of leaving the editor
    event.preventDefault();
    const start = codeBox.selectionStart;
    codeBox.setRangeText("    ", start, codeBox.selectionEnd, "end");
    codeBox.dispatchEvent(new Event("input"));
  }
});

// ------------------------------------------------------------------
// Start
// ------------------------------------------------------------------

(async function start() {
  await loadExamples();
  const savedCode = localStorage.getItem("mcc.code");
  const savedLanguage = localStorage.getItem("mcc.language");
  if (savedCode !== null && savedLanguage && LANGUAGES[savedLanguage]) {
    setLanguage(savedLanguage);
    codeBox.value = savedCode;
    inputBox.value = localStorage.getItem("mcc.input") || "";
    refreshEditor();
    compile();
  } else if (examples.c && examples.c.length > 0) {
    loadExample("c:" + Math.max(0, examples.c.findIndex((e) => e.name === "sample.c")));
  } else {
    setLanguage("mini");
    refreshEditor();
  }
})();
