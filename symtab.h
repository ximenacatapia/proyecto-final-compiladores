/*
   symtab.h  -- Symbol tables (variables and labels) and semantic diagnostics
   for the 8-bit language.

   Variables and labels live in separate tables, so a label may have the same
   name as a variable.
*/

#ifndef SYMTAB_H
#define SYMTAB_H

/* ---- Types ---- */
typedef enum {
    TYPE_INT8,      /* signed,   -128..127 */
    TYPE_UINT8,     /* unsigned,    0..255 */
    TYPE_ERROR      /* result of an erroneous expression; silences cascades */
} Type;

const char *type_name(Type t);

/* ---- Diagnostics (printed to stderr) ---- */
extern int semantic_errors;
void semantic_error(int line, const char *fmt, ...);
void semantic_warning(int line, const char *fmt, ...);

/* ---- Variables ---- */
/* Declares a variable. A redeclaration is reported and discarded,
   so the variable keeps the type of its first declaration. */
void var_declare(const char *name, Type type, int line);

/* Returns the type of a variable. An undeclared variable is reported only
   the first time it is used; its type is TYPE_ERROR to avoid cascades. */
Type var_use(const char *name, int line);

/* Calls fn(name, type, ctx) for every declared variable, in declaration order */
void var_foreach(void (*fn)(const char *name, Type type, void *ctx), void *ctx);

/* ---- Labels ---- */
void label_define(const char *name, int line);  /* name:      */
void label_use(const char *name, int line);     /* goto name; */

/* Called once the whole file has been parsed: reports labels used but never
   defined (error, at the first goto) and labels defined but never used
   (warning), in source-line order. */
void labels_check(void);

void symtab_free(void);

#endif
