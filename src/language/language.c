/*
 * language.c
 * Purpose : Implements the language checker described in language.h.
 *
 * Each language is one bit in a number ("bit mask"):
 *     MiniLang = 1, C = 2, C++ = 4, Java = 8
 * so "allowed in C and C++" is 2 | 4 = 6. Checking whether a feature is
 * allowed in the selected language is then a single AND (&).
 */
#include <stdio.h>
#include <string.h>
#include "language.h"

#define IN_MINI  1
#define IN_C     2
#define IN_CPP   4
#define IN_JAVA  8
#define IN_ALL   (IN_MINI | IN_C | IN_CPP | IN_JAVA)

/* The bit of one language: LANG_MINI -> 1, LANG_C -> 2, LANG_CPP -> 4, LANG_JAVA -> 8 */
static int language_bit(Language language)
{
    return 1 << language;
}

/* For every feature: how we describe it in messages, and where it is allowed. */
typedef struct {
    const char *description;
    int allowed_in;
} FeatureInfo;

/* The order must match the Feature enum in language.h. */
static const FeatureInfo feature_table[FEATURE_COUNT] = {
    /* FEAT_MINI_PRINT          */ { "the 'print' statement",               IN_MINI },
    /* FEAT_PRINTF              */ { "printf()",                            IN_C },
    /* FEAT_COUT                */ { "cout",                                IN_CPP },
    /* FEAT_JAVA_PRINT          */ { "System.out.println()",                IN_JAVA },
    /* FEAT_MINI_READ           */ { "the 'read' statement",                IN_MINI },
    /* FEAT_SCANF               */ { "scanf()",                             IN_C },
    /* FEAT_CIN                 */ { "cin",                                 IN_CPP },
    /* FEAT_SCANNER             */ { "Scanner",                             IN_JAVA },
    /* FEAT_TYPE_FLOAT          */ { "the type 'float'",                    IN_MINI | IN_C | IN_CPP },
    /* FEAT_TYPE_BOOL           */ { "the type 'bool'",                     IN_MINI | IN_C | IN_CPP },
    /* FEAT_TYPE_DOUBLE         */ { "the type 'double'",                   IN_JAVA },
    /* FEAT_TYPE_BOOLEAN        */ { "the type 'boolean'",                  IN_JAVA },
    /* FEAT_C_HEADER            */ { "a C header file",                     IN_C },
    /* FEAT_CPP_HEADER          */ { "a C++ header file",                   IN_CPP },
    /* FEAT_USING_NAMESPACE     */ { "'using namespace std;'",              IN_CPP },
    /* FEAT_STD_PREFIX          */ { "the 'std::' prefix",                  IN_CPP },
    /* FEAT_JAVA_IMPORT         */ { "'import'",                            IN_JAVA },
    /* FEAT_MAIN_FUNCTION       */ { "an 'int main()' function",            IN_C | IN_CPP },
    /* FEAT_JAVA_CLASS          */ { "a class with 'public static void main'", IN_JAVA },
    /* FEAT_RETURN_VALUE        */ { "'return' with a value",               IN_C | IN_CPP },
    /* FEAT_RETURN_VOID         */ { "'return' without a value",            IN_JAVA },
};

/*
 * Which languages could have written everything seen so far?
 * Starts as "all of them"; every feature used removes the languages that
 * do not have it. Used only for the hint at the end.
 */
static int possible_languages = IN_ALL;

const char *language_name(Language language)
{
    switch (language) {
        case LANG_C:    return "C";
        case LANG_CPP:  return "C++";
        case LANG_JAVA: return "Java";
        default:        return "MiniLang";
    }
}

int language_from_text(const char *text, Language *result)
{
    if (strcmp(text, "mini") == 0)
        *result = LANG_MINI;
    else if (strcmp(text, "c") == 0)
        *result = LANG_C;
    else if (strcmp(text, "cpp") == 0 || strcmp(text, "c++") == 0)
        *result = LANG_CPP;
    else if (strcmp(text, "java") == 0)
        *result = LANG_JAVA;
    else
        return 0;
    return 1;
}

/* Does `text` end with `ending`? */
static int ends_with(const char *text, const char *ending)
{
    size_t text_length = strlen(text);
    size_t ending_length = strlen(ending);
    if (ending_length > text_length)
        return 0;
    return strcmp(text + text_length - ending_length, ending) == 0;
}

Language language_from_file_name(const char *file_name)
{
    if (ends_with(file_name, ".c"))
        return LANG_C;
    if (ends_with(file_name, ".cpp") || ends_with(file_name, ".cc"))
        return LANG_CPP;
    if (ends_with(file_name, ".java"))
        return LANG_JAVA;
    return LANG_MINI;
}

