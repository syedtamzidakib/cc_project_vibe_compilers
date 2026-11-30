/*
 * parser.y  -  Syntax Analyzer (Bison specification)
 *
 * Purpose : Checks that the token stream from the lexer follows the grammar
 *           (Context-Free Grammar) and builds the Abstract Syntax Tree (AST)
 *           while doing so. Syntax errors are reported with line numbers,
 *           and the special `error` token lets the parser recover and keep
 *           going so that several errors can be reported in one run.
 * Output  : the global variable ast_root (the whole program as an AST).
 *
 * ONE grammar for all four languages (MiniLang, C, C++, Java).
 * Every language is written like the manual's sample program: statements
 * from top to bottom. The core - declarations, assignment, expressions,
 * if, if-else, while, blocks - is the same in all of them. The parts that
 * differ are:
 *     output     : print x;  printf("%d", x);  cout << x;  System.out.println(x);
 *     type names : float/bool (MiniLang, C, C++)  double/boolean (Java)
 * The grammar accepts all of these. When a language-specific rule is used,
 * its action calls the language checker (language_use_feature ...), which
 * reports a "Language error" if it does not belong to the selected language.
 *
 * Reading a rule:   a : b c { action }
 *   - `a` can be built from `b` followed by `c`.
 *   - In the action, $1 is the value of b, $2 the value of c,
 *     and we set $$ (the value of a).
 *   - @1.first_line is the source line where b starts.
 */

%code requires {
    /* Placed in parser.tab.h, so the lexer also knows these types. */
    #include "ast/ast.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common/common.h"
#include "ast/ast.h"
#include "language/language.h"

int yylex(void);
void yyerror(const char *message);

/* From lexer.l: text of the current token, and the line of the token before it. */
extern char *yytext;
extern int previous_token_line;

/* The finished tree. main.c reads it after yyparse() returns. */
ASTNode *ast_root = NULL;
%}

/* Turn on line-number tracking (@1, @2, ...) and readable error messages. */
%locations
%define parse.error detailed

/*
 * The grammar has no shift/reduce or reduce/reduce conflicts.
 * %expect 0 makes Bison stop with an error if one is ever introduced.
 */
%expect 0

/* The kinds of values a token or grammar symbol can carry. */
%union {
    char     *text;   /* identifier names and literal text from the lexer */
    ASTNode  *node;   /* a piece of the syntax tree                       */
    DataType  type;   /* int / float / bool in a declaration               */
}

/* ---------- tokens (the second name is used in error messages) ---------- */
/* types */
%token INT "'int'" FLOAT "'float'" BOOL "'bool'" DOUBLE "'double'" BOOLEAN "'boolean'"
/* statements */
%token IF "'if'" ELSE "'else'" WHILE "'while'"
/* output */
%token PRINT "'print'" PRINTF "'printf'" COUT "'cout'" ENDL "'endl'"
%token SYSTEM "'System'" OUT "'out'" PRINTLN "'println'"
/* names and literals */
%token <text> ID "identifier"
%token <text> INT_LIT "integer literal" FLOAT_LIT "float literal" STRING_LIT "string literal"
%token <text> TRUE_LIT "'true'" FALSE_LIT "'false'"
/* operators */
%token PLUS "'+'" MINUS "'-'" STAR "'*'" SLASH "'/'" PERCENT "'%'"
%token LT "'<'" GT "'>'" LE "'<='" GE "'>='" EQ "'=='" NE "'!='"
%token AND "'&&'" OR "'||'" NOT "'!'"
%token ASSIGN "'='" SHL "'<<'"
/* delimiters */
%token LPAREN "'('" RPAREN "')'" LBRACE "'{'" RBRACE "'}'"
%token SEMICOLON "';'" COMMA "','" DOT "'.'"

/* ---------- types of the grammar symbols ---------- */
%type <node> program item_list item declaration statement block expr
%type <node> output_list output_item print_value
%type <type> type

/*
 * ---------- precedence and associativity ----------
 * Lines further down bind MORE tightly. So  a + b * c  is  a + (b * c),
 * and  a || b && c  is  a || (b && c).
 * %left means  a - b - c  is  (a - b) - c.
 * %right for unary operators:  !!x  is  !(!x).
 *
 * LOWER_THAN_ELSE / ELSE solve the "dangling else" problem: in
 *     if (a) if (b) x = 1; else x = 2;
 * the else belongs to the NEAREST if (the inner one), as in C.
 */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
%left OR
%left AND
%left EQ NE
%left LT GT LE GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%right NOT UMINUS

%%

/* ======================= program structure ======================= */

program
    : item_list                     { ast_root = make_program($1); $$ = ast_root; }
    ;

