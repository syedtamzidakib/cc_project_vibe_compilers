/*
 * ast.c
 * Purpose : Creating, printing (text and Graphviz) and freeing AST nodes.
 *
 * Memory rule: strings in `name` and `literal` were copied to the heap by the
 * lexer, and the node takes ownership of them (free_ast frees them).
 * `op` always points to a constant string like "+" written in parser.y,
 * so it is never freed.
 */
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

/* ------------------------------------------------------------------ */
/* Constructors                                                        */
/* ------------------------------------------------------------------ */

/* Allocate one node with every field set to 0 / NULL. */
static ASTNode *new_node(NodeKind kind, int line)
{
    /* calloc = malloc + fill with zeros, so all pointers start as NULL */
    ASTNode *node = calloc(1, sizeof(ASTNode));
    if (node == NULL) {
        printf("Fatal: out of memory\n");
        exit(2);
    }
    node->kind = kind;
    node->line = line;
    node->declared_type = TYPE_NONE;
    node->expr_type = TYPE_NONE;
    return node;
}

ASTNode *make_program(ASTNode *statements)
{
    ASTNode *node = new_node(NODE_PROGRAM, 1);
    node->statements = statements;
    return node;
}

ASTNode *make_declaration(DataType type, char *name, ASTNode *initial_value, int line)
{
    ASTNode *node = new_node(NODE_DECLARATION, line);
    node->declared_type = type;
    node->name = name;
    node->value = initial_value;   /* NULL for "int x;" */
    return node;
}

ASTNode *make_assign(char *name, ASTNode *value, int line)
{
    ASTNode *node = new_node(NODE_ASSIGN, line);
    node->name = name;
    node->value = value;
    return node;
}

ASTNode *make_if(ASTNode *condition, ASTNode *then_branch, ASTNode *else_branch, int line)
{
    ASTNode *node = new_node(NODE_IF, line);
    node->condition = condition;
    node->then_branch = then_branch;
    node->else_branch = else_branch;  /* NULL when there is no else */
    return node;
}

ASTNode *make_while(ASTNode *condition, ASTNode *body, int line)
{
    ASTNode *node = new_node(NODE_WHILE, line);
    node->condition = condition;
    node->body = body;
    return node;
}

/* items: list of things to print (linked by next); format: C printf string or NULL */
ASTNode *make_print(ASTNode *items, char *format, int line)
{
    ASTNode *node = new_node(NODE_PRINT, line);
    node->value = items;
    node->literal = format;
    return node;
}

/* targets: variables to read into (identifiers linked by next); format: C scanf string or NULL */
ASTNode *make_read(ASTNode *targets, char *format, int line)
{
    ASTNode *node = new_node(NODE_READ, line);
    node->value = targets;
    node->literal = format;
    return node;
}

/* Java: sc.nextInt() -> scanner_name "sc", type TYPE_INT */
ASTNode *make_input(char *scanner_name, DataType type, int line)
{
    ASTNode *node = new_node(NODE_INPUT, line);
    node->name = scanner_name;
    node->declared_type = type;
    return node;
}

/* name: "main" (C / C++) or the Java class name; return_type: TYPE_NONE for void */
ASTNode *make_main(char *name, DataType return_type, ASTNode *body, int line)
{
    ASTNode *node = new_node(NODE_MAIN, line);
    node->name = name;
    node->declared_type = return_type;
    node->body = body;
    return node;
}

ASTNode *make_return(ASTNode *value, int line)
{
    ASTNode *node = new_node(NODE_RETURN, line);
    node->value = value;   /* NULL for "return;" */
    return node;
}

/* text is the string as written, including the quotes: "\"Hello\"" */
ASTNode *make_string(char *text, int line)
{
    ASTNode *node = new_node(NODE_STRING_LITERAL, line);
    node->literal = text;
    return node;
}

ASTNode *make_newline(int line)
{
    return new_node(NODE_NEWLINE, line);
}

ASTNode *make_block(ASTNode *statements, int line)
{
    ASTNode *node = new_node(NODE_BLOCK, line);
    node->statements = statements;
    return node;
}

ASTNode *make_binary_op(char *op, ASTNode *left, ASTNode *right, int line)
{
    ASTNode *node = new_node(NODE_BINARY_OP, line);
    node->op = op;
    node->left = left;
    node->right = right;
    return node;
}

ASTNode *make_unary_op(char *op, ASTNode *operand, int line)
{
    ASTNode *node = new_node(NODE_UNARY_OP, line);
    node->op = op;
    node->operand = operand;
    return node;
}

ASTNode *make_identifier(char *name, int line)
{
    ASTNode *node = new_node(NODE_IDENTIFIER, line);
    node->name = name;
    return node;
}

/* kind is NODE_INT_LITERAL, NODE_FLOAT_LITERAL or NODE_BOOL_LITERAL */
ASTNode *make_literal(NodeKind kind, char *text, int line)
{
    ASTNode *node = new_node(kind, line);
    node->literal = text;
    return node;
}

