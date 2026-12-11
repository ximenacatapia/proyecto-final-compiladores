/*
   symtab.c  -- Symbol tables (variables and labels) and semantic diagnostics.
   See symtab.h for the rules each function applies.
*/

#include "symtab.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================= Diagnostics ======================= */

int semantic_errors = 0;

const char *type_name(Type t) {
    switch (t) {
    case TYPE_INT8:  return "int8";
    case TYPE_UINT8: return "uint8";
    default:         return "<error>";
    }
}

void semantic_error(int line, const char *fmt, ...) {
    va_list args;
    fprintf(stderr, "Semantic error (line %d): ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    semantic_errors++;
}

void semantic_warning(int line, const char *fmt, ...) {
    va_list args;
    fprintf(stderr, "Warning (line %d): ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
}

/* ======================= Variables ======================= */

typedef struct Variable {
    char *name;
    Type type;
    int decl_line;
    struct Variable *next;
} Variable;

static Variable *variables = NULL;               /* in declaration order */
static Variable **variables_tail = &variables;   /* where the next one goes */

/* Undeclared names already reported, so each one is reported only once.
   Kept apart from the variable table: a later declaration of the same
   name (e.g. `uint8 a = a + 1;`) must still succeed. */
typedef struct Name {
    char *name;
    struct Name *next;
} Name;

static Name *reported_undeclared = NULL;

static Variable *var_lookup(const char *name) {
    for (Variable *v = variables; v != NULL; v = v->next)
        if (strcmp(v->name, name) == 0)
            return v;
    return NULL;
}

void var_declare(const char *name, Type type, int line) {
    Variable *existing = var_lookup(name);
    if (existing != NULL) {
        semantic_error(line, "variable '%s' already declared (line %d)",
                       name, existing->decl_line);
        return;
    }
    Variable *v = malloc(sizeof *v);
    v->name = strdup(name);
    v->type = type;
    v->decl_line = line;
    v->next = NULL;
    *variables_tail = v;
    variables_tail = &v->next;
}

Type var_use(const char *name, int line) {
    Variable *v = var_lookup(name);
    if (v != NULL)
        return v->type;

    for (Name *n = reported_undeclared; n != NULL; n = n->next)
        if (strcmp(n->name, name) == 0)
            return TYPE_ERROR;

    semantic_error(line, "variable '%s' is not declared", name);
    Name *n = malloc(sizeof *n);
    n->name = strdup(name);
    n->next = reported_undeclared;
    reported_undeclared = n;
    return TYPE_ERROR;
}

void var_foreach(void (*fn)(const char *name, Type type, void *ctx), void *ctx) {
    for (Variable *v = variables; v != NULL; v = v->next)
        fn(v->name, v->type, ctx);
}

/* ======================= Labels ======================= */

typedef struct Label {
    char *name;
    int defined;
    int def_line;
    int used;
    int first_use_line;
    struct Label *next;
} Label;

static Label *labels = NULL;

static Label *label_get(const char *name) {
    for (Label *l = labels; l != NULL; l = l->next)
        if (strcmp(l->name, name) == 0)
            return l;
    Label *l = calloc(1, sizeof *l);
    l->name = strdup(name);
    l->next = labels;
    labels = l;
    return l;
}

void label_define(const char *name, int line) {
    Label *l = label_get(name);
    if (l->defined) {
        semantic_error(line, "label '%s' already defined (line %d)",
                       name, l->def_line);
        return;
    }
    l->defined = 1;
    l->def_line = line;
}

void label_use(const char *name, int line) {
    Label *l = label_get(name);
    if (!l->used) {
        l->used = 1;
        l->first_use_line = line;
    }
}

/* A pending end-of-file report: an undefined label or an unused one */
typedef struct {
    int line;
    const Label *label;
} LabelReport;

static int by_line(const void *a, const void *b) {
    return ((const LabelReport *)a)->line - ((const LabelReport *)b)->line;
}

void labels_check(void) {
    int count = 0;
    for (Label *l = labels; l != NULL; l = l->next)
        count++;
    if (count == 0)
        return;

    LabelReport *reports = malloc(count * sizeof *reports);
    int n = 0;
    for (Label *l = labels; l != NULL; l = l->next) {
        if (!l->defined)
            reports[n++] = (LabelReport){ l->first_use_line, l };
        else if (!l->used)
            reports[n++] = (LabelReport){ l->def_line, l };
    }
    qsort(reports, n, sizeof *reports, by_line);

    for (int i = 0; i < n; i++) {
        const Label *l = reports[i].label;
        if (!l->defined)
            semantic_error(reports[i].line, "label '%s' is not defined", l->name);
        else
            semantic_warning(reports[i].line, "label '%s' defined but never used", l->name);
    }
    free(reports);
}

/* ======================= Cleanup ======================= */

void symtab_free(void) {
    while (variables != NULL) {
        Variable *next = variables->next;
        free(variables->name);
        free(variables);
        variables = next;
    }
    variables_tail = &variables;
    while (reported_undeclared != NULL) {
        Name *next = reported_undeclared->next;
        free(reported_undeclared->name);
        free(reported_undeclared);
        reported_undeclared = next;
    }
    while (labels != NULL) {
        Label *next = labels->next;
        free(labels->name);
        free(labels);
        labels = next;
    }
}
