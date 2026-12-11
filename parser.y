/* 
   parser.y  -- Syntactic and semantic analyzer for the 8-bit language (Bison)
   Grammar, syntax/grammar error reporting and semantic checks
   (symbol tables live in symtab.c, expression typing in semantic.c).

   Build (together with lexer_bison.l, symtab.c and semantic.c):
     bison -d parser.y                -> parser.tab.c, parser.tab.h
     flex -o lex.yy.c lexer_bison.l   -> lex.yy.c
     gcc -o compiler parser.tab.c lex.yy.c symtab.c semantic.c
*/

%{
#include <stdio.h>
#include <stdlib.h>

int yylex(void);
void yyerror(const char *s);
extern int yylineno;
extern int lexical_errors;

int syntax_errors = 0;
%}

/* Print the line number with each error message */
%error-verbose
%locations

/* semantic.h (which includes symtab.h) defines Type and Expr, used in
   %union; they must also reach parser.tab.h */
%code requires {
#include "semantic.h"
}

/* ---- Semantic values carried by tokens and nonterminals ---- */
%union {
    char *text;     /* ID, NUM, HEX: the lexeme exactly as written */
    Type type;      /* type: the declared type */
    Expr expr;      /* expr: its type, or the literal it still is */
}

/* Values discarded during error recovery are freed */
%destructor { free($$); } <text>
%destructor { free($$.text); } <expr>

/* ---- Token declarations (names the lexer returns) ---- */
%token INT8 UINT8
%token IF GOTO
%token <text> ID NUM HEX
%token ASSIGN
%token PLUS MINUS
%token AND OR XOR
%token RELOP
%token SEMICOLON COLON LPAREN RPAREN

%type <type> type
%type <expr> expr

/* ---- Precedence and associativity (Section 3.2) ---- */
/* From lowest to highest line = lowest to highest precedence.   */
/* unary minus is highest (below parentheses, handled by UMINUS) */
%left OR
%left XOR
%left AND
%left PLUS MINUS
%nonassoc RELOP
%right UMINUS        /* pseudo-token for unary minus */

%%

/* ---- Overall structure: declarations block, then statements (Option A, 3.1.1) ---- */
program
    : decl_list stmt_list
    ;

/* ---- Declarations (left recursion, 3.1.2) ---- */
decl_list
    : decl_list declaration
    | /* empty */
    ;

/* A declaration may or may not have an initializer (3.1.3) */
/* In the second form the variable is declared AFTER its initializer is
   checked, so `uint8 a = a + 1;` reports 'a' as not declared. */
declaration
    : type ID SEMICOLON
        { var_declare($2, $1, @2.first_line); free($2); }
    | type ID ASSIGN expr SEMICOLON
        { check_assignment(&$4, $1, $2, @2.first_line);
          var_declare($2, $1, @2.first_line); free($2); }
    ;

type
    : INT8      { $$ = TYPE_INT8; }
    | UINT8     { $$ = TYPE_UINT8; }
    ;

/* ---- Statements (left recursion) ---- */
stmt_list
    : stmt_list statement
    | /* empty */
    ;

statement
    : ID ASSIGN expr SEMICOLON          /* assignment */
        { Type dest = var_use($1, @1.first_line);
          check_assignment(&$3, dest, $1, @1.first_line); free($1); }
    | ID COLON                          /* label definition */
        { label_define($1, @1.first_line); free($1); }
    | GOTO ID SEMICOLON                 /* unconditional jump */
        { label_use($2, @2.first_line); free($2); }
    | IF condition GOTO ID SEMICOLON    /* conditional jump */
        { label_use($4, @4.first_line); free($4); }
    ;
    /* Undefined and unused labels are checked at EOF by labels_check(). */

/* ---- Condition: relationals live ONLY here, in a dedicated rule (3.3.1) ---- */
condition
    : expr RELOP expr
        { check_comparison(&$1, &$3, @2.first_line); }
    ;

/* ---- Expressions: each one computes its type (rules in semantic.h) ---- */
expr
    : expr PLUS expr    { $$ = expr_binary('+', $1, $3, @2.first_line); }
    | expr MINUS expr   { $$ = expr_binary('-', $1, $3, @2.first_line); }
    | expr AND expr     { $$ = expr_binary('&', $1, $3, @2.first_line); }
    | expr OR expr      { $$ = expr_binary('|', $1, $3, @2.first_line); }
    | expr XOR expr     { $$ = expr_binary('^', $1, $3, @2.first_line); }
    | MINUS expr %prec UMINUS       /* unary minus (negative sign) */
                        { $$ = expr_negate($2, @1.first_line); }
    | LPAREN expr RPAREN
                        { $$ = $2; }  /* transparent: (5) is still a literal */
    | ID                { $$ = expr_variable($1, @1.first_line); free($1); }
    | NUM               { $$ = expr_literal($1, 0, @1.first_line); }
    | HEX               { $$ = expr_literal($1, 1, @1.first_line); }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax error (line %d): %s\n", yylineno, s);
    syntax_errors++;
}

int main(void) {
    int result = yyparse();
    if (result == 0 && syntax_errors == 0)
        labels_check();     /* needs the whole file: gotos may jump forward */
    symtab_free();

    if (result == 0 && syntax_errors == 0 && lexical_errors == 0
            && semantic_errors == 0) {
        printf("Parsing finished with no errors.\n");
        return 0;
    }
    printf("Parsing finished with errors. Compilation stops here.\n");
    return 1;
}
