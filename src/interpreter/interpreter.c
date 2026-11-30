/*
 * interpreter.c
 * Purpose : Implements run_program() from interpreter.h.
 *
 * How it works:
 *   - Every value is a Value: its type plus the number it holds
 *     (bool is stored as 0 / 1 in int_value).
 *   - Variables are kept in a simple array, found by their TAC name
 *     (unique_name), which is already different for shadowed variables.
 *   - execute_statement() runs one statement; evaluate() computes the value
 *     of an expression. Both call themselves for the parts (recursion),
 *     just like the semantic analyzer and the TAC generator.
 *   - Printing follows the selected language: C printf formats, C++ cout,
 *     Java println, MiniLang print.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interpreter.h"

#define MAX_VARIABLES 1000
#define MAX_STEPS 5000000L   /* stops endless loops */

typedef struct {
    DataType type;           /* TYPE_INT, TYPE_FLOAT or TYPE_BOOL      */
    long long int_value;     /* int, and bool as 0 / 1                 */
    double float_value;      /* float (double in Java)                 */
} Value;

typedef struct {
    const char *name;        /* the variable's unique_name (not copied) */
    Value value;
} Variable;

static Variable variables[MAX_VARIABLES];
static int variable_count = 0;

static long steps = 0;              /* statements executed so far           */
static int stopped = 0;             /* 1 after a runtime error              */
static int current_line = 0;        /* line of the statement being run      */
static int had_runtime_error = 0;
static char last_char_printed = '\n';

char runtime_error_message[200] = "";
int runtime_error_line = 0;

static void execute_statement(ASTNode *statement);
static Value evaluate(ASTNode *expr);

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */

static void runtime_error(int line, const char *message)
{
    if (had_runtime_error)
        return;   /* keep the first error */
    had_runtime_error = 1;
    stopped = 1;
    runtime_error_line = line;
    snprintf(runtime_error_message, sizeof(runtime_error_message), "%s", message);
}

static Value make_int(long long number)
{
    Value value = { TYPE_INT, number, 0.0 };
    return value;
}

static Value make_float(double number)
{
    Value value = { TYPE_FLOAT, 0, number };
    return value;
}

static Value make_bool(int truth)
{
    Value value = { TYPE_BOOL, truth ? 1 : 0, 0.0 };
    return value;
}

/* The value as a double (an int 5 becomes 5.0). */
static double as_double(Value value)
{
    if (value.type == TYPE_FLOAT)
        return value.float_value;
    return (double) value.int_value;
}

/*
 * Every piece of program output goes through here, so we know the last
 * character and can stop a program that prints far too much (the web
 * page would not be able to show megabytes of output).
 */
#define MAX_OUTPUT 100000L
static long characters_printed = 0;

static void output_text(const char *text)
{
    size_t length = strlen(text);

    if (stopped)
        return;
    characters_printed += (long) length;
    if (characters_printed > MAX_OUTPUT) {
        runtime_error(current_line, "the program printed too much output (more than 100,000 characters)");
        return;
    }
    fputs(text, stdout);
    if (length > 0)
        last_char_printed = text[length - 1];
}

/* ------------------------------------------------------------------ */
/* Variables                                                           */
/* ------------------------------------------------------------------ */

static Variable *find_variable(const char *name)
{
    int i;
    for (i = 0; i < variable_count; i++) {
        if (strcmp(variables[i].name, name) == 0)
            return &variables[i];
    }
    return NULL;
}

/* Create the variable (or reset it, e.g. a declaration inside a loop runs again). */
static void set_variable(const char *name, Value value)
{
    Variable *variable = find_variable(name);
    if (variable == NULL) {
        if (variable_count == MAX_VARIABLES) {
            runtime_error(0, "too many variables");
            return;
        }
        variable = &variables[variable_count];
        variable_count++;
        variable->name = name;
    }
    variable->value = value;
}

/* Convert a value to the type of the variable it is stored in (int -> float). */
static Value convert_for_store(Value value, DataType target)
{
    if (target == TYPE_FLOAT && value.type == TYPE_INT)
        return make_float((double) value.int_value);
    return value;
}

/* ------------------------------------------------------------------ */
/* Expressions                                                         */
/* ------------------------------------------------------------------ */

