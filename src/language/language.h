/*
 * language.h
 * Purpose : The language checker. One lexer and one parser accept the
 *           constructs of ALL supported languages (MiniLang, C, C++, Java).
 *           All four are written like the manual's sample program
 *           (statements from top to bottom); they differ in how they print
 *           and in Java's type names. Every time the parser recognises a
 *           construct that only some languages have (printf, cout, the type
 *           "double", ...), it calls language_use_feature(). This module then:
 *             1. reports a "Language error" if the construct does not belong
 *                to the language the user selected, and
 *             2. remembers which languages could have written the program,
 *                so it can say "this code looks like C++" at the end.
 * Used by : parser.y (during parsing), main.c (language names, hint)
 */
#ifndef LANGUAGE_H
#define LANGUAGE_H

#include "common/common.h"

/* Constructs that exist in some languages but not in others. */
typedef enum {
    FEAT_MINI_PRINT,          /* print x;                                  */
    FEAT_PRINTF,              /* printf("...", x);                         */
    FEAT_COUT,                /* cout << x << endl;                        */
    FEAT_JAVA_PRINT,          /* System.out.println(x);                    */
    FEAT_TYPE_FLOAT,          /* float                                     */
    FEAT_TYPE_BOOL,           /* bool                                      */
    FEAT_TYPE_DOUBLE,         /* double                                    */
    FEAT_TYPE_BOOLEAN,        /* boolean                                   */
    FEATURE_COUNT
} Feature;

/* "MiniLang", "C", "C++" or "Java" */
const char *language_name(Language language);

/*
 * Turn "mini", "c", "cpp", "c++" or "java" into a Language.
 * Returns 1 on success, 0 if the text is not a known language.
 */
int language_from_text(const char *text, Language *result);

/* Guess the language from a file name: .c -> C, .cpp/.cc -> C++, .java -> Java, else MiniLang. */
Language language_from_file_name(const char *file_name);

/* The parser found a language-specific construct at this line. */
void language_use_feature(Feature feature, int line);

/*
 * If the program had errors and does not look like the selected language,
 * print a hint such as "This code looks like C++, but the selected language is C."
 */
void language_print_hint(void);

#endif