/* Writes e.g. "C and C++" for a bit mask into buffer. */
static void languages_to_text(int mask, char *buffer, size_t size)
{
    Language all[4] = { LANG_MINI, LANG_C, LANG_CPP, LANG_JAVA };
    int i;
    int written = 0;

    buffer[0] = '\0';
    for (i = 0; i < 4; i++) {
        if (mask & language_bit(all[i])) {
            if (written > 0)
                strncat(buffer, " / ", size - strlen(buffer) - 1);
            strncat(buffer, language_name(all[i]), size - strlen(buffer) - 1);
            written++;
        }
    }
}

/* How to print a value in the selected language (used in error hints). */
static const char *how_to_print(void)
{
    switch (current_language) {
        case LANG_C:    return "printf(\"%d\\n\", x);";
        case LANG_CPP:  return "cout << x << endl;";
        case LANG_JAVA: return "System.out.println(x);";
        default:        return "print x;";
    }
}

/* How to read input in the selected language (used in error hints). */
static const char *how_to_read(void)
{
    switch (current_language) {
        case LANG_C:    return "scanf(\"%d\", &x);";
        case LANG_CPP:  return "cin >> x;";
        case LANG_JAVA: return "x = sc.nextInt();  (after: Scanner sc = new Scanner(System.in);)";
        default:        return "read x;";
    }
}

void language_use_feature(Feature feature, int line)
{
    const FeatureInfo *info = &feature_table[feature];
    char languages[64];

    possible_languages = possible_languages & info->allowed_in;

    if (info->allowed_in & language_bit(current_language))
        return;   /* allowed: nothing to report */

    languages_to_text(info->allowed_in, languages, sizeof(languages));

    if (feature == FEAT_MINI_PRINT || feature == FEAT_PRINTF ||
        feature == FEAT_COUT || feature == FEAT_JAVA_PRINT) {
        report_error(PHASE_LANGUAGE, line,
                     "%s is not part of %s (it belongs to %s). In %s, print with: %s",
                     info->description, language_name(current_language), languages,
                     language_name(current_language), how_to_print());
    } else if (feature == FEAT_MINI_READ || feature == FEAT_SCANF ||
               feature == FEAT_CIN || feature == FEAT_SCANNER) {
        report_error(PHASE_LANGUAGE, line,
                     "%s is not part of %s (it belongs to %s). In %s, read input with: %s",
                     info->description, language_name(current_language), languages,
                     language_name(current_language), how_to_read());
    } else {
        report_error(PHASE_LANGUAGE, line,
                     "%s is not part of %s (it belongs to %s)",
                     info->description, language_name(current_language), languages);
    }
}

void language_include(const char *header, int line)
{
    if (strcmp(header, "stdio.h") == 0 || strcmp(header, "stdbool.h") == 0 ||
        strcmp(header, "stdlib.h") == 0) {
        language_use_feature(FEAT_C_HEADER, line);
    } else if (strcmp(header, "iostream") == 0 || strcmp(header, "bits/stdc++.h") == 0) {
        language_use_feature(FEAT_CPP_HEADER, line);
    } else {
        report_error(PHASE_LANGUAGE, line,
                     "header <%s> is not supported (supported: <stdio.h>, <stdbool.h>, "
                     "<stdlib.h> for C; <iostream> for C++)", header);
    }
}

void language_check_structure(ASTNode *program)
{
    ASTNode *item;
    int main_count = 0;
    int reported_statement = 0;
    int reported_declaration = 0;

    for (item = program->statements; item != NULL; item = item->next) {
        if (item->kind == NODE_MAIN) {
            main_count++;
            if (main_count == 2)
                report_error(PHASE_LANGUAGE, item->line, "a program can only have one main()");
        }
    }
    if (main_count == 0)
        return;   /* written like the manual's sample: everything at the top level is fine */

    /*
     * With a main() / class, statements outside it make no sense: real C,
     * C++ and Java do not allow them. Report only the first one of each kind.
     */
    for (item = program->statements; item != NULL; item = item->next) {
        if (item->kind == NODE_MAIN)
            continue;
        if (item->kind == NODE_DECLARATION) {
            /* C and C++ allow global variables; Java has no variables outside a class */
            if (current_language == LANG_JAVA && !reported_declaration) {
                report_error(PHASE_LANGUAGE, item->line,
                             "in Java, variables must be declared inside the class's main() "
                             "when the program has a class");
                reported_declaration = 1;
            }
        } else if (!reported_statement) {
            report_error(PHASE_LANGUAGE, item->line,
                         "this statement is outside main(): when a program has a main() "
                         "function (or a Java class), all statements must be inside it");
            reported_statement = 1;
        }
    }
}

void language_print_hint(void)
{
    char languages[64];

    if (possible_languages & language_bit(current_language))
        return;   /* the code fits the selected language: no hint needed */

    if (possible_languages == 0) {
        printf("Hint: this code mixes constructs from different languages.\n");
        return;
    }
    languages_to_text(possible_languages, languages, sizeof(languages));
    printf("Hint: this code looks like %s, but the selected language is %s.\n",
           languages, language_name(current_language));
}