static Value evaluate_binary(ASTNode *expr)
{
    const char *op = expr->op;
    Value left;
    Value right;
    int use_float;

    /*
     * && and || stop early, like in C, C++ and Java:
     * in  x != 0 && 10 / x > 1  the division is skipped when x is 0.
     */
    if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
        left = evaluate(expr->left);
        if (strcmp(op, "&&") == 0 && !left.int_value)
            return make_bool(0);
        if (strcmp(op, "||") == 0 && left.int_value)
            return make_bool(1);
        right = evaluate(expr->right);
        return make_bool(right.int_value != 0);
    }

    left = evaluate(expr->left);
    right = evaluate(expr->right);
    if (stopped)
        return make_int(0);

    /* if either side is a float, calculate with doubles */
    use_float = (left.type == TYPE_FLOAT || right.type == TYPE_FLOAT);

    if (strcmp(op, "+") == 0)
        return use_float ? make_float(as_double(left) + as_double(right))
                         : make_int(left.int_value + right.int_value);
    if (strcmp(op, "-") == 0)
        return use_float ? make_float(as_double(left) - as_double(right))
                         : make_int(left.int_value - right.int_value);
    if (strcmp(op, "*") == 0)
        return use_float ? make_float(as_double(left) * as_double(right))
                         : make_int(left.int_value * right.int_value);
    if (strcmp(op, "/") == 0) {
        if (as_double(right) == 0.0) {
            runtime_error(expr->line, "division by zero");
            return make_int(0);
        }
        return use_float ? make_float(as_double(left) / as_double(right))
                         : make_int(left.int_value / right.int_value);   /* whole-number division */
    }
    if (strcmp(op, "%") == 0) {
        if (right.int_value == 0) {
            runtime_error(expr->line, "remainder (%) by zero");
            return make_int(0);
        }
        return make_int(left.int_value % right.int_value);
    }

    /* comparisons */
    if (strcmp(op, "<") == 0)  return make_bool(as_double(left) <  as_double(right));
    if (strcmp(op, ">") == 0)  return make_bool(as_double(left) >  as_double(right));
    if (strcmp(op, "<=") == 0) return make_bool(as_double(left) <= as_double(right));
    if (strcmp(op, ">=") == 0) return make_bool(as_double(left) >= as_double(right));
    if (strcmp(op, "==") == 0) return make_bool(as_double(left) == as_double(right));
    return make_bool(as_double(left) != as_double(right));   /* != */
}

static Value evaluate(ASTNode *expr)
{
    Variable *variable;
    Value operand;

    switch (expr->kind) {
        case NODE_INT_LITERAL:
            return make_int(atoll(expr->literal));
        case NODE_FLOAT_LITERAL:
            return make_float(atof(expr->literal));
        case NODE_BOOL_LITERAL:
            return make_bool(strcmp(expr->literal, "true") == 0);
        case NODE_IDENTIFIER:
            variable = find_variable(expr->unique_name);
            if (variable == NULL)   /* declared but never given a value */
                return expr->expr_type == TYPE_FLOAT ? make_float(0.0) : make_int(0);
            return variable->value;
        case NODE_UNARY_OP:
            operand = evaluate(expr->operand);
            if (expr->op[0] == '!')
                return make_bool(!operand.int_value);
            if (operand.type == TYPE_FLOAT)
                return make_float(-operand.float_value);
            return make_int(-operand.int_value);
        case NODE_BINARY_OP:
            return evaluate_binary(expr);
        default:
            return make_int(0);
    }
}

/* ------------------------------------------------------------------ */
/* Printing (the format depends on the selected language)              */
/* ------------------------------------------------------------------ */

/* Java prints doubles in the shortest form that keeps the value, always with a dot: 2.5, 3.0 */
static void format_java_double(double number, char *buffer, size_t size)
{
    int precision;
    for (precision = 1; precision <= 17; precision++) {
        snprintf(buffer, size, "%.*g", precision, number);
        if (strtod(buffer, NULL) == number)
            break;
    }
    if (strchr(buffer, '.') == NULL && strchr(buffer, 'e') == NULL &&
        strchr(buffer, 'n') == NULL && strchr(buffer, 'i') == NULL)
        strncat(buffer, ".0", size - strlen(buffer) - 1);
}

static void print_value(Value value)
{
    char buffer[64];

    if (value.type == TYPE_INT) {
        snprintf(buffer, sizeof(buffer), "%lld", value.int_value);
    } else if (value.type == TYPE_BOOL) {
        /* C and C++ print a bool as 1 / 0; Java and MiniLang as true / false */
        if (current_language == LANG_C || current_language == LANG_CPP)
            snprintf(buffer, sizeof(buffer), "%lld", value.int_value);
        else
            snprintf(buffer, sizeof(buffer), "%s", value.int_value ? "true" : "false");
    } else if (current_language == LANG_JAVA) {
        format_java_double(value.float_value, buffer, sizeof(buffer));
    } else {
        snprintf(buffer, sizeof(buffer), "%g", value.float_value);   /* like C++ cout */
    }
    output_text(buffer);
}

