<?php
/*
 * web/public/api/compile.php
 *
 * Vibe Compilers - the compile endpoint for XAMPP (Apache + PHP).
 * It does exactly what web/server.py does in Python, so the same page
 * works with both:
 *
 *   1. receive {"language": "c", "code": "..."} as JSON (POST),
 *   2. save the code to a temporary file,
 *   3. run OUR compiler:   mcc --lang c --tokens --run program.c
 *   4. turn its text output into JSON (errors, tokens, AST, symbol table,
 *      TAC, program output) and send it back to the page.
 *
 * The compiling itself is done by mcc (built from Flex + Bison), not by PHP.
 * Needs PHP 7.4 or newer (XAMPP ships PHP 8).
 */

header('Content-Type: application/json; charset=utf-8');

// language id => file extension
const LANGUAGES = ['mini' => '.mc', 'c' => '.c', 'cpp' => '.cpp', 'java' => '.java'];
const MAX_CODE_SIZE = 100000;   // characters

const OUTPUT_START = '========== PROGRAM OUTPUT ==========';
const OUTPUT_END   = '========== END OF OUTPUT ==========';

function send_json($data, $status = 200)
{
    http_response_code($status);
    // INVALID_UTF8_SUBSTITUTE: strange characters in the user's code must not break the JSON
    echo json_encode($data, JSON_INVALID_UTF8_SUBSTITUTE);
    exit;
}

function starts_with($text, $prefix)
{
    return strncmp($text, $prefix, strlen($prefix)) === 0;
}

// ---------------------------------------------------------------------------
// Turning the compiler's text output into JSON for the page
// (same rules as parse_output() in web/server.py)
// ---------------------------------------------------------------------------

/*
 * Split the output into [compiler messages, program output, run status].
 * The program's own output is taken out first, so that a program printing
 * something like "Line 3: Syntax error" is not mistaken for a compiler error.
 */
function cut_program_output($output)
{
    $lines = explode("\n", $output);
    $start = array_search(OUTPUT_START, $lines, true);
    $ends = array_keys($lines, OUTPUT_END, true);
    if ($start === false || count($ends) === 0) {
        return [$output, null, null];
    }
    $end = end($ends);   // the LAST end marker
    $program_output = implode("\n", array_slice($lines, $start + 1, $end - $start - 1));
    $status = isset($lines[$end + 1]) ? $lines[$end + 1] : '';
    $compiler_messages = implode("\n", array_slice($lines, 0, $start));
    return [$compiler_messages, $program_output, $status];
}

/* ["LEXICAL AND SYNTAX ANALYSIS" => [lines], "ABSTRACT SYNTAX TREE" => [...], ...] */
function split_sections($output)
{
    $sections = [];
    $current = null;
    foreach (explode("\n", $output) as $line) {
        if (preg_match('/^========== (.+) ==========$/', $line, $match)) {
            $current = $match[1];
            $sections[$current] = [];
        } elseif ($current !== null) {
            $sections[$current][] = $line;
        }
    }
    return $sections;
}