/* A list of declarations and statements (may be empty). */
item_list
    : %empty                        { $$ = NULL; }
    | item_list item                { $$ = append_statement($1, $2); }
    ;

/*
 * Declarations are allowed in a list, but not directly as the body of
 * if / else / while (just like C). Put them inside { } instead.
 */
item
    : declaration                   { $$ = $1; }
    | statement                     { $$ = $1; }
    ;

/* ========================== declarations ========================== */

declaration
    : type ID SEMICOLON             { $$ = make_declaration($1, $2, NULL, @2.first_line); }
    | type ID ASSIGN expr SEMICOLON { $$ = make_declaration($1, $2, $4,   @2.first_line); }
    ;

/* double and boolean are Java's names for our float and bool types. */
type
    : INT                           { $$ = TYPE_INT; }
    | FLOAT                         { language_use_feature(FEAT_TYPE_FLOAT, @1.first_line);   $$ = TYPE_FLOAT; }
    | BOOL                          { language_use_feature(FEAT_TYPE_BOOL, @1.first_line);    $$ = TYPE_BOOL; }
    | DOUBLE                        { language_use_feature(FEAT_TYPE_DOUBLE, @1.first_line);  $$ = TYPE_FLOAT; }
    | BOOLEAN                       { language_use_feature(FEAT_TYPE_BOOLEAN, @1.first_line); $$ = TYPE_BOOL; }
    ;

/* =========================== statements =========================== */

statement
    : ID ASSIGN expr SEMICOLON
                                    { $$ = make_assign($1, $3, @1.first_line); }
    | IF LPAREN expr RPAREN statement %prec LOWER_THAN_ELSE
                                    { $$ = make_if($3, $5, NULL, @1.first_line); }
    | IF LPAREN expr RPAREN statement ELSE statement
                                    { $$ = make_if($3, $5, $7, @1.first_line); }
    | WHILE LPAREN expr RPAREN statement
                                    { $$ = make_while($3, $5, @1.first_line); }
    | block
                                    { $$ = $1; }

    /* ----- output: one rule (group) per language ----- */

    /* MiniLang:  print x; */
    | PRINT expr SEMICOLON          { language_use_feature(FEAT_MINI_PRINT, @1.first_line);
                                      $$ = make_print($2, NULL, @1.first_line); }

    /* C:  printf("text");   printf("%d\n", x); */
    | PRINTF LPAREN STRING_LIT RPAREN SEMICOLON
                                    { language_use_feature(FEAT_PRINTF, @1.first_line);
                                      $$ = make_print(NULL, $3, @1.first_line); }
    | PRINTF LPAREN STRING_LIT COMMA expr RPAREN SEMICOLON
                                    { language_use_feature(FEAT_PRINTF, @1.first_line);
                                      $$ = make_print($5, $3, @1.first_line); }

    /* C++:  cout << "x = " << x << endl; */
    | COUT output_list SEMICOLON    { language_use_feature(FEAT_COUT, @1.first_line);
                                      $$ = make_print($2, NULL, @1.first_line); }

    /* Java:  System.out.println(x);  System.out.println();  System.out.print(x); */
    | SYSTEM DOT OUT DOT PRINTLN LPAREN RPAREN SEMICOLON
                                    { language_use_feature(FEAT_JAVA_PRINT, @1.first_line);
                                      $$ = make_print(make_newline(@1.first_line), NULL, @1.first_line); }
    | SYSTEM DOT OUT DOT PRINTLN LPAREN print_value RPAREN SEMICOLON
                                    { language_use_feature(FEAT_JAVA_PRINT, @1.first_line);
                                      $$ = make_print(append_statement($7, make_newline(@1.first_line)),
                                                      NULL, @1.first_line); }
    | SYSTEM DOT OUT DOT PRINT LPAREN print_value RPAREN SEMICOLON
                                    { language_use_feature(FEAT_JAVA_PRINT, @1.first_line);
                                      $$ = make_print($7, NULL, @1.first_line); }

    /* ----- error recovery -----
     * `error` matches the broken part of the input. Bison throws tokens
     * away until it can continue, reports the error once, and parsing
     * goes on with the next statement. yyerrok says "recovered".
     */
    | error SEMICOLON
                                    { yyerrok; $$ = NULL; }
    | IF LPAREN error RPAREN statement %prec LOWER_THAN_ELSE
                                    { yyerrok; $$ = NULL; }
    | IF LPAREN error RPAREN statement ELSE statement
                                    { yyerrok; $$ = NULL; }
    | WHILE LPAREN error RPAREN statement
                                    { yyerrok; $$ = NULL; }
    ;

