/*
 * tac.h
 * Purpose : Intermediate code generator. Walks the checked (annotated) AST
 *           and writes Three Address Code (TAC): simple instructions with at
 *           most one operator and up to two operands, such as
 *               t1 = b * 2
 *               ifFalse t2 goto L1
 *           Only called when there were no lexical, syntax or semantic errors.
 */
#ifndef TAC_H
#define TAC_H

#include <stdio.h>
#include "ast/ast.h"

/* Write the TAC for the whole program to `out` (stdout or a file). */
void generate_tac(ASTNode *program, FILE *out);

#endif
