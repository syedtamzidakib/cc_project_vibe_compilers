# Makefile - builds Vibe Compilers (the mcc program) with one command:  make
#
#   make        build the compiler (mcc / mcc.exe)
#   make test   build, then run every test in tests/ and compare with the expected output
#   make web    build, then start the web version at http://127.0.0.1:8000
#   make dist   build, then pack the whole project into dist/vibe-compilers.zip (to share it)
#   make clean  delete everything that was generated
#
# Generated files (lex.yy.c, parser.tab.c, parser.tab.h, *.o) go into build/
# so that src/ only contains files we wrote ourselves.

# On Windows the WinFlexBison tools are called win_flex / win_bison.
ifeq ($(OS),Windows_NT)
    FLEX   ?= win_flex
    BISON  ?= win_bison
    EXE    := .exe
    PYTHON ?= python
else
    FLEX   ?= flex
    BISON  ?= bison
    EXE    :=
    PYTHON ?= python3
endif

CC      = gcc
CFLAGS  = -Wall -g -Isrc -Ibuild
TARGET  = mcc$(EXE)
BUILD   = build

# The C files we wrote
SOURCES = src/main.c \
          src/common/common.c \
          src/ast/ast.c \
          src/symbol_table/symtab.c \
          src/language/language.c \
          src/semantic/semantic.c \
          src/interpreter/interpreter.c \
          src/codegen/tac.c

# The C files that Bison and Flex generate
GENERATED = $(BUILD)/parser.tab.c $(BUILD)/lex.yy.c

all: $(TARGET)

# Step 1: Bison turns the grammar into a C parser (+ a header with the token numbers).
#   -d  also write parser.tab.h      -o  output file name
$(BUILD)/parser.tab.c $(BUILD)/parser.tab.h: src/parser/parser.y
	mkdir -p $(BUILD)
	$(BISON) -d -o $(BUILD)/parser.tab.c src/parser/parser.y

# Step 2: Flex turns the token rules into a C lexer. It needs parser.tab.h for the token numbers.
$(BUILD)/lex.yy.c: src/lexer/lexer.l $(BUILD)/parser.tab.h
	$(FLEX) -o $(BUILD)/lex.yy.c src/lexer/lexer.l

# Step 3: GCC compiles our C files and the generated ones into one program.
$(TARGET): $(SOURCES) $(GENERATED) src/*/*.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(GENERATED)

test: $(TARGET)
	$(PYTHON) run_tests.py

web: $(TARGET)
	$(PYTHON) web/server.py

dist: $(TARGET)
	$(PYTHON) tools/make_zip.py

clean:
	rm -rf $(BUILD) $(TARGET) tests/output

.PHONY: all test web dist clean
