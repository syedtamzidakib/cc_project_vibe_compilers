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
 * The core - declarations, assignment, expressions, if, if-else, while,
 * blocks - is the same in all of them. The parts that differ are:
 *     output     : print x;  printf("%d %d\n", x, y);  cout << x;  System.out.println(x);
 *     input      : read x;   scanf("%d", &x);          cin >> x;   x = sc.nextInt();
 *     type names : float/bool (MiniLang, C, C++)  double/boolean (Java)
 *     structure  : OPTIONAL  #include, using namespace std, int main() { },
 *                  import, class Main { public static void main(String[] args) { } }
 * A program may be written like the manual's sample (statements from top to
 * bottom) or like a normal C / C++ / Java program.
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

/* int main() in C / C++: check the feature and the return type, then build the node. */
static ASTNode *make_c_main(DataType return_type, ASTNode *body, int line)
{
    language_use_feature(FEAT_MAIN_FUNCTION, line);
    if (return_type != TYPE_INT)
        report_error(PHASE_LANGUAGE, line, "main() must return int");
    return make_main(copy_string("main"), return_type, body, line);
}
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
%token INT "'int'" FLOAT "'float'" BOOL "'bool'" DOUBLE "'double'" BOOLEAN "'boolean'" VOID "'void'"
/* statements */
%token IF "'if'" ELSE "'else'" WHILE "'while'" RETURN "'return'"
/* output */
%token PRINT "'print'" PRINTF "'printf'" COUT "'cout'" ENDL "'endl'"
%token SYSTEM "'System'" OUT "'out'" PRINTLN "'println'"
/* input */
%token READ "'read'" SCANF "'scanf'" CIN "'cin'" SCANNER "'Scanner'" NEW "'new'" IN "'in'"
%token NEXTINT "'nextInt'" NEXTDOUBLE "'nextDouble'" NEXTBOOLEAN "'nextBoolean'"
/* optional program structure */
%token MAIN "'main'" STD "'std'" USING "'using'" NAMESPACE "'namespace'"
%token PUBLIC "'public'" CLASS "'class'" STATIC "'static'" STRING_TYPE "'String'" IMPORT "'import'"
%token <text> HEADER "#include line"
/* names and literals */
%token <text> ID "identifier"
%token <text> INT_LIT "integer literal" FLOAT_LIT "float literal" STRING_LIT "string literal"
%token <text> TRUE_LIT "'true'" FALSE_LIT "'false'"
/* operators */
%token PLUS "'+'" MINUS "'-'" STAR "'*'" SLASH "'/'" PERCENT "'%'"
%token LT "'<'" GT "'>'" LE "'<='" GE "'>='" EQ "'=='" NE "'!='"
%token AND "'&&'" OR "'||'" NOT "'!'" AMP "'&'"
%token ASSIGN "'='" SHL "'<<'" SHR "'>>'" SCOPE "'::'"
/* delimiters */
%token LPAREN "'('" RPAREN "')'" LBRACE "'{'" RBRACE "'}'" LBRACKET "'['" RBRACKET "']'"
%token SEMICOLON "';'" COMMA "','" DOT "'.'"

/* ---------- types of the grammar symbols ---------- */
%type <node> program top_list top_item main_function java_class java_main
%type <node> item_list item declaration statement block expr
%type <node> output_list output_item print_value printf_args
%type <node> read_list scanf_args cin_list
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
    : top_list                      { ast_root = make_program($1); $$ = ast_root; }
    ;

/* The top level of a file: a list of top-level items (may be empty). */
top_list
    : %empty                        { $$ = NULL; }
    | top_list top_item             { $$ = append_statement($1, $2); }
    ;

/*
 * What may appear at the top level of a file. Statements are allowed
 * here (the manual's style); #include, using, import, main() and a Java
 * class are optional. The language checker decides what belongs to which
 * language, and language_check_structure() checks the overall shape.
 */
