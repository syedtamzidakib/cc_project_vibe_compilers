@echo off
REM build_windows.bat - builds the compiler on Windows WITHOUT make.
REM Same steps as the Makefile. Needs win_flex, win_bison and gcc on the PATH.
REM Usage:  .\build_windows.bat          (then run:  mcc.exe examples\sample.mc)

if not exist build mkdir build

echo [1/3] Bison: src\parser\parser.y  -^>  build\parser.tab.c + parser.tab.h
win_bison -d -o build\parser.tab.c src\parser\parser.y
if errorlevel 1 goto failed

echo [2/3] Flex: src\lexer\lexer.l  -^>  build\lex.yy.c
win_flex -o build\lex.yy.c src\lexer\lexer.l
if errorlevel 1 goto failed

echo [3/3] GCC: compiling everything into mcc.exe
gcc -Wall -g -Isrc -Ibuild -o mcc.exe src\main.c src\common\common.c src\ast\ast.c src\symbol_table\symtab.c src\language\language.c src\semantic\semantic.c src\codegen\tac.c src\interpreter\interpreter.c build\parser.tab.c build\lex.yy.c
if errorlevel 1 goto failed

echo Build successful: mcc.exe
exit /b 0

:failed
echo Build FAILED - see the messages above.
exit /b 1
