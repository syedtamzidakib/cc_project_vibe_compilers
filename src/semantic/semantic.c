/*
 * semantic.c
 * Purpose : Implements the semantic analyzer described in semantic.h.
 *
 * Type rules of our language (see docs/DECISIONS.md):
 *   + - * /        int,int -> int    if either side is float -> float   (bool not allowed)
 *   %              int,int -> int    (only int)
 *   < > <= >=      numbers -> bool
 *   == !=          two numbers, or two bools -> bool
 *   && || !        bool -> bool      (numbers not allowed)
 *   unary -        int -> int, float -> float
 *   x = value      types must be equal, except an int value may go into a float variable
 *   if / while     condition must be bool
 */
#include <stdio.h>
#include <string.h>
#include "semantic.h"
#include "symbol_table/symtab.h"

static void check_statement_list(ASTNode *first);
static void check_statement(ASTNode *statement);
static DataType check_expression(ASTNode *expr);

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */

static int is_numeric(DataType type)
{
    return type == TYPE_INT || type == TYPE_FLOAT;
}

/* Can a value of type `value` be stored in a variable of type `target`? */
static int is_assignable(DataType target, DataType value)
{
    if (target == value)
        return 1;
    if (target == TYPE_FLOAT && value == TYPE_INT)
        return 1;   /* widening: 5 can be stored as 5.0 */
    return 0;
}

/*
 * Find the visible symbol for a variable that is being USED.
 * Reports "not declared" or "scope violation" if it cannot be found.
 */
static Symbol *find_variable(const char *name, int line)
{
    Symbol *symbol = symtab_lookup(name);
    Symbol *old_symbol;

    if (symbol != NULL)
        return symbol;

    /* Not visible. Was it declared in a block that has already ended? */
    old_symbol = symtab_lookup_inactive(name);
    if (old_symbol != NULL) {
        report_error(PHASE_SEMANTIC, line,
                     "scope violation: variable '%s' is used outside its scope "
                     "(it was declared at line %d inside a block that has already ended)",
                     name, old_symbol->line_declared);
    } else {
        report_error(PHASE_SEMANTIC, line,
                     "undeclared variable: '%s' is used but has not been declared", name);
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* Expressions: return the type of the expression and store it in the  */
/* node (expr_type). TYPE_ERROR means "an error was already reported", */
/* so the caller stays quiet and we get one message per mistake.        */
/* ------------------------------------------------------------------ */

static DataType check_binary_op(ASTNode *expr)
{
    DataType left = check_expression(expr->left);
    DataType right = check_expression(expr->right);
    const char *op = expr->op;

    if (left == TYPE_ERROR || right == TYPE_ERROR)
        return TYPE_ERROR;

    /* arithmetic: + - * / */
    if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 ||
        strcmp(op, "*") == 0 || strcmp(op, "/") == 0) {
        if (is_numeric(left) && is_numeric(right)) {
            if (left == TYPE_FLOAT || right == TYPE_FLOAT)
                return TYPE_FLOAT;
            return TYPE_INT;
        }
        report_error(PHASE_SEMANTIC, expr->line,
                     "invalid expression: arithmetic operator '%s' cannot be applied to %s and %s",
                     op, type_name(left), type_name(right));
        return TYPE_ERROR;
    }

    /* remainder: % works on whole numbers only */
    if (strcmp(op, "%") == 0) {
        if (left == TYPE_INT && right == TYPE_INT)
            return TYPE_INT;
        report_error(PHASE_SEMANTIC, expr->line,
                     "invalid expression: operator '%%' needs two int operands, but got %s and %s",
                     type_name(left), type_name(right));
        return TYPE_ERROR;
    }

    /* ordering comparisons: < > <= >= */
    if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
        strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
        if (is_numeric(left) && is_numeric(right))
            return TYPE_BOOL;
        report_error(PHASE_SEMANTIC, expr->line,
                     "invalid expression: relational operator '%s' cannot compare %s and %s",
                     op, type_name(left), type_name(right));
        return TYPE_ERROR;
    }

    /* equality: == != */
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        if ((is_numeric(left) && is_numeric(right)) ||
            (left == TYPE_BOOL && right == TYPE_BOOL))
            return TYPE_BOOL;
        report_error(PHASE_SEMANTIC, expr->line,
                     "invalid expression: operator '%s' cannot compare %s with %s",
                     op, type_name(left), type_name(right));
        return TYPE_ERROR;
    }

    /* logical: && || */
    if (left == TYPE_BOOL && right == TYPE_BOOL)
        return TYPE_BOOL;
    report_error(PHASE_SEMANTIC, expr->line,
                 "invalid expression: logical operator '%s' needs bool operands, but got %s and %s",
                 op, type_name(left), type_name(right));
    return TYPE_ERROR;
}

