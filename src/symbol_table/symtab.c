/*
 * symtab.c
 * Purpose : Implements the symbol table described in symtab.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

static Symbol symbols[MAX_SYMBOLS];  /* every symbol ever declared            */
static int symbol_count = 0;         /* how many entries of the array are used */

/*
 * The scopes that are open right now, outermost first.
 * open_scopes[0] is the global scope (id 0); the last one is the current scope.
 */
#define MAX_DEPTH 100
static int open_scopes[MAX_DEPTH];
static int depth = 0;                /* number of open scopes                  */
static int next_scope_id = 0;        /* id to give the next new scope          */

void symtab_init(void)
{
    symbol_count = 0;
    depth = 0;
    next_scope_id = 0;
    symtab_enter_scope();            /* open the global scope: id 0, level 0   */
}

void symtab_enter_scope(void)
{
    if (depth == MAX_DEPTH) {
        printf("Fatal: blocks nested more than %d levels deep\n", MAX_DEPTH);
        exit(2);
    }
    open_scopes[depth] = next_scope_id;
    next_scope_id++;
    depth++;
}

void symtab_exit_scope(void)
{
    int closing_scope = open_scopes[depth - 1];
    int i;

    /* every symbol of the closing scope can no longer be used */
    for (i = 0; i < symbol_count; i++) {
        if (symbols[i].scope_id == closing_scope)
            symbols[i].active = 0;
    }
    depth--;
}

int symtab_current_level(void)
{
    return depth - 1;
}

/* How many symbols with this name were declared before (in any scope)? */
static int count_symbols_named(const char *name)
{
    int count = 0;
    int i;
    for (i = 0; i < symbol_count; i++) {
        if (strcmp(symbols[i].name, name) == 0)
            count++;
    }
    return count;
}

/* Does the name look like a TAC temporary: 't' followed only by digits (t1, t25)? */
static int looks_like_temporary(const char *name)
{
    int i;
    if (name[0] != 't' || name[1] == '\0')
        return 0;
    for (i = 1; name[i] != '\0'; i++) {
        if (name[i] < '0' || name[i] > '9')
            return 0;
    }
    return 1;
}

Symbol *symtab_insert(const char *name, DataType type, int line)
{
    Symbol *symbol;
    int earlier_with_same_name;
    char buffer[300];

    if (symtab_lookup_current_scope(name) != NULL)
        return NULL;                 /* redeclaration in the same scope */

    if (symbol_count == MAX_SYMBOLS) {
        printf("Fatal: more than %d variables\n", MAX_SYMBOLS);
        exit(2);
    }

    /*
     * Pick the name used in the TAC. Normally it is just the variable name.
     * Two cases need a different name, so that the TAC stays correct:
     *   - an outer block already has an "x" and this block declares its own
     *     "x": the second one becomes "x#2", the third "x#3", ...
     *   - the program uses a name like "t1", which would clash with the
     *     TAC temporaries t1, t2, ...: it becomes "t1#1".
     * '#' cannot appear in an identifier, so these names never clash.
     */
    earlier_with_same_name = count_symbols_named(name);
    if (earlier_with_same_name == 0 && !looks_like_temporary(name))
        snprintf(buffer, sizeof(buffer), "%s", name);
    else
        snprintf(buffer, sizeof(buffer), "%s#%d", name, earlier_with_same_name + 1);

    symbol = &symbols[symbol_count];
    symbol_count++;

    symbol->name = copy_string(name);
    symbol->type = type;
    symbol->scope_id = open_scopes[depth - 1];
    symbol->scope_level = depth - 1;
    symbol->line_declared = line;
    symbol->active = 1;
    symbol->unique_name = copy_string(buffer);
    return symbol;
}

Symbol *symtab_lookup_current_scope(const char *name)
{
    int current_scope = open_scopes[depth - 1];
    int i;
    for (i = 0; i < symbol_count; i++) {
        if (symbols[i].scope_id == current_scope && strcmp(symbols[i].name, name) == 0)
            return &symbols[i];
    }
    return NULL;
}

Symbol *symtab_lookup(const char *name)
{
    int i;
    /*
     * Search from the newest symbol backwards. Active symbols that were
     * declared later belong to more deeply nested open scopes, so the first
     * active match we meet is the innermost visible declaration.
     */
    for (i = symbol_count - 1; i >= 0; i--) {
        if (symbols[i].active && strcmp(symbols[i].name, name) == 0)
            return &symbols[i];
    }
    return NULL;
}

Symbol *symtab_lookup_inactive(const char *name)
{
    int i;
    for (i = symbol_count - 1; i >= 0; i--) {
        if (!symbols[i].active && strcmp(symbols[i].name, name) == 0)
            return &symbols[i];
    }
    return NULL;
}

void symtab_print(void)
{
    int i;
    char scope_text[32];

    if (symbol_count == 0) {
        printf("(no variables declared)\n");
        return;
    }

    printf("%-12s %-8s %-14s %-6s %-6s %s\n",
           "Name", "Type", "Scope", "Level", "Line", "TAC name");
    printf("%-12s %-8s %-14s %-6s %-6s %s\n",
           "----", "----", "-----", "-----", "----", "--------");

    for (i = 0; i < symbol_count; i++) {
        if (symbols[i].scope_id == 0)
            snprintf(scope_text, sizeof(scope_text), "global");
        else
            snprintf(scope_text, sizeof(scope_text), "block #%d", symbols[i].scope_id);

        printf("%-12s %-8s %-14s %-6d %-6d %s\n",
               symbols[i].name,
               type_name(symbols[i].type),
               scope_text,
               symbols[i].scope_level,
               symbols[i].line_declared,
               symbols[i].unique_name);
    }
}

void symtab_free(void)
{
    int i;
    for (i = 0; i < symbol_count; i++) {
        free(symbols[i].name);
        free(symbols[i].unique_name);
    }
    symbol_count = 0;
}
