/*
 * interpreter.h
 * Purpose : Runs a program that passed all compiler phases, so the user can
 *           see its output (used by  mcc --run  and by the web terminal).
 *           It walks the checked AST and executes it statement by statement.
 *
 * This is NOT required by the manual (which ends at TAC); it is an extra
 * that makes the web version behave like a real online compiler.
 */
#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "ast/ast.h"

/*
 * Run the program. Its output goes to standard output.
 * Returns 0 if it finished normally, or 1 after a runtime error
 * (division by zero, endless loop); then runtime_error_message and
 * runtime_error_line describe the problem.
 */
int run_program(ASTNode *program);

extern char runtime_error_message[200];
extern int runtime_error_line;

#endif
