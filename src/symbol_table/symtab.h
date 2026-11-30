/*
 * symtab.h
 * Purpose : The symbol table - remembers every declared variable:
 *           its name, type, scope and the line where it was declared.
 *
 * Design (kept simple on purpose):
 *   - All symbols are stored in one array, in the order they are declared.
 *   - Each { } block gets a scope id (0 = global, 1, 2, ...) and a
 *     nesting level (0 = global, 1 = inside one block, ...).
 *   - When a block ends, its symbols are marked "inactive" instead of
 *     being deleted. Inactive symbols cannot be used any more, but we keep
 *     them so we can (a) print the full table at the end and
 *     (b) tell the difference between "never declared" and
 *     "declared, but in a block that has already ended" (scope violation).
 * Used by : semantic.c
 */
#ifndef SYMTAB_H
#define SYMTAB_H

#include "common/common.h"

#define MAX_SYMBOLS 1000

typedef struct {
    char *name;          /* variable name as written, e.g. "x"                */
    DataType type;       /* int / float / bool                                */
    int scope_id;        /* which block: 0 = global, 1, 2, ... in order opened */
    int scope_level;     /* nesting depth: 0 = global, 1 = inside one { }     */
    int line_declared;   /* for error messages                                */
    int active;          /* 1 while its block is open, 0 after the block ends */
    char *unique_name;   /* name used in the TAC: "x", or "x#2" if another
                            variable called x was declared earlier;
                            see symtab_insert                         */
} Symbol;

/* Start with an empty table and the global scope open. */
void symtab_init(void);

/* Open a new scope when a { block starts. */
void symtab_enter_scope(void);

/* Close the current scope when a } block ends; its symbols become inactive. */
void symtab_exit_scope(void);

/* The nesting level we are in right now (0 = global). */
int symtab_current_level(void);

/*
 * Add a variable to the current scope.
 * Returns the new symbol, or NULL if it is a redeclaration
 * (same name already declared in the SAME scope).
 */
Symbol *symtab_insert(const char *name, DataType type, int line);

/* Find a variable declared in the current scope only (for redeclaration checks). */
Symbol *symtab_lookup_current_scope(const char *name);

/* Find the visible variable with this name: innermost open scope first. NULL if none. */
Symbol *symtab_lookup(const char *name);

/* Find a variable with this name in a scope that has already ended (scope violation check). */
Symbol *symtab_lookup_inactive(const char *name);

/* Print the whole table (all scopes) as a text table. */
void symtab_print(void);

/* Free all memory used by the table. */
void symtab_free(void);

#endif