/* The items after each << in a cout statement. */
output_list
    : SHL output_item               { $$ = $2; }
    | output_list SHL output_item   { $$ = append_statement($1, $3); }
    ;

output_item
    : expr                          { $$ = $1; }
    | STRING_LIT                    { $$ = make_string($1, @1.first_line); }
    | ENDL                          { $$ = make_newline(@1.first_line); }
    ;

/* What Java's print / println can print: a value or a string. */
print_value
    : expr                          { $$ = $1; }
    | STRING_LIT                    { $$ = make_string($1, @1.first_line); }
    ;

block
    : LBRACE item_list RBRACE       { $$ = make_block($2, @1.first_line); }
    ;

/* =========================== expressions ===========================
 * The grammar below is ambiguous on its own (a + b * c could be read
 * two ways); the %left / %right lines above remove the ambiguity.
 */

expr
    : expr PLUS expr                { $$ = make_binary_op("+",  $1, $3, @2.first_line); }
    | expr MINUS expr               { $$ = make_binary_op("-",  $1, $3, @2.first_line); }
    | expr STAR expr                { $$ = make_binary_op("*",  $1, $3, @2.first_line); }
    | expr SLASH expr               { $$ = make_binary_op("/",  $1, $3, @2.first_line); }
    | expr PERCENT expr             { $$ = make_binary_op("%",  $1, $3, @2.first_line); }
    | expr LT expr                  { $$ = make_binary_op("<",  $1, $3, @2.first_line); }
    | expr GT expr                  { $$ = make_binary_op(">",  $1, $3, @2.first_line); }
    | expr LE expr                  { $$ = make_binary_op("<=", $1, $3, @2.first_line); }
    | expr GE expr                  { $$ = make_binary_op(">=", $1, $3, @2.first_line); }
    | expr EQ expr                  { $$ = make_binary_op("==", $1, $3, @2.first_line); }
    | expr NE expr                  { $$ = make_binary_op("!=", $1, $3, @2.first_line); }
    | expr AND expr                 { $$ = make_binary_op("&&", $1, $3, @2.first_line); }
    | expr OR expr                  { $$ = make_binary_op("||", $1, $3, @2.first_line); }
    | NOT expr                      { $$ = make_unary_op("!", $2, @1.first_line); }
    | MINUS expr %prec UMINUS       { $$ = make_unary_op("-", $2, @1.first_line); }
    | LPAREN expr RPAREN            { $$ = $2;   /* parentheses only group; no node needed */ }
    | ID                            { $$ = make_identifier($1, @1.first_line); }
    | INT_LIT                       { $$ = make_literal(NODE_INT_LITERAL, $1, @1.first_line); }
    | FLOAT_LIT                     { $$ = make_literal(NODE_FLOAT_LITERAL, $1, @1.first_line); }
    | TRUE_LIT                      { $$ = make_literal(NODE_BOOL_LITERAL, $1, @1.first_line); }
    | FALSE_LIT                     { $$ = make_literal(NODE_BOOL_LITERAL, $1, @1.first_line); }
    ;

%%

/*
 * Called by Bison when the input does not match the grammar.
 * Bison's message looks like
 *     syntax error, unexpected ';', expecting identifier
 * We drop the "syntax error, " part (report_error already prints
 * "Syntax error:") and add two helpful details:
 *   - the actual text of an unexpected identifier or number, and
 *   - a hint when the unexpected token is the first one on a new line,
 *     because then the real mistake (often a missing ';') is usually at
 *     the end of the previous line.
 */
void yyerror(const char *message)
{
    const char *prefix = "syntax error, ";
    char extra[200] = "";

    if (strncmp(message, prefix, strlen(prefix)) == 0)
        message = message + strlen(prefix);

    /* yychar = the token the parser was looking at; yytext = its text */
    if (yychar == ID || yychar == INT_LIT || yychar == FLOAT_LIT)
        snprintf(extra, sizeof(extra), " ('%s')", yytext);

    /* (only when Bison did not already say it expected something other than ';') */
    if (yychar != YYEOF && previous_token_line > 0 &&
        yylloc.first_line > previous_token_line &&
        (strstr(message, "expecting") == NULL || strstr(message, "';'") != NULL)) {
        snprintf(extra + strlen(extra), sizeof(extra) - strlen(extra),
                 " - check the end of line %d (missing ';'?)", previous_token_line);
    }

    if (yychar == YYEOF)
        snprintf(extra, sizeof(extra), " - the program ended too early (missing ';' or '}'?)");

    report_error(PHASE_SYNTAX, yylloc.first_line, "%s%s", message, extra);
}
