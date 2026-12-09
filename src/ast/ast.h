/*
 * ast.h
 * Purpose : Defines the Abstract Syntax Tree (AST).
 *           The parser builds the tree, the semantic analyzer checks and
 *           annotates it, and the TAC generator turns it into three address code.
 */
#ifndef AST_H
#define AST_H

#include <stdio.h>
#include "common/common.h"

/* Every kind of node that can appear in the tree. */
typedef enum {
    /* statements */
    NODE_PROGRAM,      /* the whole program: a list of statements          */
    NODE_DECLARATION,  /* int x;   or   int x = 5;                          */
    NODE_ASSIGN,       /* x = expr;                                         */
    NODE_IF,           /* if (cond) stmt   or   if (cond) stmt else stmt    */
    NODE_WHILE,        /* while (cond) stmt                                 */
    NODE_PRINT,        /* print x;  printf(...);  cout << ...;  System.out.println(...); */
    NODE_READ,         /* read x;   scanf("%d", &x);   cin >> x;            */
    NODE_BLOCK,        /* { statements }  - opens a new scope               */
    NODE_MAIN,         /* optional: int main() { ... }  or a Java class with main() */
    NODE_RETURN,       /* return 0;   or   return;                          */

    /* expressions */
    NODE_BINARY_OP,    /* left op right, e.g. a + b, x < 3, p && q          */
    NODE_UNARY_OP,     /* op operand, e.g. !done, -x                        */
    NODE_IDENTIFIER,   /* a variable name used in an expression             */
    NODE_INT_LITERAL,  /* 42                                                */
    NODE_FLOAT_LITERAL,/* 3.14                                              */
    NODE_BOOL_LITERAL, /* true / false                                      */
    NODE_INPUT,        /* Java: sc.nextInt()  sc.nextDouble()  sc.nextBoolean() */

    /* items that can only appear in a print statement */
    NODE_STRING_LITERAL, /* "Hello"                                         */
    NODE_NEWLINE         /* endl, or the line break added by println        */
} NodeKind;

/*
 * One node of the tree. Each field is only used by some node kinds
 * (see the comment next to it); unused fields stay NULL / 0.
 */
typedef struct ASTNode {
    NodeKind kind;
    int line;                    /* source line, for error messages            */

    char *name;                  /* DECLARATION, ASSIGN, IDENTIFIER: var name;
                                    INPUT: the Scanner variable;
                                    MAIN: "main" or the Java class name         */
    char *op;                    /* BINARY_OP, UNARY_OP: "+", "&&", "!", "-" .. */
    char *literal;               /* *_LITERAL: the text as written, e.g. "3.14";
                                    PRINT / READ: the printf / scanf format
                                    string (C only)                             */
    DataType declared_type;      /* DECLARATION: the type written in the code;
                                    INPUT: the type asked for (nextInt -> int);
                                    MAIN: return type (TYPE_NONE for void)      */

    struct ASTNode *left;        /* BINARY_OP: left operand                     */
    struct ASTNode *right;       /* BINARY_OP: right operand                    */
    struct ASTNode *operand;     /* UNARY_OP: the operand                       */
    struct ASTNode *value;       /* DECLARATION (initializer, may be NULL),
                                    ASSIGN, RETURN (may be NULL): the expression;
                                    PRINT: first item to print;
                                    READ: first variable to read into
                                    (list items are linked by `next`)           */
    struct ASTNode *condition;   /* IF, WHILE                                   */
    struct ASTNode *then_branch; /* IF                                          */
    struct ASTNode *else_branch; /* IF (NULL when there is no else)             */
    struct ASTNode *body;        /* WHILE: loop body;  MAIN: the function body  */
    struct ASTNode *statements;  /* PROGRAM, BLOCK: first statement of a list   */
    struct ASTNode *next;        /* next statement (or print / read item) in a list */

    /* Filled in later by the semantic analyzer ("annotations"): */
    DataType expr_type;          /* expressions: the type of the value;
                                    ASSIGN: the type of the target variable     */
    char *unique_name;           /* DECLARATION, ASSIGN, IDENTIFIER: the name
                                    the TAC uses (x, or x#2 if x is shadowed)   */
} ASTNode;

/* ---- constructors: one per node kind (called from parser.y) ---- */
ASTNode *make_program(ASTNode *statements);
ASTNode *make_declaration(DataType type, char *name, ASTNode *initial_value, int line);
ASTNode *make_assign(char *name, ASTNode *value, int line);
ASTNode *make_if(ASTNode *condition, ASTNode *then_branch, ASTNode *else_branch, int line);
ASTNode *make_while(ASTNode *condition, ASTNode *body, int line);
ASTNode *make_print(ASTNode *items, char *format, int line);
ASTNode *make_read(ASTNode *targets, char *format, int line);
ASTNode *make_input(char *scanner_name, DataType type, int line);
ASTNode *make_main(char *name, DataType return_type, ASTNode *body, int line);
ASTNode *make_return(ASTNode *value, int line);
ASTNode *make_string(char *text, int line);
ASTNode *make_newline(int line);
ASTNode *make_block(ASTNode *statements, int line);
ASTNode *make_binary_op(char *op, ASTNode *left, ASTNode *right, int line);
ASTNode *make_unary_op(char *op, ASTNode *operand, int line);
ASTNode *make_identifier(char *name, int line);
ASTNode *make_literal(NodeKind kind, char *text, int line);

/* Add a node to the end of a list (statements, print items, read targets); returns the list. */
ASTNode *append_statement(ASTNode *list, ASTNode *statement);

/* Print the tree as indented text. */
void print_ast(ASTNode *root);

/* Write the tree in Graphviz DOT format (bonus feature). */
void write_ast_dot(ASTNode *root, FILE *out);

/* Release all memory used by the tree. */
void free_ast(ASTNode *node);

#endif