/*
 * Print a string literal as written in the source ("Sum:\n", with quotes),
 * turning escape sequences like \n into real characters.
 * In C printf mode, %d / %i / %f are replaced by `value` and %% by %.
 */
static void print_string(const char *literal, int is_printf_format, Value value)
{
    char one[2] = { 0, 0 };
    char buffer[64];
    size_t i;
    size_t end = strlen(literal) - 1;   /* position of the closing quote */

    for (i = 1; i < end; i++) {
        char c = literal[i];
        if (c == '\\' && i + 1 < end) {
            i++;
            switch (literal[i]) {
                case 'n':  one[0] = '\n'; break;
                case 't':  one[0] = '\t'; break;
                case '0':  one[0] = '\0'; break;
                default:   one[0] = literal[i]; break;   /* \\  \"  \' */
            }
            output_text(one);
        } else if (c == '%' && is_printf_format && i + 1 < end) {
            i++;
            if (literal[i] == 'f') {
                snprintf(buffer, sizeof(buffer), "%f", as_double(value));
                output_text(buffer);
            } else if (literal[i] == 'd' || literal[i] == 'i') {
                snprintf(buffer, sizeof(buffer), "%lld", value.int_value);
                output_text(buffer);
            } else {
                output_text("%");   /* %% */
            }
        } else {
            one[0] = c;
            output_text(one);
        }
    }
}

static void execute_print(ASTNode *print)
{
    ASTNode *item;
    Value value = make_int(0);

    /* C printf: the format string, with the value filled in */
    if (print->literal != NULL) {
        if (print->value != NULL)
            value = evaluate(print->value);
        if (!stopped)
            print_string(print->literal, 1, value);
        return;
    }

    for (item = print->value; item != NULL && !stopped; item = item->next) {
        if (item->kind == NODE_STRING_LITERAL)
            print_string(item->literal, 0, value);
        else if (item->kind == NODE_NEWLINE)
            output_text("\n");
        else {
            value = evaluate(item);
            if (!stopped)
                print_value(value);
        }
    }

    /* MiniLang's  print x;  prints one value per line */
    if (current_language == LANG_MINI && !stopped)
        output_text("\n");
}

/* ------------------------------------------------------------------ */
/* Statements                                                          */
/* ------------------------------------------------------------------ */

static void execute_list(ASTNode *first)
{
    ASTNode *statement;
    for (statement = first; statement != NULL && !stopped; statement = statement->next)
        execute_statement(statement);
}

static void execute_statement(ASTNode *statement)
{
    Value value;

    steps++;
    current_line = statement->line;
    if (steps > MAX_STEPS) {
        runtime_error(statement->line,
                      "the program ran too long (more than 5,000,000 steps) - is there an endless loop?");
        return;
    }

    switch (statement->kind) {
        case NODE_DECLARATION:
            if (statement->value != NULL)
                value = evaluate(statement->value);
            else if (statement->declared_type == TYPE_FLOAT)
                value = make_float(0.0);
            else if (statement->declared_type == TYPE_BOOL)
                value = make_bool(0);
            else
                value = make_int(0);
            set_variable(statement->unique_name,
                         convert_for_store(value, statement->declared_type));
            break;

        case NODE_ASSIGN:
            value = evaluate(statement->value);
            set_variable(statement->unique_name,
                         convert_for_store(value, statement->expr_type));
            break;

        case NODE_IF:
            value = evaluate(statement->condition);
            if (stopped)
                break;
            if (value.int_value)
                execute_statement(statement->then_branch);
            else if (statement->else_branch != NULL)
                execute_statement(statement->else_branch);
            break;

        case NODE_WHILE:
            while (!stopped) {
                value = evaluate(statement->condition);
                if (stopped || !value.int_value)
                    break;
                execute_statement(statement->body);
                steps++;   /* count the loop itself too, so an empty loop also stops */
                if (steps > MAX_STEPS)
                    runtime_error(statement->line,
                                  "the program ran too long (more than 5,000,000 steps) - is there an endless loop?");
            }
            break;

        case NODE_PRINT:
            execute_print(statement);
            break;

        case NODE_BLOCK:
            execute_list(statement->statements);
            break;

        default:
            break;
    }
}

int run_program(ASTNode *program)
{
    variable_count = 0;
    steps = 0;
    characters_printed = 0;
    current_line = 0;
    stopped = 0;
    had_runtime_error = 0;
    last_char_printed = '\n';

    /* run the statements from top to bottom */
    execute_list(program->statements);

    /* make sure whatever comes next starts on a new line */
    if (last_char_printed != '\n')
        fputs("\n", stdout);

    return had_runtime_error ? 1 : 0;
}