static DataType check_unary_op(ASTNode *expr)
{
    DataType operand = check_expression(expr->operand);

    if (operand == TYPE_ERROR)
        return TYPE_ERROR;

    if (strcmp(expr->op, "!") == 0) {
        if (operand == TYPE_BOOL)
            return TYPE_BOOL;
        report_error(PHASE_SEMANTIC, expr->line,
                     "invalid expression: logical operator '!' needs a bool operand, but got %s",
                     type_name(operand));
        return TYPE_ERROR;
    }

    /* unary minus */
    if (is_numeric(operand))
        return operand;
    report_error(PHASE_SEMANTIC, expr->line,
                 "invalid expression: unary '-' cannot be applied to %s",
                 type_name(operand));
    return TYPE_ERROR;
}

static DataType check_expression(ASTNode *expr)
{
    DataType type = TYPE_ERROR;
    Symbol *symbol;

    switch (expr->kind) {
        case NODE_INT_LITERAL:
            type = TYPE_INT;
            break;
        case NODE_FLOAT_LITERAL:
            type = TYPE_FLOAT;
            break;
        case NODE_BOOL_LITERAL:
            type = TYPE_BOOL;
            break;
        case NODE_IDENTIFIER:
            symbol = find_variable(expr->name, expr->line);
            if (symbol != NULL) {
                type = symbol->type;
                expr->unique_name = copy_string(symbol->unique_name);
            }
            break;
        case NODE_BINARY_OP:
            type = check_binary_op(expr);
            break;
        case NODE_UNARY_OP:
            type = check_unary_op(expr);
            break;
        case NODE_INPUT:
            /* Java: sc.nextInt() - sc must be a Scanner; the value has the type asked for */
            symbol = find_variable(expr->name, expr->line);
            if (symbol != NULL && symbol->type != TYPE_SCANNER) {
                report_error(PHASE_SEMANTIC, expr->line,
                             "'%s' is not a Scanner (declare one with: Scanner %s = new Scanner(System.in);)",
                             expr->name, expr->name);
            } else if (symbol != NULL) {
                type = expr->declared_type;
            }
            break;
        default:
            break;   /* statements never reach here */
    }

    expr->expr_type = type;   /* annotate the AST */
    return type;
}

/* ------------------------------------------------------------------ */
/* Statements                                                          */
/* ------------------------------------------------------------------ */

static void check_declaration(ASTNode *decl)
{
    DataType value_type = TYPE_NONE;
    Symbol *symbol;
    Symbol *existing;

    /* Check the initial value first: in "int x = x + 1;" the new x is not visible yet. */
    if (decl->value != NULL)
        value_type = check_expression(decl->value);

    symbol = symtab_insert(decl->name, decl->declared_type, decl->line);
    if (symbol == NULL) {
        existing = symtab_lookup_current_scope(decl->name);
        report_error(PHASE_SEMANTIC, decl->line,
                     "redeclaration: variable '%s' is already declared in this scope (at line %d)",
                     decl->name, existing->line_declared);
        return;
    }
    decl->unique_name = copy_string(symbol->unique_name);

    if (decl->value != NULL && value_type != TYPE_ERROR &&
        !is_assignable(decl->declared_type, value_type)) {
        report_error(PHASE_SEMANTIC, decl->line,
                     "type mismatch: cannot initialize %s variable '%s' with a value of type %s",
                     type_name(decl->declared_type), decl->name, type_name(value_type));
    }
}

static void check_assign(ASTNode *assign)
{
    Symbol *symbol = find_variable(assign->name, assign->line);
    DataType value_type = check_expression(assign->value);

    if (symbol == NULL)
        return;   /* already reported */
    assign->unique_name = copy_string(symbol->unique_name);
    assign->expr_type = symbol->type;   /* remember the variable's type for the TAC */

    if (value_type != TYPE_ERROR && !is_assignable(symbol->type, value_type)) {
        report_error(PHASE_SEMANTIC, assign->line,
                     "invalid assignment: cannot assign a value of type %s to %s variable '%s'",
                     type_name(value_type), type_name(symbol->type), assign->name);
    }
}

/* The condition of an if / while must be a bool expression. */
static void check_condition(ASTNode *condition, const char *statement_name)
{
    DataType type = check_expression(condition);
    if (type != TYPE_ERROR && type != TYPE_BOOL) {
        report_error(PHASE_SEMANTIC, condition->line,
                     "type mismatch: condition of '%s' must be %s, but it is %s",
                     statement_name, type_name(TYPE_BOOL), type_name(type));
    }
}

/* One conversion of a printf / scanf format against its value (number = 1, 2, ...). */
static void check_conversion(ASTNode *statement, const char *function, int is_scanf,
                             char conversion, int number, DataType value_type)
{
    if (value_type == TYPE_ERROR)
        return;   /* already reported */

    if (conversion == 'f' && value_type != TYPE_FLOAT) {
        report_error(PHASE_SEMANTIC, statement->line,
                     "%s: conversion %d ('%%f') expects a float value, but it gets %s",
                     function, number, type_name(value_type));
    } else if (conversion != 'f' && value_type == TYPE_FLOAT) {
        report_error(PHASE_SEMANTIC, statement->line,
                     "%s: conversion %d ('%%%c') expects an int value, but it gets float (use %%f)",
                     function, number, conversion);
    } else if (conversion != 'f' && value_type == TYPE_BOOL && is_scanf) {
        report_error(PHASE_SEMANTIC, statement->line,
                     "scanf: conversion %d cannot read into a bool variable (read an int instead)",
                     number);
    }
    /* printf("%d", b) with a bool b is fine: C prints it as 0 or 1 */
}

