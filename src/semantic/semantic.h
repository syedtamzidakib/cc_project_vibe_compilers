/*
 * semantic.h
 * Purpose : The semantic analyzer. It walks the AST built by the parser
 *           and checks the rules that a grammar cannot express:
 *             - undeclared variables          - redeclarations in one scope
 *             - scope violations              - type mismatches in declarations
 *             - invalid assignments           - invalid expressions (wrong operand types)
 *             - if / while conditions must be bool
 *           While walking it fills the symbol table and annotates the AST
 *           (expr_type and unique_name) for the TAC generator.
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast/ast.h"

/* Check the whole program. Errors are counted in semantic_error_count. */
void analyze_program(ASTNode *program);

#endif