function parse_output($raw_output, $exit_code)
{
    list($output, $program_output, $run_status) = cut_program_output($raw_output);
    $sections = split_sections($output);

    $result = [
        'success'        => $exit_code === 0 || $exit_code === 3,   // 3 = compiled, runtime error
        'program_output' => $program_output,                       // null if not run
        'run_status'     => $run_status,
        'runtime_error'  => $exit_code === 3,
        'errors'         => [],
        'hint'           => null,
        'summary'        => '',
        'tokens'         => [],
        'ast'            => '',
        'symbols'        => [],
        'tac'            => '',
        'raw'            => $raw_output,
    ];

    foreach (explode("\n", $output) as $line) {
        if (preg_match('/^Line (\d+): (\w+) error: (.*)$/', $line, $match)) {
            $result['errors'][] = ['line' => (int) $match[1],
                                   'phase' => strtolower($match[2]),
                                   'message' => $match[3]];
        } elseif (starts_with($line, 'Hint: ')) {
            $result['hint'] = substr($line, strlen('Hint: '));
        } elseif (starts_with($line, 'Compilation ')) {
            $result['summary'] = $line;
        }
    }
    usort($result['errors'], function ($a, $b) { return $a['line'] - $b['line']; });

    foreach ($sections['LEXICAL AND SYNTAX ANALYSIS'] ?? [] as $line) {
        if (preg_match('/^  line (\d+)\s+(\S+)\s+(.*)$/', $line, $match)) {
            $result['tokens'][] = ['line' => (int) $match[1], 'type' => $match[2], 'text' => $match[3]];
        }
    }

    $ast_lines = [];
    foreach ($sections['ABSTRACT SYNTAX TREE'] ?? [] as $line) {
        if (trim($line) !== '' && !starts_with($line, '(AST also')) {
            $ast_lines[] = $line;
        }
    }
    $result['ast'] = implode("\n", $ast_lines);

    foreach ($sections['SYMBOL TABLE'] ?? [] as $line) {
        if (preg_match('/^(\S+)\s+(\S+)\s+(global|block #\d+)\s+(\d+)\s+(\d+)\s+(\S+)$/',
                       trim($line), $match) && $match[1] !== 'Name') {
            $result['symbols'][] = ['name' => $match[1], 'type' => $match[2], 'scope' => $match[3],
                                    'level' => (int) $match[4], 'line' => (int) $match[5],
                                    'tac_name' => $match[6]];
        }
    }

    $tac_lines = [];
    foreach ($sections['THREE ADDRESS CODE'] ?? [] as $line) {
        if (starts_with($line, 'Compilation') || starts_with($line, '(TAC also')) {
            break;
        }
        $tac_lines[] = $line;
    }
    $result['tac'] = trim(implode("\n", $tac_lines), "\n");

    return $result;
}

// ---------------------------------------------------------------------------
// The request
// ---------------------------------------------------------------------------

$root = dirname(__DIR__, 3);   // web/public/api -> the project folder
$compiler = $root . DIRECTORY_SEPARATOR . (PHP_OS_FAMILY === 'Windows' ? 'mcc.exe' : 'mcc');

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    send_json(['error' => 'use POST'], 405);
}
if (!file_exists($compiler)) {
    send_json(['error' => 'The compiler (mcc) was not found in ' . $root .
                          '. Build it with "make" or ".\\build_windows.bat".'], 500);
}

$request = json_decode(file_get_contents('php://input'), true);
if (!is_array($request)) {
    send_json(['error' => 'bad request'], 400);
}
$language = $request['language'] ?? null;
$code = $request['code'] ?? '';
if (!is_string($language) || !is_string($code)) {
    send_json(['error' => 'language and code must be text'], 400);
}
if (!array_key_exists($language, LANGUAGES)) {
    send_json(['error' => 'unknown language'], 400);
}
if (strlen($code) > MAX_CODE_SIZE) {
    send_json(['error' => 'program too large'], 400);
}

set_time_limit(20);

// save the code to a temporary file
$folder = sys_get_temp_dir() . DIRECTORY_SEPARATOR . 'mcc_' . bin2hex(random_bytes(8));
mkdir($folder);
$source = $folder . DIRECTORY_SEPARATOR . 'program' . LANGUAGES[$language];
file_put_contents($source, str_replace("\r\n", "\n", $code));

// run mcc; stderr is joined to stdout (2 => redirect to 1)
$command = [$compiler, '--lang', $language, '--tokens', '--run', $source];
$process = proc_open($command, [1 => ['pipe', 'w'], 2 => ['redirect', 1]], $pipes);
if (!is_resource($process)) {
    unlink($source);
    rmdir($folder);
    send_json(['error' => 'could not start the compiler'], 500);
}
$output = stream_get_contents($pipes[1]);
fclose($pipes[1]);
$exit_code = proc_close($process);

unlink($source);
rmdir($folder);

send_json(parse_output(str_replace("\r\n", "\n", $output), $exit_code));