/*
 * C only: a printf / scanf format string must match its values, in order:
 *     printf("%d %f\n", x, y);   x must be int (or bool), y must be float
 *     scanf("%d %f", &x, &y);    the same, and bool cannot be read
 * "%%" is a percent sign, not a conversion.
 * The values are statement->value, statement->value->next, ...
 * (their types were stored in expr_type by the caller).
 */
static void check_format(ASTNode *statement, const char *function, int is_scanf)
{
    const char *format = statement->literal;
    ASTNode *value = statement->value;
    ASTNode *item;
    int value_count = 0;
    int conversion_count = 0;
    int i;

    for (item = statement->value; item != NULL; item = item->next)
        value_count++;

    for (i = 0; format[i] != '\0'; i++) {
        char conversion;

        if (format[i] != '%')
            continue;
        conversion = format[i + 1];
        i++;
        if (conversion == '%')
            continue;   /* "%%" */
        if (conversion != 'd' && conversion != 'i' && conversion != 'f') {
            report_error(PHASE_SEMANTIC, statement->line,
                         "%s: unsupported conversion '%%%c' (supported: %%d, %%i, %%f)",
                         function, conversion);
            return;
        }
        conversion_count++;
        if (value != NULL) {
            check_conversion(statement, function, is_scanf, conversion, conversion_count,
                             value->expr_type);
            value = value->next;
        }
    }

    if (conversion_count != value_count) {
        report_error(PHASE_SEMANTIC, statement->line,
                     "%s: the format has %d conversion(s) but %d value(s) are given",
                     function, conversion_count, value_count);
    }
}

/* Print statement: check every expression in the list of items. */
static void check_print(ASTNode *print)
{
    ASTNode *item;

    for (item = print->value; item != NULL; item = item->next) {
        /* strings and line breaks have nothing to check */
        if (item->kind == NODE_STRING_LITERAL || item->kind == NODE_NEWLINE)
            continue;
        if (check_expression(item) == TYPE_SCANNER) {
            report_error(PHASE_SEMANTIC, item->line, "a Scanner cannot be printed");
            item->expr_type = TYPE_ERROR;
        }
    }

    if (print->literal != NULL)     /* a C printf with a format string */
        check_format(print, "printf", 0);
}

/* Read statement (read / scanf / cin): every target must be a declared variable. */
static void check_read(ASTNode *read)
{
    ASTNode *target;
    Symbol *symbol;

    for (target = read->value; target != NULL; target = target->next) {
        symbol = find_variable(target->name, target->line);
        if (symbol == NULL) {
            target->expr_type = TYPE_ERROR;
            continue;
        }
        target->unique_name = copy_string(symbol->unique_name);
        target->expr_type = symbol->type;
        if (symbol->type == TYPE_SCANNER) {
            report_error(PHASE_SEMANTIC, target->line,
                         "cannot read a value into the Scanner '%s'", target->name);
            target->expr_type = TYPE_ERROR;
        }
    }

    if (read->literal != NULL)      /* a C scanf with a format string */
        check_format(read, "scanf", 1);
}

/* return: in C / C++ main() returns int, so the value must be an int. */
static void check_return(ASTNode *statement)
{
    DataType type;

    if (statement->value == NULL)
        return;   /* "return;" - only allowed in Java, checked by the language checker */

    type = check_expression(statement->value);
    if (type != TYPE_ERROR && type != TYPE_INT)
        report_error(PHASE_SEMANTIC, statement->line,
                     "type mismatch: main() returns int, but the return value is %s",
                     type_name(type));
}

static void check_statement(ASTNode *statement)
{
    switch (statement->kind) {
        case NODE_DECLARATION:
            check_declaration(statement);
            break;
        case NODE_ASSIGN:
            check_assign(statement);
            break;
        case NODE_IF:
            check_condition(statement->condition, "if");
            check_statement(statement->then_branch);
            if (statement->else_branch != NULL)
                check_statement(statement->else_branch);
            break;
        case NODE_WHILE:
            check_condition(statement->condition, "while");
            check_statement(statement->body);
            break;
        case NODE_PRINT:
            check_print(statement);
            break;
        case NODE_READ:
            check_read(statement);
            break;
        case NODE_MAIN:
            /* the body of main() is a block, so it gets its own scope */
            check_statement(statement->body);
            break;
        case NODE_RETURN:
            check_return(statement);
            break;
        case NODE_BLOCK:
            /* a { } block has its own scope */
            symtab_enter_scope();
            check_statement_list(statement->statements);
            symtab_exit_scope();
            break;
        default:
            break;
    }
}

static void check_statement_list(ASTNode *first)
{
    ASTNode *statement;
    for (statement = first; statement != NULL; statement = statement->next)
        check_statement(statement);
}

void analyze_program(ASTNode *program)
{
    symtab_init();   /* opens the global scope */
    check_statement_list(program->statements);
    /* the global scope stays open so the table can be printed afterwards */
}