top_item
    : item                          { $$ = $1; }
    | HEADER                        { language_include($1, @1.first_line); free($1); $$ = NULL; }
    | USING NAMESPACE STD SEMICOLON { language_use_feature(FEAT_USING_NAMESPACE, @1.first_line); $$ = NULL; }
    | IMPORT import_path SEMICOLON  { language_use_feature(FEAT_JAVA_IMPORT, @1.first_line); $$ = NULL; }
    | main_function                 { $$ = $1; }
    | java_class                    { $$ = $1; }
    ;

/* Java:  import java.util.Scanner;   import java.util.*;   (the name is not used) */
import_path
    : ID                            { free($1); }
    | import_path DOT ID            { free($3); }
    | import_path DOT SCANNER
    | import_path DOT STAR
    ;

/* C and C++:   int main() { ... }   or   int main(void) { ... } */
main_function
    : type MAIN LPAREN RPAREN block       { $$ = make_c_main($1, $5, @2.first_line); }
    | type MAIN LPAREN VOID RPAREN block  { $$ = make_c_main($1, $6, @2.first_line); }
    ;

/* Java:   public class Main { public static void main(String[] args) { ... } } */
java_class
    : PUBLIC CLASS ID LBRACE java_main RBRACE   { $5->name = $3; $$ = $5; }
    | CLASS ID LBRACE java_main RBRACE          { $4->name = $2; $$ = $4; }
    ;

java_main
    : PUBLIC STATIC VOID MAIN LPAREN STRING_TYPE LBRACKET RBRACKET ID RPAREN block
                                    {
                                      language_use_feature(FEAT_JAVA_CLASS, @4.first_line);
                                      free($9);   /* the name "args" is not used */
                                      $$ = make_main(NULL, TYPE_NONE, $11, @4.first_line);
                                    }
    ;

/* A list of declarations and statements inside a block (may be empty). */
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

    /* Java input:  Scanner sc = new Scanner(System.in); */
    | SCANNER ID ASSIGN NEW SCANNER LPAREN SYSTEM DOT IN RPAREN SEMICOLON
                                    { language_use_feature(FEAT_SCANNER, @1.first_line);
                                      $$ = make_declaration(TYPE_SCANNER, $2, NULL, @2.first_line); }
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

    /* ----- return (C / C++: with a value; Java's void main: without) ----- */
    | RETURN expr SEMICOLON         { language_use_feature(FEAT_RETURN_VALUE, @1.first_line);
                                      $$ = make_return($2, @1.first_line); }
    | RETURN SEMICOLON              { language_use_feature(FEAT_RETURN_VOID, @1.first_line);
                                      $$ = make_return(NULL, @1.first_line); }

    /* ----- output: one rule (group) per language ----- */

    /* MiniLang:  print x; */
    | PRINT expr SEMICOLON          { language_use_feature(FEAT_MINI_PRINT, @1.first_line);
                                      $$ = make_print($2, NULL, @1.first_line); }

    /* C:  printf("text");   printf("%d %f\n", x, y); */
    | PRINTF LPAREN STRING_LIT RPAREN SEMICOLON
                                    { language_use_feature(FEAT_PRINTF, @1.first_line);
                                      $$ = make_print(NULL, $3, @1.first_line); }
    | PRINTF LPAREN STRING_LIT printf_args RPAREN SEMICOLON
                                    { language_use_feature(FEAT_PRINTF, @1.first_line);
                                      $$ = make_print($4, $3, @1.first_line); }

    /* C++:  cout << "x = " << x << endl;   (std::cout also works) */
    | COUT output_list SEMICOLON    { language_use_feature(FEAT_COUT, @1.first_line);
                                      $$ = make_print($2, NULL, @1.first_line); }
    | STD SCOPE COUT output_list SEMICOLON
                                    { language_use_feature(FEAT_STD_PREFIX, @1.first_line);
                                      language_use_feature(FEAT_COUT, @1.first_line);
                                      $$ = make_print($4, NULL, @1.first_line); }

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

    /* ----- input: one rule (group) per language (Java's is an expression, see expr) ----- */

    /* MiniLang:  read x;   read a, b; */
    | READ read_list SEMICOLON      { language_use_feature(FEAT_MINI_READ, @1.first_line);
                                      $$ = make_read($2, NULL, @1.first_line); }

    /* C:  scanf("%d %f", &a, &b); */
    | SCANF LPAREN STRING_LIT scanf_args RPAREN SEMICOLON
                                    { language_use_feature(FEAT_SCANF, @1.first_line);
                                      $$ = make_read($4, $3, @1.first_line); }

    /* C++:  cin >> a >> b;   (std::cin also works) */
    | CIN cin_list SEMICOLON        { language_use_feature(FEAT_CIN, @1.first_line);
                                      $$ = make_read($2, NULL, @1.first_line); }
    | STD SCOPE CIN cin_list SEMICOLON
                                    { language_use_feature(FEAT_STD_PREFIX, @1.first_line);
                                      language_use_feature(FEAT_CIN, @1.first_line);
                                      $$ = make_read($4, NULL, @1.first_line); }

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

