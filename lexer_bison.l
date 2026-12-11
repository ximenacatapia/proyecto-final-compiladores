/* 
   lexer_bison.l  -- Lexical analyzer (Flex) connected to Bison.
   Returns tokens to the parser instead of printing them.
*/

%{
#include "parser.tab.h"   /* token names defined by Bison */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lexical_errors = 0;

/* Every token records its line in yylloc, so the parser can use @n.first_line */
#define YY_USER_ACTION  yylloc.first_line = yylloc.last_line = yylineno;
%}

%option noyywrap
%option yylineno

LETTER      [a-zA-Z_]
DIGIT       [0-9]
HEXDIGIT    [0-9a-fA-F]

%%

[ \t\r]+            ;
\n                  ;
"//".*              ;

"int8"              { return INT8; }
"uint8"             { return UINT8; }
"if"                { return IF; }
"goto"              { return GOTO; }

0[xX]{HEXDIGIT}+    { yylval.text = strdup(yytext); return HEX; }
0[xX][0-9a-zA-Z_]*  { printf("Lexical error (line %d): malformed hexadecimal '%s'\n", yylineno, yytext);
                      lexical_errors++; }
{DIGIT}+            { yylval.text = strdup(yytext); return NUM; }

{LETTER}({LETTER}|{DIGIT})*   { yylval.text = strdup(yytext); return ID; }

"=="                { return RELOP; }
"!="                { return RELOP; }
"<="                { return RELOP; }
">="                { return RELOP; }
"<"                 { return RELOP; }
">"                 { return RELOP; }

"="                 { return ASSIGN; }

"+"                 { return PLUS; }
"-"                 { return MINUS; }

"&"                 { return AND; }
"|"                 { return OR; }
"^"                 { return XOR; }

";"                 { return SEMICOLON; }
":"                 { return COLON; }
"("                 { return LPAREN; }
")"                 { return RPAREN; }

.                   { printf("Lexical error (line %d): illegal character '%s'\n", yylineno, yytext);
                      lexical_errors++; }

%%
