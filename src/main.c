/*
 * main.c  -  Compiler driver
 *
 * Purpose : Runs the phases of the compiler in order and prints the result
 *           of each phase:
 *             1. Lexical + syntax analysis (yyparse calls yylex) -> AST
 *                + language check (does the code belong to the selected language?)
 *             2. Print the AST
 *             3. Semantic analysis (fills the symbol table)       -> checked AST
 *             4. Print the symbol table
 *             5. Three Address Code generation
 *             6. (only with --run) run the program and show its output
 *           A phase only runs if the phases before it found no errors.
 *
 * Usage   : mcc [--lang mini|c|cpp|java] [--run] [--tokens] [--dot ast.dot] [-o out.tac] program
 *             --lang L       language of the program; if not given it is taken
 *                            from the file extension (.c .cpp .java, else MiniLang)
 *             --run          after compiling, run the program and show its output
 *             --tokens       also print the token stream from the lexer
 *             --dot FILE     write the AST as a Graphviz file (bonus)
 *             -o FILE        also save the TAC to FILE
 * Exit code: 0 = compiled (and, with --run, ran) successfully, 1 = errors found,
 *            2 = usage/file problem, 3 = compiled, but a runtime error happened
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common/common.h"
#include "ast/ast.h"
#include "language/language.h"
#include "semantic/semantic.h"
#include "symbol_table/symtab.h"
#include "codegen/tac.h"
#include "interpreter/interpreter.h"

/* Defined in the Flex / Bison generated code: */
extern FILE *yyin;          /* the file the lexer reads from         */
extern int show_tokens;     /* lexer.l: print tokens when set to 1   */
extern ASTNode *ast_root;   /* parser.y: the finished tree           */
int yyparse(void);

static void print_usage(void)
{
    printf("Usage: mcc [--lang mini|c|cpp|java] [--run] [--tokens] [--dot ast.dot] "
           "[-o output.tac] program\n");
}

static void print_header(const char *title)
{
    printf("\n========== %s ==========\n", title);
}

int main(int argc, char *argv[])
{
    const char *source_path = NULL;
    const char *language_text = NULL;
    const char *dot_path = NULL;
    const char *tac_path = NULL;
    int run_after_compiling = 0;
    int run_result = 0;
    FILE *file;
    int i;

    /* ---- read the command-line options ---- */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) {
            show_tokens = 1;
        } else if (strcmp(argv[i], "--run") == 0) {
            run_after_compiling = 1;
        } else if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            language_text = argv[++i];
        } else if (strcmp(argv[i], "--dot") == 0 && i + 1 < argc) {
            dot_path = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            tac_path = argv[++i];
        } else if (argv[i][0] == '-') {
            printf("Unknown option: %s\n", argv[i]);
            print_usage();
            return 2;
        } else {
            source_path = argv[i];
        }
    }
    if (source_path == NULL) {
        print_usage();
        return 2;
    }

    /* ---- which language? ---- */
    if (language_text == NULL) {
        current_language = language_from_file_name(source_path);
    } else if (!language_from_text(language_text, &current_language)) {
        printf("Unknown language '%s' (use mini, c, cpp or java)\n", language_text);
        return 2;
    }

    yyin = fopen(source_path, "r");
    if (yyin == NULL) {
        printf("Error: cannot open file '%s'\n", source_path);
        return 2;
    }

    /* ---- phases 1 + 2: lexical and syntax analysis, building the AST ---- */
    print_header("LEXICAL AND SYNTAX ANALYSIS");
    printf("Language: %s\n", language_name(current_language));
    if (show_tokens)
        printf("Token stream (line, token, text):\n");
    yyparse();
    fclose(yyin);

    /* the overall shape (statements inside main() if there is one) needs the complete tree */
    if (syntax_error_count == 0 && lexical_error_count == 0)
        language_check_structure(ast_root);

    if (lexical_error_count > 0 || syntax_error_count > 0 || language_error_count > 0) {
        printf("\nCompilation failed: %d lexical error(s), %d syntax error(s), "
               "%d language error(s).\n",
               lexical_error_count, syntax_error_count, language_error_count);
        language_print_hint();
        printf("Later phases were skipped.\n");
        return 1;
    }
    printf("No lexical, syntax or language errors.\n");

    print_header("ABSTRACT SYNTAX TREE");
    print_ast(ast_root);

    if (dot_path != NULL) {
        file = fopen(dot_path, "w");
        if (file == NULL) {
            printf("Error: cannot write '%s'\n", dot_path);
        } else {
            write_ast_dot(ast_root, file);
            fclose(file);
            printf("(AST also written to %s in Graphviz format)\n", dot_path);
        }
    }

    /* ---- phase 3: semantic analysis ---- */
    print_header("SEMANTIC ANALYSIS");
    analyze_program(ast_root);
    if (semantic_error_count == 0)
        printf("No semantic errors.\n");

    print_header("SYMBOL TABLE");
    symtab_print();

    if (semantic_error_count > 0) {
        printf("\nCompilation failed: %d semantic error(s).\n", semantic_error_count);
        printf("No intermediate code was generated.\n");
        symtab_free();
        free_ast(ast_root);
        return 1;
    }

    /* ---- phase 4: intermediate code (TAC) ---- */
    print_header("THREE ADDRESS CODE");
    generate_tac(ast_root, stdout);

    if (tac_path != NULL) {
        file = fopen(tac_path, "w");
        if (file == NULL) {
            printf("Error: cannot write '%s'\n", tac_path);
        } else {
            generate_tac(ast_root, file);
            fclose(file);
            printf("(TAC also saved to %s)\n", tac_path);
        }
    }

    printf("\nCompilation successful.\n");

    /* ---- extra: run the program ---- */
    if (run_after_compiling) {
        print_header("PROGRAM OUTPUT");
        fflush(stdout);
        run_result = run_program(ast_root);
        printf("========== END OF OUTPUT ==========\n");
        if (run_result != 0)
            printf("Runtime error at line %d: %s\n", runtime_error_line, runtime_error_message);
        else
            printf("Program finished normally.\n");
    }

    symtab_free();
    free_ast(ast_root);
    return run_result != 0 ? 3 : 0;
}
