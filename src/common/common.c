/*
 * common.c
 * Purpose : Implements the shared helpers declared in common.h:
 *           type names, error reporting and string copying.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>   /* va_list: lets report_error take "printf-style" arguments */
#include "common.h"

Language current_language = LANG_MINI;

int lexical_error_count  = 0;
int syntax_error_count   = 0;
int language_error_count = 0;
int semantic_error_count = 0;

const char *type_name(DataType type)
{
    switch (type) {
        case TYPE_INT:
            return "int";
        case TYPE_FLOAT:
            /* Java has no "float" in our subset: its floating type is double */
            return current_language == LANG_JAVA ? "double" : "float";
        case TYPE_BOOL:
            return current_language == LANG_JAVA ? "boolean" : "bool";
        case TYPE_SCANNER:
            return "Scanner";
        case TYPE_ERROR:
            return "<error>";
        default:
            return "<none>";
    }
}

void report_error(Phase phase, int line, const char *format, ...)
{
    const char *phase_text;
    va_list args;

    if (phase == PHASE_LEXICAL) {
        phase_text = "Lexical error";
        lexical_error_count++;
    } else if (phase == PHASE_SYNTAX) {
        phase_text = "Syntax error";
        syntax_error_count++;
    } else if (phase == PHASE_LANGUAGE) {
        phase_text = "Language error";
        language_error_count++;
    } else {
        phase_text = "Semantic error";
        semantic_error_count++;
    }

    printf("Line %d: %s: ", line, phase_text);

    /* va_start/vprintf/va_end pass the extra arguments on to printf. */
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    printf("\n");
}

char *copy_string(const char *text)
{
    /* +1 for the '\0' that ends every C string */
    char *copy = malloc(strlen(text) + 1);
    if (copy == NULL) {
        printf("Fatal: out of memory\n");
        exit(2);
    }
    strcpy(copy, text);
    return copy;
}
