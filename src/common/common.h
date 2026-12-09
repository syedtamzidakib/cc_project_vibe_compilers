/*
 * common.h
 * Purpose : Things every phase of the compiler needs:
 *           - the source language being compiled (MiniLang, C, C++, Java)
 *           - the DataType enum (int / float / bool)
 *           - error reporting with line numbers and error counters
 * Used by : lexer, parser, AST, symbol table, language checker,
 *           semantic analyzer, TAC generator
 */
#ifndef COMMON_H
#define COMMON_H

/*
 * The languages our compiler accepts. All four use the SAME lexer and the
 * SAME parser; the language checker (src/language) decides which
 * constructs are allowed in the selected language.
 */
typedef enum {
    LANG_MINI,    /* the language of the project manual (Section 5) */
    LANG_C,
    LANG_CPP,
    LANG_JAVA
} Language;

/* The language chosen with --lang (set once in main.c). */
extern Language current_language;

/* The three data types of our language, plus helper values. */
typedef enum {
    TYPE_INT,     /* int                                                    */
    TYPE_FLOAT,   /* float  (written "double" in Java)                      */
    TYPE_BOOL,    /* bool   (written "boolean" in Java)                     */
    TYPE_SCANNER, /* Java only: a Scanner that reads input (Scanner sc = new Scanner(System.in);) */
    TYPE_ERROR,   /* "this expression already had an error" - stops duplicate messages */
    TYPE_NONE     /* "not an expression" (e.g. a statement node, a string)  */
} DataType;

/* Returns the type's name as written in the current language: "int", "double", ... */
const char *type_name(DataType type);

/* Which phase found an error. Used to count errors per phase. */
typedef enum {
    PHASE_LEXICAL,
    PHASE_SYNTAX,
    PHASE_LANGUAGE,   /* a construct that does not belong to the selected language */
    PHASE_SEMANTIC
} Phase;

/*
 * Print one error message in the format
 *     Line 7: Semantic error: variable 'x' is not declared
 * and add 1 to the error counter of that phase.
 * It works like printf: report_error(PHASE_SEMANTIC, 7, "variable '%s' ...", name);
 */
void report_error(Phase phase, int line, const char *format, ...);

/* How many errors each phase has reported so far. */
extern int lexical_error_count;
extern int syntax_error_count;
extern int language_error_count;
extern int semantic_error_count;

/* Copy a string into new heap memory (like strdup, which is not standard C). */
char *copy_string(const char *text);

#endif
