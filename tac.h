/*
   tac.h  -- Three-address code (TAC) generation for the 8-bit language.

   Instructions are buffered while parsing and printed only if the program
   has no errors. Output format:

     // variables              header: every variable and temporary
     uint8 counter             with its type, in order of appearance
     // temporaries
     int8  %t1

         x = y op z            op is one of  + - & | ^
         x = y                 copy
         if x rel y goto L     rel is == or !=, or a signed (s) / unsigned (u)
                               order relation: <s <u <=s <=u >s >u >=s >=u
         goto L
     L:

   Temporaries are named %t1, %t2, ...: '%' cannot appear in an identifier
   of the language, so they never clash with program variables. Literals are
   written in decimal with their value in their final type.
*/

#ifndef TAC_H
#define TAC_H

#include <stdio.h>

#include "symtab.h"

/* Returns the name of a new temporary of the given type (caller frees it) */
char *tac_new_temp(Type type);

/* dest = left op right */
void tac_op(const char *dest, const char *left, char op, const char *right);

/* dest = src. If src is the temporary computed by the previous instruction,
   that instruction writes directly into dest instead (no extra copy). */
void tac_assign(const char *dest, const char *src);

void tac_label(const char *name);                    /* name:              */
void tac_goto(const char *label);                    /* goto label         */
void tac_if(const char *condition, const char *label);  /* if cond goto label */

/* Builds the text "left rel right" of a condition, adding the s/u suffix to
   order relations according to the comparison type (caller frees it) */
char *tac_condition(const char *left, const char *relop, const char *right, Type type);

void tac_print(FILE *out);
void tac_free(void);

#endif
