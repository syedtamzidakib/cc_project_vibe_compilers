<?php
/*
 * web/public/api/examples.php
 *
 * Vibe Compilers - lists the example programs for the page's "Load example"
 * menu (XAMPP version of GET /api/examples.php in web/server.py).
 * Returns {"mini": [{"name": ..., "code": ...}], "c": [...], "cpp": [...], "java": [...]}
 */

header('Content-Type: application/json; charset=utf-8');

// language id => [file extension, folder in examples/]
$languages = [
    'mini' => ['.mc', 'mini'],
    'c'    => ['.c', 'c'],
    'cpp'  => ['.cpp', 'cpp'],
    'java' => ['.java', 'java'],
];

$root = dirname(__DIR__, 3);   // web/public/api -> the project folder
$examples = [];

foreach ($languages as $language => $info) {
    list($extension, $folder) = $info;
    $examples[$language] = [];
    $folder_path = $root . DIRECTORY_SEPARATOR . 'examples' . DIRECTORY_SEPARATOR . $folder;
    if (!is_dir($folder_path)) {
        continue;
    }
    $files = scandir($folder_path);
    sort($files);
    foreach ($files as $file_name) {
        if (substr($file_name, -strlen($extension)) === $extension) {
            $examples[$language][] = [
                'name' => $file_name,
                'code' => str_replace("\r\n", "\n",
                                      file_get_contents($folder_path . DIRECTORY_SEPARATOR . $file_name)),
            ];
        }
    }
}

echo json_encode($examples, JSON_INVALID_UTF8_SUBSTITUTE);
