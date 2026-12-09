/*
 * tac.c
 * Purpose : Implements the TAC generator described in tac.h.
 *
 * Main idea: generate_expression() writes the instructions that compute an
 * expression and returns the "place" where the result is: a variable name,
 * a literal, or a new temporary t1, t2, ...  Bigger expressions are built
 * from the places of their parts, so  a + b * 2  becomes
 *     t1 = b * 2
 *     t2 = a + t1
 * Because the parser already put  b * 2  deeper in the tree, it is
 * generated first: operator precedence is respected automatically.
 *
 * Memory rule: every place string returned by generate_expression() is new
 * heap memory, and the caller frees it after using it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tac.h"

static FILE *output;          /* where the TAC is written                */
static int temp_count = 0;    /* last temporary used: t1, t2, ...         */
static int label_count = 0;   /* last label used: L1, L2, ...             */

static void generate_statement_list(ASTNode *first);
static void generate_statement(ASTNode *statement);
static char *generate_expression(ASTNode *expr);

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

/* Make a new temporary name: "t1", "t2", ... */
static char *new_temp(void)
{
    char buffer[32];
    temp_count++;
    snprintf(buffer, sizeof(buffer), "t%d", temp_count);
    return copy_string(buffer);
}

/* Make a new label number: 1 for L1, 2 for L2, ... */
static int new_label(void)
{
    label_count++;
    return label_count;
}

/* Write one ordinary instruction (indented). */
static void emit(const char *text)
{
    fprintf(output, "    %s\n", text);
}

/* Write a label line such as "L3:" (not indented, so it stands out). */
static void emit_label(int label)
{
    fprintf(output, "L%d:\n", label);
}

/*
 * If an int value is used where a float is needed (e.g. 2 + 1.5, or
 * float f = 3;), add an explicit conversion instruction:
 *     t1 = (float) 2      (Java: (double) 2)
 * Returns the place holding the float value (frees the old place if a
 * conversion was added).
 */
static char *convert_if_needed(char *place, DataType from, DataType to)
{
    char line[300];
    char *temp;

    if (!(from == TYPE_INT && to == TYPE_FLOAT))
        return place;

    temp = new_temp();
    snprintf(line, sizeof(line), "%s = (%s) %s", temp, type_name(TYPE_FLOAT), place);
    emit(line);
    free(place);
    return temp;
}

/* ------------------------------------------------------------------ */
/* Expressions                                                         */
/* ------------------------------------------------------------------ */

static char *generate_binary_op(ASTNode *expr)
{
    char line[300];
    char *left = generate_expression(expr->left);
    char *right = generate_expression(expr->right);
    DataType left_type = expr->left->expr_type;
    DataType right_type = expr->right->expr_type;
    char *result;

    /* mixed int/float arithmetic or comparison: convert the int side */
    if (left_type == TYPE_FLOAT || right_type == TYPE_FLOAT) {
        left = convert_if_needed(left, left_type, TYPE_FLOAT);
        right = convert_if_needed(right, right_type, TYPE_FLOAT);
    }

    result = new_temp();
    snprintf(line, sizeof(line), "%s = %s %s %s", result, left, expr->op, right);
    emit(line);

    free(left);
    free(right);
    return result;
}

static char *generate_unary_op(ASTNode *expr)
{
    char line[300];
    char *operand = generate_expression(expr->operand);
    char *result = new_temp();

    if (expr->op[0] == '!')
        snprintf(line, sizeof(line), "%s = ! %s", result, operand);
    else
        snprintf(line, sizeof(line), "%s = uminus %s", result, operand);
    emit(line);

    free(operand);
    return result;
}

/* Java  sc.nextInt() : read the next input value into a new temporary */
static char *generate_input(ASTNode *expr)
{
    char line[300];
    char *result = new_temp();
    (void) expr;   /* which Scanner it is does not matter: there is only one input */
    snprintf(line, sizeof(line), "read %s", result);
    emit(line);
    return result;
}

