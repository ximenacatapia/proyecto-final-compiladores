/* 
   parser.y  -- Syntactic analyzer for the 8-bit language (Bison)
   Frontend only: grammar + syntax/grammar error reporting.

   Build (together with lexer_bison.l):
     bison -d parser.y                -> parser.tab.c, parser.tab.h
     flex -o lex.yy.c lexer_bison.l   -> lex.yy.c
     gcc -o compiler parser.tab.c lex.yy.c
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

/* ---- Semantic values carried by tokens ---- */
%union {
    char *text;     /* ID, NUM, HEX: the lexeme exactly as written */
}

/* ---- Token declarations (names the lexer returns) ---- */
%token INT8 UINT8
%token IF GOTO
%token <text> ID NUM HEX
%token ASSIGN
%token PLUS MINUS
%token AND OR XOR
%token RELOP
%token SEMICOLON COLON LPAREN RPAREN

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
declaration
    : type ID SEMICOLON
    | type ID ASSIGN expr SEMICOLON
    ;
    /* SEMANTIC HOOK: insert ID into the symbol table with its type;
       report redeclaration; check initializer type compatibility. */

type
    : INT8
    | UINT8
    ;

/* ---- Statements (left recursion) ---- */
stmt_list
    : stmt_list statement
    | /* empty */
    ;

statement
    : ID ASSIGN expr SEMICOLON          /* assignment */
    | ID COLON                          /* label definition */
    | GOTO ID SEMICOLON                 /* unconditional jump */
    | IF condition GOTO ID SEMICOLON    /* conditional jump */
    ;
    /* SEMANTIC HOOK: assignment -> check dest exists and type rules
       (u<-s is an error); label -> register as defined; goto -> check
       target label exists (at EOF). */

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
    | ID
    | NUM
    | HEX
    ;
    /* SEMANTIC HOOK: + and - require equal types; bitwise is unsigned
       if any operand is unsigned; propagate the resulting type up. */

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax error (line %d): %s\n", yylineno, s);
    syntax_errors++;
}

int main(void) {
    int result = yyparse();
    if (result == 0 && syntax_errors == 0 && lexical_errors == 0) {
        printf("Parsing finished with no errors.\n");
        return 0;
    }
    printf("Parsing finished with errors. Compilation stops here.\n");
    return 1;
}
