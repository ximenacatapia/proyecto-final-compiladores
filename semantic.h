/*
   semantic.h  -- Type checking of expressions for the 8-bit language.

   Every expression carries an Expr value up the parse tree. Literals keep
   their value and text until a context consumes them, because their type
   depends on that context:
     - a negative literal (-5, -0x80, -(5)) is always int8;
     - a literal from 128 to 255 is always uint8;
     - a literal from 0 to 127 is "flexible": it adopts the type of the other
       operand, of the other side of a comparison, or of the assignment
       destination; with no typed context it is uint8;
     - a literal below -128 or above 255 is an out-of-range error.
   Only a bare literal is flexible (parentheses are transparent); any
   operation between literals yields uint8.

   While checking types, each operation also emits its three-address code
   (tac.h); `place` is where an expression's value is: a variable, a
   temporary or a constant.
*/

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symtab.h"

typedef enum {
    EXPR_GENERAL,       /* variable or operation: its type is known */
    EXPR_LITERAL,       /* bare NUM or HEX literal, not negated */
    EXPR_NEG_LITERAL    /* MINUS applied to a bare literal */
} ExprKind;

typedef struct {
    ExprKind kind;
    Type type;          /* EXPR_GENERAL only */
    long long value;    /* literals: their value (already negated for EXPR_NEG_LITERAL) */
    char *text;         /* literals: as written, e.g. "0x100" or "-129" (owned) */
    int line;           /* literals: line where they appear */
    char *place;        /* variable, temporary or constant holding the value
                           (owned; a literal gets it when resolved) */
} Expr;

/* ---- Building expressions (one per grammar rule) ---- */
Expr expr_literal(char *text, int is_hex, int line);   /* takes ownership of text */
Expr expr_variable(const char *name, int line);
Expr expr_negate(Expr e, int line);                    /* unary minus */
Expr expr_binary(char op, Expr left, Expr right, int line);

/* ---- Consuming expressions ---- */
/* Gives an expression its final type in a context: checks a literal's range
   and resolves a flexible literal to `context` (uint8 if `context` is
   TYPE_ERROR, i.e. no typed context). Frees the literal's text and gives
   it its place: its value in decimal. */
Type expr_resolve(Expr *e, Type context);

/* Resolves two expressions that work together (binary operator or
   comparison): a flexible literal adopts the type of the other side. */
void expr_resolve_pair(Expr *left, Expr *right);

/* ---- Statements ---- */
/* Assignment or initializer `name = e` where name has type `dest`:
   u <- s is an error; s <- u is allowed, with a warning when `e` is a bare
   literal from 128 to 255 (it is reinterpreted as a negative number). */
void check_assignment(Expr *e, Type dest, const char *name, int line);

/* Comparison `left rel right`: both sides must have the same type, which
   decides whether the jump is signed or unsigned. Returns that type, or
   TYPE_ERROR. */
Type check_comparison(Expr *left, Expr *right, int line);

#endif
