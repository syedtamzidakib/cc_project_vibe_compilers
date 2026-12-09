/*
 * language.h
 * Purpose : The language checker. One lexer and one parser accept the
 *           constructs of ALL supported languages (MiniLang, C, C++, Java).
 *           Every time the parser recognises a construct that only some
 *           languages have (printf, cin, Scanner, #include, main(), the
 *           type "double", ...), it calls language_use_feature(). This module:
 *             1. reports a "Language error" if the construct does not belong
 *                to the language the user selected, and
 *             2. remembers which languages could have written the program,
 *                so it can say "this code looks like C++" at the end.
 *
 *           #include, int main(), a Java class and import are OPTIONAL:
 *           a program may be written like the manual's sample (statements
 *           from top to bottom) or like a normal C / C++ / Java program.
 * Used by : parser.y (during parsing), main.c (structure check, hint)
 */
#ifndef LANGUAGE_H
#define LANGUAGE_H

#include "common/common.h"
#include "ast/ast.h"

/* Constructs that exist in some languages but not in others. */
typedef enum {
    FEAT_MINI_PRINT,          /* print x;                                  */
    FEAT_PRINTF,              /* printf("...", x, y);                      */
    FEAT_COUT,                /* cout << x << endl;                        */
    FEAT_JAVA_PRINT,          /* System.out.println(x);                    */
    FEAT_MINI_READ,           /* read x;                                   */
    FEAT_SCANF,               /* scanf("%d", &x);                          */
    FEAT_CIN,                 /* cin >> x;                                 */
    FEAT_SCANNER,             /* Scanner sc = new Scanner(System.in); sc.nextInt() */
    FEAT_TYPE_FLOAT,          /* float                                     */
    FEAT_TYPE_BOOL,           /* bool                                      */
    FEAT_TYPE_DOUBLE,         /* double                                    */
    FEAT_TYPE_BOOLEAN,        /* boolean                                   */
    FEAT_C_HEADER,            /* #include <stdio.h>                        */
    FEAT_CPP_HEADER,          /* #include <iostream>                       */
    FEAT_USING_NAMESPACE,     /* using namespace std;                      */
    FEAT_STD_PREFIX,          /* std::cout, std::cin, std::endl            */
    FEAT_JAVA_IMPORT,         /* import java.util.Scanner;                 */
    FEAT_MAIN_FUNCTION,       /* int main() { ... }                        */
    FEAT_JAVA_CLASS,          /* public class Main { public static void main(String[] args) ... } */
    FEAT_RETURN_VALUE,        /* return 0;                                 */
    FEAT_RETURN_VOID,         /* return;                                   */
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

/* #include <header> was found. */
void language_include(const char *header, int line);

/*
 * After parsing: check the overall shape of the program. A program WITHOUT
 * main() / a class is fine in every language (like the manual's sample).
 * A program WITH one must have all its statements inside it.
 */
void language_check_structure(ASTNode *program);

/*
 * If the program had errors and does not look like the selected language,
 * print a hint such as "This code looks like C++, but the selected language is C."
 */
void language_print_hint(void);

#endif