/* The values after the format string of printf:  , x , y + 1 */
printf_args
    : COMMA expr                    { $$ = $2; }
    | printf_args COMMA expr        { $$ = append_statement($1, $3); }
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
    | STD SCOPE ENDL                { language_use_feature(FEAT_STD_PREFIX, @1.first_line);
                                      $$ = make_newline(@1.first_line); }
    ;

/* What Java's print / println can print: a value or a string. */
print_value
    : expr                          { $$ = $1; }
    | STRING_LIT                    { $$ = make_string($1, @1.first_line); }
    ;

/* The variables of  read a, b;  */
read_list
    : ID                            { $$ = make_identifier($1, @1.first_line); }
    | read_list COMMA ID            { $$ = append_statement($1, make_identifier($3, @3.first_line)); }
    ;

/* The variables of  scanf("...", &a, &b);  (each needs the & in C) */
scanf_args
    : COMMA AMP ID                  { $$ = make_identifier($3, @3.first_line); }
    | scanf_args COMMA AMP ID       { $$ = append_statement($1, make_identifier($4, @4.first_line)); }
    ;

/* The variables after each >> in a cin statement. */
cin_list
    : SHR ID                        { $$ = make_identifier($2, @2.first_line); }
    | cin_list SHR ID               { $$ = append_statement($1, make_identifier($3, @3.first_line)); }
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

    /* Java input:  sc.nextInt()   sc.nextDouble()   sc.nextBoolean() */
    | ID DOT NEXTINT LPAREN RPAREN  { language_use_feature(FEAT_SCANNER, @1.first_line);
                                      $$ = make_input($1, TYPE_INT, @1.first_line); }
    | ID DOT NEXTDOUBLE LPAREN RPAREN
                                    { language_use_feature(FEAT_SCANNER, @1.first_line);
                                      $$ = make_input($1, TYPE_FLOAT, @1.first_line); }
    | ID DOT NEXTBOOLEAN LPAREN RPAREN
                                    { language_use_feature(FEAT_SCANNER, @1.first_line);
                                      $$ = make_input($1, TYPE_BOOL, @1.first_line); }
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
    const char *expecting;
    char token_text[120] = "";
    char with_text[400];
    char extra[200] = "";

    if (strncmp(message, prefix, strlen(prefix)) == 0)
        message = message + strlen(prefix);

    /*
     * yychar = the token the parser was looking at; yytext = its text.
     * Put the text right after "unexpected identifier":
     *     unexpected identifier ('n'), expecting '&'
     */
    if (yychar == ID || yychar == INT_LIT || yychar == FLOAT_LIT)
        snprintf(token_text, sizeof(token_text), " ('%s')", yytext);
    expecting = strstr(message, ", expecting");
    if (expecting != NULL)
        snprintf(with_text, sizeof(with_text), "%.*s%s%s",
                 (int) (expecting - message), message, token_text, expecting);
    else
        snprintf(with_text, sizeof(with_text), "%s%s", message, token_text);
    message = with_text;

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