ASTNode *append_statement(ASTNode *list, ASTNode *statement)
{
    ASTNode *last;

    if (statement == NULL)      /* a statement that had a syntax error */
        return list;
    if (list == NULL)           /* first statement of the list */
        return statement;

    /* walk to the end of the list and attach the new statement there */
    last = list;
    while (last->next != NULL)
        last = last->next;
    last->next = statement;
    return list;
}

/* ------------------------------------------------------------------ */
/* Text printing                                                       */
/* ------------------------------------------------------------------ */

static void print_indent(int depth)
{
    int i;
    for (i = 0; i < depth; i++)
        printf("  ");
}

/* Print a small label line such as "Condition:" and then the subtree under it. */
static void print_node(ASTNode *node, int depth);

static void print_labeled(const char *label, ASTNode *node, int depth)
{
    print_indent(depth);
    printf("%s\n", label);
    print_node(node, depth + 1);
}

/* Print every statement of a linked statement list. */
static void print_statement_list(ASTNode *first, int depth)
{
    ASTNode *statement;
    for (statement = first; statement != NULL; statement = statement->next)
        print_node(statement, depth);
}

static void print_node(ASTNode *node, int depth)
{
    if (node == NULL)
        return;

    print_indent(depth);

    switch (node->kind) {
        case NODE_PROGRAM:
            printf("Program\n");
            print_statement_list(node->statements, depth + 1);
            break;

        case NODE_DECLARATION:
            printf("Declaration: %s %s  (line %d)\n",
                   type_name(node->declared_type), node->name, node->line);
            if (node->value != NULL)
                print_labeled("Initial value:", node->value, depth + 1);
            break;

        case NODE_ASSIGN:
            printf("Assign: %s  (line %d)\n", node->name, node->line);
            print_node(node->value, depth + 1);
            break;

        case NODE_IF:
            printf("If  (line %d)\n", node->line);
            print_labeled("Condition:", node->condition, depth + 1);
            print_labeled("Then:", node->then_branch, depth + 1);
            if (node->else_branch != NULL)
                print_labeled("Else:", node->else_branch, depth + 1);
            break;

        case NODE_WHILE:
            printf("While  (line %d)\n", node->line);
            print_labeled("Condition:", node->condition, depth + 1);
            print_labeled("Body:", node->body, depth + 1);
            break;

        case NODE_PRINT:
            printf("Print  (line %d)\n", node->line);
            if (node->literal != NULL) {
                print_indent(depth + 1);
                printf("Format: %s\n", node->literal);
            }
            print_statement_list(node->value, depth + 1);   /* the items */
            break;

        case NODE_READ:
            printf("Read  (line %d)\n", node->line);
            if (node->literal != NULL) {
                print_indent(depth + 1);
                printf("Format: %s\n", node->literal);
            }
            print_statement_list(node->value, depth + 1);   /* the variables */
            break;

        case NODE_BLOCK:
            printf("Block\n");
            print_statement_list(node->statements, depth + 1);
            break;

        case NODE_MAIN:
            if (current_language == LANG_JAVA)
                printf("JavaClass: %s, method: public static void main  (line %d)\n",
                       node->name, node->line);
            else
                printf("MainFunction: %s main()  (line %d)\n",
                       type_name(node->declared_type), node->line);
            print_node(node->body, depth + 1);
            break;

        case NODE_RETURN:
            printf("Return  (line %d)\n", node->line);
            print_node(node->value, depth + 1);
            break;

        case NODE_INPUT:
            printf("Input: %s.next%s()\n", node->name,
                   node->declared_type == TYPE_INT ? "Int" :
                   node->declared_type == TYPE_FLOAT ? "Double" : "Boolean");
            break;

        case NODE_STRING_LITERAL:
            printf("String: %s\n", node->literal);
            break;

        case NODE_NEWLINE:
            printf("Newline\n");
            break;

        case NODE_BINARY_OP:
            printf("BinaryOp: %s\n", node->op);
            print_node(node->left, depth + 1);
            print_node(node->right, depth + 1);
            break;

        case NODE_UNARY_OP:
            printf("UnaryOp: %s\n", node->op);
            print_node(node->operand, depth + 1);
            break;

        case NODE_IDENTIFIER:
            printf("Identifier: %s\n", node->name);
            break;

        case NODE_INT_LITERAL:
            printf("IntLiteral: %s\n", node->literal);
            break;

        case NODE_FLOAT_LITERAL:
            printf("FloatLiteral: %s\n", node->literal);
            break;

        case NODE_BOOL_LITERAL:
            printf("BoolLiteral: %s\n", node->literal);
            break;
    }
}

void print_ast(ASTNode *root)
{
    print_node(root, 0);
}

/* ------------------------------------------------------------------ */
/* Graphviz DOT output (bonus feature)                                 */
/* Each node gets a number; we print "nN [label=...]" for the node and */
/* "nParent -> nChild" for each edge. View with:                       */
/*     dot -Tpng ast.dot -o ast.png                                    */
/* ------------------------------------------------------------------ */

static int dot_counter = 0;