static char *generate_expression(ASTNode *expr)
{
    switch (expr->kind) {
        case NODE_INT_LITERAL:
        case NODE_FLOAT_LITERAL:
        case NODE_BOOL_LITERAL:
            return copy_string(expr->literal);      /* a literal is its own place */
        case NODE_IDENTIFIER:
            return copy_string(expr->unique_name);  /* so is a variable */
        case NODE_BINARY_OP:
            return generate_binary_op(expr);
        case NODE_UNARY_OP:
            return generate_unary_op(expr);
        case NODE_INPUT:
            return generate_input(expr);
        default:
            return copy_string("?");                /* never happens for checked code */
    }
}

/* ------------------------------------------------------------------ */
/* Statements                                                          */
/* ------------------------------------------------------------------ */

/* x = value   (used by declarations with an initial value and by assignments) */
static void generate_store(const char *variable, DataType variable_type, ASTNode *value)
{
    char line[300];
    char *place = generate_expression(value);

    place = convert_if_needed(place, value->expr_type, variable_type);
    snprintf(line, sizeof(line), "%s = %s", variable, place);
    emit(line);
    free(place);
}

/*
 *  if (cond) A                    if (cond) A else B
 *  ------------                   ------------------
 *      t = cond                       t = cond
 *      ifFalse t goto L_end           ifFalse t goto L_else
 *      ...A...                        ...A...
 *  L_end:                             goto L_end
 *                                 L_else:
 *                                     ...B...
 *                                 L_end:
 */
static void generate_if(ASTNode *statement)
{
    char line[300];
    char *condition = generate_expression(statement->condition);
    int else_label;
    int end_label;

    if (statement->else_branch == NULL) {
        end_label = new_label();
        snprintf(line, sizeof(line), "ifFalse %s goto L%d", condition, end_label);
        emit(line);
        generate_statement(statement->then_branch);
        emit_label(end_label);
    } else {
        else_label = new_label();
        end_label = new_label();
        snprintf(line, sizeof(line), "ifFalse %s goto L%d", condition, else_label);
        emit(line);
        generate_statement(statement->then_branch);
        snprintf(line, sizeof(line), "goto L%d", end_label);
        emit(line);
        emit_label(else_label);
        generate_statement(statement->else_branch);
        emit_label(end_label);
    }
    free(condition);
}

/*
 *  while (cond) A
 *  --------------
 *  L_start:
 *      t = cond
 *      ifFalse t goto L_end
 *      ...A...
 *      goto L_start
 *  L_end:
 */
static void generate_while(ASTNode *statement)
{
    char line[300];
    int start_label = new_label();
    int end_label = new_label();
    char *condition;

    emit_label(start_label);
    condition = generate_expression(statement->condition);   /* re-evaluated every loop */
    snprintf(line, sizeof(line), "ifFalse %s goto L%d", condition, end_label);
    emit(line);

    generate_statement(statement->body);

    snprintf(line, sizeof(line), "goto L%d", start_label);
    emit(line);
    emit_label(end_label);
    free(condition);
}

/*
 * C printf / scanf are function calls. In TAC a call is written as
 *     param "%d %f\n"        each argument, in order
 *     param t1
 *     param y
 *     call printf, 3         the function and the number of arguments
 * For scanf the arguments are addresses:  param &x  (where to store the value).
 * Expressions in the arguments are computed first, then the params follow.
 */
#define MAX_CALL_ARGUMENTS 32

static void generate_call(const char *function, const char *format, ASTNode *values,
                          int pass_addresses)
{
    char line[600];
    char *places[MAX_CALL_ARGUMENTS];
    int count = 0;
    int i;
    ASTNode *value;

    for (value = values; value != NULL && count < MAX_CALL_ARGUMENTS; value = value->next) {
        if (pass_addresses)
            places[count] = copy_string(value->unique_name);   /* scanf: a variable */
        else
            places[count] = generate_expression(value);       /* printf: any expression */
        count++;
    }

    snprintf(line, sizeof(line), "param %s", format);
    emit(line);
    for (i = 0; i < count; i++) {
        snprintf(line, sizeof(line), "param %s%s", pass_addresses ? "&" : "", places[i]);
        emit(line);
        free(places[i]);
    }
    snprintf(line, sizeof(line), "call %s, %d", function, count + 1);
    emit(line);
}

