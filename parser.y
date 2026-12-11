/* 
   parser.y  -- Syntactic and semantic analyzer for the 8-bit language (Bison)
   Grammar, syntax/grammar error reporting and semantic checks
   (symbol tables live in symtab.c).

   Build (together with lexer_bison.l and symtab.c):
     bison -d parser.y                -> parser.tab.c, parser.tab.h
     flex -o lex.yy.c lexer_bison.l   -> lex.yy.c
     gcc -o compiler parser.tab.c lex.yy.c symtab.c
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

/* symtab.h defines Type, used in %union; it must also reach parser.tab.h */
%code requires {
#include "symtab.h"
}

/* ---- Semantic values carried by tokens and nonterminals ---- */
%union {
    char *text;     /* ID, NUM, HEX: the lexeme exactly as written */
    Type type;      /* type: the declared type */
}

/* Token text discarded during error recovery is freed */
%destructor { free($$); } <text>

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
        { var_declare($2, $1, @2.first_line); free($2); }
    ;
    /* SEMANTIC HOOK (step 4): check initializer type compatibility. */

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
        { var_use($1, @1.first_line); free($1); }
    | ID COLON                          /* label definition */
        { label_define($1, @1.first_line); free($1); }
    | GOTO ID SEMICOLON                 /* unconditional jump */
        { label_use($2, @2.first_line); free($2); }
    | IF condition GOTO ID SEMICOLON    /* conditional jump */
        { label_use($4, @4.first_line); free($4); }
    ;
    /* SEMANTIC HOOK (step 4): assignment type rules (u<-s is an error).
       Undefined/unused labels are checked at EOF by labels_check(). */

/* ---- Condition: relationals live ONLY here, in a dedicated rule (3.3.1) ---- */
condition
    : expr RELOP expr
    ;
    /* SEMANTIC HOOK: both operands must share the same type;
       the type decides signed vs. unsigned branch. */

/* ---- Expressions ---- */
expr
    : expr PLUS expr
    | expr MINUS expr
    | expr AND expr
    | expr OR expr
    | expr XOR expr
    | MINUS expr %prec UMINUS       /* unary minus (negative sign) */
    | LPAREN expr RPAREN
    | ID        { var_use($1, @1.first_line); free($1); }
    | NUM       { free($1); }
    | HEX       { free($1); }
    ;
    /* SEMANTIC HOOK (step 3): + and - require equal types; bitwise is
       unsigned if any operand is unsigned; propagate the resulting type up. */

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