/* Prints the node (and its children) and returns the node's number. */
static int write_dot_node(ASTNode *node, FILE *out);

static void write_dot_edge(int parent, ASTNode *child, const char *label, FILE *out)
{
    int child_id;
    if (child == NULL)
        return;
    child_id = write_dot_node(child, out);
    fprintf(out, "  n%d -> n%d [label=\"%s\"];\n", parent, child_id, label);
}

static void write_dot_list(int parent, ASTNode *first, FILE *out)
{
    ASTNode *statement;
    for (statement = first; statement != NULL; statement = statement->next)
        write_dot_edge(parent, statement, "", out);
}

static int write_dot_node(ASTNode *node, FILE *out)
{
    int id = ++dot_counter;

    switch (node->kind) {
        case NODE_PROGRAM:
            fprintf(out, "  n%d [label=\"Program\"];\n", id);
            write_dot_list(id, node->statements, out);
            break;
        case NODE_DECLARATION:
            fprintf(out, "  n%d [label=\"Declaration\\n%s %s\"];\n",
                    id, type_name(node->declared_type), node->name);
            write_dot_edge(id, node->value, "init", out);
            break;
        case NODE_ASSIGN:
            fprintf(out, "  n%d [label=\"Assign\\n%s\"];\n", id, node->name);
            write_dot_edge(id, node->value, "", out);
            break;
        case NODE_IF:
            fprintf(out, "  n%d [label=\"If\"];\n", id);
            write_dot_edge(id, node->condition, "cond", out);
            write_dot_edge(id, node->then_branch, "then", out);
            write_dot_edge(id, node->else_branch, "else", out);
            break;
        case NODE_WHILE:
            fprintf(out, "  n%d [label=\"While\"];\n", id);
            write_dot_edge(id, node->condition, "cond", out);
            write_dot_edge(id, node->body, "body", out);
            break;
        case NODE_PRINT:
            fprintf(out, "  n%d [label=\"Print\"];\n", id);
            write_dot_list(id, node->value, out);
            break;
        case NODE_STRING_LITERAL:
            /* the text contains quotes, which DOT needs escaped, so show a fixed label */
            fprintf(out, "  n%d [label=\"String\", shape=ellipse];\n", id);
            break;
        case NODE_NEWLINE:
            fprintf(out, "  n%d [label=\"Newline\", shape=ellipse];\n", id);
            break;
        case NODE_BLOCK:
            fprintf(out, "  n%d [label=\"Block\"];\n", id);
            write_dot_list(id, node->statements, out);
            break;
        case NODE_READ:
            fprintf(out, "  n%d [label=\"Read\"];\n", id);
            write_dot_list(id, node->value, out);
            break;
        case NODE_MAIN:
            fprintf(out, "  n%d [label=\"Main\\n%s\"];\n", id, node->name);
            write_dot_edge(id, node->body, "body", out);
            break;
        case NODE_RETURN:
            fprintf(out, "  n%d [label=\"Return\"];\n", id);
            write_dot_edge(id, node->value, "", out);
            break;
        case NODE_INPUT:
            fprintf(out, "  n%d [label=\"Input\\n%s\", shape=ellipse];\n", id, node->name);
            break;
        case NODE_BINARY_OP:
            fprintf(out, "  n%d [label=\"BinaryOp\\n%s\"];\n", id, node->op);
            write_dot_edge(id, node->left, "", out);
            write_dot_edge(id, node->right, "", out);
            break;
        case NODE_UNARY_OP:
            fprintf(out, "  n%d [label=\"UnaryOp\\n%s\"];\n", id, node->op);
            write_dot_edge(id, node->operand, "", out);
            break;
        case NODE_IDENTIFIER:
            fprintf(out, "  n%d [label=\"%s\", shape=ellipse];\n", id, node->name);
            break;
        case NODE_INT_LITERAL:
        case NODE_FLOAT_LITERAL:
        case NODE_BOOL_LITERAL:
            fprintf(out, "  n%d [label=\"%s\", shape=ellipse];\n", id, node->literal);
            break;
    }
    return id;
}

void write_ast_dot(ASTNode *root, FILE *out)
{
    dot_counter = 0;
    fprintf(out, "digraph AST {\n");
    fprintf(out, "  node [shape=box, fontname=\"Helvetica\"];\n");
    if (root != NULL)
        write_dot_node(root, out);
    fprintf(out, "}\n");
}

/* ------------------------------------------------------------------ */
/* Freeing memory                                                      */
/* ------------------------------------------------------------------ */

void free_ast(ASTNode *node)
{
    if (node == NULL)
        return;

    /* free all children first, then the node itself */
    free_ast(node->left);
    free_ast(node->right);
    free_ast(node->operand);
    free_ast(node->value);
    free_ast(node->condition);
    free_ast(node->then_branch);
    free_ast(node->else_branch);
    free_ast(node->body);
    free_ast(node->statements);
    free_ast(node->next);

    free(node->name);
    free(node->literal);
    free(node->unique_name);
    free(node);
}