/*
 * Input. read / cin become one instruction per variable:
 *     read x
 * C scanf becomes a call (see generate_call). Java's sc.nextInt() is an
 * expression: see generate_input.
 */
static void generate_read(ASTNode *read)
{
    char line[300];
    ASTNode *target;

    if (read->literal != NULL) {
        generate_call("scanf", read->literal, read->value, 1);
        return;
    }
    for (target = read->value; target != NULL; target = target->next) {
        snprintf(line, sizeof(line), "read %s", target->unique_name);
        emit(line);
    }
}

/*
 * Output. MiniLang print, C++ cout and Java println become:
 *     print x            a value
 *     print "text"       a string
 *     print "\n"         a line break (endl, or the end of println)
 * C printf becomes a call (see generate_call).
 */
static void generate_print(ASTNode *print)
{
    char line[600];
    ASTNode *item;
    char *place;

    if (print->literal != NULL) {
        generate_call("printf", print->literal, print->value, 0);
        return;
    }

    /* everything else: one instruction per item */
    for (item = print->value; item != NULL; item = item->next) {
        if (item->kind == NODE_STRING_LITERAL) {
            snprintf(line, sizeof(line), "print %s", item->literal);
        } else if (item->kind == NODE_NEWLINE) {
            snprintf(line, sizeof(line), "print \"\\n\"");
        } else {
            place = generate_expression(item);
            snprintf(line, sizeof(line), "print %s", place);
            free(place);
        }
        emit(line);
    }
}

/*  return x   (C / C++)   or   return   (Java's void main) */
static void generate_return(ASTNode *statement)
{
    char line[300];
    char *place;

    if (statement->value == NULL) {
        emit("return");
        return;
    }
    place = generate_expression(statement->value);
    snprintf(line, sizeof(line), "return %s", place);
    emit(line);
    free(place);
}

static void generate_statement(ASTNode *statement)
{
    switch (statement->kind) {
        case NODE_DECLARATION:
            /* "int x;" needs no instruction; "int x = 5;" stores the value */
            if (statement->value != NULL)
                generate_store(statement->unique_name, statement->declared_type,
                               statement->value);
            break;

        case NODE_ASSIGN:
            /* expr_type of an Assign node = the type of the variable
               (set by the semantic analyzer) */
            generate_store(statement->unique_name, statement->expr_type,
                           statement->value);
            break;

        case NODE_IF:
            generate_if(statement);
            break;

        case NODE_WHILE:
            generate_while(statement);
            break;

        case NODE_PRINT:
            generate_print(statement);
            break;

        case NODE_READ:
            generate_read(statement);
            break;

        case NODE_MAIN:
            /* a label marks where the program starts; then the body */
            if (statement->name != NULL && strcmp(statement->name, "main") != 0)
                fprintf(output, "%s.main:\n", statement->name);   /* Java: Main.main: */
            else
                fprintf(output, "main:\n");
            generate_statement(statement->body);
            break;

        case NODE_RETURN:
            generate_return(statement);
            break;

        case NODE_BLOCK:
            /* scopes only matter for checking; the TAC is just the statements */
            generate_statement_list(statement->statements);
            break;

        default:
            break;
    }
}

static void generate_statement_list(ASTNode *first)
{
    ASTNode *statement;
    for (statement = first; statement != NULL; statement = statement->next)
        generate_statement(statement);
}

void generate_tac(ASTNode *program, FILE *out)
{
    output = out;
    temp_count = 0;
    label_count = 0;
    generate_statement_list(program->statements);
}
