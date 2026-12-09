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
 *   - Input (read, scanf, cin, sc.nextInt()) comes from standard input:
 *     values separated by spaces or new lines. On the web page this is the
 *     text typed in the Input box.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "interpreter.h"

#define MAX_VARIABLES 1000
#define MAX_STEPS 5000000L   /* stops endless loops */
#define MAX_PRINTF_VALUES 32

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
static int stopped = 0;             /* 1 after "return" or a runtime error  */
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
/* Input                                                               */
/* ------------------------------------------------------------------ */

/*
 * Read the next word of the input (characters up to a space or new line).
 * Returns 0 if the input has ended.
 */
static int read_word(char *buffer, size_t size)
{
    int c;
    size_t length = 0;

    fflush(stdout);   /* show what was printed so far before waiting for input */

    c = getchar();
    while (c != EOF && isspace(c))      /* skip spaces and new lines */
        c = getchar();
    if (c == EOF)
        return 0;

    while (c != EOF && !isspace(c)) {
        if (length + 1 < size)
            buffer[length++] = (char) c;
        c = getchar();
    }
    buffer[length] = '\0';
    return 1;
}

/* Does the whole word look like a number that strtoll / strtod accepted? */
static int is_whole_word(const char *word, const char *end)
{
    return end != word && *end == '\0';
}

/* Compare two words, ignoring upper/lower case (Java's nextBoolean accepts TRUE). */
static int same_word_ignoring_case(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char) *a) != tolower((unsigned char) *b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* Read one value of the given type. On a problem, report a runtime error. */
static Value read_value(DataType type, int line)
{
    char word[128];
    char message[200];
    char *end;
    long long whole;
    double real;

    if (!read_word(word, sizeof(word))) {
        runtime_error(line, "the program wants to read a value, but there is no more input "
                            "(on the web page, type the input in the Input box before pressing Run)");
        return make_int(0);
    }

    if (type == TYPE_INT) {
        whole = strtoll(word, &end, 10);
        if (is_whole_word(word, end))
            return make_int(whole);
        snprintf(message, sizeof(message), "the input '%s' is not a valid %s", word, type_name(type));
    } else if (type == TYPE_FLOAT) {
        real = strtod(word, &end);
        if (is_whole_word(word, end))
            return make_float(real);
        snprintf(message, sizeof(message), "the input '%s' is not a valid %s", word, type_name(type));
    } else {
        /* bool: C++ cin reads 0 / 1; Java and MiniLang read true / false */
        if (current_language == LANG_CPP) {
            if (strcmp(word, "0") == 0 || strcmp(word, "1") == 0)
                return make_bool(word[0] == '1');
            snprintf(message, sizeof(message), "the input '%s' is not a valid bool (C++ cin reads 0 or 1)", word);
        } else {
            if (same_word_ignoring_case(word, "true") || same_word_ignoring_case(word, "false"))
                return make_bool(same_word_ignoring_case(word, "true"));
            snprintf(message, sizeof(message), "the input '%s' is not a valid %s (use true or false)",
                     word, type_name(type));
        }
    }
    runtime_error(line, message);
    return make_int(0);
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
        case NODE_INPUT:
            /* Java: sc.nextInt() / nextDouble() / nextBoolean() */
            return read_value(expr->declared_type, expr->line);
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
 * For a C printf format, each %d / %i / %f is replaced by the next value
 * in `values` (count of them), and %% by %.
 */
static void print_string(const char *literal, int is_printf_format, Value *values, int count)
{
    char one[2] = { 0, 0 };
    char buffer[64];
    size_t i;
    size_t end = strlen(literal) - 1;   /* position of the closing quote */
    int next_value = 0;
    Value value;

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
            if (literal[i] == '%') {
                output_text("%");
                continue;
            }
            value = (next_value < count) ? values[next_value] : make_int(0);
            next_value++;
            if (literal[i] == 'f')
                snprintf(buffer, sizeof(buffer), "%f", as_double(value));
            else
                snprintf(buffer, sizeof(buffer), "%lld", value.int_value);   /* %d, %i */
            output_text(buffer);
        } else {
            one[0] = c;
            output_text(one);
        }
    }
}

static void execute_print(ASTNode *print)
{
    ASTNode *item;
    Value values[MAX_PRINTF_VALUES];
    int count = 0;
    Value value = make_int(0);

    /* C printf: compute all the values first, then fill them into the format */
    if (print->literal != NULL) {
        for (item = print->value; item != NULL && count < MAX_PRINTF_VALUES; item = item->next)
            values[count++] = evaluate(item);
        if (!stopped)
            print_string(print->literal, 1, values, count);
        return;
    }

    for (item = print->value; item != NULL && !stopped; item = item->next) {
        if (item->kind == NODE_STRING_LITERAL)
            print_string(item->literal, 0, NULL, 0);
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

/* read / scanf / cin: read one value for each variable, in order. */
static void execute_read(ASTNode *read)
{
    ASTNode *target;
    Value value;

    for (target = read->value; target != NULL && !stopped; target = target->next) {
        value = read_value(target->expr_type, read->line);
        if (!stopped)
            set_variable(target->unique_name, convert_for_store(value, target->expr_type));
    }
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
            if (statement->declared_type == TYPE_SCANNER)
                break;   /* Scanner sc = new Scanner(System.in); - nothing to store */
            if (statement->value != NULL)
                value = evaluate(statement->value);
            else if (statement->declared_type == TYPE_FLOAT)
                value = make_float(0.0);
            else if (statement->declared_type == TYPE_BOOL)
                value = make_bool(0);
            else
                value = make_int(0);
            if (!stopped)
                set_variable(statement->unique_name,
                             convert_for_store(value, statement->declared_type));
            break;

        case NODE_ASSIGN:
            value = evaluate(statement->value);
            if (!stopped)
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

        case NODE_READ:
            execute_read(statement);
            break;

        case NODE_BLOCK:
            execute_list(statement->statements);
            break;

        case NODE_MAIN:
            execute_statement(statement->body);
            break;

        case NODE_RETURN:
            if (statement->value != NULL)
                evaluate(statement->value);
            stopped = 1;   /* the program ends here (not an error) */
            break;

        default:
            break;
    }
}

int run_program(ASTNode *program)
{
    ASTNode *item;
    ASTNode *main_function = NULL;

    variable_count = 0;
    steps = 0;
    characters_printed = 0;
    current_line = 0;
    stopped = 0;
    had_runtime_error = 0;
    last_char_printed = '\n';

    /*
     * Top-level declarations and statements run first, from top to bottom
     * (a program written like the manual's sample has only these).
     * Then main() runs, if the program has one.
     */
    for (item = program->statements; item != NULL && !stopped; item = item->next) {
        if (item->kind == NODE_MAIN)
            main_function = item;
        else
            execute_statement(item);
    }
    if (main_function != NULL && !stopped)
        execute_statement(main_function);

    /* make sure whatever comes next starts on a new line */
    if (last_char_printed != '\n')
        fputs("\n", stdout);

    return had_runtime_error ? 1 : 0;
}
